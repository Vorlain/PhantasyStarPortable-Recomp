# Contributing

Thank you for your interest in contributing to **Phantasy Star Portable 1 & 2 — Combined Native PC Recompilation & Unified Launcher**!

## Copyright & Clean-Room Policy
- **Never commit copyrighted material**: Do not include `.iso`, `.cso`, `.bin`, `.elf`, `.prx`, `.at3`, `.wav`, extracted game textures/models, or proprietary SDK headers in pull requests.
- **No emulator code**: All HLE implementations (`psprecomp/src/hle/`) and host drivers (`port/host/`) are written independently against public PSP syscall/NID specifications and reverse-engineered game wrappers.

## Pull Request Workflow
1. Fork the repository and create a feature branch (`git checkout -b feature/your-feature`).
2. Test changes against both **Phantasy Star Portable** (`ULUS-10410`) and **Phantasy Star Portable 2** (`ULUS-10529`).
3. Run `build_launcher.bat` to verify `LauncherApp.cs` compiles cleanly with zero warnings or errors.
4. Submit a pull request describing the change and test steps.
