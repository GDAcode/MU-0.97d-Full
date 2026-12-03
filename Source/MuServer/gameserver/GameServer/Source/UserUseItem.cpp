//----------------------------------------------------------------------------
// GAME SERVER - USERUSEITEM.CPP
// Split out of user.cpp in T04: potions and jewels (T33). Functions moved unchanged.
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
#include "QuestInfo.h"
#include "StatMng.h"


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



//----------------------------------------------------------------------------
// 일정 시간마다 마나를 올려준다.
// 0.96.40 (0x00473FD0): every 3 calls restores 3.7% of max mana (with the additional) and AG:
// 5% of max AG for DK, 3 per whole hundred for the others, plus 2 (5 in safe zone).
void gObjManaPotionFill(LPOBJECTSTRUCT lpObj)
{
	lpObj->m_ManaFillCount++;

	float tmana;
	BOOL  bSend = FALSE;

	if( lpObj->m_ManaFillCount > 2 )
	{
		lpObj->m_ManaFillCount = 0;

		if( lpObj->Mana < (lpObj->MaxMana+lpObj->AddMana) )
		{
			tmana = lpObj->Mana;
			tmana += (float)((lpObj->MaxMana+lpObj->AddMana)*0.037);
			if( tmana > (lpObj->MaxMana+lpObj->AddMana) ) tmana = (lpObj->MaxMana+lpObj->AddMana);
			lpObj->Mana = tmana;
			bSend = TRUE;
		}

		int MaxBP = lpObj->MaxBP+lpObj->AddBP;
		if( lpObj->BP < MaxBP )
		{
			BYTE attr = MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y);
			int  rBP = 2;
			if( (attr&0x01) == 0x01 ) rBP = 5;

			int addBP;
			if( lpObj->Class == CLASS_KNIGHT )	addBP = MaxBP*5/100;
			else								addBP = (MaxBP/100)*3;

			addBP += rBP;
			if( addBP < 1 ) addBP = 1;

			int BP = lpObj->BP+addBP;
			if( BP > MaxBP ) BP = MaxBP;
			lpObj->BP = BP;
			bSend = TRUE;
		}

		if( bSend )
		{
			GCManaSend(lpObj->m_Index, (short)lpObj->Mana, 0xFF, 0, (WORD)lpObj->BP);
		}
	}
}

//----------------------------------------------------------------------------
// 휴식을 취할때 일정 시간마다 HP를 올려준다.
void gObjRestPotionFill(LPOBJECTSTRUCT lpObj)
{
	// 체력이 같다면 리턴
	//if( (lpObj->MaxLife+lpObj->AddLife) == lpObj->Life ) return;

	if( lpObj->m_Rest )
	{
		float tlife;
		float tmana;
		int   percent=3;

		lpObj->m_LifeFillCount++;
		
		if( lpObj->m_LifeFillCount > 4 )
		{
			lpObj->m_LifeFillCount = 0;
			tlife  = lpObj->Life;
			if( lpObj->pInventory[EQUIPMENT_RING_RIGHT].IsItem() == TRUE )
			{
				if( lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Option3 )
				{
					percent+=lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Option3;
				}
			}
			else if( lpObj->pInventory[EQUIPMENT_RING_LEFT].IsItem() == TRUE )
			{
				if( lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Option3 )
				{
					percent+=lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Option3;
				}
			}
			else if( lpObj->pInventory[EQUIPMENT_AMULET].IsItem() == TRUE )
			{
				if( lpObj->pInventory[EQUIPMENT_AMULET].m_Option3 )
				{
					percent+=lpObj->pInventory[EQUIPMENT_AMULET].m_Option3;
				}
			}
			tlife += ((((lpObj->MaxLife+lpObj->AddLife))*percent)/100);
			if( tlife > (lpObj->MaxLife+lpObj->AddLife) ) tlife = (lpObj->MaxLife+lpObj->AddLife);
			lpObj->Life = tlife;
			GCReFillSend(lpObj->m_Index, (WORD)lpObj->Life, 0xFF, 0);

			// 0.96.40 (0x00474290): max mana counts the additional, and the packet carries AG. Adding
			// AddMana to current mana is from the binary (0x00474469).
			tmana = lpObj->Mana+lpObj->AddMana;
			tmana += (((lpObj->MaxMana+lpObj->AddMana)*3)/100);
			if( tmana > (lpObj->MaxMana+lpObj->AddMana) ) tmana = (lpObj->MaxMana+lpObj->AddMana);
			lpObj->Mana = tmana;
			GCManaSend(lpObj->m_Index, (short)lpObj->Mana, 0xFF, 0, (WORD)lpObj->BP);
		}

	}
	else	// 휴식을 취하지 않더라도 생명을 올려주는 반지를 끼고 있다면..
	{
		int  percent=0;

		if( lpObj->pInventory[EQUIPMENT_RING_RIGHT].IsItem() == TRUE )
		{
			if( lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Option3 && lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Durability != 0.f )
			{
				percent+=lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Option3;
			}
		}
		if( lpObj->pInventory[EQUIPMENT_RING_LEFT].IsItem() == TRUE )
		{
			if( lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Option3 && lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Durability != 0.f )
			{
				percent+=lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Option3;
			}
		}
		if( lpObj->pInventory[EQUIPMENT_AMULET].IsItem() == TRUE )
		{
			if( lpObj->pInventory[EQUIPMENT_AMULET].m_Option3 && lpObj->pInventory[EQUIPMENT_AMULET].m_Durability != 0.f )
			{
				percent+=lpObj->pInventory[EQUIPMENT_AMULET].m_Option3;
			}
		}
		if( lpObj->pInventory[EQUIPMENT_WING].IsItem() == TRUE )
		{
			if( lpObj->pInventory[EQUIPMENT_WING].m_Option3 )
			{
				if( lpObj->pInventory[EQUIPMENT_WING].m_Special[2] == AT_LIFE_REGENERATION &&
					lpObj->pInventory[EQUIPMENT_WING].m_Durability != 0.f )
				{
					percent+=lpObj->pInventory[EQUIPMENT_WING].m_Option3;
				}
			}
		}
		// 0.96.40 (0x00474290): outside resting only items with durability count, and only life goes up
		if( percent )
		{
			float tlife;

			lpObj->m_LifeFillCount++;
			if( lpObj->m_LifeFillCount > 6 )
			{
				lpObj->m_LifeFillCount = 0;
				tlife  = lpObj->Life;
				tlife += (((lpObj->MaxLife+lpObj->AddLife)*percent)/100);
				if( tlife > (lpObj->MaxLife+lpObj->AddLife) ) tlife = (lpObj->MaxLife+lpObj->AddLife);
				lpObj->Life = tlife;
				GCReFillSend(lpObj->m_Index, (WORD)lpObj->Life, 0xFF, 0);
			}
		}
	}
	
	if( lpObj->FillLife > 0.f )
	{
		float cur = (lpObj->FillLifeMax*30)/100;
		if( lpObj->FillLife < cur )
		{
			//lpObj->FillLife -= cur;
			cur = lpObj->FillLife;
			lpObj->FillLife = 0;
			if( cur < 0 ) cur = 0;
		}
		else
		{
			lpObj->FillLife -= cur;
		}
		lpObj->Life += cur;
		if( lpObj->Life > (lpObj->MaxLife+lpObj->AddLife) ) 
		{
			lpObj->Life = (lpObj->MaxLife+lpObj->AddLife);
			lpObj->FillLife = 0;	// 한번 다 채웠으면 끝낸다.
		}
		GCReFillSend(lpObj->m_Index, (WORD)lpObj->Life, 0xFF, 0);
	}
}

//----------------------------------------------------------------------------
// 술을 사용한다.
// 0.96.40 (0x00474A70): the level says which drink it is. 2 gives m_SkillAttack2 for 90 seconds, 1 lasts
// 180 and the others 80; m_Drink is no longer written here.
void gObjUseDrink(LPOBJECTSTRUCT lpObj, int level)
{	
	int time;
	if( level == 2 )
	{
		time = 90;
		GCItemUseSpecialTimeSend(lpObj->m_Index, 1, time);
		lpObj->m_SkillAttack2 = 1;
		lpObj->m_SkillAttackTime2 = 90;
	}
	else if( level == 1 )
	{
		time = 180;
		GCItemUseSpecialTimeSend(lpObj->m_Index, 0, time);
	}
	else
	{
		time = 80;
		GCItemUseSpecialTimeSend(lpObj->m_Index, 0, time);
	}
}

// 0.96.40: after changing level or option, durability is rescaled to the new max and
// the item is recalculated. The binary repeats this snippet in the three jewels.
// SECURITY FIX N14 (2026-12-03): the jewels only work on equipment. Before, any item was accepted (Box of
// Luck changed the event box it opens, Devil Square eye/key, potions, the jewels themselves...).
// Bless/Soul: weapons (except arrows and bolts), shields, armor and wings 12/0..12/6.
// Life: the same plus the rings and pendants that carry the regeneration option (13/8, 13/9, 13/12, 13/13).
static BOOL gObjJewelTargetCheck(CItem * lpItem, BOOL bLife)
{
	int type = lpItem->m_Type;

	if( type == MAKE_ITEMNUM(4,7) || type == MAKE_ITEMNUM(4,15) ) return FALSE;	// bolts, arrows
	if( type >= ITEM_SWORD && type < ITEM_WING ) return TRUE;
	if( type >= MAKE_ITEMNUM(12,0) && type <= MAKE_ITEMNUM(12,6) ) return TRUE;
	if( bLife )
	{
		if( type == MAKE_ITEMNUM(13,8) || type == MAKE_ITEMNUM(13,9) ||
			type == MAKE_ITEMNUM(13,12) || type == MAKE_ITEMNUM(13,13) ) return TRUE;
	}
	return FALSE;
}

static void gObjItemJewelConvert(CItem * lpItem)
{
	float levelitemdur = (float)ItemGetDurability(lpItem->m_Type, lpItem->m_Level, lpItem->IsExtItem());

	lpItem->m_Durability = levelitemdur*lpItem->m_Durability/lpItem->m_BaseDurability;

	lpItem->Convert(lpItem->m_Type, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, 1);
}


// 사용자가 축복의 보석을 사용하여 아이템의 레벨을 한단계 올렸다.
BOOL gObjItemLevelUp(LPOBJECTSTRUCT lpObj, int source, int target)
{
	if( source < 0 || source > MAX_INVENTORY-1 ) return FALSE;
	if( target < 0 || target > MAX_INVENTORY-1 ) return FALSE;

	// 아이템이 있는지 체크
	if( lpObj->pInventory[source].IsItem() == FALSE ) return FALSE;
	if( lpObj->pInventory[target].IsItem() == FALSE ) return FALSE;
	if( source == target ) return FALSE;
	if( gObjJewelTargetCheck(&lpObj->pInventory[target], FALSE) == FALSE ) return FALSE;	// SECURITY FIX N14

	LogAddTD(lMsg.Get(556), lpObj->AccountID, lpObj->Name, lpObj->pInventory[target].GetName(), lpObj->pInventory[target].m_Number, lpObj->pInventory[target].m_Level);

	lpObj->pInventory[target].m_Level+=1;
	if( lpObj->pInventory[target].m_Level > 6 ) 
	{
		lpObj->pInventory[target].m_Level = 6;
	}
	gObjMakePreviewCharSet(lpObj->m_Index);

	gObjItemJewelConvert(&lpObj->pInventory[target]);

	// 0.96.40: text 557 carries the jewel's serial number first
	LogAddTD(lMsg.Get(557),lpObj->AccountID, lpObj->Name, lpObj->pInventory[source].m_Number, lpObj->pInventory[target].GetName(), lpObj->pInventory[target].m_Number, lpObj->pInventory[target].m_Level);
	return TRUE;
}

// 사용자가 영석을 사용하여 아이템의 레벨을 랜덤하게 올렸다.
BOOL gObjItemRandomLevelUp(LPOBJECTSTRUCT lpObj, int source, int target)
{
	if( source < 0 || source > MAX_INVENTORY-1 ) return FALSE;
	if( target < 0 || target > MAX_INVENTORY-1 ) return FALSE;

	// 아이템이 있는지 체크
	if( lpObj->pInventory[source].IsItem() == FALSE ) return FALSE;
	if( lpObj->pInventory[target].IsItem() == FALSE ) return FALSE;
	if( source == target ) return FALSE;
	if( gObjJewelTargetCheck(&lpObj->pInventory[target], FALSE) == FALSE ) return FALSE;	// SECURITY FIX N14

	// 0.96.40: Soul cannot be used on a +9 item; with luck it goes up in 78 of 100 and without luck in 68 of 100
	// (0.78 had 75 and 40)
	if( lpObj->pInventory[target].m_Level >= 9 ) return FALSE;

	LogAddTD(lMsg.Get(558), lpObj->AccountID, lpObj->Name, lpObj->pInventory[target].GetName(), lpObj->pInventory[target].m_Number, lpObj->pInventory[target].m_Level);
	
	int _r=rand()%100;
	
	if( lpObj->pInventory[target].m_Option2 )	// 아이템에 영석 행운이 발라져 있다면..
	{
		if( _r < 78 )
		{
			lpObj->pInventory[target].m_Level++;	
		}		
		else {
			if( lpObj->pInventory[target].m_Level >= 7 )
			{
				lpObj->pInventory[target].m_Level = 0;
			}
			else
			{
				lpObj->pInventory[target].m_Level--;
				if( lpObj->pInventory[target].m_Level < 0 ) 
					lpObj->pInventory[target].m_Level = 0;
			}
		}
	}
	else	// 
	{		
		if( _r < 32 )
		{
			if( lpObj->pInventory[target].m_Level >= 7 )
			{
				lpObj->pInventory[target].m_Level = 0;
			}
			else
			{
				lpObj->pInventory[target].m_Level--;
				if( lpObj->pInventory[target].m_Level < 0 ) 
					lpObj->pInventory[target].m_Level = 0;
			}
		}
		else lpObj->pInventory[target].m_Level++;
	}
	
	if( lpObj->pInventory[target].m_Level > 9 ) 
		lpObj->pInventory[target].m_Level = 9;
	else gObjMakePreviewCharSet(lpObj->m_Index);

	gObjItemJewelConvert(&lpObj->pInventory[target]);

	// 0.96.40: text 559 carries the jewel's serial number first
	LogAddTD(lMsg.Get(559),  lpObj->AccountID, lpObj->Name, lpObj->pInventory[source].m_Number, lpObj->pInventory[target].GetName(), lpObj->pInventory[target].m_Number, lpObj->pInventory[target].m_Level);
	return TRUE;
}

// 0.96.40 (gObjItemRandomOption3Up in S5.4): the Jewel of Life raises the option of an item that has less
// than 7; in 45 out of 100 the option goes back to zero. On wings 12/3 to 12/6 without option, rolls which of the two
// options the wing will have (bit 0x20 of m_NewOption).
BOOL gObjItemRandomOption3Up(LPOBJECTSTRUCT lpObj, int source, int target)
{
	if( source < 0 || source > MAX_INVENTORY-1 ) return FALSE;
	if( target < 0 || target > MAX_INVENTORY-1 ) return FALSE;

	if( lpObj->pInventory[source].IsItem() == FALSE ) return FALSE;
	if( lpObj->pInventory[target].IsItem() == FALSE ) return FALSE;
	if( source == target ) return FALSE;
	if( gObjJewelTargetCheck(&lpObj->pInventory[target], TRUE) == FALSE ) return FALSE;	// SECURITY FIX N14

	LogAddTD(lMsg.Get(576), lpObj->AccountID, lpObj->Name, lpObj->pInventory[target].GetName(), lpObj->pInventory[target].m_Number, lpObj->pInventory[target].m_Option3);

	int _r = rand()%100;

	if( lpObj->pInventory[target].m_Option3 == 0 )
	{
		if( lpObj->pInventory[target].m_Type >= MAKE_ITEMNUM(12,3) && lpObj->pInventory[target].m_Type <= MAKE_ITEMNUM(12,6) )
		{
			lpObj->pInventory[target].m_NewOption &= ~0x20;
			if( rand()%2 )
			{
				lpObj->pInventory[target].m_NewOption |= 0x20;
			}
		}
	}

	if( lpObj->pInventory[target].m_Option3 < 7 )
	{
		if( _r < 45 )
		{
			lpObj->pInventory[target].m_Option3 = 0;
		}
		else
		{
			lpObj->pInventory[target].m_Option3++;
		}
	}
	else
	{
		return FALSE;
	}

	gObjMakePreviewCharSet(lpObj->m_Index);

	gObjItemJewelConvert(&lpObj->pInventory[target]);

	LogAddTD(lMsg.Get(577), lpObj->AccountID, lpObj->Name, lpObj->pInventory[source].m_Number, lpObj->pInventory[target].GetName(), lpObj->pInventory[target].m_Number, lpObj->pInventory[target].m_Option3);

	BYTE NewOption[8];
	ItemIsBufExOption(NewOption, &lpObj->pInventory[target]);
	LogAddTD("[%s][%s] JewelofLife Result [%d,%s,%d,%d,%d,%d]serial:[%d] dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d]",
		lpObj->AccountID, lpObj->Name, target,
		lpObj->pInventory[target].GetName(),
		lpObj->pInventory[target].m_Level,
		lpObj->pInventory[target].m_Option1,
		lpObj->pInventory[target].m_Option2,
		lpObj->pInventory[target].m_Option3,
		lpObj->pInventory[target].m_Number,
		(BYTE)lpObj->pInventory[target].m_Durability,
		NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6]);
	return TRUE;
}

// 0.96.40 (0x0047D4F0; gObjCheckStatPointUp in S5.4): is there still room for a fruit point? The sum of the four
// attributes and the free points must stay below what the class gains per level (plus 10 per
// completed quest) added to the fruit maximum of the level.
BOOL gObjCheckStatPointUp(int aIndex)
{
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	int total_point = lpObj->Strength+lpObj->Dexterity+lpObj->Vitality+lpObj->Energy+lpObj->LevelUpPoint;
	int ori_point;

	if( lpObj->Class == CLASS_MAGUMSA )
		ori_point = DCInfo.GetDefPoint(lpObj->Class)+((lpObj->Level-1)*7);
	else
		ori_point = DCInfo.GetDefPoint(lpObj->Class)+((lpObj->Level-1)*5);

	if( g_QuestInfo.GetQuestState(lpObj, 0) == 2 )
	{
		ori_point += 10;
	}
	if( g_QuestInfo.GetQuestState(lpObj, 1) == 2 )
	{
		ori_point += 10;
	}

	ori_point += gStatMng.GetMaxStat(lpObj->Level, lpObj->Class);

	if( total_point < ori_point ) return TRUE;
	return FALSE;
}

// 0.96.40 (0x0047D810; gObjUsePlusStatFruit in S5.4): fruit 13/15. Its level gives the attribute
// (3 strength, 2 agility, 1 vitality, 0 energy). 4-byte 0x2C reply: 0xC0 cannot,
// 0x40|level<<4 failed, level<<4|points raised.
void gObjUsePlusStatFruit(int aIndex, int pos)
{
	int iItemLevel	= gObj[aIndex].pInventory[pos].m_Level;
	int iItemSerial	= gObj[aIndex].pInventory[pos].m_Number;

	PMSG_USE_STAT_FRUIT	pResult;
	PHeadSetB((LPBYTE)&pResult, 0x2C, sizeof( pResult ));
	pResult.result = 0;

	if( gObj[aIndex].Level <= 10 || iItemLevel > 3 )
	{
		pResult.result = 0xC0;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	int iStat = 3-iItemLevel;

	if( !gObjCheckStatPointUp(aIndex) )
	{
		pResult.result |= 0xC0;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	gObjInventoryItemSet(aIndex, pos, 0xFF);
	gObj[aIndex].pInventory[pos].Clear();
	GCInventoryItemDeleteSend(aIndex, pos, 1);

	short AddPoint, MaxAddPoint;
	gObjGetStatPointState(aIndex, AddPoint, MaxAddPoint);

	int iSuccessRate;

	if( AddPoint <= 10 )
	{
		iSuccessRate = 100;
	}
	else if( (AddPoint-10) < MaxAddPoint*0.1 )
	{
		iSuccessRate = 90;
	}
	else if( (AddPoint-10) < MaxAddPoint*0.3 )
	{
		iSuccessRate = 80;
	}
	else if( (AddPoint-10) < MaxAddPoint*0.5 )
	{
		iSuccessRate = 70;
	}
	else if( (AddPoint-10) < MaxAddPoint*0.8 )
	{
		iSuccessRate = 60;
	}
	else
	{
		iSuccessRate = 50;
	}

	if( (rand()%100) < iSuccessRate )
	{
		int iRate = rand()%100;
		int AddStat;
		if( iRate < 70 )
		{
			AddStat = 1;
		}
		else if( iRate < 95 )
		{
			AddStat = 2;
		}
		else
		{
			AddStat = 3;
		}

		if( AddStat+AddPoint > MaxAddPoint )
		{
			AddStat = 1;
		}

		pResult.result |= (BYTE)(iItemLevel<<4);
		pResult.result |= (BYTE)AddStat;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		LogAddTD("[StatUp] [%s][%s] Success [%d][%d] %d", gObj[aIndex].AccountID, gObj[aIndex].Name, iItemLevel, AddStat, iItemSerial);

		switch( iStat )
		{
		case 0 :
			gObj[aIndex].Strength	+= AddStat;
			break;
		case 1 :
			gObj[aIndex].Dexterity	+= AddStat;
			break;
		case 2 :
			gObj[aIndex].Vitality	+= AddStat;
			gObj[aIndex].MaxLife	+= (gObj[aIndex].VitalityToLife*AddStat);
			GCReFillSend(gObj[aIndex].m_Index, (WORD)(gObj[aIndex].MaxLife+gObj[aIndex].AddLife), 0xFE, 0);
			break;
		case 3 :
			gObj[aIndex].Energy		+= AddStat;
			gObj[aIndex].MaxMana	+= (gObj[aIndex].EnergyToMana*AddStat);
			gObjSetBP(aIndex);
			GCManaSend(gObj[aIndex].m_Index, (short)(gObj[aIndex].MaxMana+gObj[aIndex].AddMana), 0xFE, 0, (WORD)gObj[aIndex].MaxBP);
			break;
		}
		gObjCalCharacter(aIndex);
	}
	else
	{
		pResult.result |= 0x40;
		pResult.result |= (BYTE)(iItemLevel<<4);
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		LogAddTD("[StatUp] [%s][%s] Fail [%d] %d", gObj[aIndex].AccountID, gObj[aIndex].Name, iItemLevel, iItemSerial);
	}
}
