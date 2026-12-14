# OncoBeam-QNX — Conformal-AI Robotic Radiotherapy Beam-Gating Interlock on QNX OS 8.0

[![Platform: QNX SDP 8.0](https://img.shields.io/badge/Platform-QNX%20SDP%208.0-0070c0)](#evidence-of-qnx-80-use)
[![Category: Robotics & Medical](https://img.shields.io/badge/Category-Robotics%20%26%20Medical-10d98e)](#overview)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

> **QNX Global Hackathon 2026 Submission**  
> **Category:** Robotics & Medical *(also eligible for **Best Use of QNX-Specific Technologies** and **Best Codelab / Tutorial**)*  
> **Target Platform:** QNX OS 8.0 (`vbox-qnx800-x86_64` VirtualBox x86_64 & `aarch64le` dual-arch build)  
> **Toolchain:** QNX SDP 8.0 · `QnxRecMake` (`q++`, `-std=gnu++17`) · VS Code QNX Toolkit (`qnx.qnx-vscode`)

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

    subgraph NonVital["Non-Vital AI Plane (Crash-Isolated)"]
        ML["ml-predictor (SCHED_FIFO Prio 20)<br/>Online RLS 120ms Predictor + Adaptive Conformal Inference (ACI)<br/>Zero-Alloc C++17 (<40 us/inference)"]
    end

    subgraph Vital["IEC 62304 Vital Safety Plane (Sole Beam & Audit Owner)"]
        RM["beam-interlock (SCHED_FIFO Prio 60)<br/>QNX Resource Manager: /dev/linac/beam<br/>500 Hz CLOCK_MONOTONIC SIGEV_PULSE + ClockCycles() Jitter"]
        AUDIT["QNX slog2f() + FNV-1a 64-bit Tamper-Evident Audit Chain"]
    end

    subgraph Control["Supervision & Clinical Console Plane"]
        SUP["supervisor + hmi-http (SCHED_FIFO Prio 10)<br/>posix_spawnp() Auto-Recovery + io-sock HTTP :8080"]
        UI["Hospital Radiotherapy Console (Browser @ http://192.168.56.101:8080)<br/>2D Tumor Canvas · Conformal Bubble · Live PIDs · 1-Click Faults"]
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
| **AI Crash Isolation** | Shared daemon or monolithic driver stalls risk cascade failures | `ml-predictor` runs in an isolated address space; `kill -9` triggers 25 ms watchdog cutoff and sub-50 ms respawn with **0 vital deadline misses** |
| **Hard Real-Time Determinism** | Background page-cache/RCU/workqueue jitter spikes under load | `SCHED_FIFO` Priority 60 `timer_create(CLOCK_MONOTONIC)` + `SIGEV_PULSE` preempts CPU storms with microsecond `ClockCycles()` precision |
| **OS-Native Interlock Device** | Custom kernel module (`insmod`) required to expose `/dev/*` safely | User-space QNX **Resource Manager (`resmgr_attach`)** mounts `/dev/linac/beam` natively—readable via `cat /dev/linac/beam` and controlled via typed `devctl()` |
| **Least-Privilege Hardening** | Coarse root/non-root permissions unless complex SELinux policies written | Native QNX `secpol` ([qnx/oncobeam.secpol](qnx/oncobeam.secpol)) restricts `/dev/linac/beam` ownership exclusively to `oncobeam_vital_t` |

---

## 3. Evidence of QNX 8.0 Use (For Hackathon Reviewers)

| QNX 8.0 Capability | Exact Files & Functions in This Repository | How Reviewers Can Verify |
| :--- | :--- | :--- |
| **QNX Resource Manager (`/dev/linac/beam`)** | `src/beam_interlock.cpp`: `dispatch_create()`, `iofunc_func_init(_RESMGR_CONNECT_NFUNCS, ..., _RESMGR_IO_NFUNCS, ...)`, `resmgr_attach()`, `io_read_handler()`, `io_devctl_handler()` | Run `cat /dev/linac/beam` in QNX target shell to read live safety JSON directly from the resource manager |
| **Native QNX Typed IPC (`devctl` / `MsgSend`)** | `src/oncobeam_ipc.hpp`: `DCMD_BEAM_ML_UPDATE` (`__DIOTF`), `DCMD_BEAM_FAULT_CMD` (`__DIOT`), `DCMD_BEAM_GET_STATUS` (`__DIOF`); `src/ml_predictor.cpp` (`devctl()`) & `src/beam_interlock.cpp` (`_DEVCTL_DATA`, `_RESMGR_PTR`) | Bidirectional ML prediction & interlock state exchange across isolated PIDs |
| **Kernel Timer Pulses (500 Hz)** | `src/beam_interlock.cpp`: `pulse_attach(dpp, MSG_FLAG_ALLOC_PULSE, ...)`, `message_connect(dpp, MSG_FLAG_SIDE_CHANNEL)`, `SIGEV_PULSE_INIT()`, `timer_create(CLOCK_MONOTONIC)` | 2 ms vital interlock cadence measured live on `ClockCycles()` oscilloscope |
| **Hardware-Cycle Profiling** | `src/qnx_runtime.hpp` & `src/beam_interlock.cpp`: `ClockCycles()`, `SYSPAGE_ENTRY(qtime)->cycles_per_sec` | Live `last / p99 / max` microsecond jitter and cutoff latency reported in UI & `/dev/linac/beam` |
| **Real-Time Priority Scheduling** | `src/qnx_runtime.hpp`: `sched_setscheduler(0, SCHED_FIFO, ...)` (Prio 60 Vital / 35 Sim / 20 ML / 10 HMI / 8 CPU Storm) | Run `pidin -p QNX-hackathon -F "%a %b %N %p %H"` on target to verify separate PIDs & priorities |
| **Zero-Copy Shared Memory** | `src/qnx_runtime.hpp`: `shm_open("/oncobeam_shm")`, `ftruncate()`, `mmap()` | 200 Hz sensor stream shared zero-copy across processes |
| **QNX Structured Logging (`slog2`)** | `src/qnx_runtime.hpp` & `src/beam_interlock.cpp`: `slog2_register()`, `slog2f()` linked with `-lslog2` | Run `slog2info -b oncobeam_vital` on target to view timestamped clinical audit events |
| **QNX 8.0 `io-sock` Networking** | `src/hmi_server.cpp` linked with `-lsocket` in `common.mk` | Open `http://192.168.56.101:8080` directly from host browser |
| **QNX Security Policy (`secpol`)** | `qnx/oncobeam.secpol`: Vital (`oncobeam_vital_t`) vs. Non-Vital (`oncobeam_ml_t`) pathspace & priority rules | Compile with `secpolcompile -o oncobeam_secpol.bin qnx/oncobeam.secpol` |
| **QNX Recursive Build (`QnxRecMake`)** | `Makefile`, `common.mk` (`CXXFLAGS += -std=gnu++17 -D_QNX_SOURCE`, `LIBS += slog2 socket m`), `nto/x86_64`, `nto/aarch64`, `QNX-hackathon.use` | Builds both `x86_64` and `aarch64le` ELF binaries via `make` / VS Code QNX Toolkit |

---

## 4. Module-by-Module Summary

For full technical and non-technical deep-dives of every module, framework, and mathematical equation, see **[docs/ARCHITECTURE_AND_MODULES.md](docs/ARCHITECTURE_AND_MODULES.md)**.

| File | Non-Technical Role | Technical Implementation |
| :--- | :--- | :--- |
| `QNX-hackathon.cpp` | Smart launcher that boots the whole hospital system with one click | Multi-role entrypoint (`--role supervisor\|interlock\|sim\|ml\|selftest`) resolving `/proc/self/exefile` |
| `src/oncobeam_ipc.hpp` | Shared "dictionary" so all 4 safety modules speak the same format | POD structs for `/oncobeam_shm`, QNX `devctl()` codes, priorities, IEC 62304 thresholds |
| `src/core_engine.hpp/.cpp` | The medical brain: breathing physics, AI Safety Bubble math, and kill-switch rules | Zero-allocation Online RLS (7-dim), Adaptive Conformal Inference (ACI), 4-check Vital Arbiter, FNV-1a hash chain, 10,000-tick `--role selftest` |
| `src/beam_interlock.cpp` | The unbreakable microsecond radiation kill-switch | Priority-60 QNX Resource Manager (`/dev/linac/beam`), 500 Hz `SIGEV_PULSE` timer, sole audit writer, `slog2f()` |
| `src/patient_sim.cpp` | Realistic virtual patient lung-tumor simulator (no hardware needed) | Priority-35 200 Hz `clock_nanosleep(TIMER_ABSTIME)` Lujan breathing + cough/drift + 120 ms MLC lag |
| `src/ml_predictor.cpp` | The AI process that predicts tumor motion—safely isolated so crashes can't hurt the patient | Priority-20 isolated process streaming predictions via `devctl(DCMD_BEAM_ML_UPDATE)` + adversarial spoof hook |
| `src/hmi_server.cpp` & `src/hmi_ui.hpp` | The live Hospital Treatment Console in your browser + crash auto-restarter | Priority-10 `posix_spawnp()` HA supervisor, `waitpid()` auto-respawn, `io-sock` HTTP server (`:8080`), zero-dependency HTML5 Canvas UI |
| `qnx/oncobeam.secpol` | Digital firewall separating AI permissions from radiation beam permissions | QNX 8.0 mandatory access control policy (`allow_attach`, priority ceilings) |
| `tests/verify_oncobeam.py` | Automated pre-flight safety & code verification script | 38-check static QNX audit, `node --check` JS validation, and 10,000-tick math verification |

---

## 5. Build & Run Instructions (QNX SDP 8.0 · VirtualBox x86_64 · QnxRecMake)

### Prerequisites
- **QNX Version:** QNX SDP 8.0 (QNX Everywhere)
- **Target:** `vbox-qnx800-x86_64` (Oracle VirtualBox x86_64 QNX 8.0 VM, e.g. `192.168.56.101`) or Raspberry Pi (`aarch64le`)
- **Toolchain:** `QnxRecMake` (`make` / `q++`) via VS Code QNX Toolkit (`qnx.qnx-vscode`)

### Step 1: Build Both `x86_64` and `aarch64le` Binaries
In **VS Code** (with QNX Toolkit active), press **`Ctrl+Shift+B`** and run **`QNX: build`** (or from a QNX SDP 8.0 terminal):
```bash
make clean
make
```
This builds:
- `nto/x86_64/o/QNX-hackathon` (for VirtualBox / QEMU x86_64)
- `nto/aarch64/o-le/QNX-hackathon` (for Raspberry Pi 4/5 aarch64le)

### Step 2: Run the 10,000-Tick On-Target IEC 62304 Verification Suite
Deploy `nto/x86_64/o/QNX-hackathon` to `vbox-qnx800-x86_64` (via VS Code QNX Toolkit or `scp`) and run:
```sh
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

### Step 4: Verify Native QNX 8.0 Internals Live in QNX Shell
While `OncoBeam-QNX` is running, open a second shell on the QNX target:
```sh
# 1. Inspect the 4 separate microkernel processes & SCHED_FIFO priorities (60, 35, 20, 10)
pidin -p QNX-hackathon -F "%a %b %N %p %H"

# 2. Read live JSON straight from the custom QNX Resource Manager!
cat /dev/linac/beam

# 3. Inspect structured QNX slog2 clinical safety audit logs
slog2info -b oncobeam_vital

# 4. (Optional) Kill the AI process manually from shell to watch QNX watchdog + auto-respawn!
# kill -9 <ml_predictor_pid>
```

### Step 5: Host-Side Automated Verification & Debugging
- **Host Verification Suite (38 checks):** `python tests/verify_oncobeam.py`
- **Live QNX CLI Debugging:** `slog2info -w -b oncobeam_vital`, `pidin -p QNX-hackathon threads`, `sockstat -l | grep 8080`, or `slay -f QNX-hackathon` to clean up stray processes.
- **Full Step-by-Step Build, Run, Test, GDB/Momentics Debug, Troubleshooting & Demo Guide:** See **[docs/RUN_TEST_DEBUG_GUIDE.md](docs/RUN_TEST_DEBUG_GUIDE.md)**.

---

## 6. Bonus Codelab / Tutorial
Want to learn how to build a real-time QNX 8.0 Resource Manager + Conformal-AI safety interlock from scratch? Follow our step-by-step QNX Codelab:
- **[codelab/index.md](codelab/index.md)** — *Building a Safety-Critical Conformal-AI Medical Interlock on QNX OS 8.0*

---

## 7. License
Released under the **MIT License** — see [LICENSE](LICENSE).
