// VFEObject.h - public interface of VFEObject.dll
//
// The DLL does all COM work on its own thread. The caller does not need to
// initialize COM, register anything, or pump messages.
#pragma once
#include <windows.h>

namespace RomStatuses {
    static constexpr long UNKNOWN = -1;
    static constexpr long OFF = 0;
    static constexpr long ON = 1;
}

#ifdef VFEOBJECT_EXPORTS
  #define VFEAPI extern "C" __declspec(dllexport) HRESULT __stdcall
#else
  #define VFEAPI extern "C" __declspec(dllimport) HRESULT __stdcall
#endif

// Publishes the values. The first call creates and registers the COM object
// {28D546AC-BF06-4375-9A59-27C25E009C68}; later calls update it.
// A null romname is treated as "". Safe to call from any thread, but not
// from DllMain.
VFEAPI VFEUpdateRomStatus(const wchar_t* romname, long romstatus);

// Optional, recommended before exit: unregisters the object and stops the
// DLL's thread. Returns S_FALSE if nothing was registered. A later call to
// VFEUpdateRomStatus registers again. Do not call from DllMain.
VFEAPI VFEShutdown(void);
