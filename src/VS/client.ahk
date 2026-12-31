#Requires AutoHotkey v2.0
; Run while example.exe is showing its message box.
vfe := ComObjActive("{28d546ac-bf06-4375-9a59-27c25e009c68}")
MsgBox "romname = " vfe["romname"] "`nromstatus = " vfe["romstatus"]
