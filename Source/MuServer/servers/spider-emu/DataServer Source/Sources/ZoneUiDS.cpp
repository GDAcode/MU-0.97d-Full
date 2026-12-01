// ZoneUiDS.cpp: the DataServer cards in the "ZoneEmu" window (issue #115). The rest of the window is the
// common part (servers/spider-emu/ZoneUi/ZoneUiEmu.cpp). Only reads counters the
// DataServer already has: nothing here changes the network or the database.

#include "GInclude.h"

#if (ZONEEMU_UI == 1)

#include "Main.h"
#include "TDSManager.h"
#include "TRSManager.h"
#include "TESManager.h"
#include "TEXManager.h"
#include "ZoneUiEmu.h"

#define ZONEDS_SPARK	60

static float	s_spark[ZONEDS_SPARK];
static int		s_sparkCount = 0;

// GameServers connected on an IOCP port (the slots with m_State connected).
static int IocpConnected(IOCP &io)
{
	int n = 0;
	for( int i=0; i<MAX_OBJECT; i++ ) if( io.isConnected(i) ) n++;
	return n;
}

extern volatile LONG	g_ZoneDbQueries;	// TDbManager.cpp (#115)
extern volatile LONG	g_ZoneDbErrors;

static int Cards(ZuiCard * c)
{
	static wchar_t conTxt[32], gsTxt[48], dbTxt[32], dbAcc[32];
	int con = g_ConnectedCount;
	ZoneEmuSpark(s_spark, &s_sparkCount, ZONEDS_SPARK, (float)con);
	ZoneEmuThousands(conTxt, 32, con);
	swprintf_s(gsTxt, L"%d · %d · %d", IocpConnected(g_EXManager), IocpConnected(g_RSManager), IocpConnected(g_ESManager));
	ZoneEmuThousands(dbTxt, 32, (int)g_ZoneDbQueries);
	swprintf_s(dbAcc, g_ZoneDbErrors == 1 ? ZuiTr(L"%d error", L"%d erro", L"%d error", L"%d lỗi") : ZuiTr(L"%d errors", L"%d erros", L"%d errores", L"%d lỗi"), (int)g_ZoneDbErrors);

	c[0].label = ZuiTr(L"DataServer connections", L"Conexões no DataServer", L"Conexiones en el DataServer", L"Kết nối tới DataServer");		c[0].value = conTxt;	c[0].spark = s_spark;	c[0].sparkCount = s_sparkCount;
	c[1].label = ZuiTr(L"GS on ExDB · Ranking · Event", L"GS em ExDB · Ranking · Event", L"GS en ExDB · Ranking · Event", L"GS ở ExDB · Ranking · Event");	c[1].value = gsTxt;
	c[2].label = ZuiTr(L"Database queries", L"Consultas ao banco", L"Consultas a la base de datos", L"Truy vấn cơ sở dữ liệu");			c[2].value = dbTxt;		c[2].accent = dbAcc;
	return 3;
}

void ZoneUiDsAttach()
{
	if( ZoneEmuAttach(gHwnd, ZEMU_DATASERVER, Cards) == FALSE ) return;
	ZoneEmuMenuFileHelp(FALSE, 0, (BYTE)CMD_ABOUT);
}

#endif
