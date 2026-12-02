#include "GInclude.h"
#include "Main.h"
#include "TDbManager.h"
#include "TEXManager.h"
#include "ExProtocol.h"

//-------------------------------------------------------------------------------------------------------------------------------------------
// ExDB inside the DataServer (#138): the guild cache and loading it at startup. Comes from
// "ExDB Source/Sources/GEntryPoint.cpp" (guildsMap and initExDB), with the g_EXDbManager connection.
//-------------------------------------------------------------------------------------------------------------------------------------------

std::map<std::string, tagGUILD_INFO_STRUCT, strCmp>	guildsMap;
//-------------------------------------------------------------------------------------------------------------------------------------------

void InitExDB()
{
	g_Log.LogAdd(g_Colors.Green(), "[GEnteryPoint][initExDB()]");

	g_EXDbManager.ExecFormat("SELECT * FROM Guild");

	SQLRETURN ret = g_EXDbManager.FetchNext();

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
		pGuildInfo.m_iNumber = g_EXDbManager.GetInt("Number");
		g_EXDbManager.GetStr("G_Name", pGuildInfo.m_szGuildName);
		g_EXDbManager.GetStr("G_Master", pGuildInfo.m_szGuildMaster);
		//pGuildInfo.m_Mark
		pGuildInfo.m_Score = g_EXDbManager.GetInt("G_Score");

		for (int i = 0; i < MAX_MEMBER_GUILD; i++)
		{
			pGuildInfo.m_btConnected[i] = -1;
		}

		g_EXDbManager.GetStr("G_Notice", pGuildInfo.m_szGuildNotice);

		guildsMap.insert(std::make_pair(pGuildInfo.m_szGuildName, pGuildInfo));
		guildCount++;

		ret = g_EXDbManager.FetchNext();
	}

	char query[256];

	for (std::map<string, tagGUILD_INFO_STRUCT>::iterator it = guildsMap.begin(); it != guildsMap.end(); ++it)
	{
		g_EXDbManager.Clear();

		wsprintf(query, "SELECT G_Mark FROM Guild where G_Name = '%s'", SqlQ(it->second.m_szGuildName));

		if (g_EXDbManager.GetAsBinary(query, it->second.m_Mark) == -1)
		{
			g_Log.LogAdd(g_Colors.Black(), "MARK ERROR!!!");
		}
	}

	for (std::map<string, tagGUILD_INFO_STRUCT>::iterator it = guildsMap.begin(); it != guildsMap.end(); ++it)
	{
		g_EXDbManager.Clear();

		wsprintf(query, "SELECT Name FROM GuildMember where G_Name = '%s' ORDER BY G_Level DESC, Name ASC", SqlQ(it->second.m_szGuildName)); //AND G_Level IS NULL
		g_EXDbManager.ExecFormat(query);

		int memberCount = 0;

		ret = g_EXDbManager.FetchNext();

		while (ret != SQL_NO_DATA)
		{
			g_EXDbManager.GetStr("Name", it->second.m_szGuildMember[memberCount]);;

			memberCount++;

			ret = g_EXDbManager.FetchNext();
		}

		g_Log.LogAdd(g_Colors.Black(), "Loaded Guild(%s) Members(%d)", it->second.m_szGuildName, memberCount);

	}


//	g_Log.LogAdd(g_Colors.Black(), "Access map test (%s)", guildsMap["holaxxxx"].m_szGuildMaster);

//	g_Log.LogAdd(g_Colors.Black(), "Cantidad de guilds en map %d %d", guildCount, guildsMap.size());

}
//-------------------------------------------------------------------------------------------------------------------------------------------
