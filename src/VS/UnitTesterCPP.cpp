/*
 *    Example of using VFEObject.dll: load it and call VFEUpdateRomStatus.
 *    The DLL handles all COM initialization and registration.
 *
 *    Run it with the arcadeVFE test listener (VFEListener.ahk2), which
 *    announces romname and romstatus as they change. This program changes
 *    them every 4 seconds.
 */
#include <cstdio>
#include "VFEObject.h"
#include "VFEClient.h"

int main()
{
	// Loads the DLL, and then loads its functions into a VFEClient struct defined in VFEClient.h.
	// This struct is a convenience wrapper around GetProcAddress. It is not strictly necessary, 
    // but it makes the code cleaner.
	// Call vfe.UpdateRomStatus instead of VFEUpdateRomStatus.
    // Call vfe.Shutdown instead of VFEShutdown.
    VFEClient vfe;
    if (!vfe.LoadFunctions()) {
        printf("Could not load VFEObject.dll or its functions\n");
        return 1;
    }

    int exitCode = 1;
    if (vfe.UpdateRomStatus && vfe.Shutdown) {

        // This mandatory initialization call sets romname to empty, romstatus
        // to UNKNOWN (-1) and also registers the object so it can be seen by arcadeVFE
        // (or the test listener, VFEListener.ahk2).
        HRESULT hr = vfe.UpdateRomStatus(L"", RomStatuses::UNKNOWN);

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
			Sleep(4000); // wait 4 seconds between each change

			// This is the key function of the DLL: it updates the romname and romstatus values
			// and makes them visible to arcadeVFE (or the test listener, VFEListener.ahk2).
			// It should be called by the application whenever a game is started or stopped.
            hr = vfe.UpdateRomStatus(step.romname, step.romstatus);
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
        vfe.Shutdown();
    } else {
        printf("VFEObject.dll is missing an expected function\n");
    }

    return exitCode;
}
