# OncoBeam-QNX

**Hard Real-Time Conformal-AI Beam-Gating Interlock for Robotic Radiotherapy on QNX OS 8.0**

[![Platform: QNX OS 8.0](https://img.shields.io/badge/Platform-QNX%20OS%208.0-0070c0?style=flat-square)](#system-architecture)
[![Language: C++17](https://img.shields.io/badge/C%2B%2B-17-0e7c86?style=flat-square)](#qnx-os-80-implementation--repository-map)
[![Targets: x86_64 | aarch64le](https://img.shields.io/badge/Targets-x86__64%20%7C%20aarch64le-16a34a?style=flat-square)](#build--run-qnx-sdp-80)
[![Vital Loop: 500 Hz Hard RT](https://img.shields.io/badge/Vital%20Loop-500%20Hz%20SCHED__FIFO%2060-d97706?style=flat-square)](#system-architecture)
[![Audit: FIPS 180-4 SHA-256](https://img.shields.io/badge/Audit-FIPS%20180--4%20SHA--256-7c3aed?style=flat-square)](#verification--benchmarks)
[![Demo: YouTube (<3 min)](https://img.shields.io/badge/Demo-YouTube%20(%3C3%20min)-dc2626?style=flat-square)](https://youtu.be/P1WNuL4UNX4)
[![License: MIT](https://img.shields.io/badge/License-MIT-2563eb?style=flat-square)](LICENSE)

OncoBeam-QNX is a four-process, hard real-time safety interlock and clinical monitoring console built natively on **QNX OS 8.0** (`x86_64` and `aarch64le`). It decouples an untrusted online tumor-motion predictor—jailed inside a `SCHED_FIFO 20` process with hardware-MMU read-only shared memory (`PROT_READ`) and locked `procmgr_ability()` restrictions—from a RAM-pinned `SCHED_FIFO 60` QNX Resource Manager at **`/dev/linac/beam`** that evaluates formal conformal, plausibility, and dead-man safety gates at **500 Hz** to cut a simulated 6 MV radiotherapy beam in microseconds and hold healthy organ dose at **`0.0000 Gy`**.

> Research and demonstration software — not a certified medical device.

<p align="center">
  <img src="docs/assets/hero_console.png" alt="OncoBeam-QNX Live Clinical Console on QNX OS 8.0" width="100%" />
</p>
<p align="center">
  <em><strong>Figure 1.</strong> Live clinical console served directly by QNX OS 8.0 (<code>io-sock</code>, offline embedded plates). Frontal Beam's-Eye-View tracks a left-lung Gross Tumor Volume (GTV) beside a beating 71 bpm heart with 9-pair tungsten MLC leaves, dual 6 MV OAR-sparing beams, 3 gold fiducials, a millimeter beam-to-heart caliper, and interactive fault injectors.</em>
</p>

### Quick TL;DR

```bash
git clone https://github.com/abdullahzunorain/oncobeam-qnx.git
cd oncobeam-qnx
make clean && make                               # Cross-compile x86_64 + aarch64le with QNX SDP 8.0
./QNX-hackathon --role selftest                  # Run 10,000-tick on-target self-test + NIST SHA-256 KAT (9/9 PASS)
./QNX-hackathon                                  # Launch 4-process RT stack -> http://<qnx-target-ip>:8080
```

### Table of Contents
- [Problem & Formal Safety Invariant](#problem--formal-safety-invariant)
- [System Architecture](#system-architecture)
- [Live Fault Isolation & Clinical Imaging](#live-fault-isolation--clinical-imaging)
- [Online Conformal Prediction Formulation](#online-conformal-prediction-formulation)
- [Verification & Benchmarks](#verification--benchmarks)
- [QNX OS 8.0 Implementation & Repository Map](#qnx-os-80-implementation--repository-map)
- [Build & Run (QNX SDP 8.0) — Complete Step-by-Step Guide](#build--run-qnx-sdp-80)
  - [Step 1: Prerequisites & Toolchain Setup](#step-1-prerequisites--toolchain-setup)
  - [Step 2: Clone & Explore the Repository](#step-2-clone--explore-the-repository)
  - [Step 3: Boot & Verify Your QNX OS 8.0 Target](#step-3-boot--verify-your-qnx-os-80-target)
  - [Step 4: Cross-Compile (`x86_64` & `aarch64le`) & Compile `secpol`](#step-4-cross-compile-x86_64--aarch64le--compile-secpol)
  - [Step 5: Run the Host Verification Suite (76 Checks)](#step-5-run-the-host-verification-suite-76-checks)
  - [Step 6: Deploy to QNX Target & Run On-Target Self-Test](#step-6-deploy-to-qnx-target--run-on-target-self-test)
  - [Step 7: Launch the 4-Process Stack & Explore the Clinical Console](#step-7-launch-the-4-process-stack--explore-the-clinical-console)
  - [Step 8: Live QNX Shell Inspection & REST API Reference](#step-8-live-qnx-shell-inspection--rest-api-reference)
  - [Step 9: Debugging, Profiling & Troubleshooting](#step-9-debugging-profiling--troubleshooting)
  - [Step 10: Learning Path & Next Reading](#step-10-learning-path--next-reading)
- [Design Tradeoffs, Limitations & Roadmap](#design-tradeoffs-limitations--roadmap)
- [References](#references) & [License](#license)

---

## Problem & Formal Safety Invariant

During stereotactic robotic radiotherapy (SBRT) for thoracic and upper-abdominal tumors, normal respiration shifts a lung tumor **15–30 mm** every breath cycle directly adjacent to the heart and spinal cord. Because mechanical Multi-Leaf Collimator (MLC) shutters incur roughly **120 ms** of actuation lag, tracking systems rely on predictive models to aim 120 ms ahead.

Point-estimate predictors fail silently under distribution shift: a sudden cough, adversarial coordinate corruption, or inference-process crash still yields either a confident wrong coordinate or stale actuator state, risking unintended irradiation of organs at risk (OARs).

OncoBeam-QNX enforces two architectural invariants:

1. **Distribution-Free Uncertainty Gating:** An online predictor wraps every 120 ms forecast in a dynamically calibrated **Adaptive Conformal Inference (ACI)** uncertainty radius $q_{\text{ACI}}(t)$ augmented by a single-tick (`5 ms`) kinematic innovation guard.
2. **Microkernel Vital vs. Non-Vital Isolation:** The AI process **never** authorizes beam delivery. Only the independent `beam-interlock` QNX Resource Manager (`/dev/linac/beam`, `SCHED_FIFO 60`, `mlockall`) can assert `BEAM_ON`, evaluated every `2.0 ms` (`500 Hz`) against the formal safety invariant:

$$\mathrm{BeamOn}(t) \iff \Big(D_{\text{tumor}}(t) < 2.00\;\mathrm{Gy}\Big) \land \neg H_{\text{manual}} \land \Big(t - t_{\text{rx}} \le 25\;\mathrm{ms}\Big) \land \neg L_{\text{plaus}} \land \Big(N_{\text{valid}} \ge 55\Big) \land \Big(\max\!\big(m_{\text{used}}(t),\, q_{\text{eff}}(t)\big) \le 3.40\;\mathrm{mm}\Big)$$

where $m_{\text{used}}(t)$ is the worst-case geometric clearance combining live tracking residual and conformal uncertainty radius, $t - t_{\text{rx}}$ is the time since the last validated `devctl()` frame from `ml-predictor`, and $L_{\text{plaus}}$ latches on any `NaN`/`Inf`, fake-bubble ($q < 0.35\;\mathrm{mm}$), out-of-thorax ($\|\hat{\mathbf{p}}\|_2 > 45\;\mathrm{mm}$), or teleportation jump ($> 24\;\mathrm{mm}$ within $25\;\mathrm{ms}$) until 40 consecutive valid frames (`200 ms`) arrive. Cutoff at $> 3.40\;\mathrm{mm}$ is instantaneous (`0` ticks); re-arming from any pause requires `15` consecutive `500 Hz` ticks (`30 ms`) strictly within $\le 3.05\;\mathrm{mm}$ to prevent beam chatter.

---

## System Architecture

```mermaid
flowchart TB
    SIM["patient-sim - SCHED_FIFO 35<br/>200 Hz Lujan Respiratory Kinematics and 120 ms MLC Physics"]

    subgraph NonVital["Non-Vital AI Plane"]
        ML["ml-predictor - SCHED_FIFO 20<br/>Online Scaled Leaky NLMS + Adaptive Conformal Inference<br/>SHM PROT_READ and procmgr_ability locked"]
    end

    subgraph Vital["Vital Safety Plane"]
        RM["beam-interlock - SCHED_FIFO 60<br/>QNX Resource Manager /dev/linac/beam<br/>Fixed-Priority Channel, mlockall, 500 Hz SIGEV_PULSE"]
        AUDIT["QNX slog2 + FIPS 180-4 SHA-256 Audit Chain"]
    end

    subgraph Supervision["Supervision and Clinical Console"]
        SUP["supervisor + hmi-http - SCHED_FIFO 10<br/>posix_spawnp Auto-Recovery and io-sock HTTP 8080"]
        UI["Browser Clinical Console<br/>3 Offline Imaging Views, Scoreboard, Engineering Panel"]
    end

    SIM -->|Zero-Copy SHM /oncobeam_shm| ML
    SIM -->|Zero-Copy SHM /oncobeam_shm| RM
    ML -->|QNX devctl DCMD_BEAM_ML_UPDATE| RM
    RM --> AUDIT
    SUP -->|waitpid + SIGKILL Respawn| RM
    SUP -->|io-sock HTTP JSON| UI
```

### Why QNX OS 8.0 Over General-Purpose Linux

| Safety Property | Standard Linux (Monolithic) | OncoBeam-QNX on QNX OS 8.0 |
| :--- | :--- | :--- |
| **MMU & Fault Isolation** | Shared daemons or RW IPC buffers allow memory corruption and cascade failures | `ml-predictor` maps `/oncobeam_shm` strictly `O_RDONLY` + `PROT_READ` (writes fault with `SIGSEGV`); survives real `kill -9` via 25 ms watchdog + `posix_spawnp()` auto-respawn with **0 vital deadline misses** |
| **Hard Real-Time Determinism** | Page faults, RCU callbacks, and kernel workqueues introduce tail latency | `SCHED_FIFO 60` + `mlockall(MCL_CURRENT \| MCL_FUTURE)` + `_NTO_CHF_FIXED_PRIORITY` channel + `CLOCK_MONOTONIC` `SIGEV_PULSE`, profiled via `ClockCycles()` |
| **User-Space Device Plane** | Safely mounting `/dev/*` requires privileged kernel modules (`insmod`) | Native user-space QNX **Resource Manager** (`resmgr_attach`) exposes `/dev/linac/beam` with typed `devctl()` IPC and zero-dependency `cat /dev/linac/beam` inspection |
| **Runtime Least Privilege** | Coarse UID permissions without custom SELinux/AppArmor kernel policy | Runtime **`procmgr_ability()`** revokes and permanently locks `PATHSPACE`, `IO`, `INTERRUPT`, and `PRIORITY` in `ml-predictor`, complemented by `qnx/oncobeam.secpol` |

---

## Live Fault Isolation & Clinical Imaging

<p align="center">
  <img src="docs/assets/fault_isolation_panel.png" alt="Fault Isolation and Live QNX Telemetry Panel" width="100%" />
</p>
<p align="center">
  <em><strong>Figure 2.</strong> Live fault-isolation evidence captured from the running console: <strong>(a)</strong> 18 mm patient cough expands the conformal bubble (<code>q = 19.4 mm</code>), slamming tungsten MLC leaves shut and holding heart dose at <code>0.0000 Gy</code>; <strong>(b)</strong> adversarial AI spoof aimed into the heart is rejected on the first <code>devctl()</code> frame by the vital plausibility clamp; <strong>(c)</strong> live QNX OS 8.0 process table showing <code>mlock pinned</code> vital priority <code>60</code>, <code>sandboxed</code> AI priority <code>20 (RO SHM, jailed)</code>, <code>500 Hz ClockCycles()</code> jitter oscilloscope (<code>0</code> deadline misses), and FIPS 180-4 SHA-256 audit digest.</em>
</p>

- **3 Offline Clinical Imaging Modes** *(original copyright-free `840×560` JPEGs compiled directly into `src/hmi_anatomy_asset.hpp` — zero external CDN)*:
  1. **Tumor Scan (`/clinical.jpg`):** Beam's-Eye-View fluoroscopy with synchronized respiratory chest motion, 9 pairs of tungsten MLC leaves, dual OAR-sparing 6 MV photon cones, 3 CyberKnife gold fiducials, a beating 71 bpm heart contour, and a live millimeter heart clearance caliper.
  2. **X-Ray + PET-CT (`/xray.jpg`):** Frontal digital chest radiograph overlaid with a moving thermal PET-CT tumor hotspot and conformal safety rings.
  3. **Anatomy (`/anatomy.jpg`):** Full-color anterior coronal thorax highlighting lungs, spine, breathing diaphragm, and beating heart.
- **4 Interactive Fault Scenarios** *(UI buttons, keyboard `1`–`4`, or `POST /api/fault?type=...`)*:
  1. **Patient Cough (`1`, `cough`):** 18 mm ballistic cough spike + damped post-cough spasm → instantaneous `TRIP_CONFORMAL_MARGIN`, `0.0000 Gy` healthy dose.
  2. **Adversarial AI Spoof (`2`, `spoof`):** Forces `ml-predictor` to emit fake heart-directed coordinates with a spoofed `0.25 mm` confidence bubble → instantaneous `TRIP_PLAUSIBILITY_CLAMP`.
  3. **AI Process Crash (`3`, `kill_ml`):** Real `SIGKILL` (`kill -9`) on `ml-predictor` → `25 ms` `TRIP_DEADMAN_WATCHDOG` while `supervisor` spawns a fresh PID; vital safety loop misses `0` ticks.
  4. **CPU Contention Storm (`4`, `cpu_storm`):** Launches `SCHED_FIFO 8` background spin threads → `SCHED_FIFO 60` vital loop stays strictly preemptive with `0` missed deadlines.

---

## Online Conformal Prediction Formulation

To meet IEC 62304 Class C predictability on embedded CPUs (zero heap allocation, zero matrix inversion, deterministic `< 5 µs` WCET), `ConformalTumorPredictor` (`src/core_engine.cpp`) pairs a bounded-weight online kinematic filter with distribution-free conformal calibration:

1. **120 ms Lookahead (`Scaled Leaky NLMS`):** Given the 7-dimensional kinematic feature vector $\mathbf{u}_t = [1,\, x_t,\, y_t,\, \hat{v}_{x,t},\, \hat{v}_{y,t},\, \hat{a}_{x,t},\, \hat{a}_{y,t}]^\top$ and its normalized form $z_i = u_i / s_i$, predictions mature through an exact 24-slot (`120 ms`) causal feedback queue before updating weights around a second-order Taylor physics prior $\mathbf{w}_{\text{prior}}$:

$$\mathbf{w}_{t+1} = \mathrm{clip}\!\left(\mathbf{w}_t + \frac{\mu}{1 + \|\mathbf{z}_t\|_2^2}\left(\frac{\mathbf{z}_t}{\mathbf{s}}\right) e_t - (1 - \lambda)\big(\mathbf{w}_t - \mathbf{w}_{\text{prior}}\big)\right)$$

with $\mu = 0.06$, $1 - \lambda = 8 \times 10^{-4}$, and an outlier gate skipping weight updates whenever $\|e_t\|_2 > 6.0\;\mathrm{mm}$ so violent cough transients never corrupt learned breathing dynamics.

2. **Adaptive Conformal Inference (Gibbs & Candès, 2021):** Over a rolling window of $W = 80$ matured 120 ms Euclidean residuals $r_t = \|\hat{\mathbf{p}}_{t-24} - \mathbf{p}_t\|_2$, the miscoverage level adapts online:

$$\alpha_{t+1} = \mathrm{clip}_{[0.001,\, 0.20]}\!\Big(\alpha_t + \gamma\big(\alpha_{\text{target}} - \mathbb{I}\{r_t > q_{\text{ACI}}(\alpha_t)\}\big)\Big), \qquad \alpha_{\text{target}} = 0.02,\;\; \gamma = 0.045$$

3. **Elapsed-$\Delta t$ Single-Tick (`5 ms`) Surprise Guard:** Because 120 ms delayed residuals lag sudden cough onset, a causal 1-step innovation tracker measures $\|\mathbf{p}_t - (\mathbf{p}_{t-1} + \hat{\mathbf{v}}_{t-1}\Delta t + \tfrac{1}{2}\hat{\mathbf{a}}_{t-1}\Delta t^2)\|_2$ using actual elapsed `sim_time_sec` $\Delta t$ (preventing false velocity spikes under hypervisor tick-skip jitter). The effective radius $q_{\text{eff}}(t) = \mathrm{clip}_{[0.65,\, 22.0]}\!\big(\max(q_{\text{ACI}}(\alpha_t),\, 0.75,\, 0.75 + s_{\text{EMA}}(t))\big)$ expands on the very first `5 ms` cough sample.

---

## Verification & Benchmarks

| Verification Layer | Scope & Command | Observed Result |
| :--- | :--- | :--- |
| **On-Target Deterministic Self-Test** | `./QNX-hackathon --role selftest` (10,000 vital ticks = 20 s; smooth breathing, cough, spoof, 200 ms ML silence, 2.00 Gy ceiling, NIST SHA-256 `"abc"` KAT, audit chain verification) | **9 / 9 PASS** · `0.0000 Gy` healthy dose · NIST KAT `ba7816bf...15ad` exact match |
| **Host Static + Math Twin + VM Jitter Soak** | `python tests/verify_oncobeam.py` (QNX API/MMU/`procmgr_ability`/`mlockall`/`secpol` checks, `node --check`, 10k-tick twin, 60k-tick / 2-min VirtualBox tick-skip soak) | **76 / 76 PASS** · `99.7%` conformal coverage · `0` false trips in 60k-tick jitter soak · `0.0000 Gy` healthy dose |
| **End-to-End Browser Suite** | Headed Chromium Playwright E2E across all 3 offline imaging plates, 4 fault buttons, Engineering drawer, and `POST`-only API validation | **9 / 9 scenarios PASS** · `0` console errors · `0` page warnings |
| **Live QNX OS 8.0 Target Telemetry** | `vbox-qnx800-x86_64` (`SCHED_FIFO 60`, `mlockall`, `500 Hz ClockCycles()`, Figure 2c) | **0 deadline misses** (`13,280+` ticks) · `4.9 µs` last / `7.4 µs` max cutoff latency · `4.6 µs` AI inference · `99.8%` empirical coverage · `0.0000 Gy` healthy dose |

<details>
<summary><strong>Inspect QNX OS 8.0 Target Commands & Verification Output (<code>--role selftest</code>, <code>pidin</code>, <code>/dev/linac/beam</code>, <code>slog2info</code>)</strong></summary>

```sh
# 1. Built-in 10,000-tick on-target self-test + NIST FIPS 180-4 SHA-256 KAT
./QNX-hackathon --role selftest
#  [PASS] Smooth breathing converges & enables therapeutic BEAM_ON
#  [PASS] Patient cough expands Conformal Bubble & trips CONFORMAL_MARGIN
#  [PASS] Adversarial AI coordinate jump trips PLAUSIBILITY_CLAMP
#  [PASS] Silenced/killed ML process trips 25ms DEADMAN_WATCHDOG
#  [PASS] Prescribed 2.00 Gy ceiling hard-latches DOSE_COMPLETE
#  [PASS] Healthy tissue over-exposure kept strictly near 0.000 Gy
#  [PASS] Counterfactual proves Naive AI would injure healthy organ
#  [PASS] FIPS 180-4 SHA-256 cryptographic known-answer self-test verified
#  [PASS] Cryptographic SHA-256 clinical audit chain verified
#  Result : ALL CHECKS PASSED (0 failures)

# 2. Live QNX process table: verify 4 separate PIDs & pinned SCHED_FIFO priorities (60f, 35f, 20f, 10f)
pidin -p QNX-hackathon -F "%a %b %N %p %H"

# 3. Direct read from the custom QNX Resource Manager (/dev/linac/beam)
cat /dev/linac/beam
# {"state":"BEAM_ON","beam_enabled":true,"vital_mlock":true,"ml_sandbox_locked":true,
#  "healthy_dose_gy":0.0000,"deadline_misses":0,"audit_chain_sha256":"..."}

# 4. Structured QNX kernel-ring audit log mirrored by beam-interlock
slog2info -b oncobeam_vital
```

</details>

---

## QNX OS 8.0 Implementation & Repository Map

Full architectural and clinical module documentation is in [docs/ARCHITECTURE_AND_MODULES.md](docs/ARCHITECTURE_AND_MODULES.md).

| Path | Process / Priority | QNX OS 8.0 Primitives & Responsibilities |
| :--- | :--- | :--- |
| `QNX-hackathon.cpp` | Entrypoint (`--role ...`) | Single multi-role ELF resolving `/proc/self/exefile` (`supervisor`, `interlock`, `sim`, `ml`, `selftest`) |
| `src/beam_interlock.cpp` | `beam-interlock` (`SCHED_FIFO 60`) | RAM-pinned (`mlockall`) Resource Manager at `/dev/linac/beam`: `ChannelCreate(_NTO_CHF_FIXED_PRIORITY)`, `dispatch_create_channel()`, `resmgr_attach()`, `pulse_attach()`, `SIGEV_PULSE_INIT()` 500 Hz `CLOCK_MONOTONIC` timer, `ClockCycles()` jitter profiler, `io_read` & typed `devctl()` handlers, `slog2f()` |
| `src/ml_predictor.cpp` | `ml-predictor` (`SCHED_FIFO 20`) | Hardware-MMU read-only SHM (`O_RDONLY` + `PROT_READ`), runtime `procmgr_ability()` (`PROCMGR_AOP_DENY \| PROCMGR_AOP_LOCK` revoking `PATHSPACE`, `IO`, `INTERRUPT`, `PRIORITY`), `devctl(DCMD_BEAM_ML_UPDATE)` client |
| `src/patient_sim.cpp` | `patient-sim` (`SCHED_FIFO 35`) | 200 Hz `clock_nanosleep(TIMER_ABSTIME)` respiratory kinematics & 120 ms MLC mechanical lag producer publishing to `/oncobeam_shm` |
| `src/hmi_server.cpp` | `supervisor` + HTTP (`SCHED_FIFO 10`, chaos `8`) | `posix_spawnp()` + `waitpid()` HA supervisor auto-restarting crashed `ml-predictor`, plus non-blocking `poll()` HTTP/JSON server over QNX `io-sock` (`-lsocket`) |
| `src/core_engine.hpp/.cpp` | Shared deterministic core | Zero-allocation Lujan respiratory physics, Scaled Leaky NLMS + ACI + 5 ms surprise guard, 4-gate `VitalInterlockEngine` with 30 ms re-arm hysteresis, FIPS 180-4 SHA-256 chain + NIST KAT, 10,000-tick `--role selftest` |
| `src/oncobeam_ipc.hpp` | IPC & safety contracts | `/oncobeam_shm` POD layout, `__DIOTF`/`__DIOT`/`__DIOF` `devctl()` codes (`DCMD_BEAM_ML_UPDATE`, `DCMD_BEAM_FAULT_CMD`, `DCMD_BEAM_GET_STATUS`), priorities, and safety constants |
| `src/qnx_runtime.hpp` | QNX runtime wrappers | `ClockCycles()` + `SYSPAGE_ENTRY(qtime)->cycles_per_sec`, `SCHED_FIFO` elevation, `shm_open()`/`mmap()`, `slog2_register()`/`slog2f()` |
| `src/hmi_ui.hpp`, `src/hmi_anatomy_asset.hpp` | Offline web console | Zero-dependency HTML/Canvas clinical UI and 3 embedded copyright-free JPEG plates (`/clinical.jpg`, `/xray.jpg`, `/anatomy.jpg`) |
| `qnx/oncobeam.secpol` | Mandatory access control | QNX 8.0 least-privilege `secpol` policy (`oncobeam_vital_t` vs. `oncobeam_ml_t`), compiled via `secpolcompile` |
| `Makefile`, `common.mk`, `nto/`, `QNX-hackathon.use` | `QnxRecMake` build | Dual-arch `x86_64` + `aarch64le` QNX SDP 8.0 build (`-std=gnu++17 -D_QNX_SOURCE`, `LIBS += slog2 socket m`) |
| `tests/verify_oncobeam.py` | Host verification suite | 76-check automated audit: QNX API/isolation checks, JS syntax (`node --check`), 10k-tick twin, 60k-tick VirtualBox jitter soak |

---

## Build & Run (QNX SDP 8.0)

This end-to-end guide takes you from a fresh clone to building, verifying, deploying, inspecting, and debugging **OncoBeam-QNX** on **QNX OS 8.0**.

> Looking for a Windows/VS Code click-by-click walkthrough? See [docs/RUN_TEST_DEBUG_GUIDE.md](docs/RUN_TEST_DEBUG_GUIDE.md). Want to learn how to build a QNX Resource Manager and Conformal-AI interlock from scratch? Follow [codelab/index.md](codelab/index.md).

---

### Step 1: Prerequisites & Toolchain Setup

| Requirement | Details |
| :--- | :--- |
| **QNX SDP 8.0** *(required to build)* | Free for non-commercial use via [QNX Everywhere](https://qnx.software/en/developers/get-started/qnx-everywhere). Provides `QnxRecMake`, `q++`, `make`, and `secpolcompile`. |
| **QNX OS 8.0 Target** *(required to run)* | Any QNX 8.0 target on your host network: **VirtualBox `vbox-qnx800-x86_64`** (default IP `192.168.56.101`), **QEMU `x86_64`**, or **Raspberry Pi 4/5 (`aarch64le`)**. |
| **IDE / Editor** *(recommended)* | **VS Code** with the **QNX Toolkit (`qnx.qnx-vscode`)** and **C/C++ (`ms-vscode.cpptools`)** extensions, or **QNX Momentics IDE 8.0**. *(Disable `ms-vscode.makefile-tools` if it conflicts with `QnxRecMake`.)* |
| **Host Verification Tools** *(optional)* | **Python 3.8+** and **Node.js 16+** to run the 76-check host verification suite (`tests/verify_oncobeam.py`). |
| **Git & OpenSSH** | `git`, `ssh`, and `scp` for cloning and deploying to the QNX target (or deploy over QNX `qconn` port `8000` via VS Code `Ctrl+F5`). |

---

### Step 2: Clone & Explore the Repository

```bash
git clone https://github.com/abdullahzunorain/oncobeam-qnx.git
cd oncobeam-qnx
```

Key directories to know before you build:
- `QNX-hackathon.cpp` & `src/` — All 4 QNX processes, shared deterministic math core, IPC headers, and embedded offline web console.
- `Makefile`, `common.mk`, `nto/`, `QNX-hackathon.use` — Native `QnxRecMake` dual-architecture (`x86_64` + `aarch64le`) build configuration.
- `qnx/oncobeam.secpol` — QNX OS 8.0 mandatory access control security policy.
- `tests/verify_oncobeam.py` — Automated 76-check host verification suite.
- `docs/` & `codelab/` — Architecture specification, run/debug guide, figures, and 35-minute hands-on QNX codelab.

---

### Step 3: Boot & Verify Your QNX OS 8.0 Target

Start your QNX OS 8.0 VM (for example, via QNX Toolkit's `mkqnximage` VirtualBox target or QEMU) and wait ~20–30 seconds for `Startup complete`.

Verify network connectivity from your host:

```bash
# Windows:
ping -n 2 192.168.56.101

# Linux / macOS:
ping -c 2 192.168.56.101
```

If your VM uses a different IP address, log in to the QNX console (`root` / `root`), run `ifconfig`, and substitute your target IP in the commands below.

---

### Step 4: Cross-Compile (`x86_64` & `aarch64le`) & Compile `secpol`

Load the QNX SDP 8.0 environment first, then build both architectures and compile the security policy.

**On Windows (use Command Prompt `cmd.exe`, not PowerShell, for `qnxsdp-env.bat`):**

```bat
call C:\Users\<your-user>\qnx800\qnxsdp-env.bat
make clean
make
secpolcompile -o qnx\oncobeam_secpol.bin qnx\oncobeam.secpol
```

**On Linux / macOS (`bash` / `zsh`):**

```bash
source ~/qnx800/qnxsdp-env.sh
make clean
make
secpolcompile -o qnx/oncobeam_secpol.bin qnx/oncobeam.secpol
```

*(Alternatively, press **`Ctrl+Shift+B`** in VS Code with the QNX Toolkit installed.)*

**Expected build artifacts:**
- `nto/x86_64/o/QNX-hackathon` — QNX 8.0 `x86_64` ELF binary (VirtualBox / QEMU)
- `nto/aarch64/o-le/QNX-hackathon` — QNX 8.0 `aarch64le` ELF binary (Raspberry Pi 4/5 / ARM64)
- `qnx/oncobeam_secpol.bin` — Compiled QNX security policy (~768 bytes)

---

### Step 5: Run the Host Verification Suite (76 Checks)

Before deploying to the target, run the host-side static, JavaScript, and mathematical twin verification suite:

```bash
python tests/verify_oncobeam.py
```

This runs 4 stages in ~15–20 seconds:
1. **Static QNX SDP 8.0 & Isolation Audit** — checks `common.mk`, `resmgr_attach()`, `_NTO_CHF_FIXED_PRIORITY`, `mlockall()`, `PROT_READ` SHM, `procmgr_ability()`, `ClockCycles()`, `slog2f()`, and `oncobeam.secpol`.
2. **Embedded Console JS Syntax Check** — extracts the `<script>` block from `src/hmi_ui.hpp` and verifies it with `node --check`.
3. **10,000-Tick Mathematical Twin** — verifies smooth breathing, cough cutoff, spoof clamp, dead-man watchdog, `0.0000 Gy` healthy dose, and `~99.7%` conformal coverage.
4. **60,000-Tick (2-Minute) VirtualBox Jitter Soak** — proves numerical stability and `0` false trips under simulated hypervisor tick-skip jitter.

Expected final line: `FINAL RESULT: ALL CHECKS PASSED`.

---

### Step 6: Deploy to QNX Target & Run On-Target Self-Test

Stop any prior running binary first (QNX prevents overwriting an executing ELF image), copy the binary to `/tmp/`, and run the built-in 10,000-tick on-target self-test.

> **Windows OpenSSH + VirtualBox tip:** Include `-c aes128-ctr` and `hmac-sha2-256` on `ssh`/`scp` to avoid VirtualBox `Corrupted MAC on input` errors. (Default QNX VM credentials: `root` / `root`.)

```bash
# 1. Stop any running instance on the QNX target
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slay -f QNX-hackathon 2>/dev/null; rm -f /tmp/QNX-hackathon; echo ready"

# 2. Copy the x86_64 binary (use nto/aarch64/o-le/QNX-hackathon for Raspberry Pi / ARM64)
scp -c aes128-ctr -o MACs=hmac-sha2-256 nto/x86_64/o/QNX-hackathon root@192.168.56.101:/tmp/

# 3. Run the deterministic 9/9 IEC 62304 + NIST SHA-256 self-test directly on QNX OS 8.0
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "chmod +x /tmp/QNX-hackathon && /tmp/QNX-hackathon --role selftest"
```

Expected output: `Result : ALL CHECKS PASSED (0 failures)` (9/9 checks including the NIST FIPS 180-4 SHA-256 `"abc"` known-answer test).

*(No-SSH option: press **`Ctrl+F5`** in VS Code to deploy and launch directly over QNX `qconn` port `8000`.)*

---

### Step 7: Launch the 4-Process Stack & Explore the Clinical Console

Start the full 4-process real-time stack on your QNX target:

```bash
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slay -f QNX-hackathon 2>/dev/null; /tmp/QNX-hackathon"
```

**CLI Options:**
```text
./QNX-hackathon [--role supervisor|interlock|sim|ml|selftest] [--port 8080]
```
- *(no args)* — Launches `supervisor` + all 3 child processes (`beam-interlock`, `patient-sim`, `ml-predictor`) + HTTP HMI on `:8080`.
- `--port <num>` — Bind the HTTP HMI to an alternate port (e.g., `--port 8081`).
- `--role interlock|sim|ml` — Launch an individual process role manually for isolated testing.

**Open the Clinical Console** in Chrome, Edge, or Firefox at:
> **`http://192.168.56.101:8080`** *(replace with your QNX target IP)*

**Interactive Walkthrough:**
1. **Imaging Tabs:** Switch between **Tumor Scan** (robotic 9-pair MLC leaves, dual 6 MV cones, gold fiducials, heart caliper), **X-Ray + PET-CT**, and **Anatomy** (live 71 bpm beating heart).
2. **Patient Cough (key `1`):** Triggers an 18 mm ballistic cough → conformal bubble snaps red, MLC leaves slam shut, healthy organ dose stays `0.0000 Gy`, and the scoreboard shows harm prevented vs. an unprotected AI.
3. **Hack the AI (key `2`):** Injects a spoofed coordinate + fake `0.25 mm` bubble → vital plausibility clamp rejects it on the first `devctl()` frame.
4. **Crash the AI (key `3`):** Sends a real `SIGKILL` (`kill -9`) to `ml-predictor` → 25 ms dead-man watchdog cuts the beam while `supervisor` respawns a new PID (`AI restarts` increments; vital loop misses `0` deadlines).
5. **Overload the Computer (key `4`):** Launches `SCHED_FIFO 8` CPU spin threads → `SCHED_FIFO 60` vital loop stays preemptive with `0` missed deadlines.
6. **Engineering Details Drawer:** Inspect live QNX PIDs, `mlock pinned` / `sandboxed` status, 500 Hz `ClockCycles()` jitter oscilloscope, and the FIPS 180-4 SHA-256 audit chain.

**Stop the stack cleanly** (closing SSH with `Ctrl+C` can leave child processes running):

```bash
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slay -f QNX-hackathon"
```

---

### Step 8: Live QNX Shell Inspection & REST API Reference

While OncoBeam-QNX is running, open a second terminal to inspect live QNX OS 8.0 kernel and process state:

```bash
# Confirm QNX OS 8.0 kernel
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "uname -a"

# Verify 4 separate PIDs and pinned SCHED_FIFO priorities (60f, 35f, 20f, 10f)
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "pidin -p QNX-hackathon -F '%a %b %N %p %H'"

# Read live JSON status directly from the custom QNX Resource Manager (/dev/linac/beam)
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "ls -l /dev/linac/beam && cat /dev/linac/beam"

# Inspect the zero-copy POSIX shared memory object
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "ls -l /dev/shmem/oncobeam_shm"

# Read structured QNX slog2 audit logs (use -w to follow live)
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slog2info -b oncobeam_vital"

# Display embedded QNX usage metadata
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "use /tmp/QNX-hackathon"
```

**HTTP Telemetry & Fault API (`io-sock` on `:8080`):**
- `GET /api/state` — Live JSON telemetry snapshot (physics, conformal bubble, QNX PIDs, jitter, `mlock`/`sandbox` flags, SHA-256 audit ring).
- `GET /clinical.jpg`, `/xray.jpg`, `/anatomy.jpg` — Offline embedded imaging plates (`Cache-Control: public, max-age=3600`).
- `POST /api/fault?type=<type>` — Fault injection (`GET` returns `405 Method Not Allowed`; unknown types return `400 Bad Request`).
  - Valid `<type>` values: `cough`, `spoof`, `kill_ml`, `cpu_storm`, `baseline_shift`, `rapid`, `normal`, `hold`, `resume`, `reset`.

```bash
# Example: inspect live state and inject a cough fault via curl
curl -s http://192.168.56.101:8080/api/state
curl -X POST "http://192.168.56.101:8080/api/fault?type=cough"
```

---

### Step 9: Debugging, Profiling & Troubleshooting

**Debug Build & Step-Through Debugging (`qnx-gdb` / VS Code):**
```bash
make clean
make DEBUG=-g OPTIMIZE_TYPE=NONE
```
Press **`F5`** in VS Code (`.vscode/launch.json` attaches `qnx-gdb` and pauses at `main()`). To debug the safety math inside a single process, temporarily pass `["--role", "selftest"]` in `args`. For visual kernel profiling, open **QNX Momentics IDE 8.0 → QNX System Information** and connect to `<qnx-target-ip>:8000`.

**Common Troubleshooting:**

| Symptom / Error | Cause | Fix |
| :--- | :--- | :--- |
| `'make' is not recognized` or `call` fails in PowerShell | QNX env script run in PowerShell or not sourced | Use **Command Prompt (`cmd.exe`)** on Windows and run `call <qnx800>\qnxsdp-env.bat` once per window. |
| `scp: dest open "/tmp/QNX-hackathon": Failure` | Existing binary is running (QNX locks active ELFs) | Run `slay -f QNX-hackathon && rm -f /tmp/QNX-hackathon` on target, then `scp` again. |
| `Corrupted MAC on input` on `ssh`/`scp` | Windows OpenSSH ↔ VirtualBox cipher mismatch | Pass `-c aes128-ctr -m hmac-sha2-256` (`ssh`) / `-o MACs=hmac-sha2-256` (`scp`), or use VS Code **`Ctrl+F5`** (`qconn`). |
| `bind(:8080) failed` or `resmgr_attach` failed | Previous instance still holds `:8080` or `/dev/linac/beam` | Run `slay -f QNX-hackathon; rm -f /dev/shmem/oncobeam_shm` on target (or pass `--port 8081`). |
| `Device or resource busy` during `make clean` | Background `ntox86_64-gdb` still holding binary | Stop VS Code debug session (`Shift+F5`) or run `taskkill /F /IM ntox86_64-gdb.exe`. |

---

### Step 10: Learning Path & Next Reading

If you are using this repository to learn **QNX OS 8.0** or safety-critical real-time AI:
1. **Hands-On Tutorial (~35 min):** [codelab/index.md](codelab/index.md) — Step-by-step codelab walking through QNX Resource Managers, `SIGEV_PULSE` timers, `procmgr_ability()`, `PROT_READ` SHM, and Adaptive Conformal Inference.
2. **Full Technical & Clinical Architecture:** [docs/ARCHITECTURE_AND_MODULES.md](docs/ARCHITECTURE_AND_MODULES.md) — Deep dive into every module, IPC struct, scheduling priority, and IEC 62304 failure mode.
3. **Complete Windows / VS Code Playbook:** [docs/RUN_TEST_DEBUG_GUIDE.md](docs/RUN_TEST_DEBUG_GUIDE.md) — Detailed host setup, VirtualBox commands, REST checks, and Momentics profiling.

---

## Design Tradeoffs, Limitations & Roadmap

- **Why Bounded Online NLMS + ACI Instead of a GPU Deep Network?** In an IEC 62304 Class C real-time gating loop, an unconditionally stable, zero-allocation online kinematic predictor (`< 5 µs` WCET, no matrix inversion, bounded around a physical Taylor prior) paired with distribution-free Gibbs & Candès ACI offers strict determinism and auditability on embedded CPUs—complementing offline research toolchains (SlicerRT, OpenTPS, TrackRAD) built in non-RT Python/MATLAB.
- **Current Research Scope:** Respiratory trajectories use analytical 2D Lujan-inspired kinematics with cough/drift/rapid presets rather than live 3D stereo kV/optical sensors; healthy organ exposure is tracked as a scalar counterfactual rather than a full 3D Monte Carlo DVH; and `qnx/oncobeam.secpol` compiles cleanly with `secpolcompile` while live privilege confinement is enforced directly at runtime via `procmgr_ability()` and `PROT_READ` shared memory.
- **Planned Extensions:** Live 3D stereo tracking ingestion over **OpenIGTLink**, hardware-isolated FPGA/GPIO beam-enable relay actuation on QNX `aarch64le` (Raspberry Pi 5 / safety MCU), and embedding `qnx/oncobeam.secpol` directly into a signed QNX boot IFS.

---

## References

1. Gibbs, I., & Candès, E. (2021). *Adaptive Conformal Inference Under Distribution Shift*. Advances in Neural Information Processing Systems (NeurIPS 2021).
2. Lujan, A. E., Larsen, E. W., Balter, J. M., & Ten Haken, R. K. (1999). *A method for incorporating organ motion due to breathing into 3D dose calculations*. Medical Physics, 26(5), 715–720.
3. IEC 62304:2006+AMD1:2015 — *Medical device software — Software life cycle processes* (Class C safety-critical software architecture & traceability).
4. BlackBerry QNX — *QNX OS 8.0 System Architecture, Writing a Resource Manager, `procmgr_ability()`, and Security Policies (`secpol`)*.

---

## Team Members

- Abdullah Zunorain
- Abdul Basit
- Muhammad Awais

---

## License

Released under the **MIT License** — see [LICENSE](LICENSE). All three embedded clinical imaging plates (`/clinical.jpg`, `/xray.jpg`, `/anatomy.jpg`) are original copyright-free assets created specifically for OncoBeam-QNX.
