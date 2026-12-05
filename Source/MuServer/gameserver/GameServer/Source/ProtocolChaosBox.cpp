//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLCHAOSBOX.CPP
// Split from protocol.cpp in T04: Chaos Box (T37). Functions moved unchanged.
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

// 카오스박스에 있는 아이템을 보낸다.
void GCUserChaosBoxSend(LPOBJECTSTRUCT lpObj)
{
	PMSG_SHOPITEMCOUNT	pMsg;
	BYTE				SendByte[1024];
	
	if( lpObj->m_IfState.type != I_CHAOSBOX )
	{
		return;
	}		
	if( lpObj->m_IfState.type == I_CHAOSBOX && lpObj->m_IfState.state == 1 )
	{
		return;
	}
	int lOfs = sizeof( pMsg );
	
	pMsg.h.c			= PMHC_WORD;
	pMsg.h.headcode		= 0x31;
	pMsg.count			= 0;
	pMsg.Type			= 3;

	for( int n=0; n<MAX_CHAOSBOXITEMS; n++)
	{
		if( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			*(SendByte+lOfs) = n;
			lOfs += 1;
			ItemByteConvert( (SendByte+lOfs), lpObj->pChaosBox[n]);
			lOfs += 4;	// 0.96.40 (0x00423680): the item goes in 4 bytes
			pMsg.count++;
		}
	}
	pMsg.h.sizeH		= HIBYTE(lOfs);
	pMsg.h.sizeL		= LOBYTE(lOfs);
	memcpy(SendByte, &pMsg, sizeof( pMsg ));
	DataSend(lpObj->m_Index, (LPBYTE)SendByte, lOfs);
}

//----------------------------------------------------------------------------
//
//----------------------------------------------------------------------------
// [0x86] 카오스 박스 아이템의 믹스 버튼을 눌렀다.
void CGChaosBoxItemMixButtonClick(int aIndex)
{
	BOOL fail=TRUE;
	BOOL MixResult2;

	if( gObjIsConnectedGP(aIndex) == FALSE )
	{
		LogAddC(LOGC_RED, "error-L3 [%s][%d]", __FILE__,__LINE__);
		return;
	}
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	// SECURITY FIX (2026-12-03): mixing only with the chaos box open (audit N3)
	if( lpObj->m_IfState.use == 0 || lpObj->m_IfState.type != I_CHAOSBOX )
	{
		return;
	}

	// 0.96.40 (0x00423890): um mix por vez
	if( lpObj->ChaosLock == TRUE )
	{
		LogAdd("[%s][%s] Already Used Chaos", lpObj->AccountID, lpObj->Name);
		GCServerMsgStringSend(lMsg.Get(710), lpObj->m_Index, 1);
		return;
	}

	PMSG_CHAOSMIXRESULT	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x86;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Result		= 0x00;

	// 0.96.40: wing, fruit and Dinorant come before everything
	if( WingChaosMix(lpObj) == TRUE ) return;
	if( CircleChaosMix(lpObj) == TRUE ) return;
	if( PegasiaChaosMix(lpObj) == TRUE ) return;

	// 0.96.40: convite do Devil Square
	if( gDevilSquareEvent )
	{
		int eventitemcount;
		int itemlevel;
		int Ret = CheckDevilSquareItem(lpObj, eventitemcount, itemlevel);
		if( Ret != 0 )
		{
			if( Ret == 3 )
			{
				pMsg.Result = 0x07;
				DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
				LogAdd("[DevilSquare] DiffLevel Devil's Key or Eyes [%d]", eventitemcount);
				lpObj->ChaosLock = FALSE;
				return;
			}
			if( Ret == 2 )
			{
				pMsg.Result = 0x07;
				DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
				LogAdd("[DevilSquare] Not Found Chaos Gem [%d]", eventitemcount);
				lpObj->ChaosLock = FALSE;
				return;
			}
			if( eventitemcount > 2 )
			{
				pMsg.Result = 0x03;
				DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
				LogAdd("[DevilSquare] Too many Devil's Key or Eyes [%d]", eventitemcount);
				lpObj->ChaosLock = FALSE;
				return;
			}
			if( lpObj->Level < 10 )
			{
				pMsg.Result = 0x04;
				DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
				lpObj->ChaosLock = FALSE;
				return;
			}
			DevilSquareEventChaosMix(lpObj, Ret, itemlevel);
			return;
		}
		if( eventitemcount > 1 )
		{
			pMsg.Result = 0x06;
			DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
			lpObj->ChaosLock = FALSE;
			return;
		}
	}

	// Blood Castle (0x00423B27): a mistura da capa (pergaminho do Arcanjo + osso + Jewel of Chaos)
	int iRET_VAL = g_BloodCastle.CheckChoasMixItem(aIndex);
	if( CHECK_BLOODCASTLE(iRET_VAL+(MAP_INDEX_BLOODCASTLE1-1)) )
	{
		// SECURITY FIX (2026-12-03): when the cloak was requested from the DataServer the lock stays until it
		// arrives (ItemSerialCreateRecv), so the ingredients cannot be taken out meanwhile (audit N4)
		if( g_BloodCastle.BloodCastleChaosMix(aIndex, iRET_VAL) == false )
		{
			lpObj->ChaosLock = FALSE;
		}
		return;
	}
	switch( iRET_VAL )
	{
	case 9 :
	case 10 :
	case 11 :
		pMsg.Result = 0x0A;
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	case 12 :
		pMsg.Result = 0x08;
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	case 13 :
		pMsg.Result = 0x0B;
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	case 14 :
		pMsg.Result = 0x09;
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	// 0.96.40: +10 e +11
	if( PlusItemLevelChaosMix(lpObj) != FALSE ) return;

	lpObj->ChaosLock = TRUE;

	// 0.96.40: with no value at all in the box there is no mix (result 7)
	if( ChaosBoxMix(lpObj, MixResult2) == 0 )
	{
		pMsg.Result		= 0x07;
		DataSend( aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	if( (lpObj->Money-lpObj->ChaosMoney) < 0 )
	{
		pMsg.Result		= 0x02;		// 돈이 모자르다.
		DataSend( aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
	}
	else
	{
		if( lpObj->ChaosSuccessRate> 0 )
		{
			if( lpObj->ChaosSuccessRate >= 100 ) lpObj->ChaosSuccessRate = 100;
			if( (rand()%100) <= (lpObj->ChaosSuccessRate-1) )
			{
				fail			= FALSE;

				pMsg.Result		= 0x01;

				int level = rand()%5;
				int Option1=0, Option2=0, Option3=0;

				if((rand()%100) < (6+(lpObj->ChaosSuccessRate/5)) ) Option1 = 1;
				if((rand()%100) < (4+(lpObj->ChaosSuccessRate/5)) ) Option2 = 1;	// 영석 바를때 행운

				int optionrand, optionc;

				optionc = (rand()%3);
				optionrand = (rand()%100);

				switch( optionc )
				{
				case 0 :
					if( optionrand < (4+(lpObj->ChaosSuccessRate/5)) ) Option3 = 3;	// 옵션
					break;
				case 1 :
					if( optionrand < (8+(lpObj->ChaosSuccessRate/5)) ) Option3 = 2;	// 옵션
					break;
				case 2 :
					if( optionrand < (12+(lpObj->ChaosSuccessRate/5)) ) Option3 = 1;	// 옵션
					break;
				}
				if( MixResult2 == TRUE )
				{
					int itemindex = rand()%3;
					int itemtype  = 0;
					if( itemindex == 0 ) itemtype = MAKE_ITEMNUM(12,0);
					else if( itemindex == 1 ) itemtype = MAKE_ITEMNUM(12,1);
					else if( itemindex == 2 ) itemtype = MAKE_ITEMNUM(12,2);
					ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0, itemtype, level, 255, Option1, Option2, Option3, -1, 0);
				}
				else
				{
					int itemindex = rand()%3;
					int itemtype  = 0;

					if( itemindex == 0 ) itemtype = MAKE_ITEMNUM(2,6);
					else if( itemindex == 1 ) itemtype = MAKE_ITEMNUM(4,6);
					else if( itemindex == 2 ) itemtype = MAKE_ITEMNUM(5,7);
					ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0, itemtype, level, 255, Option1, Option2, Option3, -1, 0);
				}
			}
		}

		lpObj->Money -= lpObj->ChaosMoney;
		GCMoneySend(lpObj->m_Index, lpObj->Money);

		if( fail == TRUE )
		{
			ChaosBoxItemDown(lpObj);
			GCUserChaosBoxSend(lpObj);
			DataSend( aIndex, (LPBYTE)&pMsg, pMsg.h.size);
			LogAddTD("[%s][%s] CBMix Fail %d Money : %d-%d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->Money, lpObj->ChaosMoney );
			lpObj->ChaosLock = FALSE;
		}
		else
		{
			// ChaosLock is only cleared when the item arrives from the DataServer (ItemSerialCreateRecv)
			LogAddTD("[%s][%s] CBMix Success Rate:%d Money : %d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
		}
		if( gChaosEvent )
			CBUPS_ItemRequest(lpObj->m_Index, lpObj->AccountID, lpObj->Name);
	}
	gObjInventoryCommit(lpObj->m_Index);
}

// [0x87] 카오스 박스 사용을 마쳤다.
void CGChaosBoxUseEnd(int aIndex)
{	
	if( gObjIsConnectedGP(aIndex) == FALSE ) 
	{
		LogAddC(LOGC_RED, "error-L3 [%s][%d]", __FILE__,__LINE__);
		return;
	}
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	PMSG_DEFAULT	pMsg;

	pMsg.h.c        = PMHC_BYTE;
	pMsg.h.headcode = 0x87;
	pMsg.h.size		= sizeof( pMsg );
	DataSend( aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	if( lpObj->m_IfState.use && lpObj->m_IfState.type == I_CHAOSBOX )
	{
		lpObj->m_IfState.use   = 0;
		lpObj->m_IfState.state = 0;
	}
	ChaosBoxInit(lpObj);
	gObjInventoryCommit(lpObj->m_Index);
}
