@echo off
setlocal
cd /d "%~dp0"
set "CSC=C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
set "WPF=C:\Windows\Microsoft.NET\Framework64\v4.0.30319\WPF"
"%CSC%" /nologo /target:winexe /platform:x64 /win32manifest:app.manifest /out:"%~dp0Phantasy Star Portable Launcher.exe" /win32icon:"%~dp0launcher_art\launcher.ico" /reference:"%WPF%\PresentationFramework.dll","%WPF%\PresentationCore.dll","%WPF%\WindowsBase.dll","System.Xaml.dll" "%~dp0LauncherApp.cs" "%~dp0LauncherServices.cs"
if %errorlevel% neq 0 exit /b 1
echo Built Phantasy Star Portable Launcher.exe successfully!

reg add "HKCU\Software\Microsoft\DirectX\UserGpuPreferences" /v "%~dp0PSP1_Recomp\port\build\Release\psp1.exe" /t REG_SZ /d "GpuPreference=2;" /f >nul 2>&1
reg add "HKCU\Software\Microsoft\DirectX\UserGpuPreferences" /v "%~dp0PSP2I_Recomp\port\build\Release\psp2i.exe" /t REG_SZ /d "GpuPreference=2;" /f >nul 2>&1
