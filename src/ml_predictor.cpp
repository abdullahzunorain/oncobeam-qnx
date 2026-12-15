#include "core_engine.hpp"
#include "qnx_runtime.hpp"

#include <csignal>
#include <cstdio>
#include <cstring>
#include <errno.h>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#ifdef __QNX__
#include <sys/procmgr.h>
#endif

namespace oncobeam {

namespace {
volatile sig_atomic_t g_ml_stop = 0;

void ml_signal_handler(int) {
    g_ml_stop = 1;
}

int open_beam_device_with_retry(const OncoBeamSharedState* shm) {
    for (int attempt = 0; attempt < 60 && !g_ml_stop; ++attempt) {
        if (shm && shm->shutdown_requested.load(std::memory_order_relaxed) != 0U) {
            return -1;
        }
        int fd = open(kBeamDevicePath, O_RDWR);
        if (fd != -1) {
            return fd;
        }
        struct timespec slp{0, 50000000L}; // 50 ms
        nanosleep(&slp, nullptr);
    }
    return -1;
}
} // namespace

int run_ml_predictor_role() {
    std::signal(SIGTERM, ml_signal_handler);
    std::signal(SIGINT, ml_signal_handler);

    // Lower priority than Vital Interlock (60) and Patient Sensor (35)
    set_fifo_priority(kPrioMlPredictor, "ml-predictor");

    // True hardware-MMU isolation: map /oncobeam_shm STRICTLY READ-ONLY (O_RDONLY + PROT_READ).
    // Even a compromised Non-Vital AI process cannot overwrite beam_enabled or audit_ring in SHM!
    const OncoBeamSharedState* shm = map_shared_state(false, true);
    if (!shm) {
        std::fprintf(stderr, "[ml-predictor] Failed to map shared state %s (PROT_READ)\n", kSharedMemName);
        return 1;
    }
    const int32_t my_pid = static_cast<int32_t>(getpid());

    const uint64_t cps = hw_cycles_per_sec();
#ifdef __QNX__
    slog2_buffer_t slog = init_slog2("oncobeam_ml", "conformal_ai");
#endif

    int beam_fd = open_beam_device_with_retry(shm);
    if (beam_fd == -1) {
        std::fprintf(stderr, "[ml-predictor] Could not open %s: %s\n",
                     kBeamDevicePath, std::strerror(errno));
        unmap_shared_state(const_cast<OncoBeamSharedState*>(shm), false);
        return 1;
    }

    // QNX 8.0 Runtime Least-Privilege Sandboxing: permanently revoke & lock dangerous
    // kernel abilities so the untrusted Non-Vital AI can never mount /dev/* paths,
    // acquire raw hardware I/O, attach interrupts, or escalate scheduling priority.
    uint32_t sandbox_locked = 0U;
#ifdef __QNX__
    if (procmgr_ability(
            0,
            PROCMGR_ADN_ROOT | PROCMGR_AOP_DENY | PROCMGR_AOP_LOCK | PROCMGR_AID_PATHSPACE,
            PROCMGR_ADN_ROOT | PROCMGR_AOP_DENY | PROCMGR_AOP_LOCK | PROCMGR_AID_IO,
            PROCMGR_ADN_ROOT | PROCMGR_AOP_DENY | PROCMGR_AOP_LOCK | PROCMGR_AID_INTERRUPT,
            PROCMGR_ADN_ROOT | PROCMGR_AOP_DENY | PROCMGR_AOP_LOCK | PROCMGR_AID_PRIORITY,
            PROCMGR_AID_EOL) == EOK) {
        sandbox_locked = 1U;
    } else {
        std::fprintf(stderr, "[ml-predictor] Warning: procmgr_ability() lock returned errno=%d\n", errno);
    }
    if (slog) {
        slog2f(slog, 1, SLOG2_INFO,
               "ml-predictor PID=%d online (prio %d, SHM=PROT_READ, procmgr_ability_locked=%u) -> %s",
               my_pid, kPrioMlPredictor, sandbox_locked, kBeamDevicePath);
    }
#endif

    std::printf("[ml-predictor] PID=%d connected to %s (Online NLMS + ACI, prio %d, SHM=PROT_READ, sandbox=%u)\n",
                my_pid, kBeamDevicePath, kPrioMlPredictor, sandbox_locked);
    std::fflush(stdout);

    ConformalTumorPredictor predictor;
    uint64_t last_sensor_seq = 0;
    uint32_t last_reset_seq = shm->reset_seq.load(std::memory_order_relaxed);
    uint32_t last_spoof_seq = shm->spoof_trigger_seq.load(std::memory_order_relaxed);
    uint32_t local_spoof_rem = 0U;
    uint64_t pred_seq = 0;

    while (!g_ml_stop && shm->shutdown_requested.load(std::memory_order_relaxed) == 0U) {
        const uint32_t cur_reset = shm->reset_seq.load(std::memory_order_relaxed);
        if (cur_reset != last_reset_seq) {
            last_reset_seq = cur_reset;
            local_spoof_rem = 0U;
            predictor.reset();
        }

        const uint32_t cur_spoof = shm->spoof_trigger_seq.load(std::memory_order_relaxed);
        if (cur_spoof != last_spoof_seq) {
            last_spoof_seq = cur_spoof;
            local_spoof_rem = 180U;
        }

        const uint64_t cur_seq = shm->sensor_write_seq.load(std::memory_order_acquire);
        if (cur_seq == last_sensor_seq) {
            struct timespec slp{0, 1000000L}; // 1 ms poll yield
            nanosleep(&slp, nullptr);
            continue;
        }
        last_sensor_seq = cur_seq;

        const TumorSample sample = shm->latest_sensor;
        const uint64_t t0 = hw_cycles();

        double px = 0.0, py = 0.0, q_mm = 2.5, alpha_t = 0.02, last_res = 0.0;
        predictor.update_and_predict(sample, px, py, q_mm, alpha_t, last_res);

        // Optional adversarial spoof fault injection for live demo verification
        uint32_t spoof_flag = 0U;
        if (local_spoof_rem > 0U) {
            --local_spoof_rem;
            spoof_flag = 1U;
            // Alternate impossible jump and out-of-bounds hallucination
            px = (local_spoof_rem % 2U == 0U) ? 44.5 : -43.0;
            py = (local_spoof_rem % 2U == 0U) ? -39.5 : 41.0;
            q_mm = 0.25; // Dangerously overconfident spoofed bubble -> Vital Clamp MUST catch!
        }

        const uint64_t t1 = hw_cycles();

        MlPredictionMsg msg{};
        msg.seq = ++pred_seq;
        msg.ml_pid = my_pid;
        msg.spoof_flag = spoof_flag;
        msg.sandbox_locked = sandbox_locked;
        msg.sensor_ts_ns = sample.timestamp_ns;
        msg.publish_ts_ns = monotonic_now_ns();
        msg.pred_x_mm = px;
        msg.pred_y_mm = py;
        msg.conformal_radius_mm = q_mm;
        msg.alpha_t = alpha_t;
        msg.last_residual_mm = last_res;
        msg.inference_us = cycles_to_us(t1 - t0, cps);

#ifdef __QNX__
        const int rc = devctl(beam_fd, DCMD_BEAM_ML_UPDATE, &msg, sizeof(msg), nullptr);
        if (rc != EOK) {
            close(beam_fd);
            beam_fd = open_beam_device_with_retry(shm);
            if (beam_fd == -1) break;
        }
#endif
    }

    if (beam_fd != -1) close(beam_fd);
    unmap_shared_state(const_cast<OncoBeamSharedState*>(shm), false);
    return 0;
}

} // namespace oncobeam
