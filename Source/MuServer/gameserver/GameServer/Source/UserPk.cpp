//----------------------------------------------------------------------------
// GAME SERVER - USERPK.CPP
// Split from user.cpp in T04: PK, death and self-defense (T42). Functions moved unchanged.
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
#include "BloodCastle.h"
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
#include "EledoradoEvent.h"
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



#define MAX_PKCOUNT		100
//----------------------------------------------------------------------------
// 사용자를 죽였다..
// lpObj : 살인한애
// lpTargetObj : 죽음을 당한애
void gObjPlayerKiller(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj)
{
	if( lpObj->Type != OBJTYPE_CHARACTER ) return;

	// 상대에게 정당방위가 설정되어 있다면..	
	for( int n=0; n<MAXSELFDEFENSE; n++)
	{
		if( lpTargetObj->SelfDefense[n] >= 0 )
		{
			if( lpTargetObj->SelfDefense[n] == lpObj->m_Index )
			{
				// 정당방위라면 무효시킨다.
				return;
			}
		}
	}

	// 일반인
	if( lpObj->m_PK_Level == PK_LEVEL_DEFAULT )
	{
		// 일반인을 죽였다면..
		if( lpTargetObj->m_PK_Level == PK_LEVEL_DEFAULT )
		{			
			lpObj->m_PK_Count = 1; // 공격자를 살인자로..
		}	
		// 영웅을 죽였다면..
		else if( lpTargetObj->m_PK_Level < PK_LEVEL_DEFAULT )
		{			
			lpObj->m_PK_Count = 1; // 공격자를 경고 단계로 바꾼다.
		}
		// 경고자를 죽였다면.
		else if( lpTargetObj->m_PK_Level == PK_LEVEL_DEFAULT+1 )
		{			
			lpObj->m_PK_Count = 1; // 공격자를 경고 단계로 바꾼다.
		}
		// 살인마를 죽였다면..
		else if( (lpTargetObj->m_PK_Level >= PK_LEVEL_DEFAULT+3) &&
				 (lpTargetObj->Level > 20) )
		{
			lpObj->m_PK_Count--;
			if( lpObj->m_PK_Count < -3 ) 
			{
				lpObj->m_PK_Count = -3;
				return;
			}
		}
		else return;	// 그외의 경우엔 리턴
	}
	// 살인자 일때는..
	else if( lpObj->m_PK_Level > PK_LEVEL_DEFAULT )
	{
		// 일반인이나 영웅을 죽였을때는..
		if( lpTargetObj->m_PK_Level <= PK_LEVEL_DEFAULT+1 )
		{
			lpObj->m_PK_Count++;
			if( lpObj->m_PK_Count > MAX_PKCOUNT ) 
				lpObj->m_PK_Count = MAX_PKCOUNT;
		}
		else return;
	}
	// 영웅 일때는..
	else if( lpObj->m_PK_Level < PK_LEVEL_DEFAULT )
	{
		// 일반인을 죽였다면
		if( lpTargetObj->m_PK_Level == PK_LEVEL_DEFAULT )
		{			
			lpObj->m_PK_Count = 1; // 공격자를 살인등급 1 (경고)
		}	
		// 영웅을 죽였다면..
		else if( lpTargetObj->m_PK_Level < PK_LEVEL_DEFAULT )
		{			
			lpObj->m_PK_Count = 1; // 공격자를 살인등급 1 (경고)
		}
		else if( lpTargetObj->m_PK_Level == PK_LEVEL_DEFAULT+1 )
		{
			lpObj->m_PK_Count = 1; // 공격자를 살인등급 1 (경고)
		}
		// 살인마를 죽였다면..
		else if( (lpTargetObj->m_PK_Level >= PK_LEVEL_DEFAULT+3) &&
				 (lpTargetObj->Level > 20) )
		{
			lpObj->m_PK_Count--;
			if( lpObj->m_PK_Count < -3 ) 
			{
				lpObj->m_PK_Count = -3;
			}
		}
		else return;
	}

	if( lpObj->m_PK_Count == 0 )
	{
		lpObj->m_PK_Level = PK_LEVEL_DEFAULT;
		lpObj->m_PK_Time = 0;
	}
	else if( lpObj->m_PK_Count == 1 )
	{
		lpObj->m_PK_Level = PK_LEVEL_DEFAULT+1;
		lpObj->m_PK_Time = 0;
	}
	else if( lpObj->m_PK_Count == 2 )
	{
		lpObj->m_PK_Level = PK_LEVEL_DEFAULT+2;
		lpObj->m_PK_Time = 0;
	}
	else if( lpObj->m_PK_Count >= 3 )
	{
		lpObj->m_PK_Level = PK_LEVEL_DEFAULT+3;
		lpObj->m_PK_Time = 0;
	}
	else if( lpObj->m_PK_Count <= -3)
	{
		lpObj->m_PK_Level = PK_LEVEL_DEFAULT-2;
		lpObj->m_PK_Time = 0;
	}	
	/*else if( lpObj->m_PK_Count < -3)
	{
		lpObj->m_PK_Level = PK_LEVEL_DEFAULT-2;
		lpObj->m_PK_Time = 0;
	}
	*/
	GCPkLevelSend(lpObj->m_Index, lpObj->m_PK_Level);
	if( lpObj->m_PK_Level == PK_LEVEL_DEFAULT+1 )
	{		
		GCServerMsgStringSend(lMsg.Get(1137), lpObj->m_Index, 1);
	}
}

//----------------------------------------------------------------------------
// PK가 죽었을때 처리
// lpObj : 죽은 유저
// lpTargetObj : 죽인유저
void gObjUserDie(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj)
{
	int count=MAX_INVENTORY;
	int itemdrop=1;
	int number=0;
	int dropresult=0;
	
	if( lpObj->Type != OBJTYPE_CHARACTER ) return;

	
	// 길드전 중 이고 상대편과 길드전투 중 이라면 아이템 안떨구게 하기..
	if( gObjTargetGuildWarCheck(lpObj, lpTargetObj) == TRUE ) return;


	// 0.96.40 (0x004645FE): whoever dies in Devil Square loses no item, experience or zen
	if( lpObj->MapNumber == 9 )
	{
		if( lpTargetObj->Type == OBJTYPE_MONSTER )
		{
			LPMONSTER_ATTRIBUTE mattr = gMAttr.GetAttr(lpTargetObj->Class);
			if( mattr != NULL )
			{
				LogAddTD("[DevilSquare] Dead In DevilSquare [%s][%s][%s]", lpObj->AccountID, lpObj->Name, mattr->m_Name);
			}
		}
		return;
	}

	// 0.96.40 (0x0046464D): not even whoever dies in Blood Castle
	if( lpObj->MapNumber >= 11 && lpObj->MapNumber <= 16 )
	{
		// 0x004646B9: stays as dead on the bridge and drops the quest weapon (or loses it, outside the game)
		g_BloodCastle.SetUserState(lpObj->m_Index, BC_USER_DEAD);
		if( g_BloodCastle.GetCurrentState(lpObj->MapNumber-MAP_INDEX_BLOODCASTLE1) == BLOODCASTLE_STATE_PLAYING )
		{
			g_BloodCastle.SearchUserDropQuestItem(lpObj->m_Index);
		}
		else
		{
			g_BloodCastle.SearchUserDeleteQuestItem(lpObj->m_Index);
		}

		if( lpTargetObj->Type == OBJTYPE_MONSTER )
		{
			LPMONSTER_ATTRIBUTE mattr = gMAttr.GetAttr(lpTargetObj->Class);
			if( mattr != NULL )
			{
				LogAddTD("[Blood Castle] (%d) Dead In Blood Castle, Killed by Monster [%s][%s][%s]", lpObj->MapNumber-10, lpObj->AccountID, lpObj->Name, mattr->m_Name);
			}
		}
		else if( lpTargetObj->Type == OBJTYPE_CHARACTER )
		{
			LogAddTD("[Blood Castle] (%d) Dead In Blood Castle, Killed by Other User [%s][%s][%s]", lpObj->MapNumber-10, lpObj->AccountID, lpObj->Name, lpTargetObj->Name);
		}
		return;
	}

	// 0.96.40 (0x00464737): the record says who killed, the killer's PK and where it was
	if( lpTargetObj->Type == OBJTYPE_MONSTER )
	{
		LogAddTD("[%s][%s] Killed [%s][%s] Pos:(%d,%d,%d)", "Monster", lpTargetObj->Name, lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpObj->X, lpObj->Y);
	}
	else
	{
		LogAddTD("[%s][%s] (PkLevel = %d) Killed [%s][%s] Pos:(%d,%d,%d)", lpTargetObj->AccountID, lpTargetObj->Name, lpTargetObj->m_PK_Level, lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpObj->X, lpObj->Y);
	}
	//------------------------------------------------------------------------
	// 아이템을 떨어트린다.
	//------------------------------------------------------------------------
	//if( *(lpObj->pInventoryCount) < 1 ) return;

		// if( lpObj->m_PK_Level == PK_LEVEL_DEFAULT-2 ) itemdrop = (rand()%64);
		 if( lpObj->m_PK_Level == PK_LEVEL_DEFAULT-1 ) itemdrop = (rand()%32);
	else if( lpObj->m_PK_Level == PK_LEVEL_DEFAULT   ) itemdrop = (rand()%16);
	else if( lpObj->m_PK_Level == PK_LEVEL_DEFAULT+1 ) itemdrop = (rand()%8);
	else if( lpObj->m_PK_Level == PK_LEVEL_DEFAULT+2 ) itemdrop = (rand()%4);
	else if( lpObj->m_PK_Level >= PK_LEVEL_DEFAULT+3 ) itemdrop = (rand()%2);
	else itemdrop = (rand()%64);
	
	// 만약 옵션에 살인마한테 죽었을때 아이템 드롭이 안되게 설정되어 있다면...
	if( gPkItemDrop == 0 )
	{
		if( lpTargetObj->m_PK_Level >= PK_LEVEL_DEFAULT+1 )
		{
			itemdrop = 1;	// 강제로 1을 세팅한다.
		}
	}

	if( gLanguage == 0 )
	{
		// 나를 죽인 상대가 플레이어라면 아이템을 떨구거나 경험치를 떨구지 않게 한다.
		if( lpTargetObj->Type == OBJTYPE_CHARACTER ) 
		{
			itemdrop = 1;	// 강제로 1을 세팅한다.
		}
	}

	// 0.96.40 (0x004648F6): whoever cannot handle items does not drop items on death
	if( gObjCanItemTouch(lpObj, 0) == FALSE )
	{
		itemdrop = 1;
	}

	if( itemdrop == 0 )
	{
		if( lpObj->m_PK_Level >= PK_LEVEL_DEFAULT+1 )
		{
			count=MAX_EQUIPMENT*2;
			while(count--)	
			{
				number = (rand()%MAX_EQUIPMENT);
				
				// 장착한 아이템 하나를 떨어트린다.
				if( lpObj->pInventory[number].IsItem() == TRUE )
				{
					PMSG_ITEMTHROW	pDropItem;
					pDropItem.Ipos  = number;
					pDropItem.px    = (BYTE)lpObj->X;
					pDropItem.py	= (BYTE)lpObj->Y;
					if( CGItemDropRequest((LPPMSG_ITEMTHROW)&pDropItem, lpObj->m_Index, 1) == 0x01 ) 
					{
						dropresult = 1;
						break;
					}
				}
			}
		}
		// 만약 창작한 아이템이 없다면..
		if( dropresult == 0 )
		{
			// 인벤토리 중에서 떨어트린다.
			count=MAX_INVENTORY-MAX_EQUIPMENT;
			while(count--)	
			{
				number = MAX_EQUIPMENT+(rand()%(MAX_INVENTORY-MAX_EQUIPMENT));

				// 아이템 하나를 떨어트린다.
				if( lpObj->pInventory[number].IsItem() == TRUE )
				{
					PMSG_ITEMTHROW	pDropItem;
					pDropItem.Ipos  = number;
					pDropItem.px    = (BYTE)lpObj->X;
					pDropItem.py	= (BYTE)lpObj->Y;
					if( CGItemDropRequest((LPPMSG_ITEMTHROW)&pDropItem, lpObj->m_Index, 1) == 0x01 ) 
					{
						dropresult = 1;
						break;
					}
				}
			}
		}
	}
	
	// 사람끼리는 경험치 안깎이게..
	if( lpObj->Type == OBJTYPE_CHARACTER && lpTargetObj->Type == OBJTYPE_CHARACTER ) return;

	//------------------------------------------------------------------------
	// 경험치를 감소 시킨다.
	//------------------------------------------------------------------------
	int minexp = gLevelExperience[lpObj->Level-1];
	int maxexp = gLevelExperience[lpObj->Level];
	int subexp = 0;

	// 0.96.40 (0x00464AEE): the percentage depends on level and PK. Columns: PK 2, 3, 4, 5, 6 or
	// more; PK below 2 uses the first. Up to level 5 nothing is lost.
	static const int DieExpRate[4][5] = {
		{ 2, 4, 6, 8, 10 },		// level 6 to 150
		{ 2, 3, 5, 7,  8 },		// level 151 to 220
		{ 1, 2, 4, 5,  6 },		// level 221 to 299
		{ 1, 1, 3, 4,  5 },		// level 300 or more
	};
	int decexprate = 0;
	if( lpObj->Level > 5 )
	{
		int faixa;
		if(      lpObj->Level <= 150 ) faixa = 0;
		else if( lpObj->Level <= 220 ) faixa = 1;
		else if( lpObj->Level <  300 ) faixa = 2;
		else                           faixa = 3;

		int coluna;
		if(      lpObj->m_PK_Level == PK_LEVEL_DEFAULT-1 ) coluna = 0;
		else if( lpObj->m_PK_Level == PK_LEVEL_DEFAULT   ) coluna = 1;
		else if( lpObj->m_PK_Level == PK_LEVEL_DEFAULT+1 ) coluna = 2;
		else if( lpObj->m_PK_Level == PK_LEVEL_DEFAULT+2 ) coluna = 3;
		else if( lpObj->m_PK_Level >= PK_LEVEL_DEFAULT+3 ) coluna = 4;
		else                                               coluna = 0;

		decexprate = DieExpRate[faixa][coluna];
	}
	int decexp = ((maxexp-minexp)*decexprate)/100;
	subexp = lpObj->Experience-decexp;
	if( subexp < minexp ) subexp = minexp;

	LogAddTD("[%s][%s] Death reduces Experience %d - %d", lpObj->AccountID, lpObj->Name, subexp, decexp);

	//------------------------------------------------------------------------
	// 젠을 감소 시킨다.
	//------------------------------------------------------------------------
	int submoney = 0;
	
	// 죽으면 돈 갂이게
	if( lpObj->Money > 0 )
	{
		// 0.96.40 (0x00464D3E): divides by 100 before multiplying
		if(		 lpObj->Level >    0 && lpObj->Level <=  99 ) submoney = (lpObj->Money/100)*1;
		else if( lpObj->Level >= 100 && lpObj->Level <= 199 ) submoney = (lpObj->Money/100)*2;
		else if( lpObj->Level >  200 )						  submoney = (lpObj->Money/100)*3;

		lpObj->Money -= submoney;
		if( lpObj->Money < 0 ) lpObj->Money = 0;
		LogAddTD(lMsg.Get(574), lpObj->AccountID, lpObj->Name, lpObj->Money, submoney);
	}
	// 창고에서도 돈 깎이게..
	if( lpObj->WarehouseMoney > 0 )
	{
		if(		 lpObj->Level >    0 && lpObj->Level <=  99 ) submoney = (lpObj->WarehouseMoney/100)*1;
		else if( lpObj->Level >= 100 && lpObj->Level <= 199 ) submoney = (lpObj->WarehouseMoney/100)*2;
		else if( lpObj->Level >  200 )						  submoney = (lpObj->WarehouseMoney/100)*3;

		lpObj->WarehouseMoney -= submoney;
		if( lpObj->WarehouseMoney < 0 ) lpObj->WarehouseMoney = 0;
		GDSetWarehouseMoney(lpObj->m_Index);
		LogAddTD(lMsg.Get(575), lpObj->AccountID, lpObj->Name, lpObj->WarehouseMoney, submoney);
	}
	lpObj->Experience = subexp;
}

void gObjInterfaceTimeCheck(LPOBJECTSTRUCT lpObj)
{
	int tObjNum;
	int TimeCheck=0;
	if( !lpObj->m_IfState.use ) return;
	
	if( (GetTickCount()-lpObj->m_InterfaceTime) < 5000  ) return;

	// 진행중이면 리턴
	if( lpObj->m_IfState.state == 1 ) return;
		
	tObjNum =lpObj->TargetNumber;
	if( tObjNum < 0 ) return;

	if( lpObj->m_IfState.type == I_TRADE )
	{
		CGTradeResult(lpObj->m_Index, 0x03);
		CGTradeResult(tObjNum, 0x03);
		GCServerMsgStringSend(lMsg.Get(1138), tObjNum, 1);
		TimeCheck = 1;
	}
	else if( lpObj->m_IfState.type == I_PARTY )
	{
		lpObj->PartyTargetUser	= -1;
		gObj[tObjNum].PartyTargetUser  = -1;
		GCResultSend(tObjNum, 0x41, 0x00);	// 취소 시킨다.
		TimeCheck = 1;
	}
	//else if( lpObj->m_IfState.type == I_GUILD)
	//{
	//}
	// 2002/10/15 패치됨 파티와 거래시에만 자동 취소됨
	if(TimeCheck)
	{
		lpObj->m_IfState.use			=  0;
		lpObj->TargetNumber				= -1;
		gObj[tObjNum].m_IfState.use		=  0;
		gObj[tObjNum].TargetNumber		= -1;
	}
}

#define PK_LEVEL_DOWN_TIME1	(60*60*1)
#define PK_LEVEL_DOWN_TIME	(60*60*3)
#define PK_LEVEL_UP_TIME	(60*60*1)

// PK레벨이 높을땐 어느정도 시간이 지난후에 레벨을 감소시킨다.
void gObjPkDownTimeCheck(LPOBJECTSTRUCT lpObj, int TargetLevel)
{
	if( lpObj->m_PK_Level == PK_LEVEL_DEFAULT ) return;

	// 0.96.40 (0x004654BD): instead of adding gPkTime directly, adds the seconds since the last
	// call times gPkTime; above 5 it counts as 2 and the clock restarts.
	DWORD dwtime = ((GetTickCount()-lpObj->m_dwPKTimer)/1000)*gPkTime;
	if( dwtime > 5 )
	{
		dwtime = 2;
		lpObj->m_dwPKTimer = GetTickCount();
	}
	else
	{
		lpObj->m_dwPKTimer = dwtime*1000;
	}

	if( TargetLevel < 2 ) lpObj->m_PK_Time += dwtime;
	else lpObj->m_PK_Time += TargetLevel;

	if( lpObj->m_PK_Level < PK_LEVEL_DEFAULT )	// 영웅일땐
	{
		if( lpObj->m_PK_Time > PK_LEVEL_UP_TIME )
		{
			lpObj->m_PK_Time  = 0;
			lpObj->m_PK_Count++;
			if( lpObj->m_PK_Count > 100 ) lpObj->m_PK_Count = 100;
			lpObj->m_PK_Level++;
			GCPkLevelSend(lpObj->m_Index, lpObj->m_PK_Level);
		}
	}
	else if( lpObj->m_PK_Level > PK_LEVEL_DEFAULT )	// 살인자 일 경우엔
	{
		if( lpObj->m_PK_Count > 3 )	// 살인 3번 이상이면 한사람당 한시간씩 감소..
		{
			if( lpObj->m_PK_Time > PK_LEVEL_DOWN_TIME1 )
			{
				lpObj->m_PK_Time  = 0;
				lpObj->m_PK_Count--;
				if( lpObj->m_PK_Count <=0 ) {
					lpObj->m_PK_Count = 0;
					lpObj->m_PK_Level = PK_LEVEL_DEFAULT;
				}
				else if( lpObj->m_PK_Count == 2 )
				{
					lpObj->m_PK_Level = PK_LEVEL_DEFAULT+2;
				}
				else if( lpObj->m_PK_Count == 1 )
				{
					lpObj->m_PK_Level = PK_LEVEL_DEFAULT+1;
				}
				// 살인 등급 2 이하일때만 메시지를 보낸다.
				if( lpObj->m_PK_Level <= PK_LEVEL_DEFAULT+2 )
				{
					GCPkLevelSend(lpObj->m_Index, lpObj->m_PK_Level);
				}			
				if( lpObj->m_PK_Level == PK_LEVEL_DEFAULT+1 )
				{	
					GCServerMsgStringSend(lMsg.Get(1137), lpObj->m_Index, 1);
				}
			}
		}
		else 
		{
			if( lpObj->m_PK_Time > PK_LEVEL_DOWN_TIME )
			{
				lpObj->m_PK_Time  = 0;
				lpObj->m_PK_Count--;
				if( lpObj->m_PK_Count <=0 ) {
					lpObj->m_PK_Count = 0;
					lpObj->m_PK_Level = PK_LEVEL_DEFAULT;
				}
				else if( lpObj->m_PK_Count == 2 )
				{
					lpObj->m_PK_Level = PK_LEVEL_DEFAULT+2;
				}
				else if( lpObj->m_PK_Count == 1 )
				{
					lpObj->m_PK_Level = PK_LEVEL_DEFAULT+1;
				}
				// 살인 등급 2 이하일때만 메시지를 보낸다.
				if( lpObj->m_PK_Level <= PK_LEVEL_DEFAULT+2 )
				{
					GCPkLevelSend(lpObj->m_Index, lpObj->m_PK_Level);
				}			
				if( lpObj->m_PK_Level == PK_LEVEL_DEFAULT+1 )
				{	
					GCServerMsgStringSend(lMsg.Get(1137), lpObj->m_Index, 1);
				}
			}
		}
	}	
}

// 정당방위 검사 하여 정당방위를 설정한다.
// lpObj : 가해자
// aTargetIndex : 피해자
void gObjCheckSelfDefense(LPOBJECTSTRUCT lpObj, int aTargetIndex)
{
	if(!CHECK_LIMIT( aTargetIndex, MAX_OBJECT ) )
	{
		return;
	}
	// 살인자는 정당방위를 취할수 없다.
	if( gObj[aTargetIndex].m_PK_Level > PK_LEVEL_DEFAULT+1 )
	{
		return;
	}	
	int n;

	for( n=0; n<MAXSELFDEFENSE; n++)
	{
		// 혹시 피해자가 정당방위 상대자라면.. 그냥 리턴
		if( gObj[aTargetIndex].SelfDefense[n] >= 0)
		{
			if( gObj[aTargetIndex].SelfDefense[n] == lpObj->m_Index ) return;		
		}
	}

	int blank=-1;

	// 정당방위가 설정되어 있는데 다시 공격했다면.. 메시지는 다시 출력하지 않는다.
	for( n=0; n<MAXSELFDEFENSE; n++)
	{
		if( lpObj->SelfDefense[n] >= 0 )
		{
			if( lpObj->SelfDefense[n] == aTargetIndex )
			{
				lpObj->SelfDefenseTime[n]	= GetTickCount()+(1000*30);
				return;
			}
		}
		else blank = n;
	}
	if( blank < 0 ) {
		LogAdd(lMsg.Get(523));
		return;
	}
	lpObj->MySelfDefenseTime = GetTickCount();

	//
	lpObj->SelfDefense[blank]	  = aTargetIndex;
	lpObj->SelfDefenseTime[blank] = GetTickCount()+(1000*30);

	char szTemp[MAX_CHAT+1];

	wsprintf(szTemp, lMsg.Get(1114), lpObj->Name, gObj[aTargetIndex].Name);
	GCServerMsgStringSend(szTemp, lpObj->m_Index, 1);
	GCServerMsgStringSend(szTemp, aTargetIndex, 1);
}

void gObjTimeCheckSelfDefense(LPOBJECTSTRUCT lpObj)
{
	char szTemp[MAX_CHAT+1];

	for( int n=0; n<MAXSELFDEFENSE; n++)
	{
		if( lpObj->SelfDefense[n] >= 0 )
		{
			if( GetTickCount() > lpObj->SelfDefenseTime[n] )
			{
				wsprintf(szTemp, lMsg.Get(1115), lpObj->Name);
				GCServerMsgStringSend(szTemp, lpObj->m_Index, 1);
				GCServerMsgStringSend(szTemp, lpObj->SelfDefense[n], 1);
				lpObj->SelfDefense[n] = -1;
			}
		}
	}
}

// 몬스터를 죽였을때 Life를 조금 얻는다.
void gObjMonsterDieLifePlus(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTartObj)
{	
	if( lpTartObj->Level < 0 || lpTartObj->Level > 255 ) return;
	lpObj->Life += lpTartObj->Level;

	// 0.96.40 (0x00468230): excellent life and mana options per monster killed, 1/8 of the max
	// per option
	if( lpObj->MonsterDieGetLife )
	{
		lpObj->Life += ((lpObj->MaxLife+lpObj->AddLife)/8)*lpObj->MonsterDieGetLife;
	}
	if( lpObj->MonsterDieGetMana )
	{
		lpObj->Mana += ((lpObj->MaxMana+lpObj->AddMana)/8)*lpObj->MonsterDieGetMana;
	}

	if( lpObj->Life > (lpObj->MaxLife+lpObj->AddLife)) lpObj->Life = (lpObj->MaxLife+lpObj->AddLife);
	GCReFillSend(lpObj->m_Index, (WORD)lpObj->Life, 0xFF, 0);

	if( lpObj->MonsterDieGetMana )
	{
		if( lpObj->Mana > (lpObj->MaxMana+lpObj->AddMana)) lpObj->Mana = (lpObj->MaxMana+lpObj->AddMana);
		GCManaSend(lpObj->m_Index, (short)lpObj->Mana, 0xFF, 0, (WORD)lpObj->BP);
	}
}

// 누군가 나를 공격했다면 Life를 체크해서 그에대한 처리를 해준다.
// lpTargetObj : 공격을 당한 오브젝트(나?)
// lpObj : 공격을 가한 오브젝트(상대)
void gObjLifeCheck(LPOBJECTSTRUCT lpTargetObj, LPOBJECTSTRUCT lpObj, int AttackDamage, int DamageSendType, int MSBFlag)
{
	gObjLifeCheck(lpTargetObj, lpObj, AttackDamage, DamageSendType, MSBFlag, 0);
}

// 0.96.40 (0x004684A0): carries the damage bits (critical, excellent, miss) up to 0x15.
void gObjLifeCheck(LPOBJECTSTRUCT lpTargetObj, LPOBJECTSTRUCT lpObj, int AttackDamage, int DamageSendType, int MSBFlag, BYTE MSBDamage)
{
	if( lpObj->Connected < CSS_GAMEPLAYING )	// 사용자가 접속을 끊었거나 사용중이 아니라면
	{
		return;
	}
	
	LPOBJECTSTRUCT lpCallObj;		// 소환몬 주인

	lpCallObj = lpObj;
	if( lpObj->Type == OBJTYPE_MONSTER )
	{
		if( lpObj->m_RecallMon >= 0 ) 
		{
			lpCallObj = &gObj[lpObj->m_RecallMon];
		}
	}
	// 타격을 받았고 공격받는게 몬스터라면
	if( AttackDamage && lpTargetObj->Type == OBJTYPE_MONSTER )
	{		
		if( lpTargetObj->m_RecallMon >= 0 )
		{
			GCRecallMonLife(lpTargetObj->m_RecallMon, (int)lpTargetObj->MaxLife, (int)lpTargetObj->Life);
		}
		// 경치 분배를 위해 타격값을 세팅한다.
		gObjMonsterSetHitDamage(lpTargetObj, lpCallObj->m_Index, AttackDamage );
	}
	// 대상이 죽었나..?
	if( (lpTargetObj->Life <= 0) && lpTargetObj->Live) 
	{
		// 공격자가 몬스터면 상대를 죽였으니 다른 상대를 찾으라고 알림
		if( lpObj->Type == OBJTYPE_MONSTER)
		{
			gObjAddMsgSend(lpObj, 3, lpTargetObj->m_Index);
			CreateFrustrum(lpObj->X,lpObj->Y, lpObj->m_Index);
			lpTargetObj->KillerType = KT_MONSTER;
		}
		// 상대가 몬스터라면..
		if( lpTargetObj->Type == OBJTYPE_MONSTER )
		{	
			gObjAddMsgSendDelay(lpTargetObj, 1, lpObj->m_Index, 800);

			// 0.96.40 (0x004685A9): in Blood Castle, who dealt the last blow to the gate
			// (class 131) and the statue (132 to 134) is stored, for the extra experience. The bridge is that of whoever
			// hit (lpObj), as in the binary.
			if( CHECK_BLOODCASTLE(lpTargetObj->MapNumber) )
			{
				BLOODCASTLE_BRIDGE * lpBridge = &g_BloodCastle.m_BridgeData[lpObj->m_cBloodCastleIndex];

				if( lpTargetObj->Class == 131 )
				{
					lpBridge->m_iExtraEXP_Kill_Door_Party = lpObj->PartyNumber;
					lpBridge->m_iExtraEXP_Kill_Door_Index = lpObj->m_Index;
					memcpy(lpBridge->m_szKill_Door_CharName, lpObj->Name, MAX_IDSTRING);
					memcpy(lpBridge->m_szKill_Door_AccountID, lpObj->AccountID, MAX_IDSTRING);
					lpBridge->m_szKill_Door_CharName[MAX_IDSTRING] = '\0';
					lpBridge->m_szKill_Door_AccountID[MAX_IDSTRING] = '\0';
				}
				if( CHECK_LIMIT(lpTargetObj->Class-BC_SAINT_STATUE_1, 3) )
				{
					lpBridge->m_iExtraEXP_Kill_Statue_Party = lpObj->PartyNumber;
					lpBridge->m_iExtraEXP_Kill_Statue_Index = lpObj->m_Index;
					memcpy(lpBridge->m_szKill_Status_CharName, lpObj->Name, MAX_IDSTRING);
					memcpy(lpBridge->m_szKill_Status_AccountID, lpObj->AccountID, MAX_IDSTRING);
					lpBridge->m_szKill_Status_CharName[MAX_IDSTRING] = '\0';
					lpBridge->m_szKill_Status_AccountID[MAX_IDSTRING] = '\0';
				}
			}

			// 몬스터 레벨만큼 시간을 감소 시킨다.
			gObjPkDownTimeCheck(lpObj, lpTargetObj->Level);

			if( lpObj->Type == OBJTYPE_CHARACTER )
			{
				gObjAddMsgSendDelay(lpObj, 3, lpTargetObj->m_Index, 2000);
			}
		}
		else if( lpTargetObj->Type == OBJTYPE_CHARACTER )	// 사용자일땐 경험치를 깍는다.
		{
			// 0.96.40 (0x00468884): in Blood Castle the one who gets the dead state here is the attacker
			// (lpObj), not the one who died; the dead one gets theirs inside gObjUserDie.
			if( CHECK_BLOODCASTLE(lpTargetObj->MapNumber) )
			{
				g_BloodCastle.SetUserState(lpObj->m_Index, BC_USER_DEAD);
				g_BloodCastle.SearchUserDropQuestItem(lpTargetObj->m_Index);
			}
			lpTargetObj->KillerType = KT_CHAR;
			gObjUserDie(lpTargetObj, lpCallObj);
			BOOL _guildWar = gObjGuildWarCheck(lpCallObj, lpTargetObj);
			if( _guildWar == FALSE ) gObjPlayerKiller(lpCallObj, lpTargetObj);

			
			if( lpTargetObj->m_RecallMon >= 0 )
			{
				gObjMonsterCallKill(lpTargetObj->m_Index);
			}
		}
		lpTargetObj->Live	   = 0;
		lpTargetObj->m_State   = OBJST_DYING;	// 죽어가고 있다고 알린다.
		lpTargetObj->RegenTime = GetTickCount();
		lpTargetObj->DieRegen  = 1;
		lpTargetObj->PathCount = 0;		// 0.96.40 (0x00468933)

		// 길드 전쟁 중 이었으면 20칸 이내로 떨어지게 수정..
		if( gObjTargetGuildWarCheck(lpTargetObj, lpCallObj) == TRUE )
		{
			lpTargetObj->KillerType = KT_GUILDWARCHAR;
		}	

		// 순간이동을 취소 시킨다.
		if( lpTargetObj->Teleport == 1 ) lpTargetObj->Teleport = 0;

		GCDiePlayerSend(lpTargetObj, lpTargetObj->m_Index);

		// 0.96.40 (0x00468987): if the one who died is the golden dragon (class 79), removes its map and
		// re-announces the effect on the killer's map (lpObj, not lpCallObj)
		if( lpTargetObj->Class == 79 )
		{
			gEledoradoEvent.m_BossGoldDerconMapNumber[lpTargetObj->m_BossGoldDerconMapNumber] = -1;
			gEledoradoEvent.CheckGoldDercon(lpObj->MapNumber);	// 0.96.40 (0x004689BD)
		}

		

		//-------------
		// 경험치 분배
		//-------------		
		if( lpTargetObj->m_RecallMon >= 0 ) return;	// 소환몬스터일때는 경험치를 주지 않는다.
		if( lpCallObj->Type == OBJTYPE_CHARACTER )
		{
			// 마지막 타격을 가한 유저가 파티중 이라면..
			if( lpCallObj->PartyNumber >= 0 )
			{
				gObjExpParty(lpCallObj, lpTargetObj, AttackDamage, MSBFlag);
			}
			else {
				if( lpTargetObj->Type == OBJTYPE_MONSTER )
				{
					gObjMonsterExpDivision(lpTargetObj, lpCallObj, AttackDamage, MSBFlag);
				}
			}
			// 0.96.40 (0x00468A2F): monster killed in Devil Square (map 9) adds score to whoever
			// hit last.
			if( lpTargetObj->Type == OBJTYPE_MONSTER && lpTargetObj->MapNumber == 9 )
			{
				g_DevilSquare.gObjMonsterScoreDivision(lpTargetObj, lpCallObj, AttackDamage, MSBFlag);
			}
		}


	}
	else
	{
		if( DamageSendType == 0 )
		{			
			GCDamageSend(lpCallObj->m_Index, lpTargetObj->m_Index, AttackDamage, MSBFlag, MSBDamage);
		}
		else if( DamageSendType == 1 )
		{
			GCDamageSend(lpTargetObj->m_Index, AttackDamage);
		}
	}	
}

// 0.96.40 (0x0047E000): gObjAttack arms m_CheckLifeTime (3) on whoever ran out of life from
// their own blow; three seconds later gObjSecondProc comes here and the death is checked, with
// the target of that blow as the killer. S5.4 name.
void gObjDelayLifeCheck(int aIndex)
{
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	if( lpObj->m_CheckLifeTime > 0 )
	{
		lpObj->m_CheckLifeTime--;
		if( lpObj->m_CheckLifeTime <= 0 )
		{
			lpObj->m_CheckLifeTime = 0;

			if( lpObj->Life < 0 ) lpObj->Life = 0;

			if( lpObj->lpAttackObj != NULL )
			{
				gObjLifeCheck(lpObj, lpObj->lpAttackObj, 0, 1, 0, 0);
			}
		}
	}
}

// 일반인까지 남은 시간을 알린다.
BOOL gObjGetPkTime(LPOBJECTSTRUCT lpObj, int & hour, int & min)
{
	int  pktime=0;
	
	if( lpObj->m_PK_Time > 0 )
	{
		pktime = lpObj->m_PK_Time/60;
	}
	if( lpObj->m_PK_Level == PK_LEVEL_DEFAULT+1  )
	{
		hour = ((60*3)-pktime)/60;
		min  = ((60*3)-pktime)%60;
		return TRUE;	
	}
	else if( lpObj->m_PK_Level == PK_LEVEL_DEFAULT+2  )
	{
		hour = (((60*3)*2)-pktime)/60;
		min  = (((60*3)*2)-pktime)%60;
		return TRUE;
	}
	else if( lpObj->m_PK_Level >= PK_LEVEL_DEFAULT+3  )
	{
		hour = ((((60*3)*3)+((lpObj->m_PK_Count-3)*60))-pktime)/60;
		min  = ((((60*3)*3)+((lpObj->m_PK_Count-3)*60))-pktime)%60;
		return TRUE;
	}
	return FALSE;
}
