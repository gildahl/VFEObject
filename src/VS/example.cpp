/*
 *    The example code below demonstrates how to use the VFEObject.dll COM object.
 *    It creates a VFEMap object, registers it with the COM runtime, and then
 *    changes the romname and romstatus properties every 4 seconds.
 * 
 *    This code is designed to be used with the arcadeVFE test listener (VFEListener.exe),
 *    which will connect to the COM object and verbally annunciate the values of 
 *    romname and romstatus as they change.
 */
#include <cstdio>
#include <thread>
#include "VFEObject.h"
#include "VFEMap.h"

// Waits for `durationMs` milliseconds while pumping Windows/COM messages.
void ComSafeWait(DWORD durationMs);

typedef HRESULT (__stdcall *RegisterFn)(IDispatch*);
typedef HRESULT (__stdcall *UnregisterFn)(void);

int main()
{
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) return 1;

    int exitCode = 1;
    HMODULE dll = LoadLibraryW(L"VFEObject.dll");
    if (dll) {
        auto reg   = reinterpret_cast<RegisterFn>(GetProcAddress(dll, "RegisterVFEObject"));
        auto unreg = reinterpret_cast<UnregisterFn>(GetProcAddress(dll, "UnregisterVFEObject"));
        if (reg && unreg) {
            VFEMap* map = VFEMap::Create(L"", RomStatuses::UNKNOWN);
            hr = reg(map);
            
            if (SUCCEEDED(hr)) {
                // Sleep for 500 milliseconds
                ComSafeWait(4000);

				map->SetRomName(L"galaga");
				map->SetRomStatus(RomStatuses::ON);

                ComSafeWait(4000);

                map->SetRomName(L"galaga");
                map->SetRomStatus(RomStatuses::OFF);

                ComSafeWait(4000);

                map->SetRomName(L"defender");
                map->SetRomStatus(RomStatuses::ON);

                ComSafeWait(4000);

                map->SetRomName(L"defender");
                map->SetRomStatus(RomStatuses::OFF);

                MessageBoxW(nullptr, L"Click OK to unregister and exit.",
                            L"VFEObject example", MB_OK);
                unreg();
                exitCode = 0;
            } else {
                printf("RegisterVFEObject failed: 0x%08lX\n", (unsigned long)hr);
            }
            map->Release();
        }
        FreeLibrary(dll);
    } else {
        printf("Could not load VFEObject.dll (error %lu)\n", GetLastError());
    }
    CoUninitialize();
    return exitCode;
}

// Waits for `durationMs` milliseconds while pumping Windows/COM messages.
inline void ComSafeWait(DWORD durationMs)
{
    ULONGLONG startTick = GetTickCount64();

    while (true) {
        // 1. Drain any already-queued messages FIRST
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) return;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        // 2. Check if time is up
        ULONGLONG elapsed = GetTickCount64() - startTick;
        if (elapsed >= durationMs) break;

        DWORD remaining = static_cast<DWORD>(durationMs - elapsed);

        // 3. Wait for new messages (MWMO_INPUTAVAILABLE prevents missed messages)
        DWORD waitResult = MsgWaitForMultipleObjectsEx(
            0, nullptr, remaining, QS_ALLINPUT, MWMO_INPUTAVAILABLE
        );

        if (waitResult == WAIT_TIMEOUT || waitResult == WAIT_FAILED) {
            break;
        }
    }
}
