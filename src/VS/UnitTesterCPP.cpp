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
     // Note that CoInitializeEx must be called on the same thread that calls RegisterActiveObject.
     // The COM apartment model is single-threaded, so the COM runtime will not allow
	 // other threads to call into the registered object. If your application has already initialized COM
     // or WinRT, you can skip this initialization along with the failure check. Otherwise, call it before
     // RegisterVFEObject. If you need to call this from another thread, you must call CoInitializeEx on
     // that thread first, and then call RegisterVFEObject from that thread.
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
                    running = ComSafeWait(4000);  
                    if (!running) break;

                    //Set VFEMap to various test values separated by 4 second pauses.
                    map->PublishRomStatus(step.name, step.status);
                }

				//Wait here for user to click OK in the message box before unregistering and exiting.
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
