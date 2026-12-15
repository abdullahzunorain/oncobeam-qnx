# OncoBeam-QNX — Complete Start-to-Finish Guide (Lenovo Laptop · Windows · QNX SDP 8.0)

> **Starting point:** You have **just opened VS Code** in `C:\Users\lenovo\Desktop\QNX-hackathon` on your Lenovo laptop and have **not run any command yet**.
> **Terminal rule:** Every command block is labelled **`[cmd.exe]`** (Command Prompt) or **`[PowerShell]`**. QNX's `qnxsdp-env.bat` only works in **Command Prompt (`cmd.exe`)**. `Invoke-RestMethod` and `Get-ChildItem` are **PowerShell** commands. The `ssh` / `scp` commands work in both.
> **Passwords:** The QNX VM login is `root` with password `root`. When `ssh`/`scp` asks `(root@192.168.56.101) Password:`, type `root` and press Enter (nothing appears while you type — that is normal).

---

## What You Need (Already Installed on Your Lenovo)
| Item | Location / Check |
| :--- | :--- |
| QNX SDP 8.0 (licensed) | `C:\Users\lenovo\qnx800` |
| QNX VirtualBox VM `vbox-qnx800-x86_64` | `C:\Users\lenovo\qnxprojects\targets\vbox-qnx800-x86_64` → IP `192.168.56.101` |
| Oracle VirtualBox 7.2 | `C:\Program Files\Oracle\VirtualBox` |
| VS Code + QNX Toolkit (`qnx.qnx-vscode`) | VS Code Extensions panel |
| Python 3 + Node.js (for the host test suite) | `python --version` and `node --version` |
| Git + Windows OpenSSH (`ssh`, `scp`) | `git --version` and `ssh -V` |

---

## Quick Start (Once Everything Is Set Up)
If you have done the full guide before, these lines take you from zero to the running console:

**`[cmd.exe]`**
```bat
pushd C:\Users\lenovo\qnxprojects\targets\vbox-qnx800-x86_64 && mkqnximage-wrapper.bat --noprompt --run && popd
cd /d C:\Users\lenovo\Desktop\QNX-hackathon
call C:\Users\lenovo\qnx800\qnxsdp-env.bat
make clean && make
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slay -f QNX-hackathon 2>/dev/null; rm -f /tmp/QNX-hackathon; echo ready"
scp -c aes128-ctr -o MACs=hmac-sha2-256 nto\x86_64\o\QNX-hackathon root@192.168.56.101:/tmp/
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "chmod +x /tmp/QNX-hackathon && /tmp/QNX-hackathon"
```
Then open **`http://192.168.56.101:8080`** in Chrome or Edge.

---

## Step 0: Open Two Terminals Inside VS Code
1. Open VS Code in `C:\Users\lenovo\Desktop\QNX-hackathon`.
2. Press **`` Ctrl + ` ``** (backtick) to open the terminal panel.
3. Click the small **`v` arrow next to `+`** (top-right of the terminal panel) and choose **Command Prompt** → this is **Terminal 1 (`cmd.exe`)**: builds, `secpolcompile`, copying to the VM, and running the app.
4. Click the **`v`** arrow again and choose **PowerShell** → this is **Terminal 2 (`PowerShell`)**: verification, REST API tests, QNX inspection commands, stopping the app, and GitHub.

*(Tip: if the `ms-vscode.makefile-tools` extension shows warning pop-ups, disable it — the QNX Toolkit handles the QNX makefiles.)*

---

## Step 1: Boot the QNX 8.0 VirtualBox VM (`vbox-qnx800-x86_64`)

**`[cmd.exe]` Terminal 1** — the wrapper must run inside the VM folder, so use `pushd`/`popd` exactly like this:
```bat
pushd C:\Users\lenovo\qnxprojects\targets\vbox-qnx800-x86_64 && mkqnximage-wrapper.bat --noprompt --run && popd
```
*(PowerShell equivalent: `Push-Location C:\Users\lenovo\qnxprojects\targets\vbox-qnx800-x86_64; .\mkqnximage-wrapper.bat --noprompt --run; Pop-Location`)*

A VirtualBox window opens. Wait **20–30 seconds** until it shows:
```text
---> Starting slogger2
---> Starting Networking
---> Starting sshd
Startup complete
QNX vbox-qnx800-x86_64 8.0.0 ... x86pc x86_64
```

Check the VM is reachable (**`[cmd.exe]`**):
```bat
ping -n 2 192.168.56.101
```
You want `Reply from 192.168.56.101: ... TTL=64`. The first ping right after boot often says `Request timed out` — wait 10 seconds and run it again.
*(If it keeps failing: click inside the VirtualBox window, log in as `root` / `root`, run `ifconfig`, and use the IP it shows in every command of this guide.)*

> If the VM is already running, you can skip this step. To shut it down later: `pushd C:\Users\lenovo\qnxprojects\targets\vbox-qnx800-x86_64 && mkqnximage-wrapper.bat --noprompt --stop && popd`

---

## Step 2: Load QNX SDP 8.0 & Build Both `x86_64` and `aarch64le` Binaries

**`[cmd.exe]` Terminal 1:**
```bat
cd /d C:\Users\lenovo\Desktop\QNX-hackathon
call C:\Users\lenovo\qnx800\qnxsdp-env.bat
taskkill /F /IM ntox86_64-gdb.exe 2>nul
taskkill /F /IM gdb.exe 2>nul
make clean
make
```
> `call ...qnxsdp-env.bat` must be run **once in every new Command Prompt window**. If you open a new window and type `make`, you will get `'make' is not recognized` until you run it.

### What Success Looks Like
- All 6 C++17 files compile (`QNX-hackathon.cpp`, `beam_interlock.cpp`, `core_engine.cpp`, `hmi_server.cpp`, `ml_predictor.cpp`, `patient_sim.cpp`) with `-std=gnu++17 -D_QNX_SOURCE -O2` and **no errors**.
- Two QNX 8.0 executables are linked with `-lslog2 -lsocket -lm` and the `usemsg` help text is embedded:
  - `nto\x86_64\o\QNX-hackathon` *(for the VirtualBox VM)*
  - `nto\aarch64\o-le\QNX-hackathon` *(for Raspberry Pi / ARM64)*
- The last line is `make[1]: Leaving directory '.../QNX-hackathon/nto'` with no `Error`.

### Check Both Binaries Exist (**`[PowerShell]` Terminal 2**)
```powershell
Get-ChildItem C:\Users\lenovo\Desktop\QNX-hackathon\nto\x86_64\o\QNX-hackathon, C:\Users\lenovo\Desktop\QNX-hackathon\nto\aarch64\o-le\QNX-hackathon | Select-Object FullName, Length, LastWriteTime
```
Both files should show today's time.

### Compile the QNX 8.0 Security Policy (**`[cmd.exe]` Terminal 1**)
```bat
secpolcompile -o qnx\oncobeam_secpol.bin qnx\oncobeam.secpol
dir qnx\oncobeam_secpol.bin
```
Expected: no output from `secpolcompile` (no errors), and `dir` shows `oncobeam_secpol.bin` (about 768 bytes).

---

## Step 3: Host Test Suite (Static Checks, UI Checks & Safety Math)

**`[cmd.exe]` Terminal 1** (or PowerShell):
```bat
cd /d C:\Users\lenovo\Desktop\QNX-hackathon
python tests\verify_oncobeam.py
```
This takes ~15–20 seconds (it runs static QNX/security checks, `node --check`, 10,000-tick math twin, and a 60,000-tick VirtualBox tick-skip jitter soak). Expected:
- **`FINAL RESULT: ALL CHECKS PASSED`** (75+ checks in 4 sections)
- `OncoBeam-QNX Healthy Tissue Dose = 0.0000 Gy`
- `Empirical Conformal Coverage` at or above 94% (typically ~99.7%)
- `Zero false-positive Plausibility Clamps across cough/drift/rapid (0)`
- `Zero false movement trips under simulated VirtualBox tick-skip jitter (0)`

---

## Step 4: Copy the App to the QNX VM & Run the On-Target Self-Test

**`[cmd.exe]` Terminal 1** — run these **one at a time** (each asks for the password `root`).
The `-c aes128-ctr` / `hmac-sha2-256` options avoid the Windows OpenSSH ↔ VirtualBox `Corrupted MAC on input` problem.

**4.1 — Stop any old copy on the VM first** (otherwise `scp` fails with `dest open "/tmp/QNX-hackathon": Failure`, because QNX locks a running program):
```bat
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slay -f QNX-hackathon 2>/dev/null; rm -f /tmp/QNX-hackathon; echo ready"
```
Expected: `ready`.

**4.2 — Copy the new binary:**
```bat
scp -c aes128-ctr -o MACs=hmac-sha2-256 nto\x86_64\o\QNX-hackathon root@192.168.56.101:/tmp/
```
Expected: `QNX-hackathon   100%  ...KB`.

**4.3 — Run the 10,000-tick self-test on QNX:**
```bat
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "chmod +x /tmp/QNX-hackathon && /tmp/QNX-hackathon --role selftest"
```

### Expected Output (Directly From QNX OS 8.0)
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
  [PASS] FIPS 180-4 SHA-256 cryptographic known-answer self-test verified
  [PASS] Cryptographic SHA-256 clinical audit chain verified
------------------------------------------------------------------
 Metrics: Conformal Coverage=...% | OncoBeam Healthy=0.0000 Gy | ...
 Result : ALL CHECKS PASSED (0 failures)
==================================================================
```

> **No-SSH fallback (only if `scp`/`ssh` still says `Corrupted MAC on input`):**
> 1. In VS Code press **`Ctrl+F5`** (*Run Without Debugging*). The QNX Toolkit uploads and starts `QNX-hackathon` over QNX `qconn` (port `8000`) — no SSH needed. Then go to **Step 5B**.
> 2. To run the self-test without SSH, log in to the **VirtualBox window** (`root` / `root`), find the uploaded file with `find / -name QNX-hackathon 2>/dev/null`, and run `<path>/QNX-hackathon --role selftest`.
> 3. Permanent fix: stop the VM → VirtualBox **Settings → Network → Adapter 1 → Advanced** → change **Adapter Type** (e.g. `Intel PRO/1000 MT Desktop` ↔ `Paravirtualized Network (virtio-net)`) → start the VM again.

---

## Step 5: Run OncoBeam-QNX & Use the Treatment Console

### 5A — Start the App (**`[cmd.exe]` Terminal 1**)
```bat
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slay -f QNX-hackathon 2>/dev/null; /tmp/QNX-hackathon"
```
*(Or press **`Ctrl+F5`** in VS Code if you use `qconn` instead of SSH.)*

All 4 isolated QNX processes start (the order of the last two lines can vary):
```text
==================================================================
 OncoBeam-QNX | Conformal-AI Robotic Radiotherapy Interlock (QNX 8.0)
==================================================================
[beam-interlock] PID=... mounted /dev/linac/beam at 500 Hz (SCHED_FIFO prio 60, FIXED_PRIORITY)
[patient-sim] PID=... streaming 200 Hz respiratory kinematics (SCHED_FIFO prio 35)
[hmi-http] Clinical Console listening on http://0.0.0.0:8080 (VM: http://192.168.56.101:8080)
[ml-predictor] PID=... connected to /dev/linac/beam (Online NLMS + ACI, prio 20, SHM=PROT_READ, sandbox=1)
```
**Leave Terminal 1 running.** When you click *Crash the AI* later, it also prints `[supervisor] Sent real SIGKILL ...` and `[supervisor] HA_RECOVERY #1: Respawned ml-predictor PID=...`.

### 5B — Open the Console in Your Browser
Open **Chrome** or **Edge** on the Lenovo and go to **`http://192.168.56.101:8080`**.
*(If you still see an older UI cached in your browser, press **`Ctrl+Shift+R`** once.)*

Then manually check every feature:
1. A **welcome card** explains the screen in 3 steps → click **Start watching** (reopen it any time with the **?** button).
2. After about a second the banner turns green: **"Treating safely — the beam is locked on the tumor"**. In the **Live patient view**, confirm all **3 imaging tabs** work smoothly with 1 click:
   - **`Tumor Scan` (default):** Frontal glowing left-lung tumor moving with breathing, 9 pairs of robotic tungsten MLC leaves, dual 6 MV OAR-sparing green photon beams, 3 gold fiducial markers, and a live millimeter caliper to the beating Heart (`♥ Heart: XX.X mm clear · 71 bpm`).
   - **`X-Ray + PET-CT`:** Clean frontal chest X-ray with a dynamically moving glowing crimson-orange-gold PET-CT tumor mass.
   - **`Anatomy`:** Color front-view chest with a live 71 bpm beating anatomical Heart, Right/Left Lungs, Diaphragm, and Spine.
3. Click **Make the patient cough** (or press **1**) → red banner **"Beam paused — the patient coughed"**, photon beams snap OFF, tungsten MLC leaves slam red (`MLC SHUT (OFF)`), Heart lights up emerald **`Heart · SHIELDED`**, healthy tissue stays **`0.0000 Gy`**, and the scoreboard shows harm prevented vs. an ordinary AI. The beam resumes automatically.
4. Click **Hack the AI** (or press **2**) → **"Beam paused — the AI gave an impossible answer"**, red **`Blocked AI spoof`** target appears over the Heart/Spine while MLC stays locked OFF.
5. Click **Crash the AI** (or press **3**) → a real `SIGKILL` → **"Beam paused — the AI crashed, restarting it now"** → the *Why QNX* card shows **AI restarts: 1**, and the timeline explains the automatic restart.
6. Click **Overload the computer** (or press **4**) → the CPU is flooded at priority 8 and *missed deadlines* stays at **0**. Click it again to stop.
7. Try **Normal / Slow drift / Fast & shallow** breathing. Switch on **Engineering details** to verify:
   - `beam-interlock` shows **`60 (fixed, mlock)`** / **`mlock pinned`**
   - `ml-predictor` shows **`20 (RO SHM, jailed)`** / **`sandboxed`**
   - Live 500 Hz `ClockCycles()` timing jitter chart and **FIPS 180-4 SHA-256** audit chain (`sha256:...`).
8. After the full 2.00 Gy (about a minute of beam-on time), the banner shows **"Treatment complete"** → click **Start new treatment**. Use **Restart session** any time to reset all counters before recording your video.

> If the console shows **"Lost connection to the QNX target"**, the app on the VM has stopped — start it again with Step 5A. The page reconnects by itself.

### 5C — Stop the App Properly (**`[PowerShell]` Terminal 2**)
Pressing `Ctrl+C` in Terminal 1 closes the SSH session but **can leave the app running on the VM**. Always stop it with:
```powershell
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slay -f QNX-hackathon"
```

---

## Step 6: Live Proofs on QNX 8.0 (While the App Is Running)

Run these in **`[PowerShell]` Terminal 2** while Terminal 1 keeps the app running.

### 6A — REST API & Fault Tests From Windows
```powershell
# Live JSON telemetry from the QNX io-sock HTTP server
Invoke-RestMethod http://192.168.56.101:8080/api/state | Select-Object beam_enabled, interlock_state, tumor_dose_gy, healthy_dose_gy, naive_healthy_dose_gy, conformal_radius_mm, last_jitter_us, deadline_misses, audit_chain_valid

# Trigger faults from the command line (the fault API accepts POST only; a plain GET returns 405)
Invoke-RestMethod -Method Post "http://192.168.56.101:8080/api/fault?type=cough"
Start-Sleep -Seconds 2
Invoke-RestMethod -Method Post "http://192.168.56.101:8080/api/fault?type=spoof"
Start-Sleep -Seconds 2
Invoke-RestMethod -Method Post "http://192.168.56.101:8080/api/fault?type=kill_ml"
Start-Sleep -Seconds 2
Invoke-RestMethod -Method Post "http://192.168.56.101:8080/api/fault?type=reset"
```
Each `POST` prints `ok : True`. Valid types: `cough`, `spoof`, `kill_ml`, `cpu_storm`, `baseline_shift`, `rapid`, `normal`, `hold`, `resume`, `reset`.

### 6B — Native QNX Inspection Commands
*(No SSH? Type the part inside the quotes directly in the VirtualBox window after logging in as `root`.)*
```powershell
# 1. Confirm QNX OS 8.0
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "uname -a"

# 2. Separate QNX processes and fixed SCHED_FIFO priorities: 60f (safety switch), 35f (simulator), 20f (AI), 10f/8f (supervisor + CPU-storm threads)
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "pidin -p QNX-hackathon -F '%a %b %N %p %H'"

# 3. Read live safety telemetry straight from the custom QNX resource manager
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "ls -l /dev/linac/beam && cat /dev/linac/beam"

# 4. Zero-copy POSIX shared memory object
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "ls -l /dev/shmem/oncobeam_shm"

# 5. Structured QNX slog2 safety audit log
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slog2info -b oncobeam_vital"

# 6. Embedded QNX usage text
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "use /tmp/QNX-hackathon"
```
In the `pidin` output, the safety-switch process (the PID shown in the console's *Why QNX* card) stays at **`60f`** even while the AI is talking to it (`_NTO_CHF_FIXED_PRIORITY`). In `cat /dev/linac/beam`, verify `"vital_mlock":true`, `"ml_sandbox_locked":true`, and `"audit_chain_sha256":"..."` (64 hex characters).

---

## Step 7: Debugging Playbook (CLI, VS Code GDB & Momentics IDE)

### 7A — Live QNX Debugging Commands (**`[PowerShell]` Terminal 2** or the VirtualBox window)
```powershell
# Follow the slog2 safety log live while you click buttons (Ctrl+C to stop following)
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slog2info -w -b oncobeam_vital"

# All threads, their states (RECEIVE / NANOSLEEP / READY) and priorities
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "pidin -p QNX-hackathon threads"

# Is port 8080 listening? (use whichever tool exists on your image)
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "sockstat -l | grep 8080 || netstat -an | grep 8080"

# Clean up stuck processes and the shared-memory object
ssh -c aes128-ctr -m hmac-sha2-256 root@192.168.56.101 "slay -f QNX-hackathon; rm -f /dev/shmem/oncobeam_shm"
```

### 7B — Step-Through Debugging in VS Code (`qnx-gdb`)
1. **`[cmd.exe]` Terminal 1** — load the QNX environment and build with debug symbols:
   ```bat
   cd /d C:\Users\lenovo\Desktop\QNX-hackathon
   call C:\Users\lenovo\qnx800\qnxsdp-env.bat
   taskkill /F /IM ntox86_64-gdb.exe 2>nul
   make clean
   make DEBUG=-g OPTIMIZE_TYPE=NONE
   ```
2. Set a breakpoint, for example in `src\core_engine.cpp` or `QNX-hackathon.cpp`.
3. Press **`F5`**. `.vscode\launch.json` has `"stopAtEntry": true`, so GDB pauses at the start of `main()`.
   - Step Over **`F10`** · Step Into **`F11`** · Continue **`F5`** · Stop **`Shift+F5`**.
   - Tip: to debug the safety math in one process, temporarily add `"args": ["--role", "selftest"]` to `.vscode\launch.json`.
4. Always press **`Shift+F5`** (and run `taskkill /F /IM ntox86_64-gdb.exe 2>nul` if needed) before rebuilding, otherwise `make clean` reports `Device or resource busy`.
5. When you finish debugging, rebuild the normal release version with `make clean && make` before recording your demo.

### 7C — Visual Profiling in QNX Momentics IDE 8.0.3
1. Open **QNX Momentics IDE 8.0.3** from your Desktop.
2. **Window → Perspective → Open Perspective → QNX System Information**.
3. Add target **`192.168.56.101`** (port `8000`).
4. While OncoBeam-QNX runs, open **Process Information** (4 PIDs, priorities 60/35/20/10), **Memory Information** (`/dev/shmem/oncobeam_shm`), or capture a **System Profiler** kernel trace (`.kev`) during *Overload the computer*.

---

## Step 8: Troubleshooting (Exact Fixes)

| Error / Symptom | Cause | Fix |
| :--- | :--- | :--- |
| `call : The term 'call' is not recognized` | `.bat` command typed in PowerShell | Use **Command Prompt (`cmd.exe`)** for `call C:\Users\lenovo\qnx800\qnxsdp-env.bat`. |
| `'make' is not recognized` / `'secpolcompile' is not recognized` | QNX environment not loaded in this window | Run `call C:\Users\lenovo\qnx800\qnxsdp-env.bat` first (once per new `cmd.exe` window). |
| `'#' is not recognized as an internal or external command` | PowerShell comment pasted into `cmd.exe` | Copy only the command lines, not lines starting with `#`. |
| `The current directory is neither that of an existing mkqnximage virtual image...` | VM wrapper run from the wrong folder | Use the `pushd C:\Users\lenovo\qnxprojects\targets\vbox-qnx800-x86_64 && ... && popd` form from Step 1. |
| `ping` says `Request timed out` right after boot | VM network still starting | Wait 10–20 seconds and ping again. |
| `rm: cannot remove '.../nto/x86_64/o/QNX-hackathon': Device or resource busy` | An old `ntox86_64-gdb.exe` debugger is holding the file | `taskkill /F /IM ntox86_64-gdb.exe 2>nul`, then `del /F nto\x86_64\o\QNX-hackathon`, then `make`. |
| `secpolcompile: unknown option -- i` | Old command syntax | Use `secpolcompile -o qnx\oncobeam_secpol.bin qnx\oncobeam.secpol`. |
| `scp: dest open "/tmp/QNX-hackathon": Failure` | The old app is still running on the VM (QNX locks running programs) | Run Step 4.1: `ssh ... "slay -f QNX-hackathon 2>/dev/null; rm -f /tmp/QNX-hackathon"`, then `scp` again. |
| `Corrupted MAC on input` on `scp` / `ssh` | Windows OpenSSH ↔ VirtualBox cipher/MAC mismatch | Add `-c aes128-ctr -o MACs=hmac-sha2-256` (`scp`) or `-c aes128-ctr -m hmac-sha2-256` (`ssh`), or use VS Code **`Ctrl+F5`** (`qconn`, no SSH). |
| `REMOTE HOST IDENTIFICATION HAS CHANGED` | VM was rebuilt with a new SSH key | `ssh-keygen -R 192.168.56.101` (PowerShell), then connect again and type `yes`. |
| `bind(:8080) failed: Address already in use` | An old copy is still running | `ssh ... "slay -f QNX-hackathon"` (Step 5C), or start with `/tmp/QNX-hackathon --port 8081` and open `:8081`. |
| `resmgr_attach(/dev/linac/beam) failed` | An old copy still owns `/dev/linac/beam` | `ssh ... "slay -f QNX-hackathon"` and start again. |
| Browser can't open `http://192.168.56.101:8080` | App not running, paused in the debugger, or a different VM IP | Start Step 5A; in VS Code press **`F5` (Continue)** if debugging; check `ping` and the IP. |
| Browser shows the old dark console | The new binary wasn't copied, or the browser cached the old page | Redo Step 4.1–4.2 and 5A, then press **`Ctrl+F5`** in the browser. |
| Console says **"Lost connection to the QNX target"** | The app on the VM stopped | Start it again with Step 5A; the page reconnects automatically. |
| Console stays on **"Treatment complete"** | The full 2.00 Gy dose was delivered (expected) | Click **Start new treatment** (or **Restart session**). |
| `Invoke-RestMethod` on `/api/fault` returns **405** | Sent a GET request | Add `-Method Post` (see Step 6A). |
| `/api/fault` returns **400** | Unknown fault type | Use one of the types listed in Step 6A. |

---

## Step 9: Push to a Public GitHub Repository (**`[PowerShell]` Terminal 2**)

1. On GitHub, create a **new Public repository** named `oncobeam-qnx`. **Do not** tick "Add a README", "Add .gitignore" or "Add a license" — the project already has them.
2. In **Terminal 2**:
   ```powershell
   cd C:\Users\lenovo\Desktop\QNX-hackathon
   git status
   git log --oneline -5
   git remote -v
   ```
   - `git status` should say `nothing to commit, working tree clean` (local notes such as `.claude/` and `extra-notes-file-exchange.txt` are ignored on purpose).
   - If `git remote -v` shows nothing, add the remote:
     ```powershell
     git remote add origin https://github.com/abdullahzunorain/oncobeam-qnx.git
     ```
     If it already shows a different `origin`, fix it with:
     ```powershell
     git remote set-url origin https://github.com/abdullahzunorain/oncobeam-qnx.git
     ```
3. Push:
   ```powershell
   git branch -M main
   git push -u origin main
   ```
   The first push opens a GitHub sign-in window in your browser — sign in and approve.
4. Open `https://github.com/abdullahzunorain/oncobeam-qnx` in an **incognito window** and check:
   - The repo is **Public**.
   - The right-hand **About** panel shows **MIT license**.
   - The README renders with the *60-Second Summary for Judges* at the top.
   - The codelab opens at `https://github.com/abdullahzunorain/oncobeam-qnx/blob/main/codelab/index.md`.
   - Optional: click the ⚙️ next to **About** and add a description plus topics such as `qnx`, `rtos`, `real-time`, `radiotherapy`, `medical-devices`, `conformal-prediction`.

---

## Step 10: Record the Demo Video (Under 3 Minutes) & Submit on Devpost

### Before You Record
1. Rebuild the normal release version (`make clean && make`), redo Step 4.1–4.2, and start the app (Step 5A).
2. Open the console, click **Start watching** to close the welcome card, turn **Engineering details** off, and click **Restart session** about 10 seconds before you start recording.
3. Recording tools: **Xbox Game Bar** (`Win + Alt + R` to start/stop) or **OBS Studio**. Set browser zoom to **90%** if the patient view doesn't fit. **No copyrighted music.**
4. Screen layout: left ~60% = browser on `http://192.168.56.101:8080`; right ~40% = terminal with a large font (14–16 pt).

### Script (target 2:45, strictly under 3:00)
- **0:00–0:25:** Read the story strip at the top of the console: a breathing lung tumor next to the heart, and an AI that always guesses confidently. Introduce OncoBeam-QNX on QNX OS 8.0.
- **0:25–0:55:** Point at the green **"Treating safely"** banner, the safety bubble and the progress ring. In the terminal run `uname -a`, `pidin -p QNX-hackathon -F '%a %b %N %p %H'` (show **60f**) and `cat /dev/linac/beam`.
- **0:55–1:30:** Click **Make the patient cough** → red **"Beam paused — the patient coughed"** → scoreboard: **0.0000 Gy** with OncoBeam-QNX against the ordinary-AI dose.
- **1:30–2:15:** **Hack the AI** → **Crash the AI** (timeline shows the automatic restart; *Why QNX* shows AI restarts: 1; Terminal 1 prints `HA_RECOVERY #1`) → **Overload the computer** (missed deadlines: **0**).
- **2:15–2:45:** Switch on **Engineering details** briefly, show `slog2info -b oncobeam_vital` and `--role selftest` (`ALL CHECKS PASSED`), then mention `secpol`, the dual-arch `QnxRecMake` build, the MIT repo and the codelab.

Upload to **YouTube** with visibility **Public** (not Unlisted/Private), e.g. title: *OncoBeam-QNX — Real-time AI radiotherapy safety interlock on QNX 8.0*.

### Devpost Submission Fields (before **Dec 16, 2026 @ 12:00 AM GMT+5**)
- **Category:** `Robotics & Medical`
- **Public repo URL:** `https://github.com/abdullahzunorain/oncobeam-qnx`
- **Public YouTube demo URL:** your video (under 3 minutes, running on `vbox-qnx800-x86_64`)
- **Best Codelab / Tutorial bonus URL:** `https://github.com/abdullahzunorain/oncobeam-qnx/blob/main/codelab/index.md`
- **Description:** copy from [README.md](../README.md) — the *60-Second Summary for Judges*, *Evidence of QNX 8.0 Use*, and *Build & Run Instructions* (QNX SDP 8.0, VirtualBox x86_64 target, `QnxRecMake` / `q++` toolchain).
