#include "GInclude.h"
#include "Resource.h"
#include "Main.h"
#include "TDbManager.h"
#include "TDSManager.h"
#include "TRSManager.h"
#include "TESManager.h"
#include "TEXManager.h"
#include "ExProtocol.h"

//-------------------------------------------------------------------------------------------------------------------------------------------
// # Made by Leo123[BoR]
//-------------------------------------------------------------------------------------------------------------------------------------------

xmlReader xmlConfig("config.xml");
//-------------------------------------------------------------------------------------------------------------------------------------------

MAIN_WORKER_THREAD;
//-------------------------------------------------------------------------------------------------------------------------------------------

void InitLog()
{
	g_Log.SetHandle(gHwnd);
	g_Log.SetFolderPath("Log_DS");

	if (xmlConfig.Load() == true && xmlConfig.EnterNode("DataServer") == true)
	{
		bool bWriteLog = xmlConfig.GetBool("WriteLog");
		g_Log.SetWriteLogStatus(bWriteLog);
		xmlConfig.UnLoad();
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

bool InitDatabase()
{
	bool bReturn = false;
	// ----
	g_Log.LogAdd(g_Colors.Black(), "[GEntryPoint][InitDatabase] :: Initializing Database connection.");
	// ----
	if(xmlConfig.EnterNode("DataBase") == true)
	{
		if(g_DbManager.Connect(xmlConfig.GetStr("Host"), xmlConfig.GetStr("DB"),
			xmlConfig.GetStr("User"), xmlConfig.GetStr("Pass")) == true)
		{
			bReturn = true;
			// ----
			g_Log.LogAdd(g_Colors.Black(), "[GEntryPoint][InitDatabase] :: Initialized Database connection.");
			// ----
			// #138: the ranking runs in this process, with its own connection
			if(g_RSDbManager.Connect(xmlConfig.GetStr("Host"), xmlConfig.GetStr("DB"),
				xmlConfig.GetStr("User"), xmlConfig.GetStr("Pass")) == false)
			{
				g_RSDbManager.DiagnosticConn();
				bReturn = false;
			}
			// #138: and the events (event chip, stones), also with their own connection
			if(g_ESDbManager.Connect(xmlConfig.GetStr("Host"), xmlConfig.GetStr("DB"),
				xmlConfig.GetStr("User"), xmlConfig.GetStr("Pass")) == false)
			{
				g_ESDbManager.DiagnosticConn();
				bReturn = false;
			}
			// #138: and the guilds (ExDB), also with their own connection
			if(g_EXDbManager.Connect(xmlConfig.GetStr("Host"), xmlConfig.GetStr("DB"),
				xmlConfig.GetStr("User"), xmlConfig.GetStr("Pass")) == false)
			{
				g_EXDbManager.DiagnosticConn();
				bReturn = false;
			}
		}
		else
		{
			g_DbManager.DiagnosticConn();
		}
	}
	else
	{
		g_Log.LogAdd(g_Colors.Red(), "[GEntryPoint][InitDatabase] :: (error) EnterNode('DataBase')");
	}
	// ----
	xmlConfig.LeaveNode();
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool InitIOCP()
{
	bool bReturn = false;
	// ----
	char szTemp[1024] = {0};
	// ----
	g_Log.LogAdd(g_Colors.Black(), "[GEntryPoint][InitIOCP] :: Initialized IOCP system connection.");
	// ----
	// SECURITY FIX (2026-12-02): every port of this process (DataServer, Ranking, Event, ExDB) is internal and
	// only the GameServer talks to it, so it listens on 127.0.0.1 unless <DataServer><BindIp> says otherwise
	// (use the LAN address of this machine when the GameServer runs on another one, never 0.0.0.0 on the internet).
	char szBindIp[16] = "127.0.0.1";
	// ----
	if(xmlConfig.EnterNode("DataServer") == true)
	{
		int PortCount	= xmlConfig.GetInt("PortCount");
		int PortStart	= xmlConfig.GetInt("PortStart");
		// ----
		const char * szCfgBindIp = xmlConfig.GetStr("BindIp");
		// ----
		if(szCfgBindIp != NULL && szCfgBindIp[0] != 0)
		{
			memset(szBindIp, 0, sizeof(szBindIp));
			strncpy(szBindIp, szCfgBindIp, sizeof(szBindIp) - 1);
		}
		// ----
		g_Log.LogAdd(g_Colors.Black(), "[GEntryPoint][InitIOCP] :: Internal ports listen on %s.", szBindIp);
		// ----
		CDSManager * g_DSManager = new CDSManager[PortCount];
		// ----
		bReturn = true;
		// ----
		for(int i = 0 ; i != PortCount; i++)
		{
			sprintf(szTemp, "DS_IOCP_%d", i+1);
			// ----
			g_DSManager[i].setPort( (i * 2) + PortStart);
			g_DSManager[i].setName(szTemp);
			g_DSManager[i].setBindIp(szBindIp);
			// ----
			// SECURITY FIX (2026-12-02): every port must open; before, only the last one's result was kept.
			if(g_DSManager[i].Initialize(xmlConfig.GetInt("ThreadsCount")) == false)
			{
				bReturn = false;
			}
		}
		// ----
		xmlConfig.LeaveNode();
	}
	// #138: the RankingServer port (<RankingServer> block of config.xml) in this process. Without the
	// block, the DataServer starts with only its own ports.
	if(bReturn == true && xmlConfig.EnterNode("RankingServer") == true)
	{
		memset(szTemp, 0, sizeof(szTemp));	// setName copies the destination size, not the text size
		strcpy(szTemp, "RS_IOCP");
		// ----
		g_RSManager.setName(szTemp);
		g_RSManager.setBindIp(szBindIp);	// SECURITY FIX (2026-12-02)
		g_RSManager.setPort(xmlConfig.GetInt("Port"));
		// ----
		bReturn = g_RSManager.Initialize(xmlConfig.GetInt("ThreadsCount"));
		// ----
		g_Log.LogAdd(g_Colors.Black(), "[GEntryPoint][InitIOCP] :: RankingServer port %d %s.", xmlConfig.GetInt("Port"),
			(bReturn == true) ? "opened" : "FAILED");
		// ----
		xmlConfig.LeaveNode();
	}
	// #138: the EventServer port (<EventServer> block), the same way
	if(bReturn == true && xmlConfig.EnterNode("EventServer") == true)
	{
		memset(szTemp, 0, sizeof(szTemp));
		strcpy(szTemp, "ES_IOCP");
		// ----
		g_ESManager.setName(szTemp);
		g_ESManager.setBindIp(szBindIp);	// SECURITY FIX (2026-12-02)
		g_ESManager.setPort(xmlConfig.GetInt("Port"));
		// ----
		bReturn = g_ESManager.Initialize(xmlConfig.GetInt("ThreadsCount"));
		// ----
		g_Log.LogAdd(g_Colors.Black(), "[GEntryPoint][InitIOCP] :: EventServer port %d %s.", xmlConfig.GetInt("Port"),
			(bReturn == true) ? "opened" : "FAILED");
		// ----
		xmlConfig.LeaveNode();
	}
	// #138: the ExDB port (<ExDB> block). The guild cache is loaded before the port opens,
	// as ExDB did.
	if(bReturn == true && xmlConfig.EnterNode("ExDB") == true)
	{
		InitExDB();
		// ----
		memset(szTemp, 0, sizeof(szTemp));
		strcpy(szTemp, "EX_IOCP");
		// ----
		g_EXManager.setName(szTemp);
		g_EXManager.setBindIp(szBindIp);	// SECURITY FIX (2026-12-02)
		g_EXManager.setPort(xmlConfig.GetInt("Port"));
		// ----
		bReturn = g_EXManager.Initialize(xmlConfig.GetInt("ThreadsCount"));
		// ----
		g_Log.LogAdd(g_Colors.Black(), "[GEntryPoint][InitIOCP] :: ExDB port %d %s.", xmlConfig.GetInt("Port"),
			(bReturn == true) ? "opened" : "FAILED");
		// ----
		xmlConfig.LeaveNode();
	}
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

APP_MAIN(APP_ARGS)
{
	DWORD	dwTickCount  = GetTickCount();
	// ----
	g_Main.SetIcon(IDI_ICON1);
	g_Main.Initialize(APP_ARGS_PUSH);
	// ---
	InitLog();
	// ----
	MAIN_SETUP_WORKER;
	// ----
	if(xmlConfig.Load() == true)
	{
		if(InitDatabase() == true)
		{
			if(InitIOCP() == true)
			{
				g_Log.LogAdd(g_Colors.Black(), "[GEntryPoint][APP_MAIN] :: Initialized IOCP system connection.");
				g_Log.LogAdd(g_Colors.LightBlue(), "%s Loaded in %d msec", MAIN_PROJECT_NAME, (GetTickCount() - dwTickCount));
				g_Log.SetStatusText(g_Colors.White(), g_Colors.SkyBlue(), "%s STATE_WAIT", MAIN_PROJECT_NAME);
			}
		}
	}
	// ----
	xmlConfig.UnLoad();
	// ----
	while(g_Main.m_bWindowStop == false)
	{
		g_Main.MsgWorker();
	}
	// ----
	return SUCCESS;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

