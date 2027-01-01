# VFEObject
### A simple shared COM object for asynchronous interop with arcadeVFE

Description
===========
This project implements a small COM object called **VFEMap** inside a DLL (`VFEObject.dll`). This map has two property fields: _romname_ and _romstatus_. When the map is registered by a host application using the DLL, it becomes visible to [arcadeVFE](https://github.com/gildahl/arcadeVFE), an AutoHotKey v.2 front-end application, which is able to read the values of these two fields dynamically (and asynchronously) as the host application changes them, thereby providing a means to inform **arcadeVFE** when games are being started and stopped.

TLDR
====
Despite the probably excessive amounts of detail below, you may only need to do the following to figure out how to integrate this:
1. Download the [release package](https://github.com/gildahl/VFEObject/releases) and unzip all files to the same folder. It doesn't matter where.
2. Run `VFEListener.exe` (it runs in the tray). You should hear it say, "Sender object not active. Waiting".
3. Run `UnitTesterCPP.exe`. If you hear further talking, the listener is working. Wait for the test to complete, then click on the button that appears to close.
4. Grab the VS C++ project files in [/src/VS](https://github.com/gildahl/VFEObject/tree/master/src/VS) and study the `UnitTesterCPP.cpp` souce code file to see how it works, then integrate that code into your emulator hosting application. If you need more information, see the remaining documentation below.
5. When you're all done, you can close `VFEListener` by right-clicking on it and selecting `Exit`.

Releases
========
The binaries provided in [Releases](https://github.com/gildahl/VFEObject/releases) include:
* `VFEObject.dll`: The dll library hosting the `VFEMap` object.
* `VFEListener.exe`: An AHK listener that proxies for **arcadeVFE** when testing applications that use VFEObject.dll.
* `UnitTestCPP.exe`: A C++ coded set of unit tests that can be heard by the listener, whose source code can be examined to learn how to implement `VFEObject` in a C++ application.
* `UnitTestAHK.exe`: An AHK coded set of unit tests that can be heard by the listener, whose source code can be examined to learn how to implement `VFEObject` in an AHK application. 

VFEMap - Use Case
================
**VFEMap** is a simple map object with two properties called `romname` (a string) and `romstatus` (an integer). These two properties should be updated by the host application anytime the emulator application using `VFEObject` starts or stops a game.

TO UPDATE, CALL:
* `map->PublishRomStatus(romname, romstatus);`

WHERE:
* `romname` is the name of the game rom whose status is being reported (please set to "" on initialization).
* `romstatus` is the new status of a game identified by `romname`. This status should be updated anytime a game is started or stopped. It may have one of the following integer values:
  * `-1` : **UNKNOWN** - set on initialization (i.e. when `romname` is set to "").
  * `0` : **OFF** - set when a game identified by `romname` has been turned off.
  * `1` : **ON** - set when a game identified by `romname` has been turned on.

Operational Flow
================
To utilize **VFEObject**, the hosting application must, at the time of initialization:
1. Call `CoInitializeEx()` to initialize a COM thread for the application. Note that this may not be necessary if the application already owns an initialized COM thread. See comments in the `UnitTestCPP.cpp` example code and API documentation below.
2. Load `VFEObject.dll`.
3. Use `VFEMap::Create()` to create a new `VFEMap` and initialize it to `romname = ""` and `romstatus = -1`.
4. Use `RegisterVFEObject(map)` to register the map object, allowing **arcadeVFE** (or the test listener, **VFEListener**) to see it.

Once this is done, all the application needs to do is to use `PublishRomStatus(romname, romstatus)`, as described above, whenever a game is started or stopped.

<img width="500" alt="image" src="https://github.com/user-attachments/assets/72514214-b2f2-4da1-a137-851ed6dea0a2" /></br>

>[!NOTE]
>_Note that there are no sessions or handshaking between the host application and the target. The host application may update the `VFEMap` at will, whether the target is attached to it or not; and it will not trigger side-effects or errors if the target application is not present._
   
Implementation and Testing
==========================
To prepare for implementation into an application, download the [release package](https://github.com/gildahl/VFEObject/releases) and run `VFEListener.exe` (making sure `VFEObject.dll` is in the same folder). This application will run in the tray and will act as a proxy for **arcadeVFE** while you are testing (_**arcadeVFE** is NOT needed for implementation or testing_). When your application is running correctly, VFEListener will provide verbal announcements whenever `romname` or `romstatus` are updated. This is how you will know that your application is working. To close VFEListener, right-click on its icon and select `Exit`.

To ensure that **VFEListener** works _prior_ to implementation of your code, run `UnitTesterCPP.exe` while VFEListener is running to execute a short series of test messages to the the listener. When you do, you should hear:

* **"Sender object not active. Waiting."** (on startup of **VFEListener**, with no other applications running)
* **"Sender object active. Listening."** (the first time **UnitTestCPP** starts)
* **"initialization"**
* **"galaga, on"** (unit test 1)
* **"galaga, off"** (unit test 2)
* **"defender, on"** (unit test 3)
* **"defender, off"** (unit test 4)

Full API Technical Reference for VFEObject
==========================================

## Overview

VFEObject shares a two-field map with other processes through the COM Running Object Table (ROT). The host creates the map and registers it. Clients such as AutoHotkey v2 look it up and call into the host, while the host is running.

| Item | Value |
| --- | --- |
| Binary | `VFEObject.dll` (64-bit) |
| Headers | `VFEObject.h`, `VFEMap.h`, `ComSafeWait.h` |
| CLSID (`CLSID_VFEObject`) | `{28d546ac-bf06-4375-9a59-27c25e009c68}` |
| Libraries | `ole32`, `oleaut32`, `uuid`; `user32` for the helper and example |

## Requirements

- Initialize COM on the calling thread before registering. If the application has already done so, don’t initialize it again.
- Register and unregister on the same long-lived thread.
- On a single-threaded apartment (STA) thread, keep processing messages, or client calls will stall.
- Run host and clients at the same privilege level.

## Exported functions

Both functions use `__stdcall`, have C linkage and return an `HRESULT`.

### RegisterVFEObject

```cpp
HRESULT RegisterVFEObject(IDispatch* map);
```

`map` is a `VFEMap`, an AutoHotkey v2 `Map`, or another `IDispatch` object whose default member returns a value for a key. It must hold a string `romname` and an integer `romstatus`. Keys are case-sensitive. Types are checked only at registration.

The ROT holds a strong reference to the object. A later successful call replaces the previous registration.

| Result | Meaning |
| --- | --- |
| `S_OK` | Registered |
| `E_POINTER` | `map` is null |
| `DISP_E_TYPEMISMATCH` | A field has the wrong type |
| `E_OUTOFMEMORY` | A string could not be allocated |
| Other failure | Returned by the map (for example, a missing key) or by `RegisterActiveObject` |

### UnregisterVFEObject

```cpp
HRESULT UnregisterVFEObject(void);
```

Removes the registration made by the DLL. Call it before unloading the DLL or calling `CoUninitialize`.

| Result | Meaning |
| --- | --- |
| `S_OK` | Unregistered |
| `S_FALSE` | Nothing was registered |
| Other failure | Returned by `RevokeActiveObject` |

## VFEMap class

`VFEMap` is a header-only `IDispatch` implementation for C++ hosts. It is compiled into your program and is not exported by the DLL.

| Member | Description |
| --- | --- |
| `static VFEMap* Create(const wchar_t* romname, long romstatus)` | Returns a new object with a reference count of 1. A null name becomes an empty string. |
| `void PublishRomStatus(const wchar_t* romname, long romstatus)` | Changes both values in one step and increments the version. |
| `AddRef()`, `Release()` | Standard COM reference counting. Call `Release` when done; never `delete` the object. |

`PublishRomStatus` and `Create` can throw `std::bad_alloc`.

### Status constants

| Constant | Value |
| --- | --- |
| `RomStatuses::UNKNOWN` | -1 |
| `RomStatuses::OFF` | 0 |
| `RomStatuses::ON` | 1 |

These are conventions. `VFEMap` does not restrict `romstatus` to them.

## Client interface

| AutoHotkey syntax | Access | Description |
| --- | --- | --- |
| `vfe["romname"]` | Read, write | ROM name |
| `vfe["romstatus"]` | Read, write | ROM status |
| `vfe.Has(key)` | Method | 1 if the key exists, otherwise 0 |
| `vfe.Count` | Read | Always 2 |
| `vfe.Version` | Read | Starts at 0 and increases on every change |

Reading or writing any other key fails with `DISP_E_UNKNOWNNAME`.

`Version` belongs to `VFEMap`. An AutoHotkey host must add its own `Version` property to its `Map` and increment it on each change.

### Reading a matching pair

The two values are read in separate calls, so check that nothing changed in between:

```autohotkey
vfe := ComObjActive("{28d546ac-bf06-4375-9a59-27c25e009c68}")
Loop {
    before := vfe.Version
    name := vfe["romname"]
    status := vfe["romstatus"]
} until (vfe.Version = before)
```

Calls fail once the host exits. Catch the error, drop the reference and look the object up again.

## Helper: ComSafeWait

```cpp
bool ComSafeWait(DWORD durationMs);
```

Waits while processing window and COM messages, for hosts with no message loop of their own. Returns `false` if `WM_QUIT` arrives, after posting it again for the caller. It is defined in `ComSafeWait.h`.

## C++ example

```cpp
#include <windows.h>
#include "VFEObject.h"
#include "VFEMap.h"
#include "ComSafeWait.h"

int main()
{
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return 1;

    HMODULE dll = LoadLibraryW(L"VFEObject.dll");
    if (dll) {
        auto reg = reinterpret_cast<decltype(&RegisterVFEObject)>(
            GetProcAddress(dll, "RegisterVFEObject"));
        auto unreg = reinterpret_cast<decltype(&UnregisterVFEObject)>(
            GetProcAddress(dll, "UnregisterVFEObject"));

        if (reg && unreg) {
            VFEMap* map = VFEMap::Create(L"galaga", RomStatuses::ON);
            if (SUCCEEDED(reg(map))) {
                ComSafeWait(30000);   // clients can connect for 30 seconds
                unreg();
            }
            map->Release();
        }
        FreeLibrary(dll);
    }
    CoUninitialize();
    return 0;
}
```

