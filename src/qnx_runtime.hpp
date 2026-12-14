#ifndef ONCOBEAM_QNX_RUNTIME_HPP
#define ONCOBEAM_QNX_RUNTIME_HPP

#include "oncobeam_ipc.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#ifdef __QNX__
#include <sys/neutrino.h>
#include <sys/slog2.h>
#include <sys/syspage.h>
#endif

namespace oncobeam {

inline uint64_t monotonic_now_ns() {
    struct timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<uint64_t>(ts.tv_sec) * 1000000000ULL +
           static_cast<uint64_t>(ts.tv_nsec);
}

inline uint64_t hw_cycles() {
#ifdef __QNX__
    return ClockCycles();
#else
    return monotonic_now_ns();
#endif
}

inline uint64_t hw_cycles_per_sec() {
#ifdef __QNX__
    const uint64_t cps = SYSPAGE_ENTRY(qtime)->cycles_per_sec;
    return (cps > 0ULL) ? cps : 1000000000ULL;
#else
    return 1000000000ULL;
#endif
}

inline double cycles_to_us(uint64_t delta_cycles, uint64_t cps) {
    if (cps == 0ULL) return 0.0;
    return (static_cast<double>(delta_cycles) * 1e6) / static_cast<double>(cps);
}

inline bool set_fifo_priority(int prio, const char* role_name) {
    struct sched_param sp{};
    sp.sched_priority = prio;
    if (sched_setscheduler(0, SCHED_FIFO, &sp) == -1) {
        std::fprintf(stderr, "[%s] Warning: sched_setscheduler(SCHED_FIFO, %d) failed: %s\n",
                     role_name, prio, std::strerror(errno));
        return false;
    }
    return true;
}

inline OncoBeamSharedState* map_shared_state(bool create_fresh, bool read_only) {
    if (create_fresh) {
        shm_unlink(kSharedMemName);
    }

    const int oflag = create_fresh ? (O_CREAT | O_RDWR) : (read_only ? O_RDONLY : O_RDWR);
    int fd = shm_open(kSharedMemName, oflag, 0666);
    if (fd == -1) {
        std::fprintf(stderr, "[shm] shm_open(%s) failed: %s\n",
                     kSharedMemName, std::strerror(errno));
        return nullptr;
    }

    if (create_fresh) {
        if (ftruncate(fd, static_cast<off_t>(sizeof(OncoBeamSharedState))) == -1) {
            std::fprintf(stderr, "[shm] ftruncate failed: %s\n", std::strerror(errno));
            close(fd);
            return nullptr;
        }
    }

    const int prot = read_only ? PROT_READ : (PROT_READ | PROT_WRITE);
    void* mem = mmap(nullptr, sizeof(OncoBeamSharedState), prot, MAP_SHARED, fd, 0);
    close(fd);
    if (mem == MAP_FAILED) {
        std::fprintf(stderr, "[shm] mmap failed: %s\n", std::strerror(errno));
        return nullptr;
    }

    auto* state = static_cast<OncoBeamSharedState*>(mem);
    if (create_fresh) {
        std::memset(static_cast<void*>(state), 0, sizeof(OncoBeamSharedState));
        state->magic = kSharedMemMagic;
        state->version = kSharedMemVersion;
        state->cycles_per_sec = hw_cycles_per_sec();
        state->cmd_mlc_x_mm = 4.0;
        state->cmd_mlc_y_mm = -2.6;
        state->conformal_radius_mm = 2.5;
        state->alpha_t = 0.02;
        state->interlock_state = INTERLOCK_WARMUP;
        state->beam_enabled = 0U;
    }
    return state;
}

inline void unmap_shared_state(OncoBeamSharedState* state, bool unlink_name) {
    if (state != nullptr) {
        munmap(state, sizeof(OncoBeamSharedState));
    }
    if (unlink_name) {
        shm_unlink(kSharedMemName);
    }
}

#ifdef __QNX__
inline slog2_buffer_t init_slog2(const char* buffer_set_name, const char* sub_name) {
    slog2_buffer_set_config_t cfg{};
    std::memset(&cfg, 0, sizeof(cfg));
    cfg.buffer_set_name = buffer_set_name;
    cfg.verbosity_level = SLOG2_INFO;
    cfg.num_buffers = 1;
    cfg.buffer_config[0].buffer_name = sub_name;
    cfg.buffer_config[0].num_pages = 4;

    slog2_buffer_t handles[SLOG2_MAX_BUFFERS]{};
    if (slog2_register(&cfg, handles, 0) == -1) {
        return nullptr;
    }
    slog2_set_default_buffer(handles[0]);
    return handles[0];
}
#endif

// Role entry points implemented in respective translation units
int run_beam_interlock_role();
int run_patient_sim_role();
int run_ml_predictor_role();
int run_supervisor_hmi_role(const char* self_exe_path, uint16_t http_port);

} // namespace oncobeam

#endif // ONCOBEAM_QNX_RUNTIME_HPP
