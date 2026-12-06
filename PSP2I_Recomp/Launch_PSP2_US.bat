@echo off
cd /d "%~dp0"
.\port\build\Release\psp2i.exe --eboot "..\psp2_us_extracted\ULUS10529_EBOOT.BIN" --iso "..\2340 - Phantasy Star Portable 2 (USA).iso"
