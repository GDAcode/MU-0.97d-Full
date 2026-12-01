//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLMOVE.CPP
// Split from protocol.cpp in T04: movement and position (T29). Functions moved unchanged.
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
//
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// 유저의 이동 패킷을 처리한다.
//----------------------------------------------------------------------------
void PMoveProc(LPPMSG_MOVE lpMove, int aIndex)
{
	PMSG_RECVMOVE	pMove;
	
	short n, pathtable;
	short ax, ay;
	int   sx, sy;	

	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) )
	{
		LogAdd("error-L3 : move protocol index error %s %d",__FILE__, __LINE__);
		return;
	}
	LPOBJECTSTRUCT	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	// 0.96.40 (0x00424470): no log on refusals; the minimum interval is 100 ms (was 200).
	if( lpObj->RegenOk > 0 ) return;
	if( GetTickCount()-lpObj->m_LastMoveTime < 100 ) return;
	if( lpObj->Teleport ) return;

	// 0.96.40: frozen (m_SkillHarden) does not move; the client is put back where it is
	if( lpObj->m_SkillHarden != 0 )
	{
		gObjSetPosition(lpObj->m_Index, lpObj->X, lpObj->Y);
		return;
	}

	lpObj->m_LastMoveTime = GetTickCount();

	lpObj->m_Rest    = 0;
	lpObj->PathCur   = 0;
	lpObj->Dir       = (lpMove->Path[0]>>4);
	lpObj->PathCount = (lpMove->Path[0]&0x0f);

	//#ifdef _DEBUG
	if( lpObj->PathCount > MAX_ROADPATH )
	{
		LogAdd("error-L3 : Path Count error %d id:%s %s %d", lpObj->PathCount, lpObj->AccountID, __FILE__, __LINE__);
		return;
	}
	for( n=0; n<MAX_ROADPATH; n++)
	{
		lpObj->PathX[n] = 0;
		lpObj->PathY[n] = 0;
		lpObj->PathOri[n] = 0;
	}
	//#endif

	// 시작 위치 세팅
	sx = lpMove->X;
	sy = lpMove->Y;	
	
	if( gObjCheckXYMapTile(lpObj) == TRUE ) return;
	
	ax = lpObj->PathX[0] = lpMove->X;
	ay = lpObj->PathY[0] = lpMove->Y;
	
	lpObj->PathDir[0] = lpObj->Dir;
	lpObj->PathStartEnd = 1;

	if( lpObj->PathCount > 0 ) 
	{
		lpObj->PathCur = 1; 
		lpObj->PathCount += 1;
	}

	for( n=1; n<lpObj->PathCount; n++)
	{
		if( n%2 == 1 )
			 pathtable = (lpMove->Path[(n+1)/2]>>4);
		else pathtable = (lpMove->Path[(n+1)/2]&0x0f);

		ax += RoadPathTable[pathtable*2];
		ay += RoadPathTable[(pathtable*2)+1];		

		lpObj->PathOri[n-1] = pathtable;
		lpObj->PathDir[n]   = (char)pathtable;
		lpObj->PathX[n]     = ax;
		lpObj->PathY[n]     = ay;
	}
	
	lpObj->TX     = (BYTE)ax;
	lpObj->TY     = (BYTE)ay;

	// 0.96.40 (0x00424704 onward): on the Blood Castle maps (11 to 16) movement depends on the event
	// state. Closed, nobody gets past Y 15. In game, before the start: whoever is already beyond
	// Y 17 goes back to the entrance (map gate) and nobody gets past Y 15; with the gate standing,
	// nobody gets past Y 76. Blocking means stopping in place and sending action 0x66.
	if( CHECK_BLOODCASTLE(lpObj->MapNumber) && lpObj->Type == OBJTYPE_CHARACTER )
	{
		int  iBridge = lpObj->MapNumber-MAP_INDEX_BLOODCASTLE1;
		BOOL bStop = FALSE;

		switch( g_BloodCastle.GetCurrentState(iBridge) )
		{
		case BLOODCASTLE_STATE_CLOSED :
			if( lpObj->TY > 15 ) bStop = TRUE;
			break;
		case BLOODCASTLE_STATE_PLAYING :
			if( lpObj->Y > 17 && !g_BloodCastle.CheckPlayStart(iBridge) )
			{
				gObjMoveGate(lpObj->m_Index, lpObj->MapNumber+(GATE_BLOODCASTLE_1-MAP_INDEX_BLOODCASTLE1));
				return;
			}
			if( lpObj->TY > 15 && !g_BloodCastle.CheckPlayStart(iBridge) ) bStop = TRUE;
			else if( lpObj->TY > 76 && g_BloodCastle.m_BridgeData[iBridge].m_bCASTLE_DOOR_LIVE ) bStop = TRUE;
			break;
		}

		if( bStop )
		{
			lpObj->m_Rest         = 1;
			lpObj->PathCur        = 0;
			lpObj->PathCount      = 0;
			lpObj->PathStartEnd   = 0;
			gObjSetPosition(lpObj->m_Index, lpObj->X, lpObj->Y);

			PMSG_ACTIONRESULT	pActionResult;
			PHeadSetB((LPBYTE)&pActionResult, 0x18, sizeof( pActionResult ));
			pActionResult.NumberH		= HIBYTE(aIndex);
			pActionResult.NumberL		= LOBYTE(aIndex);
			pActionResult.ActionNumber	= 0x66;
			pActionResult.Dir			= lpObj->Dir;
			DataSend(lpObj->m_Index, (LPBYTE)&pActionResult, sizeof(pActionResult));
			return;
		}
	}

	pMove.h.headcode	= 0x10;
	pMove.h.c			= PMHC_BYTE;
	pMove.h.size		= sizeof(pMove);
	pMove.NumberH		= HIBYTE(aIndex);
	pMove.NumberL		= LOBYTE(aIndex);
	pMove.X				= (BYTE)ax;
	pMove.Y				= (BYTE)ay;
	pMove.Path          = lpObj->Dir<<4;
	
	if( lpObj->Type == OBJTYPE_CHARACTER )
	{
		if( lpObj->m_IfState.use ) 
		{
			if( lpObj->m_IfState.type == I_SHOP )	// 상점 거래중이었다면..
			{
				lpObj->TargetShopNumber = -1;	// 상점거래를 취소한다.
				lpObj->m_IfState.type   = 0;
				lpObj->m_IfState.use    = 0;
			}
		}
		if( gObjPositionCheck(lpObj) == FALSE ) 
		{
			lpObj->PathCur  = 0; 
			lpObj->PathCount= 0;
			ax				= lpObj->X;
			ay				= lpObj->Y;
			lpObj->TX		= (BYTE)ax;
			lpObj->TY		= (BYTE)ay;			
			pMove.X			= (BYTE)ax;
			pMove.Y	  		= (BYTE)ay;
		}
		DataSend(aIndex, (LPBYTE)&pMove, pMove.h.size);
	}

	int MVL = MAXVIEWPORTOBJECT;
	if( lpObj->Type == OBJTYPE_MONSTER ) MVL = MAX_MONVIEWPORTOBJECT;

	// 나를 보고 있는 유저들에게 나의 행동을 보여준다.
	for( n=0; n<MVL; n++ )
	{
		if( lpObj->VpPlayer2[n].state == STVP_CREATE )
		{
			int number = lpObj->VpPlayer2[n].number;
			if( number >= 0 )	// 0.96.40: checks the number and sends only the character
			{
				if( (gObj[number].Connected > 1) && (gObj[number].Live) )	// 상대편이 접속해 있다면..
				{
					if( gObj[number].Type == OBJTYPE_CHARACTER )
						DataSend(lpObj->VpPlayer2[n].number, (LPBYTE)&pMove, pMove.h.size);
				}
				else
				{
					lpObj->VpPlayer2[n].number = -1;
					lpObj->VpPlayer2[n].state  = STVP_NONE;
					lpObj->VPCount2--;
				}
			}
		}
	}

	//---
	MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
	MapC[lpObj->MapNumber].SetStandAttr(lpObj->TX, lpObj->TY);
	lpObj->m_OldX = lpObj->TX;
	lpObj->m_OldY = lpObj->TY;
	lpObj->X  = sx;
	lpObj->Y  = sy;
	lpObj->m_ViewState = 0;
}

// 0.96.40 (0x0047CF50; gObjSetPosition in S5.4): puts the object at (x,y) through the 0x11 path.
void gObjSetPosition(int aIndex, int x, int y)
{
	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];
	PMSG_POSISTION_SET	pMove;

	pMove.h.c			= PMHC_BYTE;
	pMove.h.headcode	= 0x11;
	pMove.h.size		= sizeof( pMove );
	pMove.X				= (BYTE)x;
	pMove.Y				= (BYTE)y;

	lpObj->m_Rest = 0;

	MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
	MapC[lpObj->MapNumber].SetStandAttr(x, y);
	lpObj->m_OldX = x;
	lpObj->m_OldY = y;

	RecvPositionSetProc(&pMove, lpObj->m_Index);
}

//----------------------------------------------------------------------------
// 유저의 위치 세팅
//----------------------------------------------------------------------------
void RecvPositionSetProc(LPPMSG_POSISTION_SET lpMove, int aIndex)
{
	short n;


	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) )
	{
		LogAdd("error : move protocol index error %s %d",__FILE__, __LINE__);
		return;
	}
	LPOBJECTSTRUCT	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	if( PacketCheckTime(lpObj) == FALSE ) return;

	if( lpObj->Teleport ) return;
	// 시작 위치 세팅
	lpObj->X = lpMove->X;
	lpObj->Y = lpMove->Y;	
	
	if( gObjCheckXYMapTile(lpObj) == TRUE ) return;

	PMSG_RECV_POSISTION_SET pMove;

	pMove.h.headcode	= 0x11;
	pMove.h.c			= PMHC_BYTE;
	pMove.h.size		= sizeof(pMove);//lpMove->h.size+2;
	pMove.NumberH		= HIBYTE(aIndex);
	pMove.NumberL		= LOBYTE(aIndex);
	pMove.X				= (BYTE)lpMove->X;
	pMove.Y				= (BYTE)lpMove->Y;
		
	lpObj->TX     = (BYTE)lpMove->X;
	lpObj->TY     = (BYTE)lpMove->Y;

	// 0.96.40 (0x004250D0): the check is done here, with the new position already stored
	if( gObjPositionCheck(lpObj) == FALSE ) return;

	CreateFrustrum(lpObj->X,lpObj->Y, aIndex);

	if( lpObj->Type == OBJTYPE_CHARACTER )
		DataSend(aIndex, (LPBYTE)&pMove, pMove.h.size);

	int MVL = MAXVIEWPORTOBJECT;
	if( lpObj->Type == OBJTYPE_MONSTER ) MVL = MAX_MONVIEWPORTOBJECT;

	// 나를 보고 있는 유저들에게 나의 행동을 보여준다.
	for( n=0; n<MVL; n++ )
	{
		if( lpObj->VpPlayer2[n].type == OBJTYPE_CHARACTER)
		{
			if( lpObj->VpPlayer2[n].state == STVP_CREATE )
			{
				int number = lpObj->VpPlayer2[n].number;
				if( (gObj[number].Connected > 1) && (gObj[number].Live) )	// 상대편이 접속해 있다면..
					DataSend(lpObj->VpPlayer2[n].number, (LPBYTE)&pMove, pMove.h.size);
				else 
				{
					lpObj->VpPlayer2[n].number = -1;
					lpObj->VpPlayer2[n].state  = STVP_NONE;
					lpObj->VPCount2--;
				}
				
			}
		}
	}
	//---
	MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
	MapC[lpObj->MapNumber].SetStandAttr(lpObj->TX, lpObj->TY);
	lpObj->m_OldX = lpObj->TX;
	lpObj->m_OldY = lpObj->TY;
}
