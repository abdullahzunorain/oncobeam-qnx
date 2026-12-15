#ifndef ONCOBEAM_CORE_ENGINE_HPP
#define ONCOBEAM_CORE_ENGINE_HPP

#include "oncobeam_ipc.hpp"
#include <cstddef>
#include <cstdint>

namespace oncobeam {

// ============================================================================
// Cryptographic FIPS 180-4 SHA-256 Clinical Audit Chain Helper (Zero-Alloc)
// ============================================================================
void sha256_bytes(const void* data, size_t len, uint8_t out_digest[kSha256Bytes]);
void sha256_to_hex(const uint8_t digest[kSha256Bytes], char out_hex[65]);

void compute_audit_sha256(const uint8_t prev_hash[kSha256Bytes],
                          uint64_t seq,
                          uint64_t timestamp_ns,
                          uint32_t severity,
                          uint32_t event_code,
                          const char* message,
                          uint8_t out_hash[kSha256Bytes]);

void append_audit_event(OncoBeamSharedState* shm,
                        uint64_t timestamp_ns,
                        uint32_t severity,
                        uint32_t event_code,
                        const char* message);

bool verify_audit_chain(const OncoBeamSharedState* shm, uint32_t* verified_count = nullptr);

// ============================================================================
// 200 Hz Thoracic Tumor & Robotic MLC Physics Simulator
// ============================================================================
class RespiratoryPhysicsEngine {
public:
    static constexpr uint32_t kMlcLagSlots = 24; // 24 * 5 ms = 120 ms mechanical delay

    RespiratoryPhysicsEngine();
    void reset();
    void set_scenario(uint32_t scenario);
    void trigger_cough();

    // Advance physics by dt_sec (typically 0.005 s = 200 Hz)
    TumorSample step(uint64_t now_ns, double dt_sec, double cmd_mlc_x_mm, double cmd_mlc_y_mm);

private:
    uint64_t seq_;
    double   sim_time_sec_;
    double   breath_phase_;
    uint32_t scenario_;
    double   cough_elapsed_sec_;
    bool     cough_active_;
    double   baseline_shift_mm_;

    // Mechanical MLC 120 ms actuation pipeline + rate limiter
    double   lag_x_[kMlcLagSlots];
    double   lag_y_[kMlcLagSlots];
    uint32_t lag_idx_;
    double   mlc_x_;
    double   mlc_y_;
};

// ============================================================================
// Zero-Allocation Online NLMS 120 ms Predictor + Adaptive Conformal Inference
// ============================================================================
class ConformalTumorPredictor {
public:
    static constexpr int      kDim        = 7;   // [1, x, y, vx, vy, ax, ay]
    static constexpr uint32_t kHorizon    = 24;  // 24 * 5 ms = 120 ms lookahead
    static constexpr uint32_t kCalWindow  = 80;  // Rolling ACI residual buffer

    ConformalTumorPredictor();
    void reset();

    // Ingest latest 200 Hz sensor sample and produce 120 ms lookahead + 99% Conformal Bubble
    void update_and_predict(const TumorSample& sample,
                            double& out_pred_x,
                            double& out_pred_y,
                            double& out_conformal_radius_mm,
                            double& out_alpha_t,
                            double& out_last_residual_mm);

    uint64_t updates() const { return update_count_; }

private:
    struct PendingPred {
        bool   valid;
        double features[kDim];
        double pred_x;
        double pred_y;
    };

    void rls_update(const double u[kDim], double target_x, double target_y);
    double compute_aci_quantile(double alpha) const;

    uint64_t update_count_;
    double   wx_[kDim];
    double   wy_[kDim];
    double   P_[kDim][kDim];
    double   lambda_;

    // Causal kinematic differentiation state
    bool     has_prev_;
    double   prev_sim_time_sec_;
    double   prev_x_, prev_y_;
    double   prev_vx_, prev_vy_;
    double   filt_vx_, filt_vy_;
    double   filt_ax_, filt_ay_;
    double   instant_surprise_ema_;

    // Delayed target matching queue (exact 120 ms causal feedback)
    PendingPred pending_[kHorizon];
    uint32_t    pending_idx_;

    // Adaptive Conformal Inference (ACI) state
    double   residuals_[kCalWindow];
    uint32_t res_count_;
    uint32_t res_idx_;
    double   alpha_target_;
    double   alpha_t_;
    double   gamma_;
    double   last_residual_mm_;
};

// ============================================================================
// IEC 62304 Vital Safety Interlock State Machine (Zero Heap Allocation)
// ============================================================================
struct InterlockDecision {
    bool     beam_enabled;
    uint32_t state;
    bool     state_changed;
    bool     newly_tripped;
    double   margin_used_mm;
    double   tracking_error_mm;
};

class VitalInterlockEngine {
public:
    VitalInterlockEngine();
    void reset();

    // Validate an incoming ML prediction message (called on devctl DCMD_BEAM_ML_UPDATE)
    bool ingest_ml_prediction(OncoBeamSharedState* shm,
                              const MlPredictionMsg& msg,
                              uint64_t now_ns,
                              bool& out_plausibility_fault);

    // Execute one 500 Hz vital safety evaluation tick (dt_sec = 0.002)
    InterlockDecision evaluate_tick(OncoBeamSharedState* shm,
                                    uint64_t now_ns,
                                    double dt_sec);

private:
    uint32_t prev_state_;
    bool     has_last_valid_pred_;
    uint64_t last_valid_pred_ns_;
    double   last_valid_pred_x_;
    double   last_valid_pred_y_;
    bool     plausibility_latched_;
    uint32_t plausibility_clear_ticks_;
    uint32_t ml_warmup_ticks_;
    uint32_t rearm_stable_ticks_;
};

// ============================================================================
// Built-In Deterministic 10,000-Tick IEC 62304 Self-Test Verification Suite
// ============================================================================
int run_builtin_selftest();

} // namespace oncobeam

#endif // ONCOBEAM_CORE_ENGINE_HPP
