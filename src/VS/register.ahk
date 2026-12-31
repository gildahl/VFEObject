#Requires AutoHotkey v2.0 64-bit
Persistent  ; keep running so the object stays available

; Load the DLL from the same folder as this script
dllPath := A_ScriptDir "\VFEObject.dll"
if !DllCall("LoadLibrary", "Str", dllPath, "Ptr")
    throw OSError(A_LastError, -1, dllPath)

; Keys are case-sensitive: use lowercase romname and romstatus
vfeMap := Map("romname", "galaga", "romstatus", 1)

; ObjPtr gives the map's IDispatch pointer
hr := DllCall("VFEObject\RegisterVFEObject", "Ptr", ObjPtr(vfeMap), "Int")
if (hr < 0) {
    MsgBox Format("RegisterVFEObject failed: 0x{:08X}", hr & 0xFFFFFFFF)
    ExitApp
}

; Unregister when the script exits (the callback must return 0 to allow exit)
OnExit((*) => (DllCall("VFEObject\UnregisterVFEObject", "Int"), 0))

; Read it back through COM, as another script would
vfe := ComObjActive("{28d546ac-bf06-4375-9a59-27c25e009c68}")
MsgBox "Registered: romname = " vfe["romname"] ", romstatus = " vfe["romstatus"]
