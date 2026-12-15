#ifndef ONCOBEAM_IPC_HPP
#define ONCOBEAM_IPC_HPP

#include <atomic>
#include <cstdint>

#ifdef __QNX__
#include <devctl.h>
#endif

namespace oncobeam {

// ============================================================================
// System Constants & Clinical Safety Parameters (IEC 62304 Class C Model)
// ============================================================================
constexpr const char* kBeamDevicePath      = "/dev/linac/beam";
constexpr const char* kSharedMemName       = "/oncobeam_shm";
constexpr uint32_t    kSharedMemMagic      = 0x4F4E434F; // "ONCO"
constexpr uint32_t    kSharedMemVersion    = 1;
constexpr uint16_t    kDefaultHttpPort     = 8080;

// Real-Time Timing Contracts
constexpr uint32_t    kInterlockFreqHz     = 500;          // 2.0 ms period
constexpr uint64_t    kInterlockPeriodNs   = 2000000ULL;   // 2,000,000 ns
constexpr uint32_t    kSensorFreqHz        = 200;          // 5.0 ms period
constexpr uint64_t    kSensorPeriodNs      = 5000000ULL;   // 5,000,000 ns
constexpr uint64_t    kDeadmanTimeoutNs    = 25000000ULL;  // 25 ms dead-man cutoff
constexpr double      kMlcLookaheadSec     = 0.120;        // 120 ms robotic MLC lag

// Clinical Radiotherapy Safety Envelope
constexpr double      kPtvMarginMm         = 3.4;          // Planning Target Volume margin (mm)
constexpr double      kTumorRadiusMm       = 8.5;          // Gross Tumor Volume radius (mm)
constexpr double      kBeamApertureRadiusMm= 10.5;         // MLC aperture radius (mm)
constexpr double      kMaxPhysVelMmPerSec  = 85.0;         // Max plausible tumor speed (mm/s)
constexpr double      kMaxCoordBoundMm     = 32.0;         // Physical thoracic bounding box (mm)
constexpr double      kPrescribedDoseGy    = 2.00;         // SBRT fraction dose target (Gy)
constexpr double      kDoseRateGyPerSec    = 0.045;        // Clinical dose rate (Gy/s)

// QNX SCHED_FIFO Priority Hierarchy (Microkernel Temporal Isolation)
constexpr int         kPrioInterlockVital  = 60;           // Highest: Vital /dev/linac/beam RM
constexpr int         kPrioPatientSim      = 35;           // Medium-High: 200 Hz sensor physics
constexpr int         kPrioMlPredictor     = 20;           // Medium-Low: Non-vital Conformal AI
constexpr int         kPrioSupervisorHmi   = 10;           // Low: Process monitor + HTTP HMI
constexpr int         kPrioCpuStorm        = 8;            // Lowest: Chaos load generator

// Ring Buffer Sizes (Power of 2 for zero-division masking)
constexpr uint32_t    kSensorHistorySize   = 64;
constexpr uint32_t    kJitterRingSize      = 128;
constexpr uint32_t    kAuditRingSize       = 32;
constexpr uint32_t    kSha256Bytes         = 32;  // FIPS 180-4 SHA-256 digest size

// ============================================================================
// Enumerations
// ============================================================================
enum PatientScenario : uint32_t {
    SCENARIO_NORMAL         = 0,
    SCENARIO_COUGH          = 1,
    SCENARIO_BASELINE_SHIFT = 2,
    SCENARIO_RAPID_SHALLOW  = 3
};

enum InterlockState : uint32_t {
    INTERLOCK_BEAM_ON            = 0,
    INTERLOCK_CONFORMAL_MARGIN   = 1,
    INTERLOCK_DEADMAN_WATCHDOG   = 2,
    INTERLOCK_PLAUSIBILITY_CLAMP = 3,
    INTERLOCK_DOSE_COMPLETE      = 4,
    INTERLOCK_MANUAL_HOLD        = 5,
    INTERLOCK_WARMUP             = 6
};

enum FaultCommandType : uint32_t {
    FAULT_CMD_NONE            = 0,
    FAULT_CMD_NORMAL          = 1,
    FAULT_CMD_COUGH           = 2,
    FAULT_CMD_BASELINE_SHIFT  = 3,
    FAULT_CMD_RAPID_SHALLOW   = 4,
    FAULT_CMD_AI_SPOOF        = 5,
    FAULT_CMD_KILL_ML         = 6,
    FAULT_CMD_CPU_STORM_TOGGLE= 7,
    FAULT_CMD_MANUAL_HOLD     = 8,
    FAULT_CMD_RESUME          = 9,
    FAULT_CMD_RESET_SESSION   = 10,
    FAULT_CMD_LOG_HA_RECOVERY = 11
};

inline const char* scenario_name(uint32_t s) {
    switch (s) {
        case SCENARIO_NORMAL:         return "NORMAL_BREATHING";
        case SCENARIO_COUGH:          return "PATIENT_COUGH";
        case SCENARIO_BASELINE_SHIFT: return "BASELINE_SHIFT";
        case SCENARIO_RAPID_SHALLOW:  return "RAPID_SHALLOW";
        default:                      return "UNKNOWN";
    }
}

inline const char* interlock_state_name(uint32_t st) {
    switch (st) {
        case INTERLOCK_BEAM_ON:            return "BEAM_ON";
        case INTERLOCK_CONFORMAL_MARGIN:   return "TRIP_CONFORMAL_MARGIN";
        case INTERLOCK_DEADMAN_WATCHDOG:   return "TRIP_DEADMAN_WATCHDOG";
        case INTERLOCK_PLAUSIBILITY_CLAMP: return "TRIP_PLAUSIBILITY_CLAMP";
        case INTERLOCK_DOSE_COMPLETE:      return "DOSE_COMPLETE";
        case INTERLOCK_MANUAL_HOLD:        return "MANUAL_HOLD";
        case INTERLOCK_WARMUP:             return "WARMUP_CALIBRATING";
        default:                           return "UNKNOWN";
    }
}

// ============================================================================
// IPC Payloads (Fixed-Size POD Structs for Zero-Copy SHM & QNX devctl())
// ============================================================================
struct TumorSample {
    uint64_t seq;
    uint64_t timestamp_ns;
    double   sim_time_sec;
    double   true_x_mm;
    double   true_y_mm;
    double   mlc_x_mm;          // Actual mechanical collimator position (lagged)
    double   mlc_y_mm;
    double   breath_phase_rad;
    double   diaphragm_mm;
    uint32_t scenario;
    uint32_t cough_active;
};

struct MlPredictionMsg {
    // Client -> Server (ML Predictor -> Vital Interlock /dev/linac/beam)
    uint64_t seq;
    int32_t  ml_pid;
    uint32_t spoof_flag;
    uint32_t sandbox_locked;       // 1 if procmgr_ability() & PROT_READ SHM active
    uint64_t sensor_ts_ns;
    uint64_t publish_ts_ns;
    double   pred_x_mm;
    double   pred_y_mm;
    double   conformal_radius_mm;  // Dynamic 99% ACI safety bubble radius
    double   alpha_t;              // Adaptive miscoverage level
    double   last_residual_mm;     // Realized prediction error
    double   inference_us;         // Measured via QNX ClockCycles()

    // Server -> Client Reply (Bidirectional __DIOTF)
    uint32_t interlock_state;
    uint32_t beam_enabled;
    double   last_trip_latency_us;
};

struct FaultCmdMsg {
    uint32_t cmd;
    uint32_t param;
};

struct BeamStatusReply {
    uint32_t beam_enabled;
    uint32_t interlock_state;
    uint64_t vital_ticks;
    uint64_t deadline_misses;
    double   tumor_dose_gy;
    double   healthy_dose_gy;
    double   naive_healthy_dose_gy;
    double   last_jitter_us;
    double   max_jitter_us;
    double   last_trip_latency_us;
};

struct AuditEvent {
    uint64_t seq;
    uint64_t timestamp_ns;
    uint8_t  prev_hash[kSha256Bytes];
    uint8_t  hash[kSha256Bytes];
    uint32_t severity;          // 0=INFO, 1=WARN, 2=CRITICAL
    uint32_t event_code;
    char     message[96];
};

// ============================================================================
// POSIX Shared Memory Arena (/oncobeam_shm)
// ============================================================================
struct OncoBeamSharedState {
    uint32_t magic;
    uint32_t version;
    std::atomic<uint64_t> state_gen;       // Incremented on updates

    // Process Supervision Table (Visible Live in Console & pidin)
    std::atomic<int32_t>  supervisor_pid;
    std::atomic<int32_t>  interlock_pid;
    std::atomic<int32_t>  sim_pid;
    std::atomic<int32_t>  ml_pid;
    std::atomic<uint32_t> ml_restart_count;
    std::atomic<uint32_t> ml_sandbox_locked;    // Non-Vital AI: PROT_READ SHM + procmgr_ability locked
    std::atomic<uint32_t> vital_mlock_active;   // Vital Interlock: mlockall(MCL_CURRENT|MCL_FUTURE)
    double                last_ml_recovery_ms;

    // Control & Fault Injection Flags (Written by HMI/Supervisor, Read-Only in ML)
    std::atomic<uint32_t> shutdown_requested;
    std::atomic<uint32_t> requested_scenario;
    std::atomic<uint32_t> scenario_trigger_seq;
    std::atomic<uint32_t> spoof_trigger_seq;    // Monotonic trigger read via PROT_READ by ml-predictor
    std::atomic<uint32_t> manual_hold;
    std::atomic<uint32_t> reset_seq;
    std::atomic<uint32_t> kill_ml_seq;
    std::atomic<uint32_t> cpu_storm_active;

    // 200 Hz Sensor Stream (Written by patient-sim, Read zero-copy by ml-predictor & beam-interlock)
    std::atomic<uint64_t> sensor_write_seq;
    TumorSample           latest_sensor;
    TumorSample           sensor_ring[kSensorHistorySize];

    // MLC Target Command (Written by beam-interlock, Read by patient-sim mechanical lag model)
    double                cmd_mlc_x_mm;
    double                cmd_mlc_y_mm;

    // Latest Conformal AI State (Written by beam-interlock on devctl receipt)
    uint64_t              ml_seq;
    uint64_t              ml_last_rx_ns;
    double                pred_x_mm;
    double                pred_y_mm;
    double                conformal_radius_mm;
    double                alpha_t;
    double                last_residual_mm;
    double                ml_inference_us;
    uint32_t              ml_spoof_active;
    uint32_t              ml_alive;

    // Vital Interlock State & Clinical Dose Counters (Owned Exclusively by beam-interlock Prio 60)
    uint32_t              beam_enabled;
    uint32_t              interlock_state;
    uint64_t              total_trips;
    uint64_t              conformal_trips;
    uint64_t              watchdog_trips;
    uint64_t              plausibility_trips;
    double                last_trip_latency_us;
    double                max_trip_latency_us;
    double                tracking_error_mm;
    double                conformal_margin_used_mm;
    double                tumor_dose_gy;
    double                healthy_dose_gy;
    double                naive_healthy_dose_gy;   // Parallel baseline: what unprotected AI would harm
    uint64_t              beam_on_ticks;
    uint64_t              beam_gated_ticks;
    uint64_t              conformal_covered_count;
    uint64_t              conformal_total_count;

    // Hardware-Cycle Real-Time Telemetry (ClockCycles() on QNX 8.0)
    uint64_t              cycles_per_sec;
    uint64_t              vital_ticks;
    uint64_t              deadline_misses;
    double                last_jitter_us;
    double                avg_jitter_us;
    double                p99_jitter_us;
    double                max_jitter_us;
    uint32_t              jitter_write_idx;
    float                 jitter_ring_us[kJitterRingSize];

    // Cryptographic SHA-256 Chained Clinical Audit Trail (Mirrors slog2 entries)
    uint64_t              audit_seq;
    uint8_t               audit_chain_hash[kSha256Bytes];
    uint32_t              audit_write_idx;
    AuditEvent            audit_ring[kAuditRingSize];
};

// ============================================================================
// QNX 8.0 Native devctl() Commands on /dev/linac/beam
// ============================================================================
#ifdef __QNX__
#define DCMD_BEAM_ML_UPDATE   __DIOTF(_DCMD_MISC, 0x41, oncobeam::MlPredictionMsg)
#define DCMD_BEAM_FAULT_CMD   __DIOT(_DCMD_MISC,  0x42, oncobeam::FaultCmdMsg)
#define DCMD_BEAM_GET_STATUS  __DIOF(_DCMD_MISC,  0x43, oncobeam::BeamStatusReply)
#endif

} // namespace oncobeam

#endif // ONCOBEAM_IPC_HPP
