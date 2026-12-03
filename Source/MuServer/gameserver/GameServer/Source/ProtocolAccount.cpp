//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLACCOUNT.CPP
// Split out of protocol.cpp in T04: account: login, logout, create and delete character, enter the map (T26, T27). Functions moved unchanged.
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

// 0.96.40: account packet layout, measured in the binary
static_assert(sizeof(PMSG_JOINRESULT) == 0x0C, "PMSG_JOINRESULT");
static_assert(offsetof(PMSG_IDPASS, TickCount) == 0x18, "PMSG_IDPASS::TickCount");
static_assert(offsetof(PMSG_IDPASS, CliVersion) == 0x1C, "PMSG_IDPASS::CliVersion");
static_assert(offsetof(PMSG_IDPASS, CliSerial) == 0x21, "PMSG_IDPASS::CliSerial");
static_assert(sizeof(SDHP_IDPASS) == 0x2C, "SDHP_IDPASS");
static_assert(sizeof(SDHP_CREATECHAR) == 0x24, "SDHP_CREATECHAR");
static_assert(offsetof(SDHP_CREATECHAR, ClassSkin) == 0x22, "SDHP_CREATECHAR::ClassSkin");
static_assert(sizeof(SDHP_CHARDELETE) == 0x24, "SDHP_CHARDELETE");
static_assert(offsetof(SDHP_CHARDELETE, GuildName) == 0x1B, "SDHP_CHARDELETE::GuildName");

//----------------------------------------------------------------------------
// [0xF1][0x00] 접속한 클라이언트에게 접속 결과를 알린다.
//----------------------------------------------------------------------------
void SCPJoinResultSend( int aIndex, BYTE result )
{
	PMSG_JOINRESULT	pResult;

	memset(&pResult, 0, sizeof(pResult));
	pResult.h.size     = sizeof(pResult);
	pResult.h.c		   = PMHC_BYTE;
	pResult.h.headcode = 0xF1;
	pResult.scode      = 0x00;
	pResult.result     = result;
	pResult.NumberH    = HIBYTE(aIndex);
	pResult.NumberL    = LOBYTE(aIndex);
	pResult.CliVersion[0] = szClientVersion[0];
	pResult.CliVersion[1] = szClientVersion[1];
	pResult.CliVersion[2] = szClientVersion[2];
	pResult.CliVersion[3] = szClientVersion[3];	// 0.96.40 (0x00416960): 5 digits
	pResult.CliVersion[4] = szClientVersion[4];
	
	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);

	gObj[aIndex].ConnectCheckTime = GetTickCount();	
}

//----------------------------------------------------------------------------
// [0xF1][0x01]
// 인증서버(JoinServer)에 사용자 인증 정보를 보내어 인증요청한다.
//----------------------------------------------------------------------------
void CSPJoinIdPassRequest(LPPMSG_IDPASS lpMsg, int aIndex)
{
	BYTE serial[17];
	char id[MAX_IDSTRING+1];

	// 버젼 정보 체크
	if( (lpMsg->CliVersion[0] != szClientVersion[0]) ||
		(lpMsg->CliVersion[1] != szClientVersion[1]) ||
		(lpMsg->CliVersion[2] != szClientVersion[2]) ||
		(lpMsg->CliVersion[3] != szClientVersion[3]) ||	// 0.96.40 (0x00416A40): 5 digits
		(lpMsg->CliVersion[4] != szClientVersion[4]) )
	{
		GCJoinResult(0x06, aIndex);
		CloseClient ( aIndex );
		return;
	}

	serial[16] = '\0';
	memcpy(serial, lpMsg->CliSerial, 16);

	id[MAX_IDSTRING] = '\0';
	memcpy(id, lpMsg->Id, MAX_IDSTRING);
	BuxConvert(id, MAX_IDSTRING);
	
#if ( LOCALCONNECT == 0 )
	// 게임 실행 시리얼 번호가 맞는지 체크
	if( strcmp((char*)serial, szGameServerExeSerial) != 0 )
	{		
		LogAddC(LOGC_RED,"error-L1: Serial error [%s] [%s]", id, serial);
		GCJoinResult(0x06, aIndex);
		CloseClient ( aIndex );
		return;
	}
#endif

	if( bCanConnectMember == 1 )
	{
		if( ConMember.IsMember(id) == FALSE )
		{
			GCJoinResult(0x02, aIndex);
			return;
		}
	}

	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];
	if( PacketCheckTime(lpObj) == FALSE ) // 시간이 초과되었씀..
	{
		LogAdd(lMsg.Get(473), aIndex, id);
		CloseClient ( aIndex );
		return;
	}
	if( gObj[aIndex].Connected != CSS_LOGIN ) 
	{
		LogAdd(lMsg.Get(474), aIndex, id);
		CloseClient ( aIndex );
		return;
	}
	if( gObj[aIndex].LoginMsgSnd != 0 )
	{
		if( gObj[aIndex].LoginMsgSnd == 1 )
		{
			LogAdd(lMsg.Get(475), aIndex, id, gObj[aIndex].Ip_addr);
		}
		else {
			LogAdd("error : %d %s %d",gObj[aIndex].LoginMsgSnd, __FILE__, __LINE__);
		}
		return;
	}
	SDHP_IDPASS	spMsg;

	spMsg.h.c        = PMHC_BYTE;
	spMsg.h.size     = sizeof( spMsg );
	spMsg.h.headcode = 0x01;
	//spMsg.h.headcode = 0x11;
	spMsg.Number     = aIndex;
	memcpy(spMsg.Id,   lpMsg->Id,   MAX_IDSTRING);
	memcpy(spMsg.Pass, lpMsg->Pass, MAX_IDSTRING);
	
	strcpy(spMsg.IpAddress, gObj[aIndex].Ip_addr);


#if (LOCALCONNECT==1)
	// 빌링 테스트시 나 강제로 IP를 할당해야 할 경우에만 사용한다.
	//strcpy(spMsg.IpAddress, "210.183.129.201");
#endif
	
	gObj[aIndex].CheckTick				 = lpMsg->TickCount;
	gObj[aIndex].CheckTick2				 = GetTickCount();
	gObj[aIndex].ConnectCheckTime		 = GetTickCount();
	gObj[aIndex].CheckSpeedHack			 = 1;
	gObj[aIndex].ConnectCheckTime 		 = GetTickCount();
	gObj[aIndex].LoginMsgSnd			 = 1;
	gObj[aIndex].LoginMsgCount++;
	gObj[aIndex].AccountID[MAX_IDSTRING] = '\0';
	memcpy(gObj[aIndex].AccountID, id, MAX_IDSTRING);
	gObj[aIndex].m_cAccountItemBlock	 = 0;	// 0.96.40 (0x00416C5F)
	
	wsJServerCli.DataSend((char*)&spMsg, spMsg.h.size);
	LogAddTD("join send : (%d)%s", aIndex, gObj[aIndex].AccountID);
}

//----------------------------------------------------------------------------
// [0xF1][0x01]
// 인증서버(JoinServer)에 사용자 인증 정보를 보내어 인증요청한다.
//----------------------------------------------------------------------------

int logincounttest=0;
int ltesttime=0;

void CSPJoinIdPassRequestTEST(LPPMSG_IDPASS lpMsg, int aIndex)
{
	char szId[MAX_IDSTRING+1];
	char szPass[MAX_IDSTRING+1];

	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];

	SDHP_IDPASS	spMsg;

	spMsg.h.c        = PMHC_BYTE;
	spMsg.h.size     = sizeof( spMsg );
	spMsg.h.headcode = 0x11;
	spMsg.Number     = aIndex;

	wsprintf(szId, "슛돌이%d",logincounttest);
	wsprintf(szPass, "m321", rand()%9);
	
	LogAdd("login send : %s %s", szId, szPass);

	BuxConvert(szId, MAX_IDSTRING);
	BuxConvert(szPass, MAX_IDSTRING);

	memcpy(spMsg.Id,   szId,   MAX_IDSTRING);
	memcpy(spMsg.Pass, szPass, MAX_IDSTRING);
	
	logincounttest++;
	if( GetTickCount()-ltesttime > 1000 )
	{
		ltesttime = GetTickCount();
		logincounttest = 0;

	}

	//strcpy(spMsg.IpAddress, gObj[aIndex].sb.Ip_addr);
	
	//gObj[aIndex].CheckTick			= lpMsg->TickCount;
	//gObj[aIndex].CheckTick2			= GetTickCount();
	//gObj[aIndex].ConnectCheckTime	= GetTickCount();
	//gObj[aIndex].CheckSpeedHack		= 1;
	
	// 게임서버에도 사용자 정보를 세팅한다.
	wsJServerCli.DataSend((char*)&spMsg, spMsg.h.size);

	spMsg.h.headcode = 0x01;
	wsJServerCli.DataSend((char*)&spMsg, spMsg.h.size);
}

//----------------------------------------------------------------------------
// [0x06] 인증서버에 남은 시간 확인 요청
//----------------------------------------------------------------------------
void GCJoinBillCheckSend(char *AccountId, int aIndex)
{
	SDHP_BILLSEARCH	pMsg;

	pMsg.h.c = PMHC_BYTE;
	pMsg.h.headcode = 0x06;
	pMsg.h.size = sizeof( pMsg );
	memcpy(pMsg.Id, AccountId, MAX_IDSTRING);
	pMsg.Number = aIndex;

	wsJServerCli.DataSend((char*)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// [0xF1][0x01] 
//----------------------------------------------------------------------------
void GCJoinResult(BYTE result, int aIndex)
{
	PMSG_RESULT			pResult;
	
	pResult.h.c        = PMHC_BYTE;
	pResult.h.size     = sizeof( pResult );
	pResult.h.headcode = 0xF1;
	pResult.subcode    = 0x01;
	pResult.result	   = result;
	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
}

//----------------------------------------------------------------------------
// [0xF1][0x01] 
//----------------------------------------------------------------------------
void GCJoinSocketResult(BYTE result, SOCKET Socket)
{
	PMSG_RESULT			pResult;
	
	pResult.h.c        = PMHC_BYTE;
	pResult.h.size     = sizeof( pResult );
	pResult.h.headcode = 0xF1;
	pResult.subcode    = 0x01;
	pResult.result	   = result;
	wsGServer.DataSocketSend(Socket, (char*)&pResult, pResult.h.size);
}

//----------------------------------------------------------------------------
// [0xF1][0x02] 클라이언트 종료 메시지를 받아 처리한다.
//----------------------------------------------------------------------------
void CGClientCloseMsg(LPPMSG_CLIENTCLOSE lpMsg, int aIndex)
{
	switch( lpMsg->Flag )
	{
	case 0x00 :	// 5초뒤 완전 종료
		gObjCloseSet(aIndex, CL_EXIT);
		break;	
	case 0x02 :	// 서버 선택으로
		gObjCloseSet(aIndex, CL_SERVERLIST);
		break;	
	case 0x01 :	// 이전 메뉴로 이동..
		gObjCloseSet(aIndex, CL_BACK);
		break;
	}
}

//----------------------------------------------------------------------------
// [0xF1][0x02] 클라이언트에 종료 메시지를 보낸다.
//0x00 : 프로그램을 종료하시오
//0x01 : 인증받는 화면을 가시오
//0x02 : 캐릭터 선택화면으로 가시오
//----------------------------------------------------------------------------
void GCCloseMsgSend(int aIndex, BYTE result)
{
	PMSG_RESULT			pMsg;

	pMsg.h.c			= PMHCE_BYTE;
	pMsg.h.headcode		= 0xF1;
	pMsg.h.size			= sizeof(pMsg);
	pMsg.subcode		= 0x02;
	pMsg.result			= result;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// [0xF1][0x03] 클라이언트가 서버에 해당 코드를 보낸다
//----------------------------------------------------------------------------
void CGClientMsg(LPPMSG_CLIENTMSG lpMsg, int aIndex)
{	
	// 0.96.40 (0x004172E0): only logs; with Flag 0, at most 100 lines per connection.
	// SECURITY FIX (2026-12-02): with Flag != 0 every packet wrote a log line with no limit, so a client could
	// fill the disk. The same 100-lines-per-connection limit now applies to both cases.
	if( lpMsg->Flag )
	{
		if( gObj[aIndex].m_ClientHackLogCount < 100 )
		{
			LogAddC(LOGC_RED, "error-L1 : HackCheck [%s][%s] 0x%x 0x%x", gObj[aIndex].AccountID, gObj[aIndex].Name, lpMsg->Flag, lpMsg->subFlag);
		}
		gObj[aIndex].m_ClientHackLogCount++;
		if( gObj[aIndex].m_ClientHackLogCount >= 100 ) gObj[aIndex].m_ClientHackLogCount = 100;
	}
	else
	{
		if( gObj[aIndex].m_ClientHackLogCount < 100 )
		{
			LogAddC(LOGC_RED, "error-L1 : HackCheck [%s][%s] 0x%x 0x%x", gObj[aIndex].AccountID, gObj[aIndex].Name, lpMsg->Flag, lpMsg->subFlag);
		}
		gObj[aIndex].m_ClientHackLogCount++;
		if( gObj[aIndex].m_ClientHackLogCount >= 100 )
		{
			gObj[aIndex].m_ClientHackLogCount = 100;
		}
	}
}


//----------------------------------------------------------------------------
// [0xF3][0x01]
// 유저로부터 캐릭터 만들기 요청이 들어오면
//----------------------------------------------------------------------------
void CGPCharacterCreate(LPPMSG_CHARCREATE lpMsg, int aIndex)
{	
	SDHP_CREATECHAR		sCreate;
	
	if( PacketCheckTime(&gObj[aIndex]) == FALSE ) 
	{
		JGCharacterCreateFailSend(aIndex, lpMsg->Name);
		return;
	}

	// 인증도 안받은 상태라면 종료시킨다.
	if( gObj[aIndex].Connected < 2 ) 
	{
		//wsGServer.Close(gObj[aIndex].m_socket);
		LogAdd(lMsg.Get(476), aIndex, gObj[aIndex].Ip_addr);
		CloseClient ( aIndex );
		return;
	}
	
	// 캐릭터를 생성할수 있을때만..
	if( !gCreateCharacter )
	{
		GCServerMsgStringSend("서버분할 기간에는 캐릭터를 생성할수 없습니다", aIndex, 1);	// 0.96.40 (0x004174CB), text at 0x005098E8
		JGCharacterCreateFailSend(aIndex, lpMsg->Name);
		return;
	}

	// 혹시 캐릭터 값이 다르게 들어왔다면.
	if( lpMsg->ClassSkin == 0 ||
		lpMsg->ClassSkin == 16 ||
		lpMsg->ClassSkin == 32 ||
		lpMsg->ClassSkin == 48)
	{
		// 알려진 캐릭터이다.
	}
	else 
	{
		JGCharacterCreateFailSend(aIndex, lpMsg->Name);
		return;
	}

	// 마검사 생성 일때는 만들수 있는 레벨인지 확인해 본다.
	if( lpMsg->ClassSkin == 48 )
	{
		if( gObj[aIndex].Magumsa == 0 ) 
		{
			LogAddC(LOGC_RED,"error-L1: Magumsa Character create error [%s]", gObj[aIndex].AccountID);
			JGCharacterCreateFailSend(aIndex, lpMsg->Name);
			return;
		}
	}
	
	memset(&sCreate, 0, sizeof(sCreate));
	
	sCreate.h.c        = PMHC_BYTE;
	sCreate.h.size     = sizeof(sCreate);
	sCreate.h.headcode = 0x04;
	sCreate.ClassSkin  = lpMsg->ClassSkin;
	sCreate.Number     = aIndex;
	
	memcpy(sCreate.AccountId, gObj[aIndex].AccountID, MAX_IDSTRING);
	memcpy(sCreate.Name, lpMsg->Name, MAX_IDSTRING);
	
#if _DEBUG
	char szTmpID[MAX_IDSTRING+1];
	szTmpID[MAX_IDSTRING] = '\0';
	memcpy(szTmpID, lpMsg->Name, MAX_IDSTRING);
	LogAdd("Create Character: %s %s", gObj[aIndex].AccountID, szTmpID);
#endif
		
	// 서버에 캐릭터 생성 요청을 한다.
	//wsDataCli.DataSend((char*)&sCreate, sCreate.h.size);
	cDBSMng.Send((char*)&sCreate, sCreate.h.size);
}

//----------------------------------------------------------------------------
// [0xF3][0x02]
// 유저로부터 캐릭터 삭제 요청이 들어오면
//----------------------------------------------------------------------------
void CGPCharDel(LPPMSG_CHARDELETE lpMsg, int aIndex)
{
	SDHP_CHARDELETE	pCDel;
	PMSG_RESULT		pResult;

	if( PacketCheckTime(&gObj[aIndex]) == FALSE ) return;

	// 인증도 안받은 상태라면 종료시킨다.
	if( gObj[aIndex].Connected < 2 ) 
	{
		CloseClient ( aIndex );
		return;
	}

	pResult.h.c        = PMHC_BYTE;
	pResult.h.size     = sizeof( pResult );
	pResult.h.headcode = 0xF3;
	pResult.subcode    = 0x02;
	pResult.result	   = 0x00;

	// 0.96.40 (0x004176F5): an account with blocked items does not delete characters
	if( gObj[aIndex].m_cAccountItemBlock )
	{
		pResult.result	   = 0x03;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if ( gGuildDestroy == 0 )
	{
		pResult.result	   = 0x00;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	/*// 최소 레벨 보다 크다면 에러를 보낸다.
	if( gObj[aIndex].Level >= gCharacterDeleteMinLevel )
	{
		pResult.result	   = 0x00;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
	*/

	// 주민등록 뒷번호를 확인해 보니 틀리다.

	char szJoomin[11];


	memset( szJoomin, 0 , 11);
	memcpy( szJoomin, lpMsg->LastJoominNumber, 10);
	
	if( gObjJoominCheck(aIndex, szJoomin) == FALSE )
	//if( strcmp(lpMsg->LastJoominNumber, gObj[aIndex].LastJoominNumber) != 0 )
	{
		pResult.result	   = 0x02;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	pCDel.h.c        = PMHC_BYTE;
	pCDel.h.size     = sizeof( pCDel );
	pCDel.h.headcode = 0x05;
	pCDel.Number     = aIndex;
	memcpy(pCDel.AccountID, gObj[aIndex].AccountID, MAX_IDSTRING);
	memcpy(pCDel.Name, lpMsg->Name, MAX_IDSTRING);
	pCDel.Guild		 = 0;
	// SECURITY FIX (2026-12-02): this used the guild of the LAST character played (gObj Name/lpGuild), not of
	// the character being deleted. The DataServer now resolves the guild from the deleted character itself
	// (and ignores these fields), so they are sent empty.
	memset(pCDel.GuildName, 0, sizeof(pCDel.GuildName));
	if( 0 )
	{
		if( gObj[aIndex].lpGuild != NULL )
		{
			if( strcmp(gObj[aIndex].Name, gObj[aIndex].lpGuild->Names[0]) == 0 )	// 길마일땐.. 길드삭제보낸다.
			{
				pCDel.Guild = 1;	// 길마일땐 길드 삭제를 알린다.
			}			
			else pCDel.Guild = 2;	// 길드원일땐 길드에서 멤버 삭제
			memcpy(pCDel.GuildName, gObj[aIndex].lpGuild->Name,MAX_GUILDNAMESTRING);
		}
	}
	char szTemp[20];
	char szTempId[20];
	szTemp[MAX_IDSTRING] = '\0';
	szTempId[MAX_IDSTRING] = '\0';
	memcpy(szTemp, pCDel.Name, MAX_IDSTRING);
	memcpy(szTempId, pCDel.AccountID, MAX_IDSTRING);
	LogAdd("Character delete : %s,%s", szTempId, szTemp);	// 0.96.40 (0x00417911)
	//wsDataCli.DataSend((char*)&pCDel, pCDel.h.size);
	cDBSMng.Send((char*)&pCDel, pCDel.h.size);
}

//----------------------------------------------------------------------------
// [0xF3][0x03]
// 선택한 캐릭터로 맵 진입 요청에 의해 인증서버로 부터 캐릭터 정보를 받아온다.
//----------------------------------------------------------------------------
void CGPCharacterMapJoinRequest(LPPMSG_CHARMAPJOIN lpMsg, int aIndex)
{
	char _name[MAX_IDSTRING+1];

	if( PacketCheckTime(&gObj[aIndex]) == FALSE ) return;
	if( gObjIsAccontConnect(aIndex,gObj[aIndex].AccountID)  == FALSE ) return;
	if( gObj[aIndex].Connected == CSS_GAMEPLAYING )	//
	{
		return;
	}

	SDHP_DBCHARINFOREQUEST	pCRequest;

	pCRequest.h.c        = PMHC_BYTE;
	pCRequest.h.headcode = 0x06;
	pCRequest.h.size     = sizeof( pCRequest );
	
	memset(_name, 0, MAX_IDSTRING);
	memcpy(_name, lpMsg->Name, MAX_IDSTRING);
	BuxConvert(_name, MAX_IDSTRING);
	memcpy(pCRequest.Name, _name, MAX_IDSTRING);
	strcpy(pCRequest.AccountID, gObj[aIndex].AccountID);
	
	pCRequest.Number = aIndex;	
	//wsDataCli.DataSend((char*)&pCRequest, pCRequest.h.size);
	cDBSMng.Send((char*)&pCRequest, pCRequest.h.size);
}

//----------------------------------------------------------------------------
// 0.96.40 (0x00418420): [0xF3][0x30] the client sends the skill keys and options to be saved
//----------------------------------------------------------------------------
void GCSkillKeyRecv(LPBYTE aRecv, int aIndex)
{
	LPPMSG_SKILLKEY lpMsg = (LPPMSG_SKILLKEY)aRecv;

	if( gObj[aIndex].Connected <= CSS_LOGINOK ) return;	// only in game (0x004608F0)

	DGOptionDataSend(aIndex, gObj[aIndex].Name, lpMsg->SkillKey, lpMsg->GameOption, lpMsg->QkeyDefine, lpMsg->WkeyDefine, lpMsg->EkeyDefine, lpMsg->ChatWindow);
	LogAddL("Option Recv %d %d %d %d", lpMsg->GameOption, lpMsg->QkeyDefine, lpMsg->WkeyDefine, lpMsg->EkeyDefine);
}

//----------------------------------------------------------------------------
// 0.96.40 (0x004184F0): [0xF3][0x30] sends the client the saved skill keys and options
//----------------------------------------------------------------------------
void GCSkillKeySend(int aIndex, LPBYTE keybuffer, BYTE GO, BYTE Qk, BYTE Wk, BYTE Ek, BYTE ChatWnd)
{
	PMSG_SKILLKEY	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.size		= sizeof(pMsg);
	pMsg.h.headcode	= 0xF3;
	pMsg.subcode	= 0x30;
	memcpy(pMsg.SkillKey, keybuffer, 10);
	pMsg.GameOption	= GO;
	pMsg.QkeyDefine	= Qk;
	pMsg.WkeyDefine	= Wk;
	pMsg.EkeyDefine	= Ek;
	pMsg.ChatWindow	= ChatWnd;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	LogAddL("Option Send %d %d %d %d", GO, Qk, Wk, Ek);
}

//----------------------------------------------------------------------------
// 0.96.40 (0x00412BD0): [0x60] skill keys and options coming from the database
//----------------------------------------------------------------------------
void DGOptionDataRecv(LPBYTE aRecv)
{
	LPSDHP_SKILLKEYDATA_SEND lpMsg = (LPSDHP_SKILLKEYDATA_SEND)aRecv;

	int aIndex = lpMsg->aIndex;
	char szName[MAX_IDSTRING+1];

	if( aIndex < 0 || aIndex >= MAX_OBJECT ) return;

	memset(szName, 0, MAX_IDSTRING+1);
	memcpy(szName, lpMsg->Name, MAX_IDSTRING);

	if( strcmp(gObj[aIndex].Name, szName) != 0 ) return;

	GCSkillKeySend(aIndex, lpMsg->SkillKeyBuffer, lpMsg->GameOption, lpMsg->QkeyDefine, lpMsg->WkeyDefine, lpMsg->EkeyDefine, lpMsg->ChatWindow);
}
