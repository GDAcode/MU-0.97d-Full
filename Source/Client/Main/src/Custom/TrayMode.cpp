// TrayMode.cpp - CUSTOM_TRAY_MODE (see TrayMode.h).
//
//   TrayModeWndProc   <- the WM_TRAY_MODE_MESSAGE case of Kayito's CWindow::MyWndProc + the F12 of its
//                        keyboard hook (CController, VK_F12 with GetForegroundWindow() == g_hWnd)
//   TrayModeToggle    <- CWindow::ToggleTrayMode
//   TrayModeShutdown  <- (new: Kayito leaves the icon if the game closes while in the tray)
//   TrayModeNotify    <- CWindow::ShowTrayNotify
#include "stdafx.h"

#include "Custom/Custom.h"

#ifdef CUSTOM_TRAY_MODE

#include <shellapi.h>
#include "Custom/TrayMode.h"

extern HINSTANCE g_hInst;

static bool g_bTrayIconShown = false;

// <- CWindow::ShowTrayNotify. Tip and balloon title: the window title (Kayito: the server's window
// name); balloon text "I'm Here", 5 s, as in Kayito. Icon: the game icon (resource 101).
static void TrayModeNotify(HWND hWnd, bool bShow)
{
    NOTIFYICONDATAA nid;

    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = hWnd;
    nid.uID = TRAY_MODE_ICON_ID;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_INFO;
    nid.uCallbackMessage = WM_TRAY_MODE_MESSAGE;
    nid.hIcon = LoadIconA(g_hInst, MAKEINTRESOURCEA(101));
    nid.dwInfoFlags = NIIF_INFO;
    nid.uTimeout = 5000;

    char szTitle[64];
    if (GetWindowTextA(hWnd, szTitle, sizeof(szTitle)) == 0)
    {
        lstrcpynA(szTitle, "MU", sizeof(szTitle));
    }
    lstrcpynA(nid.szInfo, "I'm Here", sizeof(nid.szInfo));
    lstrcpynA(nid.szInfoTitle, szTitle, sizeof(nid.szInfoTitle));
    lstrcpynA(nid.szTip, szTitle, sizeof(nid.szTip));

    Shell_NotifyIconA(bShow ? NIM_ADD : NIM_DELETE, &nid);
    g_bTrayIconShown = bShow;
}

void TrayModeToggle(HWND hWnd)
{
    if (IsWindowVisible(hWnd) == FALSE)
    {
        ShowWindow(hWnd, SW_SHOW);
        // Kayito only shows the window; here it is also brought to the front, so the click on the icon
        // gives the keyboard back to the game.
        SetForegroundWindow(hWnd);
        TrayModeNotify(hWnd, false);
    }
    else
    {
        ShowWindow(hWnd, SW_HIDE);
        TrayModeNotify(hWnd, true);
    }
}

void TrayModeShutdown(HWND hWnd)
{
    if (g_bTrayIconShown)
    {
        TrayModeNotify(hWnd, false);
    }
}

BOOL TrayModeWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* pResult)
{
    switch (msg)
    {
    case WM_KEYDOWN:
        // Kayito: VK_F12 in the keyboard hook, only with the game window in front. Here the message
        // only arrives with the window focused; the autorepeat (bit 30) does not toggle again.
        if (wParam == VK_F12 && (lParam & 0x40000000) == 0)
        {
            TrayModeToggle(hWnd);
            *pResult = 0;
            return TRUE;
        }
        break;

    case WM_TRAY_MODE_MESSAGE:
        // Kayito: WM_LBUTTONDOWN on the icon toggles (shows the window).
        if (lParam == WM_LBUTTONDOWN)
        {
            TrayModeToggle(hWnd);
        }
        *pResult = 0;
        return TRUE;

    case WM_DESTROY:
        TrayModeShutdown(hWnd);
        break;      // the original WM_DESTROY still runs
    }

    return FALSE;
}

#endif // CUSTOM_TRAY_MODE
