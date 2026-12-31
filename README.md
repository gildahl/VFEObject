# VFEObject
### A simple shared COM object for asynchronous interop with arcadeVFE

Description
===========
The **VFEObject** project implements a small COM object called **VFEMap** as a DLL (`VFEObject.dll`) that can be used by an emulator application to send asynchronous messages to [arcadeVFE](https://github.com/gildahl/arcadeVFE), informing it of when games are started and stopped.

Source code and working examples are provided in both C++ and AHK2.

VFEMap
======
The VFEMap object is a simple map consisting of two properties called `romname` (a string) and `romstatus` (an integer). 

* `romname` is the name of the game rom whose status is being reported (please set to "" on initialization).
* `romstatus` is the present status of the game identified by `romname`. This status should be updated anytime the game is started or stopped. It may have one of the following integer values:
  * `-1` : **UNKNOWN** - set on initialization (i.e. when `romname` is set to "").
  * `0` : **OFF** - set when a game identified by `romname` has been turned off.
  * `1` : **ON** - set when a game identified by `romname` has been turned on.

Operational Flow
================
<img width="500" alt="image" src="https://github.com/user-attachments/assets/72514214-b2f2-4da1-a137-851ed6dea0a2" />

Note that there are no sessions or handshaking between the host application and the target. Messages sent by the host application may be sent at will whether the target is known to be present or not.
   
Testing
=======
To test, download the release package and run `VFEListener.exe` (making sure VFEObject.dll is in the same folder). This application will run in the tray and will proxy for arcadeVFE while you are testing. When your application is running correctly, VFEListener will provide verbal announcements whenever `romname` or `romstatus` are updated. To close `VFEListener`, right-click on its icon and select `Exit`.

To ensure that `VFEListener` works prior to the implementation of your code, run either `example.exe` or `VFESender.exe` while `VFEListener` is running to execute a short set of unit tests of the application.  You should hear:

* **"Sender object not active. Waiting."** (on startup of VFEListener, with no other applications running)
* **"Sender object active. Listening."** (the first time example.exe or VFESender.exe start)
* **"initialization"**
* **"galaga, on"** (unit test 1)
* **"galaga, off"** (unit test 2)
* **"defender, on"** (unit test 3)
* **"defender, off"** (unit test 4)

Source Code
===========
The C++ source code for `example.exe` (example.cpp) or the AHK2 source code for `VFESender.exe` (VFESender.ahk2) may be studied as working examples.
