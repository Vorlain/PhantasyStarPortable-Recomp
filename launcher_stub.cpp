#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>

static void set_high_perf_gpu(const wchar_t *exePath) {
    HKEY hk = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\DirectX\\UserGpuPreferences", 0, NULL, 0, KEY_SET_VALUE, NULL, &hk, NULL) == ERROR_SUCCESS) {
        const wchar_t *val = L"GpuPreference=2;";
        RegSetValueExW(hk, exePath, 0, REG_SZ, (const BYTE *)val, (DWORD)((wcslen(val) + 1) * sizeof(wchar_t)));
        RegCloseKey(hk);
    }
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR lpCmdLine, int nShow) {
    (void)hInst; (void)hPrev; (void)lpCmdLine; (void)nShow;
    wchar_t dir[MAX_PATH] = {0};
    GetModuleFileNameW(NULL, dir, MAX_PATH);
    wchar_t *slash = wcsrchr(dir, L'\\');
    if (slash) *slash = L'\0';
    SetCurrentDirectoryW(dir);

    wchar_t p1[MAX_PATH], p2[MAX_PATH], ui[MAX_PATH], bat[MAX_PATH];
    swprintf(p1, MAX_PATH, L"%s\\PSP1_Recomp\\port\\build\\Release\\psp1.exe", dir);
    swprintf(p2, MAX_PATH, L"%s\\PSP2I_Recomp\\port\\build\\Release\\psp2i.exe", dir);
    swprintf(ui, MAX_PATH, L"%s\\PhantasyStarLauncherUI.exe", dir);
    swprintf(bat, MAX_PATH, L"%s\\build_launcher.bat", dir);

    set_high_perf_gpu(p1);
    set_high_perf_gpu(p2);

    if (GetFileAttributesW(ui) == INVALID_FILE_ATTRIBUTES && GetFileAttributesW(bat) != INVALID_FILE_ATTRIBUTES) {
        STARTUPINFOW si = { sizeof(si) };
        PROCESS_INFORMATION pi = {0};
        wchar_t cmd[] = L"cmd.exe /c build_launcher.bat";
        if (CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, dir, &si, &pi)) {
            WaitForSingleObject(pi.hProcess, 60000);
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
        }
    }

    if (GetFileAttributesW(ui) != INVALID_FILE_ATTRIBUTES) {
        STARTUPINFOW si = { sizeof(si) };
        PROCESS_INFORMATION pi = {0};
        if (CreateProcessW(ui, NULL, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi)) {
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
            return 0;
        }
    }

    MessageBoxW(NULL, L"Could not build or launch PhantasyStarLauncherUI.exe.\nEnsure .NET Framework 4.x is enabled and build_launcher.bat is in the same folder.", L"Phantasy Star Portable Launcher", MB_ICONERROR);
    return 1;
}