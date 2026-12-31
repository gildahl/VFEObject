// VFEMap.h - a C++ object that behaves like an AHK v2 Map with the keys
// "romname" and "romstatus": map["key"], map.Has("key"), map.Count.
// Keys are case-sensitive, as in AHK.
// map.Version goes up on every change. To read a matching pair: read Version,
// read both values, read Version again, and retry if it changed.
#pragma once
#include <windows.h>
#include <oleauto.h>
#include <string>

namespace RomStatuses {
    static constexpr int UNKNOWN = -1;
    static constexpr int OFF = 0;
    static constexpr int ON = 1;
}

class VFEMap final : public IDispatch
{
public:
    // Returns an object with a reference count of 1; call Release() when done.
    static VFEMap* Create(const wchar_t* romname, long romstatus)
    {
        return new VFEMap(romname, romstatus);
    }

    // Changes both values in one step.
    void PublishRomStatus(const wchar_t* romname, long romstatus)
    {
        std::wstring newName = romname ? romname : L"";   // allocate outside the lock
        AcquireSRWLockExclusive(&lock_);
        name_.swap(newName);
        status_ = romstatus;
        ++version_;
        ReleaseSRWLockExclusive(&lock_);
    }

    STDMETHODIMP QueryInterface(REFIID riid, void** ppv) override
    {
        if (!ppv) return E_POINTER;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IDispatch)) {
            *ppv = static_cast<IDispatch*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return InterlockedIncrement(&refs_); }
    STDMETHODIMP_(ULONG) Release() override
    {
        ULONG n = InterlockedDecrement(&refs_);
        if (!n) delete this;
        return n;
    }

    STDMETHODIMP GetTypeInfoCount(UINT* n) override { if (!n) return E_POINTER; *n = 0; return S_OK; }
    STDMETHODIMP GetTypeInfo(UINT, LCID, ITypeInfo**) override { return E_NOTIMPL; }

    STDMETHODIMP GetIDsOfNames(REFIID, LPOLESTR* names, UINT count, LCID, DISPID* ids) override
    {
        for (UINT i = 0; i < count; ++i) ids[i] = DISPID_UNKNOWN;
        if (count != 1) return DISP_E_UNKNOWNNAME;

        if      (!lstrcmpiW(names[0], L"Item"))  ids[0] = DISPID_VALUE;
        else if (!lstrcmpiW(names[0], L"Has"))   ids[0] = kHas;
        else if (!lstrcmpiW(names[0], L"Count")) ids[0] = kCount;
        else if (!lstrcmpiW(names[0], L"Version")) ids[0] = kVersion;
        else return DISP_E_UNKNOWNNAME;
        return S_OK;
    }

    STDMETHODIMP Invoke(DISPID id, REFIID, LCID, WORD flags, DISPPARAMS* p,
                        VARIANT* result, EXCEPINFO*, UINT*) override
    {
        if (!p) return E_POINTER;
        if (id == kCount) {
            if (p->cArgs != 0) return DISP_E_BADPARAMCOUNT;
            if (result) { result->vt = VT_I4; result->lVal = 2; }
            return S_OK;
        }
        if (id == kVersion) {
            if (p->cArgs != 0) return DISP_E_BADPARAMCOUNT;
            if (result) {
                AcquireSRWLockShared(&lock_);
                result->vt = VT_I4;
                result->lVal = version_;
                ReleaseSRWLockShared(&lock_);
            }
            return S_OK;
        }
        if (id != kHas && id != DISPID_VALUE) return DISP_E_MEMBERNOTFOUND;

        const bool put = (flags & (DISPATCH_PROPERTYPUT | DISPATCH_PROPERTYPUTREF)) != 0;
        if (p->cArgs != (put ? 2u : 1u)) return DISP_E_BADPARAMCOUNT;

        // Arguments arrive in reverse order: the key is last, a new value is first.
        VARIANT key; VariantInit(&key);
        HRESULT hr = VariantChangeType(&key, &p->rgvarg[p->cArgs - 1], 0, VT_BSTR);
        if (FAILED(hr)) return hr;
        const wchar_t* k = key.bstrVal ? key.bstrVal : L"";   // an empty BSTR may be null
        const bool isName   = wcscmp(k, L"romname") == 0;
        const bool isStatus = wcscmp(k, L"romstatus") == 0;
        VariantClear(&key);

        if (id == kHas) {
            if (result) { result->vt = VT_I4; result->lVal = isName || isStatus; }
            return S_OK;
        }
        if (!isName && !isStatus) return DISP_E_UNKNOWNNAME;

        if (put) {
            VARIANT v; VariantInit(&v);
            hr = VariantChangeType(&v, &p->rgvarg[0], 0, isName ? VT_BSTR : VT_I4);
            if (FAILED(hr)) return hr;
            AcquireSRWLockExclusive(&lock_);
            if (isName) name_.assign(v.bstrVal, SysStringLen(v.bstrVal));
            else        status_ = v.lVal;
            ++version_;
            ReleaseSRWLockExclusive(&lock_);
            VariantClear(&v);
        } else if (result) {
            AcquireSRWLockShared(&lock_);
            if (isName) {
                result->vt = VT_BSTR;
                result->bstrVal = SysAllocStringLen(name_.data(), (UINT)name_.size());
            } else {
                result->vt = VT_I4;
                result->lVal = status_;
            }
            ReleaseSRWLockShared(&lock_);
        }
        return S_OK;
    }

private:
    enum : DISPID { kHas = 1, kCount = 2, kVersion = 3 };
    VFEMap(const wchar_t* n, long s) : name_(n ? n : L""), status_(s) {}
    ~VFEMap() = default;

    LONG refs_ = 1;
    SRWLOCK lock_ = SRWLOCK_INIT;
    std::wstring name_;
    long status_;
    long version_ = 0;
};
