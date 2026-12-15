# OncoBeam-QNX

**Hard Real-Time Conformal-AI Beam-Gating Interlock for Robotic Radiotherapy on QNX OS 8.0**

[![Platform: QNX OS 8.0](https://img.shields.io/badge/Platform-QNX%20OS%208.0-0070c0)](#qnx-os-80-implementation)
[![C++17](https://img.shields.io/badge/Language-C%2B%2B17-0e7c86)](#repository-layout)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

OncoBeam-QNX is a 4-process, hard real-time safety interlock and clinical monitoring console built natively on **QNX OS 8.0** (QNX SDP 8.0, `x86_64` and `aarch64le`). I designed it to solve a real failure mode in robotic lung radiotherapy: keeping radiation locked onto a breathing lung tumor right beside the beating heart while guaranteeing microsecond beam cutoff whenever the patient coughs, the AI predictor hallucinates, or the AI process crashes.

> Research and demonstration software — not a certified medical device.

---

## Why I Built OncoBeam-QNX

During robotic radiotherapy (such as CyberKnife or TrueBeam SBRT), a patient lies awake and breathing while a Linear Accelerator (LINAC) targets a lung or liver tumor. Every breath shifts the tumor **15–30 mm** up and down right next to the **heart and spinal cord**. Because mechanical multi-leaf collimator (MLC) shutters take roughly **120 ms** to reposition, tracking systems rely on predictive models to aim 120 ms ahead.

Standard predictors always emit a point estimate—even when a patient suddenly coughs, sensor data drifts, or the inference process faults. Firing a 6 MV beam on a bad prediction for even half a second irradiates healthy heart or lung tissue.

I built OncoBeam-QNX around two engineering principles:

1. **Distribution-Free Conformal Safety Bubble (Adaptive Conformal Inference):** Alongside every 120 ms tumor forecast, an online predictor maintains a dynamically calibrated **99% uncertainty radius ($q_t$)** plus a single-tick (5 ms) kinematic innovation guard. During steady breathing, $q_t$ stays small and green inside the `3.4 mm` Planning Target Volume (PTV) margin. The instant a cough jolts the tumor, $q_t$ expands red beyond `3.4 mm`.
2. **Microkernel Vital vs. Non-Vital Isolation on QNX OS 8.0:** The AI **never** decides whether the beam fires. It runs in a separate, low-priority sandboxed process (`SCHED_FIFO 20`) with **hardware-MMU read-only shared memory (`PROT_READ`)** and locked **`procmgr_ability()`** restrictions. A separate, RAM-pinned Priority-60 QNX Resource Manager at **`/dev/linac/beam`** evaluates 4 safety gates at **500 Hz (every 2 ms)** and cuts the beam in microseconds on uncertainty violations, physically impossible coordinates, or a 25 ms dead-man silence—keeping healthy tissue dose at **`0.0000 Gy`**.

---

## Key Capabilities

- **3 Offline Clinical Imaging Modes** *(all 3 original copyright-free plates embedded directly inside the QNX binary—zero external CDN or internet needed)*:
  - **Tumor Scan (Robotic MLC):** Frontal Beam's-Eye-View fluoroscopy where the chest and left-lung tumor move physiologically with breathing/coughing, tracked by 9 pairs of interlocking tungsten MLC leaves, dual OAR-sparing 6 MV photon beam cones, 3 CyberKnife gold fiducials, a beating 71 bpm heart contour, and a live millimeter beam-to-heart caliper.
  - **X-Ray + PET-CT:** Clean frontal digital chest radiograph with a dynamically moving glowing crimson-orange-gold PET-CT tumor hotspot.
  - **Anatomy:** Full-color anterior coronal thorax with a live 71 bpm beating heart, lungs, spine, and breathing diaphragm.
- **4 Interactive Fault-Injection Scenarios** *(accessible via UI buttons, keys `1`–`4`, or `POST /api/fault`)*:
  1. **Make the patient cough (`1`):** Injects an 18 mm ballistic cough spike. MLC leaves slam red (`MLC SHUT`), photon cones snap off in microseconds, healthy tissue stays at `0.0000 Gy`, and the scoreboard shows the dose an unprotected AI would have delivered.
  2. **Hack the AI (`2`):** Forces the AI to emit out-of-bounds coordinates aimed toward the heart with a spoofed `0.25 mm` confidence bubble. The vital plausibility clamp rejects it on the first `devctl` frame.
  3. **Crash the AI (`3`):** Sends a real `SIGKILL` (`kill -9`) to `ml-predictor`. The 25 ms dead-man watchdog latches the beam OFF while the supervisor automatically spawns a fresh AI PID—the safety switch never stops.
  4. **Overload the computer (`4`):** Spins background Priority-8 CPU load threads to verify that Priority-60 `SCHED_FIFO` keeps **0 missed safety deadlines**.
- **Cryptographic Auditability:** Every safety transition is chained into a zero-allocation **FIPS 180-4 SHA-256** audit ring (verified by a built-in NIST `"abc"` known-answer self-test) and mirrored to QNX **`slog2`**.

---

## System Architecture

```mermaid
flowchart TB
    SIM["patient-sim - SCHED_FIFO 35<br/>200 Hz Respiratory Tumor and 120 ms MLC Physics"]

    subgraph NonVital["Non-Vital AI Plane"]
        ML["ml-predictor - SCHED_FIFO 20<br/>Online NLMS + Adaptive Conformal Inference<br/>SHM PROT_READ and procmgr_ability locked"]
    end

    subgraph Vital["Vital Safety Plane"]
        RM["beam-interlock - SCHED_FIFO 60<br/>QNX Resource Manager /dev/linac/beam<br/>Fixed-Priority Channel, mlockall, 500 Hz Pulse"]
        AUDIT["QNX slog2 + FIPS 180-4 SHA-256 Audit Chain"]
    end

    subgraph Control["Supervision and Clinical Console"]
        SUP["supervisor + hmi-http - SCHED_FIFO 10<br/>posix_spawnp Auto-Recovery + io-sock HTTP 8080"]
        UI["Browser Clinical Console<br/>3 Imaging Views, Scoreboard, Engineering Panel"]
    end

    SIM -->|Zero-Copy SHM /oncobeam_shm| ML
    SIM -->|Zero-Copy SHM /oncobeam_shm| RM
    ML -->|QNX devctl DCMD_BEAM_ML_UPDATE| RM
    RM --> AUDIT
    SUP -->|waitpid + SIGKILL Respawn| RM
    SUP -->|io-sock HTTP JSON| UI
```

### Why QNX OS 8.0 Over General-Purpose Linux

| Requirement | Standard Linux (Monolithic) | OncoBeam-QNX on QNX OS 8.0 |
| :--- | :--- | :--- |
| **Fault & Memory Isolation** | Shared daemons or RW IPC buffers risk cascade failures | `ml-predictor` maps `/oncobeam_shm` strictly `PROT_READ` (writes trigger `SIGSEGV`) and survives real `kill -9` with 25 ms watchdog cutoff + auto-respawn and **0 vital misses** |
| **Hard Real-Time Determinism** | Page faults, RCU, and background workqueues add latency spikes | `SCHED_FIFO 60` + `mlockall(MCL_CURRENT \| MCL_FUTURE)` + `_NTO_CHF_FIXED_PRIORITY` channel + `CLOCK_MONOTONIC` `SIGEV_PULSE`, profiled with `ClockCycles()` |
| **Native Device Interface** | Requires a kernel module (`insmod`) to mount `/dev/*` safely | User-space QNX **Resource Manager** (`resmgr_attach`) exposes `/dev/linac/beam` natively via `cat /dev/linac/beam` and typed `devctl()` |
| **Least-Privilege Hardening** | Coarse permissions without custom kernel/SELinux modules | Runtime **`procmgr_ability()`** revokes/locks `PATHSPACE`, `IO`, `INTERRUPT`, and `PRIORITY` in `ml-predictor`, backed by `qnx/oncobeam.secpol` |

---

## QNX OS 8.0 Implementation

| QNX 8.0 Capability | Implementation Location | Target Verification |
| :--- | :--- | :--- |
| **Resource Manager (`/dev/linac/beam`)** | `src/beam_interlock.cpp`: `ChannelCreate(_NTO_CHF_FIXED_PRIORITY)`, `dispatch_create_channel()`, `iofunc_func_init()`, `resmgr_attach()`, `io_read_handler`, `io_devctl_handler` | `cat /dev/linac/beam` prints live JSON; `pidin` confirms priority stays pinned at `60f` |
| **Typed Native IPC (`devctl`)** | `src/oncobeam_ipc.hpp`: `DCMD_BEAM_ML_UPDATE` (`__DIOTF`), `DCMD_BEAM_FAULT_CMD` (`__DIOT`), `DCMD_BEAM_GET_STATUS` (`__DIOF`); `src/beam_interlock.cpp` (`_DEVCTL_DATA`, `_RESMGR_PTR`) | Bidirectional ML predictions and interlock replies across separate PIDs |
| **500 Hz Kernel Timer Pulses** | `src/beam_interlock.cpp`: `pulse_attach()`, `message_connect(dpp, MSG_FLAG_SIDE_CHANNEL)`, `SIGEV_PULSE_INIT()`, `timer_create(CLOCK_MONOTONIC)` | Live 2 ms cadence on the Engineering jitter chart |
| **Hardware-Cycle Profiling** | `src/qnx_runtime.hpp` & `src/beam_interlock.cpp`: `ClockCycles()`, `SYSPAGE_ENTRY(qtime)->cycles_per_sec` | Microsecond `last / p99 / max` jitter & trip cutoff latency |
| **MMU Read-Only AI & `procmgr_ability()`** | `src/ml_predictor.cpp`: `map_shared_state(false, true)` (`O_RDONLY` + `PROT_READ`), `procmgr_ability()` with `PROCMGR_AOP_DENY \| PROCMGR_AOP_LOCK` | `cat /dev/linac/beam` reports `"ml_sandbox_locked":true` |
| **RAM-Pinned Vital Core (`mlockall`)** | `src/beam_interlock.cpp`: `mlockall(MCL_CURRENT \| MCL_FUTURE)` | `cat /dev/linac/beam` reports `"vital_mlock":true` |
| **Zero-Copy Shared Memory** | `src/qnx_runtime.hpp`: `shm_open("/oncobeam_shm")`, `ftruncate()`, `mmap()` | `ls -l /dev/shmem/oncobeam_shm` |
| **Structured Logging (`slog2`)** | `src/qnx_runtime.hpp`, `src/beam_interlock.cpp`: `slog2_register()`, `slog2f()` (`-lslog2`) | `slog2info -b oncobeam_vital` |
| **`io-sock` HTTP Server** | `src/hmi_server.cpp` linked with `-lsocket` in `common.mk` | Serve UI + 3 embedded plates on `:8080` offline |
| **Security Policy (`secpol`)** | `qnx/oncobeam.secpol` (`oncobeam_vital_t` vs `oncobeam_ml_t`) | `secpolcompile -o qnx/oncobeam_secpol.bin qnx/oncobeam.secpol` |
| **Cryptographic SHA-256 Chain** | `src/core_engine.cpp`: Zero-allocation FIPS 180-4 SHA-256 + NIST `"abc"` KAT | Verified in `--role selftest` and `"audit_chain_sha256"` in `/dev/linac/beam` |
| **Dual-Arch `QnxRecMake` Build** | `Makefile`, `common.mk` (`-std=gnu++17 -D_QNX_SOURCE`, `LIBS += slog2 socket m`), `nto/x86_64`, `nto/aarch64`, `QNX-hackathon.use` | Cross-compiles `x86_64` and `aarch64le` ELF binaries |

---

## Repository Layout

For detailed technical and clinical module documentation, see [docs/ARCHITECTURE_AND_MODULES.md](docs/ARCHITECTURE_AND_MODULES.md).

| File | Role |
| :--- | :--- |
| `QNX-hackathon.cpp` | Multi-role entrypoint (`--role supervisor\|interlock\|sim\|ml\|selftest`) resolving `/proc/self/exefile` |
| `src/oncobeam_ipc.hpp` | Shared memory layout, `devctl()` definitions, priorities, and clinical safety constants |
| `src/qnx_runtime.hpp` | QNX 8.0 wrappers (`ClockCycles()`, `SCHED_FIFO`, `shm_open`/`mmap`, `slog2`) |
| `src/core_engine.hpp/.cpp` | 200 Hz Lujan breathing + 120 ms MLC physics, elapsed-`dt` Scaled Leaky NLMS + ACI, 4-gate Vital Interlock with 30 ms hysteresis, FIPS 180-4 SHA-256 chain + NIST KAT, 10,000-tick `--role selftest` |
| `src/beam_interlock.cpp` | Priority-60 fixed-priority, RAM-pinned QNX Resource Manager (`/dev/linac/beam`) |
| `src/patient_sim.cpp` | Priority-35 200 Hz respiratory kinematics producer (`clock_nanosleep(TIMER_ABSTIME)`) |
| `src/ml_predictor.cpp` | Priority-20 hardware-jailed (`PROT_READ` SHM + `procmgr_ability`) conformal predictor |
| `src/hmi_server.cpp` | Priority-10 `posix_spawnp()` HA supervisor and `poll()`-based `io-sock` HTTP/JSON server |
| `src/hmi_ui.hpp` & `src/hmi_anatomy_asset.hpp` | Zero-dependency clinical console HTML/JS/Canvas and 3 embedded copyright-free imaging plates |
| `qnx/oncobeam.secpol` | QNX 8.0 least-privilege mandatory access control policy |
| `tests/verify_oncobeam.py` | 76-check host verification suite (static QNX checks, `node --check`, 10k-tick twin, 60k-tick VirtualBox jitter soak) |

---

## Build & Run (QNX SDP 8.0)

### Prerequisites
- **OS & Toolchain:** QNX SDP 8.0 (`QnxRecMake`, `make` / `q++`, `-std=gnu++17`)
- **Target:** QNX OS 8.0 VirtualBox `x86_64` VM (`vbox-qnx800-x86_64`, e.g. `192.168.56.101`), QEMU `x86_64`, or Raspberry Pi 4/5 (`aarch64le`)
- **Optional Host Tools:** Python 3 and Node.js (to run `tests/verify_oncobeam.py`)

> For a complete Windows / VS Code step-by-step walkthrough (two terminals, exact `cmd.exe` and PowerShell commands, SSH tips, and troubleshooting), see [docs/RUN_TEST_DEBUG_GUIDE.md](docs/RUN_TEST_DEBUG_GUIDE.md).

### 1. Build `x86_64` and `aarch64le` Binaries
Load your QNX SDP 8.0 environment (`call <qnx800>\qnxsdp-env.bat` on Windows or `source <qnx800>/qnxsdp-env.sh` on Linux/macOS), or press **`Ctrl+Shift+B`** in VS Code with the QNX Toolkit:

```bash
make clean
make
```

Outputs:
- `nto/x86_64/o/QNX-hackathon` (VirtualBox / QEMU `x86_64`)
- `nto/aarch64/o-le/QNX-hackathon` (Raspberry Pi / ARM64 `aarch64le`)

Compile the optional QNX security policy:
```bash
secpolcompile -o qnx/oncobeam_secpol.bin qnx/oncobeam.secpol
```

### 2. Deploy & Run the 10,000-Tick On-Target Self-Test
Stop any previous instance (`slay -f QNX-hackathon`—QNX will not overwrite a running executable), copy `nto/x86_64/o/QNX-hackathon` to the target, and run:

```sh
chmod +x ./QNX-hackathon
./QNX-hackathon --role selftest
```

Expected: **9 / 9 `[PASS]`** including `FIPS 180-4 SHA-256 cryptographic known-answer self-test verified` and `OncoBeam Healthy=0.0000 Gy`.

### 3. Launch the 4-Process Real-Time Stack & Console
```sh
./QNX-hackathon
```

Open **`http://192.168.56.101:8080`** (replace with your target IP):
1. Switch between the 3 live clinical imaging modes (**Tumor Scan**, **X-Ray + PET-CT**, **Anatomy**).
2. Trigger live scenarios via buttons or keys **`1`–`4`**: Cough, Hack AI, Crash AI (`kill -9`), and CPU Overload.
3. Open **Engineering details** to inspect live QNX PIDs, `mlock pinned` / `sandboxed` status, the 500 Hz `ClockCycles()` jitter oscilloscope, and the SHA-256 audit log.

To stop cleanly on target: `slay -f QNX-hackathon`.

---

## Live Target Verification & Testing

While `QNX-hackathon` is running on the QNX target, inspect the live OS state directly:

```sh
# Separate microkernel processes & pinned SCHED_FIFO priorities (60f, 35f, 20f, 10f/8f)
pidin -p QNX-hackathon -F "%a %b %N %p %H"

# Live JSON telemetry directly from the custom QNX Resource Manager
cat /dev/linac/beam

# Structured QNX slog2 clinical safety audit logs
slog2info -b oncobeam_vital
```

Run the 76-check host verification suite (static QNX audit, JS syntax via `node --check`, 10,000-tick math twin, and 60,000-tick VirtualBox tick-skip jitter soak):

```bash
python tests/verify_oncobeam.py
```

**HTTP API:**
- `GET /api/state` — live telemetry JSON snapshot
- `GET /clinical.jpg`, `/xray.jpg`, `/anatomy.jpg` — offline embedded imaging plates
- `POST /api/fault?type=cough|spoof|kill_ml|cpu_storm|baseline_shift|rapid|normal|hold|resume|reset` — fault & scenario injection (`GET` returns `405`; unknown types return `400`)

---

## Design Tradeoffs & Roadmap

- **Why Deterministic Online NLMS + ACI instead of a GPU Neural Network?** For safety-critical IEC 62304 Class C control loops, a bounded-weight, zero-allocation online adaptive predictor (`< 10 µs` WCET, no matrix inversion, no dynamic allocation) paired with distribution-free Gibbs & Candès Adaptive Conformal Inference gives strict real-time determinism and auditability on embedded CPUs—complementing offline research platforms like SlicerRT, OpenTPS, and TrackRAD that run in non-RT Python/MATLAB.
- **Current Research Scope:** Breathing trajectories use 2D analytical Lujan-inspired kinematics with cough/drift/rapid presets, healthy dose is modeled as a scalar counterfactual rather than a 3D Monte Carlo DVH, and `qnx/oncobeam.secpol` compiles cleanly while runtime privilege dropping is enforced directly via `procmgr_ability()` and `PROT_READ` shared memory.
- **Next Steps:** Ingesting live 3D stereo kV/optical tracking via **OpenIGTLink**, driving a hardware-isolated FPGA/GPIO beam-enable relay on QNX `aarch64le`, and embedding `qnx/oncobeam.secpol` into a signed QNX boot IFS.

---

## Codelab Tutorial

A full step-by-step tutorial walking through how to build a QNX 8.0 Resource Manager, 500 Hz `SIGEV_PULSE` loop, `ClockCycles()` jitter monitor, `procmgr_ability()` sandbox, and Conformal-AI interlock from scratch is available in **[codelab/index.md](codelab/index.md)**.

---

## License

Released under the **MIT License** — see [LICENSE](LICENSE). All 3 embedded clinical imaging plates (`/clinical.jpg`, `/xray.jpg`, `/anatomy.jpg`) are original copyright-free assets created for OncoBeam-QNX.
