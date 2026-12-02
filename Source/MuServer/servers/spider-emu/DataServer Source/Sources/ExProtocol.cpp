// ExDB inside the DataServer (#138). Copy of "ExDB Source/Sources/ExProtocol.cpp" with the colliding names
// renamed (CServerManager -> CEXManager, g_ServerManager -> g_EXManager, g_DbManager ->
// g_EXDbManager, tagSERVER_DATA/tagUSER_DATA, m_ServObj/m_UserObj, MAX_USER, SLOT_FREE).
// Behavior difference from the original: the six places that used the result of
// guildsMap.find() without checking now do not touch the cache when the guild is not in it (before it was
// an invalid access, which here would also bring down character saving).
#include "GInclude.h"
#include "ExProtocol.h"
#include "Main.h"
#include "TDbManager.h"

//#include "TExManager.h"
#include "TEXManager.h"

#include "ExProtocol.h"

//-----------------------------------------------------------------------------------------------------------

void ExProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize)
{
	/*
	00404229 CMP EAX,40                               ;  Switch (cases 0..40)
	00404241 MOV EDX,DWORD PTR SS:[ESP+10]            ;  Case 0 of switch 00404229
	00404259 MOV ECX,DWORD PTR SS:[ESP+10]            ;  Case 2 of switch 00404229
	00404271 MOV EAX,DWORD PTR SS:[ESP+10]            ;  Case 30 of switch 00404229
	00404289 MOV EDX,DWORD PTR SS:[ESP+10]            ;  Case 31 of switch 00404229
	004042A1 MOV ECX,DWORD PTR SS:[ESP+10]            ;  Case 32 of switch 00404229
	004042B9 MOV EAX,DWORD PTR SS:[ESP+10]            ;  Case 33 of switch 00404229
	004042D1 MOV EDX,DWORD PTR SS:[ESP+10]            ;  Case 35 of switch 00404229
	004042E9 MOV ECX,DWORD PTR SS:[ESP+8]             ;  Case 37 of switch 00404229
	004042FC MOV EDX,DWORD PTR SS:[ESP+8]             ;  Case 38 of switch 00404229
	0040430F MOV EAX,DWORD PTR SS:[ESP+10]            ;  Case 40 of switch 00404229
	*/


	switch (HeadCode)
	{
	case 0x00:
	{
		ExDataServerLogin(aIndex, (SDHP_SERVERINFO *)aRecv);
	}
	break;
	case 0x02:
	{
		GDCharCloseRecv(aIndex, (SDHP_USERCLOSE *)aRecv);
	}
	break;
	case 0x30:
	{
		GDGuildCreateSend(aIndex, (SDHP_GUILDCREATE *)aRecv);
	}
	break;
	case 0x31:
	{
		GDGuildDestroyRecv(aIndex, (SDHP_GUILDDESTROY *)aRecv);
	}
	break;
	case 0x32:
	{
		GDGuildMemberAdd(aIndex, (SDHP_GUILDMEMBERADD *)aRecv);
	}
	break;
	case 0x33:
	{
		GDGuildMemberDel(aIndex, (SDHP_GUILDMEMBERDEL *)aRecv);
	}
	break;
	/*case 0x34:	Packet Sended to Update Guilds - Not Called by any function of GS, so here is useless
	break;*/
	case 0x35:
	{
		DGGuildMemberInfoRequest(aIndex, (SDHP_GUILDMEMBER_INFO_REQUEST *)aRecv);
	}
	break;
	case 0x37:
	{
		DGGuildScoreUpdate(aIndex, (SDHP_GUILDSCOREUPDATE *)aRecv);
	}
	break;
	case 0x38:
	{
		GDGuildNoticeSave(aIndex, (SDHP_GUILDNOTICE *)aRecv);
	}
	break;
	case 0x40:
	{
		SDHP_GUILDCREATED pMsg = { 0 };
		pMsg.h.set(0x40, sizeof(pMsg));
		for (std::map<string, tagGUILD_INFO_STRUCT>::iterator it = guildsMap.begin(); it != guildsMap.end(); ++it)
		{
			pMsg.Number = it->second.m_iNumber;
			memcpy(pMsg.GuildName, it->second.m_szGuildName, 9);
			memcpy(pMsg.Master, it->second.m_szGuildMaster, 11);
			memcpy(pMsg.Mark, it->second.m_Mark, 32);
			pMsg.score = it->second.m_Score;
			g_EXManager.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		}
		SDHP_GUILDLISTSTATE pMsg2 = { 0 };
		pMsg2.h.set(0x41, sizeof(pMsg2));
		pMsg2.State = 1;
		pMsg2.Count = 0;
		g_EXManager.DataSend(aIndex, (LPBYTE)&pMsg2, pMsg2.h.size);
	}
	break;
	default:
#ifdef DEBUG
		g_Log.LogAdd(g_Colors.Red(), "[EX_ProtocolCore] :: unknown packet Head(%02X) Size(%d)", HeadCode, iSize);
		g_Log.LogPacket_XS(g_Colors.Red(), "EX_ProtocolCore", aRecv);
#endif
		return;
	}

}
//-----------------------------------------------------------------------------------------------------------

void ExDataServerLogin(int aIndex, SDHP_SERVERINFO * lpMsg)
{
	if (g_EXManager.AddServer(aIndex, lpMsg->ServerCode, lpMsg->ServerName, lpMsg->Port) == true)
	{
		g_Log.LogAdd(g_Colors.BlueViolet(), "[ExProtocol][ExDataServerLogin] :: GS(%s) Index(%d) Port(%d) connected", lpMsg->ServerName,
			lpMsg->ServerCode, lpMsg->Port);

		SDHP_GUILDLISTSTATE pMsg = { 0 };
		pMsg.h.set(0x41, sizeof(pMsg));
		pMsg.State = 0;
		pMsg.Count = guildsMap.size();
		g_EXManager.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	}

	/*
	SDHP_RESULT pResult = {0};
	// ----
	pResult.h.set(0x00, sizeof(pResult));
	pResult.Result = 0;
	// ----
	switch(lpMsg->Type)
	{
		case 1: // GameServer
		{
			if(g_EXManager.AddServer(aIndex, lpMsg->ServerCode, lpMsg->ServerName, lpMsg->Port) == true)
			{
				g_Log.LogAdd(g_Colors.BlueViolet(), "[ExProtocol][ExDataServerLogin] :: GS(%s) Index(%d) Port(%d) connected", lpMsg->ServerName,
				lpMsg->ServerCode, lpMsg->Port);
				// ----
				pMsg.Result = 1;
			}
		} 
		break;

		case 2: // ChatServer
		{
		g_Log.LogAdd(0x000000, "[ExDataServerLogin][ExDataServerLogin] :: Chat Server Connected");
		}
		break;
	}
	// ----
	g_EXManager.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
	*/

}

//-----------------------------------------------------------------------------------------------------------
void GDCharCloseRecv(int aIndex, SDHP_USERCLOSE * aRecv)
{
	char gName[9] = { 0 };
	char gMember[10] = { 0 };

	memcpy(gName, aRecv->GuildName, sizeof(aRecv->GuildName));
	memcpy(gMember, aRecv->CharName, sizeof(aRecv->CharName));

	auto it = guildsMap.find(gName);
	for (int i = 0; it != guildsMap.end() && i < MAX_MEMBER_GUILD; i++)
	{
		if (it->second.m_szGuildMember[i][0] == '\0')
			continue;

		if (strcmp(it->second.m_szGuildMember[i], gMember) == 0)
		{
			it->second.m_btConnected[i] = -1;
			//g_Log.LogAdd(g_Colors.Black(), "[GDCharCloseRecv()] disconnected user(%s)", it->second.m_szGuildMember[i]);

			SDHP_USERCLOSE pResult;
			pResult.h.set(0x02, sizeof(pResult));
			memcpy(pResult.GuildName, aRecv->GuildName, sizeof(aRecv->GuildName));
			memcpy(pResult.CharName, aRecv->CharName, sizeof(aRecv->CharName));
			g_EXManager.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		}
	}
}

//-----------------------------------------------------------------------------------------------------------

void GDGuildCreateSend(int aIndex, SDHP_GUILDCREATE * aRecv)
{
	SDHP_GUILDCREATE_RESULT	pResult;
	char					szMaster[11]	= {0};
	char					szGuild[9]		= {0};
	// ----
	pResult.h.set(0x30, sizeof(pResult));
	pResult.Flag		= 1;
	pResult.Result		= 0;
	pResult.NumberH		= aRecv->NumberH;
	pResult.NumberL = aRecv->NumberL;

	/*
	pResult.unk[0] = 0xCC;
	pResult.unk[1] = 0xCC;
	pResult.unk[2] = 0xCC;

	pResult.unk2[0] = 0xCC;
	pResult.unk2[1] = 0xCC;
	*/

	//pResult.btGuildType	= aRecv->btGuildType;
	// ----
	memcpy(pResult.GuildName, aRecv->GuildName, 9);
	memcpy(pResult.Master, aRecv->Master, 11);
	// ----
	if(lstrlen(aRecv->GuildName) < 4)
	{
		pResult.Result	= 2;
		pResult.Flag	= 1;
		// ----
		g_EXManager.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		// ----
		return;
	}
	// ----
	if(lstrlen(aRecv->Master) < 3)
	{
		pResult.Result	= 2;
		pResult.Flag	= 1;
		// ----
		g_EXManager.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		// ----
		return;
	}
	// ----
	memcpy(szMaster, aRecv->Master, 10);
	memcpy(szGuild, aRecv->GuildName, 8);
	// ----
	if (SpaceSyntexCheck(szGuild) != FALSE)
	{
		if (SQLSyntexCheck(szGuild) != FALSE)
		{
			if (validateName(szGuild) != FALSE)
			{
				g_EXDbManager.ExecFormat("SELECT G_Name FROM Guild WHERE G_Name='%s'", szGuild);
				if (g_EXDbManager.Fetch() == SQL_NO_DATA)//g_bCanCreateDeleteGuild 
				{
					g_EXDbManager.Clear();
					g_EXDbManager.ExecFormat("SELECT Name FROM GuildMember WHERE Name='%s'", szMaster);
					// ----
					// Check if Exist
					if (g_EXDbManager.Fetch() == SQL_NO_DATA)
					{
						g_EXDbManager.Clear();
						// ----
						// #138: only counts as created if WZ_GuildCreate returns 0. The original ExDB replied success and
						// put the guild in the cache even when the database refused (for example, a master that does not exist).
						bool bCreated = false;
						// ----
						if (g_EXDbManager.ExecFormat("WZ_GuildCreate '%s', '%s'", szGuild, szMaster) == TRUE)
						{
							if (g_EXDbManager.Fetch() != SQL_NO_DATA)
							{
								if (g_EXDbManager.GetInt(0) == 0)
								{
									bCreated = true;
									//g_EXDbManager.Fetch();
									g_EXDbManager.Clear();
									char szMsg[256];
									wsprintf(szMsg, "UPDATE Guild SET G_Mark=? WHERE G_Name='%s'", SqlQ(szGuild));
									g_EXDbManager.SetAsBinary(szMsg, aRecv->Mark, sizeof(aRecv->Mark));
									g_EXDbManager.Fetch();
								}
							}
						}
						// ----
						g_EXDbManager.Clear();
						// ----
						if (bCreated == false)
						{
							g_Log.LogAdd(g_Colors.Red(), "[ExProtocol][GDGuildCreateSend] :: WZ_GuildCreate refused guild(%s) master(%s)", szGuild, szMaster);
							// ----
							pResult.Result	= 0;
							pResult.Flag	= 1;
							g_EXManager.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
							return;
						}
						// ----
						g_EXDbManager.ExecFormat("SELECT Number FROM Guild WHERE G_Name='%s'", szGuild);
						g_EXDbManager.Fetch();
						pResult.GuildNumber = g_EXDbManager.GetInt("Number");

						//g_Log.LogAdd(g_Colors.Black(), "pResult.GuildNumber(%d)", pResult.GuildNumber);


						memcpy(pResult.Mark, aRecv->Mark, sizeof(pResult.Mark));
						// ----

						g_EXDbManager.Clear();

						tagGUILD_INFO_STRUCT pGuildInfo;
						pGuildInfo.m_iNumber = pResult.GuildNumber;
						memcpy(pGuildInfo.m_szGuildName, aRecv->GuildName, 9);
						memcpy(pGuildInfo.m_szGuildMaster, aRecv->Master, 11);
						memcpy(pGuildInfo.m_Mark, aRecv->Mark, 32);
						pGuildInfo.m_Score = 1;

						for (int i = 0; i < MAX_MEMBER_GUILD; i++)
						{
							pGuildInfo.m_btConnected[i] = -1;
						}

						//g_EXDbManager.GetStr("G_Notice", pGuildInfo.m_szGuildNotice);

						guildsMap.insert(guildsMap.end(), std::make_pair(pGuildInfo.m_szGuildName, pGuildInfo));

						//g_Log.LogAdd(g_Colors.Black(), "[EX->GS][GDGuildCreateSend] ::  INSERTED(%s)", guildsMap[pGuildInfo.m_szGuildName].m_szGuildMaster);

						//pGuildInfo.m_btConnected[0] = 0; //MuLoginFindUser(szMaster); Server where the user is connected??
						//pResult.unk2[0] = 2;//pServer?

						pResult.Result = 1;
						// ----
						for (int i = 0; i<MAX_OBJECT; i++)
						{
							//if ((m_ExServObj[i].m_Index != -1) && (m_ExServObj[i].m_State >= 3))
							if (m_ExServObj[i].m_Index != -1)
							{
								pResult.Flag = (i == aIndex) ? 1 : 0;
								g_EXManager.DataSend(i, (LPBYTE)&pResult, pResult.h.size);
								//g_Log.LogAdd(g_Colors.Black(), "[EX->GS][GDGuildCreateSend] ::  pResult headcode(%02X) size(%d)", pResult.h.headcode, pResult.h.size);
							}
						}
						// ----

						//#pragma message(" [ERROR] !!! : Send Also the GuildMemberInfo")

						DGGuildMemberInfoRequest(aIndex, pGuildInfo.m_szGuildMaster);

						return;
					}
					else
					{
						pResult.Result = 3;	// Is Member of a Guild
					}
				}
			}
			else
			{
				pResult.Result = 0;
			}
		}
		else
		{
			pResult.Result	= 5;
			pResult.Flag	= 1;
		}
	}
	else
	{
		pResult.Result		= 4;
	}
	// ----
	//g_Log.LogAdd(g_Colors.Black(), "[EX->GS][GDGuildCreateSend] ::  pResult headcode(%02X) size(%d)", pResult.h.headcode, pResult.h.size);
	g_EXManager.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
}
//-----------------------------------------------------------------------------------------------------------

void GDGuildDestroyRecv(int aIndex, SDHP_GUILDDESTROY * aRecv)
{
	// SECURITY FIX (2026-12-02): pResult was not initialized, so "Result != 3" below read stack garbage and the
	// guild deletion could be skipped (or a garbage result sent) at random.
	SDHP_GUILDDESTROY_RESULT pResult = {0};
	
	pResult.h.set(0x31, sizeof(pResult));
	memcpy(pResult.GuildName, aRecv->GuildName, 8);
	memcpy(pResult.Master, aRecv->Master, 10);
	char szGuildMaster[11]={0};
	char szGuildName[9]={0};
	memcpy(szGuildMaster, aRecv->Master, 10);
	memcpy(szGuildName, aRecv->GuildName, 8);
	pResult.NumberH = aRecv->NumberH;
	pResult.NumberL = aRecv->NumberL;
	pResult.Flag = 0;	
	// Flag is set per GameServer below: 1 for the server that asked, 0 for the others. (FIX 2026-12-02: was a
	// #pragma message warning on every build.)
	

	if(lstrlen(szGuildMaster) < 4)
		pResult.Result =	3;

	if(lstrlen(szGuildName) < 2)
		pResult.Result = 3;

	if (pResult.Result != 3)
	{
		g_EXDbManager.ExecFormat("DELETE FROM GuildMember WHERE G_Name='%s'", szGuildName);
		g_EXDbManager.Clear();
		g_EXDbManager.ExecFormat("DELETE FROM Guild WHERE G_Name='%s'", szGuildName);
		g_EXDbManager.Clear();

		guildsMap.erase(szGuildName);

		pResult.Result = 4;
	}

/*
if(g_bCanCreateDeleteGuild == false)
pResult.Result = 3;

	if(pResult.Result != 3)
	{
		BOOL bRet = FALSE;

		g_EXDbManager.ExecFormat("WZ_CS_CheckSiegeGuildList '%s'", szGuildName);
		if(g_EXDbManager.Fetch() != SQL_NO_DATA)
			bRet = g_EXDbManager.GetInt(0);
		
		g_EXDbManager.Clear();

		// Can't Delete if is Registered on Castle Siege
		if(bRet == TRUE)
			pResult.Result = 3;

		if(pResult.Result != 3)
		{
			g_EXDbManager.ExecFormat("DELETE FROM GuildMember WHERE G_Name='%s'", szGuildName);
			g_EXDbManager.Clear();
			g_EXDbManager.ExecFormat("DELETE FROM Guild WHERE G_Name='%s'", szGuildName);
			g_EXDbManager.Clear();
			pResult.Result = 4;
		}
	}
// (2026-12-02) Unions and rivals (and Castle Siege) do not exist in 0.97d: there is nothing else to remove.
	*/

	
	for(int i=0;i<MAX_OBJECT;i++)
	{
		// if (m_ExServObj[i].m_Index != -1 && m_ExServObj[i].m_State >= 3)
		if (m_ExServObj[i].m_Index != -1)
		{
			pResult.Flag = (i == aIndex) ? 1 : 0;
			g_EXManager.DataSend(i, (LPBYTE)&pResult, pResult.h.size);
		}
	}	
}
//-----------------------------------------------------------------------------------------------------------

void GDGuildMemberAdd(int aIndex, SDHP_GUILDMEMBERADD * aRecv)
{
	SDHP_GUILDMEMBERADD_RESULT pResult;

	pResult.h.set(0x32, sizeof(pResult));
	memcpy(pResult.GuildName, aRecv->GuildName, 9);
	pResult.NumberH = aRecv->NumberH;
	pResult.NumberL = aRecv->NumberL;
	memcpy(pResult.MemberID, aRecv->MemberID, 11);
	char szGuildMember[11]={0};
	char szGuildName[9]={0};
	memcpy(szGuildMember, aRecv->MemberID, 10);
	memcpy(szGuildName, aRecv->GuildName, 8);
	pResult.pServer = m_ExServObj[aIndex].m_ServerCode;
	pResult.Result = 0;

	if(lstrlen(szGuildName) < 3)
	{
		pResult.Result = 0;
		g_EXManager.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if(lstrlen(szGuildMember) < 4)
	{
		pResult.Result = 0;
		g_EXManager.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	// Check if Member Exist
	if(g_EXDbManager.ExecFormat("SELECT Name FROM GuildMember WHERE Name='%s'", szGuildMember) == TRUE)
	{
		if(g_EXDbManager.Fetch() != SQL_NO_DATA)
		{
			g_EXDbManager.Clear();
			pResult.Result = 4;
			g_EXManager.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}
	}
	g_EXDbManager.Clear();
	
	// Add Member
	if(g_EXDbManager.ExecFormat("INSERT INTO GuildMember (Name, G_Name) VALUES ('%s', '%s')", szGuildMember, szGuildName) == FALSE)
	{
		g_EXDbManager.Clear();
		pResult.Result = 4;
		g_EXManager.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
	g_EXDbManager.Clear();

	// Add Guild Member into Memory
	auto it = guildsMap.find(szGuildName);

	for (int i = 0; it != guildsMap.end() && i < MAX_MEMBER_GUILD; i++)
	{
		if (it->second.m_szGuildMember[i][0] == '\0')
		{
			memcpy(it->second.m_szGuildMember[i], szGuildMember, 10);
			//g_Log.LogAdd(g_Colors.Black(), "[GDGuildMemberAdd] :: added member(%s) to index(%d) of guild(%s)", szGuildMember, i, it->second.m_szGuildName);
			break;
		}
	}

	// (2026-12-02) The member is in the table and in memory; the result goes to every GameServer below.
	pResult.Result = 1;

	// Send Data to All Servers
	for(int i=0;i<MAX_OBJECT;i++)
	{
		//if (m_ExServObj[i].m_Index != -1 && m_ExServObj[i].m_State >= 3)
		if (m_ExServObj[i].m_Index != -1)
		{
			pResult.Flag = (i == aIndex) ? 1 : 0;
			g_EXManager.DataSend(i, (LPBYTE)&pResult, pResult.h.size);
		}
	}
}
//-----------------------------------------------------------------------------------------------------------

void GDGuildMemberDel(int aIndex, SDHP_GUILDMEMBERDEL * aRecv)
{
	SDHP_GUILDMEMBERDEL_RESULT pResult;

	pResult.h.set(0x33, sizeof(pResult));
	memcpy(pResult.GuildName, aRecv->GuildName, 9);
	pResult.NumberH = aRecv->NumberH;
	pResult.NumberL = aRecv->NumberL;
	memcpy(pResult.MemberID, aRecv->MemberID, 11);
	pResult.Result = 0;
	char szGuildMember[11]={0};
	char szGuildName[9]={0};
	memcpy(szGuildMember, aRecv->MemberID, 10);
	memcpy(szGuildName, aRecv->GuildName, 8);
	
	if(lstrlen(szGuildName) < 3)
	{
		pResult.Result = 3;
		g_EXManager.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if(lstrlen(szGuildMember) < 4)
	{
		pResult.Result = 3;
		g_EXManager.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	// Delete FROM GuildMember
	if(g_EXDbManager.ExecFormat("DELETE FROM GuildMember WHERE Name='%s'", szGuildMember) == FALSE)
	{
		g_EXDbManager.Clear();
		pResult.Result = 3;
		g_EXManager.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
	g_EXDbManager.Clear();
	
	// Delete Guild Member from Memory
	auto it = guildsMap.find(szGuildName);

	char gMember[11] = { 0 };
	for (int i = 0; it != guildsMap.end() && i < MAX_MEMBER_GUILD; i++)
	{
		memcpy(gMember, it->second.m_szGuildMember[i], 10);
		if (strcmp(gMember, szGuildMember) == 0)
		{
			it->second.m_szGuildMember[i][0] = '\0';
			//g_Log.LogAdd(g_Colors.Black(), "[GDGuildMemberAdd] :: cleared member(%s) to index(%d) of guild(%s)", szGuildMember, i, it->second.m_szGuildName);
			break;
		}

	}

	// Send Data to All Servers
	pResult.Result = 1;

	for(int i=0;i<MAX_OBJECT;i++)
	{
		//if (m_ExServObj[i].m_Index != -1 && m_ExServObj[i].m_State >= 3)
		if (m_ExServObj[i].m_Index != -1)
		{
			pResult.Flag = (i == aIndex) ? 1 : 0;
			g_EXManager.DataSend(i, (LPBYTE)&pResult, pResult.h.size);
		}
	}
}
//-----------------------------------------------------------------------------------------------------------

void DGGuildMemberInfoRequest(int aIndex, SDHP_GUILDMEMBER_INFO_REQUEST * aRecv)
{

	char cBUFFER[2048]={0};
	int iLoginUserIndex = -1;
	SDHP_GUILDALL_COUNT * pListCount = (SDHP_GUILDALL_COUNT *)cBUFFER;
	int lOfs = sizeof(SDHP_GUILDALL_COUNT);
	SDHP_GUILDALL * pList;
	SDHP_GUILDMEMBER_INFO pResult={0};

	pResult.h.set(0x35, sizeof(pResult));
	memcpy(pResult.MemberID, aRecv->MemberID, 10);
	char szGuildMember[11]={0};
	memcpy(szGuildMember, aRecv->MemberID, 10);

	/*
	int iIndex = MuLoginFindUser(szGuildMember); 
	if (iIndex == -1)
		pResult.pServer = -1;
	else
		pResult.pServer = g_MuLoginUserData[iIndex].m_ServObjCode;
		*/

	if(lstrlen(szGuildMember) < 4)
		return;

	// Get Guild Member Info
	if(g_EXDbManager.ExecFormat("SELECT G_Name, G_Level FROM GuildMember WHERE Name='%s'", szGuildMember) != TRUE)
	{
		g_EXDbManager.Clear();
		return;
	}

	if(g_EXDbManager.Fetch() == SQL_NO_DATA)
	{
		g_EXDbManager.Clear();
		return;
	}



	g_EXDbManager.GetStr("G_Name", pResult.GuildName);
	/*
	pListCount->btGuildType = g_EXDbManager.GetInt("G_Type");
	pResult.btGuildType = pListCount->btGuildType;
	pResult.btGuildStatus = g_EXDbManager.GetInt("G_Status");
	*/
	g_EXDbManager.Clear();

	//std::map<std::string, tagGUILD_INFO_STRUCT, strCmp>::iterator _Iter = guildsMap.find(pResult.GuildName);

	//if(_Iter == guildsMap.end())
	//	return;

	// connected user
	char gName[9] = { 0 };
	char gMember[10] = { 0 };

	memcpy(gName, pResult.GuildName, 9);
	memcpy(gMember, szGuildMember, 10);

	auto it = guildsMap.find(gName);
	for (int i = 0; it != guildsMap.end() && i < MAX_MEMBER_GUILD; i++)
	{
		if (it->second.m_szGuildMember[i][0] == '\0')
			continue;

		if (strcmp(it->second.m_szGuildMember[i], gMember) == 0)
		{
			it->second.m_btConnected[i] = m_ExServObj[aIndex].m_ServerCode;

			pResult.pServer = it->second.m_btConnected[i];

			//g_Log.LogAdd(g_Colors.Black(), "[DGGuildMemberInfoRequest()] connected user(%s)", it->second.m_szGuildMember[i]);
		}
	}
	// end user connected


	tagGUILD_INFO_STRUCT pGuildInfo = guildsMap[pResult.GuildName];// = _Iter->second;



	// Send GuildMasterList
	if(true)
	{
		pListCount->Count = 1;
		memcpy(pListCount->GuildName, pResult.GuildName, 8);
		memcpy(pListCount->Master, pGuildInfo.m_szGuildMaster, 10);
		pListCount->pServer = pGuildInfo.m_btConnected[0];
		//pListCount->pServer = 2;

		for (int i = 1; i<MAX_MEMBER_GUILD; i++)
		{
			if (pGuildInfo.m_szGuildMember[i][0] == '\0')
				continue;

			pList = (SDHP_GUILDALL *)((LPBYTE)cBUFFER + lOfs);
			memcpy(pList->MemberID, pGuildInfo.m_szGuildMember[i], 10);

			pList->pServer = pGuildInfo.m_btConnected[i];

			//g_Log.LogAdd(g_Colors.Black(), "[pList->MemberID(%s)] pList->pServer(%d)", pList->MemberID, pList->pServer);

			lOfs+=sizeof(SDHP_GUILDALL);
			pListCount->Count++;
		}


	}

	int size = sizeof(SDHP_GUILDALL_COUNT)+(pListCount->Count - 1)* sizeof(SDHP_GUILDALL);
	pListCount->h.set(0x36, size);

	for(int i=0;i<MAX_OBJECT;i++)
	{
		//if (m_ExServObj[i].m_Index != -1 && m_ExServObj[i].m_State >= 3)
		if (m_ExServObj[i].m_Index != -1)
		{
			//g_Log.LogAdd(g_Colors.Black(), "[EXProtocol][DGGuildMemberInfoRequest] :: Result1 Head(%02X) Size(%d) Result2 Head(%02X) Size(%d)", pResult.h.headcode, pResult.h.size, pListCount->h.headcode, size);
			g_EXManager.DataSend(i, (LPBYTE)&pResult, pResult.h.size);
			g_EXManager.DataSend(i, (LPBYTE)cBUFFER, size);
		}
	}
}
//-----------------------------------------------------------------------------------------------------------

void DGGuildMemberInfoRequest(int aIndex, char* gMaster)
{
	//g_Log.LogAdd(g_Colors.Black(), "[EXProtocol][DGGuildMemberInfoRequest] :: gMaster(%s)", gMaster);

	char cBUFFER[28] = { 0 };
	int iLoginUserIndex = -1;
	SDHP_GUILDALL_COUNT * pListCount = (SDHP_GUILDALL_COUNT *)cBUFFER;
	int lOfs = sizeof(SDHP_GUILDALL_COUNT);
	SDHP_GUILDALL * pList;
	SDHP_GUILDMEMBER_INFO pResult = { 0 };

	pResult.h.set(0x35, sizeof(pResult));
	memcpy(pResult.MemberID, gMaster, 10);
	char szGuildMember[11] = { 0 };
	memcpy(szGuildMember, gMaster, 10);

	//pResult.pServer = m_ExServObj[0].m_ServerCode;
	pResult.pServer = m_ExServObj[aIndex].m_ServerCode;

	if (lstrlen(szGuildMember) < 4)
		return;

	// Get Guild Member Info
	if (g_EXDbManager.ExecFormat("SELECT G_Name, G_Level FROM GuildMember WHERE Name='%s'", szGuildMember) != TRUE)
	{
		g_EXDbManager.Clear();
		return;
	}

	if (g_EXDbManager.Fetch() == SQL_NO_DATA)
	{
		g_EXDbManager.Clear();
		return;
	}

	g_EXDbManager.GetStr("G_Name", pResult.GuildName);
	g_EXDbManager.Clear();

	// connected user
	char gName[9] = { 0 };
	char gMember[10] = { 0 };

	memcpy(gName, pResult.GuildName, 9);
	memcpy(gMember, szGuildMember, 10);

	auto it = guildsMap.find(gName);
	if (it != guildsMap.end())
	{
		memcpy(it->second.m_szGuildMember, szGuildMember, 10);
		it->second.m_btConnected[0] = m_ExServObj[aIndex].m_ServerCode;
		pResult.pServer = it->second.m_btConnected[0];
	}
	//g_Log.LogAdd(g_Colors.Black(), "[DGGuildMemberInfoRequest()] connected user(%s) master(%s)", it->second.m_szGuildMember[0], it->second.m_szGuildMaster);

	// end user connected

	//C2 00 1C 36 68 6F 6C 61 78 61 78 73 CC 01 45 63 6C 69 70 73 65 00 00 00 CC CC 00 00


	tagGUILD_INFO_STRUCT pGuildInfo = guildsMap[pResult.GuildName];
/*
C2 00 1C 36
68 6F 6C 61 78 61 78 73 CC
01
45 63 6C 69 70 73 65 00 00 00 CC
CC 00 00
*/
	pListCount->h.set(0x36, 28);

	memcpy(pListCount->GuildName, pResult.GuildName, 8);
	pListCount->Count = 1;
	memcpy(pListCount->Master, pGuildInfo.m_szGuildMaster, 10);
	// pListCount->pServer = 1;
	pListCount->pServer = m_ExServObj[aIndex].m_ServerCode;

	for (int i = 0; i<MAX_OBJECT; i++)
	{
		if (m_ExServObj[i].m_Index != -1)
		{
			g_EXManager.DataSend(i, (LPBYTE)&pResult, pResult.h.size);
			g_EXManager.DataSend(i, (LPBYTE)cBUFFER, 28);
		}
	}

}
//-----------------------------------------------------------------------------------------------------------

void DGGuildScoreUpdate(int aIndex, SDHP_GUILDSCOREUPDATE * aRecv)
{
	SDHP_GUILDSCOREUPDATE pResult;

	pResult.h.set(0x37, sizeof(pResult));
	memcpy(pResult.GuildName, aRecv->GuildName, 9);
	char szGuildName[11]={0};
	memcpy(szGuildName, aRecv->GuildName, 10);

	// Update Score	and send Packet
	if(g_EXDbManager.ExecFormat("UPDATE Guild SET G_Score=%d WHERE G_Name='%s'", aRecv->Score, szGuildName) == TRUE)
	{
		pResult.Score = aRecv->Score;

		// update score in memory
		auto it = guildsMap.find(szGuildName);
		if (it != guildsMap.end())
			it->second.m_Score = pResult.Score;

		for (int i = 0; i<MAX_OBJECT; i++)
		{
			//if (m_ExServObj[i].m_Index != -1 && m_ExServObj[i].m_State >= 3)
			if (m_ExServObj[i].m_Index != -1)
			{
				g_EXManager.DataSend(i, (LPBYTE)&pResult, pResult.h.size);
			}
		}
	}
}
//-----------------------------------------------------------------------------------------------------------

void GDGuildNoticeSave(int aIndex, SDHP_GUILDNOTICE * aRecv)
{
	SDHP_GUILDNOTICE pResult;

	pResult.h.set(0x38, sizeof(pResult));
	memcpy(pResult.GuildName, aRecv->GuildName, 9);
	memcpy(pResult.szGuildNotice, aRecv->szGuildNotice, sizeof(pResult.szGuildNotice));

	char szMsg[256];

	// SECURITY FIX (2026-12-02): the notice (char[60]) and the guild name (char[8]) arrive without a guaranteed
	// terminator; work on terminated copies so the checks and the query never read past the packet.
	char szNotice[sizeof(aRecv->szGuildNotice) + 1]	= {0};
	char szGuildName[sizeof(aRecv->GuildName) + 1]	= {0};
	memcpy(szNotice, aRecv->szGuildNotice, sizeof(aRecv->szGuildNotice));
	memcpy(szGuildName, aRecv->GuildName, sizeof(aRecv->GuildName));

	if (SQLSyntexCheck(szNotice, true) != FALSE)
	{
		g_EXDbManager.ExecFormat("UPDATE Guild SET G_Notice='%s' WHERE G_Name='%s'", szNotice, szGuildName);
	}
	else
	{
		g_Log.LogAdd(g_Colors.Red(), "[GDGuildNoticeSave()] Could not update the news(%s)", aRecv->szGuildNotice);
	}


	/*
	wsprintf("UPDATE Guild SET G_Notice=? WHERE G_Name='%s'", pResult.GuildName);
	g_EXDbManager.SetAsBinary(szMsg, (LPBYTE)pResult.szGuildNotice, sizeof(pResult.szGuildNotice));
	*/

	g_EXDbManager.Fetch();
	g_EXDbManager.Clear();

	for(int i=0;i<MAX_OBJECT;i++)
	{
		//if (m_ExServObj[i].m_Index != -1 && m_ExServObj[i].m_State >= 3)
		if (m_ExServObj[i].m_Index != -1)
		{
			g_EXManager.DataSend(i, (LPBYTE)&pResult, pResult.h.size);
		}
	}
}
//-----------------------------------------------------------------------------------------------------------

/*
void GDGuildReqAssignStatus(int aIndex, EXSDHP_GUILD_ASSIGN_STATUS_REQ * aRecv)
{
	EXSDHP_GUILD_ASSIGN_STATUS_RESULT pResult;

	pResult.h.set(0xE1, sizeof(pResult));
	pResult.btGuildStatus = aRecv->btGuildStatus;
	pResult.btType = aRecv->btType;
	memcpy(pResult.szGuildName, aRecv->szGuildName, 9);
	memcpy(pResult.szTargetName, aRecv->szTargetName, 11);
	pResult.wUserIndex = aRecv->wUserIndex;
	pResult.btResult = 0;
	
	if(g_EXDbManager.ExecFormat("UPDATE GuildMember SET G_Status=%d WHERE Name='%s'",
		pResult.btGuildStatus, pResult.szTargetName) == TRUE)
		pResult.btResult = 1;

	// Send Packet
	for(int i=0;i<MAX_OBJECT;i++)
	{
		if(m_ExServObj[i].m_Index != -1 &&
			 m_ExServObj[i].m_State >= 3)
		{
			pResult.btFlag = (i == aIndex) ? 1 : 0;
			g_EXManager.DataSend(i, (LPBYTE)&pResult, pResult.h.size);
		}
	}
}
*/

//-----------------------------------------------------------------------------------------------------------

/*
void GDGuildReqAssignType(int aIndex, EXSDHP_GUILD_ASSIGN_TYPE_REQ * aRecv)
{
	EXSDHP_GUILD_ASSIGN_TYPE_RESULT pResult;

	pResult.h.set(0xE2, sizeof(pResult));
	pResult.btGuildType = aRecv->btGuildType;
	memcpy(pResult.szGuildName, aRecv->szGuildName, 9);
	pResult.wUserIndex = aRecv->wUserIndex;
	pResult.btResult = 0;
	
	if(g_EXDbManager.ExecFormat("UPDATE GuildMember SET G_Type=%d WHERE G_Name='%s'",
		pResult.btGuildType, pResult.szGuildName) == TRUE)
		pResult.btResult = 1;

	// Send Packet
	for(int i=0;i<MAX_OBJECT;i++)
	{
		if(m_ExServObj[i].m_Index != -1 &&
			 m_ExServObj[i].m_State >= 3)
		{
			pResult.btFlag = (i == aIndex) ? 1 : 0;
			g_EXManager.DataSend(i, (LPBYTE)&pResult, pResult.h.size);
		}
	}
}
*/

//-----------------------------------------------------------------------------------------------------------*/