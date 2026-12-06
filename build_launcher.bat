@echo off
setlocal
cd /d "%~dp0"
set "CSC=C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
set "WPF=C:\Windows\Microsoft.NET\Framework64\v4.0.30319\WPF"
if not exist "%CSC%" (
    echo ERROR: .NET Framework 4.x csc.exe not found at %CSC%
    pause
    exit /b 1
)
"%CSC%" /nologo /target:winexe /out:"%~dp0Phantasy Star Portable Launcher.exe" /win32icon:"%~dp0launcher_art\launcher.ico" /reference:"%WPF%\PresentationFramework.dll","%WPF%\PresentationCore.dll","%WPF%\WindowsBase.dll","System.Xaml.dll" "%~dp0LauncherApp.cs"
if %errorlevel% neq 0 (
    echo Build failed.
    pause
    exit /b 1
)
echo Built Phantasy Star Portable Launcher.exe successfully!
