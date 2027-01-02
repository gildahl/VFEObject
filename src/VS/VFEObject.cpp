// VFEObject.dll - publishes romname/romstatus through the Running Object Table.
#define VFEOBJECT_EXPORTS
#include "VFEObject.h"
#include "VFEMap.h"
#include <new>

namespace {
// {28D546AC-BF06-4375-9A59-27C25E009C68}
// This is the CLSID of the COM object that is registered in the Running Object Table.
const CLSID CLSID_VFEObject =
    { 0x28d546ac, 0xbf06, 0x4375, { 0x9a, 0x59, 0x27, 0xc2, 0x5e, 0x00, 0x9c, 0x68 } };

SRWLOCK g_lock   = SRWLOCK_INIT;   // guards the three globals below
HANDLE  g_thread = nullptr;        // thread that owns the COM object
HANDLE  g_stop   = nullptr;        // signaled to end that thread
VFEMap* g_map    = nullptr;

struct Startup {
    VFEMap* map;
    HANDLE  ready;
    HANDLE  stop;
    HRESULT hr;
};

// Runs a single-threaded apartment: register, serve clients, revoke.
DWORD WINAPI ComThread(void* param)
{
    Startup* s = static_cast<Startup*>(param);
    VFEMap* map = s->map;
    HANDLE stop = s->stop;
    DWORD cookie = 0;

    const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    HRESULT hr = init;
    if (SUCCEEDED(hr))
        hr = RegisterActiveObject(map, CLSID_VFEObject, ACTIVEOBJECT_STRONG, &cookie);

    s->hr = hr;
    SetEvent(s->ready);  // s is invalid after this line

    if (SUCCEEDED(hr)) {
        // Calls from other processes arrive as window messages.
        while (MsgWaitForMultipleObjectsEx(1, &stop, INFINITE, QS_ALLINPUT,
                   MWMO_INPUTAVAILABLE) == WAIT_OBJECT_0 + 1) {
            MSG msg;
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }
        RevokeActiveObject(cookie, nullptr);
        std::ignore = CoDisconnectObject(map, 0);    // clients get an error from now on
    }
    if (SUCCEEDED(init)) CoUninitialize();
    return 0;
}

// Call with g_lock held.
HRESULT Start(const wchar_t* romname, long romstatus)
{
    // Keep the DLL loaded while its thread may be running, even if the
    // caller calls FreeLibrary without calling VFEShutdown.
    HMODULE self = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_PIN,
                            reinterpret_cast<LPCWSTR>(&ComThread), &self))
        return HRESULT_FROM_WIN32(GetLastError());

	// Create the shared map COM object and start the thread that owns it.
    VFEMap* map = VFEMap::Create(romname, romstatus);
    Startup s = { map, CreateEventW(nullptr, TRUE, FALSE, nullptr),
                  CreateEventW(nullptr, TRUE, FALSE, nullptr), E_FAIL };
    HANDLE thread = nullptr;
    HRESULT hr = S_OK;
    if (s.ready && s.stop)
        thread = CreateThread(nullptr, 0, ComThread, &s, 0, nullptr);

    if (!thread) {
        hr = HRESULT_FROM_WIN32(GetLastError());
    } else {
        WaitForSingleObject(s.ready, INFINITE);
        hr = s.hr;
        if (FAILED(hr)) {
            WaitForSingleObject(thread, INFINITE);
            CloseHandle(thread);
        }
    }

    if (s.ready) CloseHandle(s.ready);
    if (FAILED(hr)) {
        if (s.stop) CloseHandle(s.stop);
        map->Release();
        return hr;
    }
    g_thread = thread;
    g_stop = s.stop;
    g_map = map;
    return S_OK;
}
}

// This is the main function of this library.
// Updates the values and registers the COM object if needed. 
VFEAPI VFEUpdateRomStatus(const wchar_t* romname, long romstatus)
{
    HRESULT hr = S_OK;
    AcquireSRWLockExclusive(&g_lock);
    try {                          // no C++ exception may leave the DLL
        if (g_map) g_map->UpdateRomStatus(romname, romstatus);
        else       hr = Start(romname, romstatus);
    } catch (const std::bad_alloc&) {
        hr = E_OUTOFMEMORY;
    }
    ReleaseSRWLockExclusive(&g_lock);
    return hr;
}

// Unregisters the COM object and stops the thread.
// Safe to call from any thread.
VFEAPI VFEShutdown(void)
{
    AcquireSRWLockExclusive(&g_lock);
    HRESULT hr = S_FALSE;          // nothing was registered
    if (g_map) {
        SetEvent(g_stop);
        WaitForSingleObject(g_thread, INFINITE);
        CloseHandle(g_thread);
        CloseHandle(g_stop);
        g_map->Release();
        g_thread = g_stop = nullptr;
        g_map = nullptr;
        hr = S_OK;
    }
    ReleaseSRWLockExclusive(&g_lock);
    return hr;
}
