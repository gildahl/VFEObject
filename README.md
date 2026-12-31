# VFEObject
### A simple shared COM object for asynchronous interop with arcadeVFE

Description
===========
The **VFEObject** project implements a small COM object called **VFEMap** in a DLL (`VFEObject.dll`) that can be used by an emulator application to publish asynchronous messages to [arcadeVFE](https://github.com/gildahl/arcadeVFE), informing it of when games are started and stopped.

Source code and working examples are provided in both C++ and AHK2.

VFEMap, Use Case
================
**VFEMap** is a simple map object consisting of two properties called `romname` (a string) and `romstatus` (an integer). These two properties should be updated anytime the emulator application starts or stops a game.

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
1. Call `CoInitializeEx()` to initialize a COM thread for the application. Note that this may not be necessary if the application already owns an initialized COM thread. See comments in the UnitTestCPP.cpp example code.
2. Load `VFEObject.dll`.
3. Use `VFEMap::Create()` to create a new `VFEMap` and initialize it to `romname = ""` and `romstatus = -1`.
4. Use `RegisterVFEObject(map)` to register the map object, allowing **arcadeVFE** (or the test listener, **VFEListener**) to see it.

Once this is done, all the application needs to do is to use `PublishRomStatus(romname, romstatus)`, as described above, whenever a game is started or stopped.

<img width="500" alt="image" src="https://github.com/user-attachments/assets/72514214-b2f2-4da1-a137-851ed6dea0a2" /></br>

>[!NOTE]
>_Note that there are no sessions or handshaking between the host application and the target. The host application may update the `VFEMap` at will, whether the target is attached to it or not; and it will not trigger side-effects or errors if the target application is not present._
   
Implementation and Testing
==========================
To prepare for implementation into an application, download the release package and run `VFEListener.exe` (making sure `VFEObject.dll` is in the same folder). This application will run in the tray and will act as a proxy for **arcadeVFE** while you are testing (_**arcadeVFE** is NOT needed for implementation or testing_). When your application is running correctly, VFEListener will provide verbal announcements whenever `romname` or `romstatus` are updated. This is how you will know that your application is working. To close VFEListener, right-click on its icon and select `Exit`.

To ensure that **VFEListener** works _prior_ to implementation of your code, run `UnitTesterCPP.exe` while VFEListener is running to execute a short series of test messages to the the listener.  You should hear:

* **"Sender object not active. Waiting."** (on startup of **VFEListener**, with no other applications running)
* **"Sender object active. Listening."** (the first time **UnitTestCPP** starts)
* **"initialization"**
* **"galaga, on"** (unit test 1)
* **"galaga, off"** (unit test 2)
* **"defender, on"** (unit test 3)
* **"defender, off"** (unit test 4)

Source Code
===========
The C++ source code for `UnitTesterCPP.exe` (`UnitTesterCPP.cpp`) should be studied as a working example of how to integrate `VFEObject` into a C++ application and use it.
