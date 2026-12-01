// Copyright (C) 2026 ZoneDev. All rights reserved. For internal use by the ZoneDev team only; do not redistribute outside of it.
// zoneui.h: a modern server window (sidebar, cards, searchable log, owner-drawn menu,
// About) on top of an existing Win32 window. Standalone kit: see README.md.
//
// C++ Win32 library: GDI+ for what needs antialiasing (corners, symbol, sparkline) and GDI
// for the rest (ClearType text, fills). Creates no host thread or timer: the user calls
// ZuiInvalidate on the timer it already has, and the window redraws into a double buffer (no flicker). Does not touch the
// user's logic: menus keep sending the same WM_COMMAND, with the same IDs.
//
// How to use (step by step and full example in README.md and in exemplo/):
//
//   1. In the exe's .rc, at the end of the file:   #include "zoneui.rc2"
//      (puts the fonts as RCDATA; the zoneui directory must be in the rc include path).
//      The ready-made icon is in res/zoneemu.ico (16/32/48/256).
//   2. Optional, before ZuiAttach: ZuiSetTheme (colors, brand, symbol) and ZuiSetStrings (texts).
//   3. After CreateWindow and before ShowWindow:
//          ZuiInit(hInstance);                   // GDI+ and the embedded fonts
//          ZuiConfig cfg; ZuiConfigDefaults(&cfg); cfg.subtitle = L"..."; ...
//          g_zui = ZuiAttach(hWnd, &cfg);         // the window's HMENU becomes the drawn menu bar
//   4. At the start of WndProc:
//          LRESULT r; if( ZuiHandleMessage(g_zui, hWnd, msg, wParam, lParam, &r) ) return r;
//      Only consumes what belongs to the screen (painting, mouse, resizing, search keyboard). WM_COMMAND,
//      WM_TIMER, WM_CLOSE, WM_DESTROY and the function keys keep going to WndProc.
//   5. On the existing timer: update the data (ZuiSetServers, ZuiSetCards, ZuiSetFooter,
//      ZuiLogAdd...) and call ZuiInvalidate(g_zui).
//
// All text is UTF-16 (wchar_t), copied internally: the caller may free the buffer afterwards.
// ZuiLogAddA converts from a code page (e.g.: 949 for Korean). Works in MBCS or Unicode exes (only
// calls the Windows W functions) and compiles in VS2022 (v143) as C++14, Win32 or x64. If the .cpp
// goes into a .vcxproj that uses a precompiled header, mark zoneui.cpp as
// "Not Using Precompiled Headers".
//
// Not thread-safe: call everything from the window's thread.

#ifndef ZONEUI_H
#define ZONEUI_H

#include <windows.h>

#define ZUI_VERSION		3		// 3: host area (ZuiSetContent) and sidebar item by command (ZuiServerItem.cmd)

// State of a server or connection. Never by color alone: the sidebar writes the status text
// (ZuiServerItem.status) and draws a filled dot (up) or a ring (down).
enum ZuiState
{
	ZUI_STATE_NONE	= 0,	// no data or not used: dimmed text, no dot
	ZUI_STATE_ON	= 1,	// verde
	ZUI_STATE_OFF	= 2,	// amber
};

// Type of a log line: changes the color and the icon next to the time (circle, triangle, diamond).
enum ZuiLogKind
{
	ZUI_LOG_NORMAL	= 0,
	ZUI_LOG_ERROR	= 1,
	ZUI_LOG_WARNING	= 2,
	ZUI_LOG_EVENT	= 3,
};

//----------------------------------------------------------------------------
// Theme: brand, colors, symbol, icon and fonts. Applies to the whole process (all windows, the
// dropdown menu and About). The default (ZuiThemeDefaults) is the ZoneEmu look: Marine sidebar,
// Graphite main area, Blue accent.
//----------------------------------------------------------------------------

enum ZuiSymbolKind
{
	ZUI_SYMBOL_VECTOR	= 0,	// polygons (symbolPolys; NULL: the 4 ZoneDev parallelograms)
	ZUI_SYMBOL_IMAGE	= 1,	// image (PNG, JPG, BMP...) from a host resource or from a file
	ZUI_SYMBOL_NONE		= 2,	// no symbol: the mark is just the text
};

struct ZuiTheme
{
	// Brand: brandLeft in white followed by brandRight in color brandAccent ("Zone" + "Emu").
	const wchar_t *	brandLeft;
	const wchar_t *	brandRight;

	// Sidebar (Marine)
	COLORREF		sidebar;		// #083575 background
	COLORREF		sideActive;		// #0F4593 current window item
	COLORREF		sideHover;		// #0C3D84 item sob o mouse
	COLORREF		sideCard;		// #0A3C83 footer card
	COLORREF		sideText;		// #DCE6F5 server name
	COLORREF		sideMuted;		// #B9CDEB caption, subitems
	COLORREF		sideCardText;	// #C7D8F2 footer text
	COLORREF		sideLine;		// #2A5BA3 subitem line, About outlines
	COLORREF		brandAccent;	// #7DB4F5 segunda parte da marca
	COLORREF		textStrong;		// #FFFFFF first part of the brand, current item, footer value

	// Main area (Graphite) and surfaces
	COLORREF		bg;				// #1B1F28 background
	COLORREF		dot;			// #2E3442 top dot grid
	COLORREF		border;			// #2E3442 borders and dividers
	COLORREF		shape;			// #3A4560 top parallelograms
	COLORREF		card;			// #232833 cards, buttons, dropdown menu
	COLORREF		cardHover;		// #2B3140
	COLORREF		cardBorder;		// #333A48
	COLORREF		btnBorder;		// #3A4152
	COLORREF		btnBorderHot;	// #566079
	COLORREF		logBg;			// #171A22 log panel, menu bar, title bar
	COLORREF		scroll;			// #3A4152 scrollbar

	// Azul (accent)
	COLORREF		accent;			// #4894EF primary button, focus, sparkline, vector symbol
	COLORREF		accentHover;	// #62A3F2
	COLORREF		primaryText;	// #0B1A33 text on the primary button
	COLORREF		pillOnBg;		// #1D2D47 active filter, log and menu selection
	COLORREF		pillOnText;		// #CFE2FB

	// Text
	COLORREF		text;			// #EEF1F6 titles and values
	COLORREF		subtext;		// #A9B1C1 subtitle, labels
	COLORREF		time;			// #7F889A hora do log, desativado, placeholder
	COLORREF		logText;		// #CDD3DE normal log line

	// States
	COLORREF		error;			// #F5A3A3
	COLORREF		warning;		// #F0C987 also the sidebar "off"
	COLORREF		event;			// #8DBDF6
	COLORREF		okText;			// #9FE3C1 "on" text, copy notice
	COLORREF		okDot;			// #3FC98A "on" dot

	// Brand symbol
	int				symbolKind;		// ZuiSymbolKind
	COLORREF		symbolColor;	// vector symbol color (#4894EF)
	const float *	symbolPolys;	// VECTOR: quadrilaterals, 8 floats each (x0,y0 .. x3,y3); NULL: the ZoneDev one
	int				symbolPolyCount;
	float			symbolBoxW;		// polygon box (the symbol is scaled into it, without distortion)
	float			symbolBoxH;
	HINSTANCE		symbolResInst;	// resource IMAGE: module, name/ID and type (NULL: RT_RCDATA)
	const wchar_t *	symbolResName;	//   use MAKEINTRESOURCEW(id) for a numeric ID
	const wchar_t *	symbolResType;
	const wchar_t *	symbolFile;		// file IMAGE (used if symbolResName is NULL)

	// Window icon (WM_SETICON in ZuiAttach). NULL: the host window class icon stays.
	HICON			icon;			// grande (32 px)
	HICON			iconSmall;		// pequeno (16 px; NULL: usa o grande)

	// Outlined parallelograms in the top corner and in the About strip (TRUE by default).
	BOOL			headerShapes;

	// Fonts (GDI family name). NULL: the embedded one (zoneui.rc2) or, without it, Segoe UI / Consolas.
	const wchar_t *	fontBrand;		// marca (Poppins SemiBold)
	const wchar_t *	fontUi;			// text (IBM Plex Sans)
	const wchar_t *	fontUiSemibold;	// titles and buttons (IBM Plex Sans SmBld)
	const wchar_t *	fontMono;		// log and highlighted numbers (JetBrains Mono)
	const wchar_t *	fontCjk;		// hangul/CJK no log (Malgun Gothic)
};

// Fills with the ZoneEmu look (the default).
void		ZuiThemeDefaults(ZuiTheme *theme);
// Changes the theme (copies everything, including texts). May be called before ZuiInit or with windows
// open: they redraw with the new theme. NULL reverts to the default.
void		ZuiSetTheme(const ZuiTheme *theme);
// The theme in use (to read and change a single field: ZuiTheme t = *ZuiGetTheme(); ...; ZuiSetTheme(&t)).
const ZuiTheme *ZuiGetTheme();

//----------------------------------------------------------------------------
// Interface texts. The default is the current language's (ZuiSetLanguage; English if nothing is chosen).
// Those with "%d" get the number in place of the "%d"
// (simple text replacement, not printf: another "%" is safe). Whole process, like the
// theme; call before ZuiAttach so the ZuiConfig defaults come out in the new language.
//----------------------------------------------------------------------------

struct ZuiStrings
{
	// ZuiConfig defaults
	const wchar_t *	navCaption;			// "SERVERS"
	const wchar_t *	title;				// "Overview"
	const wchar_t *	logTitle;			// "Log"
	// Log
	const wchar_t *	filterAll;			// "All"
	const wchar_t *	filterErrors;		// "Errors %d"
	const wchar_t *	filterWarnings;		// "Warnings %d"
	const wchar_t *	searchPlaceholder;	// "Search the log"
	const wchar_t *	logEmpty;			// "No log lines yet."
	const wchar_t *	logNoMatch;			// "Nothing matches this filter."
	const wchar_t *	toEndOne;			// "Go to end · 1 new line"
	const wchar_t *	toEndMany;			// "Go to end · %d new lines"
	const wchar_t *	copiedOne;			// "1 line copied"
	const wchar_t *	copiedMany;			// "%d lines copied"
	// Log context menu (the "\t" separates the shortcut, right-aligned)
	const wchar_t *	ctxCopyLine;		// "Copy line"
	const wchar_t *	ctxCopySelected;	// "Copy selected (%d)\tCtrl+C"
	const wchar_t *	ctxCopyVisibleOne;	// "Copy everything visible (1 line)"
	const wchar_t *	ctxCopyVisibleMany;	// "Copy everything visible (%d lines)"
	const wchar_t *	ctxCopySearchOne;	// "Copy current search (1 line)"
	const wchar_t *	ctxCopySearchMany;	// "Copy current search (%d lines)"
	const wchar_t *	ctxSelectAll;		// "Select all\tCtrl+A"
	const wchar_t *	ctxClearSelection;	// "Clear selection\tEsc"
	// About
	const wchar_t *	aboutCredits;		// "Credits" (when ZuiAboutInfo.creditsTitle is NULL)
	const wchar_t *	aboutCopied;		// "Copied to clipboard"
	const wchar_t *	aboutOk;			// "OK"
	const wchar_t *	aboutWindowTitle;	// "About" (popup window title, seen only by automation)
};

void		ZuiStringsDefaults(ZuiStrings *strings);
// Copies everything. NULL field: keeps the current language default. NULL goes back to the default. ZuiSetLanguage resets
// the texts to the new language default.
void		ZuiSetStrings(const ZuiStrings *strings);

//----------------------------------------------------------------------------
// Window
//----------------------------------------------------------------------------

struct ZuiWindow;	// opaque: one per window

struct ZuiConfig
{
	const wchar_t *	brandLeft;		// NULL: o do tema ("Zone", branco)
	const wchar_t *	brandRight;		// NULL: the theme's ("Emu", color brandAccent)
	const wchar_t *	navCaption;		// server list caption: "4 SERVERS"
	const wchar_t *	title;			// large title of the main area: "Overview"
	const wchar_t *	subtitle;		// line above the title: "GameServer · port 55901"
	const wchar_t *	logTitle;		// "Log"
	BOOL			detachMenu;		// TRUE: removes the HMENU from the window and draws it as a dark bar
	int				minWidth;		// minimum window size (client area), in px
	int				minHeight;
	int				collapseBelow;	// client width below which the sidebar collapses
	int				initialWidth;	// initial client area size (0: leave as is)
	int				initialHeight;
	BOOL			showLanguage;	// TRUE (default): language button (EN/PT/ES/VI) to the right of the top buttons
	// Corner of the monitor work area's 2x2 grid (0 top left, 1 top right, 2 bottom
	// left, 3 bottom right) the window snaps to right after appearing, like Windows'
	// "Snap" (without the invisible border). -1 (default): leaves it alone. On a monitor where the quarter
	// is smaller than minWidth x minHeight, the minimum drops to the quarter. In ZoneUi.ini, Tile=0 disables,
	// TileSlot=n changes the corner and TileArea=left,top,right,bottom changes the grid area.
	int				tileSlot;
};

// Sidebar item. level 0 is a server; level 1 is a subitem of the server above (e.g.:
// the connections of a DataServer).
struct ZuiServerItem
{
	const wchar_t *	name;			// "DataServer"
	const wchar_t *	status;			// right-side text: "12 on", "on", "55906 off"... (NULL: nothing)
	int				state;			// ZuiState
	int				level;			// 0 or 1
	BOOL			current;		// the current window (stays highlighted and is not clickable)
	const wchar_t *	wndClass;		// click: FindWindow(wndClass, wndTitle) and brings it to the front.
	const wchar_t *	wndTitle;		// Both NULL (and cmd 0): the item is not clickable.
	UINT			cmd;			// (version 3) != 0: the click sends WM_COMMAND(cmd) to the window itself, in the
									// place of FindWindow. For navigating between host screens; the item of the
									// current screen goes with current TRUE.
};

// Card in the main area (up to ZUI_MAX_CARDS, side by side).
#define ZUI_MAX_CARDS	4
struct ZuiCard
{
	const wchar_t *	label;			// "Players online"
	const wchar_t *	value;			// large value: "12"
	const wchar_t *	accent;			// optional, after the value, in blue mono: "05:00"
	BOOL			smallValue;		// TRUE: value at 22 px (text) instead of 34 px (number)
	const float *	spark;			// optional: sparkline series (oldest first)
	int				sparkCount;
};

// Top button, right of the title. With popup != NULL opens that submenu in the library's drawn
// menu (which sends the normal WM_COMMAND); otherwise sends WM_COMMAND(cmd).
struct ZuiAction
{
	const wchar_t *	label;
	UINT			cmd;
	HMENU			popup;
	BOOL			primary;		// solid blue (one per screen)
};

// Starts GDI+ and registers the embedded fonts (RCDATA of zoneui.rc2 in hResInst). Without the fonts,
// uses Segoe UI and Consolas. Can be called more than once.
BOOL		ZuiInit(HINSTANCE hResInst);
void		ZuiShutdown();

void		ZuiConfigDefaults(ZuiConfig *cfg);
ZuiWindow *	ZuiAttach(HWND hWnd, const ZuiConfig *cfg);
// Call at the start of WndProc. TRUE: the message was handled and *result has the return value.
BOOL		ZuiHandleMessage(ZuiWindow *w, HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, LRESULT *result);
// Redraws (asynchronous, via WM_PAINT). Call in the timer, after updating the data.
void		ZuiInvalidate(ZuiWindow *w);

void		ZuiSetSubtitle(ZuiWindow *w, const wchar_t *subtitle);
void		ZuiSetTitle(ZuiWindow *w, const wchar_t *title);
void		ZuiSetNavCaption(ZuiWindow *w, const wchar_t *caption);
void		ZuiSetLogTitle(ZuiWindow *w, const wchar_t *title);
void		ZuiSetServers(ZuiWindow *w, const ZuiServerItem *items, int count);
void		ZuiSetCards(ZuiWindow *w, const ZuiCard *cards, int count);
void		ZuiSetActions(ZuiWindow *w, const ZuiAction *actions, int count);
// Sidebar footer card: "<label> <value in white>" and a second line.
void		ZuiSetFooter(ZuiWindow *w, const wchar_t *label, const wchar_t *value, const wchar_t *line2);
// Replaces the drawn menu (with detachMenu FALSE, or if the host recreates the menu). NULL: no bar.
void		ZuiSetMenu(ZuiWindow *w, HMENU menu);
// The drawn bar's menu. With detachMenu, GetMenu(hWnd) returns NULL: use this one.
HMENU		ZuiGetMenu(ZuiWindow *w);

// Log: scrollable list with search and filter (All, Errors, Warnings). Keeps the last ZUI_LOG_MAX lines.
#define ZUI_LOG_MAX		5000
// time NULL: a hora de agora.
void		ZuiLogAdd(ZuiWindow *w, int kind, const SYSTEMTIME *time, const wchar_t *text);
void		ZuiLogAddA(ZuiWindow *w, int kind, const SYSTEMTIME *time, const char *text, UINT codePage);
void		ZuiLogClear(ZuiWindow *w);
// notice != NULL: hides the lines and shows that notice instead.
void		ZuiLogSetNotice(ZuiWindow *w, const wchar_t *notice);

// Host area (version 3). In the default mode the main area has the cards and the log. In
// ZUI_CONTENT_HOST mode, what lies between the top (and the cards, if any) and the log belongs to the host: the library
// paints only the background there, and the host puts child windows in the rectangle (the host ones stay on top of the drawing,
// because the window has WS_CLIPCHILDREN). The log moves to the bottom strip, logHeight px tall
// (0: no log; below 90 px the log does not appear). The rectangle is in client coordinates and changes with
// the window size, the sidebar, the cards and the menu: the callback reports each change (and right
// when registered, if a rectangle already exists); ZuiGetContentRect reads the current one (FALSE: empty, or default
// mode). The keyboard of the child windows belongs to the host (IsDialogMessage in the loop, for example).
enum ZuiContentMode
{
	ZUI_CONTENT_DEFAULT	= 0,	// cards and log
	ZUI_CONTENT_HOST	= 1,	// cards, host area and log at the bottom
};
typedef void (*ZuiContentCallback)(ZuiWindow *w, const RECT *rc, void *ctx);
void		ZuiSetContent(ZuiWindow *w, int mode, int logHeight);
BOOL		ZuiGetContentRect(ZuiWindow *w, RECT *rc);
void		ZuiSetContentCallback(ZuiWindow *w, ZuiContentCallback cb, void *ctx);

// Strip for legacy painting: a child window (CS_OWNDC) in the log panel footer, with the DC already
// set up (mono font, theme text and background color, shifted origin). Old code that
// does GetDC(hWnd) + TextOut(hdc, originX, originY, ...) can receive this HWND and the text shows in the
// footer, with the theme's look. ZuiLegacyStripClear clears the strip before each paint.
HWND		ZuiCreateLegacyStrip(ZuiWindow *w, int originX, int originY);
void		ZuiLegacyStripClear(ZuiWindow *w);
// Gray text the strip shows until the first ZuiLegacyStripClear (NULL: nothing).
void		ZuiLegacyStripSetPlaceholder(ZuiWindow *w, const wchar_t *text);

// Owner-drawn About, modal over the owner (centered on it): top strip with the theme brand, the
// title (name and version), the copyright lines and, if any, a credits section, and the OK button.
// Enter, Esc, space, OK and clicking outside close it; Ctrl+C copies the text. As in the menu, the loop is
// modal and the host keeps running (timers, painting). FALSE: did not open (no ZuiInit, or already open).
struct ZuiAboutInfo
{
	const wchar_t *	title;			// "MeuServidor 1.0"
	const wchar_t *	lines;			// copyright, one per line ('\n')
	const wchar_t *	creditsTitle;	// "Credits" (NULL: the text from ZuiStrings)
	const wchar_t *	credits;		// names, one per line ('\n'); NULL: no section
};
BOOL		ZuiShowAbout(HWND owner, const ZuiAboutInfo *info);

//----------------------------------------------------------------------------
// Interface language: English (the default), Portuguese, Spanish and Vietnamese. Applies to the whole
// process, like the theme. ZuiInit reads <exe folder>\ZoneUi.ini ([ZoneUi] Language=en|pt|es|vi); the
// language button of each window switches on the spot and saves to the same file. Only the interface changes: the
// log lines are the ones the server writes.
//
// Host texts: use ZuiTr on the texts passed to the library (cards, footer, buttons...) and redo
// those not passed on every timer (title, caption, buttons, strip) in the language callback.
// Host menus: register the translation of each item (by command ID) and of each bar submenu
// (by a command ID inside it) with ZuiMenuTr and ZuiMenuTrPopup; the library replaces the
// text in each window's HMENU. A submenu the host adds without registering stays as is.
//----------------------------------------------------------------------------
enum ZuiLanguage
{
	ZUI_LANG_EN		= 0,
	ZUI_LANG_PT		= 1,
	ZUI_LANG_ES		= 2,
	ZUI_LANG_VI		= 3,
	ZUI_LANG_COUNT	= 4,
};
// Language menu IDs: ZuiHandleMessage handles these WM_COMMAND and they do not reach the host.
#define ZUI_CMD_LANG_FIRST	0xEF00
// Switches the language, resets the library texts to its defaults, retranslates the registered menus,
// saves to ZoneUi.ini, calls the callback and repaints the windows.
void		ZuiSetLanguage(int lang);
int			ZuiGetLanguage();
// The text for the current language (NULL or empty: English). The pointer is one of the four received.
const wchar_t *ZuiTr(const wchar_t *en, const wchar_t *pt, const wchar_t *es, const wchar_t *vi);
// Called after each language change (not when reading ZoneUi.ini, in ZuiInit).
typedef void (*ZuiLanguageCallback)(int lang, void *ctx);
void		ZuiSetLanguageCallback(ZuiLanguageCallback cb, void *ctx);
// Translation of a menu item (by command ID, in any submenu) and of a bar submenu (the
// one containing item cmdInside). May have "&" and "\t". Applies right away to open windows and to those to come.
void		ZuiMenuTr(UINT cmd, const wchar_t *en, const wchar_t *pt, const wchar_t *es, const wchar_t *vi);
void		ZuiMenuTrPopup(UINT cmdInside, const wchar_t *en, const wchar_t *pt, const wchar_t *es, const wchar_t *vi);

#endif
