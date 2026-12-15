# QNX 8.0 Codelab: Building a Safety-Critical Conformal-AI Medical Interlock Resource Manager

- **Duration:** ~35 minutes
- **Skill Level:** Beginner to Intermediate (QNX SDP 8.0 & C++17)
- **Target:** QNX OS 8.0 on VirtualBox (`vbox-qnx800-x86_64`), QEMU x86_64, or Raspberry Pi (`aarch64le`)
- **What You Will Learn:**
  1. Why safety-critical AI (like robotic radiotherapy) must separate **Non-Vital AI** from a **Vital Hard-Real-Time Interlock** on QNX OS 8.0.
  2. How to build a custom **QNX Resource Manager** mounted at `/dev/linac/beam` with `io_read` (`cat /dev/linac/beam`) and bidirectional `devctl()` (`__DIOTF`).
  3. How to wire a **500 Hz `CLOCK_MONOTONIC` kernel timer pulse (`SIGEV_PULSE`)** into a QNX resource manager and measure true microsecond jitter using **`ClockCycles()`**.
  4. How to combine **Online Adaptive Conformal Inference (ACI)** with **QNX microkernel crash isolation (`kill -9` survival + auto-respawn)** and **`slog2`** structured logging.

---

## Step 1: Understanding the Problem & QNX 8.0 Microkernel Pattern

In robotic lung radiotherapy, a tumor shifts up to 30 mm while the patient breathes. An AI predictor forecasts tumor movement 120 ms ahead to compensate for mechanical collimator lag—but if the patient coughs or the AI crashes, firing radiation even briefly injures healthy organs.

Rather than running AI and safety controls in one process, we use QNX OS 8.0's **microkernel isolation** across 4 separate processes:

| Process | QNX `SCHED_FIFO` Priority | Role | Can Crash Safely? |
| :--- | :---: | :--- | :---: |
| `beam-interlock` | **60 (Highest)** | Owns `/dev/linac/beam`; runs 500 Hz safety checks & cuts beam in `<100 µs` | Vital Safety Core |
| `patient-sim` | **35** | Streams 200 Hz respiratory kinematics into `/oncobeam_shm` | Restartable |
| `ml-predictor` | **20** | Runs online NLMS prediction + Adaptive Conformal Safety Bubble; sends `devctl()` to `/dev/linac/beam` | **YES — kill -9 tested live!** |
| `supervisor + hmi` | **10** | Auto-restarts crashed AI processes + serves Hospital Console on `:8080` | Non-Vital |

---

## Step 2: Prerequisites & Project Setup (`QnxRecMake`)

1. Install **QNX SDP 8.0** (free for non-commercial use via [QNX Everywhere](https://qnx.software/en/developers/get-started/qnx-everywhere)) and **VS Code + QNX Toolkit (`qnx.qnx-vscode`)**.
2. Boot your QNX 8.0 target VM (`vbox-qnx800-x86_64` or QEMU x86_64) and verify it connects in the VS Code **QNX TARGETS** panel.
3. Clone this repository and inspect `common.mk`:

```makefile
ifndef QCONFIG
QCONFIG=qconfig.mk
endif
include $(QCONFIG)

NAME=QNX-hackathon
EXTRA_INCVPATH += $(PROJECT_ROOT)/src
EXTRA_SRCVPATH += $(PROJECT_ROOT)/src
SRCS = QNX-hackathon.cpp core_engine.cpp beam_interlock.cpp patient_sim.cpp ml_predictor.cpp hmi_server.cpp

# Important QNX SDP 8.0 rule: use CXXFLAGS (not CCFLAGS) + gnu++17 + _QNX_SOURCE for C++17!
CXXFLAGS += -std=gnu++17 -D_QNX_SOURCE -O2 -Wall -Wextra -Wno-unused-parameter

# Link QNX 8.0 slog2, io-sock socket library, and math (resmgr & pthread live in QNX libc)
LIBS += slog2 socket m

include $(MKFILES_ROOT)/qtargets.mk
```

> **Key QNX 8.0 Beginner Tip:** Do **not** add `-lresmgr` or `-lpthread` in `common.mk`—both the Resource Manager framework and POSIX threads are built directly into QNX's `libc`! And always use **`-std=gnu++17 -D_QNX_SOURCE`** in `CXXFLAGS` so POSIX/Neutrino headers remain visible.

---

## Step 3: Define Typed QNX IPC (`devctl`) & Zero-Copy Shared Memory

Open `src/oncobeam_ipc.hpp`. Notice how we define a bidirectional QNX device control command using `__DIOTF`:

```cpp
#ifdef __QNX__
#define DCMD_BEAM_ML_UPDATE   __DIOTF(_DCMD_MISC, 0x41, oncobeam::MlPredictionMsg)
#define DCMD_BEAM_FAULT_CMD   __DIOT(_DCMD_MISC,  0x42, oncobeam::FaultCmdMsg)
#endif
```

- **`__DIOTF`** tells QNX Neutrino that data flows **both ways** in a single atomic `MsgSend()`/`MsgReply()` kernel round-trip: `ml-predictor` sends its predicted `(x, y)` and Conformal Safety Radius `q_t`, and `/dev/linac/beam` replies immediately with the current interlock status.
- Meanwhile, high-rate 200 Hz sensor frames live zero-copy in POSIX shared memory (`shm_open("/oncobeam_shm", ...)` + `mmap()`).

---

## Step 4: Mount `/dev/linac/beam` & Wire a 500 Hz `SIGEV_PULSE` Kernel Timer

Open `src/beam_interlock.cpp`. Three core QNX 8.0 patterns work together inside a single lock-free `dispatch_t` loop:

### 4.1 Mount the Resource Manager
```cpp
// A fixed-priority channel keeps this vital server at its own priority (60)
// even when lower-priority clients (the AI at 20) send it messages.
int chid = ChannelCreate(_NTO_CHF_FIXED_PRIORITY | _NTO_CHF_UNBLOCK | _NTO_CHF_DISCONNECT);
dispatch_t* dpp = dispatch_create_channel(chid, 0);
resmgr_connect_funcs_t connect_funcs{};
resmgr_io_funcs_t io_funcs{};
iofunc_func_init(_RESMGR_CONNECT_NFUNCS, &connect_funcs,
                 _RESMGR_IO_NFUNCS, &io_funcs);
io_funcs.read   = io_read_handler;   // Enables `cat /dev/linac/beam`!
io_funcs.devctl = io_devctl_handler; // Handles DCMD_BEAM_ML_UPDATE!

iofunc_attr_t attr{};
iofunc_attr_init(&attr, S_IFNAM | 0666, nullptr, nullptr);
resmgr_attach(dpp, &resmgr_attr, "/dev/linac/beam",
              _FTYPE_ANY, 0, &connect_funcs, &io_funcs, &attr);
```

### 4.2 Return Bidirectional `devctl()` Payloads Correctly
A classic QNX mistake is returning plain `EOK` from `io_devctl`, which omits the response struct! Always reply with `_RESMGR_PTR`:
```cpp
std::memset(&msg->o, 0, sizeof(msg->o));
msg->o.ret_val = EOK;
msg->o.nbytes  = static_cast<int32_t>(sizeof(MlPredictionMsg));
return _RESMGR_PTR(ctp, &msg->o, sizeof(msg->o) + sizeof(MlPredictionMsg));
```

### 4.3 Attach a Priority-60 500 Hz Periodic Timer Pulse & Measure `ClockCycles()` Jitter
```cpp
int pulse_code = pulse_attach(dpp, MSG_FLAG_ALLOC_PULSE, 0, timer_pulse_cb, nullptr);
int side_coid  = message_connect(dpp, MSG_FLAG_SIDE_CHANNEL);

struct sigevent ev{};
SIGEV_PULSE_INIT(&ev, side_coid, 60, pulse_code, 0);

timer_t tid{};
timer_create(CLOCK_MONOTONIC, &ev, &tid);

struct itimerspec it{};
it.it_value.tv_nsec    = 2000000L; // 2 ms = 500 Hz
it.it_interval.tv_nsec = 2000000L;
timer_settime(tid, 0, &it, nullptr);
```
Inside `timer_pulse_cb()`, measure true hardware-cycle timing jitter:
```cpp
uint64_t now_cycles = ClockCycles();
uint64_t cps        = SYSPAGE_ENTRY(qtime)->cycles_per_sec;
double   period_us  = (static_cast<double>(now_cycles - prev_cycles) * 1e6) / static_cast<double>(cps);
double   jitter_us  = std::fabs(period_us - 2000.0);
```

---

## Step 5: Add Online Adaptive Conformal Inference (Zero-Allocation C++17)

Open `src/core_engine.cpp` (`ConformalTumorPredictor`). At 200 Hz:
1. A 7-feature **online scaled leaky NLMS** predictor forecasts tumor position 120 ms ahead using `[1, x, y, vx, vy, ax, ay]`, starting from a physics prior (position + velocity × 0.12 s + ½ acceleration × 0.12²) and updating bounded weights strictly after the 120 ms target matures. Normalized steps and a small leak toward the prior make it unconditionally stable for long sessions.
2. **Adaptive Conformal Inference (ACI)** updates the target miscoverage level $\alpha_t$ after each realized residual $s_t$:
   $$\alpha_{t+1} = \text{clamp}\!\left(\alpha_t + \gamma(\alpha_{\text{target}} - \mathbb{I}(s_t > q_t)),\; 0.001,\; 0.20\right)$$
3. A **5 ms 1-Step Innovation Guard** detects sudden cough jolts on the very first sensor frame—expanding the Conformal Safety Bubble `q_eff` above the `3.4 mm` PTV limit so `beam-interlock` snaps the beam OFF in microseconds with **`0.0000 Gy` healthy tissue exposure**.

---

## Step 6: Build, Verify & Run Live Fault Injection on QNX 8.0

1. **Build for both `x86_64` and `aarch64le`:**
   ```bash
   make clean && make
   ```
2. **Run the automated 10,000-tick on-target self-test (including FIPS 180-4 SHA-256 KAT):**
   ```sh
   ./QNX-hackathon --role selftest
   ```
   Verify all 9 IEC 62304 & cryptographic checks pass with `Healthy=0.0000 Gy`.
3. **Launch the full 4-process QNX system:**
   ```sh
   ./QNX-hackathon
   ```
4. **Open the live Hospital Console in your browser:**
   Navigate to `http://192.168.56.101:8080` (your QNX VM IP).
5. **Run the 4 Live Verification Experiments** (close the welcome card with **Start watching** first):
   - Click **Make the patient cough** → the banner says *"Beam paused — the patient coughed"*, the safety bubble turns RED, and healthy-tissue dose stays `0.0000 Gy`.
   - Click **Hack the AI** → *"Beam paused — the AI gave an impossible answer"*: the vital plausibility clamp blocks a rogue AI lying about its confidence.
   - Click **Crash the AI** (a real `kill -9`) → the dead-man watchdog latches BEAM OFF, then the supervisor spawns a **new `ml-predictor` PID** (*AI restarts* goes up).
   - Open a QNX shell and verify OS internals directly:
     ```sh
     pidin -p QNX-hackathon -F "%a %b %N %p %H"
     cat /dev/linac/beam
     slog2info -b oncobeam_vital
     ```

---

## Step 7: Runtime QNX Hardening (`PROT_READ` SHM, `procmgr_ability`, `mlockall`) & `secpol`

Even on a stock VirtualBox image without a custom boot IFS, `OncoBeam-QNX` enforces least privilege **at runtime** using native QNX OS 8.0 calls:

1. **Hardware-MMU Read-Only AI (`src/ml_predictor.cpp`):** Maps `/oncobeam_shm` with `O_RDONLY` and `PROT_READ` — any attempt by a compromised AI to overwrite `beam_enabled` or the SHA-256 audit ring triggers an immediate hardware `SIGSEGV`, cutting the beam via the 25 ms watchdog.
2. **Locked Kernel Abilities (`procmgr_ability`):** Right after connecting to `/dev/linac/beam`, `ml-predictor` permanently revokes `PROCMGR_AID_PATHSPACE`, `PROCMGR_AID_IO`, `PROCMGR_AID_INTERRUPT`, and `PROCMGR_AID_PRIORITY`:
   ```cpp
   procmgr_ability(0,
       PROCMGR_ADN_ROOT | PROCMGR_AOP_DENY | PROCMGR_AOP_LOCK | PROCMGR_AID_PATHSPACE,
       PROCMGR_ADN_ROOT | PROCMGR_AOP_DENY | PROCMGR_AOP_LOCK | PROCMGR_AID_IO,
       PROCMGR_ADN_ROOT | PROCMGR_AOP_DENY | PROCMGR_AOP_LOCK | PROCMGR_AID_INTERRUPT,
       PROCMGR_ADN_ROOT | PROCMGR_AOP_DENY | PROCMGR_AOP_LOCK | PROCMGR_AID_PRIORITY,
       PROCMGR_AID_EOL);
   ```
3. **RAM-Pinned Vital Loop (`mlockall`):** `beam-interlock` calls `mlockall(MCL_CURRENT | MCL_FUTURE)` to lock its virtual pages in RAM, preventing page-fault latency spikes. Verify both live via `cat /dev/linac/beam` (`"vital_mlock":true,"ml_sandbox_locked":true`).
4. **Static Mandatory Access Control (`qnx/oncobeam.secpol`):** Inspect `qnx/oncobeam.secpol` and compile it on your QNX SDP 8.0 host with:
   ```bash
   secpolcompile -o oncobeam_secpol.bin qnx/oncobeam.secpol
   ```

**Congratulations!** You have built, hardened, verified, and fault-tested a genuinely microkernel-isolated, Conformal-AI safety-critical medical system on QNX OS 8.0.
