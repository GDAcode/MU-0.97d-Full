// ZoneUiEmu.cpp: the common part of the "ZoneEmu" window (issue #115) in the EMU executables. Usage in
// ZoneUiEmu.h; the drawing is from zoneui (ui/zoneui).
//
// What belongs here: subclassing the cApp window, the log (read from the TLog buffer), the side
// bar (the 4 servers and the 3 DataServer subitems), the footer (the process itself) and the
// "Status" card (the text of the band TLog used to paint). The other cards come from each executable.
//
// The numbers are read-only: the ports come from config.xml (read as text, without xmlReader, so as
// not to touch libxml state or open an error box), each port's "on" is the port listening
// in the Windows TCP table (GetExtendedTcpTable, without opening a connection), and the GameServer is found by
// its window class ("GAMESERVER"). No packet leaves from here.

#if (ZONEEMU_UI == 1)

#include <winsock2.h>
#include <windows.h>
#include <iphlpapi.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <stdio.h>
#include <string>
#include <vector>
#include "../Libs/Log/TLog.h"
#include "zoneui.h"
#include "ZoneUiEmu.h"
#include "../include/version.h"	// MAIN_PROJECT_CREDITS

#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "psapi.lib")

#define ZEMU_TIMER			0x5A5A	// display-only timer
#define ZEMU_TICK_MS		200		// the log is read every tick (the TLog buffer has only 50 lines)
#define ZEMU_REFRESH_TICKS	5		// the numbers, every second

static ZuiWindow *		g_zui = NULL;
static WNDPROC			s_oldProc = NULL;
static HWND				s_hwnd = NULL;
static int				s_self = ZEMU_DATASERVER;
static ZoneEmuCardsFn	s_cards = NULL;
static LONG				s_logSeen = 0;
static int				s_tick = 0;
static ULONGLONG		s_lastCpu = 0, s_lastWall = 0;
static int				s_cpuPct = -1;
static std::vector<BYTE>	s_tcp;

// The config.xml ports (0: the block or tag does not exist).
static int				s_portDS = 0, s_portDSCount = 0;
static int				s_portExDB = 0, s_portRank = 0, s_portEvent = 0;
static int				s_portJS = 0, s_portCS = 0;

static const wchar_t *	s_names[3] = { L"DataServer", L"JoinServer", L"ConnectServer" };
static const char *		s_prefix[3] = { "EMU DS", "EMU JS", "EMU CS" };

//----------------------------------------------------------------------------
// config.xml
//----------------------------------------------------------------------------

static std::string ReadConfig()
{
	std::string s;
	FILE * f = fopen("config.xml", "rb");
	if( f == NULL ) return s;
	char buf[4096];
	size_t n;
	while( (n = fread(buf, 1, sizeof(buf), f)) > 0 ) s.append(buf, n);
	fclose(f);
	// Strips the comments (the package ships commented-out blocks).
	size_t a;
	while( (a = s.find("<!--")) != std::string::npos )
	{
		size_t b = s.find("-->", a);
		s.erase(a, b == std::string::npos ? std::string::npos : b + 3 - a);
	}
	return s;
}

static int ConfigInt(const std::string &cfg, const char * block, const char * tag)
{
	std::string open = std::string("<") + block + ">", close = std::string("</") + block + ">";
	size_t a = cfg.find(open);
	if( a == std::string::npos ) return 0;
	size_t b = cfg.find(close, a);
	if( b == std::string::npos ) return 0;
	std::string t = std::string("<") + tag + ">";
	size_t p = cfg.find(t, a);
	if( p == std::string::npos || p > b ) return 0;
	return atoi(cfg.c_str() + p + t.size());
}

static void ReadPorts()
{
	std::string cfg = ReadConfig();
	s_portDS		= ConfigInt(cfg, "DataServer", "PortStart");
	s_portDSCount	= ConfigInt(cfg, "DataServer", "PortCount");
	s_portExDB		= ConfigInt(cfg, "ExDB", "Port");
	s_portRank		= ConfigInt(cfg, "RankingServer", "Port");
	s_portEvent		= ConfigInt(cfg, "EventServer", "Port");
	s_portJS		= ConfigInt(cfg, "JoinServer", "Port");
	s_portCS		= ConfigInt(cfg, "ConnectServer", "Port");
}

//----------------------------------------------------------------------------
// Listening ports (Windows TCP table, any process)
//----------------------------------------------------------------------------

static void LoadListeners()
{
	DWORD size = 0;
	GetExtendedTcpTable(NULL, &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0);
	s_tcp.resize(size + 4096);
	size = (DWORD)s_tcp.size();
	if( GetExtendedTcpTable(&s_tcp[0], &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0) != NO_ERROR ) s_tcp.clear();
}

static BOOL Listening(int port)
{
	if( port <= 0 || s_tcp.empty() ) return FALSE;
	const MIB_TCPTABLE_OWNER_PID * t = (const MIB_TCPTABLE_OWNER_PID *)&s_tcp[0];
	for( DWORD i=0; i<t->dwNumEntries; i++ )
	{
		DWORD p = t->table[i].dwLocalPort;	// network order in the low 16 bits
		if( (int)(((p & 0xFF) << 8) | ((p >> 8) & 0xFF)) == port ) return TRUE;
	}
	return FALSE;
}

//----------------------------------------------------------------------------
// Log
//----------------------------------------------------------------------------

static BOOL HasWord(const char * lower, const char * w) { return strstr(lower, w) != NULL; }

// The color the server gave the line (g_Colors, in 0xRRGGBB format) decides error and event; the
// text separates warnings. Firebrick is the query echo (CDbManager::OnQuery): normal line.
static int LogKind(COLORREF color, const char * text)
{
	switch( color )
	{
	case 0xFF0000:	// Red (CDbManager::OnError and the errors of each server)
	case 0xDC143C:	// Crimson
	case 0x8B0000:	// DarkRed
		return ZUI_LOG_ERROR;
	}
	char lower[LOG_LINE_LENGTH + 1];
	int i;
	for( i=0; text[i] && i<LOG_LINE_LENGTH; i++ ) lower[i] = (text[i] >= 'A' && text[i] <= 'Z') ? text[i] + 32 : text[i];
	lower[i] = 0;
	if( color == 0xFFA500 || color == 0xFF8C00 ) return ZUI_LOG_WARNING;	// Orange, DarkOrange
	if( HasWord(lower, "error") || HasWord(lower, "fail") || HasWord(lower, "can't") || HasWord(lower, "wrong") ||
		HasWord(lower, "not alive") || HasWord(lower, "doesn't exist") || HasWord(lower, "not work") ) return ZUI_LOG_WARNING;
	switch( color )
	{
	case 0x0000FF:	// Blue (conectou, desconectou)
	case 0x8A2BE2:	// BlueViolet (GS and account login)
	case 0x008000:	// Green
	case 0x32CD32:	// LimeGreen
	case 0xADFF2F:	// GreenYellow
	case 0xADD8E6:	// LightBlue ("Loaded in")
	case 0x87CEEB:	// SkyBlue
	case 0x800080:	// Purple
	case 0xFF69B4:	// HotPink (account unlocked)
	case 0xB8860B:	// DarkGoldenrod (version)
		return ZUI_LOG_EVENT;
	}
	return ZUI_LOG_NORMAL;
}

static BOOL IsDigit(char c) { return c >= '0' && c <= '9'; }

static int LogCapture()
{
	LOG_INFO lines[LOG_LINE_COUNT];
	int n = g_Log.CopyLinesSince(&s_logSeen, lines, LOG_LINE_COUNT);
	for( int k=0; k<n; k++ )
	{
		char text[LOG_LINE_LENGTH + 1];
		int len = lines[k].Len;
		if( len <= 0 ) continue;
		if( len > LOG_LINE_LENGTH ) len = LOG_LINE_LENGTH;
		memcpy(text, lines[k].Text, len);
		text[len] = 0;
		SYSTEMTIME st;
		GetLocalTime(&st);
		const char * body = text;
		// TLog puts "[HH:MM:SS]  " at the start: it becomes the line's time.
		if( text[0] == '[' && IsDigit(text[1]) && IsDigit(text[2]) && text[3] == ':' && IsDigit(text[4]) && IsDigit(text[5]) &&
			text[6] == ':' && IsDigit(text[7]) && IsDigit(text[8]) && text[9] == ']' )
		{
			st.wHour	= (WORD)((text[1] - '0') * 10 + (text[2] - '0'));
			st.wMinute	= (WORD)((text[4] - '0') * 10 + (text[5] - '0'));
			st.wSecond	= (WORD)((text[7] - '0') * 10 + (text[8] - '0'));
			body = text + 10;
			while( *body == ' ' ) body++;
		}
		ZuiLogAddA(g_zui, LogKind(lines[k].Color, body), &st, body, CP_ACP);
	}
	return n;
}

//----------------------------------------------------------------------------
// Data
//----------------------------------------------------------------------------

static ULONGLONG FtU(const FILETIME &f) { return ((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime; }

void ZoneEmuThousands(wchar_t * out, size_t size, int v)
{
	wchar_t raw[32];
	swprintf_s(raw, L"%d", v);
	int len = (int)wcslen(raw), o = 0;
	for( int i=0; i<len && o<(int)size-1; i++ )
	{
		if( i > 0 && (len - i) % 3 == 0 && raw[i-1] != L'-' ) out[o++] = L'.';
		out[o++] = raw[i];
	}
	out[o] = 0;
}

void ZoneEmuSpark(float * buf, int * count, int max, float v)
{
	if( *count < max ) buf[(*count)++] = v;
	else
	{
		memmove(buf, buf + 1, sizeof(float) * (max - 1));
		buf[max - 1] = v;
	}
}

static int ThreadCount()
{
	HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
	if( snap == INVALID_HANDLE_VALUE ) return -1;
	DWORD pid = GetCurrentProcessId();
	int n = 0;
	THREADENTRY32 te;
	te.dwSize = sizeof(te);
	if( Thread32First(snap, &te) )
	{
		do { if( te.th32OwnerProcessID == pid ) n++; te.dwSize = sizeof(te); } while( Thread32Next(snap, &te) );
	}
	CloseHandle(snap);
	return n;
}

static void PortStatus(wchar_t * out, size_t size, int port, int * state)
{
	if( port <= 0 ) { wcscpy_s(out, size, L"—"); *state = ZUI_STATE_NONE; return; }
	BOOL on = Listening(port);
	swprintf_s(out, size, L"%d %s", port, on ? L"on" : L"off");
	*state = on ? ZUI_STATE_ON : ZUI_STATE_OFF;
}

static void Refresh()
{
	if( g_zui == NULL ) return;

	// Process: uptime, CPU (average since the last read), memory and threads.
	FILETIME fc, fe, fk, fu, fnow;
	GetProcessTimes(GetCurrentProcess(), &fc, &fe, &fk, &fu);
	GetSystemTimeAsFileTime(&fnow);
	ULONGLONG cpu = FtU(fk) + FtU(fu), wall = FtU(fnow);
	SYSTEM_INFO si;
	GetSystemInfo(&si);
	if( s_lastWall && wall > s_lastWall && si.dwNumberOfProcessors > 0 )
		s_cpuPct = (int)((cpu - s_lastCpu) * 100 / ((wall - s_lastWall) * si.dwNumberOfProcessors));
	s_lastCpu = cpu;
	s_lastWall = wall;
	ULONGLONG up = (wall > FtU(fc)) ? (wall - FtU(fc)) / 10000000 : 0;
	PROCESS_MEMORY_COUNTERS pmc;
	ZeroMemory(&pmc, sizeof(pmc));
	pmc.cb = sizeof(pmc);
	BOOL memOk = GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc));
	int threads = ThreadCount();

	wchar_t upTxt[32], line2[96], cpuTxt[16], memTxt[24], thrTxt[24], label[48];
	if( up >= 86400 ) swprintf_s(upTxt, L"%dd %02d:%02d:%02d", (int)(up / 86400), (int)(up / 3600 % 24), (int)(up / 60 % 60), (int)(up % 60));
	else swprintf_s(upTxt, L"%02d:%02d:%02d", (int)(up / 3600), (int)(up / 60 % 60), (int)(up % 60));
	if( s_cpuPct >= 0 ) swprintf_s(cpuTxt, L"CPU %d%%", s_cpuPct); else wcscpy_s(cpuTxt, L"CPU —");
	if( memOk ) swprintf_s(memTxt, L"%d MB", (int)(pmc.WorkingSetSize / (1024 * 1024))); else wcscpy_s(memTxt, L"— MB");
	if( threads >= 0 ) swprintf_s(thrTxt, L"%d threads", threads); else wcscpy_s(thrTxt, L"— threads");
	swprintf_s(line2, L"%s · %s · %s", cpuTxt, memTxt, thrTxt);
	swprintf_s(label, ZuiTr(L"%s up for", L"%s no ar há", L"%s activo", L"%s đã chạy"), s_names[s_self]);
	ZuiSetFooter(g_zui, label, upTxt, line2);

	// Sidebar: the GS order. The "on" is the config.xml port listening.
	LoadListeners();
	wchar_t gsTxt[16], dsTxt[32], exTxt[32], rkTxt[32], evTxt[32], jsTxt[32], csTxt[32];
	int stGs, stDs, stEx, stRk, stEv, stJs, stCs;
	stGs = FindWindowW(L"GAMESERVER", NULL) != NULL ? ZUI_STATE_ON : ZUI_STATE_OFF;
	wcscpy_s(gsTxt, stGs == ZUI_STATE_ON ? L"on" : L"off");
	PortStatus(dsTxt, 32, s_portDS, &stDs);
	PortStatus(exTxt, 32, s_portExDB, &stEx);
	PortStatus(rkTxt, 32, s_portRank, &stRk);
	PortStatus(evTxt, 32, s_portEvent, &stEv);
	PortStatus(jsTxt, 32, s_portJS, &stJs);
	PortStatus(csTxt, 32, s_portCS, &stCs);

	ZuiServerItem items[7];
	ZeroMemory(items, sizeof(items));
	items[0].name = L"GameServer";		items[0].status = gsTxt;	items[0].state = stGs;	items[0].wndClass = L"GAMESERVER";
	items[1].name = L"DataServer";		items[1].status = dsTxt;	items[1].state = stDs;	items[1].wndClass = L"EMU DS";
	items[2].name = L"ExDB";			items[2].status = exTxt;	items[2].state = stEx;	items[2].level = 1;
	items[3].name = L"Ranking";			items[3].status = rkTxt;	items[3].state = stRk;	items[3].level = 1;
	items[4].name = L"Event";			items[4].status = evTxt;	items[4].state = stEv;	items[4].level = 1;
	items[5].name = L"JoinServer";		items[5].status = jsTxt;	items[5].state = stJs;	items[5].wndClass = L"EMU JS";
	items[6].name = L"ConnectServer";	items[6].status = csTxt;	items[6].state = stCs;	items[6].wndClass = L"EMU CS";
	int cur = (s_self == ZEMU_DATASERVER) ? 1 : (s_self == ZEMU_JOINSERVER) ? 5 : 6;
	items[cur].current = TRUE;
	items[cur].wndClass = NULL;
	ZuiSetServers(g_zui, items, 7);

	// Cards: the executable's ones and, at the end, the state (the text TLog painted on the top strip).
	ZuiCard cards[ZUI_MAX_CARDS];
	ZeroMemory(cards, sizeof(cards));
	int n = s_cards ? s_cards(cards) : 0;
	if( n > ZUI_MAX_CARDS - 1 ) n = ZUI_MAX_CARDS - 1;
	static wchar_t stateTxt[64];
	char st[256];
	g_Log.GetStatusText(st, sizeof(st));
	const char * p = st;
	size_t pre = strlen(s_prefix[s_self]);
	if( strncmp(p, s_prefix[s_self], pre) == 0 ) { p += pre; while( *p == ' ' ) p++; }
	if( *p ) MultiByteToWideChar(CP_ACP, 0, p, -1, stateTxt, 64); else wcscpy_s(stateTxt, L"—");
	stateTxt[63] = 0;
	cards[n].label = ZuiTr(L"Status", L"Estado", L"Estado", L"Trạng thái");	cards[n].value = stateTxt;	cards[n].smallValue = TRUE;
	ZuiSetCards(g_zui, cards, n + 1);
}

static void SetSubtitle()
{
	wchar_t sub[128];
	int port = (s_self == ZEMU_DATASERVER) ? s_portDS : (s_self == ZEMU_JOINSERVER) ? s_portJS : s_portCS;
	if( s_self == ZEMU_DATASERVER && s_portDSCount > 1 && port > 0 )
	{
		// The DataServer ports go in steps of 2 (GEntryPoint: (i * 2) + PortStart).
		wchar_t list[64] = L"";
		for( int i=0; i<s_portDSCount && i<4; i++ )
		{
			wchar_t one[16];
			swprintf_s(one, i ? L"/%d" : L"%d", port + i * 2);
			wcscat_s(list, one);
		}
		swprintf_s(sub, L"%s · %s %s · ZoneEmu 97d", s_names[s_self], ZuiTr(L"ports", L"portas", L"puertos", L"cổng"), list);
	}
	else if( port > 0 ) swprintf_s(sub, L"%s · %s %d · ZoneEmu 97d", s_names[s_self], ZuiTr(L"port", L"porta", L"puerto", L"cổng"), port);
	else swprintf_s(sub, L"%s · ZoneEmu 97d", s_names[s_self]);
	ZuiSetSubtitle(g_zui, sub);
}

//----------------------------------------------------------------------------
// Window
//----------------------------------------------------------------------------

static LRESULT CALLBACK ZoneEmuProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	if( msg == WM_TIMER && wParam == ZEMU_TIMER )
	{
		int n = LogCapture();
		if( ++s_tick >= ZEMU_REFRESH_TICKS )
		{
			s_tick = 0;
			Refresh();
			n = 1;
		}
		if( n > 0 ) ZuiInvalidate(g_zui);
		return 0;
	}
	LRESULT r;
	if( ZuiHandleMessage(g_zui, hWnd, msg, wParam, lParam, &r) ) return r;
	return CallWindowProcW(s_oldProc, hWnd, msg, wParam, lParam);
}

ZuiWindow * ZoneEmuWindow() { return g_zui; }

BOOL ZoneEmuAbout()
{
	if( g_zui == NULL || s_hwnd == NULL ) return FALSE;
	wchar_t title[64], credits[512];
	swprintf_s(title, L"%s · 97d", s_names[s_self]);
	if( MultiByteToWideChar(CP_ACP, 0, MAIN_PROJECT_CREDITS, -1, credits, 512) <= 0 ) credits[0] = 0;
	ZuiAboutInfo ai;
	ai.title		= title;
	ai.lines		= L"Copyright © 2026 ZoneDev\nCopyright © 2002 Webzen Inc.";
	ai.creditsTitle	= ZuiTr(L"EMU credits", L"Créditos do EMU", L"Créditos del EMU", L"Ghi công EMU");
	ai.credits		= credits;
	return ZuiShowAbout(s_hwnd, &ai);
}

static ZoneEmuLangFn	s_langFn = NULL;

void ZoneEmuOnLanguage(ZoneEmuLangFn fn) { s_langFn = fn; }

void ZoneEmuMenuFileHelp(BOOL hasExit, UINT exitCmd, UINT aboutCmd)
{
	if( hasExit )
	{
		ZuiMenuTrPopup(exitCmd,	L"&File", L"&Arquivo", L"&Archivo", L"&Tệp");
		ZuiMenuTr(exitCmd,		L"&Exit", L"&Sair", L"&Salir", L"&Thoát");
	}
	ZuiMenuTrPopup(aboutCmd,	L"&Help", L"Aj&uda", L"Ay&uda", L"Trợ &giúp");
	ZuiMenuTr(aboutCmd,			L"&About", L"&Sobre", L"&Acerca de", L"&Giới thiệu");
}

// The texts the window does not request on every timer.
static void ApplyTexts()
{
	ZuiSetNavCaption(g_zui, ZuiTr(L"4 SERVERS · 97D", L"4 SERVIDORES · 97D", L"4 SERVIDORES · 97D", L"4 MÁY CHỦ · 97D"));
	ZuiSetTitle(g_zui, ZuiTr(L"Overview", L"Visão geral", L"Resumen", L"Tổng quan"));
	ZuiSetLogTitle(g_zui, ZuiTr(L"Log", L"Log", L"Registro", L"Nhật ký"));
}

static void OnLanguage(int, void *)
{
	ApplyTexts();
	SetSubtitle();
	Refresh();
	if( s_langFn ) s_langFn();
}

BOOL ZoneEmuAttach(HWND hWnd, int self, ZoneEmuCardsFn cards)
{
	if( hWnd == NULL || g_zui != NULL ) return FALSE;
	if( !ZuiInit(GetModuleHandleW(NULL)) ) return FALSE;
	s_self = (self >= 0 && self <= 2) ? self : ZEMU_DATASERVER;
	s_cards = cards;
	ReadPorts();

	ZuiConfig cfg;
	ZuiConfigDefaults(&cfg);
	cfg.initialWidth	= 1280;
	cfg.initialHeight	= 800;
	// 2x2 grid with the GS (3, bottom right): ConnectServer top left, DataServer top
	// right, JoinServer bottom left.
	cfg.tileSlot		= (s_self == ZEMU_CONNECTSERVER) ? 0 : (s_self == ZEMU_DATASERVER) ? 1 : 2;
	g_zui = ZuiAttach(hWnd, &cfg);
	if( g_zui == NULL ) return FALSE;
	s_oldProc = (WNDPROC)SetWindowLongPtrW(hWnd, GWLP_WNDPROC, (LONG_PTR)ZoneEmuProc);
	s_hwnd = hWnd;

	// cApp centered the 700x500 window; the new one is bigger: center it again on the work area.
	RECT wr, work;
	GetWindowRect(hWnd, &wr);
	SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
	int ww = wr.right - wr.left, wh = wr.bottom - wr.top;
	int x = work.left + ((work.right - work.left) - ww) / 2, y = work.top + ((work.bottom - work.top) - wh) / 2;
	if( x < work.left ) x = work.left;
	if( y < work.top ) y = work.top;
	SetWindowPos(hWnd, NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);

	// From here on TLog no longer paints in the window (the worker's Run and InitLog's).
	g_Log.SetPaintOff(true);

	ApplyTexts();
	ZuiSetLanguageCallback(OnLanguage, NULL);
	SetSubtitle();
	LogCapture();
	Refresh();
	SetTimer(hWnd, ZEMU_TIMER, ZEMU_TICK_MS, NULL);
	InvalidateRect(hWnd, NULL, FALSE);
	return TRUE;
}

#endif
