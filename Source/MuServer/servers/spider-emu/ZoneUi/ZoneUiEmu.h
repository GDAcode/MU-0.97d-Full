// ZoneUiEmu.h: the "ZoneEmu" window (issue #115) in the EMU executables (DataServer, JoinServer and
// ConnectServer), on top of zoneui (ui/zoneui/zoneui.h), the same as the GameServer's.
//
// Only the screen changes. Network, database, packets and the log file stay as they were: the window
// list reads the same 50-line buffer TLog painted (TLog::CopyLinesSince), and TLog::Run
// stops painting (TLog::SetPaintOff). The window is the same, with the usual classes ("EMU DS",
// "EMU JS", "EMU CS"): it is subclassed, and whatever is not screen goes on to cApp's sWndProc.
//
// Build switch: ZONEEMU_UI (MSBuild property ZoneEmuUi, 1 by default in the .vcxproj files).
// With 0, none of this compiles and the old window comes back unchanged.
//
// In the .vcxproj files: ui/zoneui/zoneui.cpp as ClCompile (no PCH), ui/zoneui in the ClCompile include and
// the ResourceCompile one, #include "zoneui.rc2" at the end of Resource.rc and the icon in res/zoneemu.ico. The
// window classes do not change: they are how the GS sidebar finds the EMU windows. The zoneui
// kit (ui/zoneui/README.md) is generic: what belongs to the EMU stays here and in ZoneUiEmu.cpp.

#ifndef ZONEUIEMU_H
#define ZONEUIEMU_H

#if (ZONEEMU_UI == 1)

#include <winsock2.h>
#include <windows.h>
#include "zoneui.h"

enum ZoneEmuSelf
{
	ZEMU_DATASERVER		= 0,
	ZEMU_JOINSERVER		= 1,
	ZEMU_CONNECTSERVER	= 2,
};

// Fills up to 3 cards with the server data (the last one, "Status", is put by ZoneUiEmu).
// Called every second, on the window thread. The texts must last until return (use static).
typedef int (*ZoneEmuCardsFn)(ZuiCard * cards);

// Hooks up the new window (after CreateWindow and the menu). FALSE: keeps the old window.
BOOL		ZoneEmuAttach(HWND hWnd, int self, ZoneEmuCardsFn cards);
ZuiWindow *	ZoneEmuWindow();
// CMD_ABOUT: the drawn zoneui About (server name, copyrights and EMU credits).
// FALSE: the new window is not on (the MsgBox stays).
BOOL		ZoneEmuAbout();

// Language (zoneui: EN/PT/ES/VI button at the top). fn redoes what belongs to the executable and is not requested on every
// timer (e.g. the ConnectServer buttons); it is called after the common part.
typedef void (*ZoneEmuLangFn)();
void		ZoneEmuOnLanguage(ZoneEmuLangFn fn);
// Translation of the File (with exitCmd, if hasExit) and Help (with aboutCmd) menus, the same in all three.
void		ZoneEmuMenuFileHelp(BOOL hasExit, UINT exitCmd, UINT aboutCmd);
// Helpers for the cards.
void		ZoneEmuSpark(float * buf, int * count, int max, float value);
void		ZoneEmuThousands(wchar_t * out, size_t size, int value);

// One per executable, in each one's Sources/ZoneUi*.cpp (called in Main::Initialize).
void		ZoneUiDsAttach();
void		ZoneUiJsAttach();
void		ZoneUiCsAttach();

#endif

#endif
