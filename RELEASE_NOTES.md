# Phantasy Star Portable 1 & 2 — PC Recompilation Release Notes (v1.1.0)

## Highlights & Fixes
- **Dedicated GPU Selection:** Automatic high-performance flags for NVIDIA and AMD GPUs, plus Windows Graphics Preference registration (main.c, LauncherApp.cs).
- **Native PCM .wav BGM System:** Uncompressed audio override and loop fixes (trac.c, udio_sdl.c).
- **Online & LAN Ad-Hoc Multiplayer:** Verified host and join party matching via TCP port 27321 (sceNetAdhoc).
- **1080p OpenGL Rendering & Steam Integration:** High-resolution OpenGL scaling and one-click Steam shortcut/artwork integration (SteamShortcutHelper).
- **Discord Rich Presence:** Not yet included; planned upon submission and approval via Recomp Launcher.