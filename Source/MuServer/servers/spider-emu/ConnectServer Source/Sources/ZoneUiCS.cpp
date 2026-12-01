// ZoneUiCS.cpp: the ConnectServer cards and buttons in the "ZoneEmu" window (issue #115). The rest
// of the window is the common part (servers/spider-emu/ZoneUi/ZoneUiEmu.cpp). Read-only of data the
// ConnectServer already has: nothing here changes the network.

#include "GInclude.h"

#if (ZONEEMU_UI == 1)

#include "Main.h"
#include "TServerManager.h"
#include "TServersConfig.h"
#include "UDPServerManager.h"
#include "ZoneUiEmu.h"

#define ZONECS_SPARK	60

static float	s_spark[ZONECS_SPARK];
static int		s_sparkCount = 0;

static int Cards(ZuiCard * c)
{
	static wchar_t conTxt[32], srvTxt[32], srvAcc[32], plTxt[32], plAcc[48];
	int con = g_ServerManager.m_ConnectedCount;
	ZoneEmuSpark(s_spark, &s_sparkCount, ZONECS_SPARK, (float)con);
	ZoneEmuThousands(conTxt, 32, con);
	ZoneEmuThousands(srvTxt, 32, g_ServersConfig.GetServersCount());
	swprintf_s(srvAcc, g_ServersConfig.m_nTotalGroupsCount == 1 ? ZuiTr(L"%d group", L"%d grupo", L"%d grupo", L"%d nhóm") : ZuiTr(L"%d groups", L"%d grupos", L"%d grupos", L"%d nhóm"), g_ServersConfig.m_nTotalGroupsCount);

	// Players: the sum of the last UserCount each GS sent over UDP (UDPServerManager). A GS
	// that never sent stays with Percent 0xFF (initialize, in CServersConfig::Read) and does not count; without the
	// list read, the table was not even initialized.
	int players = 0, reporting = 0;
	for( int i=0; g_ServersConfig.GetServersCount() > 0 && i<(int)(sizeof(g_UDPServerManager._serverInfo) / sizeof(g_UDPServerManager._serverInfo[0])); i++ )
	{
		const SERVER_INFO &s = g_UDPServerManager._serverInfo[i];
		if( s.ServerCode < 0 || s.Percent == 0xFF ) continue;
		players += s.UserCount;
		reporting++;
	}
	if( reporting > 0 )
	{
		ZoneEmuThousands(plTxt, 32, players);
		swprintf_s(plAcc, L"%d GS", reporting);
	}
	else
	{
		wcscpy_s(plTxt, L"—");
		plAcc[0] = 0;
	}

	c[0].label = ZuiTr(L"Active connections", L"Conexões ativas", L"Conexiones activas", L"Kết nối đang hoạt động");		c[0].value = conTxt;	c[0].spark = s_spark;	c[0].sparkCount = s_sparkCount;
	c[1].label = ZuiTr(L"Servers in the list", L"Servidores na lista", L"Servidores en la lista", L"Máy chủ trong danh sách");	c[1].value = srvTxt;	c[1].accent = srvAcc;
	c[2].label = ZuiTr(L"Players (GS UDP)", L"Jogadores (UDP dos GS)", L"Jugadores (UDP de los GS)", L"Người chơi (UDP từ GS)");	c[2].value = plTxt;		c[2].accent = plAcc;
	return 3;
}

// The buttons send the same WM_COMMAND as the Options and Help menus (Main::OnCmd).
static void Actions()
{
	ZuiAction acts[2];
	ZeroMemory(acts, sizeof(acts));
	acts[0].label = ZuiTr(L"Uptime", L"Tempo no ar", L"Tiempo activo", L"Thời gian chạy");		acts[0].cmd = (BYTE)CMD_UPTIME;
	acts[1].label = ZuiTr(L"Reload list", L"Recarregar lista", L"Recargar lista", L"Tải lại danh sách");	acts[1].cmd = (BYTE)CMD_RELOADCONFIG;	acts[1].primary = TRUE;
	ZuiSetActions(ZoneEmuWindow(), acts, 2);
}

void ZoneUiCsAttach()
{
	if( ZoneEmuAttach(gHwnd, ZEMU_CONNECTSERVER, Cards) == FALSE ) return;
	ZoneEmuMenuFileHelp(TRUE, (BYTE)CMD_EXIT, (BYTE)CMD_ABOUT);
	ZuiMenuTrPopup((BYTE)CMD_RELOADCONFIG,	L"&Options", L"&Opções", L"&Opciones", L"Tùy &chọn");
	ZuiMenuTr((BYTE)CMD_RELOADCONFIG,		L"&Reload servers and welcome messages", L"&Recarregar servidores e mensagens de boas-vindas", L"&Recargar servidores y mensajes de bienvenida", L"Tải &lại máy chủ và lời chào");
	ZuiMenuTr((BYTE)CMD_UPTIME,				L"&Uptime", L"&Tempo no ar", L"&Tiempo activo", L"Thời gian &chạy");
	Actions();
	ZoneEmuOnLanguage(Actions);
}

#endif
