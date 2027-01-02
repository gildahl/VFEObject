// This is a simple example of how to use the VFEObject.dll.The DLL handles all COM
// initialization and registration.

// Run this application with the test listener (VFEListener.ahk2), which will announce
// romname and romstatus as they change. 
// 
// Use this example with the listener to verify that the DLL is working correctly, and
// to see how to call the DLL's functions from your own application.

#include <cstdio>
#include "VFEObject.h"

int main()
{
	// Load the DLL. It must be in the same directory as this executable.
    HMODULE dll = LoadLibraryW(L"VFEObject.dll");
    if (!dll) {
        printf("Could not load VFEObject.dll (error %lu)\n", GetLastError());
        return 1;
    }

    // Get the addresses of the VFEUpdateRomStatus and VFEShutdown functions from
    // the loaded DLL and store them as pfn prefixed function pointers that can be called.
    auto pfnVFEUpdateRomStatus = reinterpret_cast<decltype(&VFEUpdateRomStatus)>(
        GetProcAddress(dll, "VFEUpdateRomStatus"));
    auto pfnVFEShutdown = reinterpret_cast<decltype(&VFEShutdown)>(
        GetProcAddress(dll, "VFEShutdown"));

    int exitCode = 1;
    if (pfnVFEUpdateRomStatus && pfnVFEShutdown) {

        // This mandatory initialization call sets romname to an empty string, romstatus
        // to UNKNOWN (-1) and also registers the object so it can be seen by arcadeVFE
        // (or its test listener, VFEListener.ahk2).
        HRESULT hr = pfnVFEUpdateRomStatus(L"", RomStatuses::UNKNOWN);

        // Specify a list of unit tests as romname and romstatus pairs.
        const struct { const wchar_t* romname; long romstatus; } steps[] = {
            { L"galaga",   RomStatuses::ON  },
            { L"galaga",   RomStatuses::OFF },
            { L"defender", RomStatuses::ON  },
            { L"defender", RomStatuses::OFF },
        };

        // Run the tests to simulate the application starting and stopping games.
        for (const auto& step : steps) {
            if (FAILED(hr)) break;
            Sleep(4000);

            // This is the key function of the DLL: it updates romname and romstatus values
            // and makes them visible to arcadeVFE (or its test listener, VFEListener.ahk2).
            // It should be called by the host application whenever a game is started or stopped.
            hr = pfnVFEUpdateRomStatus(step.romname, step.romstatus);
        }

        // We're done with the tests. So wait for user input before unregistering and exiting.
        if (SUCCEEDED(hr)) {
            MessageBoxW(nullptr, L"Click OK to unregister and exit.",
                        L"VFEObject example", MB_OK);
            exitCode = 0;
        } else {
            printf("VFEUpdateRomStatus failed: 0x%08lX\n", (unsigned long)hr);
        }

        // Unregister the object and stop the DLL's thread. Safe to call from any thread.
        pfnVFEShutdown();
    } else {
        printf("VFEObject.dll is missing an expected function\n");
    }

	// Unload the DLL and exit.
    FreeLibrary(dll);
    return exitCode;
}
