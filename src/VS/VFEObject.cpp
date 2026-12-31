// VFEObject.dll - registers a Map object in the COM Running Object Table.
#define VFEOBJECT_EXPORTS
#include "VFEObject.h"

namespace {
SRWLOCK g_lock = SRWLOCK_INIT;
DWORD   g_cookie = 0;

// Reads map[key]. AHK v2 exposes Map's __Item as the default member (DISPID_VALUE).
HRESULT GetItem(IDispatch* map, const wchar_t* key, VARIANT* out)
{
    VARIANT arg;
    VariantInit(&arg);
    arg.vt = VT_BSTR;
    arg.bstrVal = SysAllocString(key);
    if (!arg.bstrVal) return E_OUTOFMEMORY;

    DISPPARAMS dp = { &arg, nullptr, 1, 0 };
    EXCEPINFO ex = {};
    VariantInit(out);
    HRESULT hr = map->Invoke(DISPID_VALUE, IID_NULL, LOCALE_USER_DEFAULT,
                             DISPATCH_PROPERTYGET, &dp, out, &ex, nullptr);
    SysFreeString(ex.bstrSource);
    SysFreeString(ex.bstrDescription);
    SysFreeString(ex.bstrHelpFile);
    VariantClear(&arg);
    return hr;
}

// Confirms that both fields exist and have the right types.
HRESULT Validate(IDispatch* map)
{
    VARIANT v;
    HRESULT hr = GetItem(map, L"romname", &v);
    if (FAILED(hr)) return hr;
    bool ok = v.vt == VT_BSTR;
    VariantClear(&v);
    if (!ok) return DISP_E_TYPEMISMATCH;

    hr = GetItem(map, L"romstatus", &v);
    if (FAILED(hr)) return hr;
    ok = v.vt == VT_I4 || v.vt == VT_I8;   // AHK uses I8 for large integers
    VariantClear(&v);
    return ok ? S_OK : DISP_E_TYPEMISMATCH;
}
}

VFEAPI RegisterVFEObject(IDispatch* map)
{
    if (!map) return E_POINTER;
    HRESULT hr = Validate(map);
    if (FAILED(hr)) return hr;

    AcquireSRWLockExclusive(&g_lock);
    DWORD cookie = 0;
    hr = RegisterActiveObject(map, CLSID_VFEObject, ACTIVEOBJECT_STRONG, &cookie);
    if (SUCCEEDED(hr)) {
        if (g_cookie) RevokeActiveObject(g_cookie, nullptr);   // replace old one
        g_cookie = cookie;
        hr = S_OK;
    }
    ReleaseSRWLockExclusive(&g_lock);
    return hr;
}

VFEAPI UnregisterVFEObject(void)
{
    AcquireSRWLockExclusive(&g_lock);
    HRESULT hr = S_FALSE;                     // nothing was registered
    if (g_cookie) {
        hr = RevokeActiveObject(g_cookie, nullptr);
        if (SUCCEEDED(hr)) g_cookie = 0;
    }
    ReleaseSRWLockExclusive(&g_lock);
    return hr;
}
