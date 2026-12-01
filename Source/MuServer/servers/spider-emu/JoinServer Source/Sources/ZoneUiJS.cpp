// ZoneUiJS.cpp: the JoinServer cards in the "ZoneEmu" window (issue #115). The rest of the window is the
// common part (servers/spider-emu/ZoneUi/ZoneUiEmu.cpp). Only reads the counters the
// JoinServer already has: nothing here changes the network or the database.

#include "GInclude.h"

#if (ZONEEMU_UI == 1)

#include "Main.h"
#include "TServerManager.h"
#include "ZoneUiEmu.h"

#define ZONEJS_SPARK	60

static float	s_spark[ZONEJS_SPARK];
static int		s_sparkCount = 0;

extern volatile LONG	g_ZoneDbQueries;	// TDbManager.cpp (#115)
extern volatile LONG	g_ZoneDbErrors;

static int Cards(ZuiCard * c)
{
	static wchar_t gsTxt[32], accTxt[32], accMax[48], dbTxt[32], dbAcc[32];
	int acc = g_ServerManager.m_UserConnectedCount;
	ZoneEmuSpark(s_spark, &s_sparkCount, ZONEJS_SPARK, (float)acc);
	ZoneEmuThousands(gsTxt, 32, g_ServerManager.m_ServerConnectedCount);
	ZoneEmuThousands(accTxt, 32, acc);
	wchar_t mx[32];
	ZoneEmuThousands(mx, 32, MAX_USER);
	swprintf_s(accMax, ZuiTr(L"of %s", L"de %s", L"de %s", L"/ %s"), mx);

	c[0].label = ZuiTr(L"Accounts online", L"Contas online", L"Cuentas en línea", L"Tài khoản trực tuyến");			c[0].value = accTxt;	c[0].accent = accMax;	c[0].spark = s_spark;	c[0].sparkCount = s_sparkCount;
	c[1].label = ZuiTr(L"Connected GameServers", L"GameServers conectados", L"GameServers conectados", L"GameServer đã kết nối");	c[1].value = gsTxt;
	ZoneEmuThousands(dbTxt, 32, (int)g_ZoneDbQueries);
	swprintf_s(dbAcc, g_ZoneDbErrors == 1 ? ZuiTr(L"%d error", L"%d erro", L"%d error", L"%d lỗi") : ZuiTr(L"%d errors", L"%d erros", L"%d errores", L"%d lỗi"), (int)g_ZoneDbErrors);
	c[2].label = ZuiTr(L"Database queries", L"Consultas ao banco", L"Consultas a la base de datos", L"Truy vấn cơ sở dữ liệu");		c[2].value = dbTxt;		c[2].accent = dbAcc;
	return 3;
}

void ZoneUiJsAttach()
{
	if( ZoneEmuAttach(gHwnd, ZEMU_JOINSERVER, Cards) == FALSE ) return;
	ZoneEmuMenuFileHelp(TRUE, (BYTE)CMD_EXIT, (BYTE)CMD_ABOUT);
	ZuiMenuTrPopup((BYTE)CMD_ALLGSCLOSE,	L"&Options", L"&Opções", L"&Opciones", L"Tùy &chọn");
	ZuiMenuTr((BYTE)CMD_ALLGSCLOSE,			L"&Disconnect all GameServer", L"&Desconectar todos os GameServers", L"&Desconectar todos los GameServers", L"&Ngắt kết nối mọi GameServer");
	ZuiMenuTr((BYTE)CMD_ALLUSERCLOSE,		L"&Disconnect all Users", L"Desconectar todos os &usuários", L"Desconectar a todos los &usuarios", L"Ngắt kết nối mọi &người dùng");
}

#endif
