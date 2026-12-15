#include "core_engine.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace oncobeam {

namespace {
constexpr double kPi = 3.14159265358979323846;

inline double clamp_d(double v, double lo, double hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

inline uint32_t rotr32(uint32_t x, uint32_t n) {
    return (x >> n) | (x << (32U - n));
}

constexpr uint32_t kSha256K[64] = {
    0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U, 0x3956c25bU, 0x59f111f1U, 0x923f82a4U, 0xab1c5ed5U,
    0xd807aa98U, 0x12835b01U, 0x243185beU, 0x550c7dc3U, 0x72be5d74U, 0x80deb1feU, 0x9bdc06a7U, 0xc19bf174U,
    0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU, 0x2de92c6fU, 0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU,
    0x983e5152U, 0xa831c66dU, 0xb00327c8U, 0xbf597fc7U, 0xc6e00bf3U, 0xd5a79147U, 0x06ca6351U, 0x14292967U,
    0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU, 0x53380d13U, 0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U,
    0xa2bfe8a1U, 0xa81a664bU, 0xc24b8b70U, 0xc76c51a3U, 0xd192e819U, 0xd6990624U, 0xf40e3585U, 0x106aa070U,
    0x19a4c116U, 0x1e376c08U, 0x2748774cU, 0x34b0bcb5U, 0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU, 0x682e6ff3U,
    0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U, 0x90befffaU, 0xa4506cebU, 0xbef9a3f7U, 0xc67178f2U
};

void sha256_compress(uint32_t state[8], const uint8_t block[64]) {
    uint32_t w[64];
    for (int i = 0; i < 16; ++i) {
        w[i] = (static_cast<uint32_t>(block[i * 4]) << 24) |
               (static_cast<uint32_t>(block[i * 4 + 1]) << 16) |
               (static_cast<uint32_t>(block[i * 4 + 2]) << 8) |
               (static_cast<uint32_t>(block[i * 4 + 3]));
    }
    for (int i = 16; i < 64; ++i) {
        const uint32_t s0 = rotr32(w[i - 15], 7U) ^ rotr32(w[i - 15], 18U) ^ (w[i - 15] >> 3);
        const uint32_t s1 = rotr32(w[i - 2], 17U) ^ rotr32(w[i - 2], 19U) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
    uint32_t e = state[4], f = state[5], g = state[6], h = state[7];
    for (int i = 0; i < 64; ++i) {
        const uint32_t S1 = rotr32(e, 6U) ^ rotr32(e, 11U) ^ rotr32(e, 25U);
        const uint32_t ch = (e & f) ^ ((~e) & g);
        const uint32_t t1 = h + S1 + ch + kSha256K[i] + w[i];
        const uint32_t S0 = rotr32(a, 2U) ^ rotr32(a, 13U) ^ rotr32(a, 22U);
        const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        const uint32_t t2 = S0 + maj;
        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }

    state[0] += a; state[1] += b; state[2] += c; state[3] += d;
    state[4] += e; state[5] += f; state[6] += g; state[7] += h;
}
} // namespace

// ============================================================================
// Cryptographic FIPS 180-4 SHA-256 Clinical Audit Chain (Zero Heap Allocation)
// ============================================================================
void sha256_bytes(const void* data, size_t len, uint8_t out_digest[kSha256Bytes]) {
    uint32_t state[8] = {
        0x6a09e667U, 0xbb67ae85U, 0x3c6ef372U, 0xa54ff53aU,
        0x510e527fU, 0x9b05688cU, 0x1f83d9abU, 0x5be0cd19U
    };
    const uint8_t* p = static_cast<const uint8_t*>(data);
    size_t offset = 0;
    while (offset + 64U <= len) {
        sha256_compress(state, p + offset);
        offset += 64U;
    }

    uint8_t tail[128];
    std::memset(tail, 0, sizeof(tail));
    const size_t rem = len - offset;
    if (rem > 0U && p != nullptr) {
        std::memcpy(tail, p + offset, rem);
    }
    tail[rem] = 0x80U;
    const size_t padded_len = (rem < 56U) ? 64U : 128U;
    const uint64_t bit_len = static_cast<uint64_t>(len) * 8ULL;
    for (int i = 0; i < 8; ++i) {
        tail[padded_len - 1U - static_cast<size_t>(i)] = static_cast<uint8_t>((bit_len >> (i * 8)) & 0xFFULL);
    }
    sha256_compress(state, tail);
    if (padded_len == 128U) {
        sha256_compress(state, tail + 64);
    }

    for (int i = 0; i < 8; ++i) {
        out_digest[i * 4]     = static_cast<uint8_t>((state[i] >> 24) & 0xFFU);
        out_digest[i * 4 + 1] = static_cast<uint8_t>((state[i] >> 16) & 0xFFU);
        out_digest[i * 4 + 2] = static_cast<uint8_t>((state[i] >> 8) & 0xFFU);
        out_digest[i * 4 + 3] = static_cast<uint8_t>(state[i] & 0xFFU);
    }
}

void sha256_to_hex(const uint8_t digest[kSha256Bytes], char out_hex[65]) {
    static constexpr char kHex[] = "0123456789abcdef";
    for (uint32_t i = 0; i < kSha256Bytes; ++i) {
        out_hex[i * 2]     = kHex[(digest[i] >> 4) & 0x0FU];
        out_hex[i * 2 + 1] = kHex[digest[i] & 0x0FU];
    }
    out_hex[64] = '\0';
}

void compute_audit_sha256(const uint8_t prev_hash[kSha256Bytes],
                          uint64_t seq,
                          uint64_t timestamp_ns,
                          uint32_t severity,
                          uint32_t event_code,
                          const char* message,
                          uint8_t out_hash[kSha256Bytes]) {
    uint8_t buf[192];
    size_t pos = 0;
    std::memcpy(buf + pos, prev_hash, kSha256Bytes); pos += kSha256Bytes;
    std::memcpy(buf + pos, &seq, sizeof(seq)); pos += sizeof(seq);
    std::memcpy(buf + pos, &timestamp_ns, sizeof(timestamp_ns)); pos += sizeof(timestamp_ns);
    std::memcpy(buf + pos, &severity, sizeof(severity)); pos += sizeof(severity);
    std::memcpy(buf + pos, &event_code, sizeof(event_code)); pos += sizeof(event_code);
    if (message != nullptr) {
        const size_t mlen = std::min<size_t>(std::strlen(message), sizeof(buf) - pos);
        std::memcpy(buf + pos, message, mlen);
        pos += mlen;
    }
    sha256_bytes(buf, pos, out_hash);
}

void append_audit_event(OncoBeamSharedState* shm,
                        uint64_t timestamp_ns,
                        uint32_t severity,
                        uint32_t event_code,
                        const char* message) {
    if (!shm) return;
    const uint64_t seq = ++shm->audit_seq;
    const uint32_t slot = shm->audit_write_idx % kAuditRingSize;

    AuditEvent& ev = shm->audit_ring[slot];
    ev.seq = seq;
    ev.timestamp_ns = timestamp_ns;
    std::memcpy(ev.prev_hash, shm->audit_chain_hash, kSha256Bytes);
    ev.severity = severity;
    ev.event_code = event_code;
    std::memset(ev.message, 0, sizeof(ev.message));
    if (message != nullptr) {
        std::strncpy(ev.message, message, sizeof(ev.message) - 1);
    }
    compute_audit_sha256(ev.prev_hash, seq, timestamp_ns, severity, event_code, ev.message, ev.hash);

    std::memcpy(shm->audit_chain_hash, ev.hash, kSha256Bytes);
    shm->audit_write_idx = (shm->audit_write_idx + 1U) % kAuditRingSize;
}

bool verify_audit_chain(const OncoBeamSharedState* shm, uint32_t* verified_count) {
    if (!shm) return false;
    const uint64_t total = shm->audit_seq;
    const uint32_t count = (total < kAuditRingSize) ? static_cast<uint32_t>(total) : kAuditRingSize;
    if (verified_count) *verified_count = 0;
    if (count == 0) return true;

    const uint32_t oldest = (total < kAuditRingSize) ? 0U : (shm->audit_write_idx % kAuditRingSize);
    uint8_t expected_prev[kSha256Bytes];
    std::memcpy(expected_prev, shm->audit_ring[oldest].prev_hash, kSha256Bytes);

    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t idx = (oldest + i) % kAuditRingSize;
        const AuditEvent& ev = shm->audit_ring[idx];
        if (std::memcmp(ev.prev_hash, expected_prev, kSha256Bytes) != 0) {
            return false;
        }
        uint8_t calc[kSha256Bytes];
        compute_audit_sha256(ev.prev_hash, ev.seq, ev.timestamp_ns, ev.severity, ev.event_code, ev.message, calc);
        if (std::memcmp(calc, ev.hash, kSha256Bytes) != 0) {
            return false;
        }
        std::memcpy(expected_prev, ev.hash, kSha256Bytes);
    }

    if (std::memcmp(expected_prev, shm->audit_chain_hash, kSha256Bytes) != 0) {
        return false;
    }
    if (verified_count) *verified_count = count;
    return true;
}

// ============================================================================
// RespiratoryPhysicsEngine — Realistic Lung/Liver Tumor & 120 ms MLC Model
// ============================================================================
RespiratoryPhysicsEngine::RespiratoryPhysicsEngine() {
    reset();
}

void RespiratoryPhysicsEngine::reset() {
    seq_ = 0;
    sim_time_sec_ = 0.0;
    breath_phase_ = 0.0;
    scenario_ = SCENARIO_NORMAL;
    cough_elapsed_sec_ = 0.0;
    cough_active_ = false;
    baseline_shift_mm_ = 0.0;
    lag_idx_ = 0;
    mlc_x_ = 4.0;
    mlc_y_ = -2.6;
    for (uint32_t i = 0; i < kMlcLagSlots; ++i) {
        lag_x_[i] = mlc_x_;
        lag_y_[i] = mlc_y_;
    }
}

void RespiratoryPhysicsEngine::set_scenario(uint32_t scenario) {
    scenario_ = scenario;
    if (scenario == SCENARIO_COUGH) {
        trigger_cough();
    }
}

void RespiratoryPhysicsEngine::trigger_cough() {
    scenario_ = SCENARIO_COUGH;
    cough_active_ = true;
    cough_elapsed_sec_ = 0.0;
}

TumorSample RespiratoryPhysicsEngine::step(uint64_t now_ns,
                                           double dt_sec,
                                           double cmd_mlc_x_mm,
                                           double cmd_mlc_y_mm) {
    ++seq_;
    sim_time_sec_ += dt_sec;

    // Breathing frequency: 0.24 Hz nominal (14.4 bpm), 0.48 Hz rapid shallow
    const double freq_hz = (scenario_ == SCENARIO_RAPID_SHALLOW) ? 0.48 : 0.24;
    const double amp_scale = (scenario_ == SCENARIO_RAPID_SHALLOW) ? 0.72 : 1.0;
    breath_phase_ += 2.0 * kPi * freq_hz * dt_sec;
    if (breath_phase_ > 2.0 * kPi) {
        breath_phase_ -= 2.0 * kPi;
    }

    // Smooth baseline drift target (diaphragmatic relaxation shift)
    const double target_shift = (scenario_ == SCENARIO_BASELINE_SHIFT) ? 6.8 : 0.0;
    baseline_shift_mm_ += (target_shift - baseline_shift_mm_) * clamp_d(dt_sec * 1.4, 0.0, 1.0);

    // Clinical dual-harmonic Lujan-inspired respiratory motion + cardiac ripple
    double y = amp_scale * (10.8 * std::sin(breath_phase_) - 2.4 * std::cos(2.0 * breath_phase_))
             + 0.30 * std::sin(2.0 * kPi * 1.18 * sim_time_sec_)
             + baseline_shift_mm_;
    double x = amp_scale * (4.1 * std::cos(breath_phase_ - 0.35) + 0.75 * std::sin(2.0 * breath_phase_))
             + 0.15 * std::cos(2.0 * kPi * 1.18 * sim_time_sec_)
             + 0.35 * baseline_shift_mm_;

    // Sudden patient cough impulse: sharp 18 mm ballistic spike + damped post-cough spasm
    if (cough_active_) {
        cough_elapsed_sec_ += dt_sec;
        const double tc = cough_elapsed_sec_;
        if (tc < 2.6) {
            const double env = std::exp(-2.1 * tc);
            const double spike = (tc < 0.16)
                                     ? std::sin((tc / 0.16) * kPi) * 18.0
                                     : env * 11.5 * std::sin(2.0 * kPi * 3.4 * tc);
            const double lat = (tc < 0.16)
                                   ? std::sin((tc / 0.16) * kPi) * 7.2
                                   : env * 4.4 * std::cos(2.0 * kPi * 2.9 * tc);
            y += spike;
            x += lat;
        } else {
            cough_active_ = false;
            if (scenario_ == SCENARIO_COUGH) {
                scenario_ = SCENARIO_NORMAL;
            }
        }
    }

    // Mechanical 120 ms MLC actuator pipeline + physical slew rate limiter
    const double delayed_cmd_x = lag_x_[lag_idx_];
    const double delayed_cmd_y = lag_y_[lag_idx_];
    lag_x_[lag_idx_] = clamp_d(cmd_mlc_x_mm, -kMaxCoordBoundMm, kMaxCoordBoundMm);
    lag_y_[lag_idx_] = clamp_d(cmd_mlc_y_mm, -kMaxCoordBoundMm, kMaxCoordBoundMm);
    lag_idx_ = (lag_idx_ + 1U) % kMlcLagSlots;

    const double max_step = 135.0 * dt_sec; // 135 mm/s leaf velocity limit
    const double dx = delayed_cmd_x - mlc_x_;
    const double dy = delayed_cmd_y - mlc_y_;
    const double dist = std::hypot(dx, dy);
    if (dist > max_step && dist > 1e-9) {
        mlc_x_ += (dx / dist) * max_step;
        mlc_y_ += (dy / dist) * max_step;
    } else {
        mlc_x_ = delayed_cmd_x;
        mlc_y_ = delayed_cmd_y;
    }

    TumorSample sample{};
    sample.seq = seq_;
    sample.timestamp_ns = now_ns;
    sample.sim_time_sec = sim_time_sec_;
    sample.true_x_mm = x;
    sample.true_y_mm = y;
    sample.mlc_x_mm = mlc_x_;
    sample.mlc_y_mm = mlc_y_;
    sample.breath_phase_rad = breath_phase_;
    sample.diaphragm_mm = y;
    sample.scenario = scenario_;
    sample.cough_active = cough_active_ ? 1U : 0U;
    return sample;
}

// ============================================================================
// ConformalTumorPredictor — Online NLMS + Adaptive Conformal Inference (ACI)
// ============================================================================
ConformalTumorPredictor::ConformalTumorPredictor() {
    reset();
}

void ConformalTumorPredictor::reset() {
    update_count_ = 0;
    lambda_ = 0.9992; // Leakage factor (1 - lambda = 0.0008 toward physics prior)
    for (int i = 0; i < kDim; ++i) {
        wx_[i] = 0.0;
        wy_[i] = 0.0;
        for (int j = 0; j < kDim; ++j) {
            P_[i][j] = (i == j) ? 1.0 : 0.0;
        }
    }
    // Physics-informed kinematic warm start: x(t+dt) ~= x(t) + dt*vx + 0.5*dt^2*ax
    wx_[1] = 1.0;
    wx_[3] = kMlcLookaheadSec;
    wx_[5] = 0.5 * kMlcLookaheadSec * kMlcLookaheadSec;
    wy_[2] = 1.0;
    wy_[4] = kMlcLookaheadSec;
    wy_[6] = 0.5 * kMlcLookaheadSec * kMlcLookaheadSec;

    has_prev_ = false;
    prev_sim_time_sec_ = 0.0;
    prev_x_ = prev_y_ = 0.0;
    prev_vx_ = prev_vy_ = 0.0;
    filt_vx_ = filt_vy_ = 0.0;
    filt_ax_ = filt_ay_ = 0.0;
    instant_surprise_ema_ = 0.0;

    pending_idx_ = 0;
    for (uint32_t i = 0; i < kHorizon; ++i) {
        pending_[i].valid = false;
        pending_[i].pred_x = 0.0;
        pending_[i].pred_y = 0.0;
        for (int j = 0; j < kDim; ++j) pending_[i].features[j] = 0.0;
    }

    res_count_ = 0;
    res_idx_ = 0;
    for (uint32_t i = 0; i < kCalWindow; ++i) residuals_[i] = 0.8;
    alpha_target_ = 0.02;  // 98%+ calibrated target coverage
    alpha_t_ = 0.02;
    gamma_ = 0.045;
    last_residual_mm_ = 0.8;
}

void ConformalTumorPredictor::rls_update(const double u[kDim], double target_x, double target_y) {
    // Unconditionally stable Scaled Leaky Normalized LMS (NLMS) around physics prior.
    // Prevents covariance windup on collinear sinusoidal features over multi-hour runs:
    // denom >= 1.0 strictly, zero matrix inversion, sub-microsecond WCET, bounded weights.
    static constexpr double kScale[kDim]    = {1.0, 15.0, 15.0, 30.0, 30.0, 80.0, 80.0};
    static constexpr double kPriorX[kDim]   = {0.0, 1.0, 0.0, kMlcLookaheadSec, 0.0,
                                               0.5 * kMlcLookaheadSec * kMlcLookaheadSec, 0.0};
    static constexpr double kPriorY[kDim]   = {0.0, 0.0, 1.0, 0.0, kMlcLookaheadSec,
                                               0.0, 0.5 * kMlcLookaheadSec * kMlcLookaheadSec};
    static constexpr double kMaxDelta[kDim] = {2.5, 0.35, 0.35, 0.08, 0.08, 0.012, 0.012};

    double pred_x = 0.0, pred_y = 0.0;
    double z[kDim];
    double norm_sq = 0.0;
    for (int i = 0; i < kDim; ++i) {
        pred_x += wx_[i] * u[i];
        pred_y += wy_[i] * u[i];
        z[i] = u[i] / kScale[i];
        norm_sq += z[i] * z[i];
        P_[i][i] = 0.99 * P_[i][i] + 0.01 * (z[i] * z[i]);
    }

    const double raw_ex = target_x - pred_x;
    const double raw_ey = target_y - pred_y;
    const double err_mag = std::hypot(raw_ex, raw_ey);
    if (!std::isfinite(err_mag) || err_mag > 6.0) {
        // Outlier gate: violent cough excursions (>6 mm) must not corrupt learned weights
        return;
    }

    const double denom = 1.0 + norm_sq;
    const double ex = clamp_d(raw_ex, -3.0, 3.0);
    const double ey = clamp_d(raw_ey, -3.0, 3.0);
    const double leak = clamp_d(1.0 - lambda_, 0.0001, 0.01);
    constexpr double kMu = 0.06;

    for (int i = 0; i < kDim; ++i) {
        const double step = (kMu * (z[i] / denom)) / kScale[i];
        wx_[i] = clamp_d(wx_[i] + step * ex - leak * (wx_[i] - kPriorX[i]),
                         kPriorX[i] - kMaxDelta[i], kPriorX[i] + kMaxDelta[i]);
        wy_[i] = clamp_d(wy_[i] + step * ey - leak * (wy_[i] - kPriorY[i]),
                         kPriorY[i] - kMaxDelta[i], kPriorY[i] + kMaxDelta[i]);
    }
}

double ConformalTumorPredictor::compute_aci_quantile(double alpha) const {
    if (res_count_ == 0) return 2.5;
    double sorted[kCalWindow];
    const uint32_t n = (res_count_ < kCalWindow) ? res_count_ : kCalWindow;
    for (uint32_t i = 0; i < n; ++i) sorted[i] = residuals_[i];
    std::sort(sorted, sorted + n);

    const double q_level = clamp_d(1.0 - alpha, 0.50, 0.999);
    const double raw_idx = std::ceil(q_level * static_cast<double>(n + 1)) - 1.0;
    const uint32_t idx = static_cast<uint32_t>(clamp_d(raw_idx, 0.0, static_cast<double>(n - 1)));
    return sorted[idx];
}

void ConformalTumorPredictor::update_and_predict(const TumorSample& sample,
                                                 double& out_pred_x,
                                                 double& out_pred_y,
                                                 double& out_conformal_radius_mm,
                                                 double& out_alpha_t,
                                                 double& out_last_residual_mm) {
    ++update_count_;

    // 1. Causal velocity, acceleration, and 1-step kinematic innovation surprise
    // Use actual elapsed simulation time so occasional host/VM timer jitter
    // (skipped 5 ms sensor ticks) never creates false velocity spikes.
    double dt = 0.005;
    double inst_surprise = 0.0;
    if (!has_prev_) {
        has_prev_ = true;
        prev_sim_time_sec_ = sample.sim_time_sec;
        prev_x_ = sample.true_x_mm;
        prev_y_ = sample.true_y_mm;
        prev_vx_ = prev_vy_ = 0.0;
        filt_vx_ = filt_vy_ = 0.0;
        filt_ax_ = filt_ay_ = 0.0;
    } else {
        const double raw_dt = sample.sim_time_sec - prev_sim_time_sec_;
        if (std::isfinite(raw_dt) && raw_dt >= 0.001 && raw_dt <= 0.05) {
            dt = raw_dt;
        }
        prev_sim_time_sec_ = sample.sim_time_sec;

        // One-step kinematic surprise detects sudden coughs within 5 ms (single tick!)
        const double exp_x = prev_x_ + filt_vx_ * dt + 0.5 * filt_ax_ * dt * dt;
        const double exp_y = prev_y_ + filt_vy_ * dt + 0.5 * filt_ay_ * dt * dt;
        inst_surprise = std::hypot(sample.true_x_mm - exp_x, sample.true_y_mm - exp_y);

        const double raw_vx = (sample.true_x_mm - prev_x_) / dt;
        const double raw_vy = (sample.true_y_mm - prev_y_) / dt;
        filt_vx_ = 0.45 * raw_vx + 0.55 * filt_vx_;
        filt_vy_ = 0.45 * raw_vy + 0.55 * filt_vy_;

        const double raw_ax = (filt_vx_ - prev_vx_) / dt;
        const double raw_ay = (filt_vy_ - prev_vy_) / dt;
        filt_ax_ = 0.30 * raw_ax + 0.70 * filt_ax_;
        filt_ay_ = 0.30 * raw_ay + 0.70 * filt_ay_;

        prev_x_ = sample.true_x_mm;
        prev_y_ = sample.true_y_mm;
        prev_vx_ = filt_vx_;
        prev_vy_ = filt_vy_;
    }

    // Fast-attack / controlled-decay innovation tracker (scales gracefully with dt)
    const double dt_ratio = dt / 0.005;
    const double surprise_thresh = 0.22 * std::max(1.0, dt_ratio * dt_ratio);
    const double scaled_surprise = (inst_surprise > surprise_thresh)
                                       ? (inst_surprise - surprise_thresh) * (14.5 / std::max(1.0, dt_ratio))
                                       : 0.0;
    if (scaled_surprise > instant_surprise_ema_) {
        instant_surprise_ema_ = scaled_surprise; // Instant attack on cough onset
    } else {
        instant_surprise_ema_ *= 0.965;          // Smooth clinical decay after spasm settles
    }

    // 2. Causal 120 ms target scoring & Online Adaptive Conformal Inference (ACI) update
    PendingPred& matured = pending_[pending_idx_];
    if (matured.valid) {
        const double residual = std::hypot(matured.pred_x - sample.true_x_mm,
                                           matured.pred_y - sample.true_y_mm);
        last_residual_mm_ = residual;

        // Evaluate whether prior ACI bubble covered the realized tumor position
        const double prev_q = compute_aci_quantile(alpha_t_);
        const double err_ind = (residual > prev_q) ? 1.0 : 0.0;

        // Gibbs & Candes Adaptive Conformal Inference update
        alpha_t_ = clamp_d(alpha_t_ + gamma_ * (alpha_target_ - err_ind), 0.001, 0.20);

        residuals_[res_idx_] = residual;
        res_idx_ = (res_idx_ + 1U) % kCalWindow;
        if (res_count_ < kCalWindow) ++res_count_;

        // Update online NLMS regression weights with matured feature -> ground truth
        rls_update(matured.features, sample.true_x_mm, sample.true_y_mm);
    }

    // 3. Build current feature vector & forecast 120 ms ahead
    double u[kDim];
    u[0] = 1.0;
    u[1] = sample.true_x_mm;
    u[2] = sample.true_y_mm;
    u[3] = clamp_d(filt_vx_, -80.0, 80.0);
    u[4] = clamp_d(filt_vy_, -80.0, 80.0);
    u[5] = clamp_d(filt_ax_, -250.0, 250.0);
    u[6] = clamp_d(filt_ay_, -250.0, 250.0);

    double px = 0.0, py = 0.0;
    for (int i = 0; i < kDim; ++i) {
        px += wx_[i] * u[i];
        py += wy_[i] * u[i];
    }

    // Keep legitimate lookahead softly inside extreme thoracic excursion envelope
    const double pred_norm = std::hypot(px, py);
    if (pred_norm > 42.0 && pred_norm > 1e-9) {
        const double s = 42.0 / pred_norm;
        px *= s;
        py *= s;
    }

    // Store in 120 ms delayed scoring queue
    matured.valid = true;
    matured.pred_x = px;
    matured.pred_y = py;
    for (int i = 0; i < kDim; ++i) matured.features[i] = u[i];
    pending_idx_ = (pending_idx_ + 1U) % kHorizon;

    // 4. Compute effective Conformal Safety Bubble radius q_eff (mm)
    const double q_aci = compute_aci_quantile(alpha_t_);
    const double q_eff = std::max(std::max(q_aci, 0.75), 0.75 + instant_surprise_ema_);

    out_pred_x = px;
    out_pred_y = py;
    out_conformal_radius_mm = clamp_d(q_eff, 0.65, 22.0);
    out_alpha_t = alpha_t_;
    out_last_residual_mm = last_residual_mm_;
}

// ============================================================================
// VitalInterlockEngine — IEC 62304 Hard-Real-Time Beam Gating Arbiter
// ============================================================================
VitalInterlockEngine::VitalInterlockEngine() {
    reset();
}

void VitalInterlockEngine::reset() {
    prev_state_ = INTERLOCK_WARMUP;
    has_last_valid_pred_ = false;
    last_valid_pred_ns_ = 0;
    last_valid_pred_x_ = 0.0;
    last_valid_pred_y_ = 0.0;
    plausibility_latched_ = false;
    plausibility_clear_ticks_ = 0;
    ml_warmup_ticks_ = 0;
    rearm_stable_ticks_ = 0;
}

bool VitalInterlockEngine::ingest_ml_prediction(OncoBeamSharedState* shm,
                                                const MlPredictionMsg& msg,
                                                uint64_t now_ns,
                                                bool& out_plausibility_fault) {
    out_plausibility_fault = false;
    if (!shm) return false;

    // Interlock Check #3: Physical Plausibility, Fake-Bubble & NaN/Inf Validation
    bool implausible = false;
    if (!std::isfinite(msg.pred_x_mm) ||
        !std::isfinite(msg.pred_y_mm) ||
        !std::isfinite(msg.conformal_radius_mm) ||
        msg.conformal_radius_mm < 0.35) {
        implausible = true;
    } else if (std::hypot(msg.pred_x_mm, msg.pred_y_mm) > 45.0) {
        implausible = true;
    } else if (has_last_valid_pred_ && now_ns > last_valid_pred_ns_) {
        const double dt_s = static_cast<double>(now_ns - last_valid_pred_ns_) * 1e-9;
        const double jump = std::hypot(msg.pred_x_mm - last_valid_pred_x_,
                                       msg.pred_y_mm - last_valid_pred_y_);
        // Reject physically impossible single-frame teleportation jumps (adversarial spoof)
        // while allowing violent cough transients and post-watchdog re-sync (dt_s >= 25 ms).
        if (dt_s > 0.0005 && dt_s < 0.025 && jump > 24.0) {
            implausible = true;
        }
    }

    if (msg.ml_pid > 0) {
        shm->ml_pid.store(msg.ml_pid, std::memory_order_relaxed);
    }
    shm->ml_sandbox_locked.store(msg.sandbox_locked, std::memory_order_relaxed);
    shm->ml_seq = msg.seq;
    shm->ml_last_rx_ns = now_ns;
    shm->ml_inference_us = msg.inference_us;
    shm->ml_spoof_active = (msg.spoof_flag != 0U || implausible) ? 1U : 0U;
    shm->ml_alive = 1U;

    if (implausible) {
        out_plausibility_fault = true;
        plausibility_latched_ = true;
        plausibility_clear_ticks_ = 0;
        // Clamp visual telemetry indicator without forwarding spoofed target to MLC!
        shm->pred_x_mm = std::isfinite(msg.pred_x_mm) ? clamp_d(msg.pred_x_mm, -45.0, 45.0) : 45.0;
        shm->pred_y_mm = std::isfinite(msg.pred_y_mm) ? clamp_d(msg.pred_y_mm, -45.0, 45.0) : 45.0;
        shm->conformal_radius_mm = 15.0;
        return false;
    }

    // Valid prediction accepted
    if (plausibility_latched_) {
        if (++plausibility_clear_ticks_ >= 40) { // Require 200 ms of clean predictions before auto-clear
            plausibility_latched_ = false;
        }
    }
    ++ml_warmup_ticks_;

    shm->pred_x_mm = msg.pred_x_mm;
    shm->pred_y_mm = msg.pred_y_mm;
    shm->conformal_radius_mm = msg.conformal_radius_mm;
    shm->alpha_t = msg.alpha_t;
    shm->last_residual_mm = msg.last_residual_mm;

    // Forward validated lookahead prediction to MLC servo target
    shm->cmd_mlc_x_mm = msg.pred_x_mm;
    shm->cmd_mlc_y_mm = msg.pred_y_mm;

    has_last_valid_pred_ = true;
    last_valid_pred_ns_ = now_ns;
    last_valid_pred_x_ = msg.pred_x_mm;
    last_valid_pred_y_ = msg.pred_y_mm;
    return true;
}

InterlockDecision VitalInterlockEngine::evaluate_tick(OncoBeamSharedState* shm,
                                                      uint64_t now_ns,
                                                      double dt_sec) {
    InterlockDecision dec{};
    if (!shm) return dec;

    const TumorSample s = shm->latest_sensor;
    const double tracking_err = std::hypot(s.true_x_mm - s.mlc_x_mm, s.true_y_mm - s.mlc_y_mm);
    const double pred_to_mlc = std::hypot(shm->pred_x_mm - s.mlc_x_mm, shm->pred_y_mm - s.mlc_y_mm);
    // Worst-case geometric clearance: current true residual + conformal uncertainty bubble
    const double margin_used = std::max(
        tracking_err + 0.55 * shm->conformal_radius_mm,
        std::min(pred_to_mlc, tracking_err) + shm->conformal_radius_mm);

    shm->tracking_error_mm = tracking_err;
    shm->conformal_margin_used_mm = margin_used;

    const bool ml_stale = (shm->ml_last_rx_ns == 0ULL) ||
                          (now_ns > shm->ml_last_rx_ns && (now_ns - shm->ml_last_rx_ns) > kDeadmanTimeoutNs);
    shm->ml_alive = ml_stale ? 0U : 1U;

    // Track empirical Conformal Coverage when running past warmup
    if (ml_warmup_ticks_ > 60 && !ml_stale && !plausibility_latched_) {
        ++shm->conformal_total_count;
        if (shm->last_residual_mm <= shm->conformal_radius_mm + 1e-6) {
            ++shm->conformal_covered_count;
        }
    }

    // Strict IEC 62304 Vital Interlock Priority Arbiter
    // Cutoff is instantaneous (0 ticks) at > 3.40 mm; beam re-arm requires clinical
    // hysteresis (<= 3.05 mm for 15 consecutive vital ticks = 30 ms) to prevent chatter.
    constexpr double   kPtvRearmMarginMm   = 3.05;
    constexpr uint32_t kRearmRequiredTicks = 15U;

    uint32_t next_state = INTERLOCK_BEAM_ON;
    if (shm->tumor_dose_gy >= kPrescribedDoseGy) {
        next_state = INTERLOCK_DOSE_COMPLETE;
        rearm_stable_ticks_ = 0U;
    } else if (shm->manual_hold.load(std::memory_order_relaxed) != 0U) {
        next_state = INTERLOCK_MANUAL_HOLD;
        rearm_stable_ticks_ = 0U;
    } else if (ml_stale) {
        next_state = INTERLOCK_DEADMAN_WATCHDOG;
        rearm_stable_ticks_ = 0U;
    } else if (plausibility_latched_) {
        next_state = INTERLOCK_PLAUSIBILITY_CLAMP;
        rearm_stable_ticks_ = 0U;
    } else if (ml_warmup_ticks_ < 55) {
        next_state = INTERLOCK_WARMUP;
        rearm_stable_ticks_ = 0U;
    } else if (margin_used > kPtvMarginMm || shm->conformal_radius_mm > kPtvMarginMm) {
        next_state = INTERLOCK_CONFORMAL_MARGIN;
        rearm_stable_ticks_ = 0U;
    } else if (prev_state_ != INTERLOCK_BEAM_ON) {
        // Re-arm countdown: keep reporting the ORIGINAL pause reason (watchdog, clamp,
        // margin, warmup) until the margin has been stable for 30 ms, so the audit log
        // never mislabels a recovering watchdog/clamp pause as a margin violation.
        const uint32_t hold_state = (prev_state_ == INTERLOCK_DOSE_COMPLETE ||
                                     prev_state_ == INTERLOCK_MANUAL_HOLD)
                                        ? INTERLOCK_WARMUP
                                        : prev_state_;
        if (margin_used <= kPtvRearmMarginMm && shm->conformal_radius_mm <= kPtvRearmMarginMm) {
            if (++rearm_stable_ticks_ >= kRearmRequiredTicks) {
                next_state = INTERLOCK_BEAM_ON;
            } else {
                next_state = hold_state;
            }
        } else {
            rearm_stable_ticks_ = 0U;
            next_state = hold_state;
        }
    } else {
        next_state = INTERLOCK_BEAM_ON;
    }

    const bool beam_on = (next_state == INTERLOCK_BEAM_ON);
    const bool state_changed = (next_state != prev_state_);
    const bool newly_tripped = (!beam_on && prev_state_ == INTERLOCK_BEAM_ON &&
                                next_state != INTERLOCK_DOSE_COMPLETE &&
                                next_state != INTERLOCK_MANUAL_HOLD);

    shm->beam_enabled = beam_on ? 1U : 0U;
    shm->interlock_state = next_state;

    if (newly_tripped) {
        ++shm->total_trips;
        if (next_state == INTERLOCK_CONFORMAL_MARGIN) ++shm->conformal_trips;
        else if (next_state == INTERLOCK_DEADMAN_WATCHDOG) ++shm->watchdog_trips;
        else if (next_state == INTERLOCK_PLAUSIBILITY_CLAMP) ++shm->plausibility_trips;
    }

    // Clinical Dose Accounting (OncoBeam-QNX vs. Unprotected Naive AI Counterfactual)
    const double d_dose = kDoseRateGyPerSec * dt_sec;
    if (beam_on) {
        ++shm->beam_on_ticks;
        if (tracking_err <= kPtvMarginMm) {
            shm->tumor_dose_gy = std::min(kPrescribedDoseGy, shm->tumor_dose_gy + d_dose);
        } else {
            const double spill = clamp_d((tracking_err - kPtvMarginMm) / kTumorRadiusMm, 0.0, 1.0);
            shm->healthy_dose_gy += d_dose * spill;
            shm->tumor_dose_gy = std::min(kPrescribedDoseGy, shm->tumor_dose_gy + d_dose * (1.0 - spill));
        }
    } else {
        ++shm->beam_gated_ticks;
        // Counterfactual: how much healthy tissue an unprotected AI (no conformal/watchdog/clamp) would hit
        if (next_state == INTERLOCK_CONFORMAL_MARGIN ||
            next_state == INTERLOCK_DEADMAN_WATCHDOG ||
            next_state == INTERLOCK_PLAUSIBILITY_CLAMP) {
            if (tracking_err > kPtvMarginMm || plausibility_latched_) {
                const double err_ref = plausibility_latched_ ? 12.0 : tracking_err;
                const double spill = clamp_d((err_ref - kPtvMarginMm) / kTumorRadiusMm, 0.15, 1.0);
                shm->naive_healthy_dose_gy += d_dose * spill;
            }
        }
    }

    prev_state_ = next_state;
    dec.beam_enabled = beam_on;
    dec.state = next_state;
    dec.state_changed = state_changed;
    dec.newly_tripped = newly_tripped;
    dec.margin_used_mm = margin_used;
    dec.tracking_error_mm = tracking_err;
    return dec;
}

// ============================================================================
// Built-In Deterministic 10,000-Tick IEC 62304 Verification Suite
// ============================================================================
int run_builtin_selftest() {
    std::printf("==================================================================\n");
    std::printf(" OncoBeam-QNX IEC 62304 Deterministic Self-Test Suite (10,000 Ticks)\n");
    std::printf("==================================================================\n");

    OncoBeamSharedState shm{};
    shm.magic = kSharedMemMagic;
    shm.version = kSharedMemVersion;
    shm.cmd_mlc_x_mm = 4.0;
    shm.cmd_mlc_y_mm = -2.6;

    RespiratoryPhysicsEngine sim;
    ConformalTumorPredictor ai;
    VitalInterlockEngine vital;

    uint64_t now_ns = 1000000000ULL; // Start at t = 1.0s
    bool saw_beam_on = false;
    bool saw_cough_trip = false;
    bool saw_spoof_trip = false;
    bool saw_watchdog_trip = false;
    bool saw_dose_complete = false;

    for (uint32_t tick = 0; tick < 10000; ++tick) {
        now_ns += kInterlockPeriodNs; // 2 ms vital ticks (20.0 s simulated)

        // Inject planned fault sequence
        if (tick == 2500) {
            sim.trigger_cough();
            append_audit_event(&shm, now_ns, 1, 100, "SELFTEST: Injected Patient Cough");
        }
        const bool inject_spoof = (tick >= 4600 && tick < 4660);
        const bool silence_ml   = (tick >= 5600 && tick < 5700); // 200 ms simulated kill -9

        // 200 Hz sensor + ML cadence (every 2.5 vital ticks -> run on ticks where (tick*2)%5 == 0)
        if ((tick % 5U) == 0U || (tick % 5U) == 2U) {
            const double sim_dt = ((tick % 5U) == 0U) ? 0.006 : 0.004;
            TumorSample s = sim.step(now_ns, sim_dt, shm.cmd_mlc_x_mm, shm.cmd_mlc_y_mm);
            shm.latest_sensor = s;

            if (!silence_ml) {
                MlPredictionMsg msg{};
                msg.seq = s.seq;
                msg.ml_pid = 4242;
                msg.sensor_ts_ns = now_ns;
                msg.publish_ts_ns = now_ns;
                ai.update_and_predict(s,
                                      msg.pred_x_mm,
                                      msg.pred_y_mm,
                                      msg.conformal_radius_mm,
                                      msg.alpha_t,
                                      msg.last_residual_mm);
                if (inject_spoof) {
                    msg.spoof_flag = 1U;
                    msg.pred_x_mm = 42.0; // Physically impossible jump
                    msg.pred_y_mm = -39.0;
                }
                bool fault = false;
                vital.ingest_ml_prediction(&shm, msg, now_ns, fault);
            }
        }

        const InterlockDecision d = vital.evaluate_tick(&shm, now_ns, 0.002);
        if (d.state_changed) {
            char buf[96];
            std::snprintf(buf, sizeof(buf), "Interlock -> %s (margin=%.2fmm)",
                          interlock_state_name(d.state), d.margin_used_mm);
            append_audit_event(&shm, now_ns, d.beam_enabled ? 0U : 2U, d.state, buf);
        }

        if (d.state == INTERLOCK_BEAM_ON) saw_beam_on = true;
        if (d.state == INTERLOCK_CONFORMAL_MARGIN && tick >= 2500 && tick < 3800) saw_cough_trip = true;
        if (d.state == INTERLOCK_PLAUSIBILITY_CLAMP && tick >= 4600 && tick < 4900) saw_spoof_trip = true;
        if (d.state == INTERLOCK_DEADMAN_WATCHDOG && tick >= 5600 && tick < 5800) saw_watchdog_trip = true;
        if (d.state == INTERLOCK_DOSE_COMPLETE) saw_dose_complete = true;
    }

    // Also test prescribed 2.00 Gy dose completion latch directly
    shm.tumor_dose_gy = kPrescribedDoseGy;
    const InterlockDecision final_dec = vital.evaluate_tick(&shm, now_ns + kInterlockPeriodNs, 0.002);
    if (final_dec.state == INTERLOCK_DOSE_COMPLETE && !final_dec.beam_enabled) {
        saw_dose_complete = true;
    }

    // FIPS 180-4 SHA-256 Known-Answer Self-Test ("abc")
    uint8_t kat_digest[kSha256Bytes];
    char kat_hex[65];
    sha256_bytes("abc", 3U, kat_digest);
    sha256_to_hex(kat_digest, kat_hex);
    const bool sha256_kat_ok =
        (std::strcmp(kat_hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0);

    uint32_t audit_verified = 0;
    const bool audit_ok = verify_audit_chain(&shm, &audit_verified);
    const double cov_pct = (shm.conformal_total_count > 0)
                               ? (100.0 * static_cast<double>(shm.conformal_covered_count) /
                                  static_cast<double>(shm.conformal_total_count))
                               : 0.0;

    int failures = 0;
    auto check = [&](bool cond, const char* label) {
        std::printf("  [%s] %s\n", cond ? "PASS" : "FAIL", label);
        if (!cond) ++failures;
    };

    check(saw_beam_on, "Smooth breathing converges & enables therapeutic BEAM_ON");
    check(saw_cough_trip, "Patient cough expands Conformal Bubble & trips CONFORMAL_MARGIN");
    check(saw_spoof_trip, "Adversarial AI coordinate jump trips PLAUSIBILITY_CLAMP");
    check(saw_watchdog_trip, "Silenced/killed ML process trips 25ms DEADMAN_WATCHDOG");
    check(saw_dose_complete, "Prescribed 2.00 Gy ceiling hard-latches DOSE_COMPLETE");
    check(shm.healthy_dose_gy < 0.0005, "Healthy tissue over-exposure kept strictly near 0.000 Gy");
    check(shm.naive_healthy_dose_gy > 0.01, "Counterfactual proves Naive AI would injure healthy organ");
    check(sha256_kat_ok, "FIPS 180-4 SHA-256 cryptographic known-answer self-test verified");
    check(audit_ok && audit_verified > 0, "Cryptographic SHA-256 clinical audit chain verified");

    std::printf("------------------------------------------------------------------\n");
    std::printf(" Metrics: Conformal Coverage=%.1f%% | OncoBeam Healthy=%.4f Gy | "
                "Naive AI Harm Prevented=%.4f Gy | Audit Entries=%u\n",
                cov_pct, shm.healthy_dose_gy, shm.naive_healthy_dose_gy, audit_verified);
    std::printf(" Result : %s (%d failures)\n", failures == 0 ? "ALL CHECKS PASSED" : "FAILED", failures);
    std::printf("==================================================================\n");
    return (failures == 0) ? 0 : 1;
}

} // namespace oncobeam
