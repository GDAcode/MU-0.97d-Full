//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLATTACK.CPP
// Split from protocol.cpp in T04: attack, damage, action, magic and teleport (T40, T42). Functions moved unchanged.
//----------------------------------------------------------------------------
#include "stdafx.h"
#include <stdio.h>
#include "..\\Include\\Prodef.h"
#include "..\\Include\\SProdef.h"
#include "..\\Common\\winutil.h"
#include "..\\Include\\GMProtocol.h"
#include "..\\Include\\Public.h"
#include "User.h"
#include "Sprotocol.h"
#include "DSProtocol.h"
#include "wsGameServer.h"
#include "wsJoinServerCli.h"
#include "Gamemain.h"
#include "BloodCastle.h"
#include "MapItem.h"
#include "Protocol.h"
#include "WhisperCash.h"
#include "PartyClass.h"
#include "Event.h"
#include "GMMng.h"
#include "giocp.h"
#include "Npctalk.h"
#include "GuildClass.h"
#include "MagicDamage.h"
#include "DBSockMng.h"
#include "ChaosBox.h"
#include "ConMember.h"
#include "SimpleModulus.h"
#include "BattleGround.h"
#include "BattleSoccer.h"
#include "NSerialCheck.h"
#include "ObjUseSkill.h"
#include "Gate.h"

//----------------------------------------------------------------------------
// E X T E R N
//----------------------------------------------------------------------------
extern CwsGameServer	wsGServer;
extern wsJoinServerCli  wsJServerCli;
extern wsJoinServerCli  wsDataCli;

extern CWhisperCash	WhisperCash;
extern PartyClass		gParty;
extern CGuildClass		Guild;
extern CMagicDamage	MagicDamageC;

extern char gStalkProtocolId[];
extern BOOL gStalkProtocol;

extern CSimpleModulus g_SimpleModulusCS;
extern CSimpleModulus g_SimpleModulusSC;


extern CBattleSoccer*  gBSGround[];
extern NSerialCheck	gNSerialCheck[];


extern BOOL gObjMonsterRegen(LPOBJECTSTRUCT lpObj);
//----------------------------------------------------------------------------
// F U N C T I O N
//----------------------------------------------------------------------------

void MsgSendV2(LPOBJECTSTRUCT lpObj, LPBYTE Msg, int size);

void PChatProc(LPPMSG_CHATDATA lpChat, short aIndex);
void CGChatRecv(LPPMSG_CHATDATA_NUMBER lpMsg, int aIndex);
void CGChatWhisperRecv(LPPMSG_CHATDATA_WHISPER lpMsg, int aIndex);
void CGLiveClient(LPPMSG_CLIENTTIME lpClientTime, short aIndex);
void CGCheckMainRecv(LPPMSG_CHECK_MAINEXE_RESULT lpMsg, int aIndex);


// 서버 공지 0 : 하단, 1:왼쪽 
void GCServerMsgStringSend(char *szMsg, int aIndex, BYTE type);


void CGClientMsg(LPPMSG_CLIENTMSG lpMsg, int aIndex);
void PEchoProc(BYTE *aMsg, int aLen, short aIndex);
void PMoveProc(LPPMSG_MOVE lpMove, int aIndex);
void CGAttack(LPPMSG_ATTACK lpMsg, int aIndex);
void CGActionRecv(LPPMSG_ACTION lpMsg, int aIndex);
void CSPJoinIdPassRequest(LPPMSG_IDPASS lpMsg, int aIndex);
void CGPCharacterCreate(LPPMSG_CHARCREATE lpMsg, int aIndex);
void CGPCharDel(LPPMSG_CHARDELETE lpMsg, int aIndex);
//void CSPCreateAccountRequest(LPPMSG_ACCOUNTREQUEST lpMsg, short aIndex);
void CGPCharacterMapJoinRequest(LPPMSG_CHARMAPJOIN lpMsg, int aIndex);
void CGMonsterJoin(LPPMSG_MONSTERJOIN lpMsg, short aIndex);
void CGItemGetRequest(LPPMSG_ITEMGETREQUEST lpMsg, int aIndex);
void CGInventoryItemMove(LPPMSG_INVENTORYITEMMOVE lpMsg, int aIndex);
void CGTalkRequestRecv(LPPMSG_TALKREQUEST lpMsg, int aIndex);
void CGBuyRequestRecv(LPPMSG_BUYREQUEST lpMsg, int aIndex);
void CGSellRequestRecv(LPPMSG_SELLREQUEST lpMsg, int aIndex);
void CGUseItemRecv(LPPMSG_USEITEM lpMsg, int aIndex);
void CGLevelUpPointAdd(LPPMSG_LVPOINTADD lpMsg, int aIndex);
void CGTeleportRecv(LPPMSG_TELEPORT lpMsg, int aIndex);
void CGPosMagicAttackRecv(LPPMSG_POSMAGIC lpMsg, int aIndex);
void GCInventoryItemDeleteSend(int aInex, BYTE pos, BYTE flag);
void CGDurationMagicRecv(LPPMSG_DURATION_MAGIC_RECV lpMsg, int aIndex);
void CSPPasswordQuestionQuery(LPPMSG_PASSQUESTION_QUERY lpMsg, int aIndex);
void CSPPasswordQuery(LPPMSG_PASSQUERY lpMsg, int aIndex);
void CSPPasswordChange(LPPMSG_PASSCHANGE lpMsg, int aIndex);
void CGPartyList(int aIndex);
void CGPartyListAll(int pnumber);
void CGPartyRequestResultRecv(LPPMSG_PARTYREQUESTRESULT lpMsg, int aIndex);
void CGPartyDelUser(LPPMSG_PARTYDELUSER lpMsg, int aIndex);

void CGGuildRequestRecv(LPPMSG_GUILDJOINQ lpMsg, int aIndex);
void CGGuildRequestResultRecv(LPPMSG_GUILDQRESULT lpMsg, int aIndex);
void CGGuildMasterAnswerRecv(LPPMSG_GUILDMASTERANSWER lpMsg, int aIndex);
void CGGuildListAll(int pnumber);
void GCGuildDelUserSend(int aIndex);
void CGGuildMasterInfoSave(int aIndex, LPPMSG_GUILDINFOSAVE lpMsg);
void GCGuildMasterManagerRun(int aIndex);
void CGGuildDelUser(LPPMSG_GUILDDELUSER lpMsg, int aIndex);
void CGGuildMasterCreateCancel(int aIndex);
void GCGuildWarRequestSend(char *GuildName, int aIndex);
void GCGuildWarRequestSendRecv(LPPMSG_GUILDWARSEND_RESULT lpMsg, int aIndex);
void GCGuildWarScore(int aIndex);

void GCPartyDelUserSend(int aIndex);
void CGTradeRequestSend(LPPMSG_TRADE_REQUEST lpMsg, int aIndex);
BOOL GCTradeResponseSend(BYTE response, int aIndex, char* id);
void CGTradeMoneyRecv(LPPMSG_TRADE_GOLD lpMsg, int aIndex);
void CGTradeResponseRecv(LPPMSG_TRADE_RESPONSE lpMsg, int aIndex);
BOOL GCTradeMoneyOther(int aIndex, DWORD money);

BOOL GCTradeOkButtonSend(int aIndex, BYTE flag);
void CGTradeOkButtonRecv(LPPMSG_TRADE_OKBUTTON lpMsg, int aIndex);
void GCJoinResult(BYTE result, int aIndex);


void CGClientCloseMsg(LPPMSG_CLIENTCLOSE lpMsg, int aIndex);


void GCUserWarehouseSend(LPOBJECTSTRUCT lpObj);
void CGWarehouseMoneyInOut(int aIndex, LPPMSG_WAREHOUSEMONEYINOUT lpMsg);
void GCWarehouseInventoryMoneySend(int aIndex, BYTE result, int money, int wmoney);

void CGChaosBoxItemMixButtonClick(int aIndex);
void CGChaosBoxUseEnd(int aIndex);


extern void gSetBattleTeamMaster(int ground, int team, char * szname, LPGUILD_INFO lpGuild);
extern void gObjChaosItemSet(int aIndex, int itempos, BYTE set_byte);
extern BYTE gObjChaosBoxInsertItemPos(int aIndex, CItem item, int pos, int source);



//----------------------------------------------------------------------------
// [0x15] 캐릭터가 공격을 했다.
void CGAttack(LPPMSG_ATTACK lpMsg, int aIndex)
{
	LPOBJECTSTRUCT lpObj, lpTargetObj;
	//BYTE Dis;

	int usernumber;
	usernumber = MAKEWORD(lpMsg->NumberL,lpMsg->NumberH);

	if(usernumber< 0 || (usernumber > (MAX_OBJECT-1))) 
	{
		LogAdd("error :%s %d %d", __FILE__, __LINE__, usernumber);
		return;
	}

	if( !gObj[usernumber].Live ) 
	{	// 죽어있는 유저라면
		return;
	}
	
	lpObj = &gObj[aIndex];

	// 0.96.40 (0x00425541): instead of 0.78.02's fixed 350 ms, the hit is measured against the
	// character's m_DetectSpeedHackTime (gObjCalCharacter), only for those with a weapon in hand.
	int iTimeCalc = GetTickCount()-lpObj->m_LastAttackTime;

	if( iTimeCalc < lpObj->m_DetectSpeedHackTime && iTimeCalc != 0 && lpObj->HaveWeaponInHand )
	{
		lpObj->m_DetectCount++;
		lpObj->m_SumLastAttackTime += iTimeCalc;

		if( lpObj->m_DetectCount > gHackCheckCount )
		{
			lpObj->m_DetectedHackKickCount++;
			lpObj->m_SpeedHackPenalty = gSpeedHackPenalty;

			if( gIsKickDetecHackCountLimit )
			{
				if( lpObj->m_DetectedHackKickCount > gDetectedHackKickCount )
				{
					LogAddTD("[%s][%s] %s Kick DetecHackCountLimit Over User (%d)",
						lpObj->AccountID, lpObj->Name, lMsg.Get(1900+lpObj->Class), lpObj->m_DetectedHackKickCount);
					CloseClient(aIndex);
					return;
				}
			}
			LogAddTD("[%s][%s] %s Attack Speed Is Wrong Normal (%d)(%d) Penalty %d",
				lpObj->AccountID, lpObj->Name, lMsg.Get(1900+lpObj->Class),
				lpObj->m_DetectSpeedHackTime, lpObj->m_SumLastAttackTime/lpObj->m_DetectCount, lpObj->m_SpeedHackPenalty);
		}
		lpObj->m_LastAttackTime = GetTickCount();
	}
	else
	{
		lpObj->m_SumLastAttackTime = 0;
		lpObj->m_DetectCount = 0;
	}
	lpObj->m_LastAttackTime = GetTickCount();

	// with IsIgnorePacketHackDetect on, the penalty hits are discarded
	if( bIsIgnorePacketSpeedHackDetect && lpObj->m_SpeedHackPenalty > 0 )
	{
		lpObj->m_SpeedHackPenalty--;
		LogAddTD("[%s][%s] %s Apply Attack Speed Penalty (%d left)",
			lpObj->AccountID, lpObj->Name, lMsg.Get(1900+lpObj->Class), lpObj->m_SpeedHackPenalty);
		return;
	}

	lpTargetObj = &gObj[usernumber];
	lpObj->Dir  = lpMsg->DirDis & 0x07;	// SECURITY FIX N10 (2026-12-03): 8 directions only
	
	GCActionSend(lpObj, lpMsg->AttackAction, aIndex);
	gObjAttack(lpObj, lpTargetObj, NULL, 0, 0);

	lpObj->UseMagicNumber = 0;
}

// [0x15] 공격을 했을때 입은 데미지를 공격한 자와 공격 당한자에게 보낸다.
void GCDamageSend(int aIndex, int TargetIndex, int AttackDamage, int MSBFlag)
{
	GCDamageSend(aIndex, TargetIndex, AttackDamage, MSBFlag, 0);
}

// 0.96.40 (0x00425880): the 3 high bits of DamageH carry MSBDamage (0x80 critical, 0x40
// excellent, 0x20 missed; the 0x10 "ignored defense" falls in bit 4 of the damage itself).
void GCDamageSend(int aIndex, int TargetIndex, int AttackDamage, int MSBFlag, int MSBDamage)
{
	PMSG_ATTACKRESULT pResult;

	// [0x15] 공격을 가한/당한 유저에게 결과를 알린다.
	pResult.h.c = PMHC_BYTE;
	pResult.h.headcode = 0x15;
	pResult.h.size = sizeof( pResult );
	
	pResult.NumberH = HIBYTE(TargetIndex);
	pResult.NumberL = LOBYTE(TargetIndex);
	pResult.DamageH = HIBYTE(AttackDamage);
	pResult.DamageL = LOBYTE(AttackDamage);
	if( MSBFlag )
	{
		pResult.NumberH &= 0x7F;
		pResult.NumberH |= 0x80;
	}	
	if( MSBDamage )
	{
		pResult.DamageH &= 0x1F;
		pResult.DamageH |= (BYTE)MSBDamage;
	}
	if( gObj[TargetIndex].Type == OBJTYPE_CHARACTER )
		DataSend(TargetIndex, (LPBYTE)&pResult, pResult.h.size);

	// 0.96.40 (0x00425880): hit dealt or taken by the watched player (command 216) also goes
	// to the GMs
	if( cManager.m_iWatchIndex == TargetIndex || cManager.m_iWatchIndex == aIndex )
		cManager.DataSend((LPBYTE)&pResult, pResult.h.size);

	if( gObj[aIndex].Type == OBJTYPE_CHARACTER )
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
}


// [0xF3][0x07] 데미지 값을 보낸다.
void GCDamageSend(int aIndex, int damage)
{
	if( gObj[aIndex].Type != OBJTYPE_CHARACTER ) return;

	PMSG_DAMAGE	pDamage;

	pDamage.h.c = PMHC_BYTE;
	pDamage.h.headcode = 0xF3;
	pDamage.subcode = 0x07;
	pDamage.h.size = sizeof(pDamage);
	pDamage.DamageH = HIBYTE( damage );
	pDamage.DamageL = LOBYTE( damage );
	
	DataSend(aIndex, (LPBYTE)&pDamage, pDamage.h.size);
}


// [0x16] 누군가가 공격에 죽음을 당했다면 (공격을 가한 유저에게 겨험치를 보낸다)
void GCKillPlayerExpSend(int aIndex, int TargetIndex, int exp, int AttackDamage, int MSBFlag)
{
	PMSG_KILLPLAYER		pkillMsg;	// 
	
	// 0.96.40 (0x00425A70): 0x16 goes encrypted (C3); in C1 the client complains via F1 03.
	// In Blood Castle (maps 11 to 16) the experience also adds to the bridge (0x00425B39).
	if( CHECK_BLOODCASTLE(gObj[aIndex].MapNumber) )
	{
		g_BloodCastle.AddExperience(aIndex, exp);
	}
	pkillMsg.h.c		= PMHCE_BYTE;
	pkillMsg.h.headcode	= 0x16;
	pkillMsg.h.size		= sizeof(pkillMsg);
	pkillMsg.NumberH	= HIBYTE( TargetIndex );
	pkillMsg.NumberL	= LOBYTE( TargetIndex );
	pkillMsg.ExpH		= HIBYTE( exp ) ;
	pkillMsg.ExpL		= LOBYTE( exp ) ;
	pkillMsg.DamageH    = HIBYTE( AttackDamage );
	pkillMsg.DamageL    = LOBYTE( AttackDamage );
	
	if( MSBFlag )
	{
		pkillMsg.NumberH &= 0x7F;
		pkillMsg.NumberH |= 0x80;
	}

	// 공격한 유저에게 경험치를 준다.
	DataSend(aIndex, (LPBYTE)&pkillMsg, pkillMsg.h.size);
}

// [0x17] 누가 죽었다고 알린다.
void GCDiePlayerSend(LPOBJECTSTRUCT lpObj, int TargetIndex)
{
	PMSG_DIEPLAYER  pDieMsg;

	// 뷰포트에 있는 유저들한테 누군가가 죽었다고 알린다.
	pDieMsg.h.c			= PMHC_BYTE;
	pDieMsg.h.headcode	= 0x17;
	pDieMsg.h.size		= sizeof( pDieMsg );
	pDieMsg.NumberH		= HIBYTE( TargetIndex );
	pDieMsg.NumberL		= LOBYTE( TargetIndex );
	
	MsgSendV2(lpObj, (LPBYTE)&pDieMsg, pDieMsg.h.size);
	if( lpObj->Type == OBJTYPE_CHARACTER )
		DataSend(lpObj->m_Index, (LPBYTE)&pDieMsg, pDieMsg.h.size);
}


//----------------------------------------------------------------------------
// [0x18] 캐릭터가 특별한 동작을 취한다고 알린다.
void GCActionSend(LPOBJECTSTRUCT lpObj, BYTE ActionNumber, int aIndex)
{
	PMSG_ACTIONRESULT	pActionResult;
		
	// 공격했다면 뷰포트안의 유저들에게 나의 동작을 알린다.
	pActionResult.h.headcode	= 0x18;
	pActionResult.h.c			= PMHC_BYTE;
	pActionResult.h.size		= sizeof( pActionResult );
	pActionResult.NumberH		= HIBYTE(aIndex);
	pActionResult.NumberL		= LOBYTE(aIndex);
	pActionResult.ActionNumber	= ActionNumber;
	
	pActionResult.Dir = lpObj->Dir;

	MsgSendV2(lpObj, (LPBYTE)&pActionResult, pActionResult.h.size);	
}

//----------------------------------------------------------------------------
// [0x18] 캐릭터가 특별한 동작을 취한다고 알렸다.
void CGActionRecv(LPPMSG_ACTION lpMsg, int aIndex)
{
	PMSG_ACTIONRESULT	pResult;

	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) )
	{
		LogAdd("error : move protocol index error %s %d",__FILE__, __LINE__);
		return;
	}
	LPOBJECTSTRUCT	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];
	//if( PacketCheckTime(lpObj) == FALSE ) return;

	pResult.h.c = PMHC_BYTE;
	pResult.h.headcode = 0x18;
	pResult.h.size = sizeof( pResult);
	pResult.ActionNumber = lpMsg->ActionNumber;

	pResult.NumberH = HIBYTE(aIndex);
	pResult.NumberL = LOBYTE(aIndex);

	lpObj->m_ActionNumber = lpMsg->ActionNumber;
	lpObj->Dir            = lpMsg->Dir & 0x07;	// SECURITY FIX N10 (2026-12-03): 8 directions only
	pResult.Dir           = lpObj->Dir;

	if( lpObj->m_ActionNumber == AT_SIT1 )
	{
		lpObj->m_ViewState = 2;
		lpObj->m_Rest      = lpObj->m_ActionNumber;
	}
	else if( lpObj->m_ActionNumber == AT_POSE1 )
	{
		lpObj->m_ViewState = 3;
		lpObj->m_Rest      = lpObj->m_ActionNumber;
	}
	else if( lpObj->m_ActionNumber == AT_HEALING1 )
	{
		lpObj->m_ViewState = 4;
		lpObj->m_Rest      = lpObj->m_ActionNumber;
	}

	int MVL = MAXVIEWPORTOBJECT;
	if( lpObj->Type == OBJTYPE_MONSTER ) MVL = MAX_MONVIEWPORTOBJECT;

	for( int n=0; n<MVL; n++ )
	{
		if( lpObj->VpPlayer2[n].type == OBJTYPE_CHARACTER )
		{
			if( lpObj->VpPlayer2[n].state != OBJST_NONE &&
				lpObj->VpPlayer2[n].state != OBJST_DIED &&
				lpObj->VpPlayer2[n].state != OBJST_DIECMD )
			{
				if( DataSend(lpObj->VpPlayer2[n].number, (LPBYTE)&pResult, pResult.h.size) == FALSE )
				{
					//LogAdd("error : index: %d number : %d",  aIndex, lpObj->VpPlayer2[n].number);
				}
			}
		}
	}
	
}

//----------------------------------------------------------------------------
// [0x19] 마법 공격
// 0.96.40 (0x00425F60): the player sends the skill number (not the position in the list); the monster
// still sends the position. Before the skill, the attack area and the speed limit.
void CGMagicAttack(LPPMSG_MAGICATTACK lpMsg, int aIndex)
{
	LPOBJECTSTRUCT	lpObj;
	int				usernumber;
	CMagicInf *		lpMagic;

	usernumber = MAKEWORD(lpMsg->NumberL, lpMsg->NumberH);

	if(usernumber< 0 || (usernumber > (MAX_OBJECT-1)))
	{
		LogAdd("error :%s %d %d", __FILE__, __LINE__, usernumber);
		return;
	}

	if( (!gObj[usernumber].Live) || (gObj[usernumber].Connected < 2) ) {

		return;
	}

	if( gObj[aIndex].CloseCount >= 0 ) return;

	lpObj = &gObj[aIndex];

	if( gObjCheckAttackArea(aIndex, usernumber) )
	{
		lpObj->m_NotAttackAreaCount++;

		if( gIsKickNotAttackAreaCountLimit )
		{
			if( lpObj->m_NotAttackAreaCount >= gNotAttackAreaKickCount )
			{
				LogAddTD("[%s][%s] Kick NotAttackAreaKickCount Over User (%d)", lpObj->AccountID, lpObj->Name, lpObj->m_NotAttackAreaCount);
				CloseClient(lpObj->m_Index);
				return;
			}
		}
		if( bIsIgnorePacketSpeedHackDetect )
		{
			return;
		}
	}

	if( lpObj->Type == OBJTYPE_CHARACTER )
	{
		lpMagic = gObjGetMagicSearch(lpObj, lpMsg->MagicNumber);
		if( lpMagic == NULL )
		{
			return;
		}
		if( MagicDamageC.SkillGetRequireClass(lpObj->Class, lpObj->ChangeUP, lpMagic->m_Skill) < 1 ) return;
	}
	else
	{
		lpMagic = gObjGetMagic(lpObj, lpMsg->MagicNumber);
		if( lpMagic == NULL )
		{
			return;
		}
	}

	if( lpMagic->m_Skill != AT_SKILL_CROSSBOW )
	{
		if( gObjUseSkill.SpeedHackCheck(aIndex) == FALSE ) return;
	}

	gObjUseSkill.UseSkill(aIndex, usernumber, lpMagic);
}

// [0x19] 1:1 마법 공격 
void GCMagicAttackNumberSend(LPOBJECTSTRUCT lpObj, BYTE MagicNumber, int usernumber, BYTE skillsuccess)
{
	PMSG_MAGICATTACK_RESULT	pAttack;

	// 0.96.40 (0x00426200): sent encrypted (C3).
	pAttack.h.c           = PMHCE_BYTE;
	pAttack.h.headcode    = 0x19;
	pAttack.h.size        = sizeof( pAttack );
	pAttack.MagicNumber   = MagicNumber;
	pAttack.SourceNumberH = HIBYTE(lpObj->m_Index);
	pAttack.SourceNumberL = LOBYTE(lpObj->m_Index);	
	pAttack.TargetNumberH = HIBYTE(usernumber);
	pAttack.TargetNumberL = LOBYTE(usernumber);
	pAttack.TargetNumberH &= 0x7F;
	if( skillsuccess )
	{
		pAttack.TargetNumberH |= 0x80;
	}
	
	if( lpObj->Type == OBJTYPE_CHARACTER )
		DataSend(lpObj->m_Index, (LPBYTE)&pAttack, pAttack.h.size);

	MsgSendV2(lpObj, (LPBYTE)&pAttack, pAttack.h.size);
}

// 지정된 위치에 마법을 사용
void CGPosMagicAttackRecv(LPPMSG_POSMAGIC lpMsg, int aIndex)
{
	LPOBJECTSTRUCT	lpObj;

	// 상대편 번호가 잘못들어왔다면
	if(aIndex < 0 || (aIndex> (MAX_OBJECT-1))) 
	{
		LogAdd("Error:%s %d %d", __FILE__, __LINE__, aIndex);
		return;
	}
	
	lpObj = &gObj[aIndex];
	
	if( lpObj->Teleport ) return;

	//------------------------------------------------------------
	// 전사가 스킬을 썼을때는 다르게 처리해야함..
	//------------------------------------------------------------
	CMagicInf *lpMagic;

	lpMagic = gObjGetMagic(lpObj, lpMsg->MagicNumber);
	if( lpMagic == NULL )
	{
		return;
	}

	if( lpMagic->m_Skill != AT_SKILL_CROSSBOW )
	{
		if( GetTickCount()-lpObj->m_LastAttackTime < 300 ) return;
		lpObj->m_LastAttackTime = GetTickCount();
	}

	int usemana;
	usemana = gObjMagicManaUse(lpObj, lpMagic);
	if( usemana >= 0 )
	{
		if( gObjPosMagicAttack(lpObj, lpMagic, lpMsg->MapX, lpMsg->MapY) == TRUE)
		{
			lpObj->UseMagicNumber = lpMagic->m_Skill;
			lpObj->UseMagicTime   = GetTickCount();
			lpObj->UseMagicCount  = 0;
			lpObj->Mana = (float)usemana;
			GCManaSend(lpObj->m_Index, (short)lpObj->Mana, 0xFF, 0);
		}
	}
}

//////////////////////////////////////////////////////////////////////////////
// [0x1B] 나를 보는 유저들에게 지속 마법에 대한 헤제를 알린다.
void GCMagicCancelSend(LPOBJECTSTRUCT lpObj, BYTE MagicNumber)
{
	PMSG_MAGICCANCEL	pMsg;

	pMsg.h.c = PMHC_BYTE;
	pMsg.h.headcode = 0x1B;
	pMsg.h.size = sizeof( pMsg );
	pMsg.MagicNumber = MagicNumber;
	pMsg.NumberH = HIBYTE(lpObj->m_Index);
	pMsg.NumberL = LOBYTE(lpObj->m_Index);
	
	if( lpObj->Type == OBJTYPE_CHARACTER )
		DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

	MsgSendV2(lpObj, (LPBYTE)&pMsg, pMsg.h.size);
}

//////////////////////////////////////////////////////////////////////////////
// [0x1C] 공간 이동을 사용했다.
void CGTeleportRecv(LPPMSG_TELEPORT lpMsg, int aIndex)
{
	//LogAdd("공간 이동 프로토콜 Recv %s %d", gObj[aIndex].Name, lpMsg->MoveNumber);
	// 0.96.40 (0x00426450): the destination is what the client sends (the source replaced it with the current position
	// when TESTSERVER is 1); it must be within 8 tiles, on a free tile and outside a safe zone; spends
	// mana and AG; 0x19 goes as C3.
	if( lpMsg->MoveNumber == 0 )
	{
		LPOBJECTSTRUCT lpObj = &gObj[aIndex];
		CMagicInf *lpMagic;
		BYTE x, y;

		PMSG_MAGICATTACK_RESULT	pAttack;

		pAttack.h.c           = PMHCE_BYTE;
		pAttack.h.headcode    = 0x19;
		pAttack.h.size        = sizeof( pAttack );
		pAttack.MagicNumber   = AT_SKILL_TELEPORT;
		pAttack.SourceNumberH = HIBYTE(aIndex);
		pAttack.SourceNumberL = LOBYTE(aIndex);
		pAttack.TargetNumberH = HIBYTE(aIndex);
		pAttack.TargetNumberL = LOBYTE(aIndex);

		lpMagic  = gObjGetMagicSearch(lpObj, AT_SKILL_TELEPORT);

		x = lpMsg->MapX;
		y = lpMsg->MapY;

		if( gObjCheckTeleportArea(aIndex, x, y) == FALSE )
		{
			LogAddC(LOGC_RED, "[%s][%s] Try Teleport Not Move Area [%d,%d]", lpObj->AccountID, lpObj->Name, x, y);
			GCTeleportSend(lpObj, 0, lpObj->MapNumber, (BYTE)lpObj->X, (BYTE)lpObj->Y, lpObj->Dir);
		}
		else if( lpMagic != NULL )
		{
			int usemana = gObjMagicManaUse(lpObj, lpMagic);
			if( usemana >= 0 )
			{
				int usebp = gObjMagicBPUse(lpObj, lpMagic);
				if( usebp >= 0 )
				{
					if( lpObj->Type == OBJTYPE_CHARACTER )
						DataSend(aIndex, (LPBYTE)&pAttack, pAttack.h.size);

					MsgSendV2(lpObj, (LPBYTE)&pAttack, pAttack.h.size);
					gObjTeleportMagicUse(aIndex, x, y);
					lpObj->Mana = (float)usemana;
					lpObj->BP   = usebp;
					GCManaSend(lpObj->m_Index, (short)lpObj->Mana, 0xFF, 0, (WORD)lpObj->BP);
				}
			}
		}
	}
	else
	{
		// 0.96.40 (0x004266F7): before moving, checks the gate's level, map and distance; if not
		// allowed, the client gets 0x1C with the position it was already at
		if( gGateC.CheckGateLevel(aIndex, lpMsg->MoveNumber) == FALSE )
		{
			gObjClearViewport(&gObj[aIndex]);
			GCTeleportSend(&gObj[aIndex], lpMsg->MoveNumber, gObj[aIndex].MapNumber, (BYTE)gObj[aIndex].X, (BYTE)gObj[aIndex].Y, gObj[aIndex].Dir);
		}
		else
		{
			gObjMoveGate(aIndex, lpMsg->MoveNumber);
		}
	}
}

//////////////////////////////////////////////////////////////////////////////
// [0x1C] 공간 이동을 사용한 결과
void GCTeleportSend(LPOBJECTSTRUCT lpObj, BYTE MoveNumber, BYTE MapNumber,BYTE MapX, BYTE MapY, BYTE Dir)
{
	if( lpObj->Type != OBJTYPE_CHARACTER ) return;

	PMSG_TELEPORT_RESULT	pMsg;
	//BYTE sendbuf[256];

	pMsg.h.c		= PMHCE_BYTE;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.h.headcode = 0x1C;
	pMsg.MoveNumber = MoveNumber;
	pMsg.MapNumber  = MapNumber;
	pMsg.MapX		= MapX;
	pMsg.MapY		= MapY;
	pMsg.Dir		= Dir;

	if( MoveNumber == 0 )
	{
		DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	}
	else
	{
		DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

		/*memcpy( sendbuf, (LPBYTE)&pMsg, pMsg.h.size );

		LPBYTE pMsgBuffer;
		pMsgBuffer = (LPBYTE)(&pMsg);
		int iSize = g_SimpleModulusSC.Encrypt( sendbuf+2, pMsgBuffer+2, pMsg.h.size-2);
		if( iSize > 0 )
		{
			pMsg.h.size	= iSize+2;
			pMsg.h.c    = 0xC3;
			memcpy( sendbuf, (LPBYTE)&pMsg, 2);
			DataSend(lpObj->m_Index, sendbuf, iSize+2);
		}*/
	}
}

// [0x1D] 클라이언트가 누가누가 공격당했다고 알린다.
// 0.96.40 (0x00426DB0): the header gained the Serial; the player sends the skill number; the skill
// used before is no longer checked, the time limit went from 4 to 8 seconds and no longer disconnects; a target
// repeated in the same packet disconnects; skill 24 goes through the speed limit on each new shot.
void CGBeattackRecv(LPBYTE lpRecv, int aIndex, int magic_send)
{
	LPPMSG_BEATTACK_COUNT	lpCount = (LPPMSG_BEATTACK_COUNT)lpRecv;
	int	lOfs;
	CMagicInf *lpMagic;
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	if( lpCount->h.headcode != 0x1D )
	{
		LogAdd("error-L3 %s %d", __FILE__, __LINE__);
		return;
	}
	if( lpCount->Count < 1 ) {
		LogAdd("error-L3 %s %d", __FILE__, __LINE__);
		return;
	}
	if( lpCount->Count > 5 ) lpCount->Count = 5;

	int tNumber;
	int n;

	lOfs = sizeof(PMSG_BEATTACK_COUNT);
	LPPMSG_BEATTACK	lpMsg;

	if( lpObj->Type == OBJTYPE_CHARACTER )
	{
		lpMagic = gObjGetMagicSearch(lpObj, lpCount->MagicNumber);
	}
	else
	{
		lpMagic = gObjGetMagic(lpObj, lpCount->MagicNumber);
	}
	if( lpMagic == NULL )
	{
		LogAdd("error-L3 %s %d", __FILE__, __LINE__);
		return;
	}
	if( lpObj->Type == OBJTYPE_CHARACTER )
	{
		if( MagicDamageC.SkillGetRequireClass(lpObj->Class, lpObj->ChangeUP, lpMagic->m_Skill) < 1 )
		{
			LogAddC(LOGC_RED, lMsg.Get(495), lpObj->AccountID, lpObj->Name, lpMagic->m_Skill);
			gObjUserKill(aIndex);
			return;
		}

		if( (GetTickCount()-lpObj->UseMagicTime) > (1000*8) )
		{
			LogAddC(LOGC_RED, "Too long time passed after casting magic. [%s][%s] (%d)(%d)",
				lpObj->AccountID, lpObj->Name, lpMagic->m_Skill, GetTickCount()-lpObj->UseMagicTime);
			return;
		}
		if( lpObj->UseMagicCount > 4 )
		{
			return;
		}
		lpObj->UseMagicCount++;
	}

	if( lpMagic->m_Skill != AT_SKILL_STORM &&
		lpMagic->m_Skill != AT_SKILL_EVIL &&
		lpMagic->m_Skill != AT_SKILL_HELL &&
		lpMagic->m_Skill != 13 &&
		lpMagic->m_Skill != 14 &&
		lpMagic->m_Skill != AT_SKILL_FLAME &&
		lpMagic->m_Skill != AT_SKILL_CROSSBOW &&
		lpMagic->m_Skill != 50 &&
		lpMagic->m_Skill != AT_SKILL_FLASH &&
		lpMagic->m_Skill != AT_SKILL_WHEEL &&
		lpMagic->m_Skill != 47 &&
		lpMagic->m_Skill != 43 &&
		lpMagic->m_Skill != 42 &&
		lpMagic->m_Skill != 52 &&
		lpMagic->m_Skill != 55 )
	{
		LogAdd("error-L3 %s %d", __FILE__, __LINE__);
		return;
	}

	if( lpMagic->m_Skill == AT_SKILL_CROSSBOW )
	{
		int NSAttackSerial = lpCount->Serial;

		if( lpObj->OSAttackSerial >= 255 && (lpObj->OSAttackSerial-lpCount->Serial) > 50 )
		{
			lpObj->OSAttackSerial = -1;
		}

		if( lpObj->OSAttackSerial < NSAttackSerial )
		{
			lpObj->OSAttackSerial = (short)NSAttackSerial;

			int iTimeCalc = GetTickCount()-lpObj->m_LastAttackTime;

			if( iTimeCalc < lpObj->m_DetectSpeedHackTime && iTimeCalc != 0 )
			{
				lpObj->m_DetectCount++;
				lpObj->m_SumLastAttackTime += iTimeCalc;

				if( lpObj->m_DetectCount > gHackCheckCount )
				{
					lpObj->m_DetectedHackKickCount++;

					if( gIsKickDetecHackCountLimit )
					{
						if( lpObj->m_DetectedHackKickCount > gDetectedHackKickCount )
						{
							LogAddTD("[%s][%s] %s Kick DetecHackCountLimit Over User (%d)",
								lpObj->AccountID, lpObj->Name, lMsg.Get(1900+lpObj->Class), lpObj->m_DetectedHackKickCount);
							CloseClient(aIndex);
							return;
						}
					}
					LogAddTD("[%s][%s] %s Attack Speed Is Wrong Magic3 (%d)(%d) Penalty %d",
						lpObj->AccountID, lpObj->Name, lMsg.Get(1900+lpObj->Class),
						lpObj->m_DetectSpeedHackTime, lpObj->m_SumLastAttackTime/lpObj->m_DetectCount, lpObj->m_SpeedHackPenalty);
				}
				lpObj->m_LastAttackTime = GetTickCount();
			}
			else
			{
				lpObj->m_SumLastAttackTime = 0;
				lpObj->m_DetectCount = 0;
			}
			lpObj->m_LastAttackTime = GetTickCount();
		}
	}

	if( bIsIgnorePacketSpeedHackDetect )
	{
		if( lpObj->m_SpeedHackPenalty > 0 )
		{
			lpObj->m_SpeedHackPenalty--;
			LogAddTD("[%s][%s] %s Apply Attack Speed Penalty (%d left)",
				lpObj->AccountID, lpObj->Name, lMsg.Get(1900+lpObj->Class), lpObj->m_SpeedHackPenalty);
			return;
		}
	}

	int lOfs2 = lOfs;
	int pTarNumber[128];

	for( n=0; n<lpCount->Count; n++)
	{
		lpMsg = (LPPMSG_BEATTACK)(lpRecv+lOfs2);
		pTarNumber[n] = MAKEWORD(lpMsg->NumberL, lpMsg->NumberH);
		lOfs2 += sizeof(PMSG_BEATTACK);
	}

	for( n=0; n<lpCount->Count; n++)
	{
		lpMsg = (LPPMSG_BEATTACK)(lpRecv+lOfs);
		tNumber = MAKEWORD(lpMsg->NumberL, lpMsg->NumberH);

		for( int i=0; i<lpCount->Count; i++)
		{
			if( n != i && pTarNumber[i] == tNumber )
			{
				LogAddTD("[%s][%s] %s Detect Hack : Multi Attack",
					lpObj->AccountID, lpObj->Name, lMsg.Get(1900+lpObj->Class));
				CloseClient(lpObj->m_Index);
				return;
			}
		}

		if( tNumber >= 0 && tNumber < MAX_OBJECT-1 )
		{
			if( lpMagic->m_Skill == 55 )
			{
				gObjUseSkill.MaGumSkillDefenseDown(aIndex, tNumber, lpMagic->m_Level);
				gObjAttack(lpObj, &gObj[tNumber], lpMagic, 1, 1, 0);
			}
			else if( magic_send )
			{
				gObjAttack(lpObj, &gObj[tNumber], lpMagic, 1, 1, 0);
			}
			else gObjAttack(lpObj, &gObj[tNumber], lpMagic, 0, 1, 0);
		}
		lOfs += sizeof(PMSG_BEATTACK);
	}
}

// [0x1E] 지속 마법 발사
// 0.96.40 (0x00427870): the player sends the skill number; goes through the speed limit (except
// skill 24) and the EnableSkill list; spends mana and AG and replies in C3 (CObjUseSkill::UseSkill).
void CGDurationMagicRecv(LPPMSG_DURATION_MAGIC_RECV lpMsg, int aIndex)
{
	CMagicInf *lpMagic;
	LPOBJECTSTRUCT lpObj= &gObj[aIndex];

	if( lpObj->Teleport ) return;

	if( lpObj->Type == OBJTYPE_CHARACTER )
	{
		lpMagic = gObjGetMagicSearch(lpObj, lpMsg->MagicNumber);
	}
	else
	{
		lpMagic = gObjGetMagic(lpObj, lpMsg->MagicNumber);
	}
	if( lpMagic == NULL )
	{
		return;
	}

	lpObj->UseMagicNumber = 0;

	if( lpMagic->m_Skill != AT_SKILL_CROSSBOW )
	{
		if( gObjUseSkill.SpeedHackCheck(aIndex) == FALSE ) return;
	}

	if( gObjUseSkill.EnableSkill(lpMagic->m_Skill) == FALSE ) return;

	gObjUseSkill.UseSkill(aIndex, lpMagic, lpMsg->X, lpMsg->Y, lpMsg->Dir);
}

// 0.96.40 (0x00426870, 0xB0): target teleport (skill 15). The packet carries the target index (WORD at
// +3) and the destination (+5, +6). The target must be in game, have the same PartyNumber as the user and the
// destination must pass the target's gObjCheckTeleportArea; if it does not, the target gets 0x1C with
// its own position. As in the binary, two characters without a party have the same PartyNumber (-1).
void CGTargetTeleportRecv(LPBYTE aRecv, int aIndex)
{
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];
	LPOBJECTSTRUCT lpTargetObj;
	CMagicInf *lpMagic;

	int  iTargetIndex = MAKEWORD(aRecv[3], aRecv[4]);
	BYTE x = aRecv[5];
	BYTE y = aRecv[6];

	PMSG_MAGICATTACK_RESULT	pAttack;

	pAttack.h.c           = PMHCE_BYTE;
	pAttack.h.headcode    = 0x19;
	pAttack.h.size        = sizeof( pAttack );
	pAttack.MagicNumber   = 15;
	pAttack.SourceNumberH = HIBYTE(aIndex);
	pAttack.SourceNumberL = LOBYTE(aIndex);
	pAttack.TargetNumberH = HIBYTE(iTargetIndex);
	pAttack.TargetNumberL = LOBYTE(iTargetIndex);

	lpMagic = gObjGetMagicSearch(lpObj, 15);

	// SECURITY FIX N12 (2026-12-03): check the skill before anything else, and never send 0x1C to the
	// target when the request is refused (it froze any player and flooded the log).
	if( lpMagic == NULL ) return;

	if( gObjIsConnectedGP(iTargetIndex) == FALSE )
	{
		LogAddC(LOGC_RED, "[%s][%s] Try Target Teleport Not Move Area [%d,%d]", lpObj->AccountID, lpObj->Name, x, y);
		return;
	}

	lpTargetObj = &gObj[iTargetIndex];

	// SECURITY FIX (2026-12-02): two characters without a party (-1 == -1) counted as the same party, and
	// nothing checked map or distance, so anyone on the server could be pulled anywhere. Now: a real party,
	// same map, target on screen (15 cells) and destination near the caster (15 cells).
	if( lpObj->PartyNumber < 0 ||
		lpObj->PartyNumber != lpTargetObj->PartyNumber ||
		lpObj->MapNumber != lpTargetObj->MapNumber ||
		gObjCalDistance(lpObj, lpTargetObj) > 15 ||
		abs((int)lpObj->X - (int)x) > 15 || abs((int)lpObj->Y - (int)y) > 15 )
	{
		return;
	}

	if( gObjCheckTeleportArea(iTargetIndex, x, y) == FALSE )
	{
		LogAddC(LOGC_RED, "[%s][%s] Try Target Teleport Not Move Area [%d,%d]", lpObj->AccountID, lpObj->Name, x, y);
		return;
	}

	int usemana = gObjMagicManaUse(lpObj, lpMagic);
	if( usemana < 0 ) return;

	int usebp = gObjMagicBPUse(lpObj, lpMagic);
	if( usebp < 0 ) return;

	if( lpObj->Type == OBJTYPE_CHARACTER )
		DataSend(aIndex, (LPBYTE)&pAttack, pAttack.h.size);

	MsgSendV2(lpObj, (LPBYTE)&pAttack, pAttack.h.size);
	gObjTeleportMagicUse(iTargetIndex, x, y);
	lpObj->Mana = (float)usemana;
	lpObj->BP   = usebp;
	GCManaSend(lpObj->m_Index, (short)lpObj->Mana, 0xFF, 0, (WORD)lpObj->BP);
}
