// Test target: shows what an app sees as the power source. Add "PowerCheck.exe" in the widget to test.
#include <windows.h>
#include <stdio.h>
#include <powrprof.h>
int main(void) {
    SetConsoleTitleW(L"FakeCharger PowerCheck");
    for (;;) {
        SYSTEM_POWER_STATUS s; GetSystemPowerStatus(&s);
        SYSTEM_BATTERY_STATE b = {0};
        CallNtPowerInformation(SystemBatteryState, NULL, 0, &b, sizeof b);
        printf("\rGetSystemPowerStatus: %-12s | CallNtPowerInformation: %-12s | Battery %3d%%   ",
               s.ACLineStatus == 1 ? "CHARGER ON" : s.ACLineStatus == 0 ? "on battery" : "unknown",
               b.AcOnLine ? "CHARGER ON" : "on battery", s.BatteryLifePercent);
        fflush(stdout);
        Sleep(1000);
    }
}
