#include "GInclude.h"
#include "TTimerManger.h"
#include "TServerManager.h"

//-------------------------------------------------------------------------------------------------------------------------------------------
// # Made by  : [RCZ]ShadowKing

CTimerManager::CTimerManager(void)
{

}
//-------------------------------------------------------------------------------------------------------------------------------------------

CTimerManager::~CTimerManager(void)
{

}
//-------------------------------------------------------------------------------------------------------------------------------------------

// SECURITY FIX (2026-12-03) (audit N5): seconds a new connection has to send its first packet. IdleTime (config)
// is still the total lifetime of a connection; this only drops connections that never send anything.
#define CS_FIRST_PACKET_TIMEOUT		5

void CTimerManager::OnSecond()
{
	// SECURITY FIX (2026-12-03) (audit N5): this runs on the timer thread; take the same lock the accept and receive
	// threads hold while they change the slot table, so a slot is not closed while it is being (re)assigned.
	g_ServerManager.LockRecv();
	// ----
	for(int i = 0; i != MAX_OBJECT; i++)
	{
		if(g_ServerManager.isConnected(i) == true)
		{
			if(g_ServerManager.m_ActiveTime[i] <= 0)
			{
				g_Log.LogAdd(g_Colors.Blue(), "[CTimerManager][OnSecond] :: Idle time exepted closing index %d", i);
				g_ServerManager.CloseClient(i);
			}
			else if(g_ServerManager.m_bGotPacket[i] == false
				&& (g_ServerManager.m_nIdleTime - g_ServerManager.m_ActiveTime[i]) >= CS_FIRST_PACKET_TIMEOUT)
			{
				// SECURITY FIX (2026-12-03) (audit N5): connected but silent: close without waiting for IdleTime.
				g_Log.LogAdd(g_Colors.Blue(), "[CTimerManager][OnSecond] :: No packet in %d s, closing index %d", CS_FIRST_PACKET_TIMEOUT, i);
				g_ServerManager.CloseClient(i);
				g_ServerManager.m_ActiveTime[i] = 0;
			}
			else g_ServerManager.m_ActiveTime[i]--;
		}
	}
	// ----
	g_ServerManager.UnlockRecv();
}
//-------------------------------------------------------------------------------------------------------------------------------------------