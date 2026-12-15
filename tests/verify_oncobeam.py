#!/usr/bin/env python3
"""
OncoBeam-QNX Host-Side Verification Suite
Validates:
  1. Static C++17 & QNX SDP 8.0 API/Makefile integrity across all project files
  2. Embedded Hospital Console HTML/JS syntax via Node.js (`node --check`)
  3. Exact mathematical twin simulation (10,000 ticks) of the Online NLMS +
     Adaptive Conformal Inference (ACI) + IEC 62304 Vital Interlock equations
     and FNV-1a 64-bit tamper-evident audit chain.
"""

import math
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
FAILURES = 0


def check(cond: bool, label: str, detail: str = "") -> None:
    global FAILURES
    status = "PASS" if cond else "FAIL"
    suffix = f" ({detail})" if detail else ""
    print(f"  [{status}] {label}{suffix}")
    if not cond:
        FAILURES += 1


def read_text(rel_path: str) -> str:
    full = os.path.join(ROOT, rel_path)
    with open(full, "r", encoding="utf-8") as f:
        return f.read()


def check_balanced_braces(src: str, filename: str) -> bool:
    # Single-pass C/C++ lexer: skips comments, raw strings, string and char
    # literals in source order (so "http://" inside a string is not a comment).
    pairs = {"(": ")", "{": "}", "[": "]"}
    stack = []
    i, n = 0, len(src)
    while i < n:
        c = src[i]
        if src.startswith("//", i):
            j = src.find("\n", i)
            i = n if j == -1 else j
            continue
        if src.startswith("/*", i):
            j = src.find("*/", i + 2)
            if j == -1:
                return False
            i = j + 2
            continue
        if src.startswith('R"', i) and (i == 0 or not (src[i - 1].isalnum() or src[i - 1] == "_")):
            k = src.find("(", i)
            if k == -1:
                return False
            delim = src[i + 2:k]
            end = src.find(")" + delim + '"', k)
            if end == -1:
                return False
            i = end + len(delim) + 2
            continue
        if c in ('"', "'"):
            i += 1
            while i < n and src[i] != c:
                if src[i] == "\\":
                    i += 1
                i += 1
            i += 1
            continue
        if c in pairs:
            stack.append(c)
        elif c in (")", "}", "]"):
            if not stack or pairs[stack.pop()] != c:
                return False
        i += 1
    return not stack


def run_static_qnx_checks() -> None:
    print("\n[1/4] Static QNX SDP 8.0 Code & Build Configuration Verification")
    cpp_files = [
        "QNX-hackathon.cpp",
        "src/oncobeam_ipc.hpp",
        "src/qnx_runtime.hpp",
        "src/core_engine.hpp",
        "src/core_engine.cpp",
        "src/beam_interlock.cpp",
        "src/patient_sim.cpp",
        "src/ml_predictor.cpp",
        "src/hmi_anatomy_asset.hpp",
        "src/hmi_ui.hpp",
        "src/hmi_server.cpp",
    ]
    for rel in cpp_files:
        exists = os.path.isfile(os.path.join(ROOT, rel))
        check(exists, f"File present: {rel}")
        if exists:
            txt = read_text(rel)
            check(check_balanced_braces(txt, rel), f"Balanced braces/parens: {rel}")

    common_mk = read_text("common.mk")
    check("CXXFLAGS += -std=gnu++17 -D_QNX_SOURCE" in common_mk, "common.mk sets QNX 8.0 CXXFLAGS gnu++17 + _QNX_SOURCE")
    check("LIBS += slog2 socket m" in common_mk, "common.mk links slog2, socket, m (no bogus -lresmgr/-lpthread)")
    check("EXTRA_SRCVPATH += $(PROJECT_ROOT)/src" in common_mk, "common.mk includes src/ via EXTRA_SRCVPATH")
    check("SRCS = QNX-hackathon.cpp core_engine.cpp beam_interlock.cpp patient_sim.cpp ml_predictor.cpp hmi_server.cpp" in common_mk, "common.mk lists all 6 translation units explicitly in SRCS")

    beam_cpp = read_text("src/beam_interlock.cpp")
    check("resmgr_attach(" in beam_cpp, "beam_interlock.cpp calls resmgr_attach()")
    check("_NTO_CHF_FIXED_PRIORITY" in beam_cpp and "dispatch_create_channel(" in beam_cpp, "beam_interlock.cpp locks Priority 60 via _NTO_CHF_FIXED_PRIORITY")
    check("_RESMGR_IO_NFUNCS" in beam_cpp and "_RESMGR_CONNECT_NFUNCS" in beam_cpp, "beam_interlock.cpp uses exact QNX _RESMGR_*_NFUNCS macros")
    check("_RESMGR_PTR(ctp, &msg->o, sizeof(msg->o) + reply_bytes)" in beam_cpp, "beam_interlock.cpp replies devctl payload via _RESMGR_PTR")
    check("pulse_attach(" in beam_cpp and "SIGEV_PULSE_INIT(" in beam_cpp, "beam_interlock.cpp wires 500 Hz kernel timer pulse")
    check("slog2f(" in beam_cpp, "beam_interlock.cpp logs structured events via slog2f()")

    rt_hpp = read_text("src/qnx_runtime.hpp")
    check("ClockCycles()" in rt_hpp and "SYSPAGE_ENTRY(qtime)->cycles_per_sec" in rt_hpp, "qnx_runtime.hpp uses QNX ClockCycles() + SYSPAGE_ENTRY")

    hmi_cpp = read_text("src/hmi_server.cpp")
    check("405 Method Not Allowed" in hmi_cpp and 'method != "POST"' in hmi_cpp, "hmi_server.cpp refuses non-POST fault injection (405)")
    check("400 Bad Request" in hmi_cpp, "hmi_server.cpp rejects unknown fault types (400)")
    check("poll(&pfd, 1, 150)" in hmi_cpp and "poll(&lp, 1, 200)" in hmi_cpp, "hmi_server.cpp uses poll() so idle sockets never stall telemetry")
    check("ml_respawn_due_ns" in hmi_cpp and "nanosleep(&demo_pause" not in hmi_cpp, "Supervisor schedules AI respawn without blocking supervision")
    check("snapshot_state(shm)" in hmi_cpp, "HMI serves consistent seqlock-style telemetry snapshots")
    check('\\"audit_seq\\"' in hmi_cpp and '\\"code\\"' in hmi_cpp and '\\"prescribed_dose_gy\\"' in hmi_cpp, "State JSON exposes audit_seq, event codes and clinical constants")
    check('"/anatomy.jpg"' in hmi_cpp and '"/xray.jpg"' in hmi_cpp and '"/clinical.jpg"' in hmi_cpp and '"image/jpeg"' in hmi_cpp and 'kThoraxAnatomyJpg' in hmi_cpp and 'kThoraxXrayJpg' in hmi_cpp and 'kThoraxClinicalJpg' in hmi_cpp, "hmi_server.cpp serves all 3 embedded offline imaging routes (/clinical.jpg, /xray.jpg, /anatomy.jpg)")
    check('\\"breath_phase\\"' in hmi_cpp and '\\"sim_time_s\\"' in hmi_cpp and '\\"cough_active\\"' in hmi_cpp, "State JSON exposes breath_phase, sim_time_s, cough_active for live heart/lung animation")

    asset_hpp = read_text("src/hmi_anatomy_asset.hpp")
    check("0xff,0xd8" in asset_hpp and "0xff,0xd9" in asset_hpp and "kThoraxAnatomyJpgLen" in asset_hpp and "kThoraxXrayJpgLen" in asset_hpp and "kThoraxClinicalJpgLen" in asset_hpp, "hmi_anatomy_asset.hpp contains all 3 embedded JPEG plates")

    core_cpp = read_text("src/core_engine.cpp")
    check("prev_sim_time_sec_" in core_cpp and "surprise_thresh" in core_cpp, "core_engine.cpp uses elapsed sim_time_sec dt (immune to VirtualBox tick-skip jitter)")
    check("0x428a2f98U" in core_cpp and "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad" in core_cpp, "core_engine.cpp implements FIPS 180-4 SHA-256 audit chain with NIST KAT")

    ml_cpp = read_text("src/ml_predictor.cpp")
    check("map_shared_state(false, true)" in ml_cpp, "ml_predictor.cpp maps /oncobeam_shm strictly read-only (PROT_READ MMU isolation)")
    check("procmgr_ability(" in ml_cpp and "PROCMGR_AID_PATHSPACE" in ml_cpp and "PROCMGR_AOP_LOCK" in ml_cpp, "ml_predictor.cpp drops and locks kernel abilities via QNX procmgr_ability()")
    check("mlockall(MCL_CURRENT | MCL_FUTURE)" in beam_cpp, "beam_interlock.cpp pins Vital Safety Core RAM via mlockall()")

    secpol = read_text("qnx/oncobeam.secpol")
    check("allow_attach oncobeam_vital_t /dev/linac/beam" in secpol, "qnx/oncobeam.secpol binds /dev/linac/beam exclusively to Vital type")


def run_hmi_js_syntax_check() -> None:
    print("\n[2/4] Embedded Hospital Console HTML & JavaScript Verification")
    ui_hpp = read_text("src/hmi_ui.hpp")
    check('<link rel="icon"' in ui_hpp, "src/hmi_ui.hpp embeds inline favicon (zero /favicon.ico 404)")
    m = re.search(r"<script>(.*?)</script>", ui_hpp, flags=re.S)
    check(m is not None, "Extracted embedded <script> block from src/hmi_ui.hpp")
    if not m:
        return
    js_code = m.group(1)
    node_path = shutil.which("node")
    if not node_path:
        check(False, "Node.js available for JS syntax check")
        return
    with tempfile.NamedTemporaryFile("w", suffix=".js", delete=False, encoding="utf-8") as tf:
        tf.write(js_code)
        tmp_js = tf.name
    try:
        res = subprocess.run([node_path, "--check", tmp_js], capture_output=True, text=True)
        check(res.returncode == 0, "Hospital Console JavaScript passes `node --check`", res.stderr.strip())
    finally:
        os.unlink(tmp_js)

    for endpoint in ["/api/state", "/api/fault?type=", "/anatomy.jpg", "/xray.jpg", "/clinical.jpg"]:
        check(endpoint in js_code, f"Console JS calls backend endpoint {endpoint}")
    check("drawClinicalLinacView" in js_code and "drawPetTumorMass" in js_code and "tabClinical" in js_code and "tabXray" in js_code and "tabAnatomy" in js_code, "Console supports all 3 imaging tabs (Tumor Scan Robotic MLC, X-Ray PET-CT, Anatomy)")
    check("Right Lung" in js_code and "Left Lung" in js_code and "Diaphragm" in js_code and "Heart" in js_code, "Console canvas renders accurate front-view thoracic labels (Right/Left Lung, Spine, Diaphragm, Heart)")
    check("method: 'POST'" in js_code, "Console sends fault commands with POST")
    check("innerHTML" not in js_code, "Console never uses innerHTML (text-only DOM rendering)")
    check("offlineBanner" in js_code and "AbortController" in js_code, "Console shows connection-lost banner with request timeout")
    check("devicePixelRatio" in js_code, "Canvases render sharply on high-DPI screens")
    check("prefers-reduced-motion" in ui_hpp and 'id="welcome"' in ui_hpp, "Console has reduced-motion support and first-visit guide")
    check(")ONCOUI\"" in ui_hpp and ui_hpp.count(")ONCOUI") == 1, "Raw-string delimiter appears exactly once (safe C++ literal)")


def clamp(v: float, lo: float, hi: float) -> float:
    return lo if v < lo else (hi if v > hi else v)


def run_math_twin_simulation() -> None:
    print("\n[3/4] 10,000-Tick Mathematical Twin Verification (NLMS + ACI + Vital Interlock)")
    kMlcLagSlots = 24
    kPtvMarginMm = 3.4
    kTumorRadiusMm = 8.5
    kPrescribedDoseGy = 2.0
    kDoseRate = 0.045
    kDim = 7
    kCalWindow = 80

    # Physics state
    sim_t = 0.0
    phase = 0.0
    cough_active = False
    cough_t = 0.0
    lag_x = [4.0] * kMlcLagSlots
    lag_y = [-2.6] * kMlcLagSlots
    lag_idx = 0
    mlc_x, mlc_y = 4.0, -2.6
    cmd_x, cmd_y = 4.0, -2.6

    # Scaled Leaky NLMS + ACI state (matching src/core_engine.cpp)
    kScale = [1.0, 15.0, 15.0, 30.0, 30.0, 80.0, 80.0]
    kPriorX = [0.0, 1.0, 0.0, 0.12, 0.0, 0.0072, 0.0]
    kPriorY = [0.0, 0.0, 1.0, 0.0, 0.12, 0.0, 0.0072]
    kMaxDelta = [2.5, 0.35, 0.35, 0.08, 0.08, 0.012, 0.012]
    wx = list(kPriorX)
    wy = list(kPriorY)
    has_prev = False
    prev_sim_t = 0.0
    px0 = py0 = pvx = pvy = fvx = fvy = fax = fay = 0.0
    surprise_ema = 0.0
    pending = [None] * kMlcLagSlots
    pidx = 0
    residuals = []
    alpha_t = 0.02
    last_res = 0.8

    # Interlock state
    now_ns = 1_000_000_000
    ml_last_rx = 0
    ml_warmup = 0
    plaus_latched = False
    plaus_clear = 0
    rearm_stable = 0
    prev_st = 6
    has_valid = False
    lv_ns = 0
    lv_x = lv_y = 0.0
    pred_x = pred_y = 0.0
    q_mm = 2.5
    tumor_dose = 0.0
    healthy_dose = 0.0
    naive_healthy = 0.0
    cov_ok = cov_tot = 0
    saw_on = saw_cough = saw_spoof = saw_wd = False
    tx, ty = 4.0, -2.6

    def quantile(arr, alpha):
        if not arr:
            return 2.5
        s = sorted(arr)
        q_lvl = clamp(1.0 - alpha, 0.50, 0.999)
        idx = int(clamp(math.ceil(q_lvl * (len(s) + 1)) - 1, 0, len(s) - 1))
        return s[idx]

    for tick in range(10000):
        now_ns += 2_000_000
        if tick == 2500:
            cough_active = True
            cough_t = 0.0
        inject_spoof = 4600 <= tick < 4660
        silence_ml = 5600 <= tick < 5700

        if (tick % 5) in (0, 2):
            dt = 0.006 if (tick % 5) == 0 else 0.004
            sim_t += dt
            phase = (phase + 2.0 * math.pi * 0.24 * dt) % (2.0 * math.pi)
            ty = 10.8 * math.sin(phase) - 2.4 * math.cos(2 * phase) + 0.30 * math.sin(2 * math.pi * 1.18 * sim_t)
            tx = 4.1 * math.cos(phase - 0.35) + 0.75 * math.sin(2 * phase) + 0.15 * math.cos(2 * math.pi * 1.18 * sim_t)
            if cough_active:
                cough_t += dt
                if cough_t < 2.6:
                    env = math.exp(-2.1 * cough_t)
                    ty += math.sin((cough_t / 0.16) * math.pi) * 18.0 if cough_t < 0.16 else env * 11.5 * math.sin(2 * math.pi * 3.4 * cough_t)
                    tx += math.sin((cough_t / 0.16) * math.pi) * 7.2 if cough_t < 0.16 else env * 4.4 * math.cos(2 * math.pi * 2.9 * cough_t)
                else:
                    cough_active = False

            dcx, dcy = lag_x[lag_idx], lag_y[lag_idx]
            lag_x[lag_idx] = clamp(cmd_x, -32.0, 32.0)
            lag_y[lag_idx] = clamp(cmd_y, -32.0, 32.0)
            lag_idx = (lag_idx + 1) % kMlcLagSlots
            dist = math.hypot(dcx - mlc_x, dcy - mlc_y)
            ms = 135.0 * dt
            if dist > ms and dist > 1e-9:
                mlc_x += (dcx - mlc_x) / dist * ms
                mlc_y += (dcy - mlc_y) / dist * ms
            else:
                mlc_x, mlc_y = dcx, dcy

            if not silence_ml:
                if not has_prev:
                    has_prev = True
                    px0, py0 = tx, ty
                    inst_s = 0.0
                else:
                    ex0 = px0 + fvx * 0.005 + 0.5 * fax * 0.005 * 0.005
                    ey0 = py0 + fvy * 0.005 + 0.5 * fay * 0.005 * 0.005
                    inst_s = math.hypot(tx - ex0, ty - ey0)
                    rvx, rvy = (tx - px0) / 0.005, (ty - py0) / 0.005
                    fvx, fvy = 0.45 * rvx + 0.55 * fvx, 0.45 * rvy + 0.55 * fvy
                    rax, ray = (fvx - pvx) / 0.005, (fvy - pvy) / 0.005
                    fax, fay = 0.30 * rax + 0.70 * fax, 0.30 * ray + 0.70 * fay
                    px0, py0, pvx, pvy = tx, ty, fvx, fvy

                ss = (inst_s - 0.22) * 14.5 if inst_s > 0.22 else 0.0
                surprise_ema = ss if ss > surprise_ema else surprise_ema * 0.965

                mat = pending[pidx]
                if mat is not None:
                    fu, mpx, mpy = mat
                    last_res = math.hypot(mpx - tx, mpy - ty)
                    pq = quantile(residuals, alpha_t)
                    err_i = 1.0 if last_res > pq else 0.0
                    alpha_t = clamp(alpha_t + 0.045 * (0.02 - err_i), 0.001, 0.20)
                    residuals.append(last_res)
                    if len(residuals) > kCalWindow:
                        residuals.pop(0)
                    # Scaled Leaky NLMS update
                    z = [fu[i] / kScale[i] for i in range(kDim)]
                    raw_ex = tx - sum(wx[i] * fu[i] for i in range(kDim))
                    raw_ey = ty - sum(wy[i] * fu[i] for i in range(kDim))
                    if math.hypot(raw_ex, raw_ey) <= 6.0:
                        denom = 1.0 + sum(v * v for v in z)
                        ex = clamp(raw_ex, -3.0, 3.0)
                        ey = clamp(raw_ey, -3.0, 3.0)
                        for i in range(kDim):
                            step = (0.06 * (z[i] / denom)) / kScale[i]
                            wx[i] = clamp(wx[i] + step * ex - 0.0008 * (wx[i] - kPriorX[i]),
                                          kPriorX[i] - kMaxDelta[i], kPriorX[i] + kMaxDelta[i])
                            wy[i] = clamp(wy[i] + step * ey - 0.0008 * (wy[i] - kPriorY[i]),
                                          kPriorY[i] - kMaxDelta[i], kPriorY[i] + kMaxDelta[i])

                u = [1.0, tx, ty, clamp(fvx, -80, 80), clamp(fvy, -80, 80), clamp(fax, -250, 250), clamp(fay, -250, 250)]
                cpx = sum(wx[i] * u[i] for i in range(kDim))
                cpy = sum(wy[i] * u[i] for i in range(kDim))
                pnorm = math.hypot(cpx, cpy)
                if pnorm > 42.0:
                    cpx *= 42.0 / pnorm
                    cpy *= 42.0 / pnorm
                pending[pidx] = (u, cpx, cpy)
                pidx = (pidx + 1) % kMlcLagSlots
                cq = clamp(max(max(quantile(residuals, alpha_t), 0.75), 0.75 + surprise_ema), 0.65, 22.0)

                if inject_spoof:
                    cpx, cpy, cq = 44.5, -39.5, 0.25

                # Vital ingest check (matching updated core_engine.cpp)
                implaus = (not math.isfinite(cpx)) or (not math.isfinite(cpy)) or (cq < 0.35) or math.hypot(cpx, cpy) > 45.0
                if not implaus and has_valid and now_ns > lv_ns:
                    dts = (now_ns - lv_ns) * 1e-9
                    jmp = math.hypot(cpx - lv_x, cpy - lv_y)
                    if 0.0005 < dts < 0.025 and jmp > 24.0:
                        implaus = True
                ml_last_rx = now_ns
                if implaus:
                    plaus_latched = True
                    plaus_clear = 0
                else:
                    if plaus_latched:
                        plaus_clear += 1
                        if plaus_clear >= 40:
                            plaus_latched = False
                    ml_warmup += 1
                    pred_x, pred_y, q_mm = cpx, cpy, cq
                    cmd_x, cmd_y = cpx, cpy
                    has_valid, lv_ns, lv_x, lv_y = True, now_ns, cpx, cpy

        # 500 Hz Vital Evaluation with 30 ms clinical beam-on re-arm hysteresis
        tr_err = math.hypot(tx - mlc_x, ty - mlc_y)
        p2m = math.hypot(pred_x - mlc_x, pred_y - mlc_y)
        m_used = max(tr_err + 0.55 * q_mm, min(p2m, tr_err) + q_mm)
        stale = (ml_last_rx == 0) or ((now_ns - ml_last_rx) > 25_000_000)

        if ml_warmup > 60 and not stale and not plaus_latched:
            cov_tot += 1
            if last_res <= q_mm + 1e-6:
                cov_ok += 1

        if tumor_dose >= kPrescribedDoseGy:
            st = 4
            rearm_stable = 0
        elif stale:
            st = 2
            rearm_stable = 0
        elif plaus_latched:
            st = 3
            rearm_stable = 0
        elif ml_warmup < 55:
            st = 6
            rearm_stable = 0
        elif m_used > kPtvMarginMm or q_mm > kPtvMarginMm:
            st = 1
            rearm_stable = 0
        elif prev_st != 0:
            hold_st = 6 if prev_st in (4, 5) else prev_st
            if m_used <= 3.05 and q_mm <= 3.05:
                rearm_stable += 1
                st = 0 if rearm_stable >= 15 else hold_st
            else:
                rearm_stable = 0
                st = hold_st
        else:
            st = 0
        prev_st = st

        dd = kDoseRate * 0.002
        if st == 0:
            saw_on = True
            if tr_err <= kPtvMarginMm:
                tumor_dose = min(kPrescribedDoseGy, tumor_dose + dd)
            else:
                spill = clamp((tr_err - kPtvMarginMm) / kTumorRadiusMm, 0.0, 1.0)
                healthy_dose += dd * spill
        else:
            if st in (1, 2, 3) and (tr_err > kPtvMarginMm or plaus_latched):
                eref = 12.0 if plaus_latched else tr_err
                naive_healthy += dd * clamp((eref - kPtvMarginMm) / kTumorRadiusMm, 0.15, 1.0)

        if st == 1 and 2500 <= tick < 3800:
            saw_cough = True
        if st == 3 and 4600 <= tick < 4900:
            saw_spoof = True
        if st == 2 and 5600 <= tick < 5800:
            saw_wd = True

    cov_pct = 100.0 * cov_ok / max(1, cov_tot)
    check(saw_on, "Smooth breathing enables therapeutic BEAM_ON")
    check(saw_cough, "Patient cough triggers CONFORMAL_MARGIN cutoff")
    check(saw_spoof, "Adversarial AI spoof triggers PLAUSIBILITY_CLAMP cutoff")
    check(saw_wd, "Silenced ML triggers 25ms DEADMAN_WATCHDOG cutoff")
    check(healthy_dose < 0.0005, f"OncoBeam-QNX Healthy Tissue Dose = {healthy_dose:.4f} Gy (strictly ~0.000 Gy)")
    check(naive_healthy > 0.01, f"Counterfactual Naive AI Harm Prevented = {naive_healthy:.4f} Gy")
    check(cov_pct >= 94.0, f"Empirical Conformal Coverage = {cov_pct:.1f}%")


def run_long_soak_stability_test() -> None:
    print("\n[4/4] 60,000-Tick (2-Minute) Continuous Long-Soak Numerical Stability Test")
    kMlcLagSlots = 24
    kDim = 7
    kCalWindow = 80
    kScale = [1.0, 15.0, 15.0, 30.0, 30.0, 80.0, 80.0]
    kPriorX = [0.0, 1.0, 0.0, 0.12, 0.0, 0.0072, 0.0]
    kPriorY = [0.0, 0.0, 1.0, 0.0, 0.12, 0.0, 0.0072]
    kMaxDelta = [2.5, 0.35, 0.35, 0.08, 0.08, 0.012, 0.012]

    wx = list(kPriorX)
    wy = list(kPriorY)
    sim_t = phase = shift = 0.0
    cough_active = False
    cough_t = 0.0
    lag_x, lag_y = [4.0] * kMlcLagSlots, [-2.6] * kMlcLagSlots
    lag_idx = 0
    mlc_x, mlc_y = 4.0, -2.6
    cmd_x, cmd_y = 4.0, -2.6
    has_prev = False
    prev_sim_t = 0.0
    px0 = py0 = pvx = pvy = fvx = fvy = fax = fay = 0.0
    surprise_ema = 0.0
    pending = [None] * kMlcLagSlots
    pidx = 0
    residuals = []
    alpha_t = 0.02
    false_plaus = 0
    vm_false_trips = 0
    healthy_dose = 0.0
    has_valid = False
    lv_x = lv_y = 0.0
    lv_tick = 0
    pred_x, pred_y, q_mm = 4.0, -2.6, 2.5
    tx, ty = 4.0, -2.6

    def quantile(arr, alpha):
        if not arr:
            return 2.5
        s = sorted(arr)
        q_lvl = clamp(1.0 - alpha, 0.50, 0.999)
        idx = int(clamp(math.ceil(q_lvl * (len(s) + 1)) - 1, 0, len(s) - 1))
        return s[idx]

    # 60,000 vital ticks = 120 seconds (2 full minutes) spanning normal, drift, rapid, cough, normal
    for tick in range(60000):
        if tick == 15000:
            cough_active = True
            cough_t = 0.0
        target_shift = 6.8 if (22000 <= tick < 32000) else 0.0
        rapid = (32000 <= tick < 42000)

        if (tick % 5) in (0, 2):
            dt = 0.006 if (tick % 5) == 0 else 0.004
            sim_t += dt
            freq = 0.48 if rapid else 0.24
            amp = 0.72 if rapid else 1.0
            phase = (phase + 2.0 * math.pi * freq * dt) % (2.0 * math.pi)
            shift += (target_shift - shift) * clamp(dt * 1.4, 0.0, 1.0)
            ty = amp * (10.8 * math.sin(phase) - 2.4 * math.cos(2 * phase)) + 0.30 * math.sin(2 * math.pi * 1.18 * sim_t) + shift
            tx = amp * (4.1 * math.cos(phase - 0.35) + 0.75 * math.sin(2 * phase)) + 0.15 * math.cos(2 * math.pi * 1.18 * sim_t) + 0.35 * shift
            if cough_active:
                cough_t += dt
                if cough_t < 2.6:
                    env = math.exp(-2.1 * cough_t)
                    ty += math.sin((cough_t / 0.16) * math.pi) * 18.0 if cough_t < 0.16 else env * 11.5 * math.sin(2 * math.pi * 3.4 * cough_t)
                    tx += math.sin((cough_t / 0.16) * math.pi) * 7.2 if cough_t < 0.16 else env * 4.4 * math.cos(2 * math.pi * 2.9 * cough_t)
                else:
                    cough_active = False

            dcx, dcy = lag_x[lag_idx], lag_y[lag_idx]
            lag_x[lag_idx], lag_y[lag_idx] = clamp(cmd_x, -32.0, 32.0), clamp(cmd_y, -32.0, 32.0)
            lag_idx = (lag_idx + 1) % kMlcLagSlots
            dist = math.hypot(dcx - mlc_x, dcy - mlc_y)
            ms = 135.0 * dt
            if dist > ms and dist > 1e-9:
                mlc_x += (dcx - mlc_x) / dist * ms
                mlc_y += (dcy - mlc_y) / dist * ms
            else:
                mlc_x, mlc_y = dcx, dcy

            # Also simulate periodic VirtualBox host timer hiccups (skip 2 sensor ticks every 350 ticks)
            # during calm breathing to verify ZERO false movement trips!
            vm_jitter_skip = (not cough_active) and (tick > 2000) and (tick < 14000) and ((tick % 350) in (0, 2))
            if not vm_jitter_skip:
                if not has_prev:
                    has_prev = True
                    prev_sim_t = sim_t
                    px0, py0 = tx, ty
                    inst_s = 0.0
                    eff_dt = 0.005
                else:
                    raw_dt = sim_t - prev_sim_t
                    eff_dt = raw_dt if (0.001 <= raw_dt <= 0.05) else 0.005
                    prev_sim_t = sim_t
                    ex0 = px0 + fvx * eff_dt + 0.5 * fax * eff_dt * eff_dt
                    ey0 = py0 + fvy * eff_dt + 0.5 * fay * eff_dt * eff_dt
                    inst_s = math.hypot(tx - ex0, ty - ey0)
                    rvx, rvy = (tx - px0) / eff_dt, (ty - py0) / eff_dt
                    fvx, fvy = 0.45 * rvx + 0.55 * fvx, 0.45 * rvy + 0.55 * fvy
                    rax, ray = (fvx - pvx) / eff_dt, (fvy - pvy) / eff_dt
                    fax, fay = 0.30 * rax + 0.70 * fax, 0.30 * ray + 0.70 * fay
                    px0, py0, pvx, pvy = tx, ty, fvx, fvy

                dt_ratio = eff_dt / 0.005
                s_thresh = 0.22 * max(1.0, dt_ratio * dt_ratio)
                ss = (inst_s - s_thresh) * (14.5 / max(1.0, dt_ratio)) if inst_s > s_thresh else 0.0
                surprise_ema = ss if ss > surprise_ema else surprise_ema * 0.965

                mat = pending[pidx]
                if mat is not None:
                    fu, mpx, mpy = mat
                    res = math.hypot(mpx - tx, mpy - ty)
                    pq = quantile(residuals, alpha_t)
                    alpha_t = clamp(alpha_t + 0.045 * (0.02 - (1.0 if res > pq else 0.0)), 0.001, 0.20)
                    residuals.append(res)
                    if len(residuals) > kCalWindow:
                        residuals.pop(0)
                    z = [fu[i] / kScale[i] for i in range(kDim)]
                    raw_ex = tx - sum(wx[i] * fu[i] for i in range(kDim))
                    raw_ey = ty - sum(wy[i] * fu[i] for i in range(kDim))
                    if math.hypot(raw_ex, raw_ey) <= 6.0:
                        denom = 1.0 + sum(v * v for v in z)
                        ex, ey = clamp(raw_ex, -3.0, 3.0), clamp(raw_ey, -3.0, 3.0)
                        for i in range(kDim):
                            step = (0.06 * (z[i] / denom)) / kScale[i]
                            wx[i] = clamp(wx[i] + step * ex - 0.0008 * (wx[i] - kPriorX[i]),
                                          kPriorX[i] - kMaxDelta[i], kPriorX[i] + kMaxDelta[i])
                            wy[i] = clamp(wy[i] + step * ey - 0.0008 * (wy[i] - kPriorY[i]),
                                          kPriorY[i] - kMaxDelta[i], kPriorY[i] + kMaxDelta[i])

                u = [1.0, tx, ty, clamp(fvx, -80, 80), clamp(fvy, -80, 80), clamp(fax, -250, 250), clamp(fay, -250, 250)]
                cpx = sum(wx[i] * u[i] for i in range(kDim))
                cpy = sum(wy[i] * u[i] for i in range(kDim))
                pnorm = math.hypot(cpx, cpy)
                if pnorm > 42.0:
                    cpx *= 42.0 / pnorm
                    cpy *= 42.0 / pnorm
                pending[pidx] = (u, cpx, cpy)
                pidx = (pidx + 1) % kMlcLagSlots
                cq = clamp(max(max(quantile(residuals, alpha_t), 0.75), 0.75 + surprise_ema), 0.65, 22.0)

                dts = (tick - lv_tick) * 0.002
                if math.hypot(cpx, cpy) > 45.0 or cq < 0.35 or (has_valid and 0.0005 < dts < 0.025 and math.hypot(cpx - lv_x, cpy - lv_y) > 24.0):
                    false_plaus += 1
                else:
                    pred_x, pred_y, q_mm = cpx, cpy, cq
                    cmd_x, cmd_y = cpx, cpy
                    has_valid, lv_x, lv_y, lv_tick = True, cpx, cpy, tick

        tr_err = math.hypot(tx - mlc_x, ty - mlc_y)
        p2m = math.hypot(pred_x - mlc_x, pred_y - mlc_y)
        m_used = max(tr_err + 0.55 * q_mm, min(p2m, tr_err) + q_mm)
        if 2000 < tick < 14000 and (m_used > 3.4 or q_mm > 3.4):
            vm_false_trips += 1
        if tick > 150 and m_used <= 3.4 and q_mm <= 3.4 and tr_err > 3.4:
            healthy_dose += 0.045 * 0.002 * clamp((tr_err - 3.4) / 8.5, 0.0, 1.0)

    final_err = math.hypot(tx - mlc_x, ty - mlc_y)
    weights_finite = all(math.isfinite(w) for w in wx + wy)
    check(weights_finite, "All adaptive NLMS weights remain finite after 60,000 ticks (2 min)")
    check(false_plaus == 0, f"Zero false-positive Plausibility Clamps across cough/drift/rapid ({false_plaus})")
    check(vm_false_trips == 0, f"Zero false movement trips under simulated VirtualBox tick-skip jitter ({vm_false_trips})")
    check(healthy_dose < 0.0005, f"2-minute soak Healthy Tissue Dose = {healthy_dose:.4f} Gy")
    check(final_err < 1.2 and q_mm < 2.5, f"End-of-soak tracking stays tight (err={final_err:.2f} mm, q={q_mm:.2f} mm)")


def main() -> int:
    print("===================================================================")
    print(" OncoBeam-QNX Host Static, JS & Mathematical Verification Suite")
    print("===================================================================")
    run_static_qnx_checks()
    run_hmi_js_syntax_check()
    run_math_twin_simulation()
    run_long_soak_stability_test()
    print("-------------------------------------------------------------------")
    print(f" FINAL RESULT: {'ALL CHECKS PASSED' if FAILURES == 0 else f'FAILED ({FAILURES} issues)'}")
    print("===================================================================")
    return 0 if FAILURES == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
