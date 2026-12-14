#include "core_engine.hpp"
#include "qnx_runtime.hpp"

#include <csignal>
#include <cstdio>
#include <cstring>
#include <errno.h>
#include <time.h>
#include <unistd.h>

namespace oncobeam {

namespace {
volatile sig_atomic_t g_sim_stop = 0;

void sim_signal_handler(int) {
    g_sim_stop = 1;
}

inline void timespec_add_ns(struct timespec& ts, uint64_t add_ns) {
    uint64_t ns = static_cast<uint64_t>(ts.tv_nsec) + add_ns;
    ts.tv_sec += static_cast<time_t>(ns / 1000000000ULL);
    ts.tv_nsec = static_cast<long>(ns % 1000000000ULL);
}
} // namespace

int run_patient_sim_role() {
    std::signal(SIGTERM, sim_signal_handler);
    std::signal(SIGINT, sim_signal_handler);

    set_fifo_priority(kPrioPatientSim, "patient-sim");

    OncoBeamSharedState* shm = map_shared_state(false, false);
    if (!shm) {
        std::fprintf(stderr, "[patient-sim] Failed to map shared state %s\n", kSharedMemName);
        return 1;
    }
    shm->sim_pid.store(static_cast<int32_t>(getpid()), std::memory_order_relaxed);

#ifdef __QNX__
    slog2_buffer_t slog = init_slog2("oncobeam_sim", "respiratory");
    if (slog) {
        slog2f(slog, 1, SLOG2_INFO, "patient-sim PID=%d started at 200 Hz (SCHED_FIFO prio %d)",
               static_cast<int>(getpid()), kPrioPatientSim);
    }
#endif

    std::printf("[patient-sim] PID=%d streaming 200 Hz respiratory kinematics (SCHED_FIFO prio %d)\n",
                static_cast<int>(getpid()), kPrioPatientSim);
    std::fflush(stdout);

    RespiratoryPhysicsEngine physics;
    uint32_t last_trig_seq = shm->scenario_trigger_seq.load(std::memory_order_relaxed);
    uint32_t last_reset_seq = shm->reset_seq.load(std::memory_order_relaxed);

    struct timespec next_ts{};
    clock_gettime(CLOCK_MONOTONIC, &next_ts);

    while (!g_sim_stop && shm->shutdown_requested.load(std::memory_order_relaxed) == 0U) {
        timespec_add_ns(next_ts, kSensorPeriodNs);
        int rc = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next_ts, nullptr);
        if (rc == EINTR) continue;

        const uint32_t cur_reset = shm->reset_seq.load(std::memory_order_relaxed);
        if (cur_reset != last_reset_seq) {
            last_reset_seq = cur_reset;
            physics.reset();
        }

        const uint32_t cur_trig = shm->scenario_trigger_seq.load(std::memory_order_relaxed);
        if (cur_trig != last_trig_seq) {
            last_trig_seq = cur_trig;
            const uint32_t req = shm->requested_scenario.load(std::memory_order_relaxed);
            physics.set_scenario(req);
#ifdef __QNX__
            if (slog) {
                slog2f(slog, 2, SLOG2_WARNING, "Respiratory scenario switched -> %s", scenario_name(req));
            }
#endif
        }

        const uint64_t now_ns = monotonic_now_ns();
        const TumorSample sample = physics.step(now_ns, 0.005, shm->cmd_mlc_x_mm, shm->cmd_mlc_y_mm);

        const uint32_t slot = static_cast<uint32_t>(sample.seq % kSensorHistorySize);
        shm->sensor_ring[slot] = sample;
        shm->latest_sensor = sample;
        shm->sensor_write_seq.store(sample.seq, std::memory_order_release);
    }

    unmap_shared_state(shm, false);
    return 0;
}

} // namespace oncobeam
