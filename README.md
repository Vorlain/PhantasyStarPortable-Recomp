# Phantasy Star Portable 1 & 2 — Combined Native PC Recompilation & Unified Launcher

A unified static recompilation project and native Windows WPF launcher for **Phantasy Star Portable** (`ULUS-10410`) and **Phantasy Star Portable 2** (`ULUS-10529`), translating original MIPS Allegrex PSP machine code into native x64 C/C++ executables powered by SDL3, OpenGL/Direct3D 11, and custom High-Level Emulation (HLE).

> **Legal & Copyright Notice:** This repository contains **only original source code, build scripts, recompilation hooks, and the launcher UI**. **No copyrighted SEGA/Sony game files, `.iso` images, decrypted `BOOT.BIN`/`EBOOT.BIN` binaries, audio tracks, or artwork assets are included or distributed.** Users must supply their own legally dumped game discs.

---

## Key Features

### 1. Unified Dual-Title WPF Launcher (`Phantasy Star Portable Launcher.exe`)
- **Dual-Game Hub**: Borderless GPU-accelerated interface with animated starfield, full-height cover art cards, smooth cubic-ease hub transitions, and per-game theme music playback with live volume slider.
- **Zero-Setup Auto-Detection**: Automatically scans the root directory for compatible `.iso` dumps, verifies disc serials (`ULUS-10410` / `ULUS-10529`), and extracts decrypted `\x7fELF` binaries (`BOOT.BIN` / `EBOOT.BIN`) automatically via `extract_elf.py`.
- **1-Click Hands-Free Auto-Builder**: Runs the complete build pipeline from a single button—ISO ELF extraction, `allegrexrecomp` C code emission, CMake x64 project generation, and MSVC Release compilation—with live streaming build logs.
- **Full Configuration Sync (`psp2i_display.ini`)**: Directly synchronizes renderer backend, internal render scale, frame rate, frame interpolation, volume levels, analog deadzone, right-stick camera speed, and custom keyboard/controller bindings to both games.

### 2. Native PC Recompilation Engine (`PSP1_Recomp` & `PSP2I_Recomp`)
- **Static MIPS-to-C Recompilation (`allegrexrecomp`)**: Compiles PSP Allegrex instructions directly into native x64 machine code with custom function hooks (`hooks_psp1.txt` / `hooks_us.txt`).
- **Modern Graphics & Frame Pacing**:
  - OpenGL and Direct3D 11 rendering backends (`720p`, `1080p`, native scale)
  - GPU vertex transformation and dedicated GE render thread options
  - `30 FPS`, `60 FPS`, and `60-from-30` blended frame interpolation
- **Native Controls & Camera**: Full Xbox/PlayStation controller mapping via SDL3 plus native Right-Stick analog camera control with adjustable sensitivity and deadzone.
- **Mod & Plugin Support**: Load or toggle `.wasm` (WAMR) and native `.dll` plugins per title directly from the launcher's **Mods** tab.

### 3. Single-Port TCP Ad-Hoc Multiplayer (`TCP 27321`)
- **Star-Topology TCP Link (`adhoc_link.c` & `psprecomp/src/hle/adhoc.c`)**: Routes all `sceNetAdhoc`, `sceNetAdhocctl`, `sceNetAdhocMatching`, and `sceNetAdhocDiscover` traffic over **one single TCP port (`27321` default)** for up to 4 players.
- **Built-In Host / Join & Room Password Prompt**: In-game multiplayer dialog lets the host listen on TCP and set an optional SHA-256 challenge-authenticated room password while joiners connect directly by IP.
- **ZeroTier & 1-Click UPnP Port Forwarding**:
  - Automatic **ZeroTier Virtual IP** detection with 1-click Copy/Paste inside the launcher's **Online / LAN** tab.
  - Built-in **UPnP IGD + Windows Firewall helper (`upnp_helper.py`)** to forward `TCP 27321` and display your Public IPv4 in one click.
  - Automatic `adhoc_psn_missions=on` toggle to unlock PSN-exclusive missions in Ad-Hoc multiplayer.

---

## Compatible Game Versions

| Title | Primary Supported Serial (Full Hooks) | Other Recognized Regions |
| :--- | :--- | :--- |
| **Phantasy Star Portable** | **USA (`ULUS-10410` v1.00)** | EUR (`ULES-01218`), JPN (`ULJM-05309`) |
| **Phantasy Star Portable 2** | **USA (`ULUS-10529` v1.00)** | EUR (`ULES-01439`), JPN Infinity (`NPJH-50332`) |

---

## Prerequisites (Windows x64)
- **Windows 10 / 11 (64-bit)**
- **Visual Studio 2022** with the **Desktop development with C++** workload and **CMake**
- **Python 3.8+** (for automatic ISO ELF extraction and UPnP port mapping)
- **.NET Framework 4.x** (included with Windows; used by `build_launcher.bat` to compile `LauncherApp.cs`)

---

## Quick Start Guide

### 1. Clone & Compile the Launcher
```bash
git clone https://github.com
cd PhantasyStarPortable-Recomp
build_launcher.bat
```
This compiles `Phantasy Star Portable Launcher.exe` with zero external dependencies.

### 2. Add Your Game ISOs
Place your legally dumped `.iso` files in the root repository folder:
- `Phantasy Star Portable (USA).iso` (`ULUS-10410`)
- `Phantasy Star Portable 2 (USA).iso` (`ULUS-10529`)

### 3. Build & Play
1. Launch **`Phantasy Star Portable Launcher.exe`** and select either game cover.
2. Open the **Auto-Builder** tab—verify the green **`✔ ISO Found`** checkmark—and click **`BUILD / RECOMPILE NOW`**.
3. Once compilation completes, return to the **Play** tab and click **`PLAY NOW`**.

### 4. Multiplayer Setup (ZeroTier or Direct IP)
- **ZeroTier Virtual LAN**: Join the same ZeroTier network as your party. Open **Online / LAN** in the launcher, click **Copy ZeroTier IP** (Host) or paste the Host's ZeroTier IP (Joiners), and click **Save & Sync to Game INI**.
- **Direct Public IP + Port Forwarding**: Click **Auto-Forward Port (UPnP + Firewall)** on the host PC (or manually forward **TCP `27321`** on your router), share your Public IPv4 with joiners, and connect via the in-game Guild Counter.

---

## Repository Structure

```text
├── LauncherApp.cs              # Standalone C# WPF dual-game launcher & auto-builder UI
├── build_launcher.bat          # One-click compiler for Phantasy Star Portable Launcher.exe
├── extract_elf.py              # ISO9660 SYSDIR BOOT.BIN / EBOOT.BIN ELF extractor
├── upnp_helper.py              # UPnP IGD port-forwarding & public IPv4 discovery helper
├── launcher_art/               # Launcher application icon (launcher.ico)
├── PSP1_Recomp/                # Phantasy Star Portable (ULUS-10410) recompilation port & HLE
│   ├── port/                   # CMakeLists, hooks_psp1.txt, SDL3/OpenH264/WAMR host layer
│   └── psprecomp/              # Allegrex MIPS recompiler & PSP OS/Ad-Hoc HLE runtime
└── PSP2I_Recomp/               # Phantasy Star Portable 2 recompilation port & HLE
    ├── port/                   # CMakeLists, hooks_us.txt, adhoc_link.c, host drivers
    ├── psprecomp/              # Allegrex MIPS recompiler & PSP OS/Ad-Hoc HLE runtime
    └── psp2i_atrac/            # ATRAC3+ audio decoding support
```

## Support
[![PayPal](https://shields.io)](https://paypal.me/DurstTerr)
