//----------------------------------------------------------------------------
// GAME SERVER - USERMAGIC.CPP
// Split from user.cpp in T04: skills and magic list (T40). Functions moved unchanged.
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
#include "BloodCastle.h"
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


// Globais definidos no user.cpp (T04).
extern int skillSuccess;


// 0.96.40: o gObjSkillUsed e as gObjSkillDefense, gObjSkillAttack e gObjSkillHealing viraram o
// CObjUseSkill (ObjUseSkill.cpp).

// 변신 마법 사용
BOOL gObjChangeUse(LPOBJECTSTRUCT lpObj)
{
	int skill_level = -1;
	if( lpObj->Type != OBJTYPE_CHARACTER) return FALSE;
			
	if( lpObj->pInventory[EQUIPMENT_RING_RIGHT].IsItem() == TRUE )
	{
		if( lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Type == MAKE_ITEMNUM(13,10) )
		{			
			if( lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Durability < 1 )
			{
				skill_level = -1;
			}
			else skill_level = lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Level;
		}
	}
	if( (lpObj->pInventory[EQUIPMENT_RING_LEFT].IsItem() == TRUE) && skill_level == -1 )
	{
		if( lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Type == MAKE_ITEMNUM(13,10) )
		{
			if( lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Durability < 1 )
			{
				skill_level = -1;
			}
			else skill_level = lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Level;

		}		
	}
	if( skill_level > 7 ) return FALSE;

	int change=-1;
	switch( skill_level )
	{
	case 0 :  change = 2;	break;
	case 1 :  change = 7;	break;
	case 2 :  change = 14;	break;
	case 3 :  change = 8;	break;
	case 4 :  change = 9;	break;
	case 5 :  change = 33;	break;	// 0.96.40 (0x00458CC5): 33, not 41 (that was the 0.78.02 value and is the S5.4 one)
	default : change = -1; break;
	}

	if( lpObj->m_Change >= 0 && lpObj->m_Change == change) return FALSE;
	if( lpObj->m_Change == 41 && change != 41 ) 
	{
		lpObj->AddLife =  0;
		GCReFillSend(lpObj->m_Index, (WORD)(lpObj->Life), 0xFF, 0);
		GCReFillSend(lpObj->m_Index, (WORD)(lpObj->MaxLife+lpObj->AddLife), 0xFE, 0);
	}
		 
	lpObj->m_Change = change;	
	gObjViewportListProtocolCreate(lpObj);

	return TRUE;
}

// 변신반지를 착용하고 있다면 내구력을 감소시킨다.
void gObjChangeDurProc(LPOBJECTSTRUCT lpObj)
{
	if( lpObj->pInventory[EQUIPMENT_RING_RIGHT].IsItem() == TRUE )
	{
		if( lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Type == MAKE_ITEMNUM(13,10) )
		{
			int dur = (int)lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Durability;
			lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Durability -= (float)0.02;
			
			if( dur > (int)lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Durability ) 
			{
				if( lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Durability < 1 ) 
					lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Durability = 0;

				BYTE send_dur = (BYTE)lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Durability;
				GCItemDurSend(lpObj->m_Index, EQUIPMENT_RING_RIGHT, send_dur, 0);
				if( send_dur == 0 ) 
				{
					gObjChangeUse(lpObj);
					LogAddTD(lMsg.Get(544), lpObj->AccountID, lpObj->Name, lpObj->pInventory[EQUIPMENT_RING_RIGHT].GetName(), lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Level, send_dur);
					lpObj->pInventory[EQUIPMENT_RING_RIGHT].Clear();
					GCInventoryItemDeleteSend(lpObj->m_Index, EQUIPMENT_RING_RIGHT, 0);
				}
			}
			return;
		}
	}
	if( lpObj->pInventory[EQUIPMENT_RING_LEFT].IsItem() == TRUE )
	{
		if( lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Type == MAKE_ITEMNUM(13,10) )
		{
			int dur = (int)lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Durability;
			lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Durability -= (float)0.02;
			if( dur > (int)lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Durability ) 
			{
				if( lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Durability < 1 )
					lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Durability = 0;

				BYTE send_dur = (BYTE)lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Durability;
				GCItemDurSend(lpObj->m_Index, EQUIPMENT_RING_LEFT, (BYTE)send_dur, 0);
				if( send_dur == 0 ) 
				{
					gObjChangeUse(lpObj);
					LogAddTD(lMsg.Get(544), lpObj->AccountID, lpObj->Name, lpObj->pInventory[EQUIPMENT_RING_RIGHT].GetName(), lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Level, send_dur);
					lpObj->pInventory[EQUIPMENT_RING_LEFT].Clear();
					GCInventoryItemDeleteSend(lpObj->m_Index, EQUIPMENT_RING_LEFT, 0);
				}
			}
			return;
		}
	}
}


// 날개를 착용하고 있다면 내구력을 감소시킨다.
void gObjWingDurProc(LPOBJECTSTRUCT lpObj)
{
	BYTE send_dur=0;

	// 이번 버젼에서는 내구력 안 닳게..
	return;

	if( lpObj->pInventory[EQUIPMENT_WING].IsItem() == TRUE )
	{	
		int dur = (int)lpObj->pInventory[EQUIPMENT_WING].m_Durability;
			lpObj->pInventory[EQUIPMENT_WING].m_Durability -= (float)0.0002;
			
			if( dur > (int)lpObj->pInventory[EQUIPMENT_WING].m_Durability ) 
			{
				if( lpObj->pInventory[EQUIPMENT_WING].m_Durability < 1 ) 
					lpObj->pInventory[EQUIPMENT_WING].m_Durability = 0;

				send_dur = (BYTE)lpObj->pInventory[EQUIPMENT_WING].m_Durability;
				GCItemDurSend(lpObj->m_Index, EQUIPMENT_WING, send_dur, 0);
				if( send_dur == 0 ) 
				{
					LogAddTD(lMsg.Get(544), lpObj->AccountID, lpObj->Name, lpObj->pInventory[EQUIPMENT_WING].GetName(), lpObj->pInventory[EQUIPMENT_WING].m_Level, send_dur);
					lpObj->pInventory[EQUIPMENT_WING].Clear();
					GCInventoryItemDeleteSend(lpObj->m_Index, EQUIPMENT_WING, 0);
				}
			}
			//LogAdd("날개 내구력 %f",lpObj->pInventory[EQUIPMENT_WING].m_Durability);
			return;
	}
}


// 0.96.40 (0x00466130): wear per second, called by gObjSecondProc for every player in
// game. The transformation ring wears every second; every 10 seconds the wing wears and, outside the
// safe zone, both rings and the pendant (except the transformation ring). While the item does not
// lose 1, DurabilityDown returns the durability, so the notice goes out every 10 seconds for
// every item with durability. S5.4 name.
void gObjSecondDurDown(LPOBJECTSTRUCT lpObj)
{
	lpObj->m_TimeCount++;

	int		ret = 0;
	BOOL	reCalCharacter = FALSE;

	if( lpObj->m_Change >= 0 ) gObjChangeDurProc(lpObj);

	BYTE attr = MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y);

	if( (lpObj->m_TimeCount%10) != 0 )
	{
		return;
	}

	if( lpObj->pInventory[EQUIPMENT_WING].IsItem() == TRUE )
	{
		ret = lpObj->pInventory[EQUIPMENT_WING].DurabilityDown(1, lpObj->m_Index);
		if( ret )
		{
			GCItemDurSend2(lpObj->m_Index, EQUIPMENT_WING, (BYTE)lpObj->pInventory[EQUIPMENT_WING].m_Durability, 0);
		}
		if( ret == 2 )
		{
			reCalCharacter = TRUE;
		}
	}

	if( !(attr&0x01) )
	{
		int item_num[3] = { EQUIPMENT_RING_RIGHT, EQUIPMENT_RING_LEFT, EQUIPMENT_AMULET };

		for( int n=0; n<3; n++)
		{
			CItem	*DurItem = &lpObj->pInventory[item_num[n]];

			if( DurItem->IsItem() == TRUE && DurItem->m_Type != MAKE_ITEMNUM(13,10) )
			{
				ret = DurItem->DurabilityDown(1, lpObj->m_Index);
				if( ret )
				{
					GCItemDurSend2(lpObj->m_Index, item_num[n], (BYTE)DurItem->m_Durability, 0);
				}
				if( ret == 2 )
				{
					reCalCharacter = TRUE;
				}
			}
		}
	}

	if( reCalCharacter )
	{
		gObjCalCharacter(lpObj->m_Index);
	}
}


// 스킬 사용시 처리
// 0.96.40 (0x00476E00): besides elf attack and defense, m_SkillAttack2, mana shield,
// knight life, skill 51 (target held) and 55 (reduced defense) expire here; monster 77
// toggles the shield every 6 seconds. The bits cleared in attack (0xF7) and defense (0xFB)
// are swapped in the binary, as they already were in 0.78.02.
void gObjSkillUseProc(LPOBJECTSTRUCT lpObj)
{
	if( lpObj->m_SkillAttackTime > 0 )
	{
		lpObj->m_SkillAttackTime--;
		if( lpObj->m_SkillAttackTime == 0 )
		{
			lpObj->m_SkillAttack = 0;
			lpObj->m_ViewSkillState &= 0xF7;
			GCMagicCancelSend(lpObj, AT_SKILL_ATTACK);
		}
	}

	if( lpObj->m_SkillAttackTime2 > 0 )
	{
		lpObj->m_SkillAttackTime2--;
		if( lpObj->m_SkillAttackTime2 <= 0 )
		{
			lpObj->m_SkillAttack2 = 0;
			lpObj->m_SkillAttackTime2 = 0;
		}
	}

	if( lpObj->m_SkillDefenseTime > 0 )
	{
		lpObj->m_SkillDefenseTime--;
		if( lpObj->m_SkillDefenseTime == 0 )
		{
			lpObj->m_SkillDefense = 0;
			lpObj->m_ViewSkillState &= 0xFB;
			GCMagicCancelSend(lpObj, AT_SKILL_DEFENSE);
		}
	}

	if( lpObj->m_WizardSkillDefenseTime > 0 )
	{
		lpObj->m_WizardSkillDefenseTime--;
		if( lpObj->m_WizardSkillDefenseTime == 0 )
		{
			lpObj->m_WizardSkillDefense = 0;
			GCMagicCancelSend(lpObj, 16);
		}
	}

	if( lpObj->m_SkillAddLifeTime > 0 )
	{
		lpObj->m_SkillAddLifeTime--;
		if( lpObj->m_SkillAddLifeTime == 0 )
		{
			lpObj->AddLife -= (short)lpObj->m_SkillAddLife;
			if( lpObj->AddLife < 0 ) lpObj->AddLife = 0;
			GCReFillSend(lpObj->m_Index, (WORD)(lpObj->MaxLife+lpObj->AddLife), 0xFE, 0);

			if( lpObj->Life > (lpObj->MaxLife+lpObj->AddLife) )
			{
				lpObj->Life = (lpObj->MaxLife+lpObj->AddLife);
				GCReFillSend(lpObj->m_Index, (WORD)lpObj->Life, 0xFF, 0);
			}
			lpObj->m_SkillAddLife = 0;
			lpObj->m_ViewSkillState &= 0xEF;
			GCMagicCancelSend(lpObj, 48);
		}
	}

	if( lpObj->m_SkillHardenTime > 0 )
	{
		lpObj->m_SkillHardenTime--;
		if( lpObj->m_SkillHardenTime <= 0 )
		{
			lpObj->m_SkillHarden = 0;
			lpObj->m_ViewSkillState &= 0xDF;
			GCMagicCancelSend(lpObj, 51);
		}
	}

	if( lpObj->m_SkillMagumReduceDefenseTime > 0 )
	{
		lpObj->m_SkillMagumReduceDefenseTime--;
		if( lpObj->m_SkillMagumReduceDefenseTime == 0 )
		{
			lpObj->m_SkillMagumReduceDefense = 0;
			lpObj->m_ViewSkillState &= 0xBF;
			GCMagicCancelSend(lpObj, 55);
		}
	}

	if( lpObj->Class == 77 )
	{
		lpObj->m_SkyBossMonSheildTime++;
		if( lpObj->m_SkyBossMonSheildTime > 5 )
		{
			lpObj->m_SkyBossMonSheildTime = 0;
			if( lpObj->m_SkyBossMonSheild == 0 )
			{
				lpObj->m_SkyBossMonSheild = 1;
				lpObj->m_ViewSkillState |= 0x80;
				GCMagicAttackNumberSend(lpObj, 16, lpObj->m_Index, TRUE);
			}
			else
			{
				lpObj->m_SkyBossMonSheild = 0;
				lpObj->m_ViewSkillState &= 0x7F;
				GCMagicCancelSend(lpObj, 16);
			}
		}
	}

	if( lpObj->m_SkillNumber < 1 ) return;

	if( lpObj->m_SkillNumber ==  AT_SKILL_BLOCKING )
	{
		if( GetTickCount() > lpObj->m_SkillTime)
		{
			lpObj->m_SkillNumber = 0;
		}
	}
}

// 1초에 한번씩 호출된다.
// 스킬이나 마법으로 당했을때 처리
void gObjSkillBeAttackProc(LPOBJECTSTRUCT lpObj)
{
	int ad;

	if( lpObj->m_PoisonBeattackCount > 0)	// 중독 공격을 당했으면 
	{
		//lpObj->m_ViewState = 4;
		lpObj->m_PoisonBeattackCount--;
		if( (lpObj->m_PoisonBeattackCount%3) == 0 )
		{
			if( lpObj->Life > 0 )
			{
				ad = (int)((lpObj->Life*3)/100);
			}
			else ad = 1;
			if( ad < 0 ) ad = 0;
			lpObj->Life -= ad;
			if( lpObj->Life < 0 ) lpObj->Life = 0;

			if( lpObj->lpAttackObj != NULL )
				gObjLifeCheck(lpObj, lpObj->lpAttackObj, ad, 1, 0);

			// 시간이 지나면 해지한다.
			if( lpObj->m_PoisonBeattackCount == 0 )
			{
				lpObj->lpAttackObj = NULL;
				lpObj->m_ViewSkillState &= 0xFE; //	1번째 비트
				lpObj->m_ViewState = 0;
				GCMagicCancelSend(lpObj, AT_SKILL_POISON);
			}
		}
	}
	else if( lpObj->m_ColdBeattackCount > 0 ) // 느려지는 공격을 받았다..
	{
		//lpObj->m_ViewState = 5;
		lpObj->m_ColdBeattackCount--;

		// 시간이 지나면 해지한다.
		if( lpObj->m_ColdBeattackCount == 0 )
		{
			lpObj->lpAttackObj = NULL;
			lpObj->DelayActionTime = 0;
			lpObj->DelayLevel = 0;
			lpObj->m_ViewSkillState &= 0xFD; //	1번째 비트
			lpObj->m_ViewState = 0;
			GCMagicCancelSend(lpObj, AT_SKILL_SLOW);			
		}
	}
}

// 0.96.40 (0x0047C3F0): the teleport destination must be within 8 tiles, on a map below 17,
// on a tile with no attribute at all, and the teleporter cannot be in a safe zone.
BOOL gObjCheckTeleportArea(int aIndex, BYTE x, BYTE y)
{
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	if( x < lpObj->X-8 || x > lpObj->X+8 || y < lpObj->Y-8 || y > lpObj->Y+8 )
	{
		return FALSE;
	}
	if( lpObj->MapNumber > 16 ) return FALSE;

	BYTE attr = MapC[lpObj->MapNumber].GetAttr(x, y);
	if( attr ) return FALSE;

	attr = MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y);
	if( attr&1 ) return FALSE;

	// SECURITY FIX (2026-12-02): the Blood Castle limits of PMoveProc also apply to the Teleport skill
	// (8 cells could jump the entrance line before the start or the castle door).
	if( CHECK_BLOODCASTLE(lpObj->MapNumber) )
	{
		int iBridge = lpObj->MapNumber-MAP_INDEX_BLOODCASTLE1;
		switch( g_BloodCastle.GetCurrentState(iBridge) )
		{
		case BLOODCASTLE_STATE_CLOSED :
			if( y > 15 ) return FALSE;
			break;
		case BLOODCASTLE_STATE_PLAYING :
			if( y > 15 && !g_BloodCastle.CheckPlayStart(iBridge) ) return FALSE;
			if( y > 76 && g_BloodCastle.m_BridgeData[iBridge].m_bCASTLE_DOOR_LIVE ) return FALSE;
			break;
		}
	}

	return TRUE;
}

// 공간이동을 사용했을때 
void gObjTeleportMagicUse(int aIndex, BYTE x, BYTE y)
{
	LPOBJECTSTRUCT lpObj;
	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	if( lpObj->Teleport ) return;

	lpObj->TeleportTime = GetTickCount();
	lpObj->PathCount	= 0;
	//lpObj->m_State		= OBJST_DELCMD;
	lpObj->Teleport     = 1;
	lpObj->m_StateSub   = 1;
	lpObj->m_ViewState  = 1;
	lpObj->X			= x;
	lpObj->Y			= y;
	lpObj->TX			= x;
	lpObj->TY			= y;
	MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
	MapC[lpObj->MapNumber].SetStandAttr(lpObj->TX, lpObj->TY);
	lpObj->m_OldX		= lpObj->TX;
	lpObj->m_OldY		= lpObj->TY;
	//LogAddC(LOGC_RED,"순간이동 시작 %s %d", lpObj->Name, __LINE__);

	gObjViewportListProtocolDestroy(lpObj);

	/*
	int tObjNum;
	for( int n=0; n<MAXVIEWPORTOBJECT; n++)
	{
		// 내 뷰포트의 오브젝트들..
		if( (lpObj->VpPlayer[n].state == STVP_CREATE ||
			lpObj->VpPlayer[n].state == STVP_PLAYING)) 
		{
			tObjNum = lpObj->VpPlayer[n].number;
			gObjViewportListDestroy(tObjNum);
		}
	}
	*/
}

// 유저의 마법중 사용하고자 하는 마법을 얻는다.
CMagicInf *gObjGetMagic(LPOBJECTSTRUCT lpObj, int mIndex)
{
	if( mIndex < 0 || mIndex > MAX_MAGIC-1 )
	{
		LogAdd(lMsg.Get(546), __FILE__, __LINE__);
		return NULL;
	}
	
//	if( lpObj->Type != OBJTYPE_CHARACTER ) return NULL;

	/*
	if( lpObj->m_Change >= 0 )
	{
		if( lpObj->m_Change == 9 && mIndex == 2 )	
		{
			return &DefMagicInf[3];
		}
	}
	*/
	if( lpObj->Magic[mIndex].IsMagic() == FALSE ) return NULL;
	
	/*reqeng = MagicDamageC.SkillGetRequireEnergy(lpObj->Magic[mIndex].m_Skill);
	if( reqeng < 0 ) return NULL;
	if( lpObj->Energy < reqeng ) return NULL;
	*/	
	return (CMagicInf*)(&lpObj->Magic[mIndex]);
}

// 유저의 마법중 사용하고자 하는 마법을 얻는다.
CMagicInf *gObjGetMagicSearch(LPOBJECTSTRUCT lpObj, BYTE skillnumber)
{
	/*int reqeng = MagicDamageC.SkillGetRequireEnergy(skillnumber);
	if( reqeng < 0 ) return NULL;

	if( lpObj->Energy < reqeng ) return NULL;
	*/

	for( int n=0; n<MAX_MAGIC; n++)
	{
		if( lpObj->Magic[n].IsMagic() == TRUE )
		{
			if( lpObj->Magic[n].m_Skill == skillnumber )
			{
				return (CMagicInf*)&lpObj->Magic[n];
			}
		}
	}	
	return NULL;
}


// 마나를 사용한다. 
int gObjMagicManaUse(LPOBJECTSTRUCT lpObj, CMagicInf *lpMagic)
{
	float mana = lpObj->Mana;
	
	// 몬스터는 MP를 깎지 않는다.
	if( lpObj->Type != OBJTYPE_CHARACTER ) return 0;
	if( lpMagic == NULL ) return FALSE;

	mana -= MagicDamageC.SkillGetMana(lpMagic->m_Skill);
	
	// 마나가 없어 사용할 수 없다면 그냥 리턴
	if( mana < 0 ) return -1;

	return (int)mana;
}

// 0.96.40 (0x00478BD0): AG left after the skill; -1 if not enough. Monsters do not spend it.
int gObjMagicBPUse(LPOBJECTSTRUCT lpObj, CMagicInf *lpMagic)
{
	int bp = lpObj->BP;

	if( lpObj->Type != OBJTYPE_CHARACTER ) return 0;
	if( lpMagic == NULL ) return 0;

	bp -= MagicDamageC.SkillGetBP(lpMagic->m_Skill);

	if( bp < 0 ) return -1;

	return bp;
}

// 특정 위치에 마법 공격을 했다.
BOOL gObjPosMagicAttack(LPOBJECTSTRUCT lpObj, CMagicInf *lpMagic, BYTE x, BYTE y)
{
	int tObjNum;
	int dis;
	int tx, ty;
	int MagicDistance=3;
	BYTE sbuf[256];
	int lOfs=0;
	BYTE MagicNumber = lpMagic->m_Skill;

	//위치 마법에 대한 범위를 설정한다.
	switch( MagicNumber )
	{
	case AT_SKILL_EVIL : MagicDistance = 3; break;
	default : MagicDistance = 3; break;
	}

	PMSG_POSMAGIC_COUNT		pCount;
	PMSG_POSMAGIC_RESULT	pResult;

	lOfs = sizeof(pCount);

	pCount.h.c          = PMHC_BYTE;
	pCount.h.headcode   = 0x1A;
	pCount.h.size       = 0;
	pCount.MapX			= x;
	pCount.MapY			= y;
	pCount.MagicNumber	= MagicNumber;
	pCount.NumberH		= HIBYTE(lpObj->m_Index);
	pCount.NumberL		= LOBYTE(lpObj->m_Index);
	pCount.Count		= 0;

	int MVL = MAXVIEWPORTOBJECT;
	if( lpObj->Type == OBJTYPE_MONSTER ) MVL = MAX_MONVIEWPORTOBJECT;

	for(int n=0; n<MVL; n++)
	{
		if( lpObj->VpPlayer[n].state )
		{
			tObjNum = lpObj->VpPlayer[n].number;
			if( tObjNum >= 0 )
			{
				if( gObj[tObjNum].Live )	// 유저가 할당되어 있다면..
				{
					tx = lpObj->X-gObj[tObjNum].X;
					ty = lpObj->Y-gObj[tObjNum].Y;
					dis = (int)sqrt((double)((tx*tx)+(ty*ty)));
					
					if( dis <= MagicDistance )	// 마법 위치에 존재하면
					{
						if( gObjAttack(lpObj, &gObj[tObjNum], lpMagic, 0, 0) == TRUE)
						{
							pResult.NumberH = HIBYTE(tObjNum);
							pResult.NumberL = LOBYTE(tObjNum);
							memcpy(sbuf+lOfs, &pResult, sizeof(pResult));
							pCount.Count++;
							lOfs += sizeof(pResult);
							if( lOfs > 250 ) 
							{
								LogAdd(lMsg.Get(547), __FILE__, __LINE__);
								return FALSE;
							}
						}
					}
				}
			}
		}
	}
	pCount.h.size = (BYTE)lOfs;
	memcpy(sbuf, &pCount, sizeof(pCount));	

	if( lpObj->Type == OBJTYPE_CHARACTER )
		DataSend(lpObj->m_Index, sbuf, lOfs);

	MsgSendV2(lpObj, sbuf, lOfs);
	/*
	for( n=0; n<MAXVIEWPORTOBJECT; n++ )
	{
		if( lpObj->VpPlayer2[n].type == OBJTYPE_CHARACTER )
		{
			if( lpObj->VpPlayer2[n].state != OBJST_NONE &&
				lpObj->VpPlayer[n].state != OBJST_DIED &&
				lpObj->VpPlayer[n].state != OBJST_DIECMD )
			{
				DataSend(lpObj->VpPlayer2[n].number, (char*)sbuf, lOfs);
			}
		}
	}
	*/
	return TRUE;
}

extern int g_EnergyCheckOff;

// 마법을 추가한다.
int gObjMagicAdd(LPOBJECTSTRUCT lpObj, BYTE Type, BYTE Index, BYTE Level, BYTE & SkillNumber)
{
	int skill=-1;
	int n;
		
	int reqeng;

	skill = GetSkillNumberInex(Type, Index, Level);
	if( skill < 0 ) {
		LogAdd(lMsg.Get(548));
		return -1;
	}
	// 0.96.40 (0x00479050): energy is only checked with the switch on, and the class carries ChangeUP
	if( g_EnergyCheckOff == 1 )
	{
		reqeng = MagicDamageC.SkillGetRequireEnergy(skill);
		if( reqeng < 0 ) 
		{
			LogAdd(lMsg.Get(549));
			return -1;
		}
		if( lpObj->Energy < reqeng ) 
		{
			LogAdd(lMsg.Get(549));
			return -1;
		}
	}
	if( MagicDamageC.SkillGetRequireClass(lpObj->Class, lpObj->ChangeUP, skill) < 1 ) 
	{
		LogAdd(lMsg.Get(550));
		return -1;
	}
	
	// 같은 마법이 있는지 검색해서 같은 마법은 등록이 안되게 한다.
	for( n=0; n<MAX_MAGIC; n++)
	{
		if( lpObj->Magic[n].IsMagic() == TRUE )
		{
			skill = GetSkillNumberInex(Type, Index, Level);
			if( skill < 0 ) 
			{
				LogAdd(lMsg.Get(551),__FILE__, __LINE__);
				return -1;
			}
			else {
				if( lpObj->Magic[n].m_Skill == skill )
				{
					LogAdd(lMsg.Get(552));
					return -1;
				}
			}
		}
	}
	skill = -1;
	for( n=0; n<MAX_MAGIC; n++)
	{
		if( lpObj->Magic[n].IsMagic() == FALSE )
		{
			skill = lpObj->Magic[n].Set(Type, Index, Level);
			if( skill < 0 ) 
			{
				LogAdd(lMsg.Get(553),__FILE__, __LINE__);
				return -1;
			}			
			lpObj->MagicCount++;
			SkillNumber = (BYTE)skill;
			return n;
		}
	}

	LogAdd(lMsg.Get(554), __FILE__, __LINE__);
	return -1;
}

int gObjMagicDel(LPOBJECTSTRUCT lpObj, BYTE aSkill, BYTE Level)
{
	int n;

	for( n=0; n<MAX_MAGIC; n++)
	{
		if( lpObj->Magic[n].IsMagic() == TRUE )
		{
			if( lpObj->Magic[n].m_Skill == aSkill )
			{
				lpObj->Magic[n].Clear();				
				//LogAdd("스킬삭제");
				return n;
			}
		}
	}
	return -1;
}

// 마법을 추가한다.
// 0.96.40: energy check switch of gObjMagicAdd (0x005133EC, starts at 1).
// The name is the S5.4 one; despite it, 1 = check.
int g_EnergyCheckOff = 1;

// 0x00479030
void gObjMagicAddEnergyCheckOnOff(int flag)
{
	g_EnergyCheckOff = flag;
}

int gObjMagicAdd(LPOBJECTSTRUCT lpObj, BYTE aSkill, BYTE Level)
{
	int skill=-1;
	int n;

	skill = -1;

	// 0.96.40 (0x004794B0): energy is only checked with the switch on (when loading the
	// character from the database it is off)
	if( g_EnergyCheckOff == 1 )
	{
		int reqeng;
		reqeng = MagicDamageC.SkillGetRequireEnergy(aSkill);
		if( reqeng < 0 )
		{
			LogAdd(lMsg.Get(549));
			return -1;
		}
		if( lpObj->Energy < reqeng )
		{
			LogAdd(lMsg.Get(549));
			return -1;
		}
	}
	
	// 0.96.40 (0x004794B0): the class carries ChangeUP (2nd-class-only skill)
	if( MagicDamageC.SkillGetRequireClass(lpObj->Class, lpObj->ChangeUP, aSkill) < 1 )
	{
		LogAdd(lMsg.Get(550));
		return -1;
	}

	// 같은 마법이 있는지 검색해서 같은 마법은 등록이 안되게 한다.
	for( n=0; n<MAX_MAGIC; n++)
	{
		if( lpObj->Magic[n].IsMagic() == TRUE )
		{			
			if( lpObj->Magic[n].m_Skill == aSkill)
			{
				LogAdd(lMsg.Get(555), lpObj->Magic[n].m_Skill , aSkill);
				return -1;
			}
		}
	}
	for( n=0; n<MAX_MAGIC; n++)
	{
		if( lpObj->Magic[n].IsMagic() == FALSE )
		{
			skill = lpObj->Magic[n].Set(aSkill, Level);
			if( skill < 0 ) 
			{
				LogAdd(lMsg.Get(553), __FILE__, __LINE__);
				return -1;
			}			
			lpObj->MagicCount++;
			return n;
		}
	}
	LogAdd(lMsg.Get(554), __FILE__, __LINE__);
	return -1;
}

// 마법을 추가한다.
int gObjWeaponMagicAdd(LPOBJECTSTRUCT lpObj, BYTE aSkill, BYTE Level)
{
	int skill=-1;
	int n;

	skill = -1;
	// 0.96.40 (0x004797B0): the class includes ChangeUP (2nd class-only skill)
	if( MagicDamageC.SkillGetRequireClass(lpObj->Class, lpObj->ChangeUP, aSkill) < 1 ) return -1;

	for( n=0; n<MAX_MAGIC; n++)
	{
		if( lpObj->Magic[n].IsMagic() == FALSE )
		{
			skill = lpObj->Magic[n].Set(aSkill, Level);
			if( skill < 0 ) 
			{
				LogAdd(lMsg.Get(553),__FILE__, __LINE__);
				return -1;
			}			
			lpObj->MagicCount++;
			return n;
		}
	}
	LogAdd(lMsg.Get(554),__FILE__, __LINE__);
	return -1;
}

// 마법을 추가한다.
int gObjMonsterMagicAdd(LPOBJECTSTRUCT lpObj, BYTE aSkill, BYTE Level)
{
	int skill=-1;
	int n;

	for( n=0; n<MAX_MAGIC; n++)
	{
		if( lpObj->Magic[n].IsMagic() == FALSE )
		{
			skill = lpObj->Magic[n].Set(aSkill, Level);
			if( skill < 0 ) 
			{
				LogAdd(lMsg.Get(553),__FILE__, __LINE__);
				return -1;
			}			
			lpObj->MagicCount++;
			return n;
		}
	}
	LogAdd(lMsg.Get(554),__FILE__, __LINE__);
	return -1;
}
