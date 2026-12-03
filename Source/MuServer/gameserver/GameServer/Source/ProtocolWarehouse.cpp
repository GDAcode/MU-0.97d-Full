//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLWAREHOUSE.CPP
// Split from protocol.cpp in T04: warehouse (T36). Functions moved unchanged.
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

//////////////////////////////////////////////////////////////////////////////
// 창고 처리
//////////////////////////////////////////////////////////////////////////////
// [0x81] 돈을 입금시키거나 출금시킨다.
void CGWarehouseMoneyInOut(int aIndex, LPPMSG_WAREHOUSEMONEYINOUT lpMsg)
{
	int money=0;
	if( gObjIsConnected(aIndex) == FALSE ) 
	{
		LogAddC(LOGC_RED, "error-L3 [%s][%d]", __FILE__,__LINE__);
		GCWarehouseInventoryMoneySend(aIndex, 0x00, 0,0);
		return;
	}
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];
	money = lpMsg->Money;

	if( lpObj->m_IfState.state == 0 )
	{
		GCWarehouseInventoryMoneySend(aIndex, 0x00, 0,0);
		return;
	}
	// SECURITY FIX (2026-12-02): zen duplication. Only state was tested, and accepting a trade also sets
	// state = 1, so zen could be withdrawn from the (closed, already saved) vault during a trade and the vault
	// reloaded later with the old amount. The vault must be the open interface and its list loaded (state 1).
	if( lpObj->m_IfState.use == 0 || lpObj->m_IfState.type != I_WAREHOUSE || lpObj->m_IfState.state != 1 )
	{
		GCWarehouseInventoryMoneySend(aIndex, 0x00, 0,0);
		return;
	}
	switch( lpMsg->Type )
	{
	case 0 :	// 입금
		// 0.96.40 (0x00422CD0): up to 100,000,000 at a time
		if( money <= 0 || money > 100000000 )
		{
			GCWarehouseInventoryMoneySend(aIndex, 0x00, 0,0);
			return;
		}		
		// 1억 보다 크다면 입금이 안되게..
		if( (lpObj->WarehouseMoney+money > 100000000)  )
		{
			GCWarehouseInventoryMoneySend(aIndex, 0x00, 0,0);
			return;
		}
		// 자신의 돈이 있는지 확인한다.
		if( money > lpObj->Money )
		{
			GCWarehouseInventoryMoneySend(aIndex, 0x00, 0,0);
			return;
		}
		lpObj->Money -= money;
		lpObj->WarehouseMoney += money;
		break;
	case 1 :	// 출금
		// 0.96.40 (0x00422CD0): a locked vault does not allow withdrawing
		if( bCanWarehouseLock == TRUE )
		{
			if( lpObj->WarehouseLock == 1 )
			{
				GCWarehouseInventoryMoneySend(aIndex, 0x00, 0,0);
				GCServerMsgStringSend(lMsg.Get(1606), lpObj->m_Index, 1);
				return;
			}
		}
		if( money <= 0 || money > 100000000 )
		{
			GCWarehouseInventoryMoneySend(aIndex, 0x00, 0,0);
			return;
		}
		if( money > lpObj->WarehouseMoney )
		{
			GCWarehouseInventoryMoneySend(aIndex, 0x00, 0,0);
			return;
		}
		// SECURITY FIX (2026-12-02): refuse a withdrawal that would pass the zen cap (the excess would be lost).
		if( (__int64)lpObj->Money + money > MAX_ZEN )
		{
			GCWarehouseInventoryMoneySend(aIndex, 0x00, 0,0);
			return;
		}
		lpObj->WarehouseMoney -= money;
		lpObj->Money = gObjMoneyAddCapped(lpObj->Money, money);	// SECURITY FIX (2026-12-02): capped, int zen used to wrap to negative
		// 0.96.40: withdrawal pays the warehouse fee from the inventory or, failing that, from the warehouse itself;
		// if neither covers it, the withdrawal is undone
		{
			int rZen = GetWarehouseUsedHowMuch(lpObj->Level, lpObj->WarehousePW);
			if( (lpObj->Money-rZen) > 0 )
			{
				int oldmoney = lpObj->Money;
				lpObj->Money -= rZen;
				GCMoneySend(lpObj->m_Index, lpObj->Money);
				LogAdd("Get WareHouse Money(In Inventory) : %d - %d = %d", oldmoney, rZen, lpObj->Money);
			}
			else if( (lpObj->WarehouseMoney-rZen) > 0 )
			{
				int oldmoney = lpObj->WarehouseMoney;
				lpObj->WarehouseMoney -= rZen;
				LogAdd("Get WareHouse Money(In WareHouse) : %d - %d = %d", oldmoney, rZen, lpObj->WarehouseMoney);
				GCWarehouseInventoryMoneySend(aIndex, 0x01, lpObj->Money, lpObj->WarehouseMoney);
			}
			else
			{
				lpObj->WarehouseMoney += money;
				lpObj->Money -= money;
				GCWarehouseInventoryMoneySend(aIndex, 0x00, 0,0);
				char msg[255];
				wsprintf(msg, lMsg.Get(1605), rZen);
				GCServerMsgStringSend(msg, lpObj->m_Index, 1);
				return;
			}
		}
		break;
	default :
		GCWarehouseInventoryMoneySend(aIndex, 0x00, 0,0);
		return;
	}

	// 0.96.40: counts the movement
	lpObj->WarehouseCount++;
	GCWarehouseInventoryMoneySend(aIndex, 0x01, lpObj->Money, lpObj->WarehouseMoney);
}

// [0x81] 돈을 업데이트 시킨다.
void GCWarehouseInventoryMoneySend(int aIndex, BYTE result, int money, int wmoney)
{
	PMSG_MONEY	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x81;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Result     = result;
	pMsg.iMoney		= money; 
	pMsg.wMoney		= wmoney;
	DataSend( aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// [0x82] 창고 사용을 마쳤다.
void CGWarehouseUseEnd(int aIndex)
{	
	if( gObjIsConnectedGP(aIndex) == FALSE ) 
	{
		LogAddC(LOGC_RED, "error-L3 [%s][%d]", __FILE__,__LINE__);
		return;
	}
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	PMSG_DEFAULT	pMsg;

	pMsg.h.c        = PMHC_BYTE;
	pMsg.h.headcode = 0x82;
	pMsg.h.size		= sizeof( pMsg );
	DataSend( aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	// SECURITY FIX (2026-12-02): save the vault only if it really is the open, loaded interface. Before, 0x82
	// saved WarehouseMoney / the vault grid at any time (e.g. in the middle of a trade).
	if( lpObj->m_IfState.use && lpObj->m_IfState.type == I_WAREHOUSE && lpObj->m_IfState.state == 1 )
	{
		GDSetWarehouseList(aIndex);
	}
	//GJSetCharacterInfo(lpObj, aIndex);
	GDUserItemSave(lpObj);

	if( lpObj->m_IfState.use && lpObj->m_IfState.type == I_WAREHOUSE )
	{
		lpObj->m_IfState.use   = 0;
		lpObj->m_IfState.state = 0;
		lpObj->WarehouseSave   = FALSE;
	}
}

// 0.96.40 (0x004233A0; GCWarehouseStateSend in S5.4): vault lock state.
// On vault load: 0 = no password, 1 = with password and closed, 12 = with password and open.
void GCWarehouseStateSend(int aIndex, BYTE state)
{
	struct
	{
		PBMSG_HEAD	h;
		BYTE		State;
	} pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x83;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.State		= state;
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 0.96.40 (0x00423400, 0x83; GCWarehouseRecivePassword in S5.4): vault password.
// Type 0 opens with the password, 1 creates the password and 2 removes the password; 1 and 2 ask for the account's personal number.
// Replies via GCWarehouseStateSend: 10 wrong password, 11 already has password, 12 open, 13 wrong personal number.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Type;					// +3
	short		Pass;					// +4
	char		LastJoominNumber[10];	// +6
} PMSG_WAREHOUSEPASSSEND, *LPPMSG_WAREHOUSEPASSSEND;

// SECURITY FIX (2026-12-02): the 4-digit vault PIN (and the personal number) could be tried without limit.
// Now, per account: 5 wrong tries lock the vault PIN for 5 minutes and disconnect the player. The lock is
// kept by account name, so reconnecting does not reset it.
#include <map>
#include <string>
#define WH_PW_MAX_FAILS		5
#define WH_PW_LOCK_MS		(5*60*1000)
struct WH_PW_FAIL { int fails; DWORD lockUntil; };
static std::map<std::string, WH_PW_FAIL> s_WhPwFail;

static std::string WhPwKey(int aIndex)
{
	char id[MAX_IDSTRING+1];
	memcpy(id, gObj[aIndex].AccountID, MAX_IDSTRING);
	id[MAX_IDSTRING] = 0;
	for( int i = 0; id[i]; i++ ) id[i] = (char)tolower((unsigned char)id[i]);
	return std::string(id);
}

static BOOL WhPwIsLocked(int aIndex)
{
	std::map<std::string, WH_PW_FAIL>::iterator it = s_WhPwFail.find(WhPwKey(aIndex));
	if( it == s_WhPwFail.end() ) return FALSE;
	if( it->second.lockUntil != 0 && (int)(it->second.lockUntil - GetTickCount()) > 0 ) return TRUE;
	if( it->second.lockUntil != 0 ) s_WhPwFail.erase(it);	// lock expired
	return FALSE;
}

static void WhPwFail(int aIndex)
{
	WH_PW_FAIL & f = s_WhPwFail[WhPwKey(aIndex)];
	f.fails++;
	if( f.fails >= WH_PW_MAX_FAILS )
	{
		f.fails = 0;
		f.lockUntil = GetTickCount() + WH_PW_LOCK_MS;
		LogAddC(LOGC_RED, "[Warehouse] [%s][%s] %d wrong vault passwords: locked for 5 minutes, disconnected",
			gObj[aIndex].AccountID, gObj[aIndex].Name, WH_PW_MAX_FAILS);
		CloseClient(aIndex);
	}
}

static void WhPwOk(int aIndex)
{
	s_WhPwFail.erase(WhPwKey(aIndex));
}

void GCWarehouseRecivePassword(int aIndex, LPBYTE aRecv)
{
	LPPMSG_WAREHOUSEPASSSEND lpMsg = (LPPMSG_WAREHOUSEPASSSEND)aRecv;

	if( bCanWarehouseLock == FALSE ) return;

	if( WhPwIsLocked(aIndex) )
	{
		GCWarehouseStateSend(aIndex, (lpMsg->Type == 0x00) ? 10 : 13);
		return;
	}

	int pw = lpMsg->Pass;

	switch( lpMsg->Type )
	{
	case 0x00 :
		if( gObj[aIndex].WarehouseLock != 0 )
		{
			if( gObj[aIndex].WarehousePW == pw )
			{
				WhPwOk(aIndex);
				gObj[aIndex].WarehouseLock = 0;
				GCWarehouseStateSend(aIndex, 12);
			}
			else
			{
				GCWarehouseStateSend(aIndex, 10);
				WhPwFail(aIndex);
			}
		}
		break;
	case 0x01 :
		if( gObj[aIndex].WarehouseLock == 0 || gObj[aIndex].WarehouseLock == 0xFF )
		{
			char szJoomin[11];
			memset(szJoomin, 0, sizeof(szJoomin));
			memcpy(szJoomin, lpMsg->LastJoominNumber, 10);
			if( gObjTaiwanJoominCheck(aIndex, szJoomin) == FALSE )
			{
				GCWarehouseStateSend(aIndex, 13);
				WhPwFail(aIndex);
				return;
			}
			gObj[aIndex].WarehousePW   = pw;
			gObj[aIndex].WarehouseLock = 0;
			GCWarehouseStateSend(aIndex, 12);
		}
		else
		{
			GCWarehouseStateSend(aIndex, 11);
		}
		break;
	case 0x02 :
		{
			char szJoomin[11];
			memset(szJoomin, 0, sizeof(szJoomin));
			memcpy(szJoomin, lpMsg->LastJoominNumber, 10);
			if( gObjTaiwanJoominCheck(aIndex, szJoomin) == FALSE )
			{
				GCWarehouseStateSend(aIndex, 13);
				WhPwFail(aIndex);
				return;
			}
			gObj[aIndex].WarehouseLock = 0;
			gObj[aIndex].WarehousePW   = 0;
			GCWarehouseStateSend(aIndex, gObj[aIndex].WarehouseLock);
		}
		break;
	}
}
