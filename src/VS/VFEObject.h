// VFEObject.h - public interface of VFEObject.dll
#pragma once
#include <windows.h>
#include <oleauto.h>

// {28D546AC-BF06-4375-9A59-27C25E009C68}
static const CLSID CLSID_VFEObject =
    { 0x28d546ac, 0xbf06, 0x4375, { 0x9a, 0x59, 0x27, 0xc2, 0x5e, 0x00, 0x9c, 0x68 } };

#ifdef VFEOBJECT_EXPORTS
  #define VFEAPI extern "C" __declspec(dllexport) HRESULT __stdcall
#else
  #define VFEAPI extern "C" __declspec(dllimport) HRESULT __stdcall
#endif

// Registers an AHK v2 compatible Map (keys "romname": string, "romstatus": integer)
// as the active COM object for CLSID_VFEObject. Call CoInitialize first.
// The object stays registered until UnregisterVFEObject (same thread) or process exit.
VFEAPI RegisterVFEObject(IDispatch* map);
VFEAPI UnregisterVFEObject(void);
