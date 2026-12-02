#include "GInclude.h"
#include "TServerManager.h"
#include "TDbManager.h"
#include "Main.h"

tagSERVER_DATA	m_ServObj[MAX_OBJECT];
CServerManager	g_ServerManager;

void tagSERVER_DATA::Clear()
{
	memset(m_szServerName, 0, sizeof(m_szServerName));
	m_Index = SLOT_FREE;
	m_ServerCode = SLOT_FREE;
	m_Port = SLOT_FREE;
	m_ConnectedCount = 0;
}

CServerManager::CServerManager(void)
{
	Init();
}

CServerManager::~CServerManager(void)
{
}

void CServerManager::Init()
{
	m_ServerConnectedCount = 0;
	m_ServerLoggedCount = 0;
	for (int i = 0; i != MAX_OBJECT; i++)
	{
		m_ServObj[i].Clear();
	}
}

void CServerManager::OnError(const char * szMessage, ...)
{
	g_Log.VLogAddFormat(g_Colors.Red(), szMessage);
}

void CServerManager::OnMessage(const char * szMessage, ...)
{
	g_Log.VLogAddFormat(g_Colors.Green(), szMessage);
}

void CServerManager::OnRecv(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize)
{
	RSProtocolCore(aIndex, HeadCode, aRecv, iSize);
}

void CServerManager::OnSearch(int aIndex)
{
}

void CServerManager::OnConnect(int aIndex)
{
	g_Log.LogAdd(g_Colors.Blue(), "[CServerManager][OnConnect] :: index(%d)", aIndex);
	m_ServerConnectedCount++;
}

void CServerManager::OnDisconnect(int aIndex)
{
	g_Log.LogAdd(g_Colors.Blue(), "[CServerManager][OnDisconnect] :: index(%d)", aIndex);
	DelServer(aIndex);
	m_ServerConnectedCount--;
}

bool CServerManager::IsCodeExist(int ServerCode)
{
	bool bReturn = false;
	for (int i = 0; i != MAX_OBJECT; i++)
	{
		tagSERVER_DATA * lpServ = &m_ServObj[i];
		if (lpServ->m_ServerCode == ServerCode)
		{
			bReturn = true;
			break;
		}

	}

	return bReturn;
}

bool CServerManager::AddServer(int ServerIndex, int ServerCode, char * szServerName, int Port)
{
	bool bReturn = false;
	g_Log.LogAdd(g_Colors.Blue(), "[CServerManager][AddServer] :: Index(%d) Code(%d) Name(%s)", ServerIndex,
		ServerCode, szServerName);
	if (IsCodeExist(ServerCode) == false)
	{
		tagSERVER_DATA * lpServ = &m_ServObj[ServerIndex];
		memcpy(lpServ->m_szServerName, szServerName, sizeof(lpServ->m_szServerName));
		lpServ->m_Port = Port;
		lpServ->m_ServerCode = ServerCode;
		lpServ->m_Index = ServerIndex;
		m_ServerLoggedCount++;
		bReturn = true;
	}

	else
	{
		g_Log.LogAdd(g_Colors.Red(), "[CServerManager][AddServer] :: GS(%s) trying to connect with a ServerCode(%d) already used",
			szServerName, ServerCode);
	}

	return bReturn;
}

void CServerManager::DelServer(int ServerIndex)
{
	g_Log.LogAdd(g_Colors.Blue(), "[CServerManager][DelServer] :: Index(%d)", ServerIndex);
	tagSERVER_DATA * lpServ = &m_ServObj[ServerIndex];
	char szTemp[100] = { 0 };
	lpServ->Clear();
}

int CServerManager::GetPortByCode(int ServerCode)
{
	for (int i = 0; i != MAX_OBJECT; i++)
	{
		tagSERVER_DATA * lpServ = &m_ServObj[i];
		if (lpServ->m_ServerCode == ServerCode)
		{
			return lpServ->m_Port;
		}

	}

	return 0;
}
