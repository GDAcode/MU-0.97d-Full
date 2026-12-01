// main.cpp: "fake GameServer", the zoneui example.
//
// An ordinary Win32 program (window, menu, timer, WndProc) that hooks up zoneui the way an
// emulator would: ZuiInit + ZuiAttach after CreateWindow, ZuiHandleMessage at the start of
// WndProc and the program's own 1 s timer feeding the sidebar, the cards and the log.
// Nothing here is real: the numbers move on their own.
//
// Command line (to check the theme and texts without clicking):
//   exemplo.exe [--tema=zoneemu|verde|vinho] [--idioma=pt|en]
//
// Builds as MBCS or Unicode: only uses the Windows W functions and the L"..." texts.

#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <wchar.h>

#include "zoneui.h"
#include "resource.h"

#pragma comment(lib, "shell32.lib")	// CommandLineToArgvW

//----------------------------------------------------------------------------
// Menu commands (the same IDs arrive via WM_COMMAND, with the drawn bar or not)
//----------------------------------------------------------------------------

enum
{
	CMD_RELOAD = 100, CMD_CLEARLOG, CMD_EXIT,
	CMD_EVENT_BC = 200, CMD_EVENT_DS, CMD_EVENT_CC,
	CMD_PAUSELOG = 300, CMD_MAINT,
	CMD_THEME_ZONE = 400, CMD_THEME_GREEN, CMD_THEME_WINE,
	CMD_LANG_PT = 500, CMD_LANG_EN,
	CMD_ABOUT = 600,
};

const UINT_PTR TIMER_TICK = 1;			// the "server" timer: 1 s

HINSTANCE	g_inst;
HWND		g_hwnd;
ZuiWindow *	g_zui;
HWND		g_strip;					// strip for the "old" code that paints with TextOut
int			g_theme = CMD_THEME_ZONE;
int			g_lang = CMD_LANG_PT;
BOOL		g_pauseLog, g_maint;
DWORD		g_start;
int			g_players = 12, g_monsters = 2489, g_nextEvent = 5 * 60, g_tick;
float		g_spark[30];
HMENU		g_eventMenu;				// submenu "Start event", also used in the top button

BOOL En() { return g_lang == CMD_LANG_EN; }
const wchar_t *T(const wchar_t *pt, const wchar_t *en) { return En() ? en : pt; }

//----------------------------------------------------------------------------
// The emulator's "old log". In a real emulator, this is the function that already exists (LogAdd,
// LogAddTD, LogAddC...): just add the call to ZuiLogAddA, without touching the callers.
//----------------------------------------------------------------------------

void LogAddC(int kind, const char *fmt, ...)
{
	char buf[512];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	buf[sizeof(buf) - 1] = 0;
	// ... here the emulator would write to the log file, as always ...
	if( g_zui && !g_pauseLog ) ZuiLogAddA(g_zui, kind, NULL, buf, CP_ACP);
}

// A line in Korean (CP949), as in the log of a Korean GS: zoneui converts it and draws it with the
// theme's CJK font, on the same baseline as the mono text.
const char LINE_CP949[] = "\x5B\xB8\xF3\xBD\xBA\xC5\xCD\x5D\x20\xB5\xA5\xBA\xF4\x20\xBD\xBA\xC4\xF9\xBE\xEE\x20\xC0\xD4\xC0\xE5\x20\xB0\xA1\xB4\xC9";

//----------------------------------------------------------------------------
// Theme and texts
//----------------------------------------------------------------------------

void ApplyTheme(int which)
{
	g_theme = which;
	ZuiTheme t;
	ZuiThemeDefaults(&t);			// o visual ZoneEmu
	if( which == CMD_THEME_GREEN )
	{
		// Another palette and the symbol from a PNG in the exe resources (IDR_SIMBOLO, RCDATA).
		t.brandLeft = L"Mu";
		t.brandRight = L"Verde";
		t.sidebar = RGB(0x0B, 0x4D, 0x3A);
		t.sideActive = RGB(0x12, 0x63, 0x4B);
		t.sideHover = RGB(0x0F, 0x58, 0x43);
		t.sideCard = RGB(0x0E, 0x56, 0x41);
		t.sideLine = RGB(0x2C, 0x80, 0x64);
		t.sideMuted = RGB(0xB8, 0xE0, 0xCF);
		t.sideCardText = RGB(0xC8, 0xE9, 0xDB);
		t.brandAccent = RGB(0x7D, 0xE3, 0xB4);
		t.accent = RGB(0x3F, 0xC9, 0x8A);
		t.accentHover = RGB(0x5C, 0xD6, 0x9E);
		t.primaryText = RGB(0x06, 0x26, 0x1A);
		t.pillOnBg = RGB(0x18, 0x36, 0x2C);
		t.pillOnText = RGB(0xC9, 0xF2, 0xDF);
		t.event = RGB(0x8D, 0xE6, 0xBF);
		t.symbolKind = ZUI_SYMBOL_IMAGE;
		t.symbolResInst = g_inst;
		t.symbolResName = MAKEINTRESOURCEW(IDR_SIMBOLO);
	}
	else if( which == CMD_THEME_WINE )
	{
		// No symbol: the brand is just the text (and the initials with the bar collapsed).
		t.brandLeft = L"Mu";
		t.brandRight = L"Server";
		t.sidebar = RGB(0x4A, 0x10, 0x24);
		t.sideActive = RGB(0x63, 0x1A, 0x33);
		t.sideHover = RGB(0x57, 0x15, 0x2C);
		t.sideCard = RGB(0x55, 0x16, 0x2C);
		t.sideLine = RGB(0x8A, 0x33, 0x52);
		t.sideMuted = RGB(0xE8, 0xC4, 0xD0);
		t.sideCardText = RGB(0xEE, 0xD2, 0xDB);
		t.brandAccent = RGB(0xF2, 0x9C, 0xB8);
		t.accent = RGB(0xE0, 0x6C, 0x93);
		t.accentHover = RGB(0xE8, 0x87, 0xA8);
		t.primaryText = RGB(0x2A, 0x07, 0x13);
		t.pillOnBg = RGB(0x3D, 0x1C, 0x29);
		t.pillOnText = RGB(0xF7, 0xD5, 0xE0);
		t.symbolKind = ZUI_SYMBOL_NONE;
		t.headerShapes = FALSE;
	}
	t.icon = LoadIconW(g_inst, MAKEINTRESOURCEW(IDI_APP));
	ZuiSetTheme(&t);			// open windows repaint with the new theme
	if( g_zui ) ZuiInvalidate(g_zui);
}

void ApplyLanguage(int which)
{
	g_lang = which;
	// zoneui texts come in four languages (ZuiSetLanguage); the example uses two.
	ZuiSetLanguage(which == CMD_LANG_EN ? ZUI_LANG_EN : ZUI_LANG_PT);
}

//----------------------------------------------------------------------------
// Menu (from the host: zoneui only draws the HMENU the window already has)
//----------------------------------------------------------------------------

HMENU BuildMenu()
{
	HMENU bar = CreateMenu();
	HMENU file = CreatePopupMenu();
	AppendMenuW(file, MF_STRING, CMD_RELOAD, T(L"&Recarregar dados\tF5", L"&Reload data\tF5"));
	AppendMenuW(file, MF_STRING, CMD_CLEARLOG, T(L"&Limpar log", L"&Clear log"));
	AppendMenuW(file, MF_SEPARATOR, 0, NULL);
	AppendMenuW(file, MF_STRING, CMD_EXIT, T(L"&Sair", L"E&xit"));
	AppendMenuW(bar, MF_POPUP, (UINT_PTR)file, T(L"&Arquivo", L"&File"));

	HMENU srv = CreatePopupMenu();
	g_eventMenu = CreatePopupMenu();
	AppendMenuW(g_eventMenu, MF_STRING, CMD_EVENT_BC, L"&Blood Castle");
	AppendMenuW(g_eventMenu, MF_STRING, CMD_EVENT_DS, L"&Devil Square");
	AppendMenuW(g_eventMenu, MF_STRING | MF_GRAYED, CMD_EVENT_CC, T(L"&Chaos Castle (desativado)", L"&Chaos Castle (disabled)"));
	AppendMenuW(srv, MF_POPUP, (UINT_PTR)g_eventMenu, T(L"&Iniciar evento", L"&Start event"));
	AppendMenuW(srv, MF_SEPARATOR, 0, NULL);
	AppendMenuW(srv, MF_STRING, CMD_PAUSELOG, T(L"&Pausar log", L"&Pause log"));
	AppendMenuW(srv, MF_STRING, CMD_MAINT, T(L"&Modo manutenção", L"&Maintenance mode"));
	AppendMenuW(bar, MF_POPUP, (UINT_PTR)srv, T(L"&Servidor", L"&Server"));

	HMENU theme = CreatePopupMenu();
	AppendMenuW(theme, MF_STRING, CMD_THEME_ZONE, T(L"&ZoneEmu (padrão)", L"&ZoneEmu (default)"));
	AppendMenuW(theme, MF_STRING, CMD_THEME_GREEN, T(L"&Verde, símbolo em PNG", L"&Green, PNG symbol"));
	AppendMenuW(theme, MF_STRING, CMD_THEME_WINE, T(L"V&inho, sem símbolo", L"&Wine, no symbol"));
	AppendMenuW(theme, MF_SEPARATOR, 0, NULL);
	AppendMenuW(theme, MF_STRING, CMD_LANG_PT, L"&Português");
	AppendMenuW(theme, MF_STRING, CMD_LANG_EN, L"&English");
	AppendMenuW(bar, MF_POPUP, (UINT_PTR)theme, T(L"&Tema", L"&Theme"));

	HMENU help = CreatePopupMenu();
	AppendMenuW(help, MF_STRING, CMD_ABOUT, T(L"&Sobre...", L"&About..."));
	AppendMenuW(bar, MF_POPUP, (UINT_PTR)help, T(L"Aj&uda", L"&Help"));
	return bar;
}

// Top buttons: a simple command and one that opens a submenu (the primary).
void SetActions()
{
	ZuiAction a[2];
	ZeroMemory(a, sizeof(a));
	a[0].label = T(L"Limpar log", L"Clear log");
	a[0].cmd = CMD_CLEARLOG;
	a[1].label = T(L"Iniciar evento", L"Start event");
	a[1].popup = g_eventMenu;
	a[1].primary = TRUE;
	ZuiSetActions(g_zui, a, 2);
}

// New language: zoneui texts, host menu (ZuiSetMenu replaces the drawn menu) and buttons.
void SwitchLanguage(int which)
{
	ApplyLanguage(which);
	HMENU old = ZuiGetMenu(g_zui);
	ZuiSetMenu(g_zui, BuildMenu());
	if( old ) DestroyMenu(old);
	SetActions();
	ZuiSetTitle(g_zui, T(L"Visão geral", L"Overview"));
	ZuiInvalidate(g_zui);
}

//----------------------------------------------------------------------------
// Data: the "server" timer
//----------------------------------------------------------------------------

void RefreshUi()
{
	// Sidebar: the current window, two servers with subitems and one that is down.
	static wchar_t gsStatus[32];
	swprintf_s(gsStatus, L"%d on", g_players);
	ZuiServerItem s[7];
	ZeroMemory(s, sizeof(s));
	s[0].name = L"GameServer";		s[0].status = gsStatus;			s[0].state = ZUI_STATE_ON;	s[0].current = TRUE;
	s[1].name = L"DataServer";		s[1].status = L"55960 on";		s[1].state = ZUI_STATE_ON;
	s[1].wndClass = L"ZUI EXEMPLO DS";	// click: FindWindow on this class and bring it to front
	s[2].name = L"ExDB";			s[2].status = L"55906 on";		s[2].state = ZUI_STATE_ON;	s[2].level = 1;
	s[3].name = L"Ranking";			s[3].status = T(L"não usa", L"unused");	s[3].state = ZUI_STATE_NONE;	s[3].level = 1;
	s[4].name = L"Event";			s[4].status = L"55950 off";		s[4].state = ZUI_STATE_OFF;	s[4].level = 1;
	s[5].name = L"JoinServer";		s[5].status = L"55970 off";		s[5].state = ZUI_STATE_OFF;
	s[6].name = L"ConnectServer";	s[6].status = L"44405 on";		s[6].state = ZUI_STATE_ON;
	ZuiSetServers(g_zui, s, 7);

	// Cards: a number with sparkline, a number and a text with mono highlight.
	static wchar_t players[16], monsters[16], next[16];
	swprintf_s(players, L"%d", g_players);
	swprintf_s(monsters, L"%d.%03d", g_monsters / 1000, g_monsters % 1000);
	swprintf_s(next, L"%02d:%02d", g_nextEvent / 60, g_nextEvent % 60);
	ZuiCard c[4];
	ZeroMemory(c, sizeof(c));
	c[0].label = T(L"Jogadores online", L"Players online");	c[0].value = players;	c[0].spark = g_spark;	c[0].sparkCount = 30;
	c[1].label = T(L"Monstros vivos", L"Monsters alive");	c[1].value = monsters;
	c[2].label = T(L"Próximo evento", L"Next event");		c[2].value = L"Blood Castle";	c[2].accent = next;	c[2].smallValue = TRUE;
	// Up to 4 cards; with 3, each one exceeds 250 px in the 1280 window and the sparkline shows.
	ZuiSetCards(g_zui, c, 3);

	// Sidebar footer.
	DWORD up = (GetTickCount() - g_start) / 1000;
	wchar_t upTxt[32];
	swprintf_s(upTxt, L"%02u:%02u:%02u", up / 3600, (up / 60) % 60, up % 60);
	ZuiSetFooter(g_zui, T(L"GameServer no ar há", L"GameServer up for"), upTxt, L"CPU 3% · 24 MB · 2 threads");

	ZuiSetSubtitle(g_zui, T(L"GameServer de mentira · porta 55901 · exemplo da zoneui", L"Fake GameServer · port 55901 · zoneui sample"));
	ZuiLogSetNotice(g_zui, g_maint ? T(L"Modo manutenção: o log volta quando a manutenção acabar.", L"Maintenance mode: the log comes back when it ends.") : NULL);
	ZuiInvalidate(g_zui);
}

// "Old" painting: GetDC + TextOut on the strip HWND, as the 2002 code does on the whole window.
void PaintLegacy()
{
	if( g_strip == NULL ) return;
	ZuiLegacyStripClear(g_zui);
	HDC dc = GetDC(g_strip);
	char line[160];
	_snprintf_s(line, sizeof(line), _TRUNCATE, "Viewport: %d objetos, %d jogadores, tick %d (TextOutA de codigo legado)", g_monsters + g_players, g_players, g_tick);
	TextOutA(dc, 200, 10, line, (int)strlen(line));
	ReleaseDC(g_strip, dc);
}

void Tick()
{
	g_tick++;
	g_players += (rand() % 5) - 2;
	if( g_players < 0 ) g_players = 0;
	g_monsters += (rand() % 21) - 10;
	if( --g_nextEvent < 0 ) g_nextEvent = 5 * 60;
	memmove(g_spark, g_spark + 1, sizeof(float) * 29);
	g_spark[29] = (float)g_players;

	// Lines of several kinds, like those of a GS.
	switch( g_tick % 9 )
	{
	case 0: LogAddC(ZUI_LOG_NORMAL, "[%s] connect from 127.0.0.1:%d (%d/1000)", "Gate", 50000 + rand() % 999, g_players); break;
	case 2: LogAddC(ZUI_LOG_EVENT, "[Blood Castle] (%d) Sync Open Time. [%d] min remain", 1 + rand() % 6, g_nextEvent / 60); break;
	case 4: LogAddC(ZUI_LOG_WARNING, "[DataServer] slow answer: %d ms", 300 + rand() % 400); break;
	case 6: LogAddC(ZUI_LOG_NORMAL, "Monster regen: %d alive", g_monsters); break;
	case 7: if( g_tick % 18 == 7 ) LogAddC(ZUI_LOG_ERROR, "[JoinServer] connect fail (127.0.0.1:55970)"); break;
	case 8: if( g_tick % 27 == 8 && g_zui && !g_pauseLog ) ZuiLogAddA(g_zui, ZUI_LOG_EVENT, NULL, LINE_CP949, 949); break;
	}
	RefreshUi();
	if( g_tick % 2 == 0 ) PaintLegacy();
}

//----------------------------------------------------------------------------
// Window
//----------------------------------------------------------------------------

void ShowAbout()
{
	ZuiAboutInfo ai;
	ZeroMemory(&ai, sizeof(ai));
	ai.title = T(L"GameServer de mentira 1.0", L"Fake GameServer 1.0");
	ai.lines = T(L"Exemplo da biblioteca zoneui\nCopyright (C) 2026 ZoneDev\nFontes: SIL Open Font License 1.1",
		L"zoneui library sample\nCopyright (C) 2026 ZoneDev\nFonts: SIL Open Font License 1.1");
	ai.creditsTitle = NULL;		// the ZuiStrings text ("Credits")
	ai.credits = L"Fulano\nBeltrano\nCiclano\nZoneDev";
	if( !ZuiShowAbout(g_hwnd, &ai) )
		MessageBoxW(g_hwnd, ai.title, L"About", MB_OK);		// without zoneui: the usual
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	// zoneui first: it only consumes what belongs to the screen.
	LRESULT r;
	if( ZuiHandleMessage(g_zui, hWnd, msg, wParam, lParam, &r) ) return r;

	switch( msg )
	{
	case WM_TIMER:
		// This WndProc "swallows" every WM_TIMER (as many emulators do). zoneui loses
		// nothing: its timers use TIMERPROC and do not come through here.
		if( wParam == TIMER_TICK ) Tick();
		return 0;

	case WM_INITMENUPOPUP:
		// zoneui sends this message before opening each submenu, like TrackPopupMenu: checking
		// and disabling items here works the same. With the drawn bar, GetMenu(hWnd) gives NULL;
		// the bar's HMENU is ZuiGetMenu(g_zui).
		{
			HMENU m = (HMENU)wParam;
			CheckMenuItem(m, CMD_PAUSELOG, MF_BYCOMMAND | (g_pauseLog ? MF_CHECKED : MF_UNCHECKED));
			CheckMenuItem(m, CMD_MAINT, MF_BYCOMMAND | (g_maint ? MF_CHECKED : MF_UNCHECKED));
			for( int id=CMD_THEME_ZONE; id<=CMD_THEME_WINE; id++ ) CheckMenuItem(m, id, MF_BYCOMMAND | (id == g_theme ? MF_CHECKED : MF_UNCHECKED));
			for( int id=CMD_LANG_PT; id<=CMD_LANG_EN; id++ ) CheckMenuItem(m, id, MF_BYCOMMAND | (id == g_lang ? MF_CHECKED : MF_UNCHECKED));
		}
		return 0;

	case WM_KEYDOWN:
		if( wParam == VK_F5 ) { SendMessageW(hWnd, WM_COMMAND, CMD_RELOAD, 0); return 0; }
		break;

	case WM_COMMAND:
		switch( LOWORD(wParam) )
		{
		case CMD_RELOAD:		LogAddC(ZUI_LOG_EVENT, "Reload: MonsterSetBase.txt, Shop*.txt, Item.txt"); RefreshUi(); return 0;
		case CMD_CLEARLOG:		ZuiLogClear(g_zui); ZuiInvalidate(g_zui); return 0;
		case CMD_EXIT:			PostMessageW(hWnd, WM_CLOSE, 0, 0); return 0;
		case CMD_EVENT_BC:		LogAddC(ZUI_LOG_EVENT, "[Blood Castle] started by GM"); return 0;
		case CMD_EVENT_DS:		LogAddC(ZUI_LOG_EVENT, "[DevilSquare] started by GM"); return 0;
		case CMD_PAUSELOG:		g_pauseLog = !g_pauseLog; return 0;
		case CMD_MAINT:			g_maint = !g_maint; RefreshUi(); return 0;
		case CMD_THEME_ZONE:
		case CMD_THEME_GREEN:
		case CMD_THEME_WINE:	ApplyTheme(LOWORD(wParam)); return 0;
		case CMD_LANG_PT:
		case CMD_LANG_EN:		SwitchLanguage(LOWORD(wParam)); RefreshUi(); return 0;
		case CMD_ABOUT:			ShowAbout(); return 0;
		}
		break;

	case WM_CLOSE:
		// The confirmation box remains the system one (#32770): automation scripts know how to
		// answer it. zoneui does not replace it.
		if( MessageBoxW(hWnd, T(L"Fechar o GameServer de mentira?", L"Close the fake GameServer?"), L"Close", MB_YESNO | MB_ICONQUESTION) == IDYES )
			DestroyWindow(hWnd);
		return 0;

	case WM_DESTROY:
		KillTimer(hWnd, TIMER_TICK);
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProcW(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nShow)
{
	g_inst = hInst;
	g_start = GetTickCount();
	srand(GetTickCount());
	for( int i=0; i<30; i++ ) g_spark[i] = (float)(10 + (i * 7) % 5);

	// Command-line options (for captures and tests).
	int argc = 0;
	LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
	int theme = CMD_THEME_ZONE, lang = CMD_LANG_PT;
	for( int i=1; argv && i<argc; i++ )
	{
		if( wcscmp(argv[i], L"--tema=verde") == 0 ) theme = CMD_THEME_GREEN;
		else if( wcscmp(argv[i], L"--tema=vinho") == 0 ) theme = CMD_THEME_WINE;
		else if( wcscmp(argv[i], L"--idioma=en") == 0 ) lang = CMD_LANG_EN;
	}
	if( argv ) LocalFree(argv);

	// Theme and texts before ZuiAttach (the ZuiConfig defaults come out in the chosen language).
	ApplyLanguage(lang);
	ApplyTheme(theme);

	WNDCLASSEXW wc;
	ZeroMemory(&wc, sizeof(wc));
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInst;
	wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_APP));
	wc.hIconSm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, 16, 16, 0);
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wc.lpszClassName = L"ZUI EXEMPLO GS";
	RegisterClassExW(&wc);

	g_hwnd = CreateWindowExW(0, wc.lpszClassName, L"[1.0] GameServer de mentira", WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 900, 600, NULL, BuildMenu(), hInst, NULL);
	if( g_hwnd == NULL ) return 1;

	// zoneui: after CreateWindow, before ShowWindow. Without it (ZuiInit failed), the window
	// stays as a plain Win32 window.
	if( ZuiInit(hInst) )
	{
		ZuiConfig cfg;
		ZuiConfigDefaults(&cfg);
		cfg.navCaption = T(L"4 SERVIDORES · EXEMPLO", L"4 SERVERS · SAMPLE");
		cfg.initialWidth = 1280;
		cfg.initialHeight = 800;
		g_zui = ZuiAttach(g_hwnd, &cfg);
	}
	if( g_zui )
	{
		SetActions();
		g_strip = ZuiCreateLegacyStrip(g_zui, 200 - 12, 4);
		ZuiLegacyStripSetPlaceholder(g_zui, T(L"Faixa legada: o código antigo pinta aqui com TextOut a cada 2 s.", L"Legacy strip: old code paints here with TextOut every 2 s."));
		LogAddC(ZUI_LOG_NORMAL, "GameServer de mentira 1.0 (zoneui %d)", ZUI_VERSION);
		LogAddC(ZUI_LOG_NORMAL, "Data loaded: Item.txt, Monster.txt, MonsterSetBase.txt");
		LogAddC(ZUI_LOG_WARNING, "[Shop] Shop12.txt not found, skipped");
		LogAddC(ZUI_LOG_ERROR, "[JoinServer] connect fail (127.0.0.1:55970)");
		LogAddC(ZUI_LOG_EVENT, "[DevilSquare] Sync Open Time. [112] min remain");
		ZuiLogAddA(g_zui, ZUI_LOG_EVENT, NULL, LINE_CP949, 949);
		for( int i=0; i<8; i++ ) LogAddC(ZUI_LOG_NORMAL, "Monster regen: map %d, %d alive", i, 120 + i * 37);
		RefreshUi();
	}

	ShowWindow(g_hwnd, nShow);
	UpdateWindow(g_hwnd);
	SetTimer(g_hwnd, TIMER_TICK, 1000, NULL);	// no TIMERPROC: arrives as WM_TIMER in the WndProc

	MSG m;
	while( GetMessageW(&m, NULL, 0, 0) > 0 )
	{
		TranslateMessage(&m);
		DispatchMessageW(&m);
	}
	ZuiShutdown();
	return (int)m.wParam;
}
