// Fake Charger - global hook DLL.
// Delivered into GUI apps by a global WH_GETMESSAGE hook. It fakes AC power in EVERY app
// EXCEPT Explorer, the widget's own processes, and known system/shell processes (so the
// Windows shell and critical processes are never touched). It PINS itself so it can never be
// unloaded mid-run (that dangling-unload was what crashed apps in v2.0), and every hook body
// validates its buffers and falls back to the real value, so it cannot corrupt a caller.
#include <windows.h>
#include "MinHook.h"
#include "shared.h"

typedef LONG (NTAPI *NtPowerInformation_t)(POWER_INFORMATION_LEVEL, PVOID, ULONG, PVOID, ULONG);
typedef BOOL (WINAPI *GetSystemPowerStatus_t)(LPSYSTEM_POWER_STATUS);
static NtPowerInformation_t   oNtPowerInformation;
static GetSystemPowerStatus_t oGetSystemPowerStatus;
static FC_STATE *g_state;
static HINSTANCE g_hinst;
static HHOOK     g_wh;
static volatile LONG g_inited;

// Processes we never patch: the shell and critical/system processes, plus our own.
static const wchar_t *kSkip[] = {
    L"explorer.exe", L"dwm.exe", L"winlogon.exe", L"wininit.exe", L"csrss.exe",
    L"services.exe", L"lsass.exe", L"smss.exe", L"svchost.exe", L"fontdrvhost.exe",
    L"sihost.exe", L"ctfmon.exe", L"taskmgr.exe", L"taskhostw.exe", L"conhost.exe",
    L"RuntimeBroker.exe", L"ShellExperienceHost.exe", L"ShellHost.exe",
    L"StartMenuExperienceHost.exe", L"SearchHost.exe", L"SearchApp.exe",
    L"TextInputHost.exe", L"ApplicationFrameHost.exe", L"SystemSettings.exe",
    L"LockApp.exe", L"dllhost.exe", L"spoolsv.exe", L"audiodg.exe",
    L"VirtualLaptopCharger.exe", L"VirtualLaptopChargerHelper32.exe",
    L"FakeCharger.exe", L"FakeChargerHelper32.exe", NULL
};
static int should_skip(const wchar_t *exe) {
    for (int i = 0; kSkip[i]; i++) if (!lstrcmpiW(exe, kSkip[i])) return 1;
    return 0;
}

static BOOL fake_on(void) {
    if (!g_state) return FALSE;
    InterlockedIncrement(&g_state->hits);
    return g_state->enabled != 0;
}
static BOOL WINAPI hkGetSystemPowerStatus(LPSYSTEM_POWER_STATUS s) {
    BOOL r = oGetSystemPowerStatus(s);
    if (r && s && fake_on()) {
        s->ACLineStatus = 1;
        if (s->BatteryFlag != 128 && s->BatteryFlag != 255 && s->BatteryLifePercent < 100) s->BatteryFlag |= 8;
        s->BatteryLifeTime = (DWORD)-1;
    }
    return r;
}
static LONG NTAPI hkNtPowerInformation(POWER_INFORMATION_LEVEL lvl, PVOID in, ULONG inLen, PVOID out, ULONG outLen) {
    LONG st = oNtPowerInformation(lvl, in, inLen, out, outLen);
    if (st >= 0 && out && fake_on() && lvl == SystemBatteryState && outLen >= sizeof(SYSTEM_BATTERY_STATE)) {
        SYSTEM_BATTERY_STATE *b = (SYSTEM_BATTERY_STATE *)out;
        b->AcOnLine = TRUE; b->Discharging = FALSE;
        if (b->BatteryPresent && b->RemainingCapacity < b->MaxCapacity) b->Charging = TRUE;
        b->EstimatedTime = (ULONG)-1;
    }
    return st;
}

static DWORD WINAPI init_thread(LPVOID p) {
    (void)p;
    if (InterlockedExchange(&g_inited, 1)) return 0;
    wchar_t path[MAX_PATH]; GetModuleFileNameW(NULL, path, MAX_PATH);
    wchar_t *base = wcsrchr(path, L'\\'); base = base ? base + 1 : path;
    if (should_skip(base)) return 0;                        // never patch shell/system/own
    HANDLE h = OpenFileMappingW(FILE_MAP_READ | FILE_MAP_WRITE, FALSE, FC_MAPPING_NAME);
    if (!h) return 1;                                       // widget not running -> stay inert
    g_state = (FC_STATE *)MapViewOfFile(h, FILE_MAP_READ | FILE_MAP_WRITE, 0, 0, sizeof(FC_STATE));
    if (!g_state) return 1;
    if (MH_Initialize() != MH_OK) return 1;
    MH_CreateHookApi(L"ntdll", "NtPowerInformation", (LPVOID)hkNtPowerInformation, (LPVOID *)&oNtPowerInformation);
    if (MH_CreateHookApi(L"kernelbase", "GetSystemPowerStatus", (LPVOID)hkGetSystemPowerStatus, (LPVOID *)&oGetSystemPowerStatus) != MH_OK)
        MH_CreateHookApi(L"kernel32", "GetSystemPowerStatus", (LPVOID)hkGetSystemPowerStatus, (LPVOID *)&oGetSystemPowerStatus);
    MH_EnableHook(MH_ALL_HOOKS);
    return 0;
}

__declspec(dllexport) LRESULT CALLBACK FcGetMsgProc(int code, WPARAM w, LPARAM l) { return CallNextHookEx(g_wh, code, w, l); }
__declspec(dllexport) BOOL FcInstallHook(void) { if (!g_wh) g_wh = SetWindowsHookExW(WH_GETMESSAGE, FcGetMsgProc, g_hinst, 0); return g_wh != NULL; }
__declspec(dllexport) void FcRemoveHook(void) { if (g_wh) { UnhookWindowsHookEx(g_wh); g_wh = NULL; } }

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r) {
    (void)r;
    if (reason == DLL_PROCESS_ATTACH) {
        g_hinst = h;
        DisableThreadLibraryCalls(h);
        HMODULE self = NULL;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCWSTR)&DllMain, &self);
        HANDLE t = CreateThread(NULL, 0, init_thread, NULL, 0, NULL);
        if (t) CloseHandle(t);
    }
    return TRUE;
}
