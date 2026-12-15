#include "core_engine.hpp"
#include "qnx_runtime.hpp"

#include <algorithm>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstring>

#ifdef __QNX__
#include <sys/dispatch.h>
#include <sys/iofunc.h>
#include <sys/neutrino.h>
#include <sys/resmgr.h>
#include <sys/siginfo.h>
#endif

namespace oncobeam {

#ifdef __QNX__
namespace {

struct InterlockRuntime {
    OncoBeamSharedState* shm = nullptr;
    VitalInterlockEngine engine;
    slog2_buffer_t       slog = nullptr;
    uint64_t             cps = 1000000000ULL;
    uint64_t             prev_tick_cycles = 0;
    double               jitter_sum_us = 0.0;
    uint32_t             last_reset_seq = 0;
    bool                 should_exit = false;
};

InterlockRuntime g_rt;
volatile sig_atomic_t g_sig_stop = 0;

void handle_signal(int) {
    g_sig_stop = 1;
}

void log_vital(uint32_t severity, uint32_t code, const char* msg) {
    const uint64_t now_ns = monotonic_now_ns();
    append_audit_event(g_rt.shm, now_ns, severity, code, msg);
    if (g_rt.slog != nullptr) {
        const uint8_t qnx_sev = (severity >= 2U) ? SLOG2_CRITICAL
                              : (severity == 1U) ? SLOG2_WARNING
                                                 : SLOG2_INFO;
        slog2f(g_rt.slog, static_cast<uint16_t>(code), qnx_sev, "%s", msg);
    }
}

void update_jitter_p99(OncoBeamSharedState* shm) {
    const uint32_t n = (shm->vital_ticks < kJitterRingSize)
                           ? static_cast<uint32_t>(shm->vital_ticks)
                           : kJitterRingSize;
    if (n == 0U) return;
    float sorted[kJitterRingSize];
    for (uint32_t i = 0; i < n; ++i) sorted[i] = shm->jitter_ring_us[i];
    std::sort(sorted, sorted + n);
    uint32_t idx = static_cast<uint32_t>(0.99 * static_cast<double>(n - 1));
    if (idx >= n) idx = n - 1;
    shm->p99_jitter_us = static_cast<double>(sorted[idx]);
}

// ============================================================================
// QNX 8.0 500 Hz Hard-Real-Time Kernel Timer Pulse Handler (Priority 60)
// ============================================================================
int timer_pulse_cb(message_context_t* /*ctp*/, int /*code*/, unsigned /*flags*/, void* /*handle*/) {
    OncoBeamSharedState* shm = g_rt.shm;
    if (!shm || g_sig_stop || shm->shutdown_requested.load(std::memory_order_relaxed) != 0U) {
        g_rt.should_exit = true;
        return 0;
    }

    const uint64_t tick_start_cycles = hw_cycles();
    const uint64_t now_ns = monotonic_now_ns();

    // Handle clinician session reset cleanly inside vital domain
    const uint32_t req_reset = shm->reset_seq.load(std::memory_order_relaxed);
    if (req_reset != g_rt.last_reset_seq) {
        g_rt.last_reset_seq = req_reset;
        g_rt.engine.reset();
        shm->tumor_dose_gy = 0.0;
        shm->healthy_dose_gy = 0.0;
        shm->naive_healthy_dose_gy = 0.0;
        shm->total_trips = 0;
        shm->conformal_trips = 0;
        shm->watchdog_trips = 0;
        shm->plausibility_trips = 0;
        shm->beam_on_ticks = 0;
        shm->beam_gated_ticks = 0;
        shm->conformal_covered_count = 0;
        shm->conformal_total_count = 0;
        shm->max_jitter_us = 0.0;
        shm->deadline_misses = 0;
        g_rt.jitter_sum_us = 0.0;
        log_vital(0U, 200U, "CLINICAL_SESSION_RESET: Dose & interlock counters cleared");
    }

    // Measure true QNX hardware-cycle timer jitter vs nominal 2,000.0 us period
    double period_us = 2000.0;
    if (g_rt.prev_tick_cycles != 0ULL && tick_start_cycles >= g_rt.prev_tick_cycles) {
        period_us = cycles_to_us(tick_start_cycles - g_rt.prev_tick_cycles, g_rt.cps);
        const double jitter_us = std::fabs(period_us - 2000.0);
        ++shm->vital_ticks;
        shm->last_jitter_us = jitter_us;
        if (jitter_us > shm->max_jitter_us && shm->vital_ticks > 5ULL) {
            shm->max_jitter_us = jitter_us;
        }
        g_rt.jitter_sum_us += jitter_us;
        shm->avg_jitter_us = g_rt.jitter_sum_us / static_cast<double>(shm->vital_ticks);

        const uint32_t jidx = shm->jitter_write_idx % kJitterRingSize;
        shm->jitter_ring_us[jidx] = static_cast<float>(jitter_us);
        shm->jitter_write_idx = (shm->jitter_write_idx + 1U) % kJitterRingSize;
        if ((shm->vital_ticks & 31ULL) == 0ULL) {
            update_jitter_p99(shm);
        }
    }
    g_rt.prev_tick_cycles = tick_start_cycles;

    // Execute IEC 62304 Vital Safety Arbiter
    const InterlockDecision dec = g_rt.engine.evaluate_tick(shm, now_ns, 0.002);
    const uint64_t eval_end_cycles = hw_cycles();
    const double eval_us = cycles_to_us(eval_end_cycles - tick_start_cycles, g_rt.cps);

    // Count hard safety deadline miss if vital WCET exceeds 2 ms slot or loop overruns 5 ms sensor frame
    if (shm->vital_ticks > 5ULL && (eval_us > 2000.0 || period_us > 5000.0)) {
        ++shm->deadline_misses;
    }

    if (dec.newly_tripped) {
        shm->last_trip_latency_us = eval_us;
        if (eval_us > shm->max_trip_latency_us) {
            shm->max_trip_latency_us = eval_us;
        }
    }

    if (dec.state_changed) {
        char msg[96];
        if (dec.beam_enabled) {
            std::snprintf(msg, sizeof(msg),
                          "BEAM_ON: Conformal bubble %.2fmm inside %.1fmm PTV margin",
                          shm->conformal_radius_mm, kPtvMarginMm);
            log_vital(0U, 10U, msg);
        } else if (dec.state == INTERLOCK_CONFORMAL_MARGIN) {
            std::snprintf(msg, sizeof(msg),
                          "CUTOFF [%.1fus]: Conformal margin %.2fmm > %.1fmm PTV (cough/drift)",
                          eval_us, dec.margin_used_mm, kPtvMarginMm);
            log_vital(2U, 21U, msg);
        } else if (dec.state == INTERLOCK_DEADMAN_WATCHDOG) {
            std::snprintf(msg, sizeof(msg),
                          "CUTOFF [%.1fus]: Dead-Man Watchdog! ML process silent >25ms",
                          eval_us);
            log_vital(2U, 22U, msg);
        } else if (dec.state == INTERLOCK_PLAUSIBILITY_CLAMP) {
            std::snprintf(msg, sizeof(msg),
                          "CUTOFF [%.1fus]: Adversarial/corrupt AI coordinate clamped!",
                          eval_us);
            log_vital(2U, 23U, msg);
        } else if (dec.state == INTERLOCK_DOSE_COMPLETE) {
            std::snprintf(msg, sizeof(msg),
                          "DOSE_COMPLETE: Prescribed %.2f Gy reached; healthy=%.4f Gy",
                          shm->tumor_dose_gy, shm->healthy_dose_gy);
            log_vital(0U, 30U, msg);
        } else if (dec.state == INTERLOCK_MANUAL_HOLD) {
            log_vital(1U, 31U, "MANUAL_HOLD: Clinician beam pause engaged");
        }
    }

    shm->state_gen.fetch_add(1ULL, std::memory_order_release);
    return 0;
}

// ============================================================================
// POSIX io_read Handler — Enables `cat /dev/linac/beam` Right in QNX Shell!
// ============================================================================
int io_read_handler(resmgr_context_t* ctp, io_read_t* msg, RESMGR_OCB_T* ocb_raw) {
    auto* ocb = static_cast<iofunc_ocb_t*>(ocb_raw);
    int nonblock = 0;
    int status = iofunc_read_verify(ctp, msg, ocb, &nonblock);
    if (status != EOK) {
        return status;
    }
    if ((msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) {
        return ENOSYS;
    }

    OncoBeamSharedState* shm = g_rt.shm;
    char chain_hex[65];
    if (shm) {
        sha256_to_hex(shm->audit_chain_hash, chain_hex);
    } else {
        std::memset(chain_hex, '0', 64);
        chain_hex[64] = '\0';
    }
    char buf[896];
    const int n = std::snprintf(
        buf, sizeof(buf),
        "{\"device\":\"%s\",\"pid\":%d,\"priority\":%d,\"beam_enabled\":%s,"
        "\"interlock_state\":\"%s\",\"tumor_dose_gy\":%.4f,\"healthy_dose_gy\":%.4f,"
        "\"naive_healthy_prevented_gy\":%.4f,\"conformal_radius_mm\":%.2f,"
        "\"tracking_error_mm\":%.2f,\"vital_ticks\":%llu,\"deadline_misses\":%llu,"
        "\"last_jitter_us\":%.2f,\"p99_jitter_us\":%.2f,\"last_trip_latency_us\":%.2f,"
        "\"total_trips\":%llu,\"vital_mlock\":%s,\"ml_sandbox_locked\":%s,"
        "\"audit_chain_sha256\":\"%s\"}\n",
        kBeamDevicePath,
        static_cast<int>(getpid()),
        kPrioInterlockVital,
        (shm && shm->beam_enabled) ? "true" : "false",
        shm ? interlock_state_name(shm->interlock_state) : "UNINIT",
        shm ? shm->tumor_dose_gy : 0.0,
        shm ? shm->healthy_dose_gy : 0.0,
        shm ? shm->naive_healthy_dose_gy : 0.0,
        shm ? shm->conformal_radius_mm : 0.0,
        shm ? shm->tracking_error_mm : 0.0,
        static_cast<unsigned long long>(shm ? shm->vital_ticks : 0ULL),
        static_cast<unsigned long long>(shm ? shm->deadline_misses : 0ULL),
        shm ? shm->last_jitter_us : 0.0,
        shm ? shm->p99_jitter_us : 0.0,
        shm ? shm->last_trip_latency_us : 0.0,
        static_cast<unsigned long long>(shm ? shm->total_trips : 0ULL),
        (shm && shm->vital_mlock_active.load(std::memory_order_relaxed)) ? "true" : "false",
        (shm && shm->ml_sandbox_locked.load(std::memory_order_relaxed)) ? "true" : "false",
        chain_hex);

    if (n <= 0) {
        _IO_SET_READ_NBYTES(ctp, 0);
        return _RESMGR_NPARTS(0);
    }

    const size_t total_len = (static_cast<size_t>(n) >= sizeof(buf))
                                 ? (sizeof(buf) - 1U)
                                 : static_cast<size_t>(n);
    if (ocb->offset < 0 || static_cast<size_t>(ocb->offset) >= total_len) {
        _IO_SET_READ_NBYTES(ctp, 0);
        return _RESMGR_NPARTS(0);
    }

    const size_t nleft = total_len - static_cast<size_t>(ocb->offset);
    const size_t nbytes = std::min(nleft, static_cast<size_t>(msg->i.nbytes));
    MsgReply(ctp->rcvid, static_cast<int>(nbytes), buf + ocb->offset, nbytes);
    ocb->offset += static_cast<off_t>(nbytes);
    return _RESMGR_NOREPLY;
}

// ============================================================================
// QNX Native io_devctl Handler — Receives Predictions & Control Commands
// ============================================================================
int io_devctl_handler(resmgr_context_t* ctp, io_devctl_t* msg, RESMGR_OCB_T* ocb_raw) {
    auto* ocb = static_cast<iofunc_ocb_t*>(ocb_raw);
    int status = iofunc_devctl_default(ctp, msg, ocb);
    if (status != _RESMGR_DEFAULT) {
        return status;
    }

    OncoBeamSharedState* shm = g_rt.shm;
    void* payload = _DEVCTL_DATA(msg->i);
    size_t reply_bytes = 0;

    switch (msg->i.dcmd) {
        case DCMD_BEAM_ML_UPDATE: {
            if (msg->i.nbytes < sizeof(MlPredictionMsg)) {
                return EINVAL;
            }
            const uint64_t t0 = hw_cycles();
            auto* req = static_cast<MlPredictionMsg*>(payload);
            bool plausibility_fault = false;
            g_rt.engine.ingest_ml_prediction(shm, *req, monotonic_now_ns(), plausibility_fault);

            if (plausibility_fault) {
                const uint64_t t1 = hw_cycles();
                const double lat_us = cycles_to_us(t1 - t0, g_rt.cps);
                shm->beam_enabled = 0U;
                shm->interlock_state = INTERLOCK_PLAUSIBILITY_CLAMP;
                shm->last_trip_latency_us = lat_us;
                if (lat_us > shm->max_trip_latency_us) shm->max_trip_latency_us = lat_us;
            }

            req->interlock_state = shm->interlock_state;
            req->beam_enabled = shm->beam_enabled;
            req->last_trip_latency_us = shm->last_trip_latency_us;
            reply_bytes = sizeof(MlPredictionMsg);
            break;
        }

        case DCMD_BEAM_FAULT_CMD: {
            if (msg->i.nbytes < sizeof(FaultCmdMsg)) {
                return EINVAL;
            }
            const auto* cmd = static_cast<const FaultCmdMsg*>(payload);
            char amsg[96];
            switch (cmd->cmd) {
                case FAULT_CMD_COUGH:
                    log_vital(1U, 101U, "FAULT_INJECT: Patient Cough triggered (18mm jolt)");
                    break;
                case FAULT_CMD_BASELINE_SHIFT:
                    log_vital(1U, 102U, "FAULT_INJECT: 6.8mm Diaphragm Baseline Shift");
                    break;
                case FAULT_CMD_RAPID_SHALLOW:
                    log_vital(1U, 103U, "FAULT_INJECT: Rapid Shallow Breathing (28.8 bpm)");
                    break;
                case FAULT_CMD_NORMAL:
                    shm->manual_hold.store(0U, std::memory_order_relaxed);
                    log_vital(0U, 100U, "SCENARIO: Returned to Normal Breathing");
                    break;
                case FAULT_CMD_AI_SPOOF:
                    log_vital(2U, 104U, "FAULT_INJECT: Adversarial AI Spoof (fake 0.25mm bubble)");
                    break;
                case FAULT_CMD_KILL_ML:
                    std::snprintf(amsg, sizeof(amsg),
                                  "FAULT_INJECT: Real SIGKILL (kill -9) sent to ml-predictor PID=%u",
                                  cmd->param);
                    log_vital(2U, 105U, amsg);
                    break;
                case FAULT_CMD_CPU_STORM_TOGGLE:
                    log_vital(1U, 106U,
                              cmd->param ? "CHAOS: CPU Stress Storm STARTED (Prio 8 vs Vital Prio 60)"
                                         : "CHAOS: CPU Stress Storm STOPPED");
                    break;
                case FAULT_CMD_LOG_HA_RECOVERY:
                    std::snprintf(amsg, sizeof(amsg),
                                  "HA_RECOVERY #%u: Respawned ml-predictor PID=%u (Vital OK)",
                                  shm->ml_restart_count.load(std::memory_order_relaxed),
                                  cmd->param);
                    log_vital(1U, 110U, amsg);
                    break;
                case FAULT_CMD_MANUAL_HOLD:
                    shm->manual_hold.store(1U, std::memory_order_relaxed);
                    break;
                case FAULT_CMD_RESUME:
                    shm->manual_hold.store(0U, std::memory_order_relaxed);
                    break;
                case FAULT_CMD_RESET_SESSION:
                    shm->manual_hold.store(0U, std::memory_order_relaxed);
                    shm->reset_seq.fetch_add(1U, std::memory_order_relaxed);
                    break;
                default:
                    break;
            }
            reply_bytes = 0;
            break;
        }

        case DCMD_BEAM_GET_STATUS: {
            if (msg->i.nbytes < sizeof(BeamStatusReply)) {
                return EINVAL;
            }
            auto* rep = static_cast<BeamStatusReply*>(payload);
            rep->beam_enabled = shm->beam_enabled;
            rep->interlock_state = shm->interlock_state;
            rep->vital_ticks = shm->vital_ticks;
            rep->deadline_misses = shm->deadline_misses;
            rep->tumor_dose_gy = shm->tumor_dose_gy;
            rep->healthy_dose_gy = shm->healthy_dose_gy;
            rep->naive_healthy_dose_gy = shm->naive_healthy_dose_gy;
            rep->last_jitter_us = shm->last_jitter_us;
            rep->max_jitter_us = shm->max_jitter_us;
            rep->last_trip_latency_us = shm->last_trip_latency_us;
            reply_bytes = sizeof(BeamStatusReply);
            break;
        }

        default:
            return ENOTTY;
    }

    std::memset(&msg->o, 0, sizeof(msg->o));
    msg->o.ret_val = EOK;
    msg->o.nbytes = static_cast<int32_t>(reply_bytes);
    return _RESMGR_PTR(ctp, &msg->o, sizeof(msg->o) + reply_bytes);
}

} // namespace

int run_beam_interlock_role() {
    std::signal(SIGTERM, handle_signal);
    std::signal(SIGINT, handle_signal);

    // Elevate to highest clinical safety priority (SCHED_FIFO 60) and lock all
    // virtual pages in physical RAM to eliminate page-fault latency jitter.
    set_fifo_priority(kPrioInterlockVital, "beam-interlock");
    const bool mlock_ok = (mlockall(MCL_CURRENT | MCL_FUTURE) == 0);
    if (!mlock_ok) {
        std::fprintf(stderr, "[beam-interlock] Warning: mlockall() failed: %s\n", std::strerror(errno));
    }

    g_rt = InterlockRuntime{};
    g_rt.cps = hw_cycles_per_sec();
    g_rt.slog = init_slog2("oncobeam_vital", "interlock");
    g_rt.shm = map_shared_state(false, false);
    if (!g_rt.shm) {
        std::fprintf(stderr, "[beam-interlock] Failed to map shared state %s\n", kSharedMemName);
        return 1;
    }
    g_rt.shm->interlock_pid.store(static_cast<int32_t>(getpid()), std::memory_order_relaxed);
    g_rt.shm->vital_mlock_active.store(mlock_ok ? 1U : 0U, std::memory_order_relaxed);
    g_rt.shm->cycles_per_sec = g_rt.cps;

    // Create a fixed-priority QNX channel so lower-priority AI/HMI clients cannot
    // pull beam-interlock down from SCHED_FIFO Priority 60 via priority floating.
    const int chid = ChannelCreate(_NTO_CHF_FIXED_PRIORITY | _NTO_CHF_UNBLOCK | _NTO_CHF_DISCONNECT);
    dispatch_t* dpp = (chid != -1) ? dispatch_create_channel(chid, 0) : nullptr;
    if (!dpp) {
        if (chid != -1) ChannelDestroy(chid);
        std::fprintf(stderr, "[beam-interlock] dispatch_create_channel failed: %s\n", std::strerror(errno));
        unmap_shared_state(g_rt.shm, false);
        return 1;
    }

    resmgr_attr_t resmgr_attr{};
    std::memset(&resmgr_attr, 0, sizeof(resmgr_attr));
    resmgr_attr.nparts_max = 2;
    resmgr_attr.msg_max_size = 4096;

    resmgr_connect_funcs_t connect_funcs{};
    resmgr_io_funcs_t io_funcs{};
    iofunc_func_init(_RESMGR_CONNECT_NFUNCS, &connect_funcs,
                     _RESMGR_IO_NFUNCS, &io_funcs);
    io_funcs.read = io_read_handler;
    io_funcs.devctl = io_devctl_handler;

    iofunc_attr_t attr{};
    iofunc_attr_init(&attr, S_IFNAM | 0666, nullptr, nullptr);

    const int res_id = resmgr_attach(dpp, &resmgr_attr, kBeamDevicePath,
                                     _FTYPE_ANY, 0, &connect_funcs, &io_funcs, &attr);
    if (res_id == -1) {
        std::fprintf(stderr, "[beam-interlock] resmgr_attach(%s) failed: %s\n",
                     kBeamDevicePath, std::strerror(errno));
        dispatch_destroy(dpp);
        unmap_shared_state(g_rt.shm, false);
        return 1;
    }

    // Attach 500 Hz periodic kernel timer pulse directly onto the resource manager dispatch loop
    const int pulse_code = pulse_attach(dpp, MSG_FLAG_ALLOC_PULSE, 0, timer_pulse_cb, nullptr);
    const int side_coid = message_connect(dpp, MSG_FLAG_SIDE_CHANNEL);
    if (pulse_code == -1 || side_coid == -1) {
        std::fprintf(stderr, "[beam-interlock] Failed to attach timer pulse: %s\n", std::strerror(errno));
        resmgr_detach(dpp, res_id, 0);
        dispatch_destroy(dpp);
        unmap_shared_state(g_rt.shm, false);
        return 1;
    }

    struct sigevent ev{};
    SIGEV_PULSE_INIT(&ev, side_coid, kPrioInterlockVital, pulse_code, 0);

    timer_t tid{};
    if (timer_create(CLOCK_MONOTONIC, &ev, &tid) == -1) {
        std::fprintf(stderr, "[beam-interlock] timer_create failed: %s\n", std::strerror(errno));
        ConnectDetach(side_coid);
        resmgr_detach(dpp, res_id, 0);
        dispatch_destroy(dpp);
        unmap_shared_state(g_rt.shm, false);
        return 1;
    }

    struct itimerspec it{};
    it.it_value.tv_sec = 0;
    it.it_value.tv_nsec = static_cast<long>(kInterlockPeriodNs);
    it.it_interval.tv_sec = 0;
    it.it_interval.tv_nsec = static_cast<long>(kInterlockPeriodNs);
    timer_settime(tid, 0, &it, nullptr);

    log_vital(0U, 1U, "VITAL_ONLINE: /dev/linac/beam mounted at 500 Hz (SCHED_FIFO Prio 60, FIXED_PRIORITY)");
    std::printf("[beam-interlock] PID=%d mounted %s at 500 Hz (SCHED_FIFO prio %d, FIXED_PRIORITY)\n",
                static_cast<int>(getpid()), kBeamDevicePath, kPrioInterlockVital);
    std::fflush(stdout);

    dispatch_context_t* ctp = dispatch_context_alloc(dpp);
    while (!g_rt.should_exit && !g_sig_stop) {
        dispatch_context_t* rctp = dispatch_block(ctp);
        if (rctp == nullptr) {
            if (errno == EINTR) continue;
            break;
        }
        ctp = rctp;
        dispatch_handler(ctp);
    }

    // Fail-safe beam shutdown on exit
    if (g_rt.shm) {
        g_rt.shm->beam_enabled = 0U;
        g_rt.shm->interlock_state = INTERLOCK_MANUAL_HOLD;
        log_vital(1U, 99U, "VITAL_SHUTDOWN: /dev/linac/beam safely latched OFF");
    }

    timer_delete(tid);
    ConnectDetach(side_coid);
    dispatch_context_free(ctp);
    resmgr_detach(dpp, res_id, 0);
    dispatch_destroy(dpp);
    unmap_shared_state(g_rt.shm, false);
    return 0;
}

#else
int run_beam_interlock_role() {
    std::fprintf(stderr, "[beam-interlock] Requires QNX Neutrino OS 8.0 target.\n");
    return 1;
}
#endif

} // namespace oncobeam
