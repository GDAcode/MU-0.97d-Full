//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLTRADE.CPP
// Split from protocol.cpp in T04: trade (T35). Functions moved unchanged.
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
#include "BloodCastle.h"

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
BOOL GCTradeResponseSend(BYTE response, int aIndex, char* id, WORD level, int GuildNumber);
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
// [0x36] 물건 교환을 다른 사람에게 요청한다.
void CGTradeRequestSend(LPPMSG_TRADE_REQUEST lpMsg, int aIndex)
{
	int number;
	
	// 거래기능이 잠시 중단되었다면.
	if( bCanTrade == FALSE )
	{
		GCServerMsgStringSend(lMsg.Get(1149), aIndex, 1);	// 잠시 거래기능을 사용하실 수 없습니다
		GCServerMsgStringSend(lMsg.Get(1150), aIndex, 1);	// 곧 거래가 가능하도록 하겠습니다
		return;
	}

	// 종료중이면..
	if( gObj[aIndex].CloseType != -1 )
	{
		return;
	}

	LPOBJECTSTRUCT lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];
	if( PacketCheckTime(lpObj) == FALSE ) return;

	number = MAKEWORD(lpMsg->NumberL, lpMsg->NumberH);
	
	if( !CHECK_LIMIT(number, MAX_OBJECT) )
	{
		LogAdd("error : %s %d (%d)",__FILE__, __LINE__, number);
		return;
	}

	// 자신한테 거래를 요청할 수 없다.
	if( number == aIndex ) return;
	
	// 사용자가 있는지 검사.
	if( gObjIsConnected(number) == FALSE ) return;
	if( gObj[number].Type == OBJTYPE_MONSTER ) return;
	if( gObj[number].CloseCount >= 0 ) return;

	// 0.96.40 (0x0041D3B0): no trading with someone in Devil Square
	if( gObj[number].MapNumber == 9 )
	{
		GCServerMsgStringSend(lMsg.Get(711), aIndex, 1);
		return;
	}

	// Blood Castle (0x0041D55B): no trading in the castle after the entrance closes
	if( CHECK_BLOODCASTLE(gObj[aIndex].MapNumber) )
	{
		if( g_BloodCastle.GetCurrentState(gObj[aIndex].MapNumber-MAP_INDEX_BLOODCASTLE1) != BLOODCASTLE_STATE_CLOSED ||
			!g_BloodCastle.CheckCanEnter(gObj[aIndex].MapNumber-MAP_INDEX_BLOODCASTLE1) )
		{
			GCServerMsgStringSend(lMsg.Get(1181), aIndex, 1);
			return;
		}
	}

	// 거래 옵션 체크 
	if( (gObj[number].m_Option&OPTION_TRADE) != OPTION_TRADE )
	{
		GCTradeResponseSend(0x00, aIndex, gObj[number].Name, 0, 0);
		return;
	}

	// 자신이 요청하거나 거래중 일때 재 거래가 이루어 지지 않도록
	if( lpObj->m_IfState.use > 0 )
	{
		GCTradeResponseSend(0x03, aIndex, gObj[number].Name, 0, 0);
		return;
	}
	// 상대가 다른일을 하고 있을때도 거래가 이루어 지지 않도록
	if( gObj[number].m_IfState.use > 0 )
	{
		GCTradeResponseSend(0x02, aIndex, gObj[number].Name, 0, 0);
		return;
	}
	
	// 거래 요청중으로 설정한다.
	lpObj->m_IfState.use         = 1;
	lpObj->m_IfState.state       = 0;
	lpObj->m_IfState.type        = I_TRADE;
	lpObj->TargetNumber	         = number;
	gObj[number].m_IfState.use   = 1;
	gObj[number].m_IfState.state = 0;
	gObj[number].m_IfState.type  = I_TRADE;
	gObj[number].TargetNumber	 = aIndex;
	lpObj->m_InterfaceTime       = GetTickCount();
	gObj[number].m_InterfaceTime = GetTickCount();

	PMSG_TRADE_REQUESTSEND	pMsg;	

	pMsg.h.c = PMHCE_BYTE;
	pMsg.h.headcode = 0x36;
	pMsg.h.size = sizeof( pMsg );
	//pMsg.NumberH = HIBYTE(aIndex);
	//pMsg.NumberL = LOBYTE(aIndex);
	memcpy(pMsg.szId, gObj[aIndex].Name, MAX_IDSTRING);

	DataSend(number, (LPBYTE)&pMsg, pMsg.h.size);
	// 0.96.40: text 486 also carries each one's IP
	LogAddTD(lMsg.Get(486), gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[aIndex].Ip_addr, gObj[number].AccountID, gObj[number].Name, gObj[number].Ip_addr);
}

//----------------------------------------------------------------------------
// [0x37] 물건 교환에 응할 것 인지 답변을 받음
void CGTradeResponseRecv(LPPMSG_TRADE_RESPONSE lpMsg, int aIndex)
{
	int Result=1;
	int number;
	
	number = gObj[aIndex].TargetNumber;

	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) )
	{
		LogAdd("error-L1 : %d (A_ID:%s) %s %d",number, gObj[aIndex].AccountID, __FILE__, __LINE__);
		Result = 0;
		lpMsg->Response = 0x00;
	}

	if( !CHECK_LIMIT(number, MAX_OBJECT) )
	{	// 상대 번호가 에러라면... 거래 상태를 취소시킨다.
		if(gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == I_TRADE )
		{
			gObj[aIndex].m_IfState.use = 0;
			gObj[aIndex].TargetNumber  = -1;
		}
		LogAdd("error-L1 : target:%d (A_ID:%s) %s %d",number, gObj[aIndex].AccountID, __FILE__, __LINE__);
		Result = 0;
		lpMsg->Response = 0x00;
	}
	// SECURITY FIX (2026-12-02): trade state confusion / item duplication. TargetNumber is also set by party and
	// guild requests and never cleared, so 0x37 could "accept" a trade nobody asked for and switch the
	// inventory of a player who was in the vault or the chaos box (gObjInventoryTrans). A reply is only valid
	// while both sides are in a pending trade request with each other; anything else is ignored without
	// touching either side's state. This also stops the gObj[-1] accesses below when number is invalid.
	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) || !CHECK_LIMIT(number, MAX_OBJECT) )
	{
		return;
	}
	if( !(gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == I_TRADE && gObj[aIndex].m_IfState.state == 0) )
	{
		return;
	}
	if( !(gObj[number].m_IfState.use && gObj[number].m_IfState.type == I_TRADE && gObj[number].m_IfState.state == 0 &&
		gObj[number].TargetNumber == aIndex) )
	{
		return;
	}
	// 상대가 접속 중인지 체크
	if( gObjIsConnected(number) == FALSE ) 
	{	
		Result = 0;
		lpMsg->Response = 0x00;
	}	

	if( gObj[aIndex].CloseType != -1 )
	{
		Result = 0;
		lpMsg->Response = 0x00;
	}
	
	// 거래자와 너무 멀리 떨어져 있으면 안된다.
	if( (gObj[aIndex].X < gObj[number].X-2) || (gObj[aIndex].X > gObj[number].X+2) || 
		(gObj[aIndex].Y < gObj[number].Y-2) || (gObj[aIndex].Y > gObj[number].Y+2))
	{
		Result = 0;
		lpMsg->Response = 0x00;
	}

	
	// 둘다 교환창을 띄워라 
	// 이제부터 교환 시작

	// 취소를 눌렀다면 상대에게 결과를 알린다.
	if( lpMsg->Response == 0x00 )
	{
		GCTradeResponseSend(lpMsg->Response, number, gObj[aIndex].Name, 0, 0);
		Result = 0;
	}
	else {
		// 0.96.40 (0x0041D990): whoever accepts gets the other's level and guild
		GCTradeResponseSend(lpMsg->Response, number, gObj[aIndex].Name, gObj[aIndex].Level, gObj[aIndex].GuildNumber);
		GCTradeResponseSend(lpMsg->Response, aIndex, gObj[number].Name, gObj[number].Level, gObj[number].GuildNumber);
		Result = 1;
		for( int n=0; n<MAX_TRADEITEM; n++)
		{
			gObj[aIndex].Trade[n].Clear();
			gObj[number].Trade[n].Clear();
		}
		memset(gObj[aIndex].TradeMap, 0xff, 4*8);
		memset(gObj[number].TradeMap, 0xff, 4*8);

		gObj[aIndex].m_IfState.state = 1;
		gObj[number].m_IfState.state = 1;
		gObj[aIndex].TradeMoney      = 0;
		gObj[number].TradeMoney      = 0;
		gObjInventoryTrans(aIndex);
		gObjInventoryTrans(number);

		LogAddTD("[%s][%s] Trade Ready [%s][%s]", gObj[number].AccountID, gObj[number].Name, gObj[aIndex].AccountID, gObj[aIndex].Name);
	}
	
	// 취소일때는 둘다 상태를 없앤다.
	if( Result == 0 ) 
	{
		if( gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == I_TRADE)
		{
			gObj[aIndex].m_IfState.use    = 0;
			gObj[aIndex].TargetNumber	  = -1;
			LogAddL("Interface State : %d",gObj[aIndex].m_IfState.use);
		}
		
		// 상대가 나였다면..
		if( gObj[number].TargetNumber == aIndex )
		{
			if( gObj[number].m_IfState.use && gObj[number].m_IfState.type == I_TRADE)
			{
				gObj[number].m_IfState.use = 0;
				gObj[number].TargetNumber  = -1;
				LogAddL("Interface State : %d",gObj[number].m_IfState.use);
			}
		}
	}
}

//----------------------------------------------------------------------------
// [0x37] 물건 교환에 응할 것인지에 대한 결과
// 0.96.40 (0x0041E0D0): 0x14 bytes, with the level and guild number after the name
BOOL GCTradeResponseSend(BYTE response, int aIndex, char* id, WORD level, int GuildNumber)
{
	PMSG_TRADE_RESPONSE	pMsg;

	pMsg.h.c = PMHC_BYTE;
	pMsg.h.headcode = 0x37;
	pMsg.h.size = sizeof( pMsg );
	pMsg.Response = response;
	pMsg.Level = level;
	pMsg.GuildNumber = GuildNumber;
	memcpy(pMsg.Id, id, MAX_IDSTRING);

	return DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// [0x38] 상대방이 교환창에서 아이템을 삭제
BOOL GCTradeOtherDel(int aIndex, BYTE tradeindex)
{
	PMSG_TRADE_OTHER_DEL pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x38;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.TradeItemIndex = tradeindex;
	return DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// [0x39] 상대방이 교환창에 아이템을 올려놓았다.
BOOL GCTradeOtherAdd(int aIndex, BYTE tradeindex, BYTE iteminfo1, BYTE iteminfo2, BYTE iteminfo3, BYTE iteminfo4)
{
	PMSG_TRADE_OTHER_MOVE	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x39;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.TradeItemIndex = tradeindex;
	pMsg.ItemInfo[0] = iteminfo1;
	pMsg.ItemInfo[1] = iteminfo2;
	pMsg.ItemInfo[2] = iteminfo3;
	pMsg.ItemInfo[3] = iteminfo4;

	return DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// [0x3A] 돈을 교환창에 추가
void CGTradeMoneyRecv(LPPMSG_TRADE_GOLD lpMsg, int aIndex)
{
	PMSG_DEFRESULT pMsg;
	int money=0;

	if( PacketCheckTime(&gObj[aIndex]) == FALSE ) return;

	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) )
	{
		LogAdd("error : %s %d (%d)",__FILE__, __LINE__, aIndex);
		return ;
	}
	// 종료중이면..
	if( gObj[aIndex].CloseType != -1 )
	{
		LogAdd(lMsg.Get(487), gObj[aIndex].AccountID, gObj[aIndex].Name);
		return;
	}

	int number = gObj[aIndex].TargetNumber;

	if( !CHECK_LIMIT(number, MAX_OBJECT) )
	{
		LogAdd(lMsg.Get(488), gObj[aIndex].AccountID, gObj[aIndex].Name, number);
		return;
	}
	
	// 종료중이면..
	if( gObj[number].CloseType != -1 )
	{
		LogAdd(lMsg.Get(489), gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[number].AccountID, gObj[number].Name);
		return;
	}
	
	// 거래중이 아니라면..  취소
	if( !gObj[aIndex].m_IfState.use || (gObj[aIndex].m_IfState.type != I_TRADE )) return;	// SECURITY FIX (2026-12-02): was &&, so TradeMoney could be set from any other interface

	// 최대 거래 금액은 50000000 을 넘을수 없다.
	// 0.96.40 (0x0041E210): the cap is 100.000.000
	if( lpMsg->Money > 100000000 )
	{
		return;
	}
	
	money = lpMsg->Money;

	if( (int)gObj[aIndex].Money-money < 0 ) return;
	
	GCMoneySend(aIndex, gObj[aIndex].Money-money);

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x3A;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.result     = 0x01;	
	
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	if( number >= 0 )
	{
		gObj[aIndex].TradeMoney = money;
		gObj[aIndex].TradeOk = 0;
		gObj[number].TradeOk = 0;
		GCTradeOkButtonSend(number, 0x02);
		GCTradeOkButtonSend(aIndex, 0x00);
		GCTradeMoneyOther(number, gObj[aIndex].TradeMoney);
	}
}

//----------------------------------------------------------------------------
// [0x3B] 상대방이 교환창에 돈을 넣었다고 알린다.
BOOL GCTradeMoneyOther(int aIndex, DWORD money)
{
	PMSG_TRADE_OTHER_GOLD	pMsg;
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x3B;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Money		= money;

	return DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

BOOL GCTradeOkButtonSend(int aIndex, BYTE flag)
{
	PMSG_TRADE_OKBUTTON		pMsg;
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x3C;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Flag       = flag;

	return DataSend( aIndex, (LPBYTE)&pMsg, pMsg.h.size );
}

// 0x3C 학인 버튼을 변경했다.. 
// 0x01 : 
void CGTradeOkButtonRecv(LPPMSG_TRADE_OKBUTTON lpMsg, int aIndex)
{
	int number;
	
	number = gObj[aIndex].TargetNumber;
	if( number < 0 || number > MAX_OBJECT-1 ) return; 

	// 사용자가 있는지 검사.
	if( gObjIsConnected(&gObj[number]) == FALSE ) return;

	// 내가 거래 중 인지
	if( gObj[aIndex].m_IfState.use < 1 || gObj[aIndex].m_IfState.state != I_TRADE ) 
		return;
	
	// 상대가 거래 중 인지 
	if( gObj[number].m_IfState.use < 1 || gObj[number].m_IfState.state != I_TRADE ) 
		return;
	
	// 종료중이면..
	if( gObj[aIndex].CloseType != -1 )
	{
		return;
	}
	if( gObj[number].CloseType != -1 )
	{
		return;
	}

	if( lpMsg->Flag == 0x01 )	// 확인
	{	
		if( gObj[aIndex].TradeOk == 0 ) 
		{
			gObj[aIndex].TradeOk = 1;
			// 0.96.40 (0x0041E660)
			LogAddTD("[%s][%s] Trade Accept", gObj[aIndex].AccountID, gObj[aIndex].Name);
			GCTradeOkButtonSend(number, 0x01);
		}
	}
	else if( lpMsg->Flag == 0x00 ) // 확인 취소
	{	
		if( gObj[aIndex].TradeOk == 1 ) 
		{
			GCTradeOkButtonSend(number, 0x00);
			gObj[aIndex].TradeOk = 0;
		}
	}
	gObjTradeOkButton(aIndex);
}

//----------------------------------------------------------------------------
// [0x3D] 교환도중 상대방이 취소 버튼을 눌렀다.
void CGTradeCancelButtonRecv(int aIndex)
{	
	int number = gObj[aIndex].TargetNumber;


	/*
	// 내가 종료중이면..
	if( gObj[aIndex].CloseType != -1 )
	{
		return;
	}
	*/
	/*
	// 내가 거래 상태가 아니다.
	if( gObj[aIndex].m_IfState.state != I_TRADE )
	{
		CGTradeResult(aIndex, 0x00);
		CGTradeResult(number, 0x00);
		return;
	}
	
	// 상대방이 거래 상태가 아니다.
	if( gObj[number].m_IfState.state != I_TRADE )
	{
		CGTradeResult(aIndex, 0x00);
		CGTradeResult(number, 0x00);
		return;
	}
	*/
	gObjTradeCancel(aIndex);
	CGTradeResult(aIndex, 0x00);

	// 유저가 존재하면.
	if( number >= 0 ) 
	{
		gObjTradeCancel(number);
		CGTradeResult(number, 0x00);
	}
}

//----------------------------------------------------------------------------
// [0x3D] 교환도중 상대방이 취소 버튼을 눌렀다.
void CGTradeResult(int aIndex, BYTE result)
{
	PMSG_TRADE_RESULT	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x3D;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Result		= result;
	
	DataSend( aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}
