// ZoneUiGs.h: the GS "ZoneEmu" window (issue #115), on top of zoneui (ui/zoneui).
// Only with GS_UI_ZONEEMU (CMake option, on by default). Only the screen changes: the log file, the
// packets and the server logic stay as they are.

#ifndef ZONEUIGS_H
#define ZONEUIGS_H

#if (GS_UI_ZONEEMU == 1)

// In InitInstance, after CreateWindow and before ShowWindow.
void	ZoneGsAttach(HWND hWnd);
// At the start of WndProc. TRUE: handled the message (return *result).
BOOL	ZoneGsWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, LRESULT *result);
// On timer 100 (2 s), in place of LogTextPaint. Calls gObjViewportPaint in the footer strip.
// FALSE: the new window is not on and the timer keeps the old painting.
BOOL	ZoneGsTimerPaint(HWND hWnd);
// IDM_ABOUT: the drawn About of zoneui. FALSE: the new window is not on (use IDD_ABOUTBOX).
BOOL	ZoneGsAbout(HWND hWnd);

#endif

#endif
