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
#include "VFEObject.h"
#include "VFEMap.h"
#include "ComSafeWait.h"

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
                const struct { const wchar_t* name; long status; } steps[] = {
                    { L"galaga",   RomStatuses::ON  },
                    { L"galaga",   RomStatuses::OFF },
                    { L"defender", RomStatuses::ON  },
                    { L"defender", RomStatuses::OFF },
                };

                bool running = true;
                for (const auto& step : steps) {
                    running = ComSafeWait(4000);   // 4 seconds between changes
                    if (!running) break;
                    map->PublishRomStatus(step.name, step.status);
                }

                if (running) {
                    MessageBoxW(nullptr, L"Click OK to unregister and exit.",
                                L"VFEObject example", MB_OK);
                }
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
