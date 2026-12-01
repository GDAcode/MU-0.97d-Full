//----------------------------------------------------------------------------
// GAME SERVER - USERPARTY.CPP
// Split out of user.cpp in T04: party experience (T44). Functions moved unchanged.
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
#include "DevilSquare.h"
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




void gObjExpParty(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int AttackDamage, int MSBFlag)
{
	// 0.96.40 (0x00467BDC): in Devil Square (map 9) the computation is the event's (T46); the monster
	// zen adjustment, at the end of this function, applies there too.
	if( lpObj->MapNumber == 9 )
	{
		g_DevilSquare.gObjExpParty(lpObj, lpTargetObj, AttackDamage, MSBFlag);

		if( lpTargetObj->Type == OBJTYPE_MONSTER )
		{
			lpTargetObj->Money = (int)((float)lpTargetObj->Money*gAddExperience);
		}
		return;
	}

	int n;
	int exp, maxexp=0, totalexp;
	int level = ((lpTargetObj->Level+10)*lpTargetObj->Level)/4;
	int number;
	int partynum=0;
	int totallevel=0;
	int partylevel;
	int partycount;
	int dis[MAX_PARTYUSER];
	int viewplayer=0;
	int viewpercent=100;
	BOOL bApplaySetParty = FALSE;
	char bCheckSetParty[MAX_CLASSTYPE];
	
	LPOBJECTSTRUCT lpPartyObj;

	memset(bCheckSetParty, 0, sizeof(bCheckSetParty));

	partynum = lpObj->PartyNumber;
	
	if( !CHECK_LIMIT(partynum, MAX_PARTY) )
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return;
	}

	partycount = gParty.m_PartyS[partynum].Count;
	for( n=0; n<MAX_PARTYUSER; n++)
	{
		number = gParty.m_PartyS[partynum].Number[n];
		if( number >= 0 )
		{
			lpPartyObj = (LPOBJECTSTRUCT)&gObj[number];
			
			// 같은 맵에 존재하거나..
			if( lpTargetObj->MapNumber == lpPartyObj->MapNumber) 
			{
				dis[n] = gObjCalDistance(lpTargetObj, &gObj[number]);
				if( dis[n] < 10 )
				{
					lpPartyObj = (LPOBJECTSTRUCT)&gObj[number];
					totallevel += lpPartyObj->Level;
					viewplayer++;
					bCheckSetParty[lpPartyObj->Class] = 1;
				}
			}
		}
	}
	// 0.96.40 (0x00467DA0): party with DW, DK and elf nearby yields more
	if( bCheckSetParty[CLASS_WIZARD] && bCheckSetParty[CLASS_KNIGHT] && bCheckSetParty[CLASS_ELF] )
	{
		bApplaySetParty = TRUE;
	}

	if( viewplayer > 1 )
	{
		if( bApplaySetParty )
		{
			     if( viewplayer == 3 )	viewpercent = 200;
			else if( viewplayer == 4 )	viewpercent = 230;
			else if( viewplayer >= 5 )	viewpercent = 260;
			else viewpercent = 120;
		}
		else
		{
			     if( viewplayer == 3 )	viewpercent = 150;
			else if( viewplayer == 4 )	viewpercent = 170;
			else if( viewplayer >= 5 )	viewpercent = 190;
			else viewpercent = 120;
		}

		partylevel = totallevel/viewplayer;
	}
	else
	{
		partylevel = totallevel;
	}
	//LogAdd("viewpercent : Monster:%d %d %d party level : %d",level, viewpercent, totallevel, partylevel);
		
	if((lpTargetObj->Level+10) < partylevel)
	{
		level =  level * (lpTargetObj->Level+10) / partylevel;
	}
	// 0.96.40 (0x00467E81): monster of level 65 and up. Alone nearby, the same calculation as
	// gObjMonsterExpSingle; with more people, 200 minus 20% of the killer's level.
	if( lpTargetObj->Level >= 65 )
	{
		if( viewplayer == 1 )
		{
			level += (lpTargetObj->Level-64)*(lpTargetObj->Level/4);
		}
		else
		{
			level = (int)((double)level+(200.0-(double)lpObj->Level*0.2));
		}
	}
	if( level > 0 ) 
	{
		maxexp = level/2;
	}
	else level = 0;
	if( maxexp < 1 ) {
		totalexp = level;
	}
	else totalexp = level+(rand()%maxexp);
	
	if( lpTargetObj->Type == OBJTYPE_MONSTER )
	{
		lpTargetObj->Money = totalexp;
	}

	for( n=0; n<MAX_PARTYUSER; n++)
	{
		number = gParty.m_PartyS[partynum].Number[n];
		if( number >= 0 )
		{
			lpPartyObj = (LPOBJECTSTRUCT)&gObj[number];
			
			// 같은 맵에 존재하거나..
			if( lpTargetObj->MapNumber == lpPartyObj->MapNumber) 
			{
				// 비슷한 거리에 존재하는 플레이어만..
				if( dis[n] < 10 )
				{
					int mymaxexp = gLevelExperience[lpPartyObj->Level];
					
					exp = (totalexp*viewpercent)*lpPartyObj->Level/totallevel/100;

					// 0.96.40 (0x00467FEC): on maps 11 to 16 it is 60%
					if( lpPartyObj->MapNumber >= 11 && lpPartyObj->MapNumber <= 16 )
					{
						exp = exp*60/100;
					}
					
					// 자신의 경험치 최대값보다 크면..
					if( exp > mymaxexp ) exp = mymaxexp;
					
					// PK는 경험치를 안준다.
					if( lpPartyObj->Type == OBJTYPE_CHARACTER && lpTargetObj->Type == OBJTYPE_CHARACTER )
					{
						exp = 0;
					}
					exp = (int)((float)exp*gAddExperience);
					
					if( exp > 0 ) {
						if( lpPartyObj->Type == OBJTYPE_CHARACTER ) 
						{
							lpPartyObj->Experience += exp;
							/*if( exp > 1200 )
							{
								LogAddC(LOGC_RED, lMsg.Get(526), lpPartyObj->AccountID, lpPartyObj->Name, lpPartyObj->Level, exp, lpTargetObj->Name);
							}*/
							//LogAdd("획득 : [%s][%s] [%s] %d (%d / %d:%d)", lpPartyObj->AccountID, lpPartyObj->Name, lpTargetObj->Name, exp, lpPartyObj->MapNumber, lpPartyObj->X, lpPartyObj->Y);
							gObjLevelUp(lpPartyObj, exp);
						}
					}
					if( lpPartyObj->Type == OBJTYPE_CHARACTER )
					{
						GCKillPlayerExpSend(lpPartyObj->m_Index, lpTargetObj->m_Index, exp, AttackDamage, MSBFlag);
					}
				}
			}
		}
	}

	// 0.96.40 (0x004680DC): the zen the monster drops follows the experience rate
	if( lpTargetObj->Type == OBJTYPE_MONSTER )
	{
		lpTargetObj->Money = (int)((float)lpTargetObj->Money*gAddExperience);
	}
}
