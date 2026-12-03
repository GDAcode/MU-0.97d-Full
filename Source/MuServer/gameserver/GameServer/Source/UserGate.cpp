//----------------------------------------------------------------------------
// GAME SERVER - USERGATE.CPP
// Split out of user.cpp in T04: gate and map teleport (T30). Functions moved unchanged.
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
#include "BloodCastle.h"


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



// 0.96.40: the binary repeats this block on each gObjMoveGate refusal. The player stays where they are:
// the return point is the current spot, the viewport list is rebuilt and the client gets 0x1C with the
// position it was already at.
static void gObjMoveGateFail(LPOBJECTSTRUCT lpObj, int gt)
{
	lpObj->RegenMapNumber = lpObj->MapNumber;
	lpObj->RegenMapX = (BYTE)lpObj->X;
	lpObj->RegenMapY = (BYTE)lpObj->Y;

	gObjClearViewport(lpObj);
	GCTeleportSend(lpObj, gt, lpObj->MapNumber, (BYTE)lpObj->X, (BYTE)lpObj->Y, lpObj->Dir);

	if( lpObj->m_Change >= 0 )
	{
		gObjViewportListProtocolCreate(lpObj);
	}
	lpObj->RegenOk = 1;
}

// 맵이동을 사용했을때
// 0.96.40 (0x00477760): returns whether it moved. What changed from 0.78.02: every refusal replies
// to the client (before it exited silently); gates 58 to 61 require the already-used Devil Square invitation;
// Atlans does not accept Uniria nor Dinorant; Icarus requires wing or Dinorant, no Uniria and no
// transformation ring, and kills the summon; whoever moved is not pushed for 10 seconds.
BOOL gObjMoveGate(int aIndex, int gt)
{
	LPOBJECTSTRUCT lpObj;
	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	int  result;
	short x, y;
	BYTE  mapNumber=0;
	BYTE  dir;
	short level;
	int  userlevel = gObj[aIndex].Level;
	int  movefail=0;

	// Blood Castle (0x004777A6): whoever leaves the castle drops the Archangel weapon (or loses it, out of the game)
	if( CHECK_BLOODCASTLE(gObj[aIndex].MapNumber) )
	{
		if( g_BloodCastle.GetCurrentState(gObj[aIndex].MapNumber-MAP_INDEX_BLOODCASTLE1) == BLOODCASTLE_STATE_PLAYING )
			g_BloodCastle.SearchUserDropQuestItem(gObj[aIndex].m_Index);
		else
			g_BloodCastle.SearchUserDeleteQuestItem(gObj[aIndex].m_Index);
	}

	if( gObj[aIndex].RegenOk )
	{
		LogAdd("Regen OK %s %d", __FILE__, __LINE__);
		gObjMoveGateFail(lpObj, gt);
		return FALSE;
	}

	if( gGateC.IsGate(gt) == FALSE )
	{
		LogAdd(lMsg.Get(545), gt, __FILE__, __LINE__);
		gObjMoveGateFail(lpObj, gt);
		return FALSE;
	}

	// Devil Square: only whoever used the invitation enters
	if( gt >= 58 && gt <= 61 )
	{
		if( gObj[aIndex].m_bDevilSquareAuth == 0 )
		{
			LogAddTD("[DevilSquare] [%s][%s] Not Used DevilSquare Invitation In DevilSquare", gObj[aIndex].AccountID, gObj[aIndex].Name);
			return FALSE;
		}
		gObj[aIndex].m_bDevilSquareAuth = 0;
	}

	lpObj->m_MoveGateNumber = (BYTE)gt;
	result = gGateC.GetGate(gt, x, y, mapNumber, dir, level);
	// SECURITY FIX N18 (2026-12-03): never move the player to a map outside MapC[].
	if( result >= 0 && MapNumberCheck(mapNumber) == FALSE )
	{
		result = -1;
	}
	if( result < 0 )
	{
		LogAdd("error : %d (%s %d)", result, __FILE__, __LINE__);
		x = lpObj->X;
		y = lpObj->Y;
		mapNumber = lpObj->MapNumber;
		dir  = lpObj->Dir;
		movefail = 1;
	}

	// Atlans: mounted cannot enter
	if( mapNumber == 7 && lpObj->pInventory[EQUIPMENT_HELPER].IsItem() )
	{
		if( lpObj->pInventory[EQUIPMENT_HELPER].m_Type == MAKE_ITEMNUM(13,2) )
		{
			GCServerMsgStringSend(lMsg.Get(702), lpObj->m_Index, 1);
			gObjMoveGateFail(lpObj, gt);
			return FALSE;
		}
		if( lpObj->pInventory[EQUIPMENT_HELPER].m_Type == MAKE_ITEMNUM(13,3) )
		{
			GCServerMsgStringSend(lMsg.Get(1604), lpObj->m_Index, 1);
			gObjMoveGateFail(lpObj, gt);
			return FALSE;
		}
	}

	// Icarus: wing (12/0 to 12/6) or Dinorant, no Uniria and no transformation ring
	if( mapNumber == 10 )
	{
		if( ( lpObj->pInventory[EQUIPMENT_HELPER].m_Type != MAKE_ITEMNUM(13,3) &&
			  ( lpObj->pInventory[EQUIPMENT_WING].m_Type < MAKE_ITEMNUM(12,0) ||
				lpObj->pInventory[EQUIPMENT_WING].m_Type > MAKE_ITEMNUM(12,6) ) ) ||
			lpObj->pInventory[EQUIPMENT_HELPER].m_Type == MAKE_ITEMNUM(13,2) ||
			lpObj->pInventory[EQUIPMENT_RING_LEFT].m_Type == MAKE_ITEMNUM(13,10) ||
			lpObj->pInventory[EQUIPMENT_RING_RIGHT].m_Type == MAKE_ITEMNUM(13,10) )
		{
			GCServerMsgStringSend(lMsg.Get(1604), lpObj->m_Index, 1);
			gObjMoveGateFail(lpObj, gt);
			return FALSE;
		}
		if( lpObj->m_RecallMon >= 0 )
		{
			GCRecallMonLife(aIndex, 60, 0);
			gObjMonsterCallKill(aIndex);
		}
	}

	if( lpObj->Class == CLASS_MAGUMSA )
	{
		if( level > 0 )
		{
			level = ((level/3)*2);
		}
	}

	if( (level != 0) && ( userlevel < level) ) {
		char szTemp[256];
		wsprintf(szTemp, lMsg.Get(1117), level);
		GCServerMsgStringSend(szTemp, aIndex, 1);
		x = lpObj->X;
		y = lpObj->Y;
		mapNumber = lpObj->MapNumber;
		dir  = lpObj->Dir;
		movefail = 1;
	}

	if( gObj[aIndex].m_IfState.use )
	{
		x = lpObj->X;
		y = lpObj->Y;
		mapNumber = lpObj->MapNumber;
		dir  = lpObj->Dir;
		movefail = 1;
	}
	if( gObj[aIndex].DieRegen )
	{
		x = lpObj->X;
		y = lpObj->Y;
		mapNumber = lpObj->MapNumber;
		dir  = lpObj->Dir;
		movefail = 1;
	}

	lpObj->m_State = OBJST_DELCMD;
	if( movefail == 0 )
	{
		gObj[aIndex].X = x;
		gObj[aIndex].Y = y;
		gObj[aIndex].TX = x;
		gObj[aIndex].TX = y;
		gObj[aIndex].MapNumber = mapNumber;
		gObj[aIndex].Dir = dir;
		gObj[aIndex].PathCount = 0;
		gObj[aIndex].Teleport  = 0;

		gObjClearViewport(&gObj[aIndex]);
		GCTeleportSend(&gObj[aIndex], gt, mapNumber, (BYTE)gObj[aIndex].X, (BYTE)gObj[aIndex].Y, gObj[aIndex].Dir);

		if( lpObj->m_Change >= 0 )
		{
			gObjViewportListProtocolCreate(&gObj[aIndex]);
		}

		gObj[aIndex].RegenMapNumber = mapNumber;
		gObj[aIndex].RegenMapX = (BYTE)x;
		gObj[aIndex].RegenMapY = (BYTE)y;
		gObj[aIndex].RegenOk   = 1;
	}
	else
	{
		GCTeleportSend(&gObj[aIndex], gt, mapNumber, (BYTE)gObj[aIndex].X, (BYTE)gObj[aIndex].Y, gObj[aIndex].Dir);
		gObj[aIndex].RegenOk   = 1;
	}

	if( movefail == 0 )
	{
		if( gObj[aIndex].Type == OBJTYPE_CHARACTER )
		{
			gObj[aIndex].m_LastTeleportTime = 10;
		}
		return TRUE;
	}
	return FALSE;
}

// 강제로 map, x, y 좌표로 이동 시킨다.
void gObjTeleport(int aIndex, int map, int x, int y)
{
	if( aIndex < 0 || aIndex > MAX_OBJECT-1 ) return;
	
	LPOBJECTSTRUCT lpObj;
	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	if( !MapNumberCheck(map) ) 
	{
		LogAdd("error-L3 : %s %d", __FILE__, __LINE__);
		return;
	}

	if( lpObj->m_IfState.use==1 && lpObj->m_IfState.type == I_TRADE)
	{
		CGTradeCancelButtonRecv(lpObj->m_Index);
	}
	if( lpObj->m_IfState.use==1 && lpObj->m_IfState.type == I_WAREHOUSE)
	{
		CGWarehouseUseEnd(lpObj->m_Index);
	}
	//if( lpObj->m_IfState.use==1 && lpObj->m_IfState.type == I_GUILDCREATE )
	//if( lpObj->m_IfState.use==1 && lpObj->m_IfState.type == I_CHAOSBOX )
	//{
	//}
	
	//gObjViewportListProtocolDestroy(&gObj[aIndex]);
	lpObj->m_State = OBJST_DELCMD;
	gObj[aIndex].X = x;
	gObj[aIndex].Y = y;
	gObj[aIndex].TX = x;
	gObj[aIndex].TX = y;
	gObj[aIndex].MapNumber = map;
	gObj[aIndex].PathCount = 0;
	gObj[aIndex].Teleport  = 0;

	
	//gObjViewportListProtocolDestroy(&gObj[aIndex]);		
	//gObjClearViewport(&gObj[aIndex]);
	//gObjViewportClose(&gObj[aIndex]);
	gObjClearViewport(&gObj[aIndex]);
	GCTeleportSend(&gObj[aIndex], 1, map, (BYTE)gObj[aIndex].X, (BYTE)gObj[aIndex].Y, gObj[aIndex].Dir);
	
	if( lpObj->m_Change >= 0 )
	{
		gObjViewportListProtocolCreate(&gObj[aIndex]);
	}
	gObj[aIndex].RegenMapNumber = map;
	gObj[aIndex].RegenMapX = (BYTE)x;
	gObj[aIndex].RegenMapY = (BYTE)y;		
	gObj[aIndex].RegenOk   = 1;

	//char szTemp[256];
	//wsprintf(szTemp, "%d %d 로 이동 시킨다.", x, y);
	//GCServerMsgStringSend(szTemp, aIndex, 1);
}





//----------------------------------------------------------------------------
//[0xF3][0x12] 맵 이동시 데이터 로딩이 마쳐서 뷰포트 리스트를 재게 하라고 알린다.
void gObjMoveDataLoadingOK(int aIndex)
{
	if( gObj[aIndex].RegenOk == 1 )
	{
		gObj[aIndex].RegenOk = 2;
	}
}
