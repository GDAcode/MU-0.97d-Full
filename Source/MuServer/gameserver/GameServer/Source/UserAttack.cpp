//----------------------------------------------------------------------------
// GAME SERVER - USERATTACK.CPP
// Split from user.cpp in T04: push, damage, sprites and gObjAttack (T40). Functions moved unchanged.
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


// 오브젝트(사용자,몬스터) 뒤로 팅기다.. (맞았을때) (벽에 닿으면 멈춘다)
BOOL gObjBackSpring(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj)
{	
	int tdir;

	if( !CHECK_LIMIT(lpObj->MapNumber, MAX_MAP)  )
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return FALSE;
	}

	// 0.96.40 (0x00462380): whoever just teleported is not pushed
	if( lpObj->Type == OBJTYPE_CHARACTER && lpObj->m_LastTeleportTime > 0 )
	{
		return FALSE;
	}

	// SECURITY FIX N10 (2026-12-03): RoadPathTable has 16 entries (8 directions x 2); never index past it.
	if( lpTargetObj->Dir > 7 ) lpTargetObj->Dir &= 0x07;

	if( (rand()%3)==0 )
	{
		if(lpTargetObj->Dir < 4 )
		{
			tdir = lpTargetObj->Dir+4;
		}
		else {
			tdir = lpTargetObj->Dir-4;
		}
		tdir *= 2;
	}
	else {
		tdir = lpTargetObj->Dir*2;		
	}

	
	int x, y;
	BYTE attr;

	x = lpObj->X;
	y = lpObj->Y;
	x += RoadPathTable[tdir];
	y += RoadPathTable[tdir+1];

	// 밀린곳이 못가는 곳이라면 못간다..
	attr = MapC[lpObj->MapNumber].GetAttr(x, y);
	if( ((attr&0x01) == 0x01) ||
		((attr&0x02) == 0x02) ||
		((attr&0x04) == 0x04) ||
		((attr&0x08) == 0x08) )
	{
		return FALSE;
	}
	
	PMSG_POSISTION_SET	pMove;
	pMove.h.c		 = PMHC_BYTE;
	pMove.h.headcode = 0x11;
	pMove.h.size     = sizeof( pMove );
	pMove.X          = (BYTE)x;
	pMove.Y			 = (BYTE)y;

	lpObj->m_Rest = 0;

	MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
	MapC[lpObj->MapNumber].SetStandAttr(x, y);
	lpObj->m_OldX = x;
	lpObj->m_OldY = y;

	
	RecvPositionSetProc(&pMove, lpObj->m_Index);

	// 0.96.40: the path the player was walking is discarded
	if( lpObj->Type == OBJTYPE_CHARACTER )
	{
		lpObj->PathCount = 0;
	}

	return TRUE;
}

BOOL BackSpringCheck(int & x, int & y, int & dir, BYTE map)
{
	BYTE attr;
	int tx, ty;
	int tdir;

	tx = x;
	ty = y;
	tdir = dir/2;

	tx += RoadPathTable[dir];
	ty += RoadPathTable[dir+1];
	attr = MapC[map].GetAttr(tx,ty);
	if( ((attr&0x01) == 0x01) || ((attr&0x04) == 0x04) ||((attr&0x08) == 0x08) )
	{
		tdir += 4;
		if( tdir > 7 ) tdir -= 8;
		dir = tdir*2;
		return FALSE;
	}
	x = tx;
	y = ty;
	return TRUE;
}

// 충격으로 인해 오브젝트 뒤로 팅기다 ( 벽에 닿으면 다시 튕긴다 )
BOOL gObjBackSpring2(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int count)
{	
	int tdir;

	if( !CHECK_LIMIT(lpObj->MapNumber, MAX_MAP)  )
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return FALSE;
	}

	tdir = GetPathPacketDirPos( lpObj->X-lpTargetObj->X, lpObj->Y-lpTargetObj->Y)*2;
		
	int x, y;

	x = lpObj->X;
	y = lpObj->Y;

	for( int n=0; n<count; n++)
	{
		if( n >= 2 )
		{
			if( lpObj->Class == CLASS_KNIGHT || lpObj->Class == CLASS_MAGUMSA )
				BackSpringCheck(x, y, tdir, lpObj->MapNumber);
		}
		else BackSpringCheck(x, y, tdir, lpObj->MapNumber);
	}	
	
	PMSG_POSISTION_SET	pMove;
	pMove.h.c		 = PMHC_BYTE;
	pMove.h.headcode = 0x11;
	pMove.h.size     = sizeof( pMove );
	pMove.X          = (BYTE)x;
	pMove.Y			 = (BYTE)y;
	lpObj->m_Rest = 0;
	MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
	MapC[lpObj->MapNumber].SetStandAttr(x, y);
	lpObj->m_OldX = x;
	lpObj->m_OldY = y;
	RecvPositionSetProc(&pMove, lpObj->m_Index);
	return TRUE;
}


// 0.96.40 (gObjMagicDamage in Ghidra, 0x00456F60): magic damage. MsgDamage gets 0x80 (critical)
// or 0x40 (excellent). The level-based minimum left here and went to gObjAttack.
int gObjGetAttackDamageWizard(LPOBJECTSTRUCT lpObj, int targetDefense, CMagicInf *lpMagic, BYTE & MsgDamage)
{
	int damagemin;
	int damagemax;

	int ad = lpMagic->GetDamage();

	damagemin = lpMagic->m_DamageMin+(lpObj->m_MagicDamageMin);
	damagemax = lpMagic->m_DamageMax+(lpObj->m_MagicDamageMax);

	CItem	*Right = &lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT];

	if( Right->IsItem() )
	{
		// staff only (group 5), and the bonus drops with durability
		if( Right->m_Type >= ITEM_STAFF && Right->m_Type < ITEM_SHIELD )
		{
			int damage = (Right->m_Magic/2)+(Right->m_Level*2);
			damage -= (WORD)(damage*Right->m_CurrentDurabilityState);
			damagemin += damagemin * damage / 100;
			damagemax += damagemax * damage / 100;
		}
	}
	int subd = damagemax-damagemin;

	__try
	{
		ad = (damagemin+(rand()%(subd+1)))-targetDefense;
		if( lpObj->m_CriticalDamage > 0 )
		{
			if( (rand()%100) < lpObj->m_CriticalDamage )
			{
				ad = damagemax-targetDefense;
				MsgDamage = 0x80;
			}
		}
		if( lpObj->m_ExcelentDamage > 0 )
		{
			if( (rand()%100) < lpObj->m_ExcelentDamage )
			{
				ad = damagemax-targetDefense;
				ad += (damagemax*20)/100;
				MsgDamage = 0x40;
			}
		}
	}
	__except( subd=1, EXCEPTION_EXECUTE_HANDLER )
	{
	}

	ad += lpObj->m_SkillAttack;
	if( lpObj->m_SkillAttack2 )
	{
		ad += 10;
	}

	return ad;
}

// 공격하려는 자의 공격값을 얻는다.
// targetDefense : 대상의 방어력
// return = AttackDamage 값
// 0.96.40 (gObjAttackDamage in Ghidra, 0x00456A70): MsgDamage gets 0x80 (critical) or 0x40
// (excellent, with 20% more). The level-based minimum left here and went to gObjAttack.
int  gObjGetAttackDamage(LPOBJECTSTRUCT lpObj, int targetDefense, BYTE & MsgDamage)
{
	int ad;
	int sub;

	CItem	*Right = &lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT];
	CItem	*Left  = &lpObj->pInventory[EQUIPMENT_WEAPON_LEFT];

	if( lpObj->Type == OBJTYPE_MONSTER || lpObj->Type == OBJTYPE_NPC)
	{
		sub = lpObj->m_AttackDamageMax-lpObj->m_AttackDamageMin;
		__try
		{
			lpObj->m_AttackDamageRight = lpObj->m_AttackDamageMin+(rand()%(sub+1));
		}
		__except( sub = 1, EXCEPTION_EXECUTE_HANDLER )
		{
		}
		lpObj->m_AttackDamageLeft  = lpObj->m_AttackDamageRight;
	}
	else
	{
		int cDamage=0;
		if( lpObj->m_CriticalDamage > 0 )
		{
			if( (rand()%100) < lpObj->m_CriticalDamage )
			{
				cDamage = 1;
				MsgDamage = 0x80;
			}
		}
		if( lpObj->m_ExcelentDamage > 0 )
		{
			if( (rand()%100) < lpObj->m_ExcelentDamage )
			{
				cDamage = 1;
				MsgDamage = 0x40;
			}
		}

		__try
		{
		sub = lpObj->m_AttackDamageMaxRight-lpObj->m_AttackDamageMinRight;
		lpObj->m_AttackDamageRight = lpObj->m_AttackDamageMinRight+(rand()%(sub+1));
		}
		__except( sub = 1, EXCEPTION_EXECUTE_HANDLER )
		{
		}
		__try
		{
		sub =lpObj->m_AttackDamageMaxLeft -lpObj->m_AttackDamageMinLeft;
		lpObj->m_AttackDamageLeft  = lpObj->m_AttackDamageMinLeft+(rand()%(sub+1));
		}
		__except( sub = 1, EXCEPTION_EXECUTE_HANDLER )
		{
		}
		if( cDamage )
		{
			lpObj->m_AttackDamageRight = lpObj->m_AttackDamageMaxRight;
			lpObj->m_AttackDamageLeft  = lpObj->m_AttackDamageMaxLeft;
			if( MsgDamage == 0x40 )
			{
				lpObj->m_AttackDamageRight += (lpObj->m_AttackDamageMaxRight*20)/100;
				lpObj->m_AttackDamageLeft  += (lpObj->m_AttackDamageMaxLeft*20)/100;
			}
		}
	}
	//활일때
	if( Left->m_Type >= ITEM_BOW && Left->m_Type < ITEM_BOW+7)
		ad = (lpObj->m_AttackDamageLeft)-targetDefense;
	//석궁일떄 (0.96.40: 4/8 a 4/14 e 4/16 a 4/31)
	else if( (Right->m_Type >= ITEM_BOW+8 && Right->m_Type < ITEM_BOW+15) ||
			 (Right->m_Type >= ITEM_BOW+16 && Right->m_Type < ITEM_BOW+MAX_ITEM_INDEX) )
		ad = (lpObj->m_AttackDamageRight)-targetDefense;
	//일반무기
	else if( Right->m_Type >= 0 && Right->m_Type < ITEM_BOW )
		ad = (lpObj->m_AttackDamageRight)-targetDefense;
	//지팡이
	else if( Right->m_Type >= ITEM_STAFF && Right->m_Type < ITEM_SHIELD )
		ad = (lpObj->m_AttackDamageRight)-targetDefense;
	else
		ad = (lpObj->m_AttackDamageLeft)-targetDefense;
	//두손에 무기를 들었을때

	if(lpObj->Class == CLASS_KNIGHT || lpObj->Class == CLASS_MAGUMSA )
	{
		if( Right->m_Type >= 0 && Right->m_Type < ITEM_BOW && Left->m_Type >= 0 && Left->m_Type < ITEM_BOW )
			ad = (lpObj->m_AttackDamageRight+lpObj->m_AttackDamageLeft)-targetDefense;
	}

	ad += lpObj->m_SkillAttack;
	if( lpObj->m_SkillAttack2 )
	{
		ad += 15;
	}

	return ad;
}

// 상대의 공격에 따른 저항력 계산
BOOL retResistance(LPOBJECTSTRUCT lpObj, int Resistance_Type)
{
	BYTE r = lpObj->m_Resistance[Resistance_Type];

	if( r == 0 ) return FALSE;
	if( (rand()%(r+1)) == 0 ) return FALSE;
	return TRUE;
}

// 0.96.40 (0x00463F60): fixed chance of the skill landing, 40% (type 0) or 45%. The name is that of the
// equivalent S5.4 function (retCalcSkillResistance); in Ghidra it is unnamed.
BOOL retCalcSkillResistance(LPOBJECTSTRUCT lpTargetObj, BOOL isDouble)
{
	if( isDouble == FALSE )
	{
		if( (rand()%100) < 40 ) return TRUE;
	}
	else
	{
		if( (rand()%100) < 45 ) return TRUE;
	}
	return FALSE;
}

// 공격해도 되는지 물어본다.
//BOOL gObjAttackQ(BYTE type)
BOOL gObjAttackQ(LPOBJECTSTRUCT lpObj)
{
	// 0.96.40 (0x00463FC0): in Blood Castle the gate (131) only takes hits after the monster goal and
	// the statue (132 to 134) only after the boss goal.
	if( CHECK_BLOODCASTLE(lpObj->MapNumber) && lpObj->Type >= OBJTYPE_MONSTER )
	{
		if( lpObj->Class == 131 && !g_BloodCastle.CheckMonsterKillSuccess(lpObj->MapNumber-MAP_INDEX_BLOODCASTLE1) ) return FALSE;
		if( CHECK_LIMIT(lpObj->Class-BC_SAINT_STATUE_1, 3) && !g_BloodCastle.CheckBossKillSuccess(lpObj->MapNumber-MAP_INDEX_BLOODCASTLE1) ) return FALSE;
	}

	// 0.96.40 (0x00463FC0): traps are classes 100 to 110. The source went up to 149 and caught
	// the gate, the statue and the monsters of castles 4 to 6, which never got hit.
	if( lpObj->Class != 247 &&  lpObj->Class != 249 && (lpObj->Class >= 100 && lpObj->Class <= 110 ) ) return FALSE;	//100보다 크다는 것은 NPC와 트랩이다.
	if( lpObj->m_State != OBJST_PLAYING ) return FALSE;
	if( lpObj->Live == 0 ) return FALSE;
	if( lpObj->Teleport == 1 ) return FALSE;	// 순간이동을 시작헀다.
	return TRUE;
}

// 0.96.40 (0x0047C6B0): the target is in the attacker's viewport (or is the attacker). No name in
// Ghidra; this one is ours.
BOOL gObjCheckTargetInViewport(int aIndex, int TarObjIndex)
{
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	if( gObj[TarObjIndex].m_Index == lpObj->m_Index ) return TRUE;

	int MVL = MAXVIEWPORTOBJECT;
	if( lpObj->Type == OBJTYPE_MONSTER ) MVL = 20;

	for( int n=0; n<MVL; n++)
	{
		if( lpObj->VpPlayer[n].state )
		{
			if( lpObj->VpPlayer[n].number == gObj[TarObjIndex].m_Index ) return TRUE;
		}
	}
	return FALSE;
}

// 0.96.40 (0x0047C790): 0 if the attack is valid; otherwise the reason (1 outside the viewport, 2 and 3 map out
// of range, 4 different maps, 5 target and 6 attacker in a no-attack spot). S5.4 name.
int gObjCheckAttackArea(int aIndex, int TarObjIndex)
{
	if( gObjCheckTargetInViewport(aIndex, TarObjIndex) == FALSE ) return 1;

	int mapnumber = gObj[aIndex].MapNumber;
	if( mapnumber > 16 ) return 2;

	int tarmapnumber = gObj[TarObjIndex].MapNumber;
	if( tarmapnumber > 16 ) return 3;

	if( tarmapnumber != mapnumber ) return 4;

	// both attributes are read from the attacker's map
	BYTE attr;
	attr = MapC[mapnumber].GetAttr(gObj[TarObjIndex].X, gObj[TarObjIndex].Y);
	if( attr && !(attr&0x02) ) return 5;

	attr = MapC[mapnumber].GetAttr(gObj[aIndex].X, gObj[aIndex].Y);
	if( attr && !(attr&0x02) ) return 6;

	return 0;
}

// 천사정령이 있으면 데미지 값을 캐릭터와 반을 나누고 /10을 한다..
// /10을 하는 이유는 (최대가 256, 한바이트
BOOL gObjAngelSprite(LPOBJECTSTRUCT lpObj)
{
	if( lpObj->Type != OBJTYPE_CHARACTER ) return FALSE;	// 0.96.40 (0x00465890)

	// 아이템이 없으면 종료
	if( lpObj->pInventory[EQUIPMENT_HELPER].IsItem() == FALSE ) return FALSE;

	CItem	*Angel = &lpObj->pInventory[EQUIPMENT_HELPER];

	// 천사정령이 이면..
	if( Angel->m_Type == MAKE_ITEMNUM(13,0))
	{
		if( Angel->m_Durability > 0 )
		{
			return TRUE;
		}
	}
	return FALSE;
}

// 사탄정령이 있으면 공격할때마다 공격력 * 1.3 되고 HP 감소
BOOL gObjSatanSprite(LPOBJECTSTRUCT lpObj)
{
	if( lpObj->Type != OBJTYPE_CHARACTER ) return FALSE;	// 0.96.40 (0x00465930)

	// 아이템이 없으면 종료
	if( lpObj->pInventory[EQUIPMENT_HELPER].IsItem() == FALSE ) return FALSE;

	CItem	*Satan = &lpObj->pInventory[EQUIPMENT_HELPER];

	// 사탄정령이 이면..
	if( Satan->m_Type == MAKE_ITEMNUM(13,1) )
	{
		if( Satan->m_Durability > 0 )
		{
			return TRUE;
		}
	}

	return FALSE;
}

// 날개 아이템 있으면 공격할때마다 공격력 * 1.3 되고 HP 감소
// 0.96.40 (0x004659D0): players only, and wings go from 12/0 to 12/6.
BOOL gObjWingSprite(LPOBJECTSTRUCT lpObj)
{
	if( lpObj->Type != OBJTYPE_CHARACTER ) return FALSE;

	// 아이템이 없으면 종료
	if( lpObj->pInventory[EQUIPMENT_WING].IsItem() == FALSE ) return FALSE;

	CItem	*Wing = &lpObj->pInventory[EQUIPMENT_WING];

	if( Wing->m_Type >= MAKE_ITEMNUM(12,0) && Wing->m_Type <= MAKE_ITEMNUM(12,6) )
	{
		if( Wing->m_Durability > 0 )
		{
			return TRUE;
		}
	}
	return FALSE;
}


BOOL gObjUniriaSprite(LPOBJECTSTRUCT lpObj)
{
	// 아이템이 없으면 종료
	if( lpObj->pInventory[EQUIPMENT_HELPER].IsItem() == FALSE ) return FALSE;

	CItem	*Uniria = &lpObj->pInventory[EQUIPMENT_HELPER];

	// 사탄정령이 이면..
	if( Uniria->m_Type == MAKE_ITEMNUM(13,2) )
	{
		if( Uniria->m_Durability > 0 )
		{
			return TRUE;
		}
	}
	return FALSE;
}

// 0.96.40 (0x004571E0): player riding a Dinorant (13/3) with durability. Name from S5.4.
BOOL gObjDenorantSprite(LPOBJECTSTRUCT lpObj)
{
	if( lpObj->Type != OBJTYPE_CHARACTER ) return FALSE;

	if( lpObj->pInventory[EQUIPMENT_HELPER].IsItem() == FALSE ) return FALSE;

	CItem	*Denorant = &lpObj->pInventory[EQUIPMENT_HELPER];

	if( Denorant->m_Type == MAKE_ITEMNUM(13,3) )
	{
		if( Denorant->m_Durability > 0 )
		{
			return TRUE;
		}
	}
	return FALSE;
}

// 공격받으면 정령들의 에너지를 감소 시킨다.
// 0.96.40 (gObjPetDurDown in Ghidra, 0x00465B10): players only, and Dinorant (damage/20/10) is included.
// When the pet runs out, the binary deletes the item, redoes the CharSet, sends 0x25 and, in Blood Castle and
// in Icarus, puts another identical one from the inventory (positions 12 to 75) in its place.
extern void GCItemMoveResultSend(int aIndex, BYTE result, BYTE pos, BYTE ItemInfo[]);

void gObjSpriteDamage(LPOBJECTSTRUCT lpObj, int damage)
{
	if( lpObj->Type != OBJTYPE_CHARACTER ) return;

	BOOL send_dur=FALSE;

	// 아이템이 없으면 종료
	if( lpObj->pInventory[EQUIPMENT_HELPER].IsItem() == FALSE ) return;

	CItem	*sprite = &lpObj->pInventory[EQUIPMENT_HELPER];
	float	fdamage = (float)damage;

	if( sprite->m_Type == MAKE_ITEMNUM(13,0) )	// 수호천사
	{
		fdamage  = (float)(damage*3)/10;
		fdamage /= 10;
		sprite->m_Durability -= fdamage;
		send_dur = TRUE;
	}
	else if( sprite->m_Type == MAKE_ITEMNUM(13,1) )	// 사탄
	{
		fdamage  = (float)(damage*2)/10;
		fdamage /= 10;
		sprite->m_Durability -= fdamage;
		send_dur = TRUE;
	}
	else if( sprite->m_Type == MAKE_ITEMNUM(13,2) )	// 유니리아의 뿔
	{
		fdamage  = (float)(damage*1)/10;
		fdamage /= 10;
		sprite->m_Durability -= fdamage;
		send_dur = TRUE;
	}
	else if( sprite->m_Type == MAKE_ITEMNUM(13,3) )	// Dinorant
	{
		fdamage  = (float)(damage*1)/20;
		fdamage /= 10;
		sprite->m_Durability -= fdamage;
		send_dur = TRUE;
	}
	if( send_dur )
	{
		GCItemDurSend(lpObj->m_Index, EQUIPMENT_HELPER, (BYTE)sprite->m_Durability, 0);
		if( sprite->m_Durability < 1 )
		{
			LogAddTD(lMsg.Get(522), lpObj->AccountID, lpObj->Name, lpObj->pInventory[EQUIPMENT_HELPER].GetName(), lpObj->pInventory[EQUIPMENT_HELPER].m_Level);
			int itemtype = sprite->m_Type;
			gObjInventoryDeleteItem(lpObj->m_Index, EQUIPMENT_HELPER);
			GCInventoryItemDeleteSend(lpObj->m_Index, EQUIPMENT_HELPER, 0);
			gObjMakePreviewCharSet(lpObj->m_Index);
			GCEquipmentChange(lpObj->m_Index, EQUIPMENT_HELPER);

			// Blood Castle (0x00465D4D): another angel or satan from the inventory takes its place
			if( CHECK_BLOODCASTLE(lpObj->MapNumber) &&
				(itemtype == MAKE_ITEMNUM(13,0) || itemtype == MAKE_ITEMNUM(13,1)) )
			{
				int founditem = -1;
				for( int n=MAX_EQUIPMENT; n<MAX_INVENTORY; n++ )
				{
					if( lpObj->pInventory[n].IsItem() == TRUE && lpObj->pInventory[n].m_Type == itemtype )
					{
						founditem = n;
						break;
					}
				}
				if( founditem != -1 )
				{
					BYTE sItemInfo[4];
					int  durSsend, durTsend;
					ItemByteConvert(sItemInfo, lpObj->pInventory[founditem]);
					gObjInventoryMoveItem(lpObj->m_Index, (BYTE)founditem, EQUIPMENT_HELPER, durSsend, durTsend, 0, 0, sItemInfo);
					GCItemMoveResultSend(lpObj->m_Index, 0, EQUIPMENT_HELPER, sItemInfo);
					GCInventoryItemDeleteSend(lpObj->m_Index, (BYTE)founditem, 0);
					GCServerMsgStringSend(lMsg.Get(1182), lpObj->m_Index, 1);
				}
			}
			// Icarus (0x00465EB3): another Dinorant takes its place; with no Dinorant and no wings, back to Devias
			if( lpObj->MapNumber == 10 && itemtype == MAKE_ITEMNUM(13,3) )
			{
				int founditem = -1;
				for( int n=MAX_EQUIPMENT; n<MAX_INVENTORY; n++ )
				{
					if( lpObj->pInventory[n].IsItem() == TRUE && lpObj->pInventory[n].m_Type == MAKE_ITEMNUM(13,3) )
					{
						founditem = n;
						break;
					}
				}
				if( founditem == -1 )
				{
					if( lpObj->pInventory[EQUIPMENT_WING].IsItem() == FALSE )
					{
						gObjMoveGate(lpObj->m_Index, 22);
					}
				}
				else
				{
					BYTE sItemInfo[4];
					int  durSsend, durTsend;
					ItemByteConvert(sItemInfo, lpObj->pInventory[founditem]);
					gObjInventoryMoveItem(lpObj->m_Index, (BYTE)founditem, EQUIPMENT_HELPER, durSsend, durTsend, 0, 0, sItemInfo);
					GCItemMoveResultSend(lpObj->m_Index, 0, EQUIPMENT_HELPER, sItemInfo);
					GCInventoryItemDeleteSend(lpObj->m_Index, (BYTE)founditem, 0);
					// fixed text from the binary (0x0050D570), in CP949
					GCServerMsgStringSend("\xC0\xE5\xBA\xF1\xB0\xA1 \xBA\xAF\xB0\xE6\xB5\xC7\xBE\xFA\xBD\xC0\xB4\xCF\xB4\xD9", lpObj->m_Index, 1);
				}
			}
		}
	}
}

// 0.96.40 (0x00466D90): wear of the hitter's weapon. type 0 = hit, 1 = magic. The formula uses
// the target's defense (the magic one, if the magic target is a monster). With return 2 the item changed range
// and the character is recalculated.
void gObjWeaponDurDown(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int type)
{
	if( lpObj->Type == OBJTYPE_MONSTER || lpObj->Type == OBJTYPE_NPC ) return;

	CItem	*Right = &lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT];
	CItem	*Left  = &lpObj->pInventory[EQUIPMENT_WEAPON_LEFT];
	int		ret = 0;

	if( type == 0 )
	{
		int itargetdefence = lpTargetObj->m_Defense;

		if( (lpObj->Class == CLASS_KNIGHT || lpObj->Class == CLASS_MAGUMSA) &&
			(Right->m_Type >= 0 && Right->m_Type < ITEM_BOW && Left->m_Type >= 0 && Left->m_Type < ITEM_BOW) )
		{
			// two weapons: one of the two, at random
			if( (rand()%2) == 0 )
			{
				ret = Left->NormalWeaponDurabilityDown(itargetdefence, lpObj->m_Index);
				if( ret )
				{
					GCItemDurSend(lpObj->m_Index, EQUIPMENT_WEAPON_LEFT, (BYTE)Left->m_Durability, 0);
					if( ret == 2 ) gObjCalCharacter(lpObj->m_Index);
				}
			}
			else
			{
				ret = Right->NormalWeaponDurabilityDown(itargetdefence, lpObj->m_Index);
				if( ret )
				{
					GCItemDurSend(lpObj->m_Index, EQUIPMENT_WEAPON_RIGHT, (BYTE)Right->m_Durability, 0);
					if( ret == 2 ) gObjCalCharacter(lpObj->m_Index);
				}
			}
		}
		else if( Left->m_Type >= ITEM_BOW && Left->m_Type < ITEM_BOW+7 )
		{
			ret = Left->BowWeaponDurabilityDown(itargetdefence, lpObj->m_Index);
			if( ret )
			{
				GCItemDurSend(lpObj->m_Index, EQUIPMENT_WEAPON_LEFT, (BYTE)Left->m_Durability, 0);
				if( ret == 2 ) gObjCalCharacter(lpObj->m_Index);
			}
		}
		else if( (Right->m_Type >= ITEM_BOW+8 && Right->m_Type < ITEM_BOW+15) ||
				 (Right->m_Type >= ITEM_BOW+16 && Right->m_Type < ITEM_BOW+MAX_ITEM_INDEX) )
		{
			ret = Right->BowWeaponDurabilityDown(itargetdefence, lpObj->m_Index);
			if( ret )
			{
				GCItemDurSend(lpObj->m_Index, EQUIPMENT_WEAPON_RIGHT, (BYTE)Right->m_Durability, 0);
				if( ret == 2 ) gObjCalCharacter(lpObj->m_Index);
			}
		}
		else if( Right->m_Type >= 0 && Right->m_Type < ITEM_BOW )
		{
			ret = Right->NormalWeaponDurabilityDown(itargetdefence, lpObj->m_Index);
			if( ret )
			{
				GCItemDurSend(lpObj->m_Index, EQUIPMENT_WEAPON_RIGHT, (BYTE)Right->m_Durability, 0);
				if( ret == 2 ) gObjCalCharacter(lpObj->m_Index);
			}
		}
		else if( Right->m_Type >= ITEM_STAFF && Right->m_Type < ITEM_SHIELD )
		{
			ret = Right->StaffWeaponDurabilityDown(itargetdefence, lpObj->m_Index);
			if( ret )
			{
				GCItemDurSend(lpObj->m_Index, EQUIPMENT_WEAPON_RIGHT, (BYTE)Right->m_Durability, 0);
				if( ret == 2 ) gObjCalCharacter(lpObj->m_Index);
			}
		}
	}
	else
	{
		int itargetdefence;

		if( lpTargetObj->Type == OBJTYPE_MONSTER || lpTargetObj->Type == OBJTYPE_NPC )
			itargetdefence = lpTargetObj->m_MagicDefense;
		else
			itargetdefence = lpTargetObj->m_Defense;

		if( Right->m_Type >= ITEM_STAFF && Right->m_Type < ITEM_SHIELD )
		{
			ret = Right->StaffWeaponDurabilityDown(itargetdefence, lpObj->m_Index);
			if( ret )
			{
				GCItemDurSend(lpObj->m_Index, EQUIPMENT_WEAPON_RIGHT, (BYTE)Right->m_Durability, 0);
				if( ret == 2 ) gObjCalCharacter(lpObj->m_Index);
			}
		}
	}
}

// 0.96.40 (gObjArmorDurDown in Ghidra, 0x00467290): whoever is hit wears one of the first 7
// positions at random. In the two hands only a shield counts; in the others, everything except arrows (4/7 and
// 4/15). The calculation uses the attacker's minimum damage. S5.4 name.
void gObjArmorRandomDurDown(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpAttackObj)
{
	int item_num[7] = { 0, 1, 2, 3, 4, 5, 6 };
	int item_pos = rand()%7;

	if( lpObj->Type != OBJTYPE_CHARACTER ) return;

	CItem	*DurItem = &lpObj->pInventory[item_num[item_pos]];
	int		damagemin = lpAttackObj->m_AttackDamageMin;
	int		ret;

	if( item_pos < 2 )
	{
		if( DurItem->m_Type >= ITEM_SHIELD && DurItem->m_Type < ITEM_HELM )
		{
			ret = DurItem->ArmorDurabilityDown(damagemin, lpObj->m_Index);
			if( ret )
			{
				GCItemDurSend(lpObj->m_Index, item_num[item_pos], (BYTE)DurItem->m_Durability, 0);
				if( ret == 2 ) gObjCalCharacter(lpObj->m_Index);
			}
		}
	}
	else
	{
		if( DurItem->m_Type != MAKE_ITEMNUM(4,7) && DurItem->m_Type != MAKE_ITEMNUM(4,15) )
		{
			ret = DurItem->ArmorDurabilityDown(damagemin, lpObj->m_Index);
			if( ret )
			{
				GCItemDurSend(lpObj->m_Index, item_num[item_pos], (BYTE)DurItem->m_Durability, 0);
				if( ret == 2 ) gObjCalCharacter(lpObj->m_Index);
			}
		}
	}
}

//----------------------------------------------------------------------------
// 어떤 사용자가 특정 사용자를 공격 했다..
// 0.96.40 (0x00454990). What changed from 0.78.02 is marked in the body. AttackDamage
// other than 0 is damage already computed by the caller (the binary treats it as reflect).
BOOL gObjAttack(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, CMagicInf *lpMagic, int magicsend, BYTE MSBFlag, int AttackDamage)
{
	BYTE			attr;
	LPOBJECTSTRUCT	lpCallObj;
	LPOBJECTSTRUCT	lpCallTargetObj;
	BYTE			MsgDamage = 0;			// 0x80 critical, 0x40 excellent, 0x20 missed, 0x10 ignored defense
	BOOL			bManaChange = FALSE;

	// GM takes no hits
	if( (lpTargetObj->Authority&2) == 2 ) return FALSE;

	if( lpObj->MapNumber != lpTargetObj->MapNumber ) return FALSE;

	int skill=0;
	if( lpMagic != NULL )
	{
		skill = lpMagic->m_Skill;
	}

	// Icarus boss with the shield up: the energy ball (17) comes out as lightning (3)
	if( lpObj->Class == 77 && lpObj->m_SkyBossMonSheild && skill == AT_SKILL_ENERGYBALL )
	{
		skill = AT_SKILL_THUNDER;
	}

	skillSuccess = 1;

	if( lpObj->GuildNumber > 0 )
	{
		if( lpObj->lpGuild != NULL )
		{
			if( lpObj->lpGuild->WarState && lpObj->lpGuild->WarType == BT_SOCCER )
			{
				if( GetBattleSoccerGoalMove(0) == 0 )
				{
					return TRUE;
				}
			}
		}
	}

	// 축구공 일 경우엔 튕기게 한다.
	if( lpTargetObj->Type == OBJTYPE_MONSTER )
	{
		if( lpTargetObj->Class == 200 )
		{
			if( skill )
			{
				gObjMonsterStateProc(lpTargetObj, 7, lpObj->m_Index);
			}
			else gObjMonsterStateProc(lpTargetObj, 6, lpObj->m_Index);
			if( magicsend )
			{
				GCMagicAttackNumberSend(lpObj, skill, lpTargetObj->m_Index, skillSuccess);
			}
			return TRUE;
		}
	}

	if( lpObj->Type == OBJTYPE_CHARACTER )
	{
		if( gObjIsConnected(lpObj) == FALSE ) return FALSE;
		if( lpObj->m_Change == 8 )
		{
			skill = 1;
			lpMagic = &DefMagicInf[1];
			magicsend = 1;
		}
	}

	if( lpTargetObj->Type == OBJTYPE_CHARACTER )
	{
		if( gObjIsConnected(lpTargetObj) == FALSE ) return FALSE;
	}

	if( lpObj->Type == OBJTYPE_CHARACTER && lpTargetObj->Type == OBJTYPE_MONSTER)
	{
		// 공격자가 플레이어고 상대가 몬스터라면 소환수인지 체크한다.
		// 이때 자신이 소환한 몬스터일경우 공격이 안된다.
		if( lpObj->m_RecallMon )
		{
			if( lpObj->m_RecallMon == lpTargetObj->m_Index ) return FALSE;
		}
	}

	if( gObjAttackQ(lpTargetObj) == FALSE ) return FALSE;

	// 나의 소환수가 존재한다면..
	if( lpObj->m_RecallMon )
		gObjCallMonsterSetEnemy(lpObj, lpTargetObj->m_Index);

	lpObj->m_TotalAttackCount++;

	if( lpObj->Class == CLASS_ELF && lpObj->Type == OBJTYPE_CHARACTER )
	{
		CItem	*Right = &lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT];
		CItem	*Left  = &lpObj->pInventory[EQUIPMENT_WEAPON_LEFT];

		// 석궁을 착용하고 있다면.. (0.96.40: also 4/16)
		if( ((Right->m_Type >= MAKE_ITEMNUM(4,8)) && (Right->m_Type <= MAKE_ITEMNUM(4,14))) ||
			Right->m_Type == MAKE_ITEMNUM(4,16) )
		{
			if( (Left->m_Type == MAKE_ITEMNUM(4,7)) )
			{
				if ( Left->m_Durability < 1 )
					return FALSE;
				Left->m_Durability--;
				GCItemDurSend(lpObj->m_Index, EQUIPMENT_WEAPON_LEFT, (BYTE)Left->m_Durability, 0);
				if( Left->m_Durability < 1 )
				{
					lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].Clear();
					GCInventoryItemDeleteSend(lpObj->m_Index, EQUIPMENT_WEAPON_LEFT, 0);
				}
			}
			else return FALSE;
		}
		else if( ((Left->m_Type >= MAKE_ITEMNUM(4,0)) && (Left->m_Type <= MAKE_ITEMNUM(4,6))) ||
				 Left->m_Type == MAKE_ITEMNUM(4,17) )	// 활을 착용하고 있다면.. (0.96.40: also 4/17)
		{
			if( (Right->m_Type == MAKE_ITEMNUM(4,15)) )
			{
				if ( Right->m_Durability < 1 )
					return FALSE;
				Right->m_Durability--;
				GCItemDurSend(lpObj->m_Index, EQUIPMENT_WEAPON_RIGHT, (BYTE)Right->m_Durability, 0);
				if( Right->m_Durability < 1 )
				{
					lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT].Clear();
					GCInventoryItemDeleteSend(lpObj->m_Index, EQUIPMENT_WEAPON_RIGHT, 0);
				}
			}
			else return FALSE;
		}
	}

	////////////////////////////////////////////////////////////////////////////////
	if( lpTargetObj->Type == OBJTYPE_CHARACTER || (lpTargetObj->m_RecallMon>=0))
	{
		// 캐릭터는 안전지대에 있을때에는 죽지 않게한다.
		attr= MapC[lpTargetObj->MapNumber].GetAttr(lpTargetObj->X, lpTargetObj->Y);
		if( (attr&0x01) == 0x01  ) // 안전지대일땐..
			return FALSE;
	}

	// 0.96.40: instead of the attacker's safe-zone check, the attack area, with the
	// count to disconnect whoever insists.
	if( lpObj->Type == OBJTYPE_CHARACTER )
	{
		if( gObjCheckAttackArea(lpObj->m_Index, lpTargetObj->m_Index) )
		{
			lpObj->m_NotAttackAreaCount++;

			if( gIsKickNotAttackAreaCountLimit )
			{
				if( lpObj->m_NotAttackAreaCount >= gNotAttackAreaKickCount )
				{
					LogAddTD("[%s][%s] Kick NotAttackAreaKickCount Over User (%d)", lpObj->AccountID, lpObj->Name, lpObj->m_NotAttackAreaCount);
					CloseClient(lpObj->m_Index);
					return FALSE;
				}
			}
			if( bIsIgnorePacketSpeedHackDetect )
			{
				return FALSE;
			}
		}
	}

	lpCallObj = lpObj;
	if( lpObj->Type == OBJTYPE_MONSTER )
	{
		if( lpObj->m_RecallMon >= 0 )
		{
			lpCallObj = &gObj[lpObj->m_RecallMon];
		}
	}
	lpCallTargetObj = lpTargetObj;
	if( lpTargetObj->Type == OBJTYPE_MONSTER )
	{
		if( lpTargetObj->m_RecallMon >= 0 )
		{
			lpCallTargetObj = &gObj[lpTargetObj->m_RecallMon];
		}
	}

	// 0.96.40: the condition is gNonPK (0x0704E248); in 0.78.02 it was language 0.
	if( gNonPK )
	{
		// 살인마는 몬스터도 공격도 할 수 없다.
		if( lpCallObj->Type == OBJTYPE_CHARACTER )
		{
			if( lpCallObj->m_PK_Level >= PK_LEVEL_DEFAULT+3 )
			{
				if( lpCallObj->m_PK_Count >= 3 )
				{
					return FALSE;
				}
			}
		}
	}

	////////////////////////////////////////////////////////////////////////////////
	// 사용자끼리 싸울때 PK최소 레벨 이하는 죽이지 못한다.
	if( lpCallObj->Type	  == OBJTYPE_CHARACTER &&
		lpCallTargetObj->Type == OBJTYPE_CHARACTER )
	{
		if( lpCallTargetObj->Level  <= PK_MINIMUM_LEVEL ||
			lpCallObj->Level    <= PK_MINIMUM_LEVEL )
		{
			return FALSE;
		}

		if( gNonPK ) return FALSE;

		// 0.96.40: no PK in Devil Square (9) or Blood Castle (11 to 16)
		if( lpObj->MapNumber == 9 ) return FALSE;
		// 0.96.40 (0x0045501E): nem no Blood Castle
		if( CHECK_BLOODCASTLE(lpObj->MapNumber) ) return FALSE;
		if( lpObj->MapNumber >= 11 && lpObj->MapNumber < 17 ) return FALSE;

		// 0.96.40: idiomas 2 e 3 (era o 0)
		if( gLanguage == 3 || gLanguage == 2 )
		{
			// 살인마는 살인을 할 수 없다.
			if( lpCallObj->m_PK_Level >= PK_LEVEL_DEFAULT+3 )
			{
				if( lpCallObj->m_PK_Count >= 3 )
				{
					return FALSE;
				}
			}
			if( lpCallTargetObj->m_PK_Level >= PK_LEVEL_DEFAULT+3 )
			{
				if( lpCallTargetObj->m_PK_Count >= 3 )
				{
					return FALSE;
				}
			}
		}

	}

	// 크리스탈 검을 들고 있었다면.. 1/20 로 얼리기..
	if( lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT].m_Type == MAKE_ITEMNUM(2,5) ||
		lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].m_Type == MAKE_ITEMNUM(2,5) )
	{
		if( rand()%20 == 0 )
		{
			skill = AT_SKILL_SLOW;
			lpMagic = &DefMagicInf[7];
			magicsend = 1;
		}
	}

	// 0.96.40 (0x00455101): the received MSBFlag is discarded here; only the push rolled further below
	// sets it again. Without this, every 0x1D hit went with the high bit of the target number.
	MSBFlag = 0;

	////////////////////////////////////////////////////////////////////////////////
	// 스킬 공격일땐 뒤로 물러나게 한다.
	if( skill == AT_SKILL_THUNDER ||
		skill == AT_SKILL_SWORD1  ||
		skill == AT_SKILL_SWORD2  ||
		skill == AT_SKILL_SWORD3  ||
		skill == AT_SKILL_SWORD4  ||
		skill == AT_SKILL_SWORD5 )
	{
		if( skill == AT_SKILL_THUNDER )
		{
			// 상대가 번개에 대한 저항력 없다면
			if( retResistance(lpTargetObj, RESISTANCE_THUNDER) == FALSE )
			{
				gObjAddMsgSendDelay(lpTargetObj, 2, lpObj->m_Index, 150);
			}
			else skillSuccess = 0;
		}
		else gObjAddMsgSendDelay(lpTargetObj, 2, lpObj->m_Index, 150);
	}
	if( skill == AT_SKILL_POISON )	// 중독 공격 세팅
	{
		if( lpTargetObj->m_PoisonBeattackCount == 0 ) // 현재 중독 마법에 걸려있다면 다시 걸리지 않게..
		{
			if( retResistance(lpTargetObj, RESISTANCE_POISON) == FALSE )
			{
				lpTargetObj->m_PoisonBeattackCount	= 20;	// 10초 동안 중독 상태로..
				lpTargetObj->lpAttackObj			= lpObj;
				lpTargetObj->m_ViewSkillState		|= 0x01; //	1번째 비트
			}
			else skillSuccess = 0;
		}
		else skillSuccess = 0;	// 0.96.40
	}
	else if( skill == AT_SKILL_SLOW )
	{
		if( lpTargetObj->m_ColdBeattackCount == 0 )
		{
			if( retResistance(lpTargetObj, RESISTANCE_COLD ) == FALSE )
			{
				lpTargetObj->m_ColdBeattackCount = 10;
				lpTargetObj->lpAttackObj = lpObj;
				lpTargetObj->DelayActionTime = 800;
				lpTargetObj->DelayLevel = 1;
				lpTargetObj->m_ViewSkillState |= 0x02; //	2번째 비트
			}
			else {
				skillSuccess = 0;
			}
		}
		else skillSuccess = 0;	// 0.96.40
	}
	else if( skill == 51 )	// 0.96.40: prende o alvo no lugar por 7 golpes (m_SkillHarden)
	{
		if( lpTargetObj->m_SkillHardenTime <= 0 )
		{
			if( retCalcSkillResistance(lpTargetObj, FALSE) )
			{
				lpTargetObj->m_SkillHarden		= 7;
				lpTargetObj->m_SkillHardenTime	= 7;
				lpTargetObj->lpAttackObj		= lpObj;
				lpTargetObj->m_ViewSkillState	|= 0x20;
				lpTargetObj->PathCount			= 0;
				gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
			}
			else skillSuccess = 0;
		}
		else skillSuccess = 0;
	}

	BOOL bDamageReflect = FALSE;

	if( AttackDamage == 0 )
	{
		// 0.96.40: the error comes first, also applies to skills and notifies both with a 0x15 of damage 0.
		BOOL bAllMiss = FALSE;
		BOOL bMiss = FALSE;
		int  iAttackRate;
		int  iBlocking = lpTargetObj->m_SuccessfulBlocking;

		if( lpObj->Type == OBJTYPE_CHARACTER )
			iAttackRate = (lpObj->Level*5)+((lpObj->Dexterity*3)/2)+(lpObj->Strength/4);
		else
			iAttackRate = lpObj->m_AttackRating;

		__try
		{
			if( iAttackRate < iBlocking )
			{
				bAllMiss = TRUE;
				if( (rand()%100) >= 3 ) bMiss = TRUE;
			}
			else
			{
				if( (rand()%iAttackRate) < iBlocking ) bMiss = TRUE;
			}
		}
		__except( EXCEPTION_EXECUTE_HANDLER )
		{
			LogAdd(lMsg.Get(524), lpObj->Name);
			return FALSE;
		}

		if( bMiss )
		{
			MsgDamage = 0x20;
			GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, MsgDamage);
			if( magicsend )
			{
				GCMagicAttackNumberSend(lpObj, skill, lpTargetObj->m_Index, skillSuccess);
			}
			return FALSE;
		}

		// 0.96.40: defense drops with the target's m_SkillMagumReduceDefense
		int targetdefense = lpTargetObj->m_Defense+lpTargetObj->m_SkillDefense;
		targetdefense -= (targetdefense*lpTargetObj->m_SkillMagumReduceDefense)/100;

		// 0.96.40: 2nd-class wing with the ignore-defense option
		if( lpObj->pInventory[EQUIPMENT_WING].IsItem() )
		{
			int iIgnore = lpObj->pInventory[EQUIPMENT_WING].IsWingOpGetOnePercentDamage();
			if( iIgnore )
			{
				if( (rand()%100) <= iIgnore )
				{
					targetdefense = 0;
					MsgDamage |= 0x10;
				}
			}
		}

		// 공격자의 공격데미지 값을 얻는다.
		if( skill == AT_SKILL_SWORD1  ||
			skill == AT_SKILL_SWORD2  ||
			skill == AT_SKILL_SWORD3  ||
			skill == AT_SKILL_SWORD4  ||
			skill == AT_SKILL_SWORD5  ||
			skill == AT_SKILL_WHEEL   ||
			skill == 47 || skill == 42 || skill == 49 || skill == 43 || skill == 52 || skill == 55 )
		{
			AttackDamage = gObjGetAttackDamage(lpObj, targetdefense, MsgDamage);
			if( AttackDamage > 0 ) gObjWeaponDurDown(lpObj, lpTargetObj, 0);
		}
		else if( ( lpObj->Class == CLASS_WIZARD || lpObj->Class == CLASS_MAGUMSA ) && skill )
		{
			AttackDamage = gObjGetAttackDamageWizard(lpObj, targetdefense, lpMagic, MsgDamage);
			if( AttackDamage > 0 ) gObjWeaponDurDown(lpObj, lpTargetObj, 1);
		}
		else
		{
			AttackDamage = gObjGetAttackDamage(lpObj, targetdefense, MsgDamage);
			if( AttackDamage > 0 ) gObjWeaponDurDown(lpObj, lpTargetObj, 0);
		}

		// whoever hit with accuracy lower than the block takes only 20%
		if( bAllMiss )
		{
			AttackDamage = (AttackDamage*20)/100;
		}

		if( lpTargetObj->DamageMinus )
		{
			AttackDamage -= (AttackDamage*lpTargetObj->DamageMinus)/100;
		}

		// 0.96.40: the minimum is the attacker's level/10 (was a random roll up to level/4)
		int tlevel = lpObj->Level/10;
		if( AttackDamage < tlevel )
		{
			if( tlevel < 1 ) tlevel = 1;
			AttackDamage = tlevel;
		}

		// 방어스킬 사용시
		if( lpTargetObj->m_SkillNumber == AT_SKILL_BLOCKING )
			if( AttackDamage > 1 ) AttackDamage >>= 1;

		// 상대의 정령을 검사해서 에너지를 감소 시킨다.
		gObjSpriteDamage(lpTargetObj, AttackDamage);

		// 사탄정령을 가지고 있다면 공격력 증가..
		if( gObjSatanSprite(lpObj) == TRUE )
		{
			lpObj->Life -= 3;
			if( lpObj->Life < 0 )
			{
				lpObj->Life = 0;
			}
			else
			{
				AttackDamage = AttackDamage*13/10;
			}
			GCReFillSend(lpObj->m_Index, (WORD)lpObj->Life, 0xFF, 0);
		}

		// 상대가 천사정령을 가지고 있다면.. (0.96.40: keeps 8/10 of the damage; was 7/10)
		if( gObjAngelSprite(lpTargetObj) == TRUE )
		{
			if( AttackDamage > 1 )
			{
				float damage = (float)(AttackDamage*8)/10;
				AttackDamage = (int)damage;
			}
		}

		// 0.96.40: the wing costs 1 life to DW and elf and 3 to the others, on every hit; the 2nd
		// class one (above 12/2) gives 32% plus the level, the 1st class one 12% plus twice the level.
		if( gObjWingSprite(lpObj) == TRUE )
		{
			CItem	*Wing = &lpObj->pInventory[EQUIPMENT_WING];

			if( lpObj->Class == CLASS_WIZARD || lpObj->Class == CLASS_ELF )
				lpObj->Life -= 1;
			else
				lpObj->Life -= 3;

			if( lpObj->Life < 0 )
			{
				lpObj->Life = 0;
			}
			else
			{
				if( Wing->m_Type > MAKE_ITEMNUM(12,2) )
					AttackDamage = AttackDamage*(132+Wing->m_Level)/100;
				else
					AttackDamage = AttackDamage*(112+(Wing->m_Level*2))/100;
			}
			GCReFillSend(lpObj->m_Index, (WORD)lpObj->Life, 0xFF, 0);
		}

		// 0.96.40: the wing read is the target's (0.78.02 read the attacker's)
		if( gObjWingSprite(lpTargetObj) == TRUE )
		{
			CItem	*Wing = &lpTargetObj->pInventory[EQUIPMENT_WING];
			if( AttackDamage > 1 )
			{
				float damage;
				if( Wing->m_Type > MAKE_ITEMNUM(12,2) )
					damage = (float)(AttackDamage*(75-(Wing->m_Level*2)))/100;
				else
					damage = (float)(AttackDamage*(88-(Wing->m_Level*2)))/100;
				AttackDamage = (int)damage;
			}
		}

		// 0.96.40: attacker's Dinorant, 15% more for 1 life
		if( gObjDenorantSprite(lpObj) )
		{
			lpObj->Life -= 1;
			if( lpObj->Life < 0 )
			{
				lpObj->Life = 0;
			}
			else
			{
				AttackDamage = AttackDamage*115/100;
			}
			GCReFillSend(lpObj->m_Index, (WORD)lpObj->Life, 0xFF, 0);
		}

		// 0.96.40: target's Dinorant absorbs 10% (15% with the option). The life deducted is the
		// ATTACKER's, as in the binary (0x00455A6A).
		if( gObjDenorantSprite(lpTargetObj) )
		{
			CItem	*Dinorant = &lpTargetObj->pInventory[EQUIPMENT_HELPER];
			int		dinorantdecdamage = 90-Dinorant->IsDinorantReduceAttackDamaege();

			lpObj->Life -= 1;
			if( lpObj->Life < 0 )
			{
				lpObj->Life = 0;
			}
			else
			{
				AttackDamage = AttackDamage*dinorantdecdamage/100;
			}
			GCReFillSend(lpObj->m_Index, (WORD)lpObj->Life, 0xFF, 0);
		}

		if( lpTargetObj->Live )
		{
			// 0.96.40: the DK energy bonus went from /15 to /10, and the new skills come in
			int iEnergyDiv = ( lpObj->Class == CLASS_MAGUMSA ) ? 30 : 10;

			switch( skill )
			{
			case AT_SKILL_SWORD1 :
			case AT_SKILL_SWORD2 :
			case AT_SKILL_SWORD3 :
			case AT_SKILL_SWORD4 :
			case AT_SKILL_SWORD5 :
			case AT_SKILL_WHEEL :
				AttackDamage = AttackDamage*(200+lpObj->Energy/iEnergyDiv)/100;
				break;
			case 42 :
				AttackDamage = AttackDamage*(240+lpObj->Energy/10)/100;
				break;
			case 43 :
				AttackDamage = AttackDamage*(230+lpObj->Energy/10)/100;
				break;
			case 47 :	// mounted strike: Dinorant or Uniria
				if( lpObj->pInventory[EQUIPMENT_HELPER].m_Type == MAKE_ITEMNUM(13,3) )
					AttackDamage = AttackDamage*(225+lpObj->Energy/iEnergyDiv)/100;
				else if( lpObj->pInventory[EQUIPMENT_HELPER].m_Type == MAKE_ITEMNUM(13,2) )
					AttackDamage = AttackDamage*(210+lpObj->Energy/iEnergyDiv)/100;
				break;
			case 49 :
				AttackDamage = AttackDamage*(230+lpObj->Energy/iEnergyDiv)/100;
				break;
			case 51 :
				AttackDamage = AttackDamage*2;
				break;
			case 52 :
				AttackDamage = AttackDamage*250/100;
				break;
			case 55 :
				AttackDamage = AttackDamage*(230+lpObj->Energy/30)/100;
				break;
			}

			// golpe comum montado num Dinorant
			if( skill == 0 && lpObj->pInventory[EQUIPMENT_HELPER].m_Type == MAKE_ITEMNUM(13,3) )
			{
				AttackDamage = AttackDamage*130/100;
			}

			// 0.96.40: escudo de mana do alvo (m_WizardSkillDefense)
			if( lpTargetObj->m_WizardSkillDefense && AttackDamage > 0 )
			{
				int replacemana = ((WORD)lpTargetObj->Mana/100)*2;

				if( replacemana < lpTargetObj->Mana )
				{
					lpTargetObj->Mana -= replacemana;
					AttackDamage -= (AttackDamage*lpTargetObj->m_WizardSkillDefense)/100;
					bManaChange = TRUE;
				}
			}

			lpTargetObj->Life -= AttackDamage;
			if( lpTargetObj->Life < 0 ) lpTargetObj->Life = 0;
		}
	}
	else
	{
		// damage that came already calculated (reflection)
		bDamageReflect = TRUE;
		MsgDamage = 0x20;

		lpTargetObj->Life -= AttackDamage;
		if( lpTargetObj->Life < 0 ) lpTargetObj->Life = 0;
	}

	// 당하는게 몬스터일때..
	if( lpTargetObj->Type == OBJTYPE_MONSTER )
	{
		// 공격당했다..
		gObjAddMsgSendDelay(lpTargetObj, 0, lpObj->m_Index, 100);
		lpTargetObj->LastAttackerID = lpObj->m_Index;	// 0.96.40
	}

	BOOL			selfdefense=FALSE;

	lpCallObj = lpTargetObj;

	if( lpTargetObj->Type == OBJTYPE_MONSTER )
	{
		if( lpTargetObj->m_RecallMon >= 0 )
		{
			lpCallObj = &gObj[lpTargetObj->m_RecallMon];
		}
	}

	if( AttackDamage >= 1 )
	{
		// 플레이어들끼리..
		// 공격을 하여 성공하면 정당방위를 설정한다.
		if( lpObj->Type	== OBJTYPE_CHARACTER && lpTargetObj->Type == OBJTYPE_CHARACTER )
		{
			selfdefense = TRUE;
		}
		else if( lpTargetObj->Type == OBJTYPE_MONSTER && lpObj->Type == OBJTYPE_CHARACTER)
		{
			if( lpTargetObj->m_RecallMon >= 0 ) selfdefense = TRUE;
		}

		// 0.96.40: armor wear of whoever gets hit
		if( lpTargetObj->Type == OBJTYPE_CHARACTER )
		{
			gObjArmorRandomDurDown(lpTargetObj, lpObj);
		}

		// 0.96.40: each hit uses up one m_SkillHarden; on the last one the target is released
		if( lpTargetObj->m_SkillHarden )
		{
			lpTargetObj->m_SkillHarden--;
			if( lpTargetObj->m_SkillHarden <= 0 )
			{
				lpTargetObj->m_SkillHardenTime	= 0;
				lpTargetObj->m_SkillHarden		= 0;
				lpTargetObj->m_ViewSkillState	&= ~0x20;
				GCMagicCancelSend(lpTargetObj, 51);
			}
		}
	}

	if( selfdefense == TRUE && bDamageReflect == FALSE )
	{
		if( gObjTargetGuildWarCheck(lpObj, lpCallObj) == FALSE )
		{
			gObjCheckSelfDefense(lpObj, lpCallObj->m_Index);
		}
	}

	// 0.96.40: as classes 131 a 134 (Blood Castle) sempre empurram o alvo
	if( lpObj->Class >= 131 && lpObj->Class <= 134 )
	{
		gObjAddMsgSendDelay(lpTargetObj, 4, lpObj->m_Index, 100);
		gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
	}
	else if( AttackDamage >= 5 )
	{
		if( lpTargetObj->Type == OBJTYPE_MONSTER ) // 대상자가 몬스터
		{
			if( (rand()%26) == 0 )
			{
				gObjAddMsgSendDelay(lpTargetObj, 4, lpObj->m_Index, 100);
			}
		}
		else
		{
			if( (rand()%4) == 0 )
			{
				if( gObjUniriaSprite(lpTargetObj) == FALSE )
				{
					MSBFlag = 1;
				}
			}
		}
	}

	if( bManaChange )
	{
		GCManaSend(lpTargetObj->m_Index, (short)lpTargetObj->Mana, 0xFF, 0, (WORD)lpTargetObj->BP);
	}

	if( magicsend )
	{
		GCMagicAttackNumberSend(lpObj, skill, lpTargetObj->m_Index, skillSuccess);
	}

	if( lpObj->Type == OBJTYPE_CHARACTER )
	{
		if( lpObj->m_Change == 9 )
		{
			GCMagicAttackNumberSend(lpObj, 3, lpTargetObj->m_Index, 1);
		}
	}

	if( lpObj->Class == CLASS_ELF && lpObj->Level == 1 && AttackDamage > 10 )
	{
		LogAdd("error-Level1 : [%s][%s] Str:%d %d %d %d %d %d %d", lpObj->AccountID, lpObj->Name, lpObj->Strength,
			lpObj->m_AttackDamageMinRight, lpObj->m_AttackDamageMaxRight, lpObj->m_AttackDamageMinLeft, lpObj->m_AttackDamageMaxLeft,
			lpObj->m_AttackDamageMax, lpObj->m_AttackDamageMin);
	}

	lpObj->m_Rest = 0;
	if( AttackDamage > 0 )
	{
		// 0.96.40: target damage reflection (defense excellent), as message 10 with the value
		int AttackDamage2 = (int)((float)AttackDamage*lpTargetObj->DamageReflect/100);
		if( AttackDamage2 )
		{
			gObjAddMsgSendDelay(lpTargetObj, 10, lpObj->m_Index, 10, AttackDamage2);
		}

		gObjLifeCheck(lpTargetObj, lpObj, AttackDamage, 0, MSBFlag, MsgDamage);
	}
	else
	{
		GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, MsgDamage);
	}

	// 0.96.40: whoever ran out of life because of their own hit (wing, Satan, Dinorant)
	if( lpObj->Life <= 0 && lpObj->Type == OBJTYPE_CHARACTER )
	{
		if( lpObj->m_CheckLifeTime <= 0 )
		{
			lpObj->lpAttackObj		= lpTargetObj;
			lpObj->m_CheckLifeTime	= 3;
		}
	}

	return TRUE;
}
