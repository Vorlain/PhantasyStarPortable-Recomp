# Phantasy Star Portable 1 & 2 — PC Recompilation Release Notes (v1.1.3)

## Compatibility & Status Notes
- **Phantasy Star Portable 2 (`ULUS-10529`):** Fully playable from start to finish with 1080p OpenGL rendering, native PCM audio, and online/LAN multiplayer (`TCP 27321`).
- **Phantasy Star Portable 1 (`ULUS-10410`) — Playable (Early / Experimental):** Bootable and playable in-game (`including full character creation and PPSSPP-style On-Screen Keyboard naming`), though it is still under active development and **may experience bugs or occasional crashes** (`such as missing text inside NPC dialogue bubbles`).

## What's New & Fixed in v1.1.3
- **Character Creation Naming & Input Fix (`PSP1_Recomp`):** Implemented PSP `sceUtilityOsk` HLE support (`0xF6269B82`, `0xF3F76017`, `0x4B85C861`, `0x3DFAEBA9`) with a PPSSPP-style in-game On-Screen Keyboard (`QWERTY`, numbers, symbols, Shift, Space, Backspace) supporting both physical keyboard typing and controller D-Pad/buttons, plus clean input restoration on close.
- **Freeze-Free Launcher UI (`LauncherApp.cs`):** Removed blocking UI-thread IPC polling so switching between games and settings tabs stays instantaneous.
- **Launcher Build & Bootstrapper Fix (`LauncherApp.cs`, `build_launcher.bat`):** Qualified `Microsoft.Win32.OpenFileDialog` and fixed `build_launcher.bat` to output `PhantasyStarLauncherUI.exe` cleanly when launched via the native C++ wrapper (`Phantasy Star Portable Launcher.exe`).
- **RecompLauncher Integration (`recomplauncher.json`):** Added native RecompLauncher manifest support (`start`, `game`, and `saves` backup paths).

## Included From Earlier Releases
- **Automatic High-Performance Dedicated GPU Selection:** Driver exports (`NvOptimusEnablement`, `AmdPowerXpressRequestHighPerformance`) plus automatic Windows `UserGpuPreferences` (`GpuPreference=2`) registration.
- **Native Windows PCM (`.wav`) BGM System & Unified WinMM Mixer:** Uncompressed 44.1 kHz stereo `.wav` BGM override (`atrac.c`) and unified single-device audio (`audio_sdl.c`).
- **Verified Online & LAN Ad-Hoc Multiplayer (`TCP 27321`):** Full Host & Join party matching into the Clad-6 multiplayer lobby.
- **1080p OpenGL Rendering & Steam Library Integration:** High-resolution OpenGL scaling and one-click Steam shortcut + cover art installation.