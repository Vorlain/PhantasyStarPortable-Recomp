# Phantasy Star Portable 1 & 2 — PC Recompilation Release Notes

## Highlights & Major Updates

### 1. Crisp Native Windows PCM (`.wav`) BGM System & ATRAC3+ Loop Fixes
- **Native `.wav` BGM Override (`atrac.c`):** Added automatic host `.wav` BGM playback (`bgm_wav/bgm_<samples>.wav`) that loads full 44.1 kHz 16-bit stereo uncompressed PCM tracks directly into RAM, delivering crisp audio and seamless infinite looping with zero ring-buffer or decoder dropouts.
- **Batch ISO BGM Extractor (`extract_bgm_wav.c`):** Built a standalone extractor using `psp2i_atrac.dll` to cleanly decode all 72 BGM tracks across *Phantasy Star Portable* (13 tracks) and *Phantasy Star Portable 2* (59 tracks) directly from the user's ISOs.
- **In-Game BGM Refresh (`F1 -> Timing Diagnostics -> RESTART BGM NOW` & `F8`):** Added manual BGM refresh controls and pre-boot decoder warmup.

### 2. Online & LAN Ad-Hoc Multiplayer (`Port 27321`)
- **Verified End-to-End Multiplayer:** Tested and verified Host & Join party formation (`sceNetAdhocDiscover`, `sceNetAdhocMatching`, and TCP `PTP` streams over port `27321`) into the Clad-6 multiplayer lobby.
- **Launcher Room Lobby & Endpoint Sync:** Automatic synchronization of `adhoc_address`, `adhoc_port`, `adhoc_name`, and PSN mission flags across both games' `psp2i_display.ini` files.

### 3. 1080p HD OpenGL Rendering & Unified Single-Device Audio
- **1080p Internal Scaling & OpenGL Backend:** Configured default OpenGL rendering (`--renderer opengl --render-scale 1080p --ge-thread off`) for crisp 3D character models, environments, and HUD scaling.
- **Unified WinMM Audio Mixer (`audio_sdl.c`):** Consolidated all PSP audio channels onto a single `winmm.dll` output device to eliminate device contention and crackling.

### 4. Phantasy Star Portable Launcher (`LauncherApp.cs`)
- **Live Discord Rich Presence (`DiscordRpcService`):** Automatically broadcasts active game (*Phantasy Star Portable* or *Phantasy Star Portable 2*), hub location (*Guardians Colony* / *Clad-6*), solo/multiplayer status, and live session timer to Discord Desktop via `discord-ipc-0`.
- **One-Click Steam Library Integration With Cover Art (`SteamShortcutHelper`):** Automatically adds both *Phantasy Star Portable* and *Phantasy Star Portable 2* to Steam's `shortcuts.vdf` and installs vertical capsules (`p.png`), wide banners (`.png`), hero artwork (`_hero.png`), and logos (`_logo.png`) into Steam's `config/grid/` folder.
- **Persistent Settings (`launcher_config.json`):** Saves graphics, resolution, FPS, online room settings, and keybinds across sessions.
