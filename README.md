# VFEObject
### A simple COM object for asynchronous interop with arcadeVFE

Description
===========
The **VFEObject** project implements a small COM object called **VFEMap** as a DLL (`VFEObject.dll`) that can be used by emulator applications to send asynchronous messages to [arcadeVFE](https://github.com/gildahl/arcadeVFE), informing it of when games are started and stopped.

Source code and working examples are provided in both C++ and ahk2.

VFEMap
======
The VFEMap object is a simple map consisting of two properties called `romname` (a string) and `romstatus` (an integer). 

* `VFEMap["romname"]` is the name of the game rom whose status is being reported.
* `VFEMap["romstatus"]` is the status of the game rom. This status may have one of the following integer values:
  * `-1` : UNKNOWN - no game is currently in scope, such as at initialization. VFEMap["romname"] must be empty.
  * `0' : OFF - the game identified by VFEMap["romname"] has been turned off.
  * '1' : ON - the game identified by VFEMap["romname"] has been turned on.

Usage
=====
<img width="500" alt="image" src="https://github.com/user-attachments/assets/72514214-b2f2-4da1-a137-851ed6dea0a2" />

Platforms
=========

Usage
=====
At startup
1. CoInitializeEX 
2. Register

Contents
========
This repository consists of distributable DLL library and a three test executables, along with the source code.
1. VFEObject.dll : The main dll
2. example.exe 
