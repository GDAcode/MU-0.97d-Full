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

// SECURITY FIX (2026-12-03) (audit N31): GetStr copies the whole column (up to 254 chars) without a limit. Read it
// into a buffer of the column-buffer size and copy at most DestSize - 1 characters, always terminated.
static void ExGetStrBounded(const char * szCol, char * lpDest, size_t DestSize)
{
	char szTmp[256] = {0};
	// ----
	g_EXDbManager.GetStr(szCol, szTmp);
	// ----
	szTmp[sizeof(szTmp) - 1] = 0;
	memset(lpDest, 0, DestSize);
	strncpy(lpDest, szTmp, DestSize - 1);
}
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
		ExGetStrBounded("G_Name", pGuildInfo.m_szGuildName, sizeof(pGuildInfo.m_szGuildName));		// SECURITY FIX (2026-12-03) (audit N31)
		ExGetStrBounded("G_Master", pGuildInfo.m_szGuildMaster, sizeof(pGuildInfo.m_szGuildMaster));	// SECURITY FIX (2026-12-03) (audit N31)
		//pGuildInfo.m_Mark
		pGuildInfo.m_Score = g_EXDbManager.GetInt("G_Score");

		for (int i = 0; i < MAX_MEMBER_GUILD; i++)
		{
			pGuildInfo.m_btConnected[i] = -1;
		}

		ExGetStrBounded("G_Notice", pGuildInfo.m_szGuildNotice, sizeof(pGuildInfo.m_szGuildNotice));	// SECURITY FIX (2026-12-03) (audit N31)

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
		g_EXDbManager.Exec(query);	// SECURITY FIX (2026-12-03): already built with SqlQ; ExecFormat would read a % in the guild name as a conversion

		int memberCount = 0;

		ret = g_EXDbManager.FetchNext();

		while (ret != SQL_NO_DATA)
		{
			// SECURITY FIX (2026-12-03) (audit N31): a guild with more rows in GuildMember than MAX_MEMBER_GUILD (35)
			// wrote past m_szGuildMember into the rest of the struct and the map node. Extra rows are ignored.
			if (memberCount >= MAX_MEMBER_GUILD)
			{
				g_Log.LogAdd(g_Colors.Red(), "[InitExDB] :: Guild(%s) has more than %d members in GuildMember, extra rows ignored",
					it->second.m_szGuildName, MAX_MEMBER_GUILD);
				break;
			}
			ExGetStrBounded("Name", it->second.m_szGuildMember[memberCount], sizeof(it->second.m_szGuildMember[memberCount]));

			memberCount++;

			ret = g_EXDbManager.FetchNext();
		}

		g_Log.LogAdd(g_Colors.Black(), "Loaded Guild(%s) Members(%d)", it->second.m_szGuildName, memberCount);

	}

	g_EXDbManager.Clear();	// SECURITY FIX (2026-12-03) (audit N31): close the cursor left open by the "extra rows" break


//	g_Log.LogAdd(g_Colors.Black(), "Access map test (%s)", guildsMap["holaxxxx"].m_szGuildMaster);

//	g_Log.LogAdd(g_Colors.Black(), "Cantidad de guilds en map %d %d", guildCount, guildsMap.size());

}
//-------------------------------------------------------------------------------------------------------------------------------------------
