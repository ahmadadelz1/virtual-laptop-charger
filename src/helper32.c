// 32-bit helper: installs the matching global hook so 32-bit apps are covered too.
#include <windows.h>
#include "shared.h"
typedef BOOL (*FcInstall_t)(void);
typedef void (*FcRemove_t)(void);
int WINAPI wWinMain(HINSTANCE hi, HINSTANCE p, LPWSTR cmd, int show) {
    (void)hi; (void)p; (void)cmd; (void)show;
    wchar_t dir[MAX_PATH]; GetModuleFileNameW(NULL, dir, MAX_PATH); *wcsrchr(dir, L'\\') = 0;
    wchar_t dll[MAX_PATH]; wsprintfW(dll, L"%s\\VirtualLaptopChargerHook32.dll", dir);
    HMODULE m = LoadLibraryW(dll); if (!m) return 1;
    FcInstall_t inst = (FcInstall_t)GetProcAddress(m, "FcInstallHook");
    FcRemove_t  rem  = (FcRemove_t)GetProcAddress(m, "FcRemoveHook");
    if (!inst || !inst()) return 2;
    HANDLE quit = CreateEventW(NULL, TRUE, FALSE, FC_QUIT_EVENT);
    for (;;) {
        DWORD rc = MsgWaitForMultipleObjects(1, &quit, FALSE, INFINITE, QS_ALLINPUT);
        if (rc == WAIT_OBJECT_0) break;
        MSG msg; while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
    if (rem) rem();
    return 0;
}
