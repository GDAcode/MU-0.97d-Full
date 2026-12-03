#include "GInclude.h"
#include "GProtocol.h"
#include "Main.h"
#include "TServerManager.h"
#include "TServersConfig.h"

#include "UDPServerManager.h"

//-----------------------------------------------------------------------------------------------------------
//# Made by [RCZ]ShadowKing && Leo123[BoR];
//-----------------------------------------------------------------------------------------------------------

void CSProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize)
{
	g_Log.SetStatusText(g_Colors.White(), g_Colors.GreenYellow(), "%s ON_GO", MAIN_PROJECT_NAME);
	// ----
	switch (HeadCode)
	{
	case 0xF4:
	{
		switch (aRecv[3])
		{
			case CS_SERVER_SELECT:
			{
				ServerInfoReq(aIndex, MAKEWORD(aRecv[4], aRecv[5]));
			}
			break;

			/*
			case CS_CLIENT_CONNECT:
			{
				ServerListReq(aIndex);
			}
			break;
			*/

			case CS_CLIENT_CONNECT97:
			{
				ServerListReq97(aIndex);
			}
			break;

			default:
#ifdef DEBUG
				g_Log.LogAdd(g_Colors.Red(), "[CS_ProtocolCore] :: unknown packet Head(%02X) Size(%d)", HeadCode, iSize);
				g_Log.LogPacket_XS(g_Colors.Red(), "CS_ProtocolCore", aRecv);
#endif
				return;
		}
	}
		break;
	}
	// ----
	g_Log.SetStatusText(g_Colors.White(), g_Colors.SkyBlue(), "%s STATE_WAIT", MAIN_PROJECT_NAME);
}
//-----------------------------------------------------------------------------------------------------------

void CSConnectResultSend(int aIndex)
{
	PMSG_HELLO pMsg = { 0 };
	// ----
	pMsg.h.set(0x00, sizeof(pMsg));
	pMsg.result = 0x01;
	// ----
	// # Some problems with async send.. so we use unsync..
	// send(g_ServerManager.getSocket(aIndex), (char*)& pMsg, sizeof(pMsg), 0);
	g_ServerManager.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

//-----------------------------------------------------------------------------------------------------------
void ServerListReq(int aIndex)
{
	if (g_ServersConfig.GetServersCount() > 0)
	{
		CSServerListSend(aIndex);
	}
	else g_ServerManager.CloseClient(aIndex);	// SECURITY FIX (2026-12-02): was ServerDel, which freed the slot but left the socket open
}
//-----------------------------------------------------------------------------------------------------------
//#define PMHC_BYTE				0xC1

typedef struct
{
	PBMSG_HEAD	h;
	BYTE		type;
	char		Notice[256];
} PMSG_NOTICE, *LPPMSG_NOTICE;

void GCServerMsgStringSend(char *szMsg, int aIndex, BYTE type)
{
	PMSG_NOTICE	pNotice;
	//pNotice.h.c = PMHC_BYTE;
	pNotice.h.c = 0xC1;
	pNotice.h.headcode = 0x0D;
	pNotice.type = type;
	strcpy(pNotice.Notice, szMsg);
	pNotice.h.size = 4 + (strlen(pNotice.Notice) + 1);
	//DataSend(aIndex, (LPBYTE)&pNotice, pNotice.h.size);
	g_ServerManager.DataSend(aIndex, (LPBYTE)&pNotice, pNotice.h.size);
}

void sendWelcomeMessage(int aIndex)
{
	_MESSAGE * lpMessage;
	char notice[256];
	int totalOnline = 0;

	lpMessage = g_ServersConfig.getMessageByCode("welcome");
	if (lpMessage != NULL && lpMessage->Show)
	{
		wsprintf(notice, lpMessage->Text);
		GCServerMsgStringSend(notice, aIndex, 1);
	}
	lpMessage = g_ServersConfig.getMessageByCode("online_players_per_server");
	if (lpMessage != NULL && lpMessage->Show)
	{
		for (int i = 0; i < 10; i++)
		{
			if (g_UDPServerManager._serverInfo[i].ServerCode != -1)
			{
				totalOnline += g_UDPServerManager._serverInfo[i].UserCount;
				wsprintf(notice, lpMessage->Text, i + 1, g_UDPServerManager._serverInfo[i].UserCount);
				GCServerMsgStringSend(notice, aIndex, 1);
			}
		}
	}
	lpMessage = g_ServersConfig.getMessageByCode("total_players_online");
	if (lpMessage != NULL && lpMessage->Show)
	{
		wsprintf(notice, lpMessage->Text, totalOnline);
		GCServerMsgStringSend(notice, aIndex, 1);
	}
	lpMessage = g_ServersConfig.getMessageByCode("golden_welcome");
	if (lpMessage != NULL && lpMessage->Show)
	{
		wsprintf(notice, lpMessage->Text);
		GCServerMsgStringSend(notice, aIndex, 0);
	}
}
//-----------------------------------------------------------------------------------------------------------
void ServerListReq97(int aIndex)
{
	if (g_ServersConfig.GetServersCount() > 0)
	{
		CSServerListSend97(aIndex);
	}
	else
	{
		g_ServerManager.CloseClient(aIndex);	// SECURITY FIX (2026-12-02): was ServerDel, which freed the slot but left the socket open
	}
}
//-----------------------------------------------------------------------------------------------------------
void CSServerListSend97(int aIndex)
{
	register size_t PacketSize = g_ServersConfig.GetServersCount() * 4 + 6;
	UCHAR *ServerList = new unsigned char[PacketSize]();
	USHORT Count = 0;
	int Percent = 0;

	ServerList[0] = 0xC2;
	ServerList[3] = 0xF4;
	ServerList[4] = 0x02;
	ServerList[5] = 0x00;

	for (USHORT i = 0; i != g_ServersConfig.m_nTotalGroupsCount; i++)
	{
		_SERVERS * lpGroup = g_ServersConfig.GetGroupByIndex(i);
		for (USHORT n = 0; n != lpGroup->Count; n++)
		{
			_SERVER * lpServer = &lpGroup->Server[n];
			Percent = g_UDPServerManager.getPercentByServerCode(lpServer->ServerCode);
			// SECURITY FIX (2026-12-02): getPercentByServerCode returns a BYTE, so "not reported" (-1) arrives as 255
			// and "!= -1" was always true: servers that never reported (e.g. 55903, never started) were listed.
			if ((lpServer->Status) && (Percent != 0xFF))
			{
				memcpy(&ServerList[Count * 4 + 6], &lpServer->ServerCode, 2);
				ServerList[Count * 4 + 8] = Percent;
				ServerList[Count * 4 + 9] = 0xCC;
				ServerList[5]++;
				Count++;
			}
			else PacketSize -= 4;
		}
	}
	if (ServerList[5] > 0)
	{
		ServerList[1] = HIBYTE(PacketSize);
		ServerList[2] = LOBYTE(PacketSize);
		g_ServerManager.DataSend(aIndex, ServerList, PacketSize);
	}
	else
	{
		g_Log.LogAdd(g_Colors.BlueViolet(), "[GProtocol][CSServerListSend] :: No active server!");
		g_ServerManager.CloseClient(aIndex);	// SECURITY FIX (2026-12-02): was ServerDel, which freed the slot but left the socket open
	}
	delete[] ServerList;
}

void CSServerListSend(int aIndex)
{
	register size_t PacketSize = g_ServersConfig.GetServersCount() * 4 + 7;
	UCHAR *ServerList = new unsigned char[PacketSize]();
	USHORT Count = 0;
	int Percent = 0;
	// ----
	ServerList[0] = 0xC2;
	ServerList[3] = 0xF4;
	ServerList[4] = 0x06;
	ServerList[5] = 0x00;
	ServerList[6] = 0x00;
	// ----
	for (USHORT i = 0; i != g_ServersConfig.m_nTotalGroupsCount; i++)
	{
		_SERVERS * lpGroup = g_ServersConfig.GetGroupByIndex(i);
		// ----
		for (USHORT n = 0; n != lpGroup->Count; n++)
		{
			_SERVER * lpServer = &lpGroup->Server[n];
			// ----
			//			sprintf(g_SharedManager.m_Temp, "%s%d", SHARED_LOADPERCENT, lpServer->Port);
			// ----
			//			Percent = g_SharedManager.ReadMemoryInt(g_SharedManager.m_Temp);
			// ----
			if ((lpServer->Status) && (Percent != -1))
			{
				memcpy(&ServerList[Count * 4 + 7], &lpServer->ServerCode, 2);
				// ----
				ServerList[Count * 4 + 9] = Percent;
				// ----
				ServerList[6]++;
				Count++;
			}
			else PacketSize -= 4;
		}
	}
	// ----
	if (ServerList[6] > 0)
	{
		ServerList[1] = HIBYTE(PacketSize);
		ServerList[2] = LOBYTE(PacketSize);
		g_ServerManager.DataSend(aIndex, ServerList, PacketSize);
	}
	else
	{
		g_Log.LogAdd(g_Colors.BlueViolet(), "[GProtocol][CSServerListSend] :: No active server!");
		g_ServerManager.CloseClient(aIndex);	// SECURITY FIX (2026-12-02): was ServerDel, which freed the slot but left the socket open
	}
	// ----
	delete[] ServerList;
	/*register size_t PacketSize	= g_ServersConfig.GetServersCount() * 4 + 7;
	USHORT Count				= 0;
	int Percent					= 0;
	// ----
	ServerList List				= {0};
	// ----
	List.SubHead				= 0x06;
	// ----
	for(USHORT i = 0; i != g_ServersConfig.m_nTotalGroupsCount; i++)
	{
	_SERVERS * lpGroup = g_ServersConfig.GetGroupByIndex(i);
	// ----
	for(USHORT n = 0; n != lpGroup->Count; n++)
	{
	_SERVER * lpServer = &lpGroup->Server[n];
	// ----
	sprintf(g_SharedManager.m_Temp, "%s%d", SHARED_LOADPERCENT, lpServer->Port);
	// ----
	Percent = g_SharedManager.ReadMemoryInt(g_SharedManager.m_Temp);
	// ----
	if((lpServer->Status) && (Percent != -1))
	{
	memcpy(&List.Servers[Count].ServerCode, &lpServer->ServerCode, 2);
	// ----
	List.Servers[Count].Percent = 0;
	List.Servers[Count].UNK = 0;
	// ----
	List.ServersCountH = SET_NUMBERH((Count + 1));
	List.ServersCountL = SET_NUMBERL((Count + 1));
	Count++;
	}
	else PacketSize -= 4;
	}
	}
	// ----
	if((Count + 1) > 0)
	{
	List.h.set(0xF4, PacketSize);
	// ----
	g_ServerManager.DataSend(aIndex, (LPBYTE)&List, PacketSize);
	g_Log.LogAdd(g_Colors.Orange(), "%d", sizeof(List));
	}
	else
	{
	g_Log.LogAdd(g_Colors.BlueViolet(), "[GProtocol][CSServerListSend] :: No active server!");
	g_ServerManager.CloseClient(aIndex);	// SECURITY FIX (2026-12-02): was ServerDel, which freed the slot but left the socket open
	}*/
}
//-----------------------------------------------------------------------------------------------------------

void ServerInfoReq(int aIndex, USHORT ServerCode)
{
	GS_CONNECT_INFO pMsg = { 0 };
	// ----
	pMsg.h.set(0xF4, sizeof(pMsg));
	pMsg.SubHead = 0x03;
	// ----
	_SERVER * lpServer = g_ServersConfig.GetServerByCode(ServerCode);
	// ----
	// SECURITY FIX (2026-12-03) (audit N32): F4 03 answered for any configured code, including servers hidden
	// with Show="0" (and empty slots with code 0) or servers that never reported load (not running). Only answer
	// for the same servers the list (CSServerListSend97) shows: Show=true and alive in the UDP load reports.
	if (lpServer != NULL && lpServer->ServerCode == ServerCode && lpServer->Status == false)
	{
		g_Log.LogAdd(g_Colors.Red(), "[GProtocol][ServerInfoReq] :: [%d] refused: server hidden (Show=0)", ServerCode);
		lpServer = NULL;
	}
	if (lpServer != NULL && lpServer->ServerCode == ServerCode && g_UDPServerManager.getPercentByServerCode(lpServer->ServerCode) == 0xFF)
	{
		g_Log.LogAdd(g_Colors.Red(), "[GProtocol][ServerInfoReq] :: [%d] refused: server not alive", ServerCode);
		lpServer = NULL;
	}
	if (lpServer != NULL && lpServer->ServerCode == ServerCode && lpServer->IP[0] != 0)
	{
		// SECURITY FIX (2026-12-03) (audit N32): IP is char[30] in the config, pMsg.IP is char[16]: copy at most 15.
		size_t IpLen = strlen(lpServer->IP);
		if (IpLen > sizeof(pMsg.IP) - 1) IpLen = sizeof(pMsg.IP) - 1;
		memcpy(&pMsg.IP, &lpServer->IP, IpLen);
		pMsg.Port = lpServer->Port;
		// ----
		g_ServerManager.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		// ----
		g_Log.LogAdd(g_Colors.BlueViolet(), "[GProtocol][ServerInfoReq] :: [%d] Server Selected!", ServerCode);
	}
}
//-----------------------------------------------------------------------------------------------------------