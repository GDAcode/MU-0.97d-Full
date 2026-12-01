// ZoneUiGs.cpp: the GS "ZoneEmu" window (issue #115), on top of zoneui (ui/zoneui/zoneui.h).
//
// Only the screen changes. The log still goes to the file through the usual LogAdd; the window list reads the
// same 30-line buffer that LogTextPaint drew (LogText, in logproc.cpp). The numbers are
// the ones the GS already has: objects in gObj, connection sockets (getpeername, without sending anything), Blood
// Castle state and the process itself. There is no new thread: painting comes from timer 100 (2 s) and, until
// it exists (the GS only creates the timers after Join and Data reply), from a 1 s screen-only timer,
// which turns off at the first timer 100.

#include "stdafx.h"

#if (GS_UI_ZONEEMU == 1)

#include <stdio.h>
#include <tlhelp32.h>
#include <psapi.h>
#include "resource.h"
#include "..\\Include\\Prodef.H"
#include "..\\Include\\SProdef.h"
#include "wsGameServer.h"
#include "wsJoinServerCli.h"
#include "Gamemain.h"
#include "User.h"
#include "GameServer.h"
#include "BloodCastle.h"
#include "DBSockMng.h"
#include "zoneui.h"
#include "ZoneUiGs.h"

#pragma comment(lib, "psapi.lib")

extern HINSTANCE		hInst;
extern int				gCurPaintType;
extern int				gCurPaintMapNumber;
extern int				gCurPaintPlayer;
extern wsJoinServerCli	wsJServerCli;
extern wsJoinServerCli	wsRServerCli;
extern wsJoinServerCli	wsEvenChipServerCli;
extern wsJoinServerCli	wsExDbCli;

// The log screen buffer (logproc.cpp): 30 lines of 80, the newest at LogText[m_cline].
// gLogTextSeq counts the lines put into it (#115), to know how many are new.
#define ZONEGS_LOGLINES		30
#define ZONEGS_LOGCOLS		80
extern char				LogText[ZONEGS_LOGLINES][ZONEGS_LOGCOLS];
extern BYTE				LogTextViewType[ZONEGS_LOGLINES];
extern int				m_cline;
extern volatile LONG	gLogTextSeq;

#define ZONEGS_TIMER		0x5A5A	// screen-only timer, until timer 100 starts
#define ZONEGS_SPARK		60		// sparkline samples (one per paint)

static ZuiWindow *		g_zui = NULL;
static HWND				s_strip = NULL;
static BOOL				s_bootTimer = FALSE;
static LONG				s_logSeen = 0;
static float			s_spark[ZONEGS_SPARK];
static int				s_sparkCount = 0;
static ULONGLONG		s_lastCpu = 0, s_lastWall = 0;
static int				s_cpuPct = -1;

//----------------------------------------------------------------------------
// Log
//----------------------------------------------------------------------------

static BOOL HasWord(const char *lower, const char *w) { return strstr(lower, w) != NULL; }

// The color the GS gave the line (LogAddC) wins; a line without color is classified by its text.
static int LogKind(BYTE type, const char *text)
{
	switch( type )
	{
	case LOGC_RED:
	case LOGC_LIGHTRED:
		return ZUI_LOG_ERROR;
	case LOGC_GREEN:
	case LOGC_BLUE:
	case 6:
		return ZUI_LOG_EVENT;
	}
	char lower[ZONEGS_LOGCOLS + 1];
	int i;
	for( i=0; text[i] && i<ZONEGS_LOGCOLS; i++ ) lower[i] = (text[i] >= 'A' && text[i] <= 'Z') ? text[i] + 32 : text[i];
	lower[i] = 0;
	if( HasWord(lower, "error") || HasWord(lower, "fail") || HasWord(lower, "warning") ) return ZUI_LOG_WARNING;
	if( HasWord(lower, "event") || HasWord(lower, "castle") || HasWord(lower, "square") ) return ZUI_LOG_EVENT;
	return ZUI_LOG_NORMAL;
}

static BOOL IsDigit(char c) { return c >= '0' && c <= '9'; }

static void LogAddLine(BYTE type, const char *text)
{
	SYSTEMTIME st;
	GetLocalTime(&st);
	const char *body = text;
	// LogAddTD already puts "HH:MM:SS " at the start: it becomes the line's time.
	if( IsDigit(text[0]) && IsDigit(text[1]) && text[2] == ':' && IsDigit(text[3]) && IsDigit(text[4]) &&
		text[5] == ':' && IsDigit(text[6]) && IsDigit(text[7]) && text[8] == ' ' )
	{
		st.wHour = (WORD)((text[0] - '0') * 10 + (text[1] - '0'));
		st.wMinute = (WORD)((text[3] - '0') * 10 + (text[4] - '0'));
		st.wSecond = (WORD)((text[6] - '0') * 10 + (text[7] - '0'));
		body = text + 9;
	}
	ZuiLogAddA(g_zui, LogKind(type, body), &st, body, 949);
}

static void LogCapture()
{
	LONG seq = gLogTextSeq;
	LONG n = seq - s_logSeen;
	if( n <= 0 ) return;
	s_logSeen = seq;
	if( n > ZONEGS_LOGLINES ) n = ZONEGS_LOGLINES;	// more than 30 between two reads: only the last 30
	int cur = m_cline;
	for( int k=n-1; k>=0; k-- )
	{
		int i = (cur - k + ZONEGS_LOGLINES * 2) % ZONEGS_LOGLINES;
		char line[ZONEGS_LOGCOLS];
		memcpy(line, LogText[i], ZONEGS_LOGCOLS - 1);
		line[ZONEGS_LOGCOLS - 1] = 0;
		if( line[0] == 0 ) continue;
		LogAddLine(LogTextViewType[i], line);
	}
}

//----------------------------------------------------------------------------
// Data
//----------------------------------------------------------------------------

// Connected = the socket has a peer and the peer is on the expected port. Only queries the socket.
static int SockState(SOCKET s, int port)
{
	if( s == INVALID_SOCKET || s == 0 ) return ZUI_STATE_OFF;
	sockaddr_in a;
	int len = sizeof(a);
	if( getpeername(s, (sockaddr *)&a, &len) != 0 ) return ZUI_STATE_OFF;
	if( ntohs(a.sin_port) != port ) return ZUI_STATE_OFF;
	return ZUI_STATE_ON;
}

static ULONGLONG FtU(const FILETIME &f) { return ((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime; }

static void Thousands(wchar_t *out, size_t size, int v)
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

static HMENU FindSubById(HMENU menu, UINT id)
{
	int n = menu ? GetMenuItemCount(menu) : 0;
	for( int i=0; i<n; i++ )
	{
		HMENU sub = GetSubMenu(menu, i);
		if( sub && GetMenuState(sub, id, MF_BYCOMMAND) != (UINT)-1 ) return sub;
	}
	return NULL;
}

static HMENU FindSubByText(HMENU menu, const wchar_t *text)
{
	int n = menu ? GetMenuItemCount(menu) : 0;
	for( int i=0; i<n; i++ )
	{
		wchar_t buf[64] = { 0 }, clean[64];
		GetMenuStringW(menu, i, buf, 63, MF_BYPOSITION);
		int o = 0;
		for( int k=0; buf[k] && o<63; k++ ) if( buf[k] != L'&' ) clean[o++] = buf[k];
		clean[o] = 0;
		if( _wcsicmp(clean, text) == 0 ) return GetSubMenu(menu, i);
	}
	return NULL;
}

static void Refresh()
{
	if( g_zui == NULL ) return;

	// Objects: players in game and live monsters.
	int players = 0, monsters = 0;
	for( int n=0; n<MAX_OBJECT; n++ )
	{
		if( gObj[n].Connected != CSS_GAMEPLAYING ) continue;
		if( gObj[n].Type == OBJTYPE_CHARACTER ) players++;
		else if( gObj[n].Type == OBJTYPE_MONSTER && gObj[n].Live ) monsters++;
	}
	if( s_sparkCount < ZONEGS_SPARK ) s_spark[s_sparkCount++] = (float)players;
	else
	{
		memmove(s_spark, s_spark + 1, sizeof(float) * (ZONEGS_SPARK - 1));
		s_spark[ZONEGS_SPARK - 1] = (float)players;
	}

	// Process: uptime, CPU (average since last paint), memory and threads.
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

	wchar_t upTxt[32], line2[96], cpuTxt[16], memTxt[24], thrTxt[24];
	if( up >= 86400 ) swprintf_s(upTxt, L"%dd %02d:%02d:%02d", (int)(up / 86400), (int)(up / 3600 % 24), (int)(up / 60 % 60), (int)(up % 60));
	else swprintf_s(upTxt, L"%02d:%02d:%02d", (int)(up / 3600), (int)(up / 60 % 60), (int)(up % 60));
	if( s_cpuPct >= 0 ) swprintf_s(cpuTxt, L"CPU %d%%", s_cpuPct); else wcscpy_s(cpuTxt, L"CPU —");
	if( memOk ) swprintf_s(memTxt, L"%d MB", (int)(pmc.WorkingSetSize / (1024 * 1024))); else wcscpy_s(memTxt, L"— MB");
	if( threads >= 0 ) swprintf_s(thrTxt, L"%d threads", threads); else wcscpy_s(thrTxt, L"— threads");
	swprintf_s(line2, L"%s · %s · %s", cpuTxt, memTxt, thrTxt);
	ZuiSetFooter(g_zui, ZuiTr(L"GameServer up for", L"GameServer no ar há", L"GameServer activo", L"GameServer đã chạy"), upTxt, line2);

	// Connections. Ranking only with DevilSquareEventConnect 0 and Event only with EventChipServerConnect
	// on (AllServerStart); otherwise the GS does not use the connection.
	int stJoin = SockState(wsJServerCli.GetSocket(), JoinServerPort);
	int stData = SockState(cDBSMng.wsCDBS[0].GetSocket(), DataServerPort);
	int stExDb = SockState(wsExDbCli.GetSocket(), 55906);
	int stRank = DevilSquareEventConnect == 0 ? SockState(wsRServerCli.GetSocket(), 44455) : ZUI_STATE_NONE;
	int stEvent = EventChipServerConnect != 0 ? SockState(wsEvenChipServerCli.GetSocket(), 44456) : ZUI_STATE_NONE;
	int stConnect = FindWindowW(L"EMU CS", NULL) != NULL ? ZUI_STATE_ON : ZUI_STATE_OFF;

	wchar_t gsTxt[32], exTxt[32], rkTxt[32], evTxt[32];
	const wchar_t *naoUsa = ZuiTr(L"not used", L"não usa", L"no se usa", L"không dùng");
	swprintf_s(gsTxt, L"%d on", players);
	swprintf_s(exTxt, L"55906 %s", stExDb == ZUI_STATE_ON ? L"on" : L"off");
	if( stRank == ZUI_STATE_NONE ) wcscpy_s(rkTxt, naoUsa); else swprintf_s(rkTxt, L"44455 %s", stRank == ZUI_STATE_ON ? L"on" : L"off");
	if( stEvent == ZUI_STATE_NONE ) wcscpy_s(evTxt, naoUsa); else swprintf_s(evTxt, L"44456 %s", stEvent == ZUI_STATE_ON ? L"on" : L"off");

	// The window classes are those of the running EMU ("EMU DS", "EMU JS", "EMU CS").
	ZuiServerItem items[7];
	ZeroMemory(items, sizeof(items));
	items[0].name = L"GameServer";		items[0].status = gsTxt;	items[0].state = ZUI_STATE_ON;	items[0].current = TRUE;
	items[1].name = L"DataServer";		items[1].status = stData == ZUI_STATE_ON ? L"on" : L"off";	items[1].state = stData;	items[1].wndClass = L"EMU DS";
	items[2].name = L"ExDB";			items[2].status = exTxt;	items[2].state = stExDb;	items[2].level = 1;
	items[3].name = L"Ranking";			items[3].status = rkTxt;	items[3].state = stRank;	items[3].level = 1;
	items[4].name = L"Event";			items[4].status = evTxt;	items[4].state = stEvent;	items[4].level = 1;
	items[5].name = L"JoinServer";		items[5].status = stJoin == ZUI_STATE_ON ? L"on" : L"off";	items[5].state = stJoin;	items[5].wndClass = L"EMU JS";
	items[6].name = L"ConnectServer";	items[6].status = stConnect == ZUI_STATE_ON ? L"on" : L"off";	items[6].state = stConnect;	items[6].wndClass = L"EMU CS";
	ZuiSetServers(g_zui, items, 7);

	// Cards.
	wchar_t plTxt[32], moTxt[32], evVal[32], evAcc[32];
	Thousands(plTxt, 32, players);
	Thousands(moTxt, 32, monsters);
	evAcc[0] = 0;
	const BLOODCASTLE_BRIDGE &bc = g_BloodCastle.m_BridgeData[0];
	if( bc.m_iBC_STATE == BLOODCASTLE_STATE_CLOSED && bc.m_iBC_REMAIN_MSEC > 0 )
	{
		int s = bc.m_iBC_REMAIN_MSEC / 1000;
		wcscpy_s(evVal, L"Blood Castle");
		if( s >= 3600 ) swprintf_s(evAcc, L"%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
		else swprintf_s(evAcc, L"%02d:%02d", s / 60, s % 60);
	}
	else if( bc.m_iBC_STATE == BLOODCASTLE_STATE_PLAYING )
	{
		wcscpy_s(evVal, L"Blood Castle");
		wcscpy_s(evAcc, ZuiTr(L"in progress", L"em jogo", L"en curso", L"đang diễn ra"));
	}
	else wcscpy_s(evVal, L"—");

	ZuiCard cards[3];
	ZeroMemory(cards, sizeof(cards));
	cards[0].label = ZuiTr(L"Players online", L"Jogadores online", L"Jugadores en línea", L"Người chơi trực tuyến");	cards[0].value = plTxt;	cards[0].spark = s_spark;	cards[0].sparkCount = s_sparkCount;
	cards[1].label = ZuiTr(L"Monsters alive", L"Monstros vivos", L"Monstruos vivos", L"Quái vật còn sống");		cards[1].value = moTxt;
	cards[2].label = ZuiTr(L"Next event", L"Próximo evento", L"Próximo evento", L"Sự kiện tiếp theo");		cards[2].value = evVal;	cards[2].accent = evAcc;	cards[2].smallValue = TRUE;
	ZuiSetCards(g_zui, cards, 3);

	wchar_t sub[96];
	if( GameServerPort > 0 ) swprintf_s(sub, L"GameServer · %s %d · ZoneEmu 97d", ZuiTr(L"port", L"porta", L"puerto", L"cổng"), GameServerPort);
	else wcscpy_s(sub, L"GameServer · ZoneEmu 97d");
	ZuiSetSubtitle(g_zui, sub);

	// Map mode (View → Map): the old screen did not draw the log; here neither.
	if( gCurPaintType == 1 )
	{
		wchar_t notice[160];
		swprintf_s(notice, ZuiTr(
			L"Map mode %d (View): the log is not drawn in this mode. View → Log Paint brings it back.",
			L"Modo mapa %d (Exibir): o log não é desenhado neste modo. Exibir → Mostrar log volta.",
			L"Modo mapa %d (Ver): el registro no se dibuja en este modo. Ver → Mostrar registro lo vuelve a mostrar.",
			L"Chế độ bản đồ %d (Xem): nhật ký không được vẽ ở chế độ này. Xem → Hiện nhật ký để hiện lại."), gCurPaintMapNumber + 1);
		ZuiLogSetNotice(g_zui, notice);
	}
	else ZuiLogSetNotice(g_zui, NULL);
}

//----------------------------------------------------------------------------
// Entrada
//----------------------------------------------------------------------------

// GS menus (GameServer.rc) in the 4 languages. The English one is the binary's text.
static void MenuTranslations()
{
	ZuiMenuTrPopup(IDM_EXIT,					L"&File", L"&Arquivo", L"&Archivo", L"&Tệp");
	ZuiMenuTr(ID_MENU_DISCONNECT,				L"All User Close", L"Desconectar todos", L"Desconectar a todos", L"Ngắt kết nối tất cả");
	ZuiMenuTr(ID_MENU_USERLOGOUT,				L"All User LogOut", L"Deslogar todos", L"Cerrar la sesión de todos", L"Đăng xuất tất cả");
	ZuiMenuTr(IDM_EXIT,							L"E&xit", L"&Sair", L"&Salir", L"&Thoát");
	ZuiMenuTrPopup(ID_LOAD_SHOP,				L"&Load", L"&Carregar", L"&Cargar", L"Tải &lại");
	ZuiMenuTr(ID_LOAD_MONSTERPOS,				L"&Monster Position Reload", L"Recarregar posição dos &monstros", L"Recargar posición de los &monstruos", L"Tải lại vị trí &quái vật");
	ZuiMenuTr(ID_LOAD_SHOP,						L"&Shop Reload", L"Recarregar &lojas", L"Recargar &tiendas", L"Tải lại &cửa hàng");
	ZuiMenuTr(ID_LOAD_ACCEPTIPLOAD,				L"IP Load", L"Carregar IPs", L"Cargar IPs", L"Tải danh sách IP");
	ZuiMenuTr(ID_MENUGAMESERVEROPTIONLOAD,		L"&Option Reload", L"Recarregar &opções", L"Recargar &opciones", L"Tải lại &tùy chọn");
	ZuiMenuTrPopup(ID_VIEW_LOG,					L"&View", L"&Exibir", L"&Ver", L"&Xem");
	ZuiMenuTr(ID_VIEW_LOG,						L"Log Paint", L"Mostrar log", L"Mostrar registro", L"Hiện nhật ký");
	ZuiMenuTr(ID_MAP_1,							L"Map1", L"Mapa 1", L"Mapa 1", L"Bản đồ 1");
	ZuiMenuTr(ID_MAP_2,							L"Map2", L"Mapa 2", L"Mapa 2", L"Bản đồ 2");
	ZuiMenuTr(ID_MAP_3,							L"Map3", L"Mapa 3", L"Mapa 3", L"Bản đồ 3");
	ZuiMenuTr(ID_MAP_4,							L"Map4", L"Mapa 4", L"Mapa 4", L"Bản đồ 4");
	ZuiMenuTrPopup(ID_MENUITEM_XMAS,			L"Etc", L"Outros", L"Otros", L"Khác");
	ZuiMenuTr(ID_MENUITEM_EVENT,				L"Dragon Event", L"Evento do Dragão", L"Evento del Dragón", L"Sự kiện Rồng");
	ZuiMenuTr(ID_MENUITEM_XMAS,					L"StartOfXMas Event", L"Começar o evento de Natal", L"Iniciar el evento de Navidad", L"Bắt đầu sự kiện Giáng sinh");
	ZuiMenuTr(ID_MENUITEM_FIRECRACKER,			L"FireCracker", L"Fogos de artifício", L"Fuegos artificiales", L"Pháo hoa");
	ZuiMenuTrPopup(ID_MENU_FIVECLOSE,			L"Msg", L"Avisos", L"Avisos", L"Thông báo");
	ZuiMenuTr(ID_MENU_FIVECLOSE,				L"5 Minute Close", L"Fechar em 5 minutos", L"Cerrar en 5 minutos", L"Đóng sau 5 phút");
	ZuiMenuTr(ID_MENU_THREECLOSE,				L"3 Minute Close", L"Fechar em 3 minutos", L"Cerrar en 3 minutos", L"Đóng sau 3 phút");
	ZuiMenuTr(ID_MENU_ONECLOSE,					L"1 Minute Close", L"Fechar em 1 minuto", L"Cerrar en 1 minuto", L"Đóng sau 1 phút");
	ZuiMenuTrPopup(IDM_ABOUT,					L"&Help", L"Aj&uda", L"Ay&uda", L"Trợ &giúp");
	ZuiMenuTr(IDM_ABOUT,						L"&About ...", L"&Sobre...", L"&Acerca de...", L"&Giới thiệu...");
}

static HMENU	s_popLoad = NULL;
static HMENU	s_popEvents = NULL;

// The texts the window does not ask for on each timer: rebuilt on entry and on each language change.
static void ApplyTexts()
{
	ZuiSetNavCaption(g_zui, ZuiTr(L"4 SERVERS · 97D", L"4 SERVIDORES · 97D", L"4 SERVIDORES · 97D", L"4 MÁY CHỦ · 97D"));
	ZuiSetTitle(g_zui, ZuiTr(L"Overview", L"Visão geral", L"Resumen", L"Tổng quan"));
	ZuiSetLogTitle(g_zui, ZuiTr(L"Log", L"Log", L"Registro", L"Nhật ký"));
	ZuiAction acts[2];
	ZeroMemory(acts, sizeof(acts));
	acts[0].label = ZuiTr(L"Reload data", L"Recarregar dados", L"Recargar datos", L"Tải lại dữ liệu");	acts[0].popup = s_popLoad;
	acts[1].label = ZuiTr(L"Start event", L"Iniciar evento", L"Iniciar evento", L"Bắt đầu sự kiện");		acts[1].popup = s_popEvents;	acts[1].primary = TRUE;
	ZuiSetActions(g_zui, acts, 2);
	ZuiLegacyStripSetPlaceholder(g_zui, ZuiTr(
		L"Viewport: the GS paints this line every 2 s, once the JoinServer and the DataServer answer.",
		L"Viewport: o GS pinta esta linha a cada 2 s, depois que o JoinServer e o DataServer respondem.",
		L"Viewport: el GS pinta esta línea cada 2 s, cuando el JoinServer y el DataServer responden.",
		L"Viewport: GS vẽ dòng này mỗi 2 giây, sau khi JoinServer và DataServer phản hồi."));
}

static void OnLanguage(int, void *)
{
	ApplyTexts();
	Refresh();
}

void ZoneGsAttach(HWND hWnd)
{
	if( !ZuiInit(hInst) ) return;

	ZuiConfig cfg;
	ZuiConfigDefaults(&cfg);
	cfg.subtitle		= L"GameServer · ZoneEmu 97d";
	cfg.initialWidth	= 1280;
	cfg.initialHeight	= 800;
	cfg.tileSlot		= 3;	// bottom right; the EMU takes the other three corners
	g_zui = ZuiAttach(hWnd, &cfg);
	if( g_zui == NULL ) return;

	// The top buttons open the usual submenus (same WM_COMMAND): Load, and Events (customs)
	// or Etc. The submenus are found before translation, by the binary's text.
	HMENU menu = ZuiGetMenu(g_zui);
	s_popEvents = FindSubByText(menu, L"Events");
	if( s_popEvents == NULL ) s_popEvents = FindSubById(menu, ID_MENUITEM_EVENT);
	s_popLoad = FindSubById(menu, ID_LOAD_SHOP);
	MenuTranslations();

	// gObjViewportPaint faz TextOut(hdc, 200, 0, ...): na faixa, sai em x=12, y=6.
	s_strip = ZuiCreateLegacyStrip(g_zui, 200 - 12, -6);
	ApplyTexts();
	ZuiSetLanguageCallback(OnLanguage, NULL);

	Refresh();
	if( SetTimer(hWnd, ZONEGS_TIMER, 1000, NULL) ) s_bootTimer = TRUE;
}

BOOL ZoneGsWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, LRESULT *result)
{
	if( g_zui == NULL ) return FALSE;
	if( message == WM_TIMER )
	{
		LogCapture();	// on every GS timer (up to 100 ms), so the 30-line buffer does not lose lines
		if( wParam == ZONEGS_TIMER )
		{
			Refresh();
			ZuiInvalidate(g_zui);
			*result = 0;
			return TRUE;
		}
		return FALSE;
	}
	return ZuiHandleMessage(g_zui, hWnd, message, wParam, lParam, result);
}

BOOL ZoneGsAbout(HWND hWnd)
{
	if( g_zui == NULL ) return FALSE;
	ZuiAboutInfo ai;
	ai.title		= L"GameServer 0.96.40 · 97d";
	ai.lines		= L"Copyright © 2026 ZoneDev\nCopyright © 2002 Webzen Inc.";
	ai.creditsTitle	= NULL;
	ai.credits		= NULL;
	return ZuiShowAbout(hWnd, &ai);
}

BOOL ZoneGsTimerPaint(HWND hWnd)
{
	if( g_zui == NULL || s_strip == NULL ) return FALSE;
	if( s_bootTimer )
	{
		KillTimer(hWnd, ZONEGS_TIMER);
		s_bootTimer = FALSE;
	}
	LogCapture();
	Refresh();
	ZuiInvalidate(g_zui);
	// The viewport is still painted (and counting gObjTotalUser) every 2 s, now in the band.
	ZuiLegacyStripClear(g_zui);
	gObjViewportPaint(s_strip, gCurPaintPlayer);
	return TRUE;
}

#endif
