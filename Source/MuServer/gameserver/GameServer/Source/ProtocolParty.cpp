//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLPARTY.CPP
// Split out of protocol.cpp in T04: party (T44). Functions moved unchanged.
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

//----------------------------------------------------------------------------
// [0x40] 파티요청을 받는다.
void CGPartyRequestRecv(LPPMSG_PARTYREQUEST lpMsg, int aIndex)	// 0x0041E970
{
	int number;
	PMSG_PARTYREQUESTSEND	pMsg;

	number = MAKEWORD(lpMsg->NumberL, lpMsg->NumberH);
	if( number < 0 || number > MAX_OBJECT-1 ) return; 

	if( PacketCheckTime(&gObj[aIndex]) == FALSE ) return;

	// 사용자가 있는지 검사.
	if( gObjIsConnected(&gObj[number]) == FALSE ) {
		GCResultSend(aIndex, 0x41, 0x03);
		return;
	}
	if( gObj[aIndex].CloseCount >= 0 || gObj[number].CloseCount >= 0 ) 
	{
		GCResultSend(aIndex, 0x41, 0x00);
		return;
	}

	LogAddL("Party result : %d %d %d %d", gObj[aIndex].CloseCount, gObj[number].CloseCount, gObj[aIndex].Connected, gObj[number].Connected);
	LogAddL("%s %s", gObj[aIndex].Name, gObj[number].Name);
	// 자신이 요청하거나 거래중 일때도 
	
	if( gObj[aIndex].m_IfState.use > 0 ) {
		GCResultSend(aIndex, 0x41, 0x00);
		return;
	}
	
	// 다른일을 하고 있는지 체크 
	if( gObj[number].m_IfState.use > 0 ) {
		GCResultSend(aIndex, 0x41, 0x00);
		return;
	}
	
	if( (gObj[number].m_Option&OPTION_TRADE) != OPTION_TRADE )
	{
		GCResultSend(aIndex, 0x41, 0x01);
		return;
	}

	// 현재 파티 진행중 이고 리더가 아니면 리턴..
	if( gObj[aIndex].PartyNumber >= 0 ) 
	{
		int user, dbnumber;
		gParty.GetIndexUser(gObj[aIndex].PartyNumber, 0, user, dbnumber);
		if( (user < 0) || (user!=aIndex && gObj[aIndex].DBNumber!=dbnumber) )
		{
			GCResultSend(aIndex, 0x41, 0x00);
			return;
		}		
	}
	
	// 현재 파티 요청 중 이라면
	if( gObj[aIndex].PartyTargetUser >= 0 ) return;

	if( gObj[number].PartyNumber >= 0 ) {
		GCResultSend(aIndex, 0x41, 0x04);	// 상대가 다른 파티에 이미 가입되어 있습니다.
		return;
	}
	// 사용자가 있다면 사용자가 파티를 구성중인가 검사.
	//if( gObj[number].PartyNumber >= 0 ) return;
	if( gObj[number].PartyTargetUser >= 0 ) {
		GCResultSend(aIndex, 0x41, 0x00);
		return;
	}

		// 파티 구성원 중에 레벨이 제일 높은 사용자는?
	// 0.96.40 (0x0041ECCC, 0x0041EDAF, 0x0041EED7): the difference limit is 130 (0x82); the
	// PARTY_LENGTH in define.h is still the 0.78.02 120 and is not used here
	int maxlevel=0, minlevel=0;
	if( gObj[aIndex].PartyNumber >= 0 )
	{
		if( gParty.GetLevel(gObj[aIndex].PartyNumber, maxlevel, minlevel) == TRUE )
		{
			if( max(maxlevel,gObj[number].Level)-min(maxlevel,gObj[number].Level) > 130 )
			{
				GCResultSend(aIndex, 0x41, 0x05);
				// 0.96.40 (0x0041ED3B): logs the refusal due to level difference
				LogAdd(lMsg.Get(701), 130, gObj[aIndex].Name, gObj[aIndex].Level, gObj[number].Name, gObj[number].Level);
				return;
			}
			if( max(minlevel,gObj[number].Level)-min(minlevel,gObj[number].Level) > 130 )
			{
				GCResultSend(aIndex, 0x41, 0x05);
				// 0.96.40 (0x0041EE1E)
				LogAdd(lMsg.Get(701), 130, gObj[aIndex].Name, gObj[aIndex].Level, gObj[number].Name, gObj[number].Level);
				return;
			}
		}
	}
	else // 내가 파티장 이라면..
	{
		if( max(gObj[aIndex].Level,gObj[number].Level)-min(gObj[aIndex].Level,gObj[number].Level) > 130 )
		{
			GCResultSend(aIndex, 0x41, 0x05);
			// 0.96.40 (0x0041EF46)
			LogAdd(lMsg.Get(701), 130, gObj[aIndex].Name, gObj[aIndex].Level, gObj[number].Name, gObj[number].Level);
			return;
		}
	}

	
	gObj[aIndex].m_IfState.use    = 1;
	gObj[aIndex].m_IfState.type   = I_PARTY;
	gObj[aIndex].m_IfState.state  = 0;
	gObj[number].m_IfState.use    = 1;
	gObj[number].m_IfState.type   = I_PARTY;
	gObj[number].m_IfState.state  = 0;
	gObj[aIndex].TargetNumber     = number;
	gObj[number].TargetNumber     = aIndex;
	gObj[aIndex].m_InterfaceTime  = GetTickCount();
	gObj[number].m_InterfaceTime  = GetTickCount();

	gObj[aIndex].PartyTargetUser  = number;
	
	// 사용자가 파티가 없다면 파티를 요청한다.
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x40;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.NumberH    = HIBYTE(aIndex);
	pMsg.NumberL    = LOBYTE(aIndex);
	DataSend(number, (LPBYTE)&pMsg, pMsg.h.size);
}

// 파티 요청에 대한 결과..
void CGPartyRequestResultRecv(LPPMSG_PARTYREQUESTRESULT lpMsg, int aIndex)	// 0x0041F2B0
{
	int number;	
	BYTE result=0x00;
	char szTemp[256];
	int pnumber=-1;

	if( PacketCheckTime(&gObj[aIndex]) == FALSE ) return;

	number = MAKEWORD(lpMsg->NumberL, lpMsg->NumberH);
	if( number < 0 || number > MAX_OBJECT-1 ) return;

	// 접속중이 아니거나 종료 중 이라면.
	if( gObjIsConnected(&gObj[aIndex]) == FALSE )
	{
		return;
	}

	// SECURITY FIX N11 (2026-12-03): the answer must match a real pending invite. Before, it was enough for
	// both players to have any party window open, so a player could force himself into someone's party.
	// Now: 'number' must have invited aIndex (PartyTargetUser), the two must point at each other
	// (TargetNumber) and whoever accepts must not be in a party. A mismatched packet touches nobody.
	if( number == aIndex ||
		gObj[number].PartyTargetUser != aIndex ||
		gObj[aIndex].TargetNumber != number ||
		gObj[number].TargetNumber != aIndex ||
		gObj[aIndex].PartyNumber >= 0 )
	{
		LogAdd("[Party] [%s] invalid party answer for index %d", gObj[aIndex].Name, number);
		return;
	}
	// OK를 눌렀다면..
	// 사용자가 있는지 검사.
	if( gObjIsConnected(&gObj[number]) == FALSE ) 
	{		
		GCResultSend(aIndex, 0x41, 0x04);	// 상대가 접속을 종료했다.
	}
	else result = 0x01;

	
	// CANCEL 을 눌렀다면
	if( lpMsg->Result == 0x00 ) 
	{		
		result = 0x00;
		GCResultSend(number, 0x41, 0x01);
	}

	// 상대가 파티창 상태가 아니라면..
	if( gObj[number].m_IfState.use == 0 || gObj[number].m_IfState.type != I_PARTY )
	{
		result = 0x00;
		GCResultSend(number, 0x41, 0x00);
		// 0.96.40 (0x0041F3C8): without the LogAddL from 0.78.02
	}
	
	// 내가 파티창 상태가 아니라면..
	if( gObj[aIndex].m_IfState.use == 0 || gObj[aIndex].m_IfState.type != I_PARTY )
	{
		result = 0x00;
		GCResultSend(number, 0x41, 0x00);
		// 0.96.40 (0x0041F418): without the 0.78.02 LogAddL
	}

	if( result == 0x01 )
	{		
		// 파티를 요청한 사람이 파티의 리더가 된다.
		if( gObj[number].PartyNumber < 0 ) 
		{
			gObj[number].PartyNumber = gParty.Create(number, gObj[number].DBNumber, gObj[number].Level);
		}

		// 파티가 만들어 졌다면 .. 사용자를 추가한다.
		if( gObj[number].PartyNumber >= 0 ) 
		{
			pnumber = gObj[number].PartyNumber;
			int addresult = gParty.Add(gObj[number].PartyNumber, aIndex, gObj[aIndex].DBNumber, gObj[aIndex].Level);

			if( addresult >= 0 )
			{
				gObj[aIndex].PartyNumber = gObj[number].PartyNumber;
				result = 0x01;

				wsprintf(szTemp, lMsg.Get(1107), gObj[aIndex].Name);
				GCServerMsgStringSend(szTemp, number, 1);
				wsprintf(szTemp, lMsg.Get(1107), gObj[number].Name);
				GCServerMsgStringSend(szTemp, aIndex, 1);
				gParty.Paint(pnumber);				
			}
			else if( addresult == -1 )	// 파티가 꽉찼다면
			{				
				GCResultSend(number, 0x41, 0x02);
				GCResultSend(aIndex, 0x41, 0x02);
			}
			else if( addresult == -2 )	// 이미 참여중 
			{
				result = 0x02;
				wsprintf(szTemp, lMsg.Get(1108), gObj[aIndex].Name);
				GCServerMsgStringSend(szTemp, aIndex, 1);
			}
		}		
	}
	
	// 본인이 파티상태 였을때만
	if( gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == I_PARTY )
	{
		gObj[aIndex].m_IfState.use      = 0;
		gObj[aIndex].PartyTargetUser	= -1;
		// 0.96.40 (0x0041F682): without the LogAddL from 0.78.02
	}
	
	// 상대방이 파티상태 였을때만
	if( gObj[number].m_IfState.use && gObj[number].m_IfState.type == I_PARTY )
	{
		gObj[number].m_IfState.use		= 0;
		gObj[number].PartyTargetUser	= -1;
		// 0.96.40 (0x0041F6F0): without the 0.78.02 LogAddL
	}
	
	if( pnumber >= 0 ) CGPartyListAll(pnumber);
}

//----------------------------------------------------------------------------
// [0x42] 파티원 리스트를 보여달라고 요청했다.
void CGPartyList(int aIndex)	// 0x0041F870
{
	PMSG_PARTYLISTCOUNT	pCount;
	PMSG_PARTYLIST		pList;
	char sendbuf[512];
	int  lOfs=0;
	int  number;

	if( PacketCheckTime(&gObj[aIndex]) == FALSE ) return;

	pCount.h.c			= PMHC_BYTE;
	pCount.h.headcode	= 0x42;
	pCount.h.size		= sizeof( pCount );
	pCount.Count        = 0;
	pCount.Result       = 0x00;

	// 가입되어 있는 파티
	int pnumber = gObj[aIndex].PartyNumber;
	if( pnumber >= 0 )
	{
		pCount.Count = gParty.GetCount(pnumber);
	}

	lOfs += sizeof(pCount);
	if( pCount.Count )
	{
		for( int n=0; n<MAX_PARTYUSER; n++)
		{			
			number = gParty.m_PartyS[pnumber].Number[n];
			if( number >= 0 )
			{
				if( gObjIsConnected(&gObj[number], gParty.m_PartyS[pnumber].DbNumber[n]) == TRUE ) 
				{
					memset(&pList, 0, sizeof(pList));
					memcpy(pList.szId,  gObj[number].Name, MAX_IDSTRING);
					pList.Number    = n;
					pList.MapNumber = gObj[number].MapNumber;
					pList.X			= (BYTE)gObj[number].X;
					pList.Y			= (BYTE)gObj[number].Y;
					// 0.96.40 (0x0041FA20): life and max life with AddLife
					pList.Life		= (int)gObj[number].Life;
					pList.MaxLife	= (int)(gObj[number].AddLife+gObj[number].MaxLife);
					memcpy(sendbuf+lOfs, (char*)&pList, sizeof(PMSG_PARTYLIST));
					lOfs += sizeof(PMSG_PARTYLIST);
				}
			}
		}
		pCount.Result = 0x01;
	}
	pCount.h.size = lOfs;
	memcpy(sendbuf, (char*)&pCount, sizeof(pCount));

	DataSend(aIndex, (LPBYTE)sendbuf, lOfs);
}

//----------------------------------------------------------------------------
// [0x42] 파티원 리스트를 보여달라고 요청했다.
void CGPartyListAll(int pnumber)	// 0x0041FB80
{
	PMSG_PARTYLISTCOUNT	pCount;
	PMSG_PARTYLIST		pList;
	char sendbuf[512];
	int  lOfs=0;
	int  number;
	int  n;
	
	// 가입되어 있는 파티
	//int pnumber = gObj[aIndex].PartyNumber;
	if( pnumber < 0 ) return;
	if( gParty.IsParty(pnumber) == FALSE ) return;

	pCount.h.c			= PMHC_BYTE;
	pCount.h.headcode	= 0x42;
	pCount.h.size		= sizeof( pCount );
	pCount.Result       = 0x00;
	pCount.Count		= gParty.GetCount(pnumber);
	if( pCount.Count == 0 ) return;

	pCount.Result = 0x01;
	lOfs += sizeof(pCount);
	for( n=0; n<MAX_PARTYUSER; n++)
	{			
		number = gParty.m_PartyS[pnumber].Number[n];
		if( number >= 0 )
		{
			if( gObjIsConnected(&gObj[number], gParty.m_PartyS[pnumber].DbNumber[n]) == TRUE ) 
			{
				memset(&pList, 0, sizeof(pList));
				memcpy(pList.szId,  gObj[number].Name, MAX_IDSTRING);
				pList.Number    = n;
				pList.MapNumber = gObj[number].MapNumber;
				pList.X			= (BYTE)gObj[number].X;
				pList.Y			= (BYTE)gObj[number].Y;
				// 0.96.40 (0x0041FD0B): life and max life, the latter WITHOUT AddLife (CGPartyList adds it;
				// binary asymmetry, kept)
				pList.Life		= (int)gObj[number].Life;
				pList.MaxLife	= (int)gObj[number].MaxLife;
				memcpy(sendbuf+lOfs, (char*)&pList, sizeof(PMSG_PARTYLIST));
				lOfs += sizeof(PMSG_PARTYLIST);
			}
		}
	}
	pCount.h.size = lOfs;
	memcpy(sendbuf, (char*)&pCount, sizeof(pCount));

	for( n=0; n<MAX_PARTYUSER; n++)
	{			
		number = gParty.m_PartyS[pnumber].Number[n];
		if( number >= 0 )
		{
			DataSend(number, (LPBYTE)sendbuf, lOfs);
		}
	}
}

//----------------------------------------------------------------------------
// [0x43] 파티원중 탈퇴 요청
void CGPartyDelUser(LPPMSG_PARTYDELUSER lpMsg, int aIndex)	// 0x0041FE90
{
	int usernumber=-1, dbnumber=-1;
	int count;
	int number, pnumber;

	// 파티가 없다면 리턴
	if( gObj[aIndex].PartyNumber < 0 ) 
	{
		LogAdd("No Party %s %s", gObj[aIndex].AccountID, gObj[aIndex].Name);
		return;
	}

	// 유저가 존재하는지 확인
	if( gParty.GetIndexUser(gObj[aIndex].PartyNumber, lpMsg->Number, usernumber, dbnumber) == FALSE )
	{
		LogAdd("User Not found");
		return;
	}
	
	// 유저가 존재하지 않으면
	if( usernumber < 0 ) 
	{
		LogAdd("User Not found");
		return;
	}

	pnumber = gObj[aIndex].PartyNumber;
	if( pnumber < 0 ) {
		LogAdd("%s %d",__FILE__,__LINE__);
		return;
	}

	// SECURITY FIX (2026-12-02): any member could kick another member or break up the party. Only the
	// leader (slot 0) may remove someone else; the others may only leave themselves.
	if( gParty.m_PartyS[pnumber].Number[0] != aIndex && usernumber != aIndex )
	{
		LogAdd("[Party] [%s][%s] tried to remove another member without being the leader", gObj[aIndex].AccountID, gObj[aIndex].Name);
		return;
	}

	count   = gParty.GetCount(pnumber);
	if( count < 1 ) {
		LogAdd("%s %d",__FILE__,__LINE__);
		return;
	}

	// 리더일때이거나 2명 뿐일땐.. 파티 해제
	if( lpMsg->Number == 0 || count <= 2 )
	{
		for( int n=0; n<MAX_PARTYUSER; n++)
		{
			number = gParty.m_PartyS[pnumber].Number[n];

			if( number >= 0 )
			{
				gParty.Delete(pnumber, n);
				gObj[number].PartyNumber = -1;
				gObj[number].PartyTargetUser = -1;
				GCPartyDelUserSend(number);
			}
		}
		gParty.Destroy(pnumber);
	}
	else 
	{
		gParty.Delete(pnumber, lpMsg->Number);
		count = gParty.GetCount(gObj[aIndex].PartyNumber);
		gObj[usernumber].PartyNumber = -1;
		gObj[usernumber].PartyTargetUser = -1;
		GCPartyDelUserSend(usernumber);
		CGPartyListAll(pnumber);
	}
}

// 파티에서 유저를 제외 시킨다고.. 메시지를 보낸다.
void GCPartyDelUserSend(int aIndex)	// 0x00420170
{
	PMSG_PARTYDELUSERSEND	pMsg;

	pMsg.h.c = PMHC_BYTE;
	pMsg.h.headcode = 0x43;
	pMsg.h.size = sizeof(pMsg);
	
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}
