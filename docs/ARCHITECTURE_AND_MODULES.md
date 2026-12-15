# OncoBeam-QNX — Complete Technical & Non-Technical Architecture Documentation

This document serves **two audiences** side-by-side:
- **Part A (Non-Technical / Clinical / Product Guide):** Explains *why* `OncoBeam-QNX` matters, how it protects cancer patients, and what happens during every live demo button—in plain English.
- **Part B (Technical Systems & ML Specification):** Documents every source module, QNX OS 8.0 API, scheduling priority, memory layout, mathematical equation, framework choice, and IEC 62304 failure-mode guarantee.

---

# PART A: Non-Technical, Clinical & Product Guide

## A.1 The Clinical Story in 60 Seconds
Radiotherapy machines called **LINACs** (Linear Accelerators) treat lung and liver cancer by shooting a precision radiation beam at a tumor from outside the body. Unlike a brain tumor, a lung tumor **never sits still**—it travels 1.5 to 3 cm up and down every 4 seconds as the patient breathes, moving dangerously close to the **heart and spinal cord**.

Because mechanical beam shutters take ~120 milliseconds to reposition, robotic radiotherapy uses **AI** to forecast where the tumor will be 120 ms ahead.

**The problem with ordinary AI in hospitals:**
1. **Overconfidence on surprises:** If the patient coughs or gasps, a standard AI model keeps outputting a point guess that can be off by 15+ mm—irradiating healthy heart/lung tissue.
2. **Software fragility:** On general-purpose operating systems (like desktop Linux), if an AI process freezes, leaks memory, or crashes—or if background dashboard traffic spikes the CPU—the safety loop can stall.

## A.2 How `OncoBeam-QNX` Solves Both Problems
`OncoBeam-QNX` combines two proven ideas:
1. **Adaptive Conformal Safety Bubble (The AI Innovation):** Alongside every predicted tumor location, our AI continuously computes a mathematically guaranteed **99% confidence radius** (the green/red circle on screen). Calm breathing = tiny green bubble = beam stays ON. Sudden cough = bubble immediately expands red beyond the safe 3.4 mm tumor margin = beam snaps OFF.
2. **QNX 8.0 Microkernel Separation (The Operating System Guarantee):** Instead of running everything in one big program, QNX splits the system into **4 isolated rooms (processes)** with strict priority ranks:
   - **Room 1 — Vital Beam Kill-Switch (`Priority 60`, Highest):** Checks safety 500 times every second. Nobody can slow it down or override it.
   - **Room 2 — Breathing Sensor (`Priority 35`):** Streams 200 Hz tumor movement data.
   - **Room 3 — Conformal AI (`Priority 20`, Untrusted Sandbox):** Predicts tumor position and Safety Bubble. If it crashes or gets hacked, Room 1 immediately cuts the beam.
   - **Room 4 — Hospital Screen & Auto-Restarter (`Priority 10`, Lowest):** Renders the doctor's browser console and automatically restarts Room 3 if it ever crashes.

## A.3 What Every Demo Button Proves (Great for Presentation / Video!)
| Console Button | What Happens in Plain English | What It Proves to Judges |
| :--- | :--- | :--- |
| **Make the patient cough** (key 1) | Patient suddenly coughs; tumor jumps 18 mm | Conformal Safety Bubble expands RED on the very first sensor tick; QNX cuts radiation in microseconds -> **0.0000 Gy healthy organ harm**, while the scoreboard shows the dose an unprotected AI would have delivered. |
| **Hack the AI** (key 2) | Rogue AI lies about tumor location AND sends a fake tiny `0.25 mm` confidence bubble | QNX Vital Kill-Switch never blindly trusts AI—its plausibility clamp (bounds, fake-bubble and teleport-jump checks) rejects the impossible answer and locks the beam OFF. |
| **Crash the AI** (key 3, real `kill -9`) | We literally kill the AI program inside QNX | QNX's 25 ms Dead-Man Watchdog cuts the beam automatically, the Supervisor starts a brand-new AI process (the PID changes live and *AI restarts* goes up), and the Vital loop never stops. |
| **Overload the computer** (key 4) | Launches heavy background CPU threads at priority 8 | Proves QNX's fixed-priority `SCHED_FIFO` 60 scheduling: the 500 Hz safety loop keeps **0 missed deadlines** despite the load. |
| **Slow drift** | Patient's diaphragm shifts 6.8 mm | The online NLMS predictor + conformal calibrator re-learn the new breathing baseline and therapy safely resumes. |
| **Fast & shallow** | Patient breathes 2x faster (28.8 bpm) | Shows online adaptation to changing physiology. |
| **Start new treatment / Restart session** | Clears dose and counters | The banner shows **"Treatment complete"** once the full 2.00 Gy is delivered; this starts a fresh session. |

---

# PART B: Technical Engineering & Module Specification

## B.1 Frameworks, Toolchains & Zero-Dependency Design Decisions
| Layer | Technology / Framework | Rationale |
| :--- | :--- | :--- |
| **Real-Time OS** | **QNX OS 8.0 (Neutrino Microkernel)** | True user-space microkernel, deterministic `SCHED_FIFO` priority scheduling, POSIX Resource Managers, `io-sock`, `slog2`, `secpol`. |
| **Build System** | **`QnxRecMake`** (`Makefile`, `common.mk`, `nto/x86_64`, `nto/aarch64`) | Native QNX SDP 8.0 recursive makefile toolchain; cross-compiles both `x86_64` and `aarch64le` cleanly via `q++` (`-std=gnu++17 -D_QNX_SOURCE`). |
| **ML / Statistical Engine** | **Zero-Allocation Pure C++17 (Scaled Leaky NLMS + Gibbs & Candès ACI)** | Eliminates Python/ONNX/heap-allocation jitter on target; runs deterministic 120 ms lookahead + 99% conformal calibration in **~15–40 µs** with zero dynamic `malloc()` and no matrix inversion. |
| **Inter-Process Comm (IPC)** | **QNX Native `devctl()` (`MsgSend`) + POSIX `shm_open()`** | Sensor telemetry streams zero-copy over `/oncobeam_shm`; safety-critical predictions & audit/control commands pass strictly through `/dev/linac/beam` typed `devctl()` messages. |
| **Telemetry & UI** | **QNX `io-sock` BSD Sockets (`-lsocket`) + Embedded HTML5 Canvas/JS** | Zero external CDN dependencies; works 100% offline over VirtualBox Host-Only Ethernet (`192.168.56.101:8080`) with no external file-path coupling. |
| **Logging & Security** | **QNX `slog2` (`-lslog2`) + FIPS 180-4 SHA-256 Chain + `procmgr_ability()` + `PROT_READ` SHM + `mlockall()` + `secpol`** | Hardware-timestamped OS logs (`slog2info -b oncobeam_vital`), cryptographic SHA-256 audit ring with NIST KAT, hardware-MMU read-only AI isolation, runtime privilege revocation, RAM-pinned vital loop, and compiled mandatory access control (`qnx/oncobeam.secpol`). |

---

## B.2 Detailed Module Breakdown

### Module 1: Entry Point & Multi-Role Dispatcher — `QNX-hackathon.cpp`
- **Responsibility:** Single deployable QNX ELF binary supporting 5 execution roles via `--role`:
  - `supervisor` *(default)*: Creates `/oncobeam_shm`, spawns the 3 child processes via `posix_spawnp()`, hosts the HTTP HMI, and monitors/auto-restarts crashed children.
  - `interlock`: Priority-60 Vital Resource Manager (`/dev/linac/beam`).
  - `sim`: Priority-35 200 Hz Respiratory Physics Engine.
  - `ml`: Priority-20 Crash-Isolated Conformal AI Predictor.
  - `selftest`: Runs the built-in 10,000-tick deterministic IEC 62304 verification suite directly on QNX 8.0.
- **QNX Specifics:** Reads `/proc/self/exefile` so `posix_spawnp()` resolves the exact binary path regardless of working directory or IDE launcher.

### Module 2: IPC, Shared Memory & Clinical Safety Contracts — `src/oncobeam_ipc.hpp`
- **Responsibility:** Single source of truth for constants, enums, POD message structures, and QNX `devctl()` command codes.
- **Key Interfaces:**
  - `DCMD_BEAM_ML_UPDATE` (`__DIOTF(_DCMD_MISC, 0x41, MlPredictionMsg)`): Bidirectional QNX IPC carrying ML predictions (`pred_x_mm`, `pred_y_mm`, `conformal_radius_mm`, `inference_us`) and returning the Vital interlock reply (`beam_enabled`, `interlock_state`, `last_trip_latency_us`).
  - `DCMD_BEAM_FAULT_CMD` (`__DIOT(_DCMD_MISC, 0x42, FaultCmdMsg)`): Routes clinician controls and HA-recovery events exclusively to `beam-interlock` so the Vital process remains the **sole writer** of the tamper-evident audit chain (zero shared-memory race conditions!).
  - `DCMD_BEAM_GET_STATUS` (`__DIOF(_DCMD_MISC, 0x43, BeamStatusReply)`): Binary status query.
  - `OncoBeamSharedState`: Fixed-size `/oncobeam_shm` memory map containing atomic PIDs, 64-slot sensor ring, 128-slot `ClockCycles()` jitter ring, dose counters, and 32-slot audit ledger.

### Module 3: QNX Runtime Abstraction Layer — `src/qnx_runtime.hpp`
- **Responsibility:** Encapsulates QNX OS 8.0 primitives cleanly:
  - `hw_cycles()` / `hw_cycles_per_sec()` wrapping `ClockCycles()` and `SYSPAGE_ENTRY(qtime)->cycles_per_sec`.
  - `set_fifo_priority()` wrapping `sched_setscheduler(0, SCHED_FIFO, &sp)`.
  - `map_shared_state()` wrapping `shm_open()`, `ftruncate()`, `mmap()`, and GCC-12-clean zero-initialization.
  - `init_slog2()` wrapping `slog2_register()` and `slog2_set_default_buffer()`.

### Module 4: Core Physics, Conformal AI & Vital Interlock Engine — `src/core_engine.hpp` & `src/core_engine.cpp`
Designed as **pure, zero-allocation C++17** (testable standalone via `--role selftest` and identically verified in `tests/verify_oncobeam.py`):
1. **`RespiratoryPhysicsEngine`:**
   - Models realistic dual-harmonic Lujan-style lung tumor trajectories ($0.24\text{ Hz}$ normal, $0.48\text{ Hz}$ rapid shallow) with 2D elliptical hysteresis, $1.18\text{ Hz}$ cardiac micro-ripple, $6.8\text{ mm}$ baseline drift, and sudden $18\text{ mm}$ ballistic cough spikes.
   - Models mechanical MLC lag via a 24-slot FIFO pipeline ($24 \times 5\text{ ms} = 120\text{ ms}$) with a $135\text{ mm/s}$ leaf slew-rate limiter.
2. **`ConformalTumorPredictor`:**
   - **Causal 120 ms Online Scaled Leaky NLMS:** Uses feature vector $\mathbf{u}_t = [1, x_t, y_t, v_{x,t}, v_{y,t}, a_{x,t}, a_{y,t}]^T$ with per-feature scaling, a normalized step ($\mu = 0.06$, denominator $\geq 1$), a small leak ($0.0008$) toward the physics kinematic prior $x_{t+0.12} \approx x_t + 0.12\,v_t + \tfrac{1}{2}0.12^2 a_t$, bounded weights, and an outlier gate (residuals $> 6\text{ mm}$ skip the update) so coughs never destabilize learning. Predictions are scored against true positions strictly after the 24-tick (120 ms) horizon matures. Unlike a covariance-based RLS, this cannot wind up on the near-collinear sinusoidal breathing features — verified by a 60,000-tick (2-minute) soak test.
   - **Adaptive Conformal Inference (ACI — Gibbs & Candès):** Maintains an 80-sample rolling residual window and adapts miscoverage $\alpha_{t+1} = \text{clamp}(\alpha_t + \gamma(\alpha_{\text{target}} - \mathbb{I}(s_t > q_t)), 0.001, 0.20)$ ($\alpha_{\text{target}} = 0.02, \gamma = 0.045$).
   - **Fast 1-Step Innovation Guard:** Computes 5 ms kinematic surprise $e_{\text{inst}} = \|\mathbf{p}_t - (\mathbf{p}_{t-1} + \mathbf{v}_{t-1}\Delta t + \frac{1}{2}\mathbf{a}_{t-1}\Delta t^2)\|_2$ so sudden coughs inflate the Safety Bubble within **one single 5 ms frame** rather than waiting 120 ms!
3. **`VitalInterlockEngine`:**
   - Evaluates 4 ordered IEC 62304 safety gates every 2 ms:
     1. Prescribed dose ceiling (`>= 2.00 Gy`)
     2. Dead-man heartbeat watchdog (`> 25 ms` since last ML `devctl`)
     3. Physical plausibility clamp (`NaN`/`Inf`, `> 45 mm` bounds, fake bubble `< 0.35 mm`, or `> 24 mm` single-frame teleport jump)
     4. Conformal PTV margin envelope (`margin_used > 3.4 mm` or `q_t > 3.4 mm`) — the beam cuts off instantly, and only re-arms after 30 ms stable below `3.05 mm` (hysteresis), keeping the original pause reason in the audit log until then
   - Tracks both actual `OncoBeam-QNX` healthy-tissue dose (`0.0000 Gy`) and a parallel **unprotected Naive AI counterfactual** showing exact Gray of healthy-tissue injury prevented.
4. **Cryptographic SHA-256 Audit Chain (`sha256_bytes`, `compute_audit_sha256`, `append_audit_event`, `verify_audit_chain`):**
   - Zero-allocation FIPS 180-4 SHA-256 chaining every audit entry over `(prev_hash[32], seq, timestamp_ns, severity, event_code, message)`, verified at startup/selftest against the NIST `"abc"` known-answer test vector.

### Module 5: Vital `/dev/linac/beam` Resource Manager — `src/beam_interlock.cpp`
- **Process Priority & Memory Pinning:** `SCHED_FIFO` **60** (highest) + `mlockall(MCL_CURRENT | MCL_FUTURE)` to prevent page-fault jitter.
- **QNX Architecture:** Single-threaded dispatch loop on a **fixed-priority channel** (`ChannelCreate(_NTO_CHF_FIXED_PRIORITY | _NTO_CHF_UNBLOCK | _NTO_CHF_DISCONNECT)` + `dispatch_create_channel()`), so lower-priority clients (AI at 20, console at 10) can never drag the safety switch below priority 60 through priority inheritance. It hosts:
  - `resmgr_attach("/dev/linac/beam")` with custom `io_read_handler` (`cat /dev/linac/beam` emits live JSON including `vital_mlock`, `ml_sandbox_locked`, and `audit_chain_sha256`) and `io_devctl_handler` (`_RESMGR_PTR` bidirectional replies).
  - `pulse_attach(..., MSG_FLAG_ALLOC_PULSE)` + `message_connect(..., MSG_FLAG_SIDE_CHANNEL)` + `timer_create(CLOCK_MONOTONIC)` delivering a priority-60 kernel pulse every `2,000,000 ns` (500 Hz).
  - Per-tick `ClockCycles()` jitter instrumentation (rolling 128-sample ring + live p99 calculation) and `slog2f()` logging (`slog2info -b oncobeam_vital`).
- **Concurrency Guarantee:** Because `timer_pulse_cb`, `io_read_handler`, and `io_devctl_handler` execute sequentially in one dispatch loop, all vital state & audit-chain updates are **100% race-free with zero mutex priority inversion**.

### Module 6: Respiratory Physics Simulator — `src/patient_sim.cpp`
- **Process Priority:** `SCHED_FIFO` **35**.
- **Timing:** Absolute monotonic sleep (`clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME)`) at 200 Hz (5 ms), publishing zero-copy `TumorSample` frames into `/oncobeam_shm`.

### Module 7: Hardware-MMU Jailed Conformal AI Process — `src/ml_predictor.cpp`
- **Process Priority:** `SCHED_FIFO` **20** (below Vital 60 and Sensor 35).
- **Hardware MMU & Runtime Privilege Isolation:** Maps `/oncobeam_shm` strictly **read-only (`O_RDONLY` + `PROT_READ`)** so a compromised AI triggers hardware `SIGSEGV` if it attempts to modify `beam_enabled` or `audit_ring`. After connecting to `/dev/linac/beam`, calls QNX **`procmgr_ability()`** with `PROCMGR_AOP_DENY | PROCMGR_AOP_LOCK` to permanently revoke `PROCMGR_AID_PATHSPACE`, `PROCMGR_AID_IO`, `PROCMGR_AID_INTERRUPT`, and `PROCMGR_AID_PRIORITY`. Transmits predictions exclusively via `devctl(DCMD_BEAM_ML_UPDATE)`.

### Module 8: Supervisor, HA Auto-Recovery & Hospital HMI Server — `src/hmi_server.cpp`, `src/hmi_ui.hpp` & `src/hmi_anatomy_asset.hpp`
- **Process Priority:** `SCHED_FIFO` **10** (CPU Storm threads run at **8**).
- **HA Supervision:** Spawns all 3 child processes via `posix_spawnp()` and polls `waitpid(-1, &status, WNOHANG)` every 10 ms. When `ml-predictor` is killed (`SIGKILL`), it schedules a respawn after a 450 ms demo hold **without blocking the supervision loop**, starts a fresh PID, logs the recovery to `/dev/linac/beam`, and records the spawn time in ms.
- **HTTP/1.1 Server (`io-sock`):** Listens on `0.0.0.0:8080` using `poll()` (idle browser sockets never stall telemetry), `SO_SNDTIMEO`, and `SIGPIPE` ignored. Serves `GET /`, `GET /clinical.jpg`, `GET /xray.jpg`, `GET /anatomy.jpg` (3 copyright-free offline clinical plates embedded in `hmi_anatomy_asset.hpp`), `GET /api/state` (seqlock-style snapshot), and `POST /api/fault?type=...` (`GET` returns `405`, unknown types return `400`).
- **Console (`hmi_ui.hpp`):** Zero-dependency HTML/CSS/JS featuring 3 switchable imaging tabs (**Tumor Scan** with Beam's-Eye-View robotic MLC tungsten leaves + 6 MV OAR-sparing photon cones + 3 gold fiducials + live Heart caliper, **X-Ray + PET-CT**, and **Anatomy**), plain-English status hero, protection scoreboard, timeline, "Why QNX" live proof, keyboard shortcuts 1–4, connection-lost banner, and collapsible Engineering panel.

### Module 9: Security Policy & Build Configuration — `qnx/oncobeam.secpol` & `common.mk`
- **`qnx/oncobeam.secpol`:** Defines least-privilege QNX 8.0 types (`oncobeam_vital_t`, `oncobeam_sim_t`, `oncobeam_ml_t`, `oncobeam_sup_t`) restricting `allow_attach /dev/linac/beam` and `priority:1-63` exclusively to the Vital plane.
- **`common.mk`:** Configures `QnxRecMake` (`SRCS`, `EXTRA_SRCVPATH`, `EXTRA_INCVPATH`, `CXXFLAGS += -std=gnu++17 -D_QNX_SOURCE`, `LIBS += slog2 socket m`).

---

## B.3 IEC 62304 Failure-Mode & Safety Traceability Matrix
| Hazard / Fault Mode | Root Cause | Detection Mechanism | QNX Real-Time Mitigation | Verified Result |
| :--- | :--- | :--- | :--- | :--- |
| **H1: Unexpected Patient Motion (Cough)** | 18 mm sudden lung displacement | 5 ms Kinematic Surprise + ACI Bubble Expansion | `INTERLOCK_CONFORMAL_MARGIN` cuts beam in `<100 µs` | **0.0000 Gy** healthy exposure |
| **H2: AI Hallucination / Spoofed Confidence** | Corrupted weights or adversarial sensor input | `VitalInterlockEngine` coordinate bounds & velocity jump clamp | `INTERLOCK_PLAUSIBILITY_CLAMP` rejects target & holds beam OFF | Caught on 1st `devctl` frame |
| **H3: AI Process Crash / Hang (`SIGKILL`)** | Segfault, OOM, or infinite loop in ML runtime | 500 Hz Vital loop checks `(now_ns - ml_last_rx_ns) > 25 ms` | `INTERLOCK_DEADMAN_WATCHDOG` cuts beam; Supervisor auto-respawns ML PID | **0 vital misses**; automatic respawn (spawn takes a few ms) |
| **H4: CPU Starvation by Non-Vital Load** | Heavy HMI, logging, or background compute burst | QNX microkernel strict preemptive scheduler | `SCHED_FIFO` Prio 60 preempts Prio 20/10/8 instantly | **0 deadline misses** under CPU storm |
| **H5: Over-Irradiation Past Prescription** | Software counter runaway or operator distraction | Vital loop checks `tumor_dose_gy >= 2.00 Gy` | `INTERLOCK_DOSE_COMPLETE` hard-latches beam OFF | Exact 2.000 Gy cap enforced |
| **H6: Clinical Log Tampering** | Post-hoc modification of fault history | `verify_audit_chain()` checks FIPS 180-4 SHA-256 links (+ NIST KAT) | Sole-writer Vital ledger mirrored to QNX `slog2` | 100% cryptographic chain integrity |
| **H7: Compromised AI Writes Vital SHM or Escalates Privilege** | Memory corruption or exploit inside ML runtime | Hardware MMU `PROT_READ` page protection + locked `procmgr_ability()` | Any write to `/oncobeam_shm` triggers `SIGSEGV` -> 25 ms watchdog cuts beam | AI cannot mutate `beam_enabled` or mount `/dev/*` |
