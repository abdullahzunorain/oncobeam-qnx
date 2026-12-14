# OncoBeam-QNX — Complete End-to-End Build, Run, Test, Debug & Submission Guide

> **Project:** `OncoBeam-QNX` — Conformal-AI Robotic Radiotherapy Beam-Gating Interlock on QNX OS 8.0  
> **Host Machine:** Windows 64-bit (`C:\Users\lenovo\Desktop\QNX-hackathon`)  
> **Toolchain:** QNX SDP 8.0 (`C:\Users\lenovo\qnx800`) · `QnxRecMake` (`q++`) · VS Code QNX Toolkit (`qnx.qnx-vscode`) · QNX Momentics IDE 8.0.3  
> **Target VM:** Oracle VirtualBox `vbox-qnx800-x86_64` (`192.168.56.101:8000`)  
> **Hackathon Deadline:** December 16, 2026 @ 12:00 AM GMT+5 (Dec 15 @ 2:00 PM ET)

---

## Table of Contents
1. [Pre-Flight Environment Verification](#1-pre-flight-environment-verification)
2. [Building the Project (`x86_64` + `aarch64le`)](#2-building-the-project-x86_64--aarch64le)
3. [Running All 3 Testing Layers](#3-running-all-3-testing-layers)
4. [Running the Live 4-Process System & Hospital Console](#4-running-the-live-4-process-system--hospital-console)
5. [Verifying Native QNX 8.0 Microkernel Internals](#5-verifying-native-qnx-80-microkernel-internals)
6. [Complete Debugging Guide (VS Code GDB, Momentics IDE & QNX CLI)](#6-complete-debugging-guide-vs-code-gdb-momentics-ide--qnx-cli)
7. [Troubleshooting Handbook (Common Issues & 1-Line Fixes)](#7-troubleshooting-handbook-common-issues--1-line-fixes)
8. [Git Commit & GitHub Open-Source Push Guide](#8-git-commit--github-open-source-push-guide)
9. [3-Minute YouTube Demo Recording Script](#9-3-minute-youtube-demo-recording-script)
10. [Devpost Submission Checklist (Zero Disqualification)](#10-devpost-submission-checklist-zero-disqualification)

---

## 1. Pre-Flight Environment Verification

Run these checks on your **Lenovo laptop** before building or recording:

### 1.1 Boot & Verify `vbox-qnx800-x86_64`
1. Open **VS Code** on `C:\Users\lenovo\Desktop\QNX-hackathon`.
2. Click the **QNX** icon in the left Activity Bar → expand **QNX TARGETS**.
3. If **`vbox-qnx800-x86_64`** is offline, click the **▶ (Run VM)** icon next to it and wait ~15 seconds until the VirtualBox window prints:
   ```text
   ---> Starting slogger2
   ---> Starting Networking
   ---> Starting sshd
   Startup complete
   QNX vbox-qnx800-x86_64 8.0.0 ... x86pc x86_64
   ```
4. Confirm network connectivity from PowerShell on Windows:
   ```powershell
   ping -n 2 192.168.56.101
   ```
   *(If `192.168.56.101` doesn't reply, click inside the VirtualBox console window, log in as `root` / password `root`, and type `ifconfig` to confirm the `wm0`/`em0` IP address in the `192.168.56.x` range.)*

### 1.2 Prevent VS Code Makefile Conflicts (Important Tip)
- If VS Code's `ms-vscode.makefile-tools` extension pops up or tries to configure your Makefiles, **disable `ms-vscode.makefile-tools`** for this workspace—**QNX Toolkit (`qnx.qnx-vscode`)** owns all `QnxRecMake` builds.

---

## 2. Building the Project (`x86_64` + `aarch64le`)

The project uses native QNX **`QnxRecMake`** (`Makefile` → `nto/Makefile` → `common.mk`) and automatically cross-compiles **two ELF binaries** simultaneously:
- `nto\x86_64\o\QNX-hackathon` → VirtualBox / QEMU x86_64 target
- `nto\aarch64\o-le\QNX-hackathon` → Raspberry Pi 4/5 ARM64 target

### Option A — Build Inside VS Code (Recommended)
1. Press **`Ctrl+Shift+B`** (or **Terminal → Run Build Task...**).
2. Choose one of the pre-configured tasks in `.vscode/tasks.json`:
   - **`QNX: build`** (`make`) — **Optimized Release build (`-O2`) — best for final demo & latency benchmarks!**
   - **`QNX: build debug`** (`make DEBUG=-g OPTIMIZE_TYPE=NONE`) — Debug symbols enabled for VS Code `qnx-gdb` step-through debugging.
   - **`QNX: clean`** (`make clean`) — Removes all `.o`, `.dep`, and compiled binaries to force a fresh rebuild.

### Option B — Build From **Command Prompt (`cmd.exe`)** *(Not PowerShell!)*
> **Important:** `call qnxsdp-env.bat` only works in **Command Prompt (`cmd.exe`)**. In VS Code, click the `+` dropdown in the terminal panel and select **Command Prompt**.

```bat
cd C:\Users\lenovo\Desktop\QNX-hackathon
call C:\Users\lenovo\qnx800\qnxsdp-env.bat
make clean
make
```
*(If `make clean` says `cannot remove '.../nto/x86_64/o/QNX-hackathon': Device or resource busy`, stop any active VS Code debug session with `Shift+F5` first, then run `make`.)*

### Verify Build Outputs (In PowerShell)
```powershell
Get-ChildItem C:\Users\lenovo\Desktop\QNX-hackathon\nto\x86_64\o\QNX-hackathon, C:\Users\lenovo\Desktop\QNX-hackathon\nto\aarch64\o-le\QNX-hackathon | Select-Object FullName, Length, LastWriteTime
```
Both binaries should appear with recent timestamps (`~115–400 KB` release, `~850 KB` debug).

### Optional: Compile the QNX 8.0 Security Policy (`secpol` — In **Command Prompt `cmd.exe`**)
```bat
call C:\Users\lenovo\qnx800\qnxsdp-env.bat
secpolcompile -o qnx\oncobeam_secpol.bin qnx\oncobeam.secpol
```
*(Note: QNX 8.0 `secpolcompile` takes the `.secpol` input as a positional argument—do not use `-i`.)*

---

## 3. Running All 3 Testing Layers

### Layer 1 — Host Static, JavaScript & 10,000-Tick Mathematical Suite
Run from PowerShell on Windows (validates all 10 C++/header files, `common.mk`, `secpol`, Hospital Console JS syntax via `node --check`, and a 10,000-tick math twin):
```powershell
cd C:\Users\lenovo\Desktop\QNX-hackathon
python tests\verify_oncobeam.py
```
**Expected result:**
- `FINAL RESULT: ALL CHECKS PASSED` (**38 / 38 checks**)
- `OncoBeam-QNX Healthy Tissue Dose = 0.0000 Gy`
- `Counterfactual Naive AI Harm Prevented = 0.0979 Gy`
- `Empirical Conformal Coverage = 100.0%`

### Layer 2 — On-Target QNX 8.0 Automated IEC 62304 Self-Test (`--role selftest`)
Upload the compiled x86_64 binary to `vbox-qnx800-x86_64` and run the built-in 10,000-tick C++17 verification suite **natively on QNX OS 8.0** *(run in **PowerShell**; default SSH password is `root`; the `-c aes128-ctr` and `hmac-sha2-256` flags prevent the Windows OpenSSH ↔ VirtualBox `Corrupted MAC on input` error)*:
```powershell
scp -c aes128-ctr -o MACs=hmac-sha2-256 C:\Users\lenovo\Desktop\QNX-hackathon\nto\x86_64\o\QNX-hackathon root@192.168.56.101:/tmp/
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "chmod +x /tmp/QNX-hackathon && /tmp/QNX-hackathon --role selftest"
```
> **Zero-SSH Alternative (If SSH still rejects packets):** Simply launch once via VS Code **`Ctrl+F5`** (which uploads `QNX-hackathon` over `qconn` port `8000` into `/tmp/QNX-hackathon` or `/root/QNX-hackathon`), stop it (`Shift+F5`), then click inside the **VirtualBox QNX console window** (`root` / `root`) and run `./QNX-hackathon --role selftest`!
**Expected output on QNX 8.0:**
```text
==================================================================
 OncoBeam-QNX IEC 62304 Deterministic Self-Test Suite (10,000 Ticks)
==================================================================
  [PASS] Smooth breathing converges & enables therapeutic BEAM_ON
  [PASS] Patient cough expands Conformal Bubble & trips CONFORMAL_MARGIN
  [PASS] Adversarial AI coordinate jump trips PLAUSIBILITY_CLAMP
  [PASS] Silenced/killed ML process trips 25ms DEADMAN_WATCHDOG
  [PASS] Prescribed 2.00 Gy ceiling hard-latches DOSE_COMPLETE
  [PASS] Healthy tissue over-exposure kept strictly near 0.000 Gy
  [PASS] Counterfactual proves Naive AI would injure healthy organ
  [PASS] Tamper-evident FNV-1a clinical audit chain verified
------------------------------------------------------------------
 Metrics: Conformal Coverage=...% | OncoBeam Healthy=0.0000 Gy | ...
 Result : ALL CHECKS PASSED (0 failures)
==================================================================
```

### Layer 3 — Live End-to-End Integration & Fault-Injection Testing
Run the live 4-process system (Step 4 below) and verify every API & fault scenario:
```powershell
# Verify JSON API directly from Windows PowerShell while OncoBeam-QNX is running:
Invoke-RestMethod http://192.168.56.101:8080/api/state | ConvertTo-Json -Depth 3

# Trigger faults programmatically via REST API (optional automation test):
Invoke-RestMethod -Method Post "http://192.168.56.101:8080/api/fault?type=cough"
Start-Sleep -Seconds 2
Invoke-RestMethod -Method Post "http://192.168.56.101:8080/api/fault?type=spoof"
Start-Sleep -Seconds 2
Invoke-RestMethod -Method Post "http://192.168.56.101:8080/api/fault?type=kill_ml"
Start-Sleep -Seconds 2
Invoke-RestMethod -Method Post "http://192.168.56.101:8080/api/fault?type=reset"
```

---

## 4. Running the Live 4-Process System & Hospital Console

### Start the System (Choose Either Method)

#### Method 1 — Directly Inside VS Code (Zero-SSH, Uses QNX `qconn` Port 8000 — Easiest!)
1. Press **`Ctrl+F5`** (*Run → Run Without Debugging*).
2. If you press **`F5`** instead, VS Code pauses at `main()` (because `.vscode/launch.json` has `"stopAtEntry": true`)—simply press **`F5` (Continue)** once.

#### Method 2 — Via PowerShell SSH (Cleanest for Split-Screen Video Recording)
```powershell
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "/tmp/QNX-hackathon"
```
*(Need a different HTTP port? Run `/tmp/QNX-hackathon --port 9090`.)*

### Expected Startup Banner
```text
==================================================================
 OncoBeam-QNX | Conformal-AI Robotic Radiotherapy Interlock (QNX 8.0)
==================================================================
[beam-interlock] PID=... mounted /dev/linac/beam at 500 Hz (SCHED_FIFO prio 60)
[patient-sim] PID=... streaming 200 Hz respiratory kinematics (SCHED_FIFO prio 35)
[ml-predictor] PID=... connected to /dev/linac/beam (Online RLS + Adaptive Conformal Inference, prio 20)
[hmi-http] Clinical Console listening on http://0.0.0.0:8080 (VM: http://192.168.56.101:8080)
```

### Open the Live Clinical Console
Open **Chrome** or **Edge** on Windows and go to:
> **`http://192.168.56.101:8080`**

### Interactive Fault Verification Checklist
| Button to Click | Expected Behavior in Browser |
| :--- | :--- |
| *(Initial 1 sec)* | `WARMUP_CALIBRATING` → **`BEAM ON (SAFE)`**; green Conformal Safety Bubble tracks the moving blue lung tumor; Tumor Dose climbs toward `2.000 Gy`; Healthy Tissue Dose stays **`0.0000 Gy`**. |
| **`1. Trigger Patient Cough`** | Tumor jolts 18 mm → Conformal Bubble immediately expands **RED** → top badge flashes `INTERLOCK: TRIP_CONFORMAL_MARGIN` → Healthy Tissue stays **`0.0000 Gy`** while orange **Harm Prevented** bar rises! After ~2.5s cough settles, beam resumes automatically. |
| **`2. Inject Adversarial AI Spoof`** | Rogue AI sends fake `(44.5, -39.5)` with fake `0.25 mm` confidence → Vital Plausibility Clamp immediately triggers **`TRIP_PLAUSIBILITY_CLAMP`**! |
| **`3. Kill AI Process (kill -9)`** | Real `SIGKILL` destroys `ml-predictor` → `TRIP_DEADMAN_WATCHDOG` cuts beam → status briefly shows `RECOVERING` → Supervisor respawns a **brand-new `ml-predictor` PID** in `<50 ms` and `ML RESTARTS` increments! |
| **`4. Toggle CPU Stress Storm`** | Supervisor status changes to `CPU STORM` (2 background threads at Prio 8) → 500 Hz QNX Jitter Oscilloscope (Prio 60) keeps **0 deadline misses**! Click again to turn off. |
| **`5. Baseline Drift Shift`** | Tumor baseline shifts 6.8 mm; Online RLS + ACI smoothly adapts and re-enables safe tracking. |
| **`Reset Clinical Session`** | Resets Tumor Dose, Healthy Dose, trips, and jitter stats back to clean `0.000` values. |

### Stopping Cleanly
Press **`Ctrl+C`** in the terminal running `/tmp/QNX-hackathon`. The supervisor cleanly terminates all 3 child processes, latches `/dev/linac/beam` OFF, unmounts it, and unlinks `/oncobeam_shm`.

---

## 5. Verifying Native QNX 8.0 Microkernel Internals

While `OncoBeam-QNX` is running, open either a **second PowerShell window** (using the SSH cipher/MAC flags below) **OR** click directly inside the **VirtualBox QNX console window** (`root` / `root`) and run the inner commands directly:

```powershell
# 1. Show QNX OS 8.0 kernel info
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "uname -a"

# 2. Prove 4 separate QNX PIDs & exact SCHED_FIFO priorities (60, 35, 20, 10)
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "pidin -p QNX-hackathon -F '%a %b %N %p %H'"

# 3. Verify custom QNX Resource Manager exists in /dev pathspace & read live JSON via POSIX cat!
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "ls -l /dev/linac/beam && cat /dev/linac/beam"

# 4. Verify zero-copy POSIX shared memory object in /dev/shmem
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "ls -l /dev/shmem/oncobeam_shm"

# 5. View hardware-timestamped QNX slog2 structured clinical safety logs
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slog2info -b oncobeam_vital"

# 6. View embedded QNX usemsg help text (from QNX-hackathon.use)
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "use /tmp/QNX-hackathon"

# 7. (Optional Live Chaos From CLI) Manually kill ml-predictor PID from shell!
# Look up the Prio-20 PID from pidin above, then run:
# ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "kill -9 <ML_PID>"
# Re-run pidin 1 second later to watch the brand-new respawned PID!
```

*(Running directly inside the **VirtualBox QNX console window**? Just type `uname -a`, `pidin -p QNX-hackathon -F "%a %b %N %p %H"`, `cat /dev/linac/beam`, `slog2info -b oncobeam_vital` directly with zero SSH needed!)*

---

## 6. Complete Debugging Guide (VS Code GDB, Momentics IDE & QNX CLI)

### 6.1 Debugging Step-by-Step in VS Code (`qnx-gdb`)
Because `OncoBeam-QNX` spawns 4 separate processes, GDB attaches to whichever process you start:
1. Build with debug symbols: **`Ctrl+Shift+B` → `QNX: build debug`**.
2. **To debug the core Conformal AI / Vital Interlock math cleanly in ONE process:**
   - Temporarily add `"args": ["--role", "selftest"]` inside `.vscode/launch.json` (or run `gdb` on target with `--role selftest`).
   - Set a breakpoint inside `src/core_engine.cpp` (e.g., `ConformalTumorPredictor::update_and_predict` or `VitalInterlockEngine::evaluate_tick`).
   - Press **`F5`** → step through with **`F10`** (Step Over) / **`F11`** (Step Into) and inspect live `wx_`, `conformal_radius_mm`, and `margin_used` variables!
3. **To debug the full 4-process live stack:**
   - Set `"args": []` (default) in `.vscode/launch.json`, set breakpoints in `src/hmi_server.cpp`, and press **`F5`**.
   - *(Tip: To skip stopping at line 1 of `main()` every time, change `"stopAtEntry": true` to `"stopAtEntry": false` in `.vscode/launch.json`.)*

### 6.2 Live Profiling & Kernel Tracing in QNX Momentics IDE 8.0.3
You have **QNX Momentics IDE 8.0.3** installed on your Desktop—this gives you awesome visual QNX system profiling for debugging (and bonus screenshots for your demo!):
1. Launch **QNX Momentics IDE 8.0.3**.
2. Open the **QNX System Information** perspective (**Window → Perspective → Open Perspective → QNX System Information**).
3. Add Target **`192.168.56.101`** (port `8000`).
4. While `OncoBeam-QNX` is running, click **`192.168.56.101`** to inspect:
   - **Process Information:** All 4 `QNX-hackathon` PIDs, thread states (`RECEIVE`, `NANOSLEEP`, `READY`), and real-time priorities (`60`, `35`, `20`, `10`).
   - **Memory Information:** Exact virtual & physical memory footprint of `/dev/shmem/oncobeam_shm` and each isolated process.
   - **System Profiler (Kernel Trace `.kev`):** Capture a 3-second kernel trace while toggling **CPU Stress Storm** to visually prove Priority-60 `beam-interlock` preempts Priority-8 storm threads in microseconds!

### 6.3 Live CLI Debugging Commands on `vbox-qnx800-x86_64`
```sh
# Watch slog2 clinical audit logs streaming live in real time (-w = wait/follow)
slog2info -w -b oncobeam_vital

# Watch all 3 OncoBeam slog2 buffers (vital, sim, ml, supervisor)
slog2info -w

# Inspect every thread & priority inside all QNX-hackathon processes
pidin -p QNX-hackathon threads

# Check if TCP port 8080 is actively listening on QNX io-sock
sockstat -l | grep 8080

# Force-kill any stuck leftover processes and clean up shared memory
slay -f QNX-hackathon
rm -f /dev/shmem/oncobeam_shm
```

---

## 7. Troubleshooting Handbook (Common Issues & 1-Line Fixes)

| # | Symptom / Error | Cause | Exact Fix |
| :-: | :--- | :--- | :--- |
| **1** | Browser cannot open `http://192.168.56.101:8080` | VM IP changed, app isn't running, or Windows Firewall blocks port 8080 | Run `ifconfig` inside VirtualBox to confirm VM IP; check `sockstat -l \| grep 8080` on VM; test `Invoke-RestMethod http://192.168.56.101:8080/api/state` in PowerShell. |
| **2** | `[hmi-http] bind(:8080) failed: Address already in use` | A previous `QNX-hackathon` instance is still running on the VM | Run `ssh root@192.168.56.101 "slay -f QNX-hackathon"` (or launch with `--port 8081`). |
| **3** | `[beam-interlock] resmgr_attach(/dev/linac/beam) failed` | Previous instance still mounted `/dev/linac/beam` or not running as `root` | Run `ssh root@192.168.56.101 "slay -f QNX-hackathon"` and restart as `root`. |
| **4** | `ssh` prints `WARNING: REMOTE HOST IDENTIFICATION HAS CHANGED` | Rebuilt QNX VM generated a new SSH host key | Run `ssh-keygen -R 192.168.56.101` in PowerShell, then retry `ssh`. |
| **5** | `F5` in VS Code starts but browser never connects | `.vscode/launch.json` has `"stopAtEntry": true` so execution is paused at line 1 | Press **`F5` (Continue)** once in VS Code, or use **`Ctrl+F5`** (*Run Without Debugging*). |
| **6** | `make` prints `Nothing to be done for 'first'` | Binaries are already up-to-date | Run **`QNX: clean`** (`make clean`) first, then **`QNX: build`** (`make`). |
| **7** | VS Code shows red squiggles on QNX headers (`<sys/resmgr.h>`) | `ms-vscode.makefile-tools` conflict or `QNX_HOST`/`QNX_TARGET` not active in VS Code | Disable `ms-vscode.makefile-tools` and verify QNX SDP 8.0 path (`C:\Users\lenovo\qnx800`) is set in VS Code QNX Toolkit settings. |
| **8** | `ml-predictor` stays `RECOVERING` forever | Binary wasn't given execute permission (`chmod +x`) or `/proc/self/exefile` wasn't executable | Run `chmod +x /tmp/QNX-hackathon` and launch via full path `/tmp/QNX-hackathon`. |
| **9** | `git` says `detected dubious ownership` on `Z:\` | `Z:\` is a network share from another PC | Run Git directly on your Lenovo laptop (`cd C:\Users\lenovo\Desktop\QNX-hackathon`) where it is a local folder! |
| **10** | Browser shows old dose/trips before recording video | Previous test session still active | Click **`Reset Clinical Session`** on the Console UI right before hitting Record! |
| **11** | `scp` / `ssh` fails with `Corrupted MAC on input` | Windows OpenSSH cipher/MAC mismatch with VirtualBox QNX `sshd` | Add `-c aes128-ctr -o MACs=hmac-sha2-256` to `scp` and `-c aes128-ctr -m hmac-sha2-256` to `ssh` (or use VS Code `Ctrl+F5` over `qconn` + VirtualBox console directly—zero SSH!). |
| **12** | `rm: cannot remove '.../QNX-hackathon': Device or resource busy` | Active VS Code `qnx-gdb` debug session still holding the binary file open | Press **`Shift+F5`** (Stop Debugging) in VS Code, then re-run `make`. |
| **13** | `call : The term 'call' is not recognized` | Running `.bat` commands in PowerShell instead of Command Prompt | Switch terminal to **Command Prompt (`cmd.exe`)** before running `call C:\Users\lenovo\qnx800\qnxsdp-env.bat`, or simply use VS Code **`Ctrl+Shift+B`**! |

---

## 8. Git Commit & GitHub Open-Source Push Guide

Run on your **Lenovo laptop** in PowerShell:

```powershell
cd C:\Users\lenovo\Desktop\QNX-hackathon

# 1. Verify clean repo status
git status
git log --oneline -n 5

# 2. If you made any new edits, commit them cleanly
# git add -A
# git commit -m "Add complete run/test/debug guide"

# 3. Create a NEW PUBLIC repository on GitHub (e.g., https://github.com/abdullahzunorain/oncobeam-qnx)
#    IMPORTANT: Leave "Add a README" and "Add a license" UNCHECKED (we already have README.md + LICENSE!)

# 4. Link remote and push
git remote add origin https://github.com/abdullahzunorain/oncobeam-qnx.git
git push -u origin main
```

**Post-Push Verification (Required by Official Rules):**
1. Open your GitHub repo in a private/incognito window to confirm it is **Public**.
2. Check the **About** section on the right side of GitHub: confirm **`MIT license`** is visibly detected.
3. Verify [codelab/index.md](https://github.com/abdullahzunorain/oncobeam-qnx/blob/main/codelab/index.md) renders cleanly—copy that URL for the Devpost **Best Codelab / Tutorial ($3,500)** field!

---

## 9. 3-Minute YouTube Demo Recording Script (Target: **2:45**)

- **Screen Layout:** Split screen — **Left 60%:** Chrome at `http://192.168.56.101:8080` | **Right 40%:** PowerShell connected to `vbox-qnx800-x86_64` (large readable font `14–16pt`).
- **Audio/Music Rule:** Clear English narration only — **NO background copyrighted music or third-party trademarks**.

| Timestamp | Visual on Screen | What to Say / Click |
| :---: | :--- | :--- |
| **0:00–0:25** | Console running smoothly (`BEAM ON`) | *"During robotic lung cancer radiotherapy, tumors move up to 3 cm as the patient breathes—right next to the heart. AI predicts tumor motion 120 ms ahead, but if the patient coughs or the AI crashes, standard systems risk irradiating healthy organs. Meet **OncoBeam-QNX**—a Conformal-AI beam-gating interlock running natively on **QNX OS 8.0**."* |
| **0:25–0:55** | Right terminal: run `uname -a`, `pidin -p QNX-hackathon -F '%a %b %N %p %H'`, `cat /dev/linac/beam` | *"Here we are running live on QNX 8.0 x86_64. `pidin` shows 4 isolated microkernel processes at strict `SCHED_FIFO` priorities: Priority 60 Vital Interlock mounting our custom `/dev/linac/beam` Resource Manager, Priority 35 respiratory simulator, Priority 20 Conformal AI, and Priority 10 Console Supervisor. Typing `cat /dev/linac/beam` reads live safety JSON straight from the resource manager."* |
| **0:55–1:30** | Left console: click **Reset**, wait 2s for `BEAM ON`, then click **`1. Trigger Patient Cough`** | *"During calm breathing, our zero-allocation Online RLS + Adaptive Conformal Inference computes a 99% Safety Bubble—tiny and green—delivering tumor dose while healthy tissue stays at **0.0000 Gy**. Now watch when the patient suddenly coughs: the Safety Bubble instantly expands RED, QNX snaps the beam OFF in microseconds, healthy tissue stays **0.0000 Gy**, while the orange bar proves an unprotected AI would have harmed healthy organs."* |
| **1:30–2:15** | Click **`2. Inject Adversarial AI Spoof`**, **`3. Kill AI Process (kill -9)`**, and **`4. Toggle CPU Stress Storm`** | *"Next, we inject an adversarial AI spoof lying about its position AND its confidence—QNX's Vital Plausibility Clamp immediately blocks it. Now we literally send `kill -9` to murder the AI process: QNX's 25 ms Dead-Man Watchdog cuts the beam, and watch the PID table—our supervisor spawns a brand-new AI PID automatically with zero crash to the vital loop. Even under a CPU stress storm, our Priority-60 `ClockCycles` oscilloscope keeps **0 missed deadlines**."* |
| **2:15–2:45** | Right terminal: run `slog2info -b oncobeam_vital` + show `--role selftest` (`ALL CHECKS PASSED`) | *"Every safety event is logged to QNX `slog2` with a tamper-evident hash chain, verified by our 10,000-tick on-target self-test and least-privilege `secpol` policy. Built with `QnxRecMake` for both `x86_64` and `aarch64le`, open-source MIT licensed, with a complete step-by-step QNX 8.0 Codelab in our repo. Thank you!"* |

Upload to YouTube as **Public** (or check it plays in incognito without login) and double-check total duration is **under 3:00**!

---

## 10. Devpost Submission Checklist (Zero Disqualification)

Verify every single item before **December 16, 2026 @ 12:00 AM GMT+5** *(aim to save your draft 3 hours early!)*:

- [ ] **Category Selected:** `Robotics & Medical`
- [ ] **Public GitHub URL:** Opens cleanly in an incognito browser, shows **`MIT license`** in the GitHub **About** sidebar.
- [ ] **Public YouTube Video URL:** Under **3 minutes**, shows live execution on QNX 8.0 (`vbox-qnx800-x86_64`), no copyrighted music.
- [ ] **Best Codelab / Tutorial Bonus Field ($3,500):** Link directly to `https://github.com/abdullahzunorain/<repo>/blob/main/codelab/index.md`.
- [ ] **Build & Run Instructions Included:** Clearly specifies **QNX SDP 8.0**, target **`VirtualBox x86_64` (`vbox-qnx800-x86_64`) & `aarch64le`**, and toolchain **`QnxRecMake` (`q++`)**.
- [ ] **Evidence of QNX Use Section Included:** Lists `src/beam_interlock.cpp` (`resmgr_attach("/dev/linac/beam")`, `pulse_attach`, `SIGEV_PULSE_INIT`, `io_devctl_handler`), `src/qnx_runtime.hpp` (`ClockCycles`, `SYSPAGE_ENTRY`, `slog2_register`, `sched_setscheduler`), `qnx/oncobeam.secpol`, and `common.mk`.
- [ ] **Automated Verification Passed:** Both `python tests\verify_oncobeam.py` (38/38) and `/tmp/QNX-hackathon --role selftest` (8/8) pass cleanly.
