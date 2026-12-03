#include "GInclude.h"
#include "resource.h"
#include "Main.h"
#include "TDbManager.h"
#include "TServerManager.h"
#include "TTimerManger.h"

#include "ExProtocol.h"
std::map<std::string, tagGUILD_INFO_STRUCT, strCmp>	guildsMap;

//-------------------------------------------------------------------------------------------------------------------------------------------
// # Made by Leo123[BoR]
// EnteryPoint
//-------------------------------------------------------------------------------------------------------------------------------------------

xmlReader xmlConfig("config.xml");
//-------------------------------------------------------------------------------------------------------------------------------------------

MAIN_WORKER_THREAD;
//-------------------------------------------------------------------------------------------------------------------------------------------

void InitLog()
{
	g_Log.SetHandle(gHwnd);
	g_Log.SetFolderPath("Log_EX");

	if (xmlConfig.Load() == true && xmlConfig.EnterNode("ExDB") == true)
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
	g_Log.LogAdd(g_Colors.Black(), "[GEnteryPoint][InitDatabase] :: Initializing Database connection.");
	// ----
	if(xmlConfig.EnterNode("DataBase") == true)
	{
		if(g_DbManager.Connect(xmlConfig.GetStr("Host"), xmlConfig.GetStr("DB"),
			xmlConfig.GetStr("User"), xmlConfig.GetStr("Pass")) == true)
		{
			bReturn = true;
			// ----
			g_Log.LogAdd(g_Colors.Black(), "[GEnteryPoint][InitDatabase] :: Initialized Database connection.");
			// ----
			// g_DbManager.Exec("UPDATE MEMB_STAT SET ConnectStat = 0");

		}
		else
		{
			g_DbManager.DiagnosticConn();
		}
	}
	else
	{
		g_Log.LogAdd(g_Colors.Red(), "[GEnteryPoint][InitDatabase] :: (xmlReader) (error) EnterNode('DataBase')");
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
	g_Log.LogAdd(g_Colors.Black(), "[GEnteryPoint][InitIOCP] :: Trying to Initialize IOCP System");
	// ----
	if(xmlConfig.EnterNode("ExDB") == true)
	{
		// ----
		g_ServerManager.setPort(xmlConfig.GetInt("Port"));
		if(g_ServerManager.Initialize(xmlConfig.GetInt("ThreadsCount")) == true)
		{
			g_Log.LogAdd(g_Colors.Black(), "[GEnteryPoint][InitIOCP] :: Initialized IOCP System.");
			// ----
			bReturn = true;
		}
	}
	else
	{
		g_Log.LogAdd(g_Colors.Red(), "[GEnteryPoint][InitIOCP] :: (error) EnterNode('ExDB')");
	}
	// ----
	xmlConfig.LeaveNode();
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void initExDB()
{
	g_Log.LogAdd(g_Colors.Green(), "[GEnteryPoint][initExDB()]");

	g_DbManager.ExecFormat("SELECT * FROM Guild");

	SQLRETURN ret = g_DbManager.FetchNext();

	if (ret == SQL_NO_DATA)
	{
		g_Log.LogAdd(g_Colors.Red(), "[GEnteryPoint][initExDB] :: Guild not found");
		return;
	}

	tagGUILD_INFO_STRUCT pGuildInfo;

	int guildCount = 0;

	while (ret != SQL_NO_DATA)
	{
		/*
		char	gName[8];
		char	gMaster[10];
		char	gNotice[60];
		*/
		pGuildInfo.m_iNumber = g_DbManager.GetInt("Number");
		g_DbManager.GetStr("G_Name", pGuildInfo.m_szGuildName);
		g_DbManager.GetStr("G_Master", pGuildInfo.m_szGuildMaster);
		//pGuildInfo.m_Mark
		pGuildInfo.m_Score = g_DbManager.GetInt("G_Score");

		for (int i = 0; i < MAX_MEMBER_GUILD; i++)
		{
			pGuildInfo.m_btConnected[i] = -1;
		}

		g_DbManager.GetStr("G_Notice", pGuildInfo.m_szGuildNotice);

		guildsMap.insert(std::make_pair(pGuildInfo.m_szGuildName, pGuildInfo));
		guildCount++;

		ret = g_DbManager.FetchNext();
	}

	char query[256];

	for (std::map<string, tagGUILD_INFO_STRUCT>::iterator it = guildsMap.begin(); it != guildsMap.end(); ++it)
	{
		g_DbManager.Clear();

		wsprintf(query, "SELECT G_Mark FROM Guild where G_Name = '%s'", it->second.m_szGuildName);

		if (g_DbManager.GetAsBinary(query, it->second.m_Mark) == -1)
		{
			g_Log.LogAdd(g_Colors.Black(), "MARK ERROR!!!");
		}
	}

	for (std::map<string, tagGUILD_INFO_STRUCT>::iterator it = guildsMap.begin(); it != guildsMap.end(); ++it)
	{
		g_DbManager.Clear();

		wsprintf(query, "SELECT Name FROM GuildMember where G_Name = '%s' ORDER BY G_Level DESC, Name ASC", it->second.m_szGuildName); //AND G_Level IS NULL
		g_DbManager.ExecFormat(query);

		int memberCount = 0;

		ret = g_DbManager.FetchNext();

		while (ret != SQL_NO_DATA)
		{
			g_DbManager.GetStr("Name", it->second.m_szGuildMember[memberCount]);;

			memberCount++;

			ret = g_DbManager.FetchNext();
		}

		g_Log.LogAdd(g_Colors.Black(), "Loaded Guild(%s) Members(%d)", it->second.m_szGuildName, memberCount);

	}


//	g_Log.LogAdd(g_Colors.Black(), "Access map test (%s)", guildsMap["holaxxxx"].m_szGuildMaster);

//	g_Log.LogAdd(g_Colors.Black(), "Cantidad de guilds en map %d %d", guildCount, guildsMap.size());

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
	if(xmlConfig.Load() == true)
	{
		if(InitDatabase() == true)
		{

			initExDB();

			if(InitIOCP() == true)
			{
				g_Log.SetStatusText(g_Colors.White(), g_Colors.SkyBlue(), "%s STATE_WAIT", MAIN_PROJECT_NAME);
				// ----
				g_Log.LogAdd(g_Colors.LightBlue(), "%s Loaded in %dms", MAIN_PROJECT_NAME, (GetTickCount() - dwTickCount));
				// ----
				g_TimerManager.Init();
				g_TimerManager.OnMinute();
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