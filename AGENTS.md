# AGENTS.md — QNX Global Hackathon Project

## 1. Strict Working Rules
- **Rule #1 (Read-Only Until Approved):** Do NOT modify, overwrite, or create any files, configs, or system state without first explaining explicitly what you want to do and receiving explicit user confirmation.
- **User Experience Level:** The user is a beginner in QNX/embedded development. Keep explanations clear, practical, and step-by-step.

## 2. Hackathon Context & Requirements
- **Event:** QNX Global Hackathon
- **Deadline:** Dec 16, 2026 @ 12:00 AM GMT+5 (Dec 15, 2026 @ 2:00 PM ET)
- **Target Platform:** QNX 8.0 (QNX Everywhere)
- **Submission Checklist:**
  - Public open-source repository (GitHub, GitLab, or Bitbucket) with a detectable `LICENSE` file.
  - Genuine QNX 8.0 build/run evidence (code, buildfiles, headers, or QNX-specific APIs—not just mentioning QNX in README).
  - Build & run instructions specifying QNX 8.0, target (`VirtualBox x86_64`), and toolchain (`QnxRecMake` / `q++`).
  - Text description of features, functionality, and QNX connection.
  - Public YouTube demo video (**under 3 minutes**) showing the project running.
  - One selected category (`Robotics & Medical`, `Automotive & Mobility`, `Low-level Software`, `Developer Tooling & Host Tools`, or `Open-Source Contribution & Ports`).

## 3. Verified Environment (100% Ready)
- **Project Directory:** `C:\Users\lenovo\Desktop\QNX-hackathon`
- **Host OS:** Windows 64-bit (`Windows NT 10.0.26200.0`, `AMD64`)
- **QNX SDP 8.0:** `C:\Users\lenovo\qnx800` (`233` packages, `qlicense` `8.0.0.00114T202411221950L`, `LICENSE_CHECK_OK`)
- **VS Code Extensions:** `qnx.qnx-vscode@1.2.0`, `ms-vscode.cpptools@1.36.0`
  - *Note:* `ms-vscode.makefile-tools@0.12.17` is installed; disable it if Makefile conflicts occur.
- **Virtualization:** Oracle VirtualBox `7.2.22r175245` (`C:\Program Files\Oracle\VirtualBox\VBoxManage.exe`)
- **QNX Target VM:** `vbox-qnx800-x86_64`
  - **IP / Port:** `192.168.56.101:8000` (VirtualBox Host-Only Ethernet Adapter `192.168.56.1`, DHCP `192.168.56.101`–`254`)
  - **Status:** Connected and verified as default target in VS Code QNX Toolkit.

## 4. Current Project State
- **Build System:** `QnxRecMake` (`Makefile`, `common.mk`, `nto/x86_64`, `nto/aarch64`) — no CMake required.
- **Language / Artifact:** `cpp` / `Executable` (`archlist: "x86_64,aarch64le"`).
- **Entry File:** `QNX-hackathon.cpp` (currently a `"Hello QNX from C++!"` starter).
- **Last Verified Run:** Built both `x86_64` and `aarch64le` binaries and executed `QNX-hackathon` on `vbox-qnx800-x86_64` (`Hello QNX from C++!`, `Process 512002 exited with code 0`).

## 5. Next Steps
1. Help the user choose a hackathon category and concrete MVP idea (no physical hardware required—runs on `vbox-qnx800-x86_64` / host).
2. Propose the exact architecture and file changes, then wait for explicit confirmation before editing.
3. Build, test on `vbox-qnx800-x86_64`, add `LICENSE` + `README.md`, and guide the user through recording the `< 3 min` YouTube demo and Devpost submission.
