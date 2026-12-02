// GMMng.cpp: implementation of the CGMMng class.
//
//////////////////////////////////////////////////////////////////////
// 운영자의 운영기능 처리를 담당한다.

#include "stdafx.h"
#include <string.h>
#include <stdio.h>
#include "..\\Include\\Prodef.h"
#include "user.h"
#include "GMMng.h"
#include "Protocol.h"
#include "Sprotocol.h"
#include "Gamemain.h"
#include "wsGameServer.h"
#include "DSProtocol.h"
#include "..\\Common\\winutil.h"
#include "giocp.h"

extern CwsGameServer	wsGServer;
extern CGuildClass		Guild;

void CGTeleportRecv(LPPMSG_TELEPORT lpMsg, int aIndex);
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CGMMng	cManager;


CGMMng::CGMMng()
{
	ManagerInit();
}

CGMMng::~CGMMng()
{
	
}

void CGMMng::Init()
{
	// 0.96.40 (0x004852F0): order and codes from the binary. 102, 103 and 105 are still
	// registered, but the ManagementProc switch sends them to default.
	cCommand.Add(lMsg.Get(3000),	GMCMD_DISCONNECT);
	cCommand.Add(lMsg.Get(3001),	GMCMD_SETPOSITION);
	cCommand.Add(lMsg.Get(3002),	GMCMD_COPYCHAR);
	cCommand.Add(lMsg.Get(3003),	GMCMD_ACCOUNTBLOCK);
	cCommand.Add(lMsg.Get(3004),	GMCMD_ACCOUNTBLOCKFREE);
	cCommand.Add(lMsg.Get(3005),	GMCMD_CHATBAN);
	cCommand.Add(lMsg.Get(3006),	GMCMD_CHATBANFREE);
	cCommand.Add(lMsg.Get(3007),	GMCMD_GUILDSETPOSITION);
	cCommand.Add(lMsg.Get(3008),	GMCMD_GUILDDISCONNECT);
	cCommand.Add(lMsg.Get(3009),	GMCMD_GUILDWAREND);
	cCommand.Add(lMsg.Get(3010),	GMCMD_GUILDWARSTART);
	cCommand.Add(lMsg.Get(3011),	GMCMD_GUILDWARSTOP);
	cCommand.Add(lMsg.Get(3013),	UMCMD_BILLCHECK);	
	cCommand.Add(lMsg.Get(3014),	UMCMD_GUILDWAR);
	cCommand.Add(lMsg.Get(3015),	UMCMD_BATTLESOCCERWAR);
	cCommand.Add(lMsg.Get(3016),	UMCMD_TRADEOPTION);

	// 0.96.40 (0x004852F0): second name of each command (3020..3036, without 3032)
	cCommand.Add(lMsg.Get(3020),	GMCMD_DISCONNECT);
	cCommand.Add(lMsg.Get(3021),	GMCMD_SETPOSITION);
	cCommand.Add(lMsg.Get(3022),	GMCMD_COPYCHAR);
	cCommand.Add(lMsg.Get(3023),	GMCMD_ACCOUNTBLOCK);
	cCommand.Add(lMsg.Get(3024),	GMCMD_ACCOUNTBLOCKFREE);
	cCommand.Add(lMsg.Get(3025),	GMCMD_CHATBAN);
	cCommand.Add(lMsg.Get(3026),	GMCMD_CHATBANFREE);
	cCommand.Add(lMsg.Get(3027),	GMCMD_GUILDSETPOSITION);
	cCommand.Add(lMsg.Get(3028),	GMCMD_GUILDDISCONNECT);
	cCommand.Add(lMsg.Get(3029),	GMCMD_GUILDWAREND);
	cCommand.Add(lMsg.Get(3030),	GMCMD_GUILDWARSTART);
	cCommand.Add(lMsg.Get(3031),	GMCMD_GUILDWARSTOP);
	cCommand.Add(lMsg.Get(3033),	UMCMD_BILLCHECK);
	cCommand.Add(lMsg.Get(3034),	UMCMD_GUILDWAR);
	cCommand.Add(lMsg.Get(3035),	UMCMD_BATTLESOCCERWAR);
	cCommand.Add(lMsg.Get(3036),	UMCMD_TRADEOPTION);

	// 0.96.40 (0x004852F0): new commands
	cCommand.Add(lMsg.Get(3017),	GMCMD_USERSTAT);
	cCommand.Add(lMsg.Get(3018),	GMCMD_USERTRACKING);
	cCommand.Add(lMsg.Get(3019),	GMCMD_USERWATCHING);
	cCommand.Add("\x2F\xC6\xF8\xC1\xD7",	GMCMD_FIRECRACK);	// "/폭죽" em CP949 (0x0050DE40)

	// /make (3012) exists only on the test server: 0.96.40 does not register 3012.
#if (TESTSERVER==1)
	cCommand.Add(lMsg.Get(3012),	GMCMD_ITEMCREATE);
#endif

	m_iWatchIndex = -1;	// 0.96.40 (0x004852F0): nobody watched
}

void CGMMng::ManagerInit()
{
	for( int n=0; n<MAX_MANAGER; n++)
	{
		ManagerIndex[n] = -1;
	}
}

int CGMMng::ManagerAdd(char *name, int aIndex)
{
	for( int n=0; n<MAX_MANAGER; n++)
	{
		if( ManagerIndex[n] == -1 )
		{
			strcpy(szManagerName[n], name);
			ManagerIndex[n] = aIndex;
			return n;
		}
	}
	return -1;
}

void CGMMng::ManagerDel(char *name)
{
	for( int n=0; n<MAX_MANAGER; n++)
	{
		if( ManagerIndex[n] != -1 )
		{
			if( strcmp(szManagerName[n], name) == 0 )
			{
				ManagerIndex[n] = -1;
				return;
			}
		}
	}
}

void CGMMng::ManagerSendData(char *szMsg, int size)
{
	for( int n=0; n<MAX_MANAGER; n++)
	{
		if( ManagerIndex[n] != -1 )
		{
			GCServerMsgStringSend(szMsg, ManagerIndex[n], 0);
		}
	}
}

// 0.96.40 (0x00485B10): sends a raw packet to all registered GMs (used by GCDamageSend
// when the watched player hits or gets hit)
void CGMMng::DataSend(LPBYTE uBuff, int size)
{
	for( int n=0; n<MAX_MANAGER; n++)
	{
		if( ManagerIndex[n] != -1 )
		{
			::DataSend(ManagerIndex[n], uBuff, size);
		}
	}
}

void CGMMng::BattleInfoSend(char *Name1, BYTE score1, char *Name2, BYTE score2)
{
	for( int n=0; n<MAX_MANAGER; n++)
	{
		if( ManagerIndex[n] != -1 )
		{
			GCGoalSend(ManagerIndex[n], Name1, score1, Name2, score2);
		}
	}
}

// 0.96.40 (0x00485C10): checks the 40 slots and compares case-insensitively (_stricmp). Unfilled
// slots have code 0 because cManager is global (the CGMCommand constructor only
// writes nCmdCode[0], source bug kept).
int CGMMng::GetCmd(char* szCmd)
{	
	for( int n=0; n<MAX_GMCOMMAND; n++)
	{
		if( cCommand.nCmdCode[n] > 0 )
		{
			if( _stricmp(szCmd, cCommand.szCmd[n]) == 0 )
			{
				return cCommand.nCmdCode[n];
			}
		}
	}
	return 0;
}

// 토큰을 스트링 형태로 넘긴다.
char * CGMMng::GetTokenString()
{
	char seps[] = " ";
	return strtok(NULL, seps);
}

// 토큰을 숫자 형태로 넘긴다.
int CGMMng::GetTokenNumber()
{
	char seps[] = " ";
	char * szToken;

	szToken = strtok(NULL, seps);

	if( szToken != NULL )
	{
		return atoi(szToken);
	}
	return 0;
}

int CGMMng::ManagementProc(LPOBJECTSTRUCT lpObj, char* szCmd, int aIndex)
{
	char seps[] = " ";
	char *szCmdToken;
	char string[256];
	char szId[20];
	char *pId = szId;
	

	int len= strlen(szCmd);
	if( len < 1 || len > 250 ) return FALSE;

	memset(szId, 0, 20);

	strcpy(string, szCmd);
	
	szCmdToken = strtok(string, seps);
	int command_number = GetCmd(szCmdToken);

	switch( command_number )
	{
	//------------------------------------------------------------------------
	// 강제 접속 종료
	case GMCMD_DISCONNECT :	
		//if( (lpObj->Authority&AUTHORITY_USER) != AUTHORITY_USER ) 
		if( (lpObj->AuthorityCode&AUTHORITY_CODE_DISCONNECT) != AUTHORITY_CODE_DISCONNECT) return 0;
		pId = GetTokenString();
		if( pId == NULL ) return 0;
		{
			int aIndex = gObjGetIndex(pId);
			if( aIndex >= 0 )
			{
				LogAdd(lMsg.Get(447),pId);
				CloseClient ( aIndex );
			}
		}
		break;
	case GMCMD_GUILDDISCONNECT :
		if( (lpObj->AuthorityCode&AUTHORITY_CODE_DISCONNECT) != AUTHORITY_CODE_DISCONNECT) return 0;
		pId = GetTokenString();
		if( pId == NULL ) return 0;
		{
			LPGUILD_INFO lpNode = Guild.SearchGuild(pId);
			if( lpNode != NULL )
			{
				int g_index;
				for( int n=0; n<MAX_GUILD; n++)
				{				
					if( lpNode->Index[n] >= 0 )
					{
						g_index = lpNode->Index[n];
						if( g_index >= 0 )
						{
							LogAdd(lMsg.Get(447),pId);
							CloseClient ( g_index );
						}
					}
				}
			}
		}
		break;
	//------------------------------------------------------------------------
	// 강제 위치 이동
	case GMCMD_SETPOSITION : 
		if( (lpObj->AuthorityCode&AUTHORITY_CODE_SETPOSITION) == AUTHORITY_CODE_SETPOSITION) 
		{
			pId = GetTokenString();
			int map, x, y;
			if( pId == NULL ) return 0;
			map = GetTokenNumber();
			x   = GetTokenNumber();
			y   = GetTokenNumber();
			int aIndex = gObjGetIndex(pId);
			if( aIndex >= 0 )
			{
				gObjTeleport(aIndex, map, x, y);
			}
		}
		else
		{
			// 0.96.40 (0x00486392..0x00486DB6): /move for a regular player. The reference GameServer.exe
			// (Spider's) has a third-party patch, `jmp` at 0x0048638A, that skips
			// this branch; the original Webzen code is still in the binary and is what goes here.
			pId = GetTokenString();
			if( pId == NULL ) break;
			{
				int m_number=-1, overLevel=0, subMoney=0;
				if( lpObj->Teleport )
				{
					// 0.96.40 (0x004863C3)
					GCServerMsgStringSend(lMsg.Get(1604), lpObj->m_Index, 1);
					return 0;
				}
				// 0.96.40 (0x004863F9): an open NPC shop (type 3) is closed before the test
				// (AND 0x0F zeroes type and AND 0xFC zeroes use)
				if( lpObj->m_IfState.use )
				{
					if( lpObj->m_IfState.type == 3 )
					{
						lpObj->TargetShopNumber = -1;
						lpObj->m_IfState.type = 0;
						lpObj->m_IfState.use = 0;
					}
				}
				// 거래중 이거나 상점 이용 중 일때는 사용할 수 없다.
				if( lpObj->m_IfState.use > 0 )
				{
					GCServerMsgStringSend(lMsg.Get(1604), lpObj->m_Index, 1);
					return 0;
				}
				// 0.96.40 (0x00486497)
				if( gObj[aIndex].IsInBattleGround )
				{
					GCServerMsgStringSend(lMsg.Get(1604), lpObj->m_Index, 1);
					return 0;
				}
				if( lpObj->m_PK_Level >= 6 )
				{
					// 살인마는 이동안됨
					GCServerMsgStringSend(lMsg.Get(1125), lpObj->m_Index, 1);
					return 0;
				}

				m_number   = -1;
				overLevel  = 0;
				subMoney   = 2000;

				// 0.96.40 (0x00486529..0x00486C69): each map accepts the lMsg 20xx name (strcmp)
				// or the 20xx+20 one (_stricmp). Gates, costs and levels from the binary.
				if( strcmp(pId, lMsg.Get(2000)) == 0 || _stricmp(pId, lMsg.Get(2020)) == 0 )	// 로랜시아
				{
					m_number = 17;
					overLevel = GetMapMoveLevel(lpObj, 0, 50);
				}
				else if( strcmp(pId, lMsg.Get(2001)) == 0 || _stricmp(pId, lMsg.Get(2021)) == 0 )	// 던전
				{
					m_number = 6;
					overLevel = GetMapMoveLevel(lpObj, 1, 50);
				}
				else if( strcmp(pId, lMsg.Get(2010)) == 0 || _stricmp(pId, lMsg.Get(2030)) == 0 )	// 던전 2
				{
					m_number = 10;
					subMoney = 3000;
					overLevel = GetMapMoveLevel(lpObj, 1, 60);
				}
				else if( strcmp(pId, lMsg.Get(2002)) == 0 || _stricmp(pId, lMsg.Get(2022)) == 0 )	// 데비아스
				{
					m_number = 22;
					overLevel = GetMapMoveLevel(lpObj, 2, 50);
				}
				else if( strcmp(pId, lMsg.Get(2003)) == 0 || _stricmp(pId, lMsg.Get(2023)) == 0 )	// 노리아
				{
					m_number = 27;
					overLevel = GetMapMoveLevel(lpObj, 3, 50);
				}
				else if( strcmp(pId, lMsg.Get(2004)) == 0 || _stricmp(pId, lMsg.Get(2024)) == 0 )	// 로스트타워
				{
					m_number = 42;
					subMoney = 5000;
					overLevel = GetMapMoveLevel(lpObj, 4, 90);
				}
				else if( strcmp(pId, lMsg.Get(2007)) == 0 || _stricmp(pId, lMsg.Get(2027)) == 0 )	// 로스트타워3 층
				{
					m_number = 33;
					subMoney = 5000;
					overLevel = GetMapMoveLevel(lpObj, 4, 100);
				}
				else if( strcmp(pId, lMsg.Get(2011)) == 0 || _stricmp(pId, lMsg.Get(2031)) == 0 )	// 로스트타워5 층
				{
					m_number = 37;
					subMoney = 5000;
					overLevel = GetMapMoveLevel(lpObj, 4, 110);
				}
				else if( strcmp(pId, lMsg.Get(2012)) == 0 || _stricmp(pId, lMsg.Get(2032)) == 0 )	// 로스트타워7 층
				{
					m_number = 41;
					subMoney = 8000;
					overLevel = GetMapMoveLevel(lpObj, 4, 120);
				}
				else if( strcmp(pId, lMsg.Get(2006)) == 0 || _stricmp(pId, lMsg.Get(2026)) == 0 )	// 경기장
				{
					m_number = 50;
					overLevel = GetMapMoveLevel(lpObj, 6, 50);
				}
				else if( strcmp(pId, lMsg.Get(2005)) == 0 || _stricmp(pId, lMsg.Get(2025)) == 0 )	// 아틀란스
				{
					m_number = 49;
					subMoney = 5000;
					overLevel = GetMapMoveLevel(lpObj, 7, 70);
					// 0.96.40 (0x00486A0D): on Uniria you cannot enter Atlans
					if( lpObj->pInventory[8].IsItem() )
					{
						if( lpObj->pInventory[8].m_Type == MAKE_ITEMNUM(13,2) )
						{
							GCServerMsgStringSend(lMsg.Get(702), lpObj->m_Index, 1);
							return 0;
						}
					}
				}
				else if( strcmp(pId, lMsg.Get(2008)) == 0 || _stricmp(pId, lMsg.Get(2028)) == 0 )	// 타르칸
				{
					m_number = 57;
					subMoney = 5000;
					overLevel = GetMapMoveLevel(lpObj, 8, 140);
				}
				else if( strcmp(pId, lMsg.Get(2013)) == 0 || _stricmp(pId, lMsg.Get(2033)) == 0 )	// 이카루스
				{
					// 0.96.40 (0x00486AEA): gate 62, level by map 8 as in the binary
					m_number = 62;
					subMoney = 15000;
					overLevel = GetMapMoveLevel(lpObj, 8, 170);
					// 0.96.40 (0x00486B73): requires Dinorant (slot 8) or wings (slot 7)
					if( lpObj->pInventory[8].m_Type != MAKE_ITEMNUM(13,3) &&
						(lpObj->pInventory[7].m_Type < MAKE_ITEMNUM(12,0) || lpObj->pInventory[7].m_Type > MAKE_ITEMNUM(12,6)) )
					{
						GCServerMsgStringSend(lMsg.Get(1604), lpObj->m_Index, 1);
						return 0;
					}
					// 0.96.40 (0x00486BE3): not from Uniria
					if( lpObj->pInventory[8].m_Type == MAKE_ITEMNUM(13,2) )
					{
						GCServerMsgStringSend(lMsg.Get(1604), lpObj->m_Index, 1);
						return 0;
					}
					// 0.96.40 (0x00486C1B): not even with a transformation ring
					if( lpObj->pInventory[10].m_Type == MAKE_ITEMNUM(13,10) || lpObj->pInventory[11].m_Type == MAKE_ITEMNUM(13,10) )
					{
						GCServerMsgStringSend(lMsg.Get(1604), lpObj->m_Index, 1);
						return 0;
					}
				}
				// 0.96.40: the binary does not have the TESTSERVER subMoney = 0
				if( m_number >= 0 )
				{
					if( overLevel <= lpObj->Level )
					{
						if( lpObj->Money-subMoney >= 0 )
						{
							// 0.96.40 (0x00486CB2): only charges if gObjMoveGate moved; fixed English log
							// in place of lMsg 568
							if( gObjMoveGate(lpObj->m_Index, m_number) )
							{
								lpObj->Money -= subMoney;
								LogAddTD("[%s][%s] Instant move command reduces money %d - %d [%d]", lpObj->AccountID, lpObj->Name, lpObj->Money, subMoney, lpObj->MapNumber);
								GCMoneySend(lpObj->m_Index, lpObj->Money);
							}
							else
							{
								LogAddTD("[%s][%s] Instant move command fail m_number = %d", lpObj->AccountID, lpObj->Name, m_number);
							}
						}
						else
						{
							GCServerMsgStringSend(lMsg.Get(1126), lpObj->m_Index, 1);
						}
					}
					else
					{
						char szTemp[256];
						wsprintf(szTemp, lMsg.Get(1117), overLevel);
						GCServerMsgStringSend(szTemp, lpObj->m_Index, 1);
						return 0;
					}
				}
			}
		}
		break;
	case GMCMD_GUILDSETPOSITION :
		if( (lpObj->AuthorityCode&AUTHORITY_CODE_SETPOSITION) != AUTHORITY_CODE_SETPOSITION) return 0;
		{
		pId = GetTokenString();
		int map, x, y;
		if( pId == NULL ) return 0;
		
		map = GetTokenNumber();
		x   = GetTokenNumber();
		y   = GetTokenNumber();
		
		LPGUILD_INFO lpNode = Guild.SearchGuild(pId);
		if( lpNode != NULL )
		{
			int g_index;
			for( int n=0; n<MAX_GUILD; n++)
			{				
				if( lpNode->Index[n] >= 0 )
				{
					g_index = lpNode->Index[n];
					gObjTeleport(g_index, map, x++, y);
				}
			}
		}
		}		
		break;
	case GMCMD_GUILDWARSTART :	// 경기 시작
		if( (lpObj->Authority&AUTHORITY_ADMIN) == AUTHORITY_ADMIN ) 
		{
			BattleSoccerGoalStart(0);
		}
		break;
	case GMCMD_GUILDWARSTOP :
		if( (lpObj->Authority&AUTHORITY_ADMIN) == AUTHORITY_ADMIN ) 
		{
			BattleSoccerGoalEnd(0);
		}
		else
		{
			// 길드 마스터 일때만 게임을 잠시 중단할 수 있다.
			if( gObj[aIndex].lpGuild )
			{
				// 전투 축구 중인가?
				if( gObj[aIndex].lpGuild->WarType == 1 )
				{
					if( strcmp( gObj[aIndex].Name, gObj[aIndex].lpGuild->Names[0] ) == 0 )
					{					
						if( gObj[aIndex].lpGuild->BattleGroundIndex >= 0 )
						{
							//BattleSoccerGoalEnd(gObj[aIndex].lpGuild->BattleGroundIndex);
							//GCServerMsgStringSend("GuildMaster 요청으로 3초 후 경기가 자동으로 종료됩니다.", aIndex, 0);
						}
					}
				}
			}			
		}
		break;
	case GMCMD_GUILDWAREND :
		if( (lpObj->Authority&AUTHORITY_ADMIN) == AUTHORITY_ADMIN ) 
		{
			char *pId;
			pId = GetTokenString();
			if( pId != NULL ) 
			{
				GCManagerGuildWarEnd(pId);
			}
		}
		else
		{
			// 길드 마스터 일때만 게임을 중단할 수 있다.
			if( gObj[aIndex].lpGuild && gObj[aIndex].lpGuild->lpTargetGuildNode )
			{
				if( strcmp( gObj[aIndex].Name, gObj[aIndex].lpGuild->Names[0] ) == 0 )
				{
					if( gObj[aIndex].lpGuild->BattleGroundIndex >= 0 )
					{
						// 0.96.40 (0x0048704A): only in a soccer battle (WarType 1)
						if( gObj[aIndex].lpGuild->WarType == 1 )
						{
							gObjAddMsgSendDelay(&gObj[aIndex], MSG_BSSTOP, aIndex, 1000*10);

							char szTemp[100];

							wsprintf(szTemp, lMsg.Get(1153), gObj[aIndex].lpGuild->Names[0]);
							GCServerMsgStringSendGuild(gObj[aIndex].lpGuild, szTemp, 1);
							GCServerMsgStringSendGuild(gObj[aIndex].lpGuild->lpTargetGuildNode, szTemp, 1);
						}
					}
				}
			}			
		}
		break;
	// 0.96.40 (0x00485D40): 102 (COPYCHAR), 103 (ACCOUNTBLOCK) and 105 (ACCOUNTBLOCKFREE)
	// have no case in the binary's switch and fall to default
	//------------------------------------------------------------------------
	// 채팅 금지
	case GMCMD_CHATBAN :
		if( (lpObj->AuthorityCode&AUTHORITY_CODE_CHATBAN) != AUTHORITY_CODE_CHATBAN) return 0;
		pId = GetTokenString();
		if( pId == NULL ) return 0;	// 0.96.40 (0x00487125)
		{
		int aIndex = gObjGetIndex(pId);
		if( aIndex >= 0 )
		{
			gObj[aIndex].Penalty |= PENALTY_CHATBAN;
		}
		}
		break;	
	//------------------------------------------------------------------------
	// 채팅 금지 해지
	case GMCMD_CHATBANFREE :
		if( (lpObj->AuthorityCode&AUTHORITY_CODE_CHATBAN) != AUTHORITY_CODE_CHATBAN) return 0;
		pId = GetTokenString();
		if( pId == NULL ) return 0;	// 0.96.40 (0x004871A5)
		{
		int aIndex = gObjGetIndex(pId);
		if( aIndex >= 0 )
		{
			gObj[aIndex].Penalty &= (~PENALTY_CHATBAN);
		}
		}
		break;
	// Test server only: the 0.96.40 has no case 107 (falls into default).
#if (TESTSERVER == 1)
	case GMCMD_ITEMCREATE :
		//if( (lpObj->AuthorityCode&AUTHORITY_CODE_SETPOSITION) != AUTHORITY_CODE_SETPOSITION) return 0;
		{
		int type, index, level, skill, op1=0, op2=0, op3=0;
		type = GetTokenNumber();
		index = GetTokenNumber();
		level = GetTokenNumber();
		op1 = GetTokenNumber();
		op2 = GetTokenNumber();
		int op3temp = GetTokenNumber();
		if( op3temp == 4 )
		{
			op3 = 1;
		}
		else if( op3temp == 8 )
		{
			op3 = 2;
		}
		else if( op3temp == 12 )
		{
			op3 = 3;
		}
		// Test-server-only command (TESTSERVER 1; the binary does not have it). The index only went up to 15, from
		// the days of 16 items per group: orbs like 12/19 could not be made. An item that does not exist is not created.
		int itemtype = -1;
		if( (type >= 0 && type <= 15) &&
			(index>= 0 && index<= MAX_ITEM_INDEX-1) )
		{
			itemtype = ItemGetNumberMake( type, index);
		}
		if( itemtype >= 0 )
		{
			ItemSerialCreateSend(aIndex, gObj[aIndex].MapNumber, gObj[aIndex].X, gObj[aIndex].Y, itemtype, level, (BYTE)255, op1, op2, op3);
			//ItemSerialCreateSend(aIndex, gObj[aIndex].MapNumber, gObj[aIndex].X, gObj[aIndex].Y, itemtype, level, (BYTE)0, op1, op2, op3);
		}
		}
		break;
#endif

/*	case GMCMD_ITEMCREATE+1 :	// 축석 생성 /축
#if (TESTSERVER == 1)
		//if( (lpObj->AuthorityCode&AUTHORITY_CODE_SETPOSITION) != AUTHORITY_CODE_SETPOSITION) return 0;
		{
		int type, index, level, skill, op1=0, op2=0, op3=0;
		type = 24;
		index = 13;
		level = 0;
		op1 = 0;
		op2 = 0;
		op3 = 0;		
		int itemtype = ItemGetNumberMake( type, index);
		ItemSerialCreateSend(gObj[aIndex].MapNumber, gObj[aIndex].X, gObj[aIndex].Y, itemtype, level, (BYTE)255, op1, op2, op3);
		}
#endif
		
		break;
		*/
	//------------------------------------------------------------------------
	// 길드 전쟁
	case UMCMD_GUILDWAR :
		pId = GetTokenString();
		if( pId != NULL ) 
		{
			if( strlen(pId) >= 1 ) GCGuildWarRequestResult(pId, aIndex, 0);
		}
		break;
	//------------------------------------------------------------------------
	// 길드의 전투 축구
	case UMCMD_BATTLESOCCERWAR :
		if( (lpObj->Authority&AUTHORITY_ADMIN) == AUTHORITY_ADMIN ) 
		{
			char *pId2;

			pId = GetTokenString();
			if( pId != NULL ) 
			{
				pId2 = GetTokenString();
				if( pId2 != NULL )
				{
					if( strlen(pId) >= 1 && strlen(pId2) >= 1 ) 
					{
						GCManagerGuildWarSet(pId, pId2, 1);
					}
				}
			}
		}
		else
		{
			// 0.96.40 (0x004872C5): only with soccer enabled in the cfg
			if( gEnableBattleSoccer )
			{
				pId = GetTokenString();
				if( pId != NULL )
				{
					if( strlen(pId) >= 1 ) GCGuildWarRequestResult(pId, aIndex, 1);
				}
			}
		}
		break;
	//------------------------------------------------------------------------
	// 정액/종량 남은 시간 알아보기
	case UMCMD_BILLCHECK :
		gObjBillRequest(&gObj[aIndex]);
		break;	
	
	case UMCMD_TRADEOPTION :
		{
		int op = -1;	// SECURITY FIX (2026-12-02): was uninitialized (any other word used stack garbage)
		pId = GetTokenString();
		if( pId != NULL )
		{
			if( strcmp(pId, "on")==0) op = 1;
			else if( strcmp(pId, "off")==0) op = 0;
			if( op >= 0 && op <= 1 )
			{
				gObjSetTradeOption(aIndex, op);
			}
		}
		}
		break;
	//------------------------------------------------------------------------
	// 0.96.40 (0x004860D7): how many players of each class there are between the requested levels
	case GMCMD_USERSTAT :
		if( (lpObj->Authority&AUTHORITY_ADMIN) != AUTHORITY_ADMIN ) return 0;
		{
			int iMinLevel = 0;
			int iMaxLevel = 350;
			int iToken;

			iToken = GetTokenNumber();
			if( iToken > 0 ) iMinLevel = iToken;
			iToken = GetTokenNumber();
			if( iToken > 0 ) iMaxLevel = iToken;
			gObjSendUserStatistic(lpObj->m_Index, iMinLevel, iMaxLevel);
		}
		break;
	//------------------------------------------------------------------------
	// 0.96.40 (0x00486005): teleports the GM to the player
	case GMCMD_USERTRACKING :
		if( (lpObj->Authority&AUTHORITY_ADMIN) != AUTHORITY_ADMIN ) return 0;
		pId = GetTokenString();
		if( pId == NULL ) return 0;
		{
			LPOBJECTSTRUCT lpTargetObj = gObjFind(pId);
			if( lpTargetObj == NULL ) return 0;

			int map = lpTargetObj->MapNumber;
			int x   = lpTargetObj->X;
			int y   = lpTargetObj->Y;
			if( lpObj->m_Index >= 0 )
			{
				gObjTeleport(lpObj->m_Index, map, x, y);
			}
		}
		break;
	//------------------------------------------------------------------------
	// 0.96.40 (0x00485F06): toggles watching of the player. GCDamageSend copies to GMs the
	// hits they deal and take.
	case GMCMD_USERWATCHING :
		if( (lpObj->Authority&AUTHORITY_ADMIN) != AUTHORITY_ADMIN ) return 0;
		pId = GetTokenString();
		if( pId == NULL ) return 0;
		{
			LPOBJECTSTRUCT lpTargetObj = gObjFind(pId);
			if( lpTargetObj == NULL ) return 0;

			char szMsg[256];
			if( m_iWatchIndex == lpTargetObj->m_Index )
			{
				m_iWatchIndex = -1;
				wsprintf(szMsg, "\x25\x73\x20\x3A\x20\xB0\xA8\xBD\xC3\xC7\xD8\xC1\xA6", lpTargetObj->Name);	// "%s : 감시해제" (0x0050DEE4)
				GCServerMsgStringSend(szMsg, lpObj->m_Index, 1);
			}
			else
			{
				wsprintf(szMsg, "\x25\x73\x20\x3A\x20\xB0\xA8\xBD\xC3\xBD\xC3\xC0\xDB", lpTargetObj->Name);	// "%s : 감시시작" (0x0050DED4)
				GCServerMsgStringSend(szMsg, lpObj->m_Index, 1);
				m_iWatchIndex = lpTargetObj->m_Index;
			}
		}
		break;
	//------------------------------------------------------------------------
	// 0.96.40 (0x00485E1E): 15 fireworks [0xF3][0x40] around the GM, to him and to whoever sees him
	case GMCMD_FIRECRACK :
		if( (lpObj->Authority&AUTHORITY_ADMIN) != AUTHORITY_ADMIN ) return 0;
		{
			BYTE buf[7];
			int x = lpObj->X;
			int y = lpObj->Y;

			PHeadSubSetB(buf, 0xF3, 0x40, 7);
			buf[4] = 0;
			for( int n=0; n<15; n++ )
			{
				buf[5] = (BYTE)(x + (rand()%5)*2 - 4);
				buf[6] = (BYTE)(y + (rand()%5)*2 - 4);
				MsgSendV2(lpObj, buf, 7);
				::DataSend(lpObj->m_Index, buf, 7);
			}
		}
		break;
	}
	return 0;
}


