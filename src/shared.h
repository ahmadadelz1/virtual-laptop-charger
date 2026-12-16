#pragma once
#include <windows.h>
#define FC_MAPPING_NAME L"Local\\FakeChargerState_v6"
#define FC_MUTEX_NAME   L"Local\\FakeChargerApp_v6"
#define FC_QUIT_EVENT   L"Local\\FakeChargerQuit_v6"
typedef struct {
    volatile LONG enabled;
    volatile LONG hits;
    wchar_t target[260];   // reserved (global mode uses a built-in skip list in the hook)
} FC_STATE;
