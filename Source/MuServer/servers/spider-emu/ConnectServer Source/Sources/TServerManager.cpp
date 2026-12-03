#include "GInclude.h"
#include "TServerManager.h"
#include "Main.h"
#include "GProtocol.h"

CServerManager	g_ServerManager;

CServerManager::CServerManager(void)
{
	// SECURITY FIX (2026-12-03) (audit N5): initialize before the timer thread starts reading them.
	for(int i = 0; i != MAX_OBJECT; i++)
	{
		m_ActiveTime[i] = 0;
		m_bGotPacket[i] = false;
	}
	m_nIdleTime = 0;
	m_ConnectedCount = 0;
	// ----
	m_Timer.Init();
}

CServerManager::~CServerManager(void)
{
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
	if(aIndex >= 0 && aIndex < MAX_OBJECT) m_bGotPacket[aIndex] = true;	// SECURITY FIX (2026-12-03) (audit N5)
	CSProtocolCore(aIndex, HeadCode, aRecv, iSize);
}

void CServerManager::OnSearch(int aIndex)
{
}

void CServerManager::OnConnect(int aIndex)
{
	g_Log.LogAdd(g_Colors.Blue(), "[CServerManager][OnConnect] :: index(%d)", aIndex);
	m_ActiveTime[aIndex] = m_nIdleTime;
	m_bGotPacket[aIndex] = false;	// SECURITY FIX (2026-12-03) (audit N5)
	m_ConnectedCount++;
}

void CServerManager::OnDisconnect(int aIndex)
{
	g_Log.LogAdd(g_Colors.Blue(), "[CServerManager][OnDisconnect] :: index(%d)", aIndex);
	m_ConnectedCount--;
}

void CServerManager::OnConnected(int aIndex)
{
	g_Log.LogAdd(g_Colors.Blue(), "[CServerManager][OnConnected] :: index(%d)", aIndex);
	CSConnectResultSend(aIndex);
	sendWelcomeMessage(aIndex);
}
