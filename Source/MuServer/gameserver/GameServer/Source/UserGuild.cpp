//----------------------------------------------------------------------------
// GAME SERVER - USERGUILD.CPP
// Split from user.cpp in T04: guild war on the object (T45). Functions moved unchanged.
//----------------------------------------------------------------------------
#include "StdAfx.h"
#include <winsock2.h>
#include <windef.h>
#include <crtdbg.h> 
#include "..\\Include\\Public.h"
#include "..\\Include\\ProDef.h"
#include "..\\Include\\SproDef.h"
#include "..\\Include\\GMProtocol.h"
#include "..\\Common\\Winutil.h"
#include "..\\Common\\zzzItem.h"
#include "..\\Common\\Classdef.h"
#include "..\\Include\\ReadScript.h"
#include "Gameserver.h"
#include "SProtocol.h"
#include "Protocol.h"
#include "GameMain.h"
#include "zzzmathlib.h"
#include "MonsterSetBase.h"
#include "wsGameServer.h"
#include "MonsterAttr.h"
#include "gObjMonster.h"
#include "MagicInf.h"
#include "DSProtocol.h"
#include "User.h"
#include "MagicDamage.h"
#include "Gate.h"
#include "PartyClass.h"
#include "AcceptIp.h"
#include "IpCache.h"
#include "ViewportGuild.h"
#include "DragonEvent.h"
#include "GMMng.h"
#include "BattleGround.h"
#include "BattleSoccer.h"
#include "ChaosBox.h"
#include "NSerialCheck.h"


extern CwsGameServer	wsGServer;

extern CMonsterAttr		gMAttr;
extern CMonsterSetBase	gMSetBase;
extern classdef			DCInfo;
extern PartyClass		gParty;
extern int				gCurPaintPlayer;
extern CGuildClass		Guild;
extern CDragonEvent*	DragonEvent;
extern CBattleSoccer*	gBSGround[];
extern NSerialCheck	gNSerialCheck[];


//////////////////////////////////////////////////////////////////////////////



//////////////////////////////////////////////////////////////////////////////
int  ViewportAdd(int aIndex, int aAddIndex, int aType);
int  ViewportAdd2(int aIndex, int aAddIndex, int aType);
void ObjectMapJoinPositionSend(short aIndex);
BYTE gObjInventoryRectCheck(int aIndex, int sx, int sy, int iw, int ih);
BYTE gObjInventory2RectCheck(int aIndex, int sx, int sy, int iw, int ih);
void gObjRefillProcess(int aIndex, LPOBJECTSTRUCT lpObj);
BYTE gObjInventoryInsertItem(LPOBJECTSTRUCT lpObj, int type, int index, int level);
void gObjNextExpCal(LPOBJECTSTRUCT lpObj);
void gObjGiveItemSearch(LPOBJECTSTRUCT lpObj, int maxlevel);
void gObjMonsterItemLoadScript(LPOBJECTSTRUCT lpObj, char *script_file);
BYTE gObjMonsterInventoryInsertItem(LPOBJECTSTRUCT lpObj, int type, int index, int level, int op1=0, int op2=0, int op3=0);
void gObjSkillUseProc(LPOBJECTSTRUCT lpObj);
void gObjStateProc(LPOBJECTSTRUCT lpObj, int aMsgCode, int aIndex);
void gObjLifeCheck(LPOBJECTSTRUCT lpTargetObj, LPOBJECTSTRUCT lpObj, int AttackDamage, int DamageSendType, int MSBFlag);
void gObjSkillBeAttackProc(LPOBJECTSTRUCT lpObj);
void gObjViewportClose(LPOBJECTSTRUCT lpObj);
int  gObjMagicAdd(LPOBJECTSTRUCT lpObj, BYTE aSkill, BYTE Level);
int  gObjMagicDel(LPOBJECTSTRUCT lpObj, BYTE aSkill, BYTE Level);
void gObjManaPotionFill(LPOBJECTSTRUCT lpObj);
void gObjRestPotionFill(LPOBJECTSTRUCT lpObj);
BOOL TradeItemInventoryPutTest(int aIndex);
void gObjInventory2ItemBoxSet(int aIndex, int itempos, int xl, int yl, BYTE set_byte);
void gObjSetInventory1Pointer(LPOBJECTSTRUCT lpObj);
BOOL gObjUniriaSprite(LPOBJECTSTRUCT lpObj);
void gObjMonsterDieLifePlus(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTartObj);
void gObjTimeCheckSelfDefense(LPOBJECTSTRUCT lpObj);
BYTE gObjInventoryInsertItemPos(int aIndex, CItem item, int pos, int RequestCheck);
void gObjTradeSave(LPOBJECTSTRUCT	lpObj, int index);
void gObjSkillHealing(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int skill_level);
void gObjSkillDefense(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int skill_level);
void gObjSkillAttack(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int skill_level);
int  gObjWeaponMagicAdd(LPOBJECTSTRUCT lpObj, BYTE aSkill, BYTE Level);
int  gObjMonsterMagicAdd(LPOBJECTSTRUCT lpObj, BYTE aSkill, BYTE Level);
void gObjAuthorityCodeSet(LPOBJECTSTRUCT lpObj);
BOOL gObjTargetGuildWarCheck(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj);
BOOL gObjGuildWarCheck(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj);
BOOL gObjGuildWarMasterClose(LPOBJECTSTRUCT lpObj);
BOOL gObjGuildWarItemGive(LPGUILD_INFO lpWinGuild, LPGUILD_INFO lpLoseGuild);
BOOL gObjInventorySearchSerialNumber(LPOBJECTSTRUCT lpObj, DWORD serial);
void gObjViewportListProtocolCreate(LPOBJECTSTRUCT lpObj);

BYTE gObjWarehouseInsertItemPos(int aIndex, CItem item, int pos, int source);
BYTE gObjWarehouseDeleteItem(int aIndex, int itempos);

void gObjChaosItemSet(int aIndex, int itempos, BYTE set_byte);
BYTE gObjChaosBoxDeleteItem(int aIndex, int itempos);

void gObjChangeDurProc(LPOBJECTSTRUCT lpObj);
void gObjMonsterCallKill(int aIndex);
int gCheckBattleGround(LPOBJECTSTRUCT lpObj);
void gObjWingDurProc(LPOBJECTSTRUCT lpObj);

// 8방향 각각 x,y 



// 내가 때린 사용자가 전쟁중인 길드인가? 체크
// RETURN ------------------------------------
// 0 : 아무 상관 없다.
// 1 : 내가 때린 사용자가 나와 전쟁중인 길드이다.
BOOL gObjTargetGuildWarCheck(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj)	// 0x0047ADB0
{
	if( lpObj->Type       != OBJTYPE_CHARACTER )					return FALSE;
	if( lpTargetObj->Type != OBJTYPE_CHARACTER )					return FALSE;
	if( lpObj->GuildNumber < 1 || lpTargetObj->GuildNumber < 1 )	return FALSE;
	
	if( lpObj->lpGuild->WarState != 1 || lpTargetObj->lpGuild->WarState != 1 )		return FALSE;
	if( strcmp(lpObj->lpGuild->TargetGuildName, lpTargetObj->lpGuild->Name) != 0 )	return FALSE;

	return TRUE;
}


// 게임이 종료되었다고 두번째 길드에게 알린다.
// Result1 : lpObj에게 보내는 결과..
// Result2 : 적 길드에게 보내는 결과..
void gObjGuildWarEndSend(LPOBJECTSTRUCT lpObj, BYTE Result1, BYTE Result2)	// 0x0047AE90
{
	if( lpObj == NULL ) 
	{
		LogAdd("error-L3 : %s %d", __FILE__, __LINE__);
		return;
	}

	if( lpObj->lpGuild == NULL ) 
	{
		LogAdd("error-L3 : %s %d", __FILE__, __LINE__);
		return;
	}

	if( lpObj->lpGuild->WarState != 1 )
	{
		LogAdd("error-L3 : %s %d", __FILE__, __LINE__);
		return;
	}
		
	// 승리 길드를 첫번째 인자로..
	if( Result1 == 0x01 )
	{		
		gObjGuildWarItemGive(lpObj->lpGuild, lpObj->lpGuild->lpTargetGuildNode);
	}
	else if( Result1 == 0x03 )
	{
		gObjGuildWarItemGive(lpObj->lpGuild->lpTargetGuildNode, lpObj->lpGuild);
	}
	else if( Result1 == 0x01 )
	{		
		gObjGuildWarItemGive(lpObj->lpGuild->lpTargetGuildNode, lpObj->lpGuild);
	}

	for( int n=0; n<MAX_GUILD; n++)
	{
		if( lpObj->lpGuild->Use[n] )
		{
			if( lpObj->lpGuild->Index[n] >=0 )
			{
				// 0.96.40 (0x0047B025): removes the member from the battlefield.
				gObj[lpObj->lpGuild->Index[n]].IsInBattleGround = 0;
				GCGuildWarEnd(lpObj->lpGuild->Index[n], Result1, lpObj->lpGuild->lpTargetGuildNode->Name);
				// 0.96.40 (0x0047AE90): without the war-end notice log.
			}
		}
	}
	for(int n=0; n<MAX_GUILD; n++)
	{
		if( lpObj->lpGuild->lpTargetGuildNode->Use[n] )
		{
			if( lpObj->lpGuild->lpTargetGuildNode->Index[n] >=0 )
			{
				// 0.96.40 (0x0047B0DE): removes the member from the battlefield.
				gObj[lpObj->lpGuild->lpTargetGuildNode->Index[n]].IsInBattleGround = 0;
				GCGuildWarEnd(lpObj->lpGuild->lpTargetGuildNode->Index[n], Result2, lpObj->lpGuild->Name);
				// 0.96.40 (0x0047AE90): without the war-end notice log.
			}
		}
	}	
	
}


void gObjGuildWarEndSend(LPGUILD_INFO lpGuild1, LPGUILD_INFO lpGuild2, BYTE Result1, BYTE Result2)	// 0x0047B1D0
{
	if( lpGuild1 == NULL || lpGuild2 == NULL ) return;

	if( lpGuild1->WarState != 1 || lpGuild2->WarState != 1 )
	{
		return;
	}
			
	for( int n=0; n<MAX_GUILD; n++)
	{
		if( lpGuild1->Use[n] )
		{
			if( lpGuild1->Index[n] >=0 )
			{
				// 0.96.40 (0x0047B25F): removes the member from the battlefield.
				gObj[lpGuild1->Index[n]].IsInBattleGround = 0;
				GCGuildWarEnd(lpGuild1->Index[n], Result1, lpGuild2->Name);
			}
		}
	}
	for(int n=0; n<MAX_GUILD; n++)
	{
		if( lpGuild2->Use[n] )
		{
			if( lpGuild2->Index[n] >=0 )
			{
				// 0.96.40 (0x0047B2DA): removes the member from the battlefield.
				gObj[lpGuild2->Index[n]].IsInBattleGround = 0;
				GCGuildWarEnd(lpGuild2->Index[n], Result2, lpGuild1->Name);
			}
		}
	}
}

void gObjGuildWarEnd(LPGUILD_INFO lpGuild, LPGUILD_INFO lpTargetGuild)	// 0x0047B360
{
	if( lpGuild == NULL || lpTargetGuild == NULL )
	{
		// 0.96.40 (0x0047B360): no log.
		return;
	}

	lpGuild->WarDeclareState = 0;
	lpGuild->WarState		 = 0;

	// 0.96.40 (0x0047B360): no log.

	if( lpTargetGuild != NULL )
	{
		lpTargetGuild->WarDeclareState	= 0;
		lpTargetGuild->WarState			= 0;
		// 0.96.40 (0x0047B360): no log.
		LPGUILD_INFO	lpTguild;
		
		lpTguild = lpGuild->lpTargetGuildNode;
		lpGuild->lpTargetGuildNode = NULL;
		lpTguild->lpTargetGuildNode = NULL;
	}
	else 
	{
		lpGuild->lpTargetGuildNode = NULL;
	}
}

int gObjGuildWarProc(LPGUILD_INFO lpGuild1, LPGUILD_INFO lpGuild2, int score)	// 0x0047B410
{
	if( lpGuild1 == NULL || lpGuild2 == NULL ) return 0;

	int totalscore=1;
	int n;
	int maxscore=20;
	
	lpGuild1->PlayScore += score;

	char szTemp[256];
	wsprintf(szTemp, "%s ( %d ) VS %s ( %d )",lpGuild1->Name, lpGuild1->PlayScore, lpGuild2->Name, lpGuild2->PlayScore);
	// 0.96.40 (0x0047B494): LogAddTD no lugar do LogAdd.
	LogAddTD(szTemp);
//	cManager.ManagerSendData(szTemp, 1);

	if( lpGuild1->WarType == BTT_SOCCER )
	{
		SetBattleTeamScore(lpGuild1->BattleGroundIndex, lpGuild1->BattleTeamCode, lpGuild1->PlayScore);
		maxscore = 100;
		//maxscore = 4;
	}
	else 
	{
		maxscore = 20;
		//maxscore = 4;
	}

	cManager.BattleInfoSend(GetBattleTeamName(0, 0), GetBattleTeamScore(0, 0), GetBattleTeamName(0, 1), GetBattleTeamScore(0, 1));

	if( lpGuild1->PlayScore >= maxscore  ) // 게임 종료
	{
		if( lpGuild1->PlayScore > maxscore &&		// 20:0 이면..
			lpGuild2->PlayScore == 0 )
		{
			totalscore = 3;
		}
		else if( lpGuild1->PlayScore > maxscore &&	// 20대 10 이하면 
			lpGuild2->PlayScore <= 10 )
		{
			totalscore = 2;
		}		
		lpGuild1->TotalScore += totalscore;

		DGGuildScoreUpdate(lpGuild1->Name, lpGuild1->TotalScore);
		DGGuildScoreUpdate(lpGuild2->Name, lpGuild2->TotalScore);
		return 1;
	}
	else
	{
		for(int n=0; n<MAX_GUILD; n++)
		{
			if( lpGuild1->Use[n] )
			{
				if( lpGuild1->Index[n] >=0 )
				{
					GCGuildWarScore(lpGuild1->Index[n]);
				}
			}
		}
		for(int n=0; n<MAX_GUILD; n++)
		{
			if( lpGuild2->Use[n] )
			{
				if( lpGuild2->Index[n] >=0 )
				{
					GCGuildWarScore(lpGuild2->Index[n]);
				}
			}
		}
	}
	return 0;
}


// 내가 죽인 사용자가 전쟁중인 길드인가? 체크
BOOL gObjGuildWarCheck(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj)	// 0x0047B730
{
	int score=1;
	LPGUILD_INFO lpGuild;
	LPGUILD_INFO lpTargetGuild;


	if( gObjTargetGuildWarCheck(lpObj, lpTargetObj) == FALSE ) return FALSE;

	if( strcmp(lpTargetObj->Name, lpTargetObj->lpGuild->Names[0]) == 0 )
	{
		score = 2;
	}
	lpGuild = lpObj->lpGuild;
	lpTargetGuild = lpTargetObj->lpGuild;
	
	
	if( gObjGuildWarProc(lpGuild, lpTargetGuild, score) == 1 )
	{
		// 경기가 종료 됬다면..
		if( lpGuild->WarType == BTT_SOCCER )
		{
			gObjGuildWarEndSend(lpGuild, lpTargetGuild, 0x01, 0x00);
			gBattleGroundEnable(lpGuild->BattleGroundIndex, 0);
			gObjGuildWarEnd(lpGuild, lpTargetGuild);
			cManager.BattleInfoSend(GetBattleTeamName(0, 0), 255, GetBattleTeamName(0, 1), 255);
		}
		else
		{
			gObjGuildWarEndSend(lpObj, 0x01, 0x00);
			gObjAddMsgSendDelay(lpObj, MSG_GUILDWAREND, lpObj->m_Index, 1000*50);
		}
	}
	return TRUE;
}



// 길드전 중인데.. 마스터가 종료했다면 전쟁을 중단 시킨다.
BOOL gObjGuildWarMasterClose(LPOBJECTSTRUCT lpObj)	// 0x0047B8C0
{
	if( lpObj->GuildNumber < 1 ) return FALSE;
	
	// 길마이면..
	if( strcmp(lpObj->lpGuild->Names[0], lpObj->Name) != 0 ) return FALSE;
	
	// 종료한 마스터의 길드..
	gObjGuildWarEndSend(lpObj, 0x03, 0x2);
	if( lpObj->lpGuild->WarType == BTT_SOCCER )
	{
		gBattleGroundEnable(lpObj->lpGuild->BattleGroundIndex, 0);
		cManager.BattleInfoSend(GetBattleTeamName(0, 0), 255, GetBattleTeamName(0, 1), 255);
	}
	gObjGuildWarEnd(lpObj->lpGuild, lpObj->lpGuild->lpTargetGuildNode);
	return TRUE;
}

// 길드전이 끝나고  진 길드의 사용자중 한명의 아이템을 뺏어서 이긴사용자 한테 준다.
BOOL gObjGuildWarItemGive(LPGUILD_INFO lpWinGuild, LPGUILD_INFO lpLoseGuild)	// 0x0047B9E0
{
	return TRUE;
	int n;
	int r_userindex[MAX_GUILD];	//
	int r_usercount=0;
	int lose_user=-1;
	int win_user=-1;

	for(int n=0; n<MAX_GUILD; n++)
	{
		if( lpLoseGuild->Use[n] > 0 )	// 사용중인 사용자
		{
			r_userindex[r_usercount] = lpLoseGuild->Index[n];
			r_usercount++;
		}
	}
	if( r_usercount < 1 ) 
	{
		LogAdd(lMsg.Get(560), __FILE__, __LINE__);
		return FALSE;
	}
	lose_user = r_userindex[rand()%r_usercount];
	if( lose_user < 0 )
	{
		LogAdd(lMsg.Get(560),__FILE__, __LINE__);
		return FALSE;
	}
	if( gObj[lose_user].Connected < 3 ) 
	{
		LogAdd(lMsg.Get(560),__FILE__, __LINE__);
		return FALSE;
	}
	r_usercount = 0;
	for(int n=0; n<MAX_GUILD; n++)
	{
		if( lpWinGuild->Use[n] > 0 )	// 사용중인 사용자
		{
			r_userindex[r_usercount] = lpWinGuild->Index[n];
			r_usercount++;
		}
	}
	if( r_usercount < 1 ) 
	{
		LogAdd(lMsg.Get(561));
		return FALSE;
	}
	win_user = r_userindex[rand()%r_usercount];
	if( win_user  < 0 )
	{
		LogAdd(lMsg.Get(561));
		return FALSE;
	}
	if( gObj[win_user].Connected < 3 ) 
	{
		LogAdd(lMsg.Get(561));
		return FALSE;
	}

	LPOBJECTSTRUCT	lpObj;
	lpObj = &gObj[lose_user];

	int count = MAX_EQUIPMENT*2;
	int number;
	
	while( count-- )
	{
		number = (rand()%MAX_EQUIPMENT);
		
		// 장착한 아이템 하나를 떨어트린다.
		if( lpObj->pInventory[number].IsItem() == TRUE )
		{			
			if( gObjInventoryInsertItem(win_user, lpObj->pInventory[number]) != 0xFF )
			{
				/*
				LogAdd("%s 아이템 주기", lpObj->pInventory[number].GetName());
				char szTemp[256];
				wsprintf(szTemp, "전쟁의 패배로 %s아이템을 상대 길드원에 넘겼습니다.", lpObj->pInventory[number].GetName());
				GCServerMsgStringSend(szTemp, lose_user, 1);
				
				wsprintf(szTemp, "전쟁의 승리로 %s아이템을 상대 길드원에게 받았습니다.", lpObj->pInventory[number].GetName());
				GCServerMsgStringSend(szTemp, win_user, 1);

				gObjInventoryDeleteItem(lose_user, number);
				GCInventoryItemDeleteSend(lose_user, number, 0);

				GCEquipmentSend(lose_user);
				GCItemListSend(win_user);
				*/
				return TRUE;
			}
			break;
		}
	}
	
	// 인벤토리 중에서 떨어트린다.
	count=MAX_INVENTORY-MAX_EQUIPMENT;
	while(count--)	
	{
		number = MAX_EQUIPMENT+(rand()%(MAX_INVENTORY-MAX_EQUIPMENT));
		
		// 아이템 하나를 떨어트린다.
		if( lpObj->pInventory[number].IsItem() == TRUE )
		{			
			if( gObjInventoryInsertItem(win_user, lpObj->pInventory[number]) != 0xFF )
			{
				/*LogAdd("%s 아이템 주기", lpObj->pInventory[number].GetName());
				char szTemp[256];
				wsprintf(szTemp, "전쟁의 패배로 %s아이템을 상대 길드원에 넘겼습니다.", lpObj->pInventory[number].GetName());
				GCServerMsgStringSend(szTemp, lose_user, 1);
				
				wsprintf(szTemp, "전쟁의 승리로 %s아이템을 상대 길드원에게 받았습니다.", lpObj->pInventory[number].GetName());
				GCServerMsgStringSend(szTemp, win_user, 1);

				gObjInventoryDeleteItem(lose_user, number);
				GCInventoryItemDeleteSend(lose_user, number, 0);

				GCEquipmentSend(lose_user);
				GCItemListSend(win_user);
				*/
				return TRUE;
			}
			break;
		}
	}

	return TRUE;
}
