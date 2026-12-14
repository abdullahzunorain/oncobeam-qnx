# OncoBeam-QNX — Start-to-Finish CLI Guide (Lenovo Laptop · Windows · QNX SDP 8.0)

> **Starting Point Assumption:** You have **just opened VS Code** in `C:\Users\lenovo\Desktop\QNX-hackathon` on your Lenovo laptop and have **not run any command yet**.  
> **Important Rule on Terminals:** Every step below is clearly labeled as either **`[Command Prompt — cmd.exe]`** or **`[PowerShell]`**. Follow the exact terminal type shown—QNX's `qnxsdp-env.bat` requires **Command Prompt (`cmd.exe`)**, while `Invoke-RestMethod` / `Get-ChildItem` use **PowerShell**.

---

## Step 0: Open Two Terminals Inside VS Code
1. Open VS Code in `C:\Users\lenovo\Desktop\QNX-hackathon`.
2. Press **`Ctrl + ~`** (backtick) to open the bottom terminal panel.
3. Click the small **`v` arrow next to `+`** (top-right of the terminal panel) and select **Command Prompt** → this is **Terminal 1 (`cmd.exe`)** (used for QNX builds, `secpolcompile`, `scp`, and launching the app).
4. Click **`+`** again and open **PowerShell** → this is **Terminal 2 (`PowerShell`)** (used for verifying files, running REST API tests, checking QNX shell commands, and pushing to GitHub).

*(Tip: If VS Code's `ms-vscode.makefile-tools` extension shows any warning popups, disable it—`qnx.qnx-vscode` handles all QNX Makefiles.)*

---

## Step 1: Boot the QNX 8.0 VirtualBox VM (`vbox-qnx800-x86_64`)

Run in **Terminal 1 (`Command Prompt — cmd.exe`)** *(must run inside the VM target directory via `pushd`/`popd`)*:
```bat
pushd C:\Users\lenovo\qnxprojects\targets\vbox-qnx800-x86_64 && mkqnximage-wrapper.bat --noprompt --run && popd
```
*(Or in PowerShell: `Push-Location C:\Users\lenovo\qnxprojects\targets\vbox-qnx800-x86_64; .\mkqnximage-wrapper.bat --noprompt --run; Pop-Location`)*
Wait ~15 seconds until the VirtualBox window finishes booting and prints:
```text
---> Starting slogger2
---> Starting Networking
---> Starting sshd
Startup complete
QNX vbox-qnx800-x86_64 8.0.0 ... x86pc x86_64
```

Verify the VM is reachable at **`192.168.56.101`** (still in **Terminal 1 `cmd.exe`**):
```bat
ping -n 2 192.168.56.101
```
You must see `Reply from 192.168.56.101: bytes=32 time=... TTL=64` with `0% loss`.  
*(If ping fails, click inside the VirtualBox window, log in as `root` / password `root`, and type `ifconfig` to confirm the VM IP.)*

---

## Step 2: Load QNX SDP 8.0 & Build Both `x86_64` and `aarch64le` Binaries

Run these exact lines in **Terminal 1 (`Command Prompt — cmd.exe`)**:
```bat
cd /d C:\Users\lenovo\Desktop\QNX-hackathon
call C:\Users\lenovo\qnx800\qnxsdp-env.bat
taskkill /F /IM ntox86_64-gdb.exe 2>nul
taskkill /F /IM gdb.exe 2>nul
make clean
make
```

### What Success Looks Like
- Compiles all 6 C++17 modules (`QNX-hackathon.cpp`, `beam_interlock.cpp`, `core_engine.cpp`, `hmi_server.cpp`, `ml_predictor.cpp`, `patient_sim.cpp`) with **`-std=gnu++17 -D_QNX_SOURCE -O2`** and **0 errors / 0 warnings**.
- Links both QNX 8.0 executables with `-lslog2 -lsocket -lm` and embeds `QNX-hackathon.use` via `usemsg`:
  - `nto\x86_64\o\QNX-hackathon` *(for VirtualBox `vbox-qnx800-x86_64`)*
  - `nto\aarch64\o-le\QNX-hackathon` *(for Raspberry Pi / ARM64)*

### Verify Both Compiled Binaries (In **Terminal 2 `PowerShell`**)
```powershell
Get-ChildItem C:\Users\lenovo\Desktop\QNX-hackathon\nto\x86_64\o\QNX-hackathon, C:\Users\lenovo\Desktop\QNX-hackathon\nto\aarch64\o-le\QNX-hackathon | Select-Object FullName, Length, LastWriteTime
```

### Compile the QNX 8.0 Security Policy (`secpol`) (In **Terminal 1 `cmd.exe`**)
```bat
secpolcompile -o qnx\oncobeam_secpol.bin qnx\oncobeam.secpol
dir qnx\oncobeam_secpol.bin
```
Expected: **0 errors, 0 warnings**, creating `qnx\oncobeam_secpol.bin`.

---

## Step 3: Run Layer 1 Testing — Host Static, JS & 10,000-Tick Math Verification

Run in **Terminal 1 (`cmd.exe`)** or **Terminal 2 (`PowerShell`)**:
```bat
cd /d C:\Users\lenovo\Desktop\QNX-hackathon
python tests\verify_oncobeam.py
```
Expected:
- **`FINAL RESULT: ALL CHECKS PASSED`** (**38 / 38 checks**)
- `OncoBeam-QNX Healthy Tissue Dose = 0.0000 Gy`
- `Empirical Conformal Coverage = 100.0%`

---

## Step 4: Deploy to QNX 8.0 VM & Run Layer 2 Testing (`--role selftest`)

Run in **Terminal 1 (`cmd.exe`)** *(default QNX VM SSH password is `root`; the `-c aes128-ctr` and `hmac-sha2-256` options avoid Windows OpenSSH ↔ VirtualBox MAC corruption)*:

```bat
scp -c aes128-ctr -o MACs=hmac-sha2-256 nto\x86_64\o\QNX-hackathon root@192.168.56.101:/tmp/
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "chmod +x /tmp/QNX-hackathon && /tmp/QNX-hackathon --role selftest"
```

### Expected Output Directly From QNX OS 8.0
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

> **Zero-SSH Fallback (ONLY if `scp`/`ssh` still says `Corrupted MAC on input`):**
> 1. In **VS Code**, press **`Ctrl+F5`** (*Run Without Debugging*). VS Code uploads `QNX-hackathon` to the VM over **QNX `qconn` port `8000`** (zero SSH!) and starts it immediately—skip ahead to **Step 5B** to open `http://192.168.56.101:8080`.
> 2. To run `--role selftest` without SSH, click inside the **VirtualBox QNX console window** (`root` / `root`), find where VS Code uploaded it (`find / -name QNX-hackathon 2>/dev/null`), and run `<path>/QNX-hackathon --role selftest`.
> 3. *(Permanent VirtualBox SSH fix: stop VM → VirtualBox Settings → Network → Adapter 1 → Advanced → switch Adapter Type between `Intel PRO/1000 MT Desktop` and `Paravirtualized Network (virtio-net)` → restart VM.)*

---

## Step 5: Launch the Live 4-Process `OncoBeam-QNX` System & Hospital Console

### 5A — Start the Application (In **Terminal 1 `cmd.exe`**)
First clear any stray leftover process, then start `OncoBeam-QNX`:
```bat
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slay -f QNX-hackathon 2>/dev/null; /tmp/QNX-hackathon"
```
*(Or press **`Ctrl+F5`** in VS Code if using `qconn` instead of SSH.)*

You should see all 4 isolated microkernel processes start cleanly:
```text
==================================================================
 OncoBeam-QNX | Conformal-AI Robotic Radiotherapy Interlock (QNX 8.0)
==================================================================
[beam-interlock] PID=... mounted /dev/linac/beam at 500 Hz (SCHED_FIFO prio 60)
[patient-sim] PID=... streaming 200 Hz respiratory kinematics (SCHED_FIFO prio 35)
[ml-predictor] PID=... connected to /dev/linac/beam (Online RLS + Adaptive Conformal Inference, prio 20)
[hmi-http] Clinical Console listening on http://0.0.0.0:8080 (VM: http://192.168.56.101:8080)
```
Leave **Terminal 1** running while you test! *(Press `Ctrl+C` in Terminal 1 later to shut down safely.)*

### 5B — Open the Live Hospital Radiotherapy Console in Browser
Open **Chrome** or **Edge** on your Lenovo laptop and navigate to:
> **`http://192.168.56.101:8080`**

Test every live clinical & fault-injection scenario in the browser:
1. Wait ~1 second for `WARMUP_CALIBRATING` → **`BEAM ON (SAFE)`** (green Conformal Bubble tracking the blue moving lung tumor; Tumor Dose climbing; Healthy Tissue locked at **`0.0000 Gy`**).
2. Click **`1. Trigger Patient Cough`** → Bubble flashes **RED** → `TRIP_CONFORMAL_MARGIN` cuts beam in microseconds → Healthy Tissue stays **`0.0000 Gy`** while the orange bar shows how much radiation an unprotected AI would have leaked!
3. Click **`2. Inject Adversarial AI Spoof`** → Rogue AI lies about coordinates and confidence (`0.25 mm`) → Vital Plausibility Clamp immediately latches **`TRIP_PLAUSIBILITY_CLAMP`**.
4. Click **`3. Kill AI Process (kill -9)`** → Real `SIGKILL` destroys `ml-predictor` → `TRIP_DEADMAN_WATCHDOG` cuts beam → Watch the `ml-predictor` PID number change to a **brand-new PID** and `ML RESTARTS` increment!
5. Click **`4. Toggle CPU Stress Storm`** → Priority-8 CPU load floods VM cores → Priority-60 QNX Jitter Oscilloscope holds **0 deadline misses**. Click again to stop storm.
6. Click **`Reset Clinical Session`** to reset all counters cleanly before demo recording.

---

## Step 6: Layer 3 Testing — Live CLI Verification & Native QNX 8.0 Proofs

While **Terminal 1** is running `OncoBeam-QNX`, run these commands in **Terminal 2 (`PowerShell`)**:

### 6A — Automated REST API & Fault Tests (From Windows PowerShell)
```powershell
# Inspect live JSON telemetry directly from QNX io-sock HTTP server
Invoke-RestMethod http://192.168.56.101:8080/api/state | Select-Object beam_enabled, interlock_state, tumor_dose_gy, healthy_dose_gy, naive_healthy_dose_gy, conformal_radius_mm, last_jitter_us, deadline_misses, audit_chain_valid

# Trigger Patient Cough, Spoof, SIGKILL, and Reset from CLI
Invoke-RestMethod -Method Post "http://192.168.56.101:8080/api/fault?type=cough"
Start-Sleep -Seconds 2
Invoke-RestMethod -Method Post "http://192.168.56.101:8080/api/fault?type=spoof"
Start-Sleep -Seconds 2
Invoke-RestMethod -Method Post "http://192.168.56.101:8080/api/fault?type=kill_ml"
Start-Sleep -Seconds 2
Invoke-RestMethod -Method Post "http://192.168.56.101:8080/api/fault?type=reset"
```

### 6B — Native QNX 8.0 Microkernel Inspection Commands (In **Terminal 2 `PowerShell`**)
*(If not using SSH, run the inner commands in quotes directly inside the VirtualBox QNX console window after logging in as `root` / `root`!)*
```powershell
# 1. Confirm QNX OS 8.0 kernel
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "uname -a"

# 2. Prove 4 isolated QNX PIDs & exact fixed SCHED_FIFO priorities (60f, 35f, 20f, 10f, 8f)
#    (beam-interlock uses _NTO_CHF_FIXED_PRIORITY so lower-priority clients can never lower 60f!)
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "pidin -p QNX-hackathon -F '%a %b %N %p %H'"

# 3. Read live clinical safety telemetry straight from your custom QNX Resource Manager!
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "ls -l /dev/linac/beam && cat /dev/linac/beam"

# 4. Verify zero-copy POSIX shared memory object
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "ls -l /dev/shmem/oncobeam_shm"

# 5. View structured QNX slog2 clinical safety audit logs
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slog2info -b oncobeam_vital"

# 6. View embedded QNX usemsg help text
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "use /tmp/QNX-hackathon"
```

---

## Step 7: Complete Debugging Playbook (CLI, VS Code GDB & Momentics IDE)

### 7A — Live QNX CLI Debugging Commands (In **Terminal 2 `PowerShell`** or VirtualBox Console)
```powershell
# Stream slog2 safety logs live as you click fault buttons (-w = follow live)
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slog2info -w -b oncobeam_vital"

# Inspect all threads, states (RECEIVE / NANOSLEEP / READY), and priorities
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "pidin -p QNX-hackathon threads"

# Verify port 8080 is actively listening on QNX io-sock
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "sockstat -l | grep 8080"

# Cleanly kill any stuck leftover processes & shared memory
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slay -f QNX-hackathon; rm -f /dev/shmem/oncobeam_shm"
```

### 7B — Step-Through Debugging in VS Code (`qnx-gdb`)
1. In **Terminal 1 (`cmd.exe`)**, load the QNX SDP 8.0 environment and build with debug symbols:
   ```bat
   cd /d C:\Users\lenovo\Desktop\QNX-hackathon
   call C:\Users\lenovo\qnx800\qnxsdp-env.bat
   taskkill /F /IM ntox86_64-gdb.exe 2>nul
   make clean
   make DEBUG=-g OPTIMIZE_TYPE=NONE
   ```
2. Set a breakpoint in `src\core_engine.cpp` or `QNX-hackathon.cpp`.
3. Press **`F5`** in VS Code (note `.vscode\launch.json` has `"stopAtEntry": true`, so GDB pauses at line 1 of `main()`).
   - Step Over: **`F10`** | Step Into: **`F11`** | Continue: **`F5`** | Stop: **`Shift+F5`**.
   - *(Tip: To debug the 10,000-tick AI & Interlock math inside a single process, temporarily add `"args": ["--role", "selftest"]` to `.vscode\launch.json`.)*
4. Always press **`Shift+F5`** (and run `taskkill /F /IM ntox86_64-gdb.exe 2>nul` if needed) before rebuilding with `make clean && make`.

### 7C — Visual Real-Time Profiling in QNX Momentics IDE 8.0.3
1. Open **QNX Momentics IDE 8.0.3** from your Desktop.
2. Go to **Window → Perspective → Open Perspective → QNX System Information**.
3. Add target **`192.168.56.101`** (port `8000`).
4. Click the target while `OncoBeam-QNX` is running to view live **Process Information** (4 PIDs, priorities 60/35/20/10), **Memory Information** (`/dev/shmem/oncobeam_shm`), or capture a **System Profiler `.kev` Kernel Trace** during a CPU Stress Storm.

---

## Step 8: Troubleshooting Table (Exact 1-Line Fixes)

| Error / Symptom | Root Cause | Exact 1-Line Fix |
| :--- | :--- | :--- |
| `call : The term 'call' is not recognized` | Ran `.bat` command in PowerShell instead of `cmd.exe` | Switch terminal to **Command Prompt (`cmd.exe`)** before running `call C:\Users\lenovo\qnx800\qnxsdp-env.bat`. |
| `'#' is not recognized as an internal or external command` | Pasted PowerShell `#` comment into `cmd.exe` | Only copy the actual command lines (no `#` prefix) into `cmd.exe`. |
| `rm: cannot remove '.../nto/x86_64/o/QNX-hackathon': Device or resource busy` | Orphaned `ntox86_64-gdb.exe` holding binary lock | Run `taskkill /F /IM ntox86_64-gdb.exe 2>nul` then `del /F nto\x86_64\o\QNX-hackathon` then `make`. |
| `Corrupted MAC on input` on `scp` / `ssh` | Windows OpenSSH ↔ VirtualBox QNX cipher/MAC mismatch | Add `-c aes128-ctr -o MACs=hmac-sha2-256` (`scp`) or `-c aes128-ctr -m hmac-sha2-256` (`ssh`), OR use VS Code **`Ctrl+F5`** (`qconn` port 8000, zero SSH!). |
| `bind(:8080) failed: Address already in use` | Old instance still running on VM | Run `slay -f QNX-hackathon` on VM (or start with `/tmp/QNX-hackathon --port 8081`). |
| `resmgr_attach(/dev/linac/beam) failed` | Previous instance still mounted `/dev/linac/beam` | Run `slay -f QNX-hackathon` on VM as `root` and restart. |
| `ssh` prints `REMOTE HOST IDENTIFICATION HAS CHANGED` | VM rebuilt with new SSH host key | Run `ssh-keygen -R 192.168.56.101` in PowerShell. |
| Browser cannot open `http://192.168.56.101:8080` | App paused at `main()` in GDB (`F5`) or VM IP changed | Press **`F5` (Continue)** in VS Code, or verify `ping 192.168.56.101` and `sockstat -l \| grep 8080` on VM. |
| Stop VM cleanly from CLI | Need fresh VM reboot | Run `pushd C:\Users\lenovo\qnxprojects\targets\vbox-qnx800-x86_64 && mkqnximage-wrapper.bat --noprompt --stop && popd` in `cmd.exe`. |

---

## Step 9: Push to Public GitHub Repo (In **Terminal 2 `PowerShell`**)

1. On GitHub, create a **new Public repository** named `oncobeam-qnx` (**do NOT check** "Add a README" or "Add a license"—we already committed `README.md` and `LICENSE`).
2. Run in **Terminal 2 (`PowerShell`)**:
   ```powershell
   cd C:\Users\lenovo\Desktop\QNX-hackathon
   git status
   git remote add origin https://github.com/abdullahzunorain/oncobeam-qnx.git
   git push -u origin main
   ```
3. Open `https://github.com/abdullahzunorain/oncobeam-qnx` in an **incognito browser** and verify:
   - Repo is **Public**.
   - **About** sidebar displays **`MIT license`**.
   - Codelab opens cleanly at `https://github.com/abdullahzunorain/oncobeam-qnx/blob/main/codelab/index.md`.

---

## Step 10: 3-Minute YouTube Demo Script & Devpost Submission

- **Screen Layout:** Left 60% = Chrome at `http://192.168.56.101:8080` | Right 40% = Terminal showing QNX 8.0 commands (`14–16pt` font). **No copyrighted music!**
- **Timestamps (Target **2:45** — strictly `< 3:00`):**
  - **0:00–0:25:** State the clinical lung radiotherapy problem (breathing tumor near heart + unsafe standard AI) & introduce `OncoBeam-QNX` on QNX OS 8.0.
  - **0:25–0:55:** Run `uname -a`, `pidin -p QNX-hackathon -F '%a %b %N %p %H'`, and `cat /dev/linac/beam` in Terminal to prove 4 isolated QNX 8.0 processes & custom Resource Manager.
  - **0:55–1:30:** Click **`Reset Clinical Session`** → wait 2s for green `BEAM ON` (`Healthy: 0.0000 Gy`) → click **`1. Trigger Patient Cough`** → Conformal Bubble flashes RED → microsecond beam cutoff → **`0.0000 Gy` healthy harm** vs. orange Naive AI harm prevented!
  - **1:30–2:15:** Click **`2. Inject Adversarial AI Spoof`** → **`3. Kill AI Process (kill -9)`** (show `ml-predictor` PID change + `ML RESTARTS: 1`) → **`4. Toggle CPU Stress Storm`** (0 vital deadline misses!).
  - **2:15–2:45:** Show `slog2info -b oncobeam_vital` + `--role selftest` (`ALL CHECKS PASSED`), mention `qnx/oncobeam.secpol`, dual `x86_64`/`aarch64le` `QnxRecMake` build, MIT GitHub repo & Codelab.

### Devpost Submission Fields (Before **Dec 16, 2026 @ 12:00 AM GMT+5**)
- **Category:** `Robotics & Medical`
- **Public Repo URL:** `https://github.com/abdullahzunorain/oncobeam-qnx`
- **Public YouTube Demo URL:** `< 3 min` public video showing live execution on `vbox-qnx800-x86_64`
- **Best Codelab / Tutorial Bonus URL ($3,500):** `https://github.com/abdullahzunorain/oncobeam-qnx/blob/main/codelab/index.md`
- **Description:** Copy from [README.md](../README.md) (including *Evidence of QNX 8.0 Use* and *Build & Run Instructions* specifying QNX SDP 8.0, `VirtualBox x86_64`, and `QnxRecMake`/`q++`).
