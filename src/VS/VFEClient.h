// VFEClient.h - loads VFEObject.dll and looks up its functions
#pragma once
#include "VFEObject.h"

struct VFEClient
{
    HMODULE dll = nullptr;
    decltype(&VFEUpdateRomStatus) UpdateRomStatus = nullptr;
    decltype(&VFEShutdown) Shutdown = nullptr;

    bool LoadFunctions()
    {
        dll = LoadLibraryW(L"VFEObject.dll");
        if (!dll) return false;

        UpdateRomStatus = reinterpret_cast<decltype(UpdateRomStatus)>(
            GetProcAddress(dll, "VFEUpdateRomStatus"));
        Shutdown = reinterpret_cast<decltype(Shutdown)>(
            GetProcAddress(dll, "VFEShutdown"));
        return UpdateRomStatus && Shutdown;
    }
};