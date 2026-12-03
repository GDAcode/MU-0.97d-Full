// ExDB inside the DataServer (#138). Copy of "ExDB Source/Sources/ExProtocol.h" with the colliding names
// renamed (CServerManager -> CEXManager, g_ServerManager -> g_EXManager, g_DbManager ->
// g_EXDbManager, tagSERVER_DATA/tagUSER_DATA, m_ServObj/m_UserObj, MAX_USER, SLOT_FREE).
//-----------------------------------------------------------------------------------------------------------
#ifndef GEX_PROTOCOL
#define GEX_PROTOCOL
//-----------------------------------------------------------------------------------------------------------
#define MAX_MEMBER_GUILD	 35
//-----------------------------------------------------------------------------------------------------------
struct strCmp
{
	bool operator()(const std::string s1, const std::string s2) const
	{
		return strcmp(s1.data(), s2.data()) < 0;
	}
};
//-----------------------------------------------------------------------------------------------------------
struct tagGUILD_INFO_STRUCT
{
	tagGUILD_INFO_STRUCT()
	{
		m_iNumber = -1;
		/*
		m_btGuildType = -1;
		m_iRivalGuild = 0;
		m_iUnionGuild = 0;
		*/
		m_Score = 0;
		// ----
		memset(m_szGuildName, 0, sizeof(m_szGuildName));
		memset(m_szGuildMaster, 0, sizeof(m_szGuildMaster));
		memset(m_szGuildMember, 0, sizeof(m_szGuildMember));
		//		memset(m_btGuildStatus, 0, sizeof(m_btGuildStatus));
		memset(m_btConnected, 0, sizeof(m_btConnected));
		memset(m_Mark, 0, sizeof(m_Mark));
	}

	int		m_iNumber;
	char	m_szGuildName[9];
	char	m_szGuildMaster[11];
	//BYTE	m_btGuildType;
	// SECURITY FIX (2026-12-03) (audit N31): [10] held a 10-character name without its terminator (GetStr wrote
	// the 11th byte into the next row / m_btConnected, and strcmp read past the row). This struct is only kept in
	// guildsMap (never sent raw; every copy into a packet uses an explicit length), so one byte more is safe.
	char	m_szGuildMember[MAX_MEMBER_GUILD][11];
	//BYTE	m_btGuildStatus[MAX_MEMBER_GUILD];
	short			m_btConnected[MAX_MEMBER_GUILD];
	//int		m_iRivalGuild;
	//int		m_iUnionGuild;
	BYTE	m_Mark[32];
	int		m_Score;
	char	m_szGuildNotice[61];	// SECURITY FIX (2026-12-03) (audit N31): varchar(60) + terminator (was [60])
};
//-----------------------------------------------------------------------------------------------------------


extern std::map<std::string, tagGUILD_INFO_STRUCT, strCmp> guildsMap;

// #138: carrega as guilds do banco no cache (era o initExDB do GEntryPoint.cpp do ExDB)
void InitExDB();

//#include "..\..\Protocol\DataProtocol.h"	// ??
//-----------------------------------------------------------------------------------------------------------

//void ExProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);

// #include "TExManager.h"
/*

#define MAX_MAP_GROUPS 20		// mapserver
#define MAX_MAP_SUBGROUPS 20	// mapserver
// ----
// #define MAX_LOGIN_USER	(45000)
#define MAX_LOGIN_SERVER (MAX_MAP_GROUPS*MAX_MAP_SUBGROUPS+1)
*/
//-----------------------------------------------------------------------------------------------------------


//#pragma pack()
//-----------------------------------------------------------------------------------------------------------

//-----------------------------------------------------------------------------------------------------------

// BOOL												g_bCanCreateDeleteGuild = true;	

/*
struct tagUNION_DATA
{
	std::vector<int>	m_vecUnionMember;
	std::vector<int>	m_vecRivalMember;
};
std::map<int, tagUNION_DATA>						g_mapUnionManager;
*/

//-----------------------------------------------------------------------------------------------------------

/*
int		ServerFind(WORD ServerCode)
{
int iReturn		= -1;
// ---
for(int i = 0; i < MAX_LOGIN_SERVER; i++)
{
if(g_MuLoginServerData[i].m_wServerCode == ServerCode)
{
iReturn = i;
}
}
// ----
return iReturn;
}
*/

//-----------------------------------------------------------------------------------------------------------
//-----------------------------------------------------------------------------------------------------------

#endif /* GEX_PROTOCOL */