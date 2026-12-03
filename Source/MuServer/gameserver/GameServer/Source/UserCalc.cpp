//----------------------------------------------------------------------------
// GAME SERVER - USERCALC.CPP
// Split out of user.cpp in T04: level up, points, gObjCalCharacter and experience (T39). Functions moved unchanged.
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
#include "StatMng.h"
#include "QuestInfo.h"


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
// 경험치를 체크해서 레벨업을 했다면 레벨업 했다고 알린다.
// 0.96.40 (0x00462A20): the log carries the level; after leveling up, recalculates AG and
// m_MaxLifePower, and F3 05 carries life and mana with the add-ons, AG and fruit points.
void gObjLevelUp(LPOBJECTSTRUCT lpObj, int addexp)
{
	// 최대 레벨을 MAX_LEVEL로 한다.
	if( lpObj->Level >= MAX_LEVEL )
	{
		GCServerMsgStringSend(lMsg.Get(1136), lpObj->m_Index, 1);
		return;
	}
	LogAddTD("Experience : [%s][%s](%d) %u %d", lpObj->AccountID, lpObj->Name, lpObj->Level, lpObj->Experience-addexp, addexp);

	if( lpObj->Experience < lpObj->NextExp ) return;

	lpObj->Experience = lpObj->NextExp;
	lpObj->Level += 1;
	if(lpObj->Class == CLASS_MAGUMSA )
    	lpObj->LevelUpPoint += 7;
	else
    	lpObj->LevelUpPoint += MAX_LEVELUPPOINT;
		
	lpObj->MaxLife += DCInfo.DefClass[lpObj->Class].LevelLife;
	lpObj->MaxMana += DCInfo.DefClass[lpObj->Class].LevelMana;
	lpObj->Life = lpObj->MaxLife;
	lpObj->Mana = lpObj->MaxMana;	
	gObjNextExpCal(lpObj);
	
	LogAddTD(lMsg.Get(520), lpObj->AccountID, lpObj->Name, lpObj->Level);

	// 서버에 자동 저장한다.
	GJSetCharacterInfo(lpObj, lpObj->m_Index);

	gObjSetBP(lpObj->m_Index);

	short AddPoint = 0, MaxAddPoint = 0;
	gObjGetStatPointState(lpObj->m_Index, AddPoint, MaxAddPoint);

	GCLevelUpMsgSend(lpObj->m_Index, lpObj->Level, (BYTE)lpObj->LevelUpPoint,
		(WORD)(lpObj->MaxLife+lpObj->AddLife), (WORD)(lpObj->MaxMana+lpObj->AddMana),
		(WORD)(lpObj->MaxBP+lpObj->AddBP), AddPoint, MaxAddPoint);

	gObjCalcMaxLifePower(lpObj->m_Index);
}

int gObjLevelUpPointAdd(BYTE type, LPOBJECTSTRUCT lpObj)
{
	if( lpObj->Type > 3 ) {
		LogAddC(LOGC_RED, lMsg.Get(521), lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return FALSE;
	}
	if( lpObj->LevelUpPoint < 1 ) return FALSE;
	if( type > 3 ) return FALSE;	// SECURITY FIX N23 (2026-12-03): an unknown stat spent a point for nothing

	switch( type )
	{
	case 0 : // 힘
		lpObj->Strength += 1;
		break;
	case 1 : // 민첩성
		lpObj->Dexterity += 1;
		break;
	case 2 : // 체력
		lpObj->Vitality += 1;
		lpObj->MaxLife += lpObj->VitalityToLife;
		gObjCalcMaxLifePower(lpObj->m_Index);	// 0.96.40 (0x00462D50)
		break;
	case 3 : // 에너지
		lpObj->Energy += 1;
		lpObj->MaxMana += lpObj->EnergyToMana;
		break;
	}
	lpObj->LevelUpPoint-=1;
	gObjCalCharacter(lpObj->m_Index);			// 0.96.40 (0x00462D50)
	return TRUE;
}

// 몬스터 인벤토리에 아이템을 추가해 준다. 
// 자신이 죽을때 이중에서 아이템을 떨어트리게 된다.
int Max3(int v1, int v2, int v3)
{
	return max((max(v1, v2)),v3);
}

//----------------------------------------------------------------------------
// 길드 마스터가 될 자격이 있는지 확인한다.
int gObjGuildMasterCapacityTest(LPOBJECTSTRUCT lpObj)
{	
	if( lpObj->Level < gGuildCreateLevel )
	{
		return 0;
	}
	/*
	int itype;
	if( (lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT].m_Level < 7) &&
		(lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].m_Level < 7) ) return FALSE;
	if( lpObj->pInventory[EQUIPMENT_HELM].m_Level < 7 ) return FALSE;
	if( lpObj->pInventory[EQUIPMENT_ARMOR].m_Level < 7 ) return FALSE;
	if( lpObj->pInventory[EQUIPMENT_PANTS].m_Level < 7 ) return FALSE;
	if( lpObj->pInventory[EQUIPMENT_GLOVES].m_Level < 7 ) return FALSE;
	if( lpObj->pInventory[EQUIPMENT_BOOTS].m_Level < 7 ) return FALSE;
	*/
	return 1;
}

//----------------------------------------------------------------------------
// 캐릭터의 능력치를 계산한다.
// 0.96.40 (0x00451DE0). Changed from 0.78.02: base damage per class, attack and magic
// speed, the time limit between attacks, the full set bonus, defense, life
// and mana of wings and the Angel, Dinorant's BP, excellent options (gObjExtItemApply) and the bonus
// of +1 and +2 arrows.
void gObjCalCharacter(int aIndex)
{
	LPOBJECTSTRUCT	lpObj;

	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	CItem	*Right  = &lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT];
	CItem	*Left   = &lpObj->pInventory[EQUIPMENT_WEAPON_LEFT];
	CItem	*Gloves = &lpObj->pInventory[EQUIPMENT_GLOVES];
	CItem	*Amulet = &lpObj->pInventory[EQUIPMENT_AMULET];
	CItem	*Helper = &lpObj->pInventory[EQUIPMENT_HELPER];

	// Weapon in hand? Arrow, bolt and shield alone do not count.
	lpObj->HaveWeaponInHand = 1;
	if( Right->IsItem() == FALSE && Left->IsItem() == FALSE )
	{
		lpObj->HaveWeaponInHand = 0;
	}
	else if( Left->IsItem() == FALSE && Right->m_Type == MAKE_ITEMNUM(4,15) )
	{
		lpObj->HaveWeaponInHand = 0;
	}
	else if( Right->IsItem() == FALSE )
	{
		int iType = Left->m_Type/MAX_ITEM_INDEX;

		if( Left->m_Type == MAKE_ITEMNUM(4,7) )
		{
			lpObj->HaveWeaponInHand = 0;
		}
		else if( iType == 6 )
		{
			lpObj->HaveWeaponInHand = 0;
		}
	}

	lpObj->AddLife				= 0;
	lpObj->AddMana				= 0;
	lpObj->MonsterDieGetMoney	= 0;
	lpObj->MonsterDieGetLife	= 0;
	lpObj->MonsterDieGetMana	= 0;
	lpObj->DamageReflect		= 0;
	lpObj->DamageMinus			= 0;

	// 0.96.40: crossbow (4/8 to 4/14 and 4/16) on the right or bow (4/0 to 4/6 and 4/17) on the left
	if( (Right->m_Type>=ITEM_BOW+8 && Right->m_Type<ITEM_BOW+15) || (Left->m_Type>=ITEM_BOW && Left->m_Type<ITEM_BOW+7) ||
		Right->m_Type == ITEM_BOW+16 || Left->m_Type == ITEM_BOW+17 )
	{
		lpObj->m_AttackDamageMinRight = lpObj->Dexterity/7;
		lpObj->m_AttackDamageMaxRight = lpObj->Dexterity/4;
		lpObj->m_AttackDamageMinLeft  = lpObj->Dexterity/7;
		lpObj->m_AttackDamageMaxLeft  = lpObj->Dexterity/4;
	}
	else if( lpObj->Class == CLASS_ELF )
	{
		lpObj->m_AttackDamageMinRight = (lpObj->Dexterity+lpObj->Strength)/7;
		lpObj->m_AttackDamageMaxRight = (lpObj->Dexterity+lpObj->Strength)/4;
		lpObj->m_AttackDamageMinLeft  = (lpObj->Dexterity+lpObj->Strength)/7;
		lpObj->m_AttackDamageMaxLeft  = (lpObj->Dexterity+lpObj->Strength)/4;
	}
	else if( lpObj->Class == CLASS_KNIGHT || lpObj->Class == CLASS_MAGUMSA )
	{
		lpObj->m_AttackDamageMinRight = lpObj->Strength/7;
		lpObj->m_AttackDamageMaxRight = lpObj->Strength/4;
		lpObj->m_AttackDamageMinLeft  = lpObj->Strength/7;
		lpObj->m_AttackDamageMaxLeft  = lpObj->Strength/4;
	}
	else
	{
		lpObj->m_AttackDamageMinRight = lpObj->Strength/8;
		lpObj->m_AttackDamageMaxRight = lpObj->Strength/4;
		lpObj->m_AttackDamageMinLeft  = lpObj->Strength/8;
		lpObj->m_AttackDamageMaxLeft  = lpObj->Strength/4;
	}
	lpObj->pInventory[EQUIPMENT_WING].PlusSpecial(&lpObj->m_AttackDamageMinRight,AT_IMPROVE_DAMAGE);
	lpObj->pInventory[EQUIPMENT_WING].PlusSpecial(&lpObj->m_AttackDamageMaxRight,AT_IMPROVE_DAMAGE);

	lpObj->pInventory[EQUIPMENT_WING].PlusSpecial(&lpObj->m_AttackDamageMinLeft,AT_IMPROVE_DAMAGE);
	lpObj->pInventory[EQUIPMENT_WING].PlusSpecial(&lpObj->m_AttackDamageMaxLeft,AT_IMPROVE_DAMAGE);

	// 0.96.40: without the PlusSpecialPercent from 0.78.02
	if( Right->m_Type != -1 )
	{
		lpObj->m_AttackDamageMinRight += Right->m_DamageMin;
		lpObj->m_AttackDamageMaxRight += Right->m_DamageMax;
		lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT].PlusSpecial(&lpObj->m_AttackDamageMinRight,AT_IMPROVE_DAMAGE);
		lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT].PlusSpecial(&lpObj->m_AttackDamageMaxRight,AT_IMPROVE_DAMAGE);
	}

	if( Left->m_Type != -1 )
	{
		lpObj->m_AttackDamageMinLeft += Left->m_DamageMin;
		lpObj->m_AttackDamageMaxLeft += Left->m_DamageMax;
		lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].PlusSpecial(&lpObj->m_AttackDamageMinLeft,AT_IMPROVE_DAMAGE);
		lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].PlusSpecial(&lpObj->m_AttackDamageMaxLeft,AT_IMPROVE_DAMAGE);
	}

	lpObj->m_CriticalDamage = 0;
	lpObj->m_ExcelentDamage = 0;
	lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT].PlusSpecial(&lpObj->m_CriticalDamage,AT_LUCK);
	lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].PlusSpecial(&lpObj->m_CriticalDamage,AT_LUCK);
	lpObj->pInventory[EQUIPMENT_HELM  ].PlusSpecial(&lpObj->m_CriticalDamage,AT_LUCK);
	lpObj->pInventory[EQUIPMENT_ARMOR ].PlusSpecial(&lpObj->m_CriticalDamage,AT_LUCK);
	lpObj->pInventory[EQUIPMENT_PANTS ].PlusSpecial(&lpObj->m_CriticalDamage,AT_LUCK);
	lpObj->pInventory[EQUIPMENT_GLOVES].PlusSpecial(&lpObj->m_CriticalDamage,AT_LUCK);
	lpObj->pInventory[EQUIPMENT_BOOTS ].PlusSpecial(&lpObj->m_CriticalDamage,AT_LUCK);
	lpObj->pInventory[EQUIPMENT_WING  ].PlusSpecial(&lpObj->m_CriticalDamage,AT_LUCK);

	// Magic Damage
	//------------------------------------------------------------------------
	lpObj->m_MagicDamageMin = lpObj->Energy/9;
	lpObj->m_MagicDamageMax = lpObj->Energy/4;

	lpObj->pInventory[EQUIPMENT_WING].PlusSpecial(&lpObj->m_MagicDamageMin,AT_IMPROVE_MAGIC);
	lpObj->pInventory[EQUIPMENT_WING].PlusSpecial(&lpObj->m_MagicDamageMax,AT_IMPROVE_MAGIC);

	if( Right->m_Type != -1 )
	{
		lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT].PlusSpecial(&lpObj->m_MagicDamageMin,AT_IMPROVE_MAGIC);
		lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT].PlusSpecial(&lpObj->m_MagicDamageMax,AT_IMPROVE_MAGIC);
	}

	//------------------------------------------------------------------------
	// AttackRating
	lpObj->m_AttackRating  = (lpObj->Strength+lpObj->Dexterity)/2;
	lpObj->m_AttackRating += lpObj->pInventory[EQUIPMENT_GLOVES].ItemDefense();

	//------------------------------------------------------------------------
	// AttackSpeed (0.96.40: base from agility, per class)
	if( lpObj->Class == CLASS_ELF )
	{
		lpObj->m_AttackSpeed = lpObj->Dexterity/50;
		lpObj->m_MagicSpeed  = lpObj->Dexterity/50;
	}
	else if( lpObj->Class == CLASS_KNIGHT || lpObj->Class == CLASS_MAGUMSA )
	{
		lpObj->m_AttackSpeed = lpObj->Dexterity/15;
		lpObj->m_MagicSpeed  = lpObj->Dexterity/20;
	}
	else
	{
		lpObj->m_AttackSpeed = lpObj->Dexterity/20;
		lpObj->m_MagicSpeed  = lpObj->Dexterity/15;
	}

	// a real weapon in each hand (arrow, bolt and shield do not count)
	bool bRightItem = false;
	bool bLeftItem  = false;

	if( Right->m_Type != MAKE_ITEMNUM(4,7) && Right->m_Type != MAKE_ITEMNUM(4,15) && Right->m_Type >= 0 && Right->m_Type < ITEM_SHIELD )
	{
		bRightItem = true;
	}
	if( Left->m_Type != MAKE_ITEMNUM(4,7) && Left->m_Type != MAKE_ITEMNUM(4,15) && Left->m_Type >= 0 && Left->m_Type < ITEM_SHIELD )
	{
		bLeftItem = true;
	}

	if( bRightItem && bLeftItem )
	{
		lpObj->m_AttackSpeed += (Right->m_AttackSpeed+Left->m_AttackSpeed)/2;
		lpObj->m_MagicSpeed  += (Right->m_AttackSpeed+Left->m_AttackSpeed)/2;
	}
	else if( bRightItem )
	{
		lpObj->m_AttackSpeed += Right->m_AttackSpeed;
		lpObj->m_MagicSpeed  += Right->m_AttackSpeed;
	}
	else if( bLeftItem )
	{
		lpObj->m_AttackSpeed += Left->m_AttackSpeed;
		lpObj->m_MagicSpeed  += Left->m_AttackSpeed;
	}

	if( Gloves->m_Type != -1 )
	{
		lpObj->m_AttackSpeed += Gloves->m_AttackSpeed;
		lpObj->m_MagicSpeed  += Gloves->m_AttackSpeed;
	}
	if( Helper->m_Type != -1 )
	{
		lpObj->m_AttackSpeed += Helper->m_AttackSpeed;
		lpObj->m_MagicSpeed  += Helper->m_AttackSpeed;
	}
	if( Amulet->m_Type != -1 )
	{
		lpObj->m_AttackSpeed += Amulet->m_AttackSpeed;
		lpObj->m_MagicSpeed  += Amulet->m_AttackSpeed;
	}

	// 0.96.40: minimum time between attacks, for speed hack detection (T43 uses the value)
	if( lpObj->Class == CLASS_WIZARD )
	{
		lpObj->m_DetectSpeedHackTime = (int)(gAttackSpeedTimeLimit-((lpObj->m_MagicSpeed*2)*gDecTimePerAttackSpeed));
	}
	else
	{
		lpObj->m_DetectSpeedHackTime = (int)(gAttackSpeedTimeLimit-(lpObj->m_AttackSpeed*gDecTimePerAttackSpeed));
	}
	if( lpObj->m_DetectSpeedHackTime < gMinimumAttackSpeedTime )
	{
		lpObj->m_DetectSpeedHackTime = gMinimumAttackSpeedTime;
	}

	//------------------------------------------------------------------------
	// SuccessfulBlocking
	if( lpObj->Class == CLASS_ELF )
	{
		lpObj->m_SuccessfulBlocking = lpObj->Dexterity/4;
	}
	else lpObj->m_SuccessfulBlocking = lpObj->Dexterity/3;

	if( Left->m_Type != -1 )
	{
		lpObj->m_SuccessfulBlocking += Left->m_SuccessfulBlocking;
		lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].PlusSpecial(&lpObj->m_SuccessfulBlocking,AT_IMPROVE_BLOCKING);
	}

	// 0.96.40: full set. MG does not use a helm, so it counts from chest to boots; only sets 15 and 20
	// apply to it, and the missing helm counts as a +11 or higher piece.
	bool Success = true;
	int  i;

	if( lpObj->Class == CLASS_MAGUMSA )
	{
		for( i=EQUIPMENT_ARMOR; i<=EQUIPMENT_BOOTS; i++)
		{
			if( lpObj->pInventory[i].m_Type == -1 )
			{
				Success = false;
				break;
			}
		}
	}
	else
	{
		for( i=EQUIPMENT_HELM; i<=EQUIPMENT_BOOTS; i++)
		{
			if( lpObj->pInventory[i].m_Type == -1 )
			{
				Success = false;
				break;
			}
		}
	}

	int Level11Count = 0;	// pieces +11 or more
	int Level10Count = 0;	// +10 pieces

	if( Success )
	{
		int Type;

		if( lpObj->Class == CLASS_MAGUMSA )
		{
			Type = lpObj->pInventory[EQUIPMENT_ARMOR].m_Type%MAX_ITEM_INDEX;

			if( Type == 15 || Type == 20 )
			{
				Level11Count = 1;
				for( i=EQUIPMENT_ARMOR; i<=EQUIPMENT_BOOTS; i++)
				{
					if( Type != lpObj->pInventory[i].m_Type%MAX_ITEM_INDEX )
					{
						Success = false;
					}
					if( lpObj->pInventory[i].m_Level > 10 )
					{
						Level11Count++;
					}
					else if( lpObj->pInventory[i].m_Level == 10 )
					{
						Level10Count++;
					}
				}
			}
			else
			{
				Success = false;
			}
		}
		else
		{
			Type = lpObj->pInventory[EQUIPMENT_HELM].m_Type%MAX_ITEM_INDEX;

			for( i=EQUIPMENT_HELM; i<=EQUIPMENT_BOOTS; i++)
			{
				if( Type != lpObj->pInventory[i].m_Type%MAX_ITEM_INDEX )
				{
					Success = false;
				}
				if( lpObj->pInventory[i].m_Level > 10 )
				{
					Level11Count++;
				}
				else if( lpObj->pInventory[i].m_Level == 10 )
				{
					Level10Count++;
				}
			}
		}

		// 0.96.40: 10% of its own block (0.78.02 added m_Defense/10)
		if( Success )
		{
			lpObj->m_SuccessfulBlocking += lpObj->m_SuccessfulBlocking/10;
		}
	}

	//------------------------------------------------------------------------
	// Defense (0.96.40: DK agility/3, elf /10, the others /4)
	if(lpObj->Class == CLASS_ELF)
		lpObj->m_Defense  = lpObj->Dexterity/10;
	else if(lpObj->Class == CLASS_KNIGHT )
		lpObj->m_Defense  = lpObj->Dexterity/3;
	else
		lpObj->m_Defense  = lpObj->Dexterity/4;

	lpObj->m_Defense += lpObj->pInventory[EQUIPMENT_HELM ].ItemDefense();
	lpObj->m_Defense += lpObj->pInventory[EQUIPMENT_ARMOR].ItemDefense();
	lpObj->m_Defense += lpObj->pInventory[EQUIPMENT_PANTS].ItemDefense();
	lpObj->m_Defense += lpObj->pInventory[EQUIPMENT_GLOVES].ItemDefense();
	lpObj->m_Defense += lpObj->pInventory[EQUIPMENT_BOOTS ].ItemDefense();
	lpObj->m_Defense += lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].ItemDefense();
	lpObj->m_Defense += lpObj->pInventory[EQUIPMENT_WING].ItemDefense();

	// 0.96.40: full set with the five pieces at +10 or more gives 5%; all at +11 or more, 10%
	if( (Level11Count+Level10Count) >= 5 && Success )
	{
		if( Level11Count >= 5 )
			lpObj->m_Defense += lpObj->m_Defense/10;
		else
			lpObj->m_Defense += lpObj->m_Defense/20;
	}

	lpObj->m_Defense  = lpObj->m_Defense*10/20;

	if( lpObj->m_Change == 9 )	// 선더리치로 변신했다면.. 장거리 공격 가능 (기사에게 용이)
	{

	}
	else if( lpObj->m_Change == 41)	// 데스 카우로 변신했다면.. MAX HP + 20% 상승
	{
		lpObj->AddLife =  (int)(lpObj->MaxLife*20)/100;		// 20% 계산후 추가
		GCReFillSend(lpObj->m_Index, (WORD)(lpObj->MaxLife+lpObj->AddLife), 0xFE, 0);
	}

	// 0.96.40: the Angel gives 50 life
	if( lpObj->pInventory[EQUIPMENT_HELPER].m_Type == MAKE_ITEMNUM(13,0) )
	{
		lpObj->AddLife += 50;
	}

	// 0.96.40: life and mana of 2nd class wings
	int AddLife = 0;
	int AddMana = 0;

	lpObj->pInventory[EQUIPMENT_WING].PlusSpecial(&AddLife, AT_PLUS_WING_MAXLIFE);
	lpObj->pInventory[EQUIPMENT_WING].PlusSpecial(&AddMana, AT_PLUS_WING_MAXMANA);

	lpObj->AddLife += AddLife;
	lpObj->AddMana += AddMana;

	// 0.96.40: BP do Dinorant
	lpObj->AddBP = 0;
	if( lpObj->pInventory[EQUIPMENT_HELPER].m_Type == MAKE_ITEMNUM(13,3) )
	{
		lpObj->pInventory[EQUIPMENT_HELPER].PlusSpecial(&lpObj->AddBP, AT_IMPROVE_AG_MAX);
	}

	//------------------------------------------------------------------------
	// 저항력 계산
	CItem	*rItem[3];

	rItem[0] = &lpObj->pInventory[EQUIPMENT_RING_RIGHT];
	rItem[1] = &lpObj->pInventory[EQUIPMENT_RING_LEFT];
	rItem[2] = &lpObj->pInventory[EQUIPMENT_AMULET];

	lpObj->m_Resistance[RESISTANCE_POISON] = Max3(rItem[0]->m_Resistance[RESISTANCE_POISON], rItem[1]->m_Resistance[RESISTANCE_POISON],  rItem[2]->m_Resistance[RESISTANCE_POISON]);
	lpObj->m_Resistance[RESISTANCE_COLD]   = Max3(rItem[0]->m_Resistance[RESISTANCE_COLD],   rItem[1]->m_Resistance[RESISTANCE_COLD],    rItem[2]->m_Resistance[RESISTANCE_COLD]);
	lpObj->m_Resistance[RESISTANCE_THUNDER]= Max3(rItem[0]->m_Resistance[RESISTANCE_THUNDER],rItem[1]->m_Resistance[RESISTANCE_THUNDER], rItem[2]->m_Resistance[RESISTANCE_THUNDER]);
	lpObj->m_Resistance[RESISTANCE_FIRE]   = Max3(rItem[0]->m_Resistance[RESISTANCE_FIRE],   rItem[1]->m_Resistance[RESISTANCE_FIRE],    rItem[2]->m_Resistance[RESISTANCE_FIRE]);

	// 0.96.40: excellent options
	gObjExtItemApply(lpObj);

	//------------------------------------------------------------------------
	// NextExperince
	gObjNextExpCal(lpObj);

	// 0.96.40: arrow and bolt +1 give 3% + 1 damage, +2 give 5% + 1
	if( (Left->m_Type >= ITEM_BOW && Left->m_Type < ITEM_BOW+7) || Left->m_Type == ITEM_BOW+17 )
	{
		if( Right->m_Type == MAKE_ITEMNUM(4,15) && Right->m_Level == 1 )
		{
			lpObj->m_AttackDamageMinLeft += (WORD)(lpObj->m_AttackDamageMinLeft*0.03f+1.0f);
			lpObj->m_AttackDamageMaxLeft += (WORD)(lpObj->m_AttackDamageMaxLeft*0.03f+1.0f);
		}
		else if( Right->m_Type == MAKE_ITEMNUM(4,15) && Right->m_Level == 2 )
		{
			lpObj->m_AttackDamageMinLeft += (WORD)(lpObj->m_AttackDamageMinLeft*0.05f+1.0f);
			lpObj->m_AttackDamageMaxLeft += (WORD)(lpObj->m_AttackDamageMaxLeft*0.05f+1.0f);
		}
	}
	else if( (Right->m_Type >= ITEM_BOW+8 && Right->m_Type < ITEM_BOW+15) ||
			 (Right->m_Type >= ITEM_BOW+16 && Right->m_Type < ITEM_BOW+MAX_ITEM_INDEX) )
	{
		if( Left->m_Type == MAKE_ITEMNUM(4,7) && Left->m_Level == 1 )
		{
			lpObj->m_AttackDamageMinRight += (WORD)(lpObj->m_AttackDamageMinRight*0.03f+1.0f);
			lpObj->m_AttackDamageMaxRight += (WORD)(lpObj->m_AttackDamageMaxRight*0.03f+1.0f);
		}
		else if( Left->m_Type == MAKE_ITEMNUM(4,7) && Left->m_Level == 2 )
		{
			lpObj->m_AttackDamageMinRight += (WORD)(lpObj->m_AttackDamageMinRight*0.05f+1.0f);
			lpObj->m_AttackDamageMaxRight += (WORD)(lpObj->m_AttackDamageMaxRight*0.05f+1.0f);
		}
	}

	// 0.96.40: two one-handed weapons (groups 0 to 3) count 55% each, same or not, and the sum is done at the end
	if(lpObj->Class == CLASS_KNIGHT || lpObj->Class == CLASS_MAGUMSA )
	{
		if( (Right->m_Type != -1) && (Left->m_Type != -1) )
		{
			if(Right->m_Type >= 0 && Right->m_Type < ITEM_BOW && Left->m_Type >= 0 && Left->m_Type < ITEM_BOW)
			{
				lpObj->m_AttackDamageMinRight = lpObj->m_AttackDamageMinRight*55/100;
				lpObj->m_AttackDamageMaxRight = lpObj->m_AttackDamageMaxRight*55/100;
				lpObj->m_AttackDamageMinLeft  = lpObj->m_AttackDamageMinLeft *55/100;
				lpObj->m_AttackDamageMaxLeft  = lpObj->m_AttackDamageMaxLeft *55/100;
			}
		}
	}
}

// 0.96.40 (0x00453C40): applies the excellent options. Attack ones apply in both hands and on the necklace
// (shield excluded); defense ones, on armor pieces, pet and rings, and on the left-hand shield
// (6/0 to 6/15). Wings do not count, and at most 8 pieces. Then adjusts life and mana to the new cap
// and notifies the client.
void gObjExtItemApply(LPOBJECTSTRUCT lpObj)
{
	int n;
	int cnt;
	int maxn = 9;
	int item_num[10];
	int rightloop[3];
	int ExcItemCount = 0;

	rightloop[0] = EQUIPMENT_WEAPON_RIGHT;
	rightloop[1] = EQUIPMENT_WEAPON_LEFT;
	rightloop[2] = EQUIPMENT_AMULET;

	item_num[0] = EQUIPMENT_HELM;
	item_num[1] = EQUIPMENT_ARMOR;
	item_num[2] = EQUIPMENT_PANTS;
	item_num[3] = EQUIPMENT_GLOVES;
	item_num[4] = EQUIPMENT_BOOTS;
	item_num[5] = EQUIPMENT_WING;
	item_num[6] = EQUIPMENT_HELPER;
	item_num[7] = EQUIPMENT_RING_RIGHT;
	item_num[8] = EQUIPMENT_RING_LEFT;
	item_num[9] = EQUIPMENT_WEAPON_LEFT;

	for( cnt=0; cnt<3; cnt++)
	{
		n = rightloop[cnt];
		CItem *lpItem = &lpObj->pInventory[n];

		if( lpItem->m_Type >= ITEM_SHIELD && lpItem->m_Type < ITEM_HELM ) continue;
		if( lpItem->IsItem() != TRUE ) continue;
		if( lpItem->m_Durability == 0.0f ) continue;

		// cajado e o 13/12 somam no dano de magia
		BOOL bMagic = ( (lpItem->m_Type >= ITEM_STAFF && lpItem->m_Type < ITEM_SHIELD) || lpItem->m_Type == MAKE_ITEMNUM(13,12) );

		if( lpItem->IsExtAttackRate() )
		{
			if( bMagic )
			{
				lpObj->m_MagicDamageMax += lpObj->Level/20;
				lpObj->m_MagicDamageMin += lpObj->Level/20;
			}
			else
			{
				if( n == EQUIPMENT_WEAPON_RIGHT || n == EQUIPMENT_AMULET )
				{
					lpObj->m_AttackDamageMinRight += lpObj->Level/20;
					lpObj->m_AttackDamageMaxRight += lpObj->Level/20;
				}
				if( n == EQUIPMENT_WEAPON_LEFT || n == EQUIPMENT_AMULET )
				{
					lpObj->m_AttackDamageMinLeft += lpObj->Level/20;
					lpObj->m_AttackDamageMaxLeft += lpObj->Level/20;
				}
			}
		}

		if( lpItem->IsExtAttackRate2() )
		{
			if( bMagic )
			{
				lpObj->m_MagicDamageMax += (lpItem->IsExtAttackRate2()*lpObj->m_MagicDamageMax)/100;
				lpObj->m_MagicDamageMin += (lpItem->IsExtAttackRate2()*lpObj->m_MagicDamageMin)/100;
			}
			else
			{
				if( n == EQUIPMENT_WEAPON_RIGHT || n == EQUIPMENT_AMULET )
				{
					lpObj->m_AttackDamageMinRight += (lpItem->IsExtAttackRate2()*lpObj->m_AttackDamageMinRight)/100;
					lpObj->m_AttackDamageMaxRight += (lpItem->IsExtAttackRate2()*lpObj->m_AttackDamageMaxRight)/100;
				}
				if( n == EQUIPMENT_WEAPON_LEFT || n == EQUIPMENT_AMULET )
				{
					lpObj->m_AttackDamageMinLeft += (lpItem->IsExtAttackRate2()*lpObj->m_AttackDamageMinLeft)/100;
					lpObj->m_AttackDamageMaxLeft += (lpItem->IsExtAttackRate2()*lpObj->m_AttackDamageMaxLeft)/100;
				}
			}
		}

		lpObj->m_ExcelentDamage		+= lpItem->IsExtExcellentDamage();
		lpObj->m_AttackSpeed		+= lpItem->IsExtAttackSpeed();
		lpObj->m_MagicSpeed			+= lpItem->IsExtAttackSpeed();
		lpObj->MonsterDieGetLife	+= lpItem->IsExtMonsterDieLife();
		lpObj->MonsterDieGetMana	+= lpItem->IsExtMonsterDieMana();
	}

	if( lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].IsItem() == TRUE )
	{
		if( lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].m_Type >= ITEM_SHIELD && lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].m_Type < ITEM_SHIELD+16 )
		{
			maxn = 10;
		}
	}

	for( cnt=0; cnt<maxn; cnt++)
	{
		n = item_num[cnt];
		CItem *lpItem = &lpObj->pInventory[n];

		if( ExcItemCount >= 8 ) continue;
		if( lpItem->IsItem() != TRUE ) continue;
		if( lpItem->IsExtItem() == FALSE ) continue;
		if( lpItem->m_Durability == 0.0f ) continue;
		if( n == EQUIPMENT_WING ) continue;

		lpObj->AddLife				+= (short)(lpObj->MaxLife*lpItem->IsExtLifeAdd()/100);
		lpObj->AddMana				+= (short)(lpObj->MaxMana*lpItem->IsExtManaAdd()/100);
		lpObj->m_SuccessfulBlocking	+= (lpItem->IsExtDefenseSuccessfull()*lpObj->m_SuccessfulBlocking)/100;
		lpObj->MonsterDieGetMoney	+= lpItem->IsExtMonsterMoney();
		lpObj->DamageMinus			+= lpItem->IsExtDamageMinus();
		lpObj->DamageReflect		+= lpItem->IsExtDamageReflect();
		ExcItemCount++;
	}

	lpObj->AddLife += lpObj->m_SkillAddLife;

	if( lpObj->Life > (lpObj->MaxLife+lpObj->AddLife) )
	{
		lpObj->Life = lpObj->MaxLife+lpObj->AddLife;
		GCReFillSend(lpObj->m_Index, (WORD)lpObj->Life, 0xFF, 0);
	}
	GCReFillSend(lpObj->m_Index, (WORD)(lpObj->MaxLife+lpObj->AddLife), 0xFE, 0);
	GCManaSend(lpObj->m_Index, (short)(lpObj->MaxMana+lpObj->AddMana), 0xFE, 0, (WORD)(lpObj->MaxBP+lpObj->AddBP));

	if( lpObj->Mana > (lpObj->MaxMana+lpObj->AddMana) )
	{
		lpObj->Mana = lpObj->MaxMana+lpObj->AddMana;
		GCManaSend(lpObj->m_Index, (short)lpObj->Mana, 0xFF, 0, (WORD)lpObj->BP);
	}
}

void gObjNextExpCal(LPOBJECTSTRUCT lpObj)
{
	lpObj->NextExp = gLevelExperience[lpObj->Level];
}

void gObjMonsterExpDivision(LPOBJECTSTRUCT lpMonObj, LPOBJECTSTRUCT lpObj, int AttackDamage, int MSBFlag)
{
	int tObjNum;
	int exp;
	LPOBJECTSTRUCT lpTargetObj;
	
	gObjMonsterHitDamageUserDel(lpMonObj);

	lpMonObj->Money = 0;
	for( int n=0; n<MAX_HITDAMAGE; n++)
	{
		if( lpMonObj->sHD[n].number >= 0 )
		{
			tObjNum = lpMonObj->sHD[n].number;
			lpTargetObj = &gObj[tObjNum];

			// 때렸으면..
			if( lpMonObj->sHD[n].HitDamage > 0 )
			{
				exp = gObjMonsterExpSingle(lpTargetObj, lpMonObj, lpMonObj->sHD[n].HitDamage, (int)lpMonObj->MaxLife);
				if( exp > 0 )
				{
					if( lpTargetObj->m_Index == lpObj->m_Index )	// 마지막 때린애면..
					{
						GCKillPlayerExpSend(lpTargetObj->m_Index, lpMonObj->m_Index, exp, AttackDamage, MSBFlag);
					}
					else GCKillPlayerExpSend(lpTargetObj->m_Index, lpMonObj->m_Index, exp, 0, MSBFlag);
					lpMonObj->Money += exp;
				}
			}
		}
	}
}

// 몬스터 일때 경험치를 분배한다.
// lpObj		: 사용자
// lpTargetobj  : 몬스터
// AttackDamage : 마지막 데미지 값
// MSBFlag		: 최상위 비트 세팅할것인지... 세팅되면 읔~(딜레이주기) 하기..^^
int gObjMonsterExpSingle(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int dmg, int tot_dmg)
{
	// 0.96.40 (0x00467970): in Devil Square (map 9) the event's math applies
	if( lpObj->MapNumber == 9 )
	{
		return g_DevilSquare.gObjMonsterExpSingle(lpObj, lpTargetObj, dmg, tot_dmg);
	}

	int exp, maxexp=0;
	int level = ((lpTargetObj->Level+10)*lpTargetObj->Level)/4;
	
	// 자신의 레벨보다 10 작으면 깎이기 시작해서..
	if( (lpTargetObj->Level+10) < lpObj->Level )
	{
		level =  level * (lpTargetObj->Level+10) / lpObj->Level;
	}
	// 0.96.40 (0x00467A13): monsters of level 65 and up yield more
	if( lpTargetObj->Level >= 65 )
	{
		level += (lpTargetObj->Level-64)*(lpTargetObj->Level/4);
	}
	if( level > 0 ) 
	{
		// 50%를 랜덤 하게 추가
		maxexp = level/2;
	}
	else level = 0;
	
	if( maxexp < 1 ) {
		exp = level;
	}
	else exp = level+(rand()%maxexp);
	
	exp = (dmg*exp)/tot_dmg;

	// 0.96.40 (0x00467A94): on maps 11 to 16 it is 60%. On map 9 the math is Devil Square's
	// (0x00430970), called at the start.
	if( lpObj->MapNumber >= 11 && lpObj->MapNumber <= 16 )
	{
		exp = exp*60/100;
	}

	int mymaxexp = gLevelExperience[lpObj->Level];
	// 자신의 경험치 최대값보다 크면..
	if( exp > mymaxexp ) exp = mymaxexp;

	exp = (int)((float)exp*gAddExperience);

	//LogAdd("획득 : [%s][%s] [%s] %d (%d / %d:%d)", lpObj->AccountID, lpObj->Name, lpTargetObj->Name, exp, lpObj->MapNumber, lpObj->X, lpObj->Y);

	if( exp > 0 ) 
	{
		if( lpObj->Type == OBJTYPE_CHARACTER )
		{
			lpObj->Experience += exp;			

			gObjLevelUp(lpObj, exp);
		}
	}
	return exp;
}

//----------------------------------------------------------------------------
// 0.96.40 (0x0045C040): max BP from stats, by class. Constants from 0x0050AF18 (0.2),
// 0x0050D100 (0.3), 0x0050D0F0 (0.15), 0x0050CEA8 (1.0) and 0x0050D0E0 (0.25).
//----------------------------------------------------------------------------
void gObjSetBP(int aIndex)
{
	int Strength  = gObj[aIndex].Strength;
	int Dexterity = gObj[aIndex].Dexterity;
	int Vitality  = gObj[aIndex].Vitality;
	int Energy    = gObj[aIndex].Energy;

	switch( gObj[aIndex].Class )
	{
	case CLASS_WIZARD :
		gObj[aIndex].MaxBP = (int)(Strength*0.2 + Dexterity*0.3 + Vitality*0.3 + Energy*0.2);
		break;
	case CLASS_KNIGHT :
		gObj[aIndex].MaxBP = (int)(Strength*0.15 + Dexterity*0.2 + Vitality*0.3 + Energy*1.0);
		break;
	case CLASS_ELF :
		gObj[aIndex].MaxBP = (int)(Strength*0.3 + Dexterity*0.2 + Vitality*0.3 + Energy*0.2);
		break;
	case CLASS_MAGUMSA :
		gObj[aIndex].MaxBP = (int)(Strength*0.2 + Dexterity*0.25 + Vitality*0.3 + Energy*0.15);
		break;
	}
}

//----------------------------------------------------------------------------
// 0.96.40 (0x0047DED0): m_MaxLifePower by level and vitality.
//----------------------------------------------------------------------------
void gObjCalcMaxLifePower(int aIndex)
{
	switch( gObj[aIndex].Class )
	{
	case CLASS_WIZARD :
		gObj[aIndex].m_MaxLifePower = gObj[aIndex].Level + gObj[aIndex].Vitality + 110;
		break;
	case CLASS_KNIGHT :
		gObj[aIndex].m_MaxLifePower = gObj[aIndex].Level*2 + gObj[aIndex].Vitality + 60;
		break;
	case CLASS_ELF :
		gObj[aIndex].m_MaxLifePower = gObj[aIndex].Level + gObj[aIndex].Vitality + 80;
		break;
	case CLASS_MAGUMSA :
		gObj[aIndex].m_MaxLifePower = gObj[aIndex].Level + gObj[aIndex].Vitality + 110;
		break;
	default :
		gObj[aIndex].m_MaxLifePower = 0;
		break;
	}
}

//----------------------------------------------------------------------------
// 0.96.40 (0x0047D2F0): fruit points already used and the level's maximum.
// Below level 6 the binary zeroes both and continues the math anyway (no return).
// Quest state is read directly from m_Quest, like the binary's GetQuestState (0x0043CDE0):
// 2 bits per quest, value 2 = completed.
//----------------------------------------------------------------------------
void gObjGetStatPointState(int aIndex, short & AddPoint, short & MaxAddPoint)
{
	if( gObj[aIndex].Level <= 5 )
	{
		AddPoint    = 0;
		MaxAddPoint = 0;
	}

	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	int total_point = lpObj->Strength+lpObj->Dexterity+lpObj->Vitality+lpObj->Energy+lpObj->LevelUpPoint;
	int ori_point;

	if( lpObj->Class == CLASS_MAGUMSA )
		ori_point = DCInfo.GetDefPoint(lpObj->Class)+((lpObj->Level-1)*7);
	else
		ori_point = DCInfo.GetDefPoint(lpObj->Class)+((lpObj->Level-1)*5);

	// 0.96.40 (0x0047D3DD and 0x0047D3FB): via CQuestInfo::GetQuestState
	if( g_QuestInfo.GetQuestState(lpObj, 0) == 2 )	// quest 0 completed
	{
		ori_point += 10;
	}
	if( g_QuestInfo.GetQuestState(lpObj, 1) == 2 )	// quest 1 completed
	{
		ori_point += 10;
	}

	AddPoint    = (short)(total_point - ori_point);
	MaxAddPoint = (short)gStatMng.GetMaxStat(lpObj->Level, lpObj->Class);
}
