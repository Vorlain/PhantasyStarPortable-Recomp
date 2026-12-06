# Phantasy Star Portable 1 & 2 — PC Recompilation Release Notes (v1.1.2)

## What's New in v1.1.2
- **Launcher Build & Bootstrapper Fix (`LauncherApp.cs`, `build_launcher.bat`):** Qualified `Microsoft.Win32.OpenFileDialog` and fixed `build_launcher.bat` to output `PhantasyStarLauncherUI.exe` cleanly when launched via the native C++ wrapper (`Phantasy Star Portable Launcher.exe`).
- **RecompLauncher Integration (`recomplauncher.json`):** Added native RecompLauncher manifest support (`start`, `game`, and `saves` backup paths).

## Included From v1.1.0 / v1.1.1
- **Automatic High-Performance Dedicated GPU Selection:** Driver exports (`NvOptimusEnablement`, `AmdPowerXpressRequestHighPerformance`) plus automatic Windows `UserGpuPreferences` (`GpuPreference=2`) registration.
- **Native Windows PCM (`.wav`) BGM System & Unified WinMM Mixer:** Uncompressed 44.1 kHz stereo `.wav` BGM override (`atrac.c`) and unified single-device audio (`audio_sdl.c`).
- **Verified Online & LAN Ad-Hoc Multiplayer (`TCP 27321`):** Full Host & Join party matching into the Clad-6 multiplayer lobby.
- **1080p OpenGL Rendering & Steam Library Integration:** High-resolution OpenGL scaling and one-click Steam shortcut + cover art installation.