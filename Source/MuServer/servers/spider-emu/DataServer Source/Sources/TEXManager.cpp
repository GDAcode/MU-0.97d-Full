// ExDB inside the DataServer (#138). Copy of "ExDB Source/Sources/TServerManager.cpp" with the colliding names
// renamed (CServerManager -> CEXManager, g_ServerManager -> g_EXManager, g_DbManager ->
// g_EXDbManager, tagSERVER_DATA/tagUSER_DATA, m_ServObj/m_UserObj, MAX_USER, SLOT_FREE).
#include "GInclude.h"
#include "TEXManager.h"
#include "TDbManager.h"
#include "Main.h"

//-------------------------------------------------------------------------------------------------------------------------------------------
// # Made by Leo123[BoR] && huihui
// # huihui : added tagEX_SERVER_DATA Clear , tagEX_USER_DATA Clear

//-------------------------------------------------------------------------------------------------------------------------------------------

tagEX_SERVER_DATA	m_ExServObj[MAX_OBJECT];
tagEX_USER_DATA	m_ExUserObj[EX_MAX_USER];
CEXManager	g_EXManager;
//-------------------------------------------------------------------------------------------------------------------------------------------

void tagEX_SERVER_DATA::Clear()
{
	memset(m_szServerName, 0, sizeof(m_szServerName));
	// ----
	m_Index					= EX_SLOT_FREE;
	m_ServerCode			= EX_SLOT_FREE;
	m_Port					= EX_SLOT_FREE;
	m_ConnectedCount		= 0;
	m_MaxUser				= 0;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void tagEX_USER_DATA::Clear()
{
	memset(m_szAccountID, 0 , sizeof(m_szAccountID));
	// ----
	m_ServerIndex			= EX_SLOT_FREE;
	m_ServerCode			= EX_SLOT_FREE;
	iUserNumber				= EX_SLOT_FREE;
	nNumber					= 0;
	BillCheckTimer			= 0;
	BillCheckSendTimer		= 0;
	m_bRequestMapSvrMove	= false;
}
//-------------------------------------------------------------------------------------------------------------------------------------------


CEXManager::CEXManager(void)
{
	Init();
}
//-------------------------------------------------------------------------------------------------------------------------------------------

CEXManager::~CEXManager(void)
{
	// ----
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void CEXManager::Init()
{
	m_ServerConnectedCount		= 0;
	m_ServerLoggedCount			= 0;
	// ----
	for(int i = 0 ; i != MAX_OBJECT ; i++)
	{
		m_ExServObj[i].Clear();
	}
	// ----
	for(int i = 0 ; i != EX_MAX_USER ; i++)
	{
		m_ExUserObj[i].Clear();
	}
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void CEXManager::OnError(const char * szMessage, ...)
{
	g_Log.VLogAddFormat(g_Colors.Red(), szMessage);
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void CEXManager::OnMessage(const char * szMessage, ...)
{
	g_Log.VLogAddFormat(g_Colors.Green(), szMessage);
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void CEXManager::OnRecv(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize)
{
	ExProtocolCore(aIndex, HeadCode, aRecv, iSize);
	//JSProtocolCore(aIndex, HeadCode , aRecv , iSize);
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void CEXManager::OnSearch(int aIndex)
{

}
//-------------------------------------------------------------------------------------------------------------------------------------------

void CEXManager::OnConnect(int aIndex)
{
	g_Log.LogAdd(g_Colors.Blue(), "[CEXManager][OnConnect] :: index(%d)", aIndex);
	// ----
	m_ServerConnectedCount++;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void CEXManager::OnDisconnect(int aIndex)
{
	g_Log.LogAdd(g_Colors.Blue(), "[CEXManager][OnDisconnect] :: index(%d)", aIndex);
	// ----
	DelServer(aIndex);
	// ----
	m_ServerConnectedCount--;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool CEXManager::IsCodeExist(int ServerCode)
{
	bool bReturn = false;
	// ----
	for(int i = 0 ; i != MAX_OBJECT ; i++)
	{
		tagEX_SERVER_DATA * lpServ = & m_ExServObj[i];
		// ----
		if(lpServ->m_ServerCode == ServerCode)
		{
			bReturn = true;
			// ----
			break;
		}
	}
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool CEXManager::AddServer(int ServerIndex,int ServerCode, char * szServerName, int Port)
{
	bool bReturn = false;
	// ----
	g_Log.LogAdd(g_Colors.Blue(), "[CEXManager][AddServer] :: Index(%d) Code(%d) Name(%s)",ServerIndex ,
		ServerCode, szServerName);
	// ----
	if(IsCodeExist(ServerCode) == false)
	{
		tagEX_SERVER_DATA * lpServ = & m_ExServObj[ServerIndex];
		// ----
		memcpy(lpServ->m_szServerName, szServerName, sizeof(lpServ->m_szServerName));
		// ----
		lpServ->m_Port			= Port;
		lpServ->m_ServerCode	= ServerCode;
		lpServ->m_Index			= ServerIndex;
		// ----
		m_ServerLoggedCount++;
		// ----
		bReturn = true;
	}
	else
	{
		g_Log.LogAdd(g_Colors.Red(), "[CEXManager][AddServer] :: GS(%s) trying to connect with a ServerCode(%d) already used",
			szServerName, ServerCode);
	}
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void CEXManager::DelServer(int ServerIndex)
{
	g_Log.LogAdd(g_Colors.Blue(), "[CEXManager][DelServer] :: Index(%d)", ServerIndex);
	// ----
	tagEX_SERVER_DATA * lpServ = & m_ExServObj[ServerIndex];
	// ----

	/*
	for (int i = 0; i != EX_MAX_USER; i++)
	{
		if(m_ExUserObj[i].m_ServerIndex == ServerIndex)
		{
			DelUserByIndex(i);
		}
	}
	*/

	// ----
	char szTemp[100] = {0};
	// ----
//	sprintf(szTemp, "%s%d", SHARED_LOADPERCENT, lpServ->m_Port);
	// ----
//	g_SharedManager.WriteMemoryInt(szTemp, -1);
	// ----
	lpServ->Clear();
}
//-------------------------------------------------------------------------------------------------------------------------------------------

int CEXManager::GetPortByCode(int ServerCode)
{
	for(int i = 0 ; i != MAX_OBJECT ; i++)
	{
		tagEX_SERVER_DATA * lpServ = & m_ExServObj[i];
		// ----
		if(lpServ->m_ServerCode == ServerCode)
		{
			return lpServ->m_Port;
		}
	}
	// ----
	return 0;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool CEXManager::AddUser(int ServerIndex, char * szAccountID, char * szIP, short nNumber)
{
	bool bReturn	= false;
	// ----
	g_Log.LogAdd(g_Colors.Blue(), "[CEXManager][AddUser] :: Index(%d) ID(%s)", ServerIndex,
		szAccountID);
	// ----
	tagEX_SERVER_DATA * lpServ = & m_ExServObj[ServerIndex];
	// ----
	if(ServerIndex == lpServ->m_Index)
	{
		for(int i = 0 ; i != EX_MAX_USER ; i++)
		{
			tagEX_USER_DATA * lpUser = & m_ExUserObj[i];
			// ----
			if(lpUser->m_szAccountID[0] == 0)
			{
				if(lpUser->m_szAccountID[1] == 0)
				{
					memcpy(lpUser->m_szAccountID, szAccountID, 10);
					// ----
					lpUser->m_ServerIndex			= ServerIndex;
					lpUser->iUserNumber				= m_UserConnectedCount;
					lpUser->nNumber					= nNumber;	// aIndex from GS
					lpUser->m_ServerCode			= m_ExServObj[ServerIndex].m_ServerCode;
					lpUser->m_bRequestMapSvrMove	= false;
					lpUser->BillCheckTimer			= GetTickCount();
					lpUser->BillCheckSendTimer		= GetTickCount();
					// ----
					lpServ->m_ConnectedCount++;
					// ----
					m_UserConnectedCount++;
					// ----
					bReturn = true;
					// ----
					g_EXDbManager.ExecFormat("EXEC WZ_CONNECT_MEMB '%s','%s','%s'", szAccountID, m_ExServObj[ServerIndex].m_szServerName, szIP);
					// ----
					g_EXDbManager.Fetch();
					g_EXDbManager.Clear();
					// ----
					break;
				}
				else continue;
			}
			else continue;
		}
	}
	else
	{
		g_Log.LogAdd(g_Colors.Red(), "[CEXManager][AddUser] :: Trying add user to non active GS(%d)", ServerIndex);
	}
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

/*
void CEXManager::DelUser(const char * szAccountID)
{
	g_Log.LogAdd(g_Colors.Blue(), "[CEXManager][DelUser] :: ID(%s)", szAccountID);
	// ----
	DelUserByIndex(GetUserIndexByID(szAccountID));
}
*/

//-------------------------------------------------------------------------------------------------------------------------------------------

/*
bool CEXManager::CheckUser(const char * szAccountID)
{
	bool bReturn		= false;
	// ----
	int nIndex			= EX_SLOT_FREE;
	char AccountID[11]	= {0};
	USHORT isOnline		= 0;
	// ----
	g_Log.LogAdd(g_Colors.Blue(), "[CEXManager][CheckUser] :: ID(%s)", szAccountID);
	// ----
	nIndex = GetUserIndexByID(szAccountID);
	// ----
	if(g_EXDbManager.ExecFormat("SELECT * FROM MEMB_STAT WHERE memb___id='%s'", szAccountID) == true)
	{
		if(g_EXDbManager.Fetch() == SQL_SUCCESS)
		{
			g_EXDbManager.GetStr("memb___id", AccountID);
			// ----
			if(strcmp(AccountID, szAccountID) == 0) // point here
			{
				isOnline = g_EXDbManager.GetInt("ConnectStat");
				// ----
				if(isOnline != 1)
				{
					if(0 <= nIndex && EX_MAX_USER > nIndex)
					{
						if(m_ExUserObj[nIndex].m_bRequestMapSvrMove == true)
						{
							DelUserByIndex(nIndex);
							// ----
							bReturn = true;
						}
					}
				}
				else
				{
					g_Log.LogAdd(g_Colors.LimeGreen(), "[CEXManager][CheckUser] :: Account [%s] is already connected with state %d", szAccountID, isOnline);
					// ----
					bReturn = true;
				}
			}
		}
	}
	// ----
	g_EXDbManager.Clear();
	// ----
	return bReturn;
}
*/

//-------------------------------------------------------------------------------------------------------------------------------------------

bool CEXManager::UserExist(const char * szAccountID)
{
	bool bReturn	= false;
	// ----
	g_Log.LogAdd(g_Colors.Blue(), "[CEXManager][UserExist] :: ID(%s)", szAccountID);
	// ----
	if(GetUserIndexByID(szAccountID) != EX_SLOT_FREE)
	{
		bReturn = true;
	}
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

int CEXManager::GetUserIndexByID(const char * szAccountID)
{
	int iReturn		= EX_SLOT_FREE;
	// ----
	g_Log.LogAdd(g_Colors.Blue(), "[CEXManager][GetUserIndexByID] :: ID(%s)", szAccountID);
	// ----
	for(int i = 0 ; i != EX_MAX_USER ; i++)
	{
		tagEX_USER_DATA * lpUser = & m_ExUserObj[i];
		// ----
		if(lpUser->m_szAccountID[0] == szAccountID[0])
		{
			if(lpUser->m_szAccountID[1] == szAccountID[1])
			{
				if(strcmp(lpUser->m_szAccountID, szAccountID) == 0)
				{
					iReturn = i;
					break;
				}
				else continue;
			}
			else continue;
		}
		else continue;
	}
	// ----
	return iReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

/*
void CEXManager::DelUserByIndex(int nIndex)
{
	if(0 <= nIndex && EX_MAX_USER > nIndex)
	{
		tagEX_USER_DATA * lpUser = & m_ExUserObj[nIndex];
		// ----
		g_Log.LogAdd(g_Colors.Blue(), "[CEXManager][DelUserByIndex] :: ID(%s)", lpUser->m_szAccountID);
		// ----
		m_ExServObj[lpUser->m_ServerIndex].m_ConnectedCount--;
		// ----
		g_EXDbManager.ExecFormat("EXEC WZ_DISCONNECT_MEMB '%s'", lpUser->m_szAccountID);
		g_EXDbManager.Fetch();
		g_EXDbManager.Clear();
		// ----
		// do delete send c1 xx 07/09 # wrong userindex || both for vip system. omg no regular d/c function in gs :O
		SDHP_USER_DISCONNECT pMsg	=	{0};
		// ----
		pMsg.h.set(0x09, sizeof(pMsg));
		// ----
		memcpy(pMsg.AccountID, lpUser->m_szAccountID, sizeof(lpUser->m_szAccountID));
		// ----
		pMsg.aIndex	= lpUser->nNumber;
		// ----
		g_EXManager.DataSendAll((LPBYTE)&pMsg, pMsg.h.size);
		// ----
		lpUser->Clear();
		// ----
		m_UserConnectedCount--;
	}
}
*/

//-------------------------------------------------------------------------------------------------------------------------------------------

/*
void CEXManager::StuckAccountScan()
{
	int ActualTime = GetTickCount();
	// ----
	for(int i = 0; i != EX_MAX_USER; i++)
	{
		tagEX_USER_DATA * lpUser = & m_ExUserObj[i];
		// ----
		if(lpUser->m_bRequestMapSvrMove == true)
		{
			if((ActualTime - lpUser->m_nMoveMapTime) <= 15000)
			{
				lpUser->m_bRequestMapSvrMove == false;
				// ----
				DelUserByIndex(lpUser->iUserNumber);
				// ----
				g_Log.LogAdd(g_Colors.HotPink(), "[CEXManager][StuckAccountScan] :: Account [%s] was unstucked!",
					lpUser->m_szAccountID);
			}
		}
	}
}
*/

//-------------------------------------------------------------------------------------------------------------------------------------------