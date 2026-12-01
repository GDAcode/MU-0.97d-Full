// 
// Database server socket manager
// 
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "Gamemain.h"
#include "Gameserver.h"
#include "User.h"
#include "..\\Include\\Prodef.h"
#include "..\\Include\\SProdef.h"
#include "..\\Common\\winutil.h"
#include "DSprotocol.h"
#include "Protocol.h"
#include "wsJoinServerCli.h"
#include "DBSockMng.h"


extern char	DataServerIp[];
extern wsJoinServerCli	wsExDbCli;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
DBSockMng	cDBSMng;


DBSockMng::DBSockMng()
{
	m_ActiveServer = -1;	
}

DBSockMng::~DBSockMng()
{

}

void DBSockMng::Connect()
{

	if( wsCDBS[0].GetSocket() == INVALID_SOCKET )
	{
		BOOL result;
		
		wsCDBS[0].CreateSocket(ghWnd);
		wsCDBS[0].SetProtocolCore(DataServerProtocolCore);
		result = wsCDBS[0].Connect(DataServerIp, DataServerPort, WM_ASS_DATACLIMSG);
		if( result == FALSE ) 
		{
			LogAdd(lMsg.Get(403), DataServerIp, DataServerPort);
			wsCDBS[0].Close();
		}
		else
		{
			LogAdd(lMsg.Get(402), DataServerIp, DataServerPort);
			m_ActiveServer = 0;
			DataServerLogin(0);
		}
	}

	if( wsCDBS[1].GetSocket() == INVALID_SOCKET )
	{
		BOOL result;

		wsCDBS[1].CreateSocket(ghWnd);
		wsCDBS[1].SetProtocolCore(DataServerProtocolCore);
		result = wsCDBS[1].Connect(DataServerIp, DataServerPort+2, WM_ASS_DATACLIMSG+1);
		if( result == FALSE ) 
		{
			LogAdd(lMsg.Get(403), DataServerIp, DataServerPort+2);
			wsCDBS[1].Close();
		}
		else
		{			
			LogAdd(lMsg.Get(402), DataServerIp, DataServerPort+2);
			
			// 활성된 서버가 없었다면..
			if( m_ActiveServer == -1 ) 
			{
				m_ActiveServer = 1;
			}
			DataServerLogin(1);
		}
	}

	// 0.96.40 (0x0040E2F0): the ExDB goes in here, and is reconnected by the same 10 s timer.
	if( wsExDbCli.GetSocket() == INVALID_SOCKET )
	{
		wsExDbCli.CreateSocket(ghWnd);
		ExDataServerConnect(DataServerIp, WM_ASS_EXDATACLIMSG);
	}
}

void DBSockMng::ActiveChange()
{
	m_ActiveServer == 0 ? m_ActiveServer = 1 : m_ActiveServer = 0;
	LogAdd("Active DB Change");
}

int DBSockMng::Send(char *buf, int len)
{
	if( m_ActiveServer >= 2 ) return FALSE;
	if( m_ActiveServer < 0 ) return FALSE;

	//LogAdd("Buffer [%x] ", buf[1]);
	if( wsCDBS[m_ActiveServer].DataSend(buf, len) == FALSE )
	{
		ActiveChange();
		wsCDBS[m_ActiveServer].DataSend(buf, len);
	}	
	return TRUE;
}

int DBSockMng::Send(int server, char *buf, int len)
{
	if( server >= 2 ) return FALSE;
	if( server < 0 ) return FALSE;

	if( wsCDBS[server].DataSend(buf, len) == FALSE )
	{
		ActiveChange();
	}
	return TRUE;
}

/*
void GMDataClientMsgProc(WPARAM wParam, LPARAM lParam)
{
	switch( WSAGETSELECTEVENT( lParam ) )
	{
	case FD_READ :
		wsDataCli.DataRecv();
		break;
	case FD_WRITE :
		wsDataCli.FDWRITE_MsgDataSend();
		break;
	case FD_CLOSE :
		LogAddC(LOGC_RED,lMsg.Get(406));
		SendMessage(ghWnd, WM_CLOSE, 0,0);
		break;
	}
}
*/

int DBSockMng::MsgProc(int line, WPARAM wParam, LPARAM lParam)
{
	switch( WSAGETSELECTEVENT( lParam ) )
	{
	case FD_READ :
		wsCDBS[line].DataRecv();
		break;
	case FD_WRITE :
		wsCDBS[line].FDWRITE_MsgDataSend();
		break;
	case FD_CLOSE :	
		wsCDBS[line].Close();
		//LogAddC(LOGC_RED,lMsg.Get(406));
		//SendMessage(ghWnd, WM_CLOSE, 0,0);
		break;
	}
	return TRUE;
}

