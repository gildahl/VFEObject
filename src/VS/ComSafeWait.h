#pragma once
#include <windows.h>

// Waits for `durationMs` milliseconds while pumping Windows/COM messages.
// Returns false if WM_QUIT arrived; the message is re-posted for the caller.
inline bool ComSafeWait(DWORD durationMs)
{
    const ULONGLONG startTick = GetTickCount64();

    while (true) {
        // 1. Drain any already-queued messages first
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                PostQuitMessage(static_cast<int>(msg.wParam));
                return false;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        // 2. Check if time is up
        const ULONGLONG elapsed = GetTickCount64() - startTick;
        if (elapsed >= durationMs) break;

        // 3. Wait for new messages (MWMO_INPUTAVAILABLE prevents missed messages)
        const DWORD waitResult = MsgWaitForMultipleObjectsEx(
            0, nullptr, static_cast<DWORD>(durationMs - elapsed),
            QS_ALLINPUT, MWMO_INPUTAVAILABLE);

        if (waitResult == WAIT_TIMEOUT || waitResult == WAIT_FAILED) break;
    }
    return true;
}
