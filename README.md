# VFEObject
### A simple shared COM object for asynchronous interop with arcadeVFE

Description
===========
This project implements a small COM object in a dll that can be used to share game start and stop activity with **arcadeVFE**. This is accomplished using a function called `VFEUpdateRomStatus` that takes two parameters, _romname_ and _romstatus_, and shares them with **arcadeVFE** (or its test listener, **VFEListener**), thereby providing a simple means for applications using this dll to actively inform **arcadeVFE** (or **VFEListener**) when games are being started or stopped. Since the dll encapsulates all the COM logic, it can be implemented in the host application with just a small amount of clearly defined code.

TLDR
====
More detail is provided below, but you may only need to do the following to figure out how to integrate this into your application:
1. Download the [release package](https://github.com/gildahl/VFEObject/releases) and unzip all files to the same folder. It doesn't matter where.
2. Run `VFEListener.exe` (it runs in the tray). You should hear it say, "_Sender object not active. Waiting_".
3. Run `UnitTesterCPP.exe`. If you hear hear it talking through a few tests, the listener is working. Wait for the tests to complete, then click on the Ok button to close. Your test environment is now prepared.
4. Grab the VS C++ project files in [/src/VS](https://github.com/gildahl/VFEObject/tree/master/src/VS) and study the `UnitTesterCPP.cpp` source code file to see how it works, then integrate the necessary code into your application using the **VFEListener's** voice announcements to test. If you need more information, see the remaining documentation below.
5. When you're all done, you can close **VFEListener** by right-clicking on it in the tray and selecting `Exit`.

Releases
========
The binaries provided in [Releases](https://github.com/gildahl/VFEObject/releases) include:
* `VFEObject.dll`: The COM library used to communicate romname and romstatus to **arcadeVFE**.
* `VFEListener.exe`: An AHK listener that proxies for **arcadeVFE** while testing applications that use VFEObject.dll.
* `UnitTestCPP.exe`: A C++ coded set of unit tests that can be heard by the listener, whose source code can be used to learn how to implement `VFEObject` in a C++ application.
* `UnitTestAHK.exe`: An alternative version of the unit tester written in AHK v.2. 

Usage 
=====
TO INITIALIZE, CALL:
* ```VFEUpdateRomStatus("", -1);```

TO UPDATE A GAME'S STATUS, CALL:
* ```VFEUpdateRomStatus( romname, romstatus );``` 

WHERE:
* `romname` is the name of the game rom whose status is being reported (such as "_galaga_"), and
* `romstatus` is the new status of a game identified by `romname`. This status should be updated anytime a game is started or stopped. It may have one of the following integer values:

  * `1` : **ON** - set when a game identified by `romname` has been turned on.
  * `0` : **OFF** - set when a game identified by `romname` has been turned off.
  * `-1` : **UNKNOWN** - only used at initialization.

>[!NOTE]
> * _Note that there are no sessions or handshaking between the host application and the target. The host application may call the update function at any time, whether the target is attached to it or not; and it will not trigger side-effects or errors if the target application is not present._</br></br>
 _For example try running UnitTesterCPP.exe without the listener, and you'll see that it doesn't care. Or running UnitTesterCPP.exe first, and then the listener, and you'll see that it starts announcing the tests already in progress. They are fully independent._

Implementation and Testing
==========================
To prepare for implementation into an application like ATC, download the [release package](https://github.com/gildahl/VFEObject/releases) and run `VFEListener.exe` (making sure `VFEObject.dll` is in the same folder). This application will run in the tray and will act as a proxy for **arcadeVFE** while you are testing (_**arcadeVFE** is NOT needed for testing_). When your application is running correctly, **VFEListener** will provide verbal announcements whenever `romname` or `romstatus` are updated. This is how you will know that your application is working. To close **VFEListener**, right-click on its icon and select `Exit`.

To ensure that **VFEListener** works _prior_ to implementation of your code, run `UnitTesterCPP.exe` while VFEListener is running to execute a short series of test messages to the the listener. When you do, you should hear:

* **"Sender object not active. Waiting."** (on startup of **VFEListener**, with no other applications running)
* **"Sender object active. Listening."** (the first time **UnitTestCPP** starts)
* **"initialization"**
* **"galaga, on"** (unit test 1)
* **"galaga, off"** (unit test 2)
* **"defender, on"** (unit test 3)
* **"defender, off"** (unit test 4)

Full API Technical Reference for VFEObject.dll
==============================================
For 64-bit Windows programs that publish a ROM name and status to other processes.

## Overview

VFEObject.dll publishes two values, `romname` and `romstatus`, through a COM object in the Windows Running Object Table. The DLL handles COM initialization, registration and message processing on its own thread. The program that loads it needs none of these.

The DLL is built for x64 only, so the loading program must be 64-bit. The public declarations are in `VFEObject.h`.

## How it works with VFEListener (a mock for arcadeVFE during testing)

<img width="600" alt="chart-80cfb327ff93339b" src="https://github.com/user-attachments/assets/2b027701-1e35-49b1-92e8-6f5d3069fbf2" />

The Running Object Table is only used to find the object. Reads then go to the DLL’s thread in the publisher process.

## Status values

| Constant (`RomStatuses`) | Value | Meaning |
| --- | --- | --- |
| `UNKNOWN` | -1 | Initializing or not yet known |
| `OFF` | 0 | Off |
| `ON` | 1 | On |

The DLL does not check the range of `romstatus`.

## VFEUpdateRomStatus

```cpp
HRESULT __stdcall VFEUpdateRomStatus(const wchar_t* romname, long romstatus);
```

Publishes both values in one step. The first call creates and registers the object. Later calls update it.

| Parameter | Type | Description |
| --- | --- | --- |
| `romname` | `const wchar_t*` | Null-terminated UTF-16 string. The DLL copies it. A null pointer is treated as an empty string. |
| `romstatus` | `long` (32-bit) | One of the status values above. |

**Returns**

| Result | Meaning |
| --- | --- |
| `S_OK` | The values were published. |
| `E_OUTOFMEMORY` | Memory allocation failed. |
| Other failure code | Starting the thread, initializing COM or registering the object failed. The next call tries again. |

Test the result with `SUCCEEDED` or `FAILED`.

## VFEShutdown

```cpp
HRESULT __stdcall VFEShutdown(void);
```

Unregisters the object, disconnects clients and stops the DLL’s thread. Call it before your program exits. A later call to `VFEUpdateRomStatus` registers a new object.

| Result | Meaning |
| --- | --- |
| `S_OK` | The object was shut down. |
| `S_FALSE` | Nothing was registered. |

If a program exits without calling it, clients may briefly see a leftover registration.

## Usage rules

- Both functions can be called from any thread. Calls are serialized inside the DLL.
- Do not call either function from `DllMain`, because it can deadlock.
- After the first `VFEUpdateRomStatus` call, the DLL stays loaded until the process ends, even if you call `FreeLibrary`.

## Calling from C++

```cpp
#include <cstdio>
#include "VFEObject.h"

int main()
{
    HMODULE dll = LoadLibraryW(L"VFEObject.dll");
    if (!dll) return 1;

    auto update = reinterpret_cast<decltype(&VFEUpdateRomStatus)>(
        GetProcAddress(dll, "VFEUpdateRomStatus"));
    auto shutdown = reinterpret_cast<decltype(&VFEShutdown)>(
        GetProcAddress(dll, "VFEShutdown"));
    if (!update || !shutdown) return 1;

    HRESULT hr = update(L"galaga", RomStatuses::ON);
    if (FAILED(hr)) printf("Failed: 0x%08lX\n", (unsigned long)hr);

    Sleep(4000);    // give clients time to read
    shutdown();
    return 0;
}
```

## Calling from AutoHotkey v2

```autohotkey
#Requires AutoHotkey v2.0 64-bit

if !DllCall("LoadLibrary", "Str", A_ScriptDir "\VFEObject.dll", "Ptr")
    throw OSError()

hr := DllCall("VFEObject\VFEUpdateRomStatus", "WStr", "galaga", "Int", 1, "Int")
if (hr < 0)
    MsgBox Format("Failed: 0x{:08X}", hr & 0xFFFFFFFF)

Sleep 4000    ; give clients time to read
DllCall("VFEObject\VFEShutdown", "Int")
```

## Reading the values from a client

The object’s CLSID is `{28D546AC-BF06-4375-9A59-27C25E009C68}`. It implements `IDispatch` and behaves like a small AutoHotkey v2 `Map`.

| Member | Description |
| --- | --- |
| `obj["romname"]` | The ROM name (string). |
| `obj["romstatus"]` | The status (32-bit integer). |
| `obj.Has(key)` | 1 if the key exists, otherwise 0. |
| `obj.Count` | Always 2. |
| `obj.Version` | Starts at 0 for each new object and goes up on every update, even if the values are the same. |

Keys are case-sensitive. Clients can also assign to the two keys, which changes the shared values and increases `Version`.

To read a matching pair, read `Version`, read both values, then read `Version` again. Retry if it changed.

```autohotkey
vfe := ComObjActive("{28D546AC-BF06-4375-9A59-27C25E009C68}")
Loop {
    before := vfe.Version
    name := vfe["romname"]
    status := vfe["romstatus"]
} until (vfe.Version = before)
```

`ComObjActive` throws an error when no object is registered. Reads fail after the publisher shuts down, so release the reference and connect again.

## Limitations

- The publisher and clients should run at the same privilege level (both elevated or both not).
- Use one publishing process at a time. With several, which object a client receives is not defined.
