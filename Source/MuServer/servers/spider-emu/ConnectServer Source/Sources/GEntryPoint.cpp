#include "GInclude.h"
#include "Resource.h"
#include "Main.h"
#include "TServerManager.h"
#include "TServersConfig.h"

#include "UDPServerManager.h"

//-------------------------------------------------------------------------------------------------------------------------------------------
// # Made by Leo123[BoR]
//-------------------------------------------------------------------------------------------------------------------------------------------

MAIN_WORKER_THREAD;
//-------------------------------------------------------------------------------------------------------------------------------------------

void InitLog()
{
	g_Log.SetHandle(gHwnd);
	g_Log.SetFolderPath("Log_CS");

	if (g_xmlConfig.Load() == true && g_xmlConfig.EnterNode("ConnectServer") == true)
	{
		bool bWriteLog = g_xmlConfig.GetBool("WriteLog");
		g_Log.SetWriteLogStatus(bWriteLog);
		g_xmlConfig.UnLoad();
	}
	else
	{
		g_Log.SetWriteLogStatus(false);
	}

	g_Log.Run();
	g_Log.SetStatusText(g_Colors.White(), g_Colors.Red(), "%s STATE_NONE", MAIN_PROJECT_NAME);
	g_Log.LogAdd(g_Colors.DarkGoldenrod(), "%s Version[%s] Build[%s]", MAIN_PROJECT_NAME, MAIN_PROJECT_VERSION, MAIN_PROJECT_DATE);
}
//-------------------------------------------------------------------------------------------------------------------------------------------


bool InitIOCP()
{
	bool bReturn = false;
	// ----
	// g_ServerManager.setIsOneConPerIP(true);
	g_ServerManager.setIsOneConPerIP(false);
	// SECURITY FIX (2026-12-03) (audit N5): at most N simultaneous connections per IP (config "MaxConnectionsPerIp",
	// default 4). Players behind the same NAT only keep a ConnectServer connection for a few seconds each.
	g_ServerManager.setMaxConPerIP(4);
	// ----
	g_Log.LogAdd(g_Colors.Black(),"[GEnteryPoint][InitIOCP] :: Trying to Initialize IOCP System");
	// ----
	if(g_xmlConfig.EnterNode("ConnectServer") == true)
	{
		g_ServerManager.m_nIdleTime = g_xmlConfig.GetInt("IdleTime");
		// SECURITY FIX (2026-12-03) (audit N5): optional override of the per-IP cap (missing or <= 0 keeps 4).
		{
			int iMaxPerIp = g_xmlConfig.GetInt("MaxConnectionsPerIp");
			if(iMaxPerIp > 0)
			{
				g_ServerManager.setMaxConPerIP((UINT)iMaxPerIp);
			}
		}
		g_ServerManager.setPort(g_xmlConfig.GetInt("Port"));
		if(g_ServerManager.Initialize(g_xmlConfig.GetInt("ThreadsCount")) == true)
		{
			g_Log.LogAdd(g_Colors.Black(), "[GEntryPoint][InitIOCP] :: Initialized IOCP System.");
			// ----
			bReturn = true;
		}
	}
	else
	{
		g_Log.LogAdd(g_Colors.Red(), "[GEntryPoint][InitIOCP] :: (error) EnterNode('ConnectServer')");
	}
	// ----
	g_xmlConfig.UnLoad();
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
bool InitUDP()
{
	bool bReturn = false;

	if (g_xmlConfig.Load() == true){
		if (g_xmlConfig.EnterNode("ConnectServer") == true)
		{
			// SECURITY FIX (2026-12-02): see g_szUdpBindIp in WzUdp.cpp.
			{
				extern char g_szUdpBindIp[16];
				const char * szUdpBind = g_xmlConfig.GetStr("UDPBindIp");
				if (szUdpBind != NULL && szUdpBind[0] != 0)
				{
					memset(g_szUdpBindIp, 0, sizeof(g_szUdpBindIp));
					strncpy(g_szUdpBindIp, szUdpBind, sizeof(g_szUdpBindIp) - 1);
				}
				g_Log.LogAdd(g_Colors.Black(), "[GEntryPoint][InitUDP] :: UDP load reports listen on %s.", g_szUdpBindIp);
			}
			g_UDPServerManager.setPort(g_xmlConfig.GetInt("UDPPort"));
			if (g_UDPServerManager.startServer() == true)
			{
				bReturn = true;
			}
		}
		else
		{
			g_Log.LogAdd(g_Colors.Red(), "[GEntryPoint][InitUDP] :: (error) EnterNode('ConnectServer')");
		}

		g_xmlConfig.UnLoad();
	}

	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
APP_MAIN(APP_ARGS)
{
	DWORD	dwTickCount  = GetTickCount();
	bool	bTemp		 = false;
	char	szTemp[1024] = {0};
	// ----
	memset(szTemp, 0, sizeof(szTemp));
	// ----
	g_Main.SetIcon(IDI_ICON1);
	g_Main.Initialize(APP_ARGS_PUSH);
	// ---
	InitLog();
	// ----
	MAIN_SETUP_WORKER;
	// ----
	if(g_xmlConfig.Load() == true)
	{
		if (InitIOCP() == true && InitUDP() == true)
		{
			g_Log.SetStatusText(g_Colors.White(), g_Colors.SkyBlue(), "%s STATE_WAIT", MAIN_PROJECT_NAME);
			// ----
			g_ServersConfig.Read();
			// ----
			g_Log.LogAdd(g_Colors.LightBlue(), "%s Loaded in %d msec", MAIN_PROJECT_NAME, (GetTickCount() - dwTickCount));
		}
	}
	while(g_Main.m_bWindowStop == false)
	{
		g_Main.MsgWorker();
	}
	// ----
	return SUCCESS;
}
//-------------------------------------------------------------------------------------------------------------------------------------------