# OncoBeam-QNX — Conformal-AI Robotic Radiotherapy Beam-Gating Interlock on QNX OS 8.0

[![Platform: QNX SDP 8.0](https://img.shields.io/badge/Platform-QNX%20SDP%208.0-0070c0)](#evidence-of-qnx-80-use)
[![Category: Robotics & Medical](https://img.shields.io/badge/Category-Robotics%20%26%20Medical-10d98e)](#overview)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

> **QNX Global Hackathon 2026 Submission**  
> **Category:** Robotics & Medical *(also eligible for **Best Use of QNX-Specific Technologies** and **Best Codelab / Tutorial**)*  
> **Target Platform:** QNX OS 8.0 (`vbox-qnx800-x86_64` VirtualBox x86_64 & `aarch64le` dual-arch build)  
> **Toolchain:** QNX SDP 8.0 · `QnxRecMake` (`q++`, `-std=gnu++17`) · VS Code QNX Toolkit (`qnx.qnx-vscode`)

---

## ⏱️ 60-Second Summary for Judges

**The problem.** Lung and liver tumors move 15–30 mm with every breath. Robotic radiotherapy machines use AI to aim the beam 120 ms ahead, but an AI always outputs a confident guess, even when the patient coughs, the model is fed bad data, or the software crashes. Every wrong guess sends radiation into the heart or healthy lung.

**What you see when you run it.** Open the console at `http://<qnx-vm-ip>:8080`. You get a live hospital **Robotic LINAC Beam's-Eye-View (BEV) Tumor Scan** (plus 1-click **`X-Ray + PET-CT`** and **`Anatomy`** tabs — all 3 copyright-free and embedded offline inside the QNX binary) showing the left-lung tumor moving beside the beating heart, 9 pairs of metallic tungsten MLC collimator leaves, dual 6 MV OAR-sparing photon beams, 3 CyberKnife gold fiducials, a live beam-to-heart millimeter caliper, and the green/red Conformal Safety Bubble. A large status banner explains in plain English what is happening, a scoreboard compares healthy-tissue dose against an ordinary AI, and a timeline explains every safety decision.

**What makes it different.** The AI never decides whether the beam is on. That decision belongs to a separate, highest-priority QNX process: a native resource manager at `/dev/linac/beam`. It checks the AI 500 times per second and switches the beam off in microseconds when the AI is **uncertain** (adaptive conformal prediction), **impossible** (plausibility clamp), or **silent** (25 ms dead-man watchdog).

**Try it in 4 clicks.** *Make the patient cough → Hack the AI → Crash the AI (a real `kill -9`) → Overload the computer.* Each time, the beam stops and healthy tissue stays at **0.0000 Gy**. The scoreboard shows the dose an ordinary AI would have delivered, and a crashed AI restarts itself while the safety switch keeps running and misses no deadlines.

**Why QNX.** Hardware-MMU process isolation (the Non-Vital AI maps `/oncobeam_shm` strictly read-only `PROT_READ` and revokes/locks kernel abilities at runtime via `procmgr_ability()`), RAM-pinned fixed-priority hard real-time scheduling (`mlockall`, `_NTO_CHF_FIXED_PRIORITY`, `SCHED_FIFO` 60, 500 Hz kernel timer pulses), native resource managers with typed `devctl()` IPC, FIPS 180-4 **SHA-256** chained audit logs mirrored to `slog2`, and a compiled `secpol` policy. All of it can be checked live with `pidin`, `cat /dev/linac/beam`, and `slog2info`.

> Research and demonstration software — not a medical device.

---

## 1. Plain-English Overview (For Non-Technical Readers)

When doctors treat a cancer tumor inside a patient's **lung or liver** using a robotic radiation machine (a **LINAC**, such as CyberKnife or TrueBeam), the patient is awake and breathing. Every breath shifts the tumor **15 to 30 millimeters** up and down—right next to the **heart and spinal cord**.

Because the robot's radiation shutter takes about **120 milliseconds** to move, modern systems rely on **AI** to predict where the tumor will be 120 ms in the future.

**The Dangerous Gap:** Standard AI always outputs a confident guess—even if the patient suddenly **coughs, gasps, or shifts**, or if the AI software glitches. Firing radiation for even half a second on a wrong guess harms healthy organs.

**How `OncoBeam-QNX` Solves It:**
1. **A Smart AI "Safety Bubble" (Adaptive Conformal Prediction):** Instead of just guessing one spot, our AI calculates a mathematically calibrated **99% Safety Bubble** around its prediction. When breathing is smooth, the bubble stays tiny and **GREEN** (`BEAM ON`). The millisecond a patient coughs, the bubble expands and flashes **RED**.
2. **An Unbreakable QNX 8.0 Microsecond Kill-Switch (`/dev/linac/beam`):** On QNX OS 8.0, the AI runs in a separate, low-priority sandboxed OS process while the **Vital Beam Kill-Switch** runs in a protected, highest-priority microkernel process checking every **2 milliseconds (500 Hz)**.
   - If the Safety Bubble grows past the tumor margin (`3.4 mm`),
   - **OR** the AI hallucinates an impossible jump,
   - **OR** the AI process literally crashes (`kill -9`),
   
   **QNX shuts the radiation beam OFF in microseconds**—keeping healthy organ radiation at **`0.0000 Gy`**—and automatically restarts the dead AI process while the vital safety loop never misses a beat.

---

## 2. System Architecture (QNX 8.0 Microkernel Isolation)

```mermaid
flowchart TB
    SIM["patient-sim (SCHED_FIFO Prio 35)<br/>200 Hz Respiratory Tumor & 120ms MLC Physics"]

    subgraph NonVital["Non-Vital AI Plane (MMU Read-Only & procmgr_ability Jailed)"]
        ML["ml-predictor (SCHED_FIFO Prio 20)<br/>Online NLMS 120ms Predictor + Adaptive Conformal Inference (ACI)<br/>SHM=PROT_READ · procmgr_ability() locked · Zero-Alloc C++17"]
    end

    subgraph Vital["IEC 62304 Vital Safety Plane (Sole Beam & Audit Owner)"]
        RM["beam-interlock (SCHED_FIFO Prio 60, fixed-priority channel, mlockall)<br/>QNX Resource Manager: /dev/linac/beam<br/>500 Hz CLOCK_MONOTONIC SIGEV_PULSE + ClockCycles() Jitter"]
        AUDIT["QNX slog2f() + FIPS 180-4 SHA-256 Cryptographic Audit Chain"]
    end

    subgraph Control["Supervision & Clinical Console Plane"]
        SUP["supervisor + hmi-http (SCHED_FIFO Prio 10)<br/>posix_spawnp() Auto-Recovery + io-sock HTTP :8080"]
        UI["Radiotherapy Safety Console (Browser @ http://192.168.56.101:8080)<br/>Plain-English Status · Live Patient View · Scoreboard · 1-Click Scenarios"]
    end

    SIM -->|"Zero-Copy shm_open /oncobeam_shm"| ML
    SIM -->|"Zero-Copy shm_open /oncobeam_shm"| RM
    ML -->|"Native QNX devctl(DCMD_BEAM_ML_UPDATE) / MsgSend"| RM
    RM --> AUDIT
    SUP -->|"waitpid() + SIGKILL Auto-Respawn & devctl()"| RM
    SUP -->|"io-sock TCP HTTP/JSON"| UI
```

### Why QNX OS 8.0 (and Not Standard Linux)?
| Safety Requirement | Standard Linux (Monolithic) | OncoBeam-QNX on QNX OS 8.0 (Microkernel) |
| :--- | :--- | :--- |
| **AI Crash Isolation** | Shared daemon or monolithic driver stalls risk cascade failures | `ml-predictor` runs in an isolated address space; `kill -9` triggers the 25 ms watchdog cutoff and an automatic respawn (process start takes a few ms) with **0 vital deadline misses** |
| **Hard Real-Time Determinism** | Background page-cache/RCU/workqueue jitter spikes under load | `SCHED_FIFO` Priority 60 on a fixed-priority channel (`_NTO_CHF_FIXED_PRIORITY`) + `timer_create(CLOCK_MONOTONIC)` + `SIGEV_PULSE` preempts CPU storms, measured with microsecond `ClockCycles()` precision |
| **OS-Native Interlock Device** | Custom kernel module (`insmod`) required to expose `/dev/*` safely | User-space QNX **Resource Manager (`resmgr_attach`)** mounts `/dev/linac/beam` natively—readable via `cat /dev/linac/beam` and controlled via typed `devctl()` |
| **Least-Privilege Hardening** | Coarse root/non-root permissions unless complex SELinux policies written | Native QNX `secpol` ([qnx/oncobeam.secpol](qnx/oncobeam.secpol)) restricts `/dev/linac/beam` ownership exclusively to `oncobeam_vital_t` |

---

## 3. Evidence of QNX 8.0 Use (For Hackathon Reviewers)

| QNX 8.0 Capability | Exact Files & Functions in This Repository | How Reviewers Can Verify |
| :--- | :--- | :--- |
| **QNX Resource Manager (`/dev/linac/beam`)** | `src/beam_interlock.cpp`: `ChannelCreate(_NTO_CHF_FIXED_PRIORITY)` + `dispatch_create_channel()`, `iofunc_func_init(_RESMGR_CONNECT_NFUNCS, ..., _RESMGR_IO_NFUNCS, ...)`, `resmgr_attach()`, `io_read_handler()`, `io_devctl_handler()` | Run `cat /dev/linac/beam` in QNX target shell to read live safety JSON directly from the resource manager; `pidin` shows it pinned at priority `60f` |
| **Native QNX Typed IPC (`devctl` / `MsgSend`)** | `src/oncobeam_ipc.hpp`: `DCMD_BEAM_ML_UPDATE` (`__DIOTF`), `DCMD_BEAM_FAULT_CMD` (`__DIOT`), `DCMD_BEAM_GET_STATUS` (`__DIOF`); `src/ml_predictor.cpp` (`devctl()`) & `src/beam_interlock.cpp` (`_DEVCTL_DATA`, `_RESMGR_PTR`) | Bidirectional ML prediction & interlock state exchange across isolated PIDs |
| **Kernel Timer Pulses (500 Hz)** | `src/beam_interlock.cpp`: `pulse_attach(dpp, MSG_FLAG_ALLOC_PULSE, ...)`, `message_connect(dpp, MSG_FLAG_SIDE_CHANNEL)`, `SIGEV_PULSE_INIT()`, `timer_create(CLOCK_MONOTONIC)` | 2 ms vital interlock cadence measured live on `ClockCycles()` oscilloscope |
| **Hardware-Cycle Profiling** | `src/qnx_runtime.hpp` & `src/beam_interlock.cpp`: `ClockCycles()`, `SYSPAGE_ENTRY(qtime)->cycles_per_sec` | Live `last / p99 / max` microsecond jitter and cutoff latency reported in UI & `/dev/linac/beam` |
| **Real-Time Priority Scheduling** | `src/qnx_runtime.hpp`: `sched_setscheduler(0, SCHED_FIFO, ...)` (Prio 60 Vital / 35 Sim / 20 ML / 10 HMI / 8 CPU Storm) | Run `pidin -p QNX-hackathon -F "%a %b %N %p %H"` on target to verify separate PIDs & priorities |
| **Zero-Copy Shared Memory** | `src/qnx_runtime.hpp`: `shm_open("/oncobeam_shm")`, `ftruncate()`, `mmap()` | 200 Hz sensor stream shared zero-copy across processes |
| **QNX Structured Logging (`slog2`)** | `src/qnx_runtime.hpp` & `src/beam_interlock.cpp`: `slog2_register()`, `slog2f()` linked with `-lslog2` | Run `slog2info -b oncobeam_vital` on target to view timestamped clinical audit events |
| **QNX 8.0 `io-sock` Networking** | `src/hmi_server.cpp` linked with `-lsocket` in `common.mk` | Open `http://192.168.56.101:8080` directly from host browser |
| **Hardware-MMU Read-Only AI & Runtime `procmgr_ability()`** | `src/ml_predictor.cpp`: `map_shared_state(false, true)` (`O_RDONLY` + `PROT_READ`), `procmgr_ability(0, ... PROCMGR_AOP_DENY \| PROCMGR_AOP_LOCK \| PROCMGR_AID_PATHSPACE / IO / INTERRUPT / PRIORITY)` | `cat /dev/linac/beam` reports `"ml_sandbox_locked":true`; untrusted AI cannot write vital SHM (`SIGSEGV`) or mount `/dev/*` |
| **RAM-Pinned Vital Core (`mlockall`)** | `src/beam_interlock.cpp`: `mlockall(MCL_CURRENT \| MCL_FUTURE)` at startup | `cat /dev/linac/beam` reports `"vital_mlock":true` (eliminates page-fault latency jitter) |
| **QNX Security Policy (`secpol`)** | `qnx/oncobeam.secpol`: Vital (`oncobeam_vital_t`) vs. Non-Vital (`oncobeam_ml_t`) pathspace & priority rules | Compile with `secpolcompile -o oncobeam_secpol.bin qnx/oncobeam.secpol` |
| **Cryptographic Audit Chain (SHA-256)** | `src/core_engine.cpp`: Zero-allocation FIPS 180-4 SHA-256 (`sha256_bytes`, `compute_audit_sha256`) + built-in NIST KAT (`"abc"`) | Verified in `--role selftest` and live via `cat /dev/linac/beam` (`"audit_chain_sha256"`) |
| **QNX Recursive Build (`QnxRecMake`)** | `Makefile`, `common.mk` (`CXXFLAGS += -std=gnu++17 -D_QNX_SOURCE`, `LIBS += slog2 socket m`), `nto/x86_64`, `nto/aarch64`, `QNX-hackathon.use` | Builds both `x86_64` and `aarch64le` ELF binaries via `make` / VS Code QNX Toolkit |

---

## 4. Module-by-Module Summary

For full technical and non-technical deep-dives of every module, framework, and mathematical equation, see **[docs/ARCHITECTURE_AND_MODULES.md](docs/ARCHITECTURE_AND_MODULES.md)**.

| File | Non-Technical Role | Technical Implementation |
| :--- | :--- | :--- |
| `QNX-hackathon.cpp` | Smart launcher that boots the whole hospital system with one click | Multi-role entrypoint (`--role supervisor\|interlock\|sim\|ml\|selftest`) resolving `/proc/self/exefile` |
| `src/oncobeam_ipc.hpp` | Shared "dictionary" so all 4 safety modules speak the same format | POD structs for `/oncobeam_shm`, QNX `devctl()` codes, priorities, IEC 62304 thresholds |
| `src/core_engine.hpp/.cpp` | The medical brain: breathing physics, AI Safety Bubble math, and kill-switch rules | Zero-allocation scaled leaky NLMS 120 ms predictor (elapsed-`dt` VirtualBox-jitter immune), Adaptive Conformal Inference (ACI), 4-gate Vital Arbiter with 30 ms re-arm hysteresis, FIPS 180-4 SHA-256 audit chain + NIST KAT, 10,000-tick `--role selftest` |
| `src/beam_interlock.cpp` | The unbreakable microsecond radiation kill-switch | Priority-60 QNX Resource Manager (`/dev/linac/beam`) on `_NTO_CHF_FIXED_PRIORITY` channel, `mlockall()` RAM-pinned, 500 Hz `SIGEV_PULSE` timer, sole audit writer, `slog2f()` |
| `src/patient_sim.cpp` | Realistic virtual patient lung-tumor simulator (no hardware needed) | Priority-35 200 Hz `clock_nanosleep(TIMER_ABSTIME)` Lujan breathing + cough/drift + 120 ms MLC lag |
| `src/ml_predictor.cpp` | The AI process that predicts tumor motion—hardware-jailed so crashes or hacks can't touch the beam | Priority-20 isolated process mapping `/oncobeam_shm` strictly `PROT_READ`, locking `procmgr_ability()`, streaming predictions via `devctl(DCMD_BEAM_ML_UPDATE)` |
| `src/hmi_server.cpp`, `src/hmi_ui.hpp` & `src/hmi_anatomy_asset.hpp` | Live clinical console in your browser (3 imaging tabs) + crash auto-restarter | Priority-10 `posix_spawnp()` HA supervisor, `poll()` `io-sock` HTTP server (`:8080`) serving 3 copyright-free offline imaging plates (`/clinical.jpg`, `/xray.jpg`, `/anatomy.jpg`), Robotic MLC tungsten leaves + 6 MV beams + live Heart caliper |
| `qnx/oncobeam.secpol` | Digital firewall separating AI permissions from radiation beam permissions | QNX 8.0 mandatory access control policy (`allow_attach`, priority ceilings) |
| `tests/verify_oncobeam.py` | Automated pre-flight safety & code verification script | Static QNX/API audit, `node --check` UI validation, 10,000-tick math verification and a 60,000-tick (2-minute) stability soak test |

---

## 5. Build & Run Instructions (QNX SDP 8.0 · VirtualBox x86_64 · QnxRecMake)

### Prerequisites
- **QNX Version:** QNX SDP 8.0 (QNX Everywhere)
- **Target:** `vbox-qnx800-x86_64` (Oracle VirtualBox x86_64 QNX 8.0 VM, e.g. `192.168.56.101`) or Raspberry Pi (`aarch64le`)
- **Toolchain:** `QnxRecMake` (`make` / `q++`) via VS Code QNX Toolkit (`qnx.qnx-vscode`) or a QNX SDP 8.0 command prompt
- **Host test suite (optional):** Python 3 and Node.js

> **Windows users:** the complete click-by-click guide (two terminals, exact `cmd.exe` / PowerShell commands, SSH tips, troubleshooting, demo script) is in **[docs/RUN_TEST_DEBUG_GUIDE.md](docs/RUN_TEST_DEBUG_GUIDE.md)**.

### Step 1: Build Both `x86_64` and `aarch64le` Binaries
In **VS Code** (with QNX Toolkit active), press **`Ctrl+Shift+B`** and run the build task, or from a Command Prompt after `call <qnx800>\qnxsdp-env.bat` (Windows) / `source <qnx800>/qnxsdp-env.sh` (Linux/macOS):
```bash
make clean
make
```
This builds:
- `nto/x86_64/o/QNX-hackathon` (for VirtualBox / QEMU x86_64)
- `nto/aarch64/o-le/QNX-hackathon` (for Raspberry Pi 4/5 aarch64le)

### Step 2: Run the 10,000-Tick On-Target IEC 62304 Verification Suite
Copy `nto/x86_64/o/QNX-hackathon` to the VM (via VS Code QNX Toolkit or `scp`). If an older copy is running, stop it first with `slay -f QNX-hackathon` — QNX will not overwrite a running program. Then run:
```sh
chmod +x ./QNX-hackathon
./QNX-hackathon --role selftest
```
Expected output: **`ALL CHECKS PASSED (0 failures)`** with `OncoBeam Healthy=0.0000 Gy`.

### Step 3: Launch the Full 4-Process Real-Time Stack & Live Console
Run with no arguments (or launch directly from VS Code QNX Toolkit):
```sh
./QNX-hackathon
```
Then open your host browser to:
- **`http://192.168.56.101:8080`** *(replace with your QNX VM's IP if different)*

To stop it, run `slay -f QNX-hackathon` on the target.

### Using the Console (No Training Needed)
1. **Watch.** A short welcome card explains the screen (reopen it any time with the **?** button). The blue circle is the tumor moving with each breath, and a green glow means the beam is on target.
2. **Read the status banner.** It always says in plain words what is happening and why. Green means treating, amber means getting ready, red means beam paused to protect the patient, and indigo means treatment complete.
3. **Click a scenario** (or press keys **1–4**): *Make the patient cough*, *Hack the AI*, *Crash the AI*, *Overload the computer*. A short message confirms each click.
4. **See the proof.** The *Protection scoreboard* compares healthy-tissue dose with OncoBeam-QNX against an ordinary AI, *What just happened* explains each safety decision, and *Why QNX makes this safe* shows live process IDs, safety checks and missed deadlines (always 0).
5. **Go deeper (optional).** Switch on **Engineering details** for QNX PIDs and priorities, the 500 Hz timing-jitter chart, conformal-prediction metrics and the raw tamper-evident audit log.

When the full 2.00 Gy dose has been delivered, the console shows **"Treatment complete"** with a **Start new treatment** button.

### Step 4: Verify Native QNX 8.0 Internals Live in QNX Shell
While `OncoBeam-QNX` is running, open a second shell on the QNX target:
```sh
# 1. Inspect the separate microkernel processes & fixed SCHED_FIFO priorities (60f, 35f, 20f, 10f/8f)
pidin -p QNX-hackathon -F "%a %b %N %p %H"

# 2. Read live JSON straight from the custom QNX Resource Manager!
cat /dev/linac/beam

# 3. Inspect structured QNX slog2 clinical safety audit logs
slog2info -b oncobeam_vital

# 4. (Optional) Kill the AI process manually from shell to watch QNX watchdog + auto-respawn!
# kill -9 <ml_predictor_pid>
```

### Step 5: Host-Side Automated Verification & Debugging
- **Host Verification Suite (75+ checks, ~15 s):** `python tests/verify_oncobeam.py`
- **Live QNX CLI Debugging:** `slog2info -w -b oncobeam_vital`, `pidin -p QNX-hackathon threads`, `cat /dev/linac/beam`, and `slay -f QNX-hackathon` to stop the app cleanly.
- **REST API (POST-only fault injection):** `GET /api/state` returns live JSON; `GET /clinical.jpg`, `/xray.jpg`, `/anatomy.jpg` serve the 3 embedded copyright-free offline clinical plates; `POST /api/fault?type=cough|spoof|kill_ml|cpu_storm|baseline_shift|rapid|normal|hold|resume|reset` injects a scenario (`GET` returns `405`, unknown types return `400`).
- **Full Step-by-Step VS Code-to-Execution Guide:** See **[docs/RUN_TEST_DEBUG_GUIDE.md](docs/RUN_TEST_DEBUG_GUIDE.md)**.

---

## 6. Design Tradeoffs, Limitations & Clinical Roadmap

- **Why Deterministic Online NLMS + ACI instead of a GPU Deep Neural Network?** In IEC 62304 Class C safety-critical medical software, a bounded-weight, zero-allocation online adaptive predictor (`< 10 µs` WCET, no matrix inversion, no garbage collection) paired with distribution-free Gibbs & Candès Adaptive Conformal Inference provides formal auditability and hard real-time determinism on embedded CPUs—complementing offline research platforms like **SlicerRT**, **OpenTPS**, and **TrackRAD** that run in non-RT Python/MATLAB.
- **Current Scope (Research Prototype):** Breathing trajectories use 2D analytical Lujan-inspired kinematics + cough/drift/rapid presets, healthy dose is modeled as a scalar counterfactual rather than a 3D Monte Carlo DVH, and `qnx/oncobeam.secpol` compiles cleanly while runtime privilege dropping is actively enforced via `procmgr_ability()` + `PROT_READ` SHM.
- **Clinical Hardware Roadmap:** Ingesting live 3D stereo kV/optical tracking via **OpenIGTLink**, driving a hardware-isolated FPGA/GPIO beam-enable relay on QNX `aarch64le`, and deploying `qnx/oncobeam.secpol` into a signed QNX boot IFS.

---

## 7. Bonus Codelab / Tutorial
Want to learn how to build a real-time QNX 8.0 Resource Manager + Conformal-AI safety interlock from scratch? Follow our step-by-step QNX Codelab:
- **[codelab/index.md](codelab/index.md)** — *Building a Safety-Critical Conformal-AI Medical Interlock on QNX OS 8.0*

---

## 8. License
Released under the **MIT License** — see [LICENSE](LICENSE). All 3 embedded clinical imaging plates (`/clinical.jpg`, `/xray.jpg`, `/anatomy.jpg`) are original copyright-free assets generated specifically for OncoBeam-QNX.
