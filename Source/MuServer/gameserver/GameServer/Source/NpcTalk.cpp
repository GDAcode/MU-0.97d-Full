#include "StdAfx.h"
#include "..\\Include\\Public.h"
#include "..\\Include\\ProDef.h"
#include "..\\Include\\Readscript.h"
#include "user.h"
#include "Protocol.h"
#include "NPCTalk.h"
#include "Gamemain.h"
#include "BloodCastle.h"
#include "gObjMonster.h"
#include "QuestInfo.h"
#include "DSProtocol.h"

BOOL NpcGuildMasterTalk(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcFasi(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcBattleAnnouncer(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcAngelKing(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcAngelMessanger(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcServerDivision(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcChaosGoblelin(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcNoriaRara(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcNoriJangIn(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcDeviasMadam(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcDeviasWizard(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcDeviasWeapon(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcDeviasGuard(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcDeviasWareHousemen(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcRolensiaGuard(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcRoadMerchant(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcRorensiaSmith(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcPosionGirl(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcRolensiaMadam(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);
BOOL NpcEventChipNPC(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);

//#define MAX_TALKTABLE	10
//CTalkTableClass	CTalkTable[MAX_TALKTABLE];

// RETURN 
// 0 : 통과
// 1 : 말만 출력
int NpcTalk(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	int npcnum = lpNpc->Class;
	if( npcnum < 0 ) return 0;

	if( NpcQuestCheck(lpNpc, lpObj) ) return 1;	// 0.96.40 (0x00487A7C): NPC de quest (T49)

	switch( npcnum )
	{
	case NPC_FASI : //	마법사 파시
		if( NpcFasi(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case NPC_GUILDMASTER :
		if( NpcGuildMasterTalk(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case NPC_BATTLEANNOUNCER :
		if( NpcBattleAnnouncer(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 237 :	// 0.96.40 (0x00487B6C): NPC do Devil Square (T46)
		if( NpcRusipher(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 236 :	// 0.96.40 (0x00487C68): NPC do EventChip (T51)
		if( NpcEventChipNPC(lpNpc, lpObj) == TRUE ) return 1;
		break;
	// 0.96.40 (NpcTalk, 0x00487A50): the NPCs below only send the message box of the running event
	// (S5.4 names).
	case 238 :
		if( NpcChaosGoblelin(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 234 :
		if( NpcServerDivision(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 240 :	// 0.96.40 (0x004885F0): vault keeper
		if( NpcDeviasWareHousemen(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 242 :
		if( NpcNoriaRara(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 243 :
		if( NpcNoriJangIn(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 244 :
		if( NpcDeviasMadam(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 245 :
		if( NpcDeviasWizard(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 246 :
		if( NpcDeviasWeapon(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 247 :
		if( NpcDeviasGuard(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 249 :
		if( NpcRolensiaGuard(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 250 :
		if( NpcRoadMerchant(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 251 :
		if( NpcRorensiaSmith(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 253 :
		if( NpcPosionGirl(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 255 :
		if( NpcRolensiaMadam(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case NPC_ANGELKING :	// 0.96.40: Arcanjo do Blood Castle (T47)
		if( NpcAngelKing(lpNpc, lpObj) == TRUE ) return 1;
		break;
	case 233 :				// 0.96.40: mensageiro do Arcanjo, a entrada do Blood Castle (T47)
		if( NpcAngelMessanger(lpNpc, lpObj) == TRUE ) return 1;
		break;
	}
	return 0;
}

// 0.96.40 (0x00488860): quest NPC (T49). TRUE if g_QuestInfo opened the quest window.
BOOL NpcQuestCheck(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( g_QuestInfo.NpcTalk(lpNpc, lpObj) )
	{
		return TRUE;
	}
	return FALSE;
}

// 0.96.40 (0x00488750; NpcEventChipNPC in S5.4, T51): EventChip NPC (236). Asks the Event Server
// for the account's Stones (0x05) and keeps the NPC in pEventObj so it speaks the reply
// (EGRecvStoneInfo). No test or write of m_IfState and no map test.
BOOL NpcEventChipNPC(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	PMSG_REQ_VIEW_EC_MN	pMsg;

	PHeadSetB((LPBYTE)&pMsg, 0x05, sizeof(pMsg));
	pMsg.iINDEX = lpObj->m_Index;
	strcpy(pMsg.szUID, lpObj->AccountID);

	pEventObj = lpNpc;

	DataSendEventChip((char*)&pMsg, sizeof(pMsg));
	return TRUE;
}

// 0.96.40 (0x004888A0): server division NPC (234). Whoever has a guild gets box 6 and it
// ends there; whoever does not enters window 11.
// 0.96.40 (0x00488300): the Chaos Box goblin (238) talks about the Devil Square invitation depending on whether
// there are an eye and a key in the inventory
BOOL NpcChaosGoblelin(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( gUserFindDevilSquareKeyEyes(lpObj->m_Index) == FALSE )
	{
		if( gLanguage != 0 )
		{
			if( gDevilSquareEvent )
				GCServerCmd(lpObj->m_Index, 1, 9, 0);
		}
	}
	else
	{
		if( gDevilSquareEvent )
			GCServerCmd(lpObj->m_Index, 1, 10, 0);
	}
	return FALSE;
}

BOOL NpcServerDivision(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( !gEnableServerDivision )
		return TRUE;

	if( lpObj->lpGuild )
	{
		GCServerCmd(lpObj->m_Index, 6, 0, 0);
		return TRUE;
	}

	lpObj->m_IfState.type  = 11;
	lpObj->m_IfState.state = 0;
	lpObj->m_IfState.use   = 1;
	return FALSE;
}

// 0.96.40 (0x00488610): 242
BOOL NpcNoriaRara(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( gLanguage != 0 )
	{
		if( gDevilSquareEvent )
			GCServerCmd(lpObj->m_Index, 1, 11, 0);
	}
	else
	{
		if( gEnableEventNPCTalk )
			GCServerCmd(lpObj->m_Index, 4, 2, 0);
		if( g_bBloodCastle )
			GCServerCmd(lpObj->m_Index, 1, 30, 0);
	}
	return FALSE;
}

// 0.96.40 (0x00488820): 243
BOOL NpcNoriJangIn(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( g_bBloodCastle )
		GCServerCmd(lpObj->m_Index, 1, 31, 0);
	return FALSE;
}

// 0.96.40 (0x004886B0): 244
BOOL NpcDeviasMadam(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( gLanguage != 0 )
	{
		if( gDevilSquareEvent )
			GCServerCmd(lpObj->m_Index, 1, 12, 0);
	}
	else
	{
		if( gEnableEventNPCTalk )
			GCServerCmd(lpObj->m_Index, 4, 1, 0);
		if( g_bBloodCastle )
			GCServerCmd(lpObj->m_Index, 1, 33, 0);
	}
	return FALSE;
}

// 0.96.40 (0x004884D0): 245
BOOL NpcDeviasWizard(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( gLanguage != 0 )
	{
		if( gDevilSquareEvent )
			GCServerCmd(lpObj->m_Index, 1, 8, 0);
	}
	if( g_bBloodCastle )
		GCServerCmd(lpObj->m_Index, 1, 32, 0);
	return FALSE;
}

// 0.96.40 (0x00488FC0): 246
BOOL NpcDeviasWeapon(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( g_bBloodCastle )
		GCServerCmd(lpObj->m_Index, 1, 34, 0);
	return FALSE;
}

// 0.96.40 (0x00488540): 247. Returns TRUE: with the guard the conversation ends here.
BOOL NpcDeviasGuard(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( gLanguage != 0 )
	{
		if( gDevilSquareEvent )
			GCServerCmd(lpObj->m_Index, 1, 4, 0);
	}
	if( g_bBloodCastle )
		GCServerCmd(lpObj->m_Index, 1, 25, 0);
	return TRUE;
}

// 0.96.40 (0x004885F0): 240 (vault guard). Does nothing and returns FALSE.
BOOL NpcDeviasWareHousemen(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	return FALSE;
}

// 0.96.40 (0x00488250): 249. Returns TRUE.
BOOL NpcRolensiaGuard(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( gLanguage != 0 )
	{
		if( gDevilSquareEvent )
			GCServerCmd(lpObj->m_Index, 1, (rand()%2), 0);
	}
	else
	{
		if( gEnableEventNPCTalk )
			GCServerCmd(lpObj->m_Index, 4, 0, 0);
		if( g_bBloodCastle )
			GCServerCmd(lpObj->m_Index, 1, 25, 0);
	}
	return TRUE;
}

// 0.96.40 (0x00488960): 250
BOOL NpcRoadMerchant(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( g_bBloodCastle )
		GCServerCmd(lpObj->m_Index, 1, 28, 0);
	return FALSE;
}

// 0.96.40 (0x004887C0): 251
BOOL NpcRorensiaSmith(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( g_bBloodCastle )
		GCServerCmd(lpObj->m_Index, 1, 27, 0);
	else
		GCServerCmd(lpObj->m_Index, 5, 0, 0);
	return FALSE;
}

// 0.96.40 (0x00488460): 253
BOOL NpcPosionGirl(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( gLanguage != 0 )
	{
		if( gDevilSquareEvent )
			GCServerCmd(lpObj->m_Index, 1, 5, 0);
	}
	if( g_bBloodCastle )
		GCServerCmd(lpObj->m_Index, 1, 29, 0);
	return FALSE;
}

// 0.96.40 (0x00488F80): 255
BOOL NpcRolensiaMadam(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( g_bBloodCastle )
		GCServerCmd(lpObj->m_Index, 1, 35, 0);
	return FALSE;
}

// 0.96.40 (0x004889A0): the Archangel receives the quest weapon. Whoever delivers it while the game is running
// becomes the bridge winner, the reward is given at once and the bridge moves to game end. Client message
// boxes: 24 nothing to do, 46 already rewarded, 23 quest completed. Always returns 0.
// In the statue log the binary uses the account of whoever broke the gate.
BOOL NpcAngelKing(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	int iITEM_LEVEL = 0;

	if( !CHECK_LIMIT(lpObj->m_cBloodCastleIndex, MAX_BLOODCASTLE_BRIDGE_COUNT) )
	{
		GCServerCmd(lpObj->m_Index, 1, 24, 0);
		return FALSE;
	}

	int iIndex = lpObj->m_cBloodCastleIndex;
	BLOODCASTLE_BRIDGE * lpBridge = &g_BloodCastle.m_BridgeData[iIndex];

	if( lpBridge->m_bBC_REWARDED )
	{
		GCServerCmd(lpObj->m_Index, 1, 46, 0);
		return FALSE;
	}

	if( (g_BloodCastle.GetCurrentState(iIndex) != BLOODCASTLE_STATE_PLAYING) || !g_BloodCastle.CheckPlayStart(iIndex) )
	{
		GCServerCmd(lpObj->m_Index, 1, 24, 0);
		return FALSE;
	}

	iITEM_LEVEL = g_BloodCastle.CheckQuestItem(lpObj->m_Index);
	if( CHECK_LIMIT(g_BloodCastle.CheckQuestItem(lpObj->m_Index), 3) )
	{
		if( lpNpc->m_cBloodCastleIndex != lpObj->m_cBloodCastleIndex )
		{
			GCServerCmd(lpObj->m_Index, 1, 24, 0);
			return FALSE;
		}

		if( !g_BloodCastle.CheckUserBridgeMember(iIndex, lpObj->m_Index) )
		{
			GCServerCmd(lpObj->m_Index, 1, 24, 0);
			return FALSE;
		}

		g_BloodCastle.SetUserState(lpObj->m_Index, BC_USER_WINNER);
		GCServerCmd(lpObj->m_Index, 1, 23, 0);

		lpBridge->m_iExtraEXP_Win_Quest_Party = lpObj->PartyNumber;
		lpBridge->m_iExtraEXP_Win_Quest_Index = lpObj->m_Index;
		memcpy(lpBridge->m_szWin_Quest_CharName, lpObj->Name, MAX_IDSTRING);
		memcpy(lpBridge->m_szWin_Quest_AccountID, lpObj->AccountID, MAX_IDSTRING);
		lpBridge->m_szWin_Quest_CharName[MAX_IDSTRING] = '\0';
		lpBridge->m_szWin_Quest_AccountID[MAX_IDSTRING] = '\0';

		LogAddTD("[Blood Castle] (%d) Blood Castle Quest Succeed Result -> Destroy Castle Door [%s][%s]",
			iIndex+1, lpBridge->m_szKill_Door_AccountID, lpBridge->m_szKill_Door_CharName);
		LogAddTD("[Blood Castle] (%d) Blood Castle Quest Succeed Result -> Destroy Saint Status [%s][%s]",
			iIndex+1, lpBridge->m_szKill_Door_AccountID, lpBridge->m_szKill_Status_CharName);
		LogAddTD("[Blood Castle] (%d) Blood Castle Quest Succeed Result -> Win Quest [%s][%s]",
			iIndex+1, lpBridge->m_szWin_Quest_AccountID, lpBridge->m_szWin_Quest_CharName);

		g_BloodCastle.GiveReward_Win(lpObj->m_Index, iIndex);
		g_BloodCastle.SetState(iIndex, BLOODCASTLE_STATE_PLAYEND);
		g_BloodCastle.SearchUserDeleteQuestItem(lpObj->m_Index);

		LogAddTD("[Blood Castle] (%d) (Account:%s, Name:%s) Succeed Blood Castle Quest",
			lpNpc->MapNumber-10, lpObj->AccountID, lpObj->Name);
	}
	else
	{
		GCServerCmd(lpObj->m_Index, 1, 24, 0);
	}

	return FALSE;
}

// 0.96.40 (0x00488E90): the messenger opens the entry window (0x30, result 6) for whoever has the
// cloak (13,18) and it is entry time for that level's bridge. Message boxes: 21 without cloak,
// 20 off time. Short version: no PK and no character level check. Always returns 0.
BOOL NpcAngelMessanger(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	int iIndex = lpObj->m_Index;

	int iITEM_LEVEL = g_BloodCastle.CheckEnterItem(lpObj->m_Index);
	if( iITEM_LEVEL == 0 )
	{
		GCServerCmd(iIndex, 1, 21, 0);
		return FALSE;
	}

	if( (g_BloodCastle.GetCurrentState(iITEM_LEVEL-1) == BLOODCASTLE_STATE_CLOSED) && g_BloodCastle.CheckCanEnter(iITEM_LEVEL-1) )
	{
		PMSG_TALKRESULT		pMsg;

		pMsg.h.c			= PMHCE_BYTE;
		pMsg.h.headcode		= 0x30;
		pMsg.h.size			= sizeof( pMsg );
		pMsg.result			= 0x06;
		DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);

		lpObj->m_IfState.use    = 1;
		lpObj->m_IfState.type   = 12;
	}
	else
	{
		GCServerCmd(iIndex, 1, 20, 0);
	}

	return FALSE;
}

BOOL NpcBattleAnnouncer(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	return 0;
}

BOOL NpcFasi(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	// 0.96.40 (0x00487F00): Devil Square and Blood Castle message boxes before the PK test
	if( gLanguage != 0 && gDevilSquareEvent != 0 )
		GCServerCmd(lpObj->m_Index, 1, 6, 0);
	if( g_bBloodCastle != 0 )
		GCServerCmd(lpObj->m_Index, 1, 0x1A, 0);

	if( lpObj->m_PK_Level > PK_LEVEL_DEFAULT+1 )
	{
		int hour=0, min=0;
		char szTalk[100];
		if( lpNpc->TargetNumber != lpObj->m_Index )
		{
			if( gObjGetPkTime(lpObj, hour, min) == TRUE )
			{
				wsprintf(szTalk, lMsg.Get(1103), hour, min);
				ChatTargetSend(lpNpc, szTalk, lpObj->m_Index);
				lpNpc->TargetNumber = lpObj->m_Index;			
				return TRUE;
			}
		}
		else
		{
			int talk = (rand()%3);
			switch( talk )
			{
			case 0 : ChatTargetSend(lpNpc, lMsg.Get(1122), lpObj->m_Index);	// "살인자에겐 아무것도 팔 수 없네!!"
				break;
			case 1 : ChatTargetSend(lpNpc, lMsg.Get(1123), lpObj->m_Index);	// 나에게 더이상 볼일이 있는가?
				break;
			case 2 : ChatTargetSend(lpNpc, lMsg.Get(1124), lpObj->m_Index);	// 다른데 가서 알아보게
				break;
			}			
			lpNpc->TargetNumber = 0;
			return TRUE;
		}
	}
	return FALSE;
}


BOOL NpcGuildMasterTalk(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( gGuildCreate == 0 )
	{
		// 0.96.40 (0x00488120): string fixa em CP949 (0x0050DEF4) no lugar do lMsg.Get(1119):
		// "서버 분할 기간에는 길드를 생성할수가 없습니다"
		ChatTargetSend(lpNpc, "\xBC\xAD\xB9\xF6\xBA\xD0\xC7\xD2\x20\xB1\xE2\xB0\xA3\xBF\xA1\xB4\xC2\x20\xB1\xE6\xB5\xE5\xB8\xA6\x20\xBB\xFD\xBC\xBA\xC7\xD2\xBC\xF6\xB0\xA1\x20\xBE\xF8\xBD\xC0\xB4\xCF\xB4\xD9", lpObj->m_Index);
		return TRUE;
	}
	/*if( lpObj->Level < 100 )
	{
		int t=rand()%3;
		switch( t )
		{
		case 0 : ChatTargetSend(lpNpc, "당신이 길드마스터가 되겠다고? 설마~", lpObj->m_Index);	break;
		case 1 : ChatTargetSend(lpNpc, "길드마스터가 되려면 아직 멀었네..", lpObj->m_Index);	break;
		case 2 : ChatTargetSend(lpNpc, "길드마스터가 되려면 레벨이 100은 되어야 한다네..", lpObj->m_Index);	break;
		}
	}
	else*/
	{
		//ChatTargetSend(lpNpc, "111", lpObj->m_Index);
		//ChatTargetSend(lpNpc, "아이템이 모두 +7레벨은 되어야 하네.", lpObj->m_Index);
		if( lpObj->GuildNumber > 0 )
		{
			ChatTargetSend(lpNpc, lMsg.Get(1140), lpObj->m_Index);	// "당신은 이미 길드에 속해 있지 않습니까?"
			return TRUE;
		}
		int nRet = gObjGuildMasterCapacityTest(lpObj);
		if( nRet == 0 ) 
		{
			ChatTargetSend(lpNpc, lMsg.Get(1141), lpObj->m_Index); // 레벨이 100 이상은 되어야 합니다
		}
		else if( nRet == 2 ) 
		{
			ChatTargetSend(lpNpc, lMsg.Get(1142), lpObj->m_Index);	// 착용한 아이템이 모두 +7레벨은 되어야 합니다
		}
		else 
		{
			GCGuildMasterQuestionSend(lpObj->m_Index);			
		}
	}
	return TRUE;
}
/*
// 대화 테이블을 관리한다.
class CTalkTableManager
{

public :
	CTalkTableManager();
}

CTalkTableManager::CTalkTableManager()
{
	Load();
}

CTalkTableManager::Load()
{
	CTalkTable[0].Load("..\\data\\talk\\gyungbi.txt");
}

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------
BOOL CTalkTableClass::Load(char *filename)
{
	if((SMDFile=fopen(filename,"r")) == NULL)	
	{
		MsgBox("데이터 파일 읽기에러 %s", filename);
		return ;
	}
	SMDToken Token;
	
	int n=0;

	while( true )
	{
		Token = (*GetToken)();
		if(Token == END) break;
		
		strcpy(Talk[n], TokenString);
		Token = (*GetToken)(); Delay[n] = (int)TokenNumber;
		
		n++;
		if( n > MAX_TALKCHAT-1 ) 
		{
			MsgBox("경고 : 대화 테이블 개수가 최대 값을 넘었다. (%s) %s %d", filename, __FILE__, __LINE__);
			fclose(SMDFile);
			return;
		}
	}
	fclose(SMDFile);
}
//----------------------------------------------------------------------------
//----------------------------------------------------------------------------
*/