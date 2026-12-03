//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOL.CPP
// 클라이언트와의 정보를 주고받는 프로토콜 처리 모듈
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
#include "PacketCheckSum.h"
#include "MultiCheckSum.h"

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

int tempindex;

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

BOOL PacketCheckTime(LPOBJECTSTRUCT lpObj)
{
	if( GetTickCount()-lpObj->m_PacketCheckTime < 300 ) return FALSE;
	lpObj->m_PacketCheckTime = GetTickCount();
	return TRUE;
}

BOOL DataEncryptCheck(int aIndex, BYTE protoNum, BOOL Encrypt)
{
	if( Encrypt == FALSE )
	{
		LogAdd("Error-L1 : Not Encrypt %s %d", gObj[aIndex].AccountID, protoNum);
		CloseClient(aIndex);
		return FALSE;
	}
	return TRUE;
}

// SECURITY FIX (2026-12-02): position spoofing is checked in ProtocolMove.cpp (CGMoveRecv, CGPositionSetRecv).

void ProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen, int aIndex, BOOL Encrypt, int serial)
{
/*	if( aRecv[0] == 0xC1 )
	{
		if( aRecv[2] == 0x26 || aRecv[2] == 0x27 || aRecv[2] == 0x2a || aRecv[2] == 0x28 )
		{
			LogAdd("[%s]r 0x%x pos : %d", gObj[aIndex].Name, aRecv[2], aRecv[3]);
		}
		else LogAdd("[%s]r 0x%x", gObj[aIndex].Name, protoNum);
	}
	else LogAdd("[%s]r 0x%x", gObj[aIndex].Name, protoNum);
*/	

	if( gStalkProtocol )
	{
		if( gStalkProtocolId[0] == gObj[aIndex].AccountID[0] )
		{
			if( gStalkProtocolId[1] == gObj[aIndex].AccountID[1] )
			{
				if( strcmp(gStalkProtocolId,  gObj[aIndex].AccountID ) == 0 )
				{
					LogAddHeadHex(gObj[aIndex].AccountID, (char*)aRecv, aLen);
				}
			}
		}
	}

// 0.96.40: the packet serial check is active in the binary (0x00414180).
	if( serial >= 0 )
	{
		if( gObj[aIndex].Type == OBJTYPE_CHARACTER )
		{
			if( gNSerialCheck[aIndex].InCheck(serial) == FALSE )
			{
				LogAdd("Error-L1 : Socket Serial %s %d o_serial:%d serial:%d ", gObj[aIndex].AccountID, protoNum, gNSerialCheck[aIndex].GetSerial(), serial);
				CloseClient(aIndex);
				// SECURITY FIX N9 (2026-12-03): do not process the forged/replayed packet.
				return;
			}
		}
	}
	
	if( protoNum == 0xF1 || protoNum == 0xF3 )
	{
		// SECURITY FIX N23 (2026-12-03): the F1/F3 branch had no size check (the subcode is byte 3)
		if( aLen < 4 )
		{
			return;
		}
		switch( protoNum )
		{
		case 0x0E :	// 사용자 접속 체크
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
			{
				CGLiveClient((LPPMSG_CLIENTTIME)aRecv, aIndex);
				tempindex = aIndex;
			}
			break;
		case 0xF1 :
			{
			LPPMSG_DEFAULT2 lpMsg2=(LPPMSG_DEFAULT2)aRecv;
			switch( lpMsg2->subcode )
			{
			case 0x01 : //
				if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
					CSPJoinIdPassRequest((LPPMSG_IDPASS)aRecv, aIndex);
				break;
			case 0x02 :	// 클라이언트가 종료 하고 싶다고.. 
				if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
					CGClientCloseMsg((LPPMSG_CLIENTCLOSE)aRecv, aIndex);
				break;
			case 0x03 :
				if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
					CGClientMsg((LPPMSG_CLIENTMSG)aRecv, aIndex);
				break;
			}
			}
			break;
		case 0xF3 :
			{
			LPPMSG_DEFAULT2 lpDef = (LPPMSG_DEFAULT2)aRecv;
			switch( lpDef->subcode )
			{
			case 0x00 :	// 캐릭터 리스트를 달라고 요청하면
				DataServerGetCharListRequest(aIndex);
				break;
			case 0x01 : // 캐릭터 만들기 요청
				CGPCharacterCreate((LPPMSG_CHARCREATE)aRecv, aIndex);
				break;
			case 0x02 :	// 캐릭터 삭제 요청이 들어오면
				CGPCharDel((LPPMSG_CHARDELETE)aRecv, aIndex);
				break;
			case 0x03 : // 선택한 캐릭터로 맵 진입 요청
				CGPCharacterMapJoinRequest((LPPMSG_CHARMAPJOIN)aRecv, aIndex);
				//ObjectMapJoinPositionSend(aIndex);	// 자신의 위치를 보낸다.
				break;
			case 0x06 :	// 레벨업 포인트가 더해졌다.
				// SECURITY FIX N23 (2026-12-03): only in game (it ran on the character select screen)
				if( gObjIsGamePlaing(&gObj[aIndex]) == FALSE ) break;
				CGLevelUpPointAdd((LPPMSG_LVPOINTADD)aRecv, aIndex);
				break;
			case 0x12 :
				gObjMoveDataLoadingOK(aIndex);
				break;
			case 0x30 :	// 0.96.40: teclas de skill (T27)
				if( gObjIsGamePlaing(&gObj[aIndex]) == FALSE ) break;	// SECURITY FIX N23 (2026-12-03)
				GCSkillKeyRecv(aRecv, aIndex);
				break;
			}
			}
			break;
		}
	}
	else
	{
		LPOBJECTSTRUCT lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];
		// SECURITY FIX (2026-12-02): the "in game" check below was commented out, so game packets (trade,
		// items, guild, warehouse...) ran on the character select screen with no character loaded. Only the
		// keep-alive (0x0E), main.exe check (0x03), ping (0x71) and packet checksum (0x72) may arrive before
		// the character is in game. Also drop packets shorter than a header.
		if( aLen < 3 )
		{
			return;
		}
		if( gObjIsGamePlaing(lpObj) == FALSE )
		{
			if( protoNum != 0x0E && protoNum != 0x03 && protoNum != 0x71 && protoNum != 0x72 )
			{
				return;
			}
		}
		/*if( gObjIsGamePlaing(lpObj) == FALSE ) 
		{
			if( protoNum != 0x0E )
			{
				LogAdd("error-L3 : %d %s Game Not Play(Protocol:%x,len:%d)", aIndex, gObj[aIndex].Name, protoNum, aLen);
				return;
			}
		}
		*/
		

		switch( protoNum )
		{
		case 0x00 :
			tempindex = aIndex;
			PChatProc((LPPMSG_CHATDATA)aRecv, aIndex);
			break;
		case 0x01 :
			CGChatRecv((LPPMSG_CHATDATA_NUMBER)aRecv, aIndex);
			break;
		case 0x02 :
			CGChatWhisperRecv((LPPMSG_CHATDATA_WHISPER)aRecv, aIndex);
			break;
		case 0x03 :
			CGCheckMainRecv((LPPMSG_CHECK_MAINEXE_RESULT)aRecv, aIndex);
			break;
		case 0x0E :	// 사용자 접속 체크
			CGLiveClient((LPPMSG_CLIENTTIME)aRecv, aIndex);
			break;
		case 0x10 :
			// SECURITY FIX (2026-12-02): the position and the path are validated (ProtocolMove.cpp).
			CGMoveRecv((LPPMSG_MOVE)aRecv, aIndex, aLen);
			break;
		case 0x11 :
			// SECURITY FIX (2026-12-02): the position is validated (ProtocolMove.cpp).
			CGPositionSetRecv((LPPMSG_POSISTION_SET)aRecv,aIndex);
			break;
		case 0x15 :
			CGAttack((LPPMSG_ATTACK)aRecv, aIndex);
			break;
		case 0x18 :
			CGActionRecv((LPPMSG_ACTION)aRecv, aIndex);
			break;
		case 0x19 :
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
				CGMagicAttack((LPPMSG_MAGICATTACK)aRecv, aIndex);
			break;
		// 0.96.40: o 0x1A (CGPosMagicAttackRecv) saiu do despacho.
		case 0x1C :
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
				CGTeleportRecv((LPPMSG_TELEPORT)aRecv, aIndex);
			break;
		case 0x1D :
			CGBeattackRecv(aRecv, aIndex, 0);
			break;
		case 0x1E :
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
				CGDurationMagicRecv((LPPMSG_DURATION_MAGIC_RECV)aRecv, aIndex);
			break;
		case 0x22 :	// 아이템 줍겠다고 요청
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
				CGItemGetRequest((LPPMSG_ITEMGETREQUEST)aRecv, aIndex);
			break;
		case 0x23 :	// 유저가 아이템을 버리겠다고 요청
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
				CGItemDropRequest((LPPMSG_ITEMTHROW)aRecv, aIndex, 0);
			break;
		case 0x24 :	// 자신의 아이템 장착 요구
			CGInventoryItemMove((LPPMSG_INVENTORYITEMMOVE)aRecv, aIndex);
			break;
		case 0x26 :	// 사용자가 아이템을 사용한다고 서버에 요청
			CGUseItemRecv((LPPMSG_USEITEM)aRecv, aIndex);
			break;
		case 0x30 :	// 말을 걸어왔다.
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
				CGTalkRequestRecv((LPPMSG_TALKREQUEST)aRecv, aIndex);
			break;
		case 0x31 :	// 0.96.40: closes the NPC window (T34)
			CGCloseWindow(aIndex);
			break;
		case 0x32 :	// 상점에서 사기..
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
				CGBuyRequestRecv((LPPMSG_BUYREQUEST)aRecv, aIndex);
			break;
		case 0x33 :	// 상점에서 물건 팔기 요청
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
				CGSellRequestRecv((LPPMSG_SELLREQUEST)aRecv, aIndex);
			break;
		case 0x34 :	// 0.96.40: conserto de item (T34)
			CGModifyRequestItem(aRecv, aIndex);
			break;
		case 0x36 :
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
				CGTradeRequestSend((LPPMSG_TRADE_REQUEST)aRecv, aIndex);
			break;
		case 0x37 :
			CGTradeResponseRecv((LPPMSG_TRADE_RESPONSE)aRecv, aIndex);
			break;
		case 0x3A :
			CGTradeMoneyRecv((LPPMSG_TRADE_GOLD)aRecv, aIndex);
			break;
		case 0x3C :
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
				CGTradeOkButtonRecv((LPPMSG_TRADE_OKBUTTON)aRecv, aIndex);
			break;
		case 0x3D :
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
				CGTradeCancelButtonRecv(aIndex);
			break;
		case 0x40 :	// 상대에게 파티를 요청한다.
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
				CGPartyRequestRecv((LPPMSG_PARTYREQUEST)aRecv, aIndex);
			break;
		case 0x41 :
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
				CGPartyRequestResultRecv((LPPMSG_PARTYREQUESTRESULT)aRecv, aIndex);
			break;
		case 0x42 :
			CGPartyList(aIndex);
			break;
		case 0x43 :		
			if( PacketCheckTime(&gObj[aIndex]) == TRUE ) 
				CGPartyDelUser((LPPMSG_PARTYDELUSER)aRecv, aIndex);	
			break;
		case 0x50 :
			CGGuildRequestRecv((LPPMSG_GUILDJOINQ)aRecv, aIndex);
			break;
		case 0x51 :
			CGGuildRequestResultRecv((LPPMSG_GUILDQRESULT)aRecv, aIndex);
			break;
		case 0x52 :
			CGGuildListAll(aIndex);
			break;
		case 0x53 :
			CGGuildDelUser((LPPMSG_GUILDDELUSER)aRecv, aIndex);
			break;
		case 0x54 : 
			CGGuildMasterAnswerRecv((LPPMSG_GUILDMASTERANSWER)aRecv, aIndex);
			break;
		case 0x55 :
			CGGuildMasterInfoSave(aIndex, (LPPMSG_GUILDINFOSAVE)aRecv);
			break;
		case 0x57 :
			CGGuildMasterCreateCancel(aIndex);
			break;
		case 0x61 :
			GCGuildWarRequestSendRecv((LPPMSG_GUILDWARSEND_RESULT)aRecv, aIndex);
			break;
		case 0x71 :	// 0.96.40: ping (T53)
			GCPingSendRecv(aRecv, aIndex);
			break;
		case 0x72 :	// 0.96.40: checksum de pacote (T24)
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
				GCPacketCheckSumRecv(aRecv, aIndex);
			break;
		case 0x81 :
			CGWarehouseMoneyInOut(aIndex, (LPPMSG_WAREHOUSEMONEYINOUT)aRecv);
			break;
		case 0x82 :
			CGWarehouseUseEnd(aIndex);
			break;
		case 0x83 :	// 0.96.40: vault password (T36)
			GCWarehouseRecivePassword(aIndex, aRecv);
			break;
		case 0x86 :
			CGChaosBoxItemMixButtonClick(aIndex);
			break;
		case 0x87 :
			CGChaosBoxUseEnd(aIndex);
			break;
		case 0x90 :	// 0.96.40: Devil Square (T46)
			GCReqmoveDevilSquare(aRecv, aIndex);
			break;
		case 0x91 :
			GCReqDevilSquareRemainTime(aRecv, aIndex);
			break;
		case 0x95 :	// 0.96.40: EventChip, Rena e Stone (T51)
			GCRegEventChipRecv(aRecv, aIndex);
			break;
		case 0x96 :
			GCGetMutoNumRecv(aRecv, aIndex);
			break;
		case 0x97 :
			GCUseEndEventChipRescv(aIndex);
			break;
		case 0x98 :
			GCUseRenaChangeZenRecv(aIndex);
			break;
		case 0x99 :	// 0.96.40: server transfer (T53)
			CGReqMoveOtherServer(aRecv, aIndex);
			break;
		case 0x9A :	// 0.96.40: Blood Castle (T47)
			CGRequestEnterBloodCastle(aRecv, aIndex);
			break;
		case 0x9B :	// 0.96.40: aceito e ignorado
			break;
		case 0xA0 :	// 0.96.40: quest (T49)
			CGRequestQuestInfo(aIndex);
			break;
		case 0xA2 :
			CGSetQuestState(aRecv, aIndex);
			break;
		case 0xB0 :	// 0.96.40: teleporte de alvo (T40)
			if( DataEncryptCheck(aIndex, protoNum, Encrypt) )
				CGTargetTeleportRecv(aRecv, aIndex);
			break;
		default :	// 이상한 프로토콜이 오면 종료시킨다.
#if ( LOCALCONNECT == 0 )			
			LogAddC(LOGC_RED,"error-L2 : account:%s name:%s HEAD:%x (%s,%d) State:%d", gObj[aIndex].AccountID, gObj[aIndex].Name, protoNum, __FILE__, __LINE__, gObj[aIndex].Connected);
			CloseClient(aIndex);
#else 
			PEchoProc(aRecv, aLen, aIndex);
			gObj[aIndex].ConnectCheckTime = GetTickCount();
#endif
			
			break;
		} // switch( protoNum )
	}
}

void TestSend()
{
	PMSG_TEST	pMsg;
	int			size;

	size = sizeof( PMSG_TEST );
	pMsg.h.c			= 0xC2;
	pMsg.h.headcode		= 0xFF;
	pMsg.h.sizeH			= HIBYTE(size);
	pMsg.h.sizeL			= LOBYTE(size);
	DataSend(tempindex, (LPBYTE)&pMsg, size);
	DataSend(tempindex, (LPBYTE)&pMsg, size);
	LogAdd("TEST Data Send");
}

// 자신을 보는 플레이어에게 메시지 전달
void MsgSendV2(LPOBJECTSTRUCT lpObj, LPBYTE Msg, int size)
{
	for( int n=0; n<MAXVIEWPORTOBJECT; n++ )
	{
		if( lpObj->VpPlayer2[n].type == OBJTYPE_CHARACTER )
		{
			if( lpObj->VpPlayer2[n].state )
				DataSend(lpObj->VpPlayer2[n].number, Msg, size);
		}
	}
}


// [0x0E] 클라이언트가 살아있다고 메시지를 보내오면 시간을 세팅한다.
void CGLiveClient(LPPMSG_CLIENTTIME lpClientTime, short aIndex)
{
	gObj[aIndex].ConnectCheckTime = GetTickCount();

	// 클라이언트와 서버의 시간이 10초 이상 차이나면
#if (SPEEDHACK_CHECK == 0) 
	return;
#endif
#if (TESTSERVER == 1 )
	return;
#endif

	// 인증된 상태에서만 체킹한다.
	if( gObj[aIndex].CheckSpeedHack )
	{
		int systemtick;
		int usertick;
		int checktime;
		systemtick = GetTickCount()-gObj[aIndex].CheckTick2;
		usertick   = (lpClientTime->Time-gObj[aIndex].CheckTick);
		checktime = systemtick-usertick;
		//LogAdd("시간 체크 : %d system:%d user:%d total:%d (%d %d)", lpClientTime->Time,systemtick, usertick,checktime, gObj[aIndex].CheckTick2, gObj[aIndex].CheckTick);
		//if( (checktime < -(7*1000)) || (checktime > (7*1000)) ) 
		// 빠른 사용자만 종료 시킴
		if( checktime < -(7*1000) ) 
		{
			LogAddTD(lMsg.Get(470),gObj[aIndex].AccountID, gObj[aIndex].Name, checktime);
			CloseClient(aIndex);
		}

		// 0.96.40 (0x00415213): every 46 packets the client clock reference is reset
		gObj[aIndex].CheckTickCount++;
		if( gObj[aIndex].CheckTickCount > 45 )
		{
			gObj[aIndex].CheckTick		= lpClientTime->Time;
			gObj[aIndex].CheckTickCount	= 0;
		}
		/*
		if( gObj[aIndex].Connected == CSS_GAMEPLAYING )
		{			
			if( gObj[aIndex].pInventory[EQUIPMENT_BOOTS].IsItem() )
			{
				if( lpClientTime->BootsLevel > gObj[aIndex].pInventory[EQUIPMENT_BOOTS].GetLevel() )
				{
					LogAddTD("[%s][%s] 부츠 레벨 이상으로 접속 차단 %d",gObj[aIndex].AccountID, gObj[aIndex].Name, lpClientTime->BootsLevel);
					CloseClient(aIndex);
				}
			}
		}
		*/
	}

	// 0.96.40 (0x00415269): the client sends the attack and magic speed it is using;
	// higher than the server's four times in a row, it gets disconnected.
	if( gObj[aIndex].Connected == CSS_GAMEPLAYING )
	{
		if( gObj[aIndex].m_AttackSpeed < lpClientTime->AttackSpeed ||
			gObj[aIndex].m_MagicSpeed  < lpClientTime->MagicSpeed )
		{
			LogAddC(LOGC_RED, "[%s][%s][%s] ClientHack Detected : Editing AttackSpeed [%d][%d] [%d][%d]",
				gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[aIndex].Ip_addr,
				gObj[aIndex].m_AttackSpeed, lpClientTime->AttackSpeed,
				gObj[aIndex].m_MagicSpeed, lpClientTime->MagicSpeed);

			gObj[aIndex].m_AttackSpeedHackDetectedCount++;
			if( gObj[aIndex].m_AttackSpeedHackDetectedCount > 3 )
			{
				CloseClient(aIndex);
			}
		}
		else
		{
			gObj[aIndex].m_AttackSpeedHackDetectedCount = 0;
		}
	}
}


// 체크섬 키를 암호화 한다.
inline WORD EncryptCheckSumKey( WORD wSource)
{
	WORD wRandom = rand() % 0x40;	// 쓰레기값
	WORD wAcc = ( ( wSource & ( 0x3FF - 0xF)) << 6) | ( wRandom << 4) | ( wSource & 0xF);	// 10자리중 앞의 6개를 앞으로

	return ( wAcc ^ 0xB479);
}


// 체크섬 키를 보낸다.
void GCCheckMainExeKeySend(int aIndex)
{
	PMSG_CHECK_MAINEXE	pMsg;

	gObj[aIndex].CheckSumTableNum	= rand()%1024;
	gObj[aIndex].CheckSumTime		= GetTickCount();

	pMsg.h.c			= PMHC_BYTE;
	pMsg.h.headcode		= 0x03;
	pMsg.h.size			= sizeof( pMsg );
	pMsg.m_wKey			= EncryptCheckSumKey( gObj[aIndex].CheckSumTableNum );

	// 0.96.40 (0x00415430): without this log line
	//LogAddL("error-L3 : 실행파일 체크 보냄 : %s key : %d %d %d", gObj[aIndex].AccountID , gObj[aIndex].CheckSumTableNum, dwgCheckSum[gObj[aIndex].CheckSumTableNum], pMsg.m_wKey);
	DataSend( aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// [0x03] 
void CGCheckMainRecv(LPPMSG_CHECK_MAINEXE_RESULT lpMsg, int aIndex)
{
	// 0.96.40 (0x00415570): the Webzen IP is a different one, always applies and sets m_InWebzen, which takes the
	// character out of CPacketCheckSum
	// SECURITY FIX N28 (2026-12-03): the main.exe check was skipped for a fixed Webzen office IP. Off:
	// behind a proxy/NAT that happened to have this address, any client would skip the check.
	if( 0 && strcmp(gObj[aIndex].Ip_addr , "218.234.76.33") == 0 ) 
	{
		gObj[aIndex].CheckSumTime = 0;
		gObj[aIndex].m_InWebzen = 1;
		return;
	}

	//LogAddL("error-L1 : 실행파일 체크 key : %d %d", gObj[aIndex].CheckSumTableNum, lpMsg->m_dwKey);

	if( gObj[aIndex].CheckSumTableNum < 0 || gObj[aIndex].CheckSumTableNum > 1023 )
	{
		LogAdd("error-L1 : [%s][%s] CheckSum-Exe error ", gObj[aIndex].AccountID, gObj[aIndex].Name);
		CloseClient(aIndex);
		return;
	}
	
	// 0.96.40: the computation is CMultiCheckSum's (0x0049C7F0), which returns TRUE when it does NOT match
	if( g_MultiChecksum.CompareCheckSum(aIndex, gObj[aIndex].CheckSumTableNum, lpMsg->m_dwKey) )
	{
		LogAddC(LOGC_RED, "error-L1 : CheckSum-Exe error %d %d [%s]", lpMsg->m_dwKey, gObj[aIndex].CheckSumTableNum, gObj[aIndex].AccountID);
		CloseClient(aIndex);
		return;
	}
	gObj[aIndex].CheckSumTime		= 0;
}


//----------------------------------------------------------------------------
void PEchoProc(BYTE *aMsg, int aLen, short aIndex)
{
	for( int n=0; n<MAX_OBJECT; n++)
	{
		if( gObj[n].Connected >= 1 )
		{
			DataSend(n, (LPBYTE)aMsg, aLen);
		}
	}
	
	//MsgSendV2(&gObj[aIndex], (LPBYTE)aMsg, aLen);
}

void GCResultSend(int aIndex, BYTE headcode, BYTE result)
{
	PMSG_DEFRESULT		pResult;

	pResult.h.c			= PMHC_BYTE;
	pResult.h.headcode	= headcode;
	pResult.h.size		= sizeof(pResult);
	pResult.result		= result;

	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
}

//----------------------------------------------------------------------------
// [0xF3][0x05] 레벨이 업 되었다고 알린다.
// 0.96.40 (0x00417AB0)
void GCLevelUpMsgSend(int aIndex, WORD Level, BYTE LevelUpPoint, int MaxLife, int MaxMana, WORD MaxBP, short AddPoint, short MaxAddPoint)
{
	PMSG_LEVELUP pMsg;

	pMsg.h.c			= PMHC_BYTE;
	pMsg.h.headcode		= 0xF3;
	pMsg.h.size			= sizeof(pMsg);
	pMsg.subcode		= 0x05;
	pMsg.Level			= Level;
	pMsg.LevelUpPoint	= LevelUpPoint;
	pMsg.MaxLife        = (WORD)MaxLife;
	pMsg.MaxMana        = (WORD)MaxMana;
	pMsg.MaxBP          = MaxBP;
	pMsg.AddPoint       = AddPoint;
	pMsg.MaxAddPoint    = MaxAddPoint;
	pMsg.Pad12          = 0;
	pMsg.MaxLife32      = MaxLife;
	pMsg.MaxMana32      = MaxMana;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// [0xF3][0x06] 레벨업 포인트가 더해졌다.
void CGLevelUpPointAdd(LPPMSG_LVPOINTADD lpMsg, int aIndex)
{
	// 인증도 안받은 상태라면 종료시킨다.
	if( gObjIsConnected(aIndex) == FALSE )
	{
		CloseClient ( aIndex );
		return;
	}

	PMSG_LVPOINTADDRESULT	pMsg;
	
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0xF3;
	pMsg.h.size		= sizeof(pMsg);
	pMsg.subcode	= 0x06;
	pMsg.ResultType	= 0;
	pMsg.MaxLifeAndMana   = 0;
	pMsg.MaxBP            = 0;
	pMsg.Pad0A            = 0;
	pMsg.MaxLifeAndMana32 = 0;
	if( gObjLevelUpPointAdd(lpMsg->Type, &gObj[aIndex])==TRUE)
	{
		pMsg.ResultType	= (0x01<<4);
		pMsg.ResultType += lpMsg->Type;
		switch( lpMsg->Type )
		{
		case 2 : // 체력 
			pMsg.MaxLifeAndMana = (WORD)(gObj[aIndex].MaxLife);
			pMsg.MaxLifeAndMana32 = (int)(gObj[aIndex].MaxLife);
			break;
		case 3 : // 에너지
			pMsg.MaxLifeAndMana = (WORD)(gObj[aIndex].MaxMana);
			pMsg.MaxLifeAndMana32 = (int)(gObj[aIndex].MaxMana);
			break;
		}
		// 0.96.40: max AG is recalculated and goes in the reply
		gObjSetBP(aIndex);
		pMsg.MaxBP = (WORD)(gObj[aIndex].MaxBP+gObj[aIndex].AddBP);
	}
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// [0xF3][0x14] 인벤토리 아이템을 보낸다.
void GCInventoryItemOneSend(int aIndex, int pos)
{
	PMSG_INVENTORYITEMMODIFY	pMsg;

	if( gObj[aIndex].pInventory[pos].IsItem() == FALSE ) return;

	pMsg.h.c			= PMHC_BYTE;
	pMsg.h.headcode		= 0xF3;
	pMsg.h.size			= sizeof( pMsg );
	pMsg.subcode		= 0x14;
	pMsg.Pos			= pos;
	ItemByteConvert(pMsg.ItemInfo, gObj[aIndex].pInventory[pos] );
		
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// [0xF3][0x11] 마법 리스트를 보내는데.. 하나만 보내는거
void GCMagicListOneSend(int aIndex, char Pos, BYTE type, BYTE level, BYTE skill )
{
	PMSG_MAGICLISTCOUNT	pCount;
	PMSG_MAGICLIST		pList;
	char sendbuf[256];
	int  lOfs=sizeof(pCount);

	pCount.h.c			= PMHC_BYTE;
	pCount.h.headcode	= 0xF3;
	pCount.subcode		= 0x11;
	pCount.h.size		= 0;
	// 0.96.40 (0x00417D80): 0xFE = adds one skill. With 1, the client replaced the whole list
	// with this skill.
	pCount.Count        = 0xFE;
	
	pList.Pos           = Pos;
	pList.MagicInfo[0]  = type;
	pList.MagicInfo[1]  = (level<<3);
	pList.MagicInfo[1]  |= (skill&0x07);
	
	memcpy(sendbuf+lOfs, &pList, sizeof(pList));
	lOfs += sizeof( pList );

	pCount.h.size = lOfs;
	memcpy(sendbuf, &pCount, sizeof(pCount));

	DataSend(aIndex, (LPBYTE)sendbuf, lOfs);
}

void GCPkLevelSend(int aIndex, BYTE pklevel)
{
	PMSG_PKLEVEL	pMsg;
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0xF3;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.subcode	= 0x08;
	pMsg.NumberH	= HIBYTE(aIndex);
	pMsg.NumberL	= LOBYTE(aIndex);
	pMsg.PkLevel	= pklevel;
	
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	MsgSendV2(&gObj[aIndex], (LPBYTE)&pMsg, pMsg.h.size);
}

// [0xF3][0x11] 마법리스트 에서 삭제 하나만 보내는거
void GCMagicListOneDelSend(int aIndex, char Pos, BYTE type, BYTE level, BYTE skill )
{
	PMSG_MAGICLISTCOUNT	pCount;
	PMSG_MAGICLIST		pList;
	char sendbuf[256];
	int  lOfs=sizeof(pCount);

	pCount.h.c			= PMHC_BYTE;
	pCount.h.headcode	= 0xF3;
	pCount.subcode		= 0x11;
	pCount.h.size		= 0;
	pCount.Count        = 0xFF;	// 0.96.40 (0x00417F30): 0xFF = apaga uma skill (era 0)
	
	pList.Pos           = Pos;
	pList.MagicInfo[0]  = type;
	pList.MagicInfo[1]  = (level<<3);
	pList.MagicInfo[1]  |= (skill&0x07);
	
	memcpy(sendbuf+lOfs, &pList, sizeof(pList));
	lOfs += sizeof( pList );

	pCount.h.size = lOfs;
	memcpy(sendbuf, &pCount, sizeof(pCount));

	DataSend(aIndex, (LPBYTE)sendbuf, lOfs);
}

// [0xF3][0x11] 마법 리스트를 보내는데.. 한 유저의 모든 마법을 모두 보낸다.
void GCMagicListMultiSend( LPOBJECTSTRUCT lpObj )
{
	PMSG_MAGICLISTCOUNT	pCount;
	PMSG_MAGICLIST		pList;
	char sendbuf[256];
	int  lOfs=sizeof(pCount);
	int	 Count=0;

	pCount.h.c			= PMHC_BYTE;
	pCount.h.headcode	= 0xF3;
	pCount.subcode		= 0x11;
	pCount.h.size		= 0;
	
	for( int n=0; n<MAX_MAGIC; n++)
	{
		if( lpObj->Magic[n].IsMagic() == TRUE )
		{
			pList.Pos            = n;
			pList.MagicInfo[0]   = lpObj->Magic[n].m_Skill;//(lpObj->Magic[n].m_Type<<4)+(lpObj->Magic[n].m_Index);
			pList.MagicInfo[1]   = (lpObj->Magic[n].m_Level<<3);
			pList.MagicInfo[1]  |= (lpObj->Magic[n].m_Skill&0x07);

			memcpy(sendbuf+lOfs, &pList, sizeof(pList));
			lOfs += sizeof( pList );
			Count++;
		}
	}
	pCount.Count  = Count;
	pCount.h.size = lOfs;
	memcpy(sendbuf, &pCount, sizeof(pCount));

	DataSend(lpObj->m_Index, (LPBYTE)sendbuf, lOfs);
}

//----------------------------------------------------------------------------
// [0xF3][0x13] 장비리스트를 보낸다.
//----------------------------------------------------------------------------
void GCEquipmentSend(int aIndex)
{
	PMSG_EQUIPMENTLIST	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0xF3;
	pMsg.h.size		= sizeof(pMsg);
	pMsg.subcode	= 0x13;

	pMsg.NumberH = HIBYTE(aIndex);
	pMsg.NumberL = LOBYTE(aIndex);

	gObjMakePreviewCharSet(aIndex);

	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];
	
	// 0.96.40 (0x00418200): pacote de 0x10 bytes, copia 10 bytes do CharSet (+0x2FC, 11 bytes).
	memcpy(pMsg.Equipment, lpObj->CharSet, sizeof(pMsg.Equipment));
	MsgSendV2(lpObj, (LPBYTE)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// [0xF3][0x20] 소환몬스터의 Life를 알린다.
void GCRecallMonLife(int aIndex, int maxlife, int life )
{
	if( maxlife <= 0 ) return;

	PMSG_RECALLMONLIFE	pMsg;

	BYTE per  = (life*100)/maxlife;

	pMsg.h.c			= PMHC_BYTE;
	pMsg.h.headcode		= 0xF3;
	pMsg.h.size			= sizeof(pMsg);
	pMsg.subcode		= 0x20;
	pMsg.Life			= per;
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// [0xF3][0x22] 시간을 표시한다. (전투 축구)
void GCTimeViewSend(int aIndex, int second)
{
	PMSG_TIMEVIEW	pMsg;

	pMsg.h.c			= PMHC_BYTE;
	pMsg.h.headcode		= 0xF3;
	pMsg.h.size			= sizeof(pMsg);
	pMsg.subcode		= 0x22;
	pMsg.Second			= second;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// [0xF3][0x23] 골을 보낸다.
void GCGoalSend(int aIndex, char *Name1, BYTE score1, char *Name2, BYTE score2)
{
	PMSG_GOALSEND pMsg;

	pMsg.h.c			= PMHC_BYTE;
	pMsg.h.headcode		= 0xF3;
	pMsg.h.size			= sizeof(pMsg);
	pMsg.subcode		= 0x23;

	memcpy(pMsg.RedTeamName, Name1, MAX_GUILDNAMESTRING);
	pMsg.RedTeamScore   = score1;
	memcpy(pMsg.BlueTeamName, Name2, MAX_GUILDNAMESTRING);
	pMsg.BlueTeamScore   = score2;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// [0x22] 돈 액수를 보낸다.
//----------------------------------------------------------------------------
void GCMoneySend(int aIndex, DWORD money)
{
	PMSG_ITEMGETRESULT	pMsg;
	WORD hiWord, loWord;

	pMsg.h.c		= PMHCE_BYTE;
	pMsg.h.headcode	= 0x22;
	pMsg.h.size     = sizeof( pMsg );
	pMsg.result     = 0xFE;

	hiWord = HIWORD(money);
	loWord = LOWORD(money);

	pMsg.Data[0] = HIBYTE(hiWord);
	pMsg.Data[1] = LOBYTE(hiWord);
	pMsg.Data[2] = HIBYTE(loWord);
	pMsg.Data[3] = LOBYTE(loWord);

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// [0x22] 인벤토리에 아이템 추가 
//----------------------------------------------------------------------------
void GCItemInventoryPutSend(int aIndex, BYTE result, BYTE iteminfo1, BYTE iteminfo2)
{
	PMSG_ITEMGETRESULT	pResult;
	pResult.h.c        = PMHCE_BYTE;
	pResult.h.headcode = 0x22;
	pResult.h.size     = sizeof( pResult );
	pResult.result     = result;
	pResult.Data[0]	   = iteminfo1;
	pResult.Data[1]	   = iteminfo2;	
	pResult.h.size	  -= 2;
	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
}

// 0x2B 아이템을 준다.
void GCItemGive(int aIndex, LPBYTE data)
{
	PMSG_ITEMGIVE	pMsg;

	pMsg.h.c = PMHC_BYTE;
	pMsg.h.headcode = 0x2B;
	pMsg.h.size = sizeof( pMsg );
	memcpy(pMsg.Data, data, 4);
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

//////////////////////////////////////////////////////////////////////////////
// 맵에 접속하면 자신의 위치및 정보를 보냄
void ObjectMapJoinPositionSend(short aIndex)
{
	PMSG_USERMAPJOIN	pObject;

	pObject.h.c         = PMHC_BYTE;
	pObject.h.size      = sizeof( PMSG_USERMAPJOIN );
	pObject.h.headcode  = PMHC_MAPJOIN;
	pObject.subcode     = 0x03;

	pObject.NumberH   = HIBYTE(aIndex);
	pObject.NumberL   = LOBYTE(aIndex);
	pObject.X		  = (BYTE)gObj[aIndex].X;
	pObject.Y		  = (BYTE)gObj[aIndex].Y;
	pObject.MapNumber = gObj[aIndex].MapNumber;
	pObject.Dir	      = gObj[aIndex].Dir;

	DataSend(aIndex, (LPBYTE)&pObject, pObject.h.size);
}

//////////////////////////////////////////////////////////////////////////////
// [0x26] 캐릭터에게 생명력을 다시 채워준다.
void GCReFillSend(int aIndex, int Life, BYTE Ipos, BYTE flag)
{
	PMSG_REFILL	pMsg;
	
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x26;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.IPos       = Ipos;
	pMsg.LifeH		= HIBYTE(Life);
	pMsg.LifeL		= LOBYTE(Life);
	pMsg.Flag		= 0;
	pMsg.Life32		= Life;
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 0.96.40 (0x00429050): 0x27 has 8 bytes, with BP after mana (the flag is not sent).
void GCManaSend(int aIndex, int Mana, BYTE Ipos, BYTE flag, WORD BP)
{
	if( aIndex < 0  || aIndex > MAX_OBJECT-1 )
	{
		LogAdd("return %s %d", __FILE__, __LINE__);
		return;
	}
	if( gObj[aIndex].Type != OBJTYPE_CHARACTER ) return;

	// FIX MP 32 bits (2026-12-03): 12 bytes; [4]/[5] wrapped above 65535 (and the old short went
	// negative above 32767), the real value goes at +8.
	BYTE pMsg[12];

	pMsg[0] = PMHC_BYTE;
	pMsg[1] = sizeof( pMsg );
	pMsg[2] = 0x27;
	pMsg[3] = Ipos;
	pMsg[4] = HIBYTE((WORD)Mana);
	pMsg[5] = LOBYTE((WORD)Mana);
	pMsg[6] = HIBYTE(BP);
	pMsg[7] = LOBYTE(BP);
	*(int*)(pMsg + 8) = Mana;
	DataSend(aIndex, pMsg, pMsg[1]);
}

//////////////////////////////////////////////////////////////////////////////
// [0x27] 캐릭터에게 마나 량을 알린다.
void GCManaSend(int aIndex, int Mana, BYTE Ipos, BYTE flag)
{
	// FIX MP 32 bits (2026-12-03): same 12-byte packet as the version with BP (the client reads the BP at
	// [6]/[7] and the real Mana at +8; the old 7-byte packet left them out).
	if( aIndex < 0  || aIndex > MAX_OBJECT-1 )
	{
		LogAdd("return %s %d", __FILE__, __LINE__);
		return;
	}
	if( gObj[aIndex].Type != OBJTYPE_CHARACTER ) return;
	WORD BP = (Ipos == 0xFE) ? (WORD)(gObj[aIndex].MaxBP+gObj[aIndex].AddBP) : (WORD)gObj[aIndex].BP;
	GCManaSend(aIndex, Mana, Ipos, flag, BP);
}	

//////////////////////////////////////////////////////////////////////////////
// [0x28] 인벤토리의 특정 위치의 아이템을 삭제시킨다.
void GCInventoryItemDeleteSend(int aIndex, BYTE pos, BYTE flag)
{
	PMSG_INVENTORYDELETE	pMsg;
	
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x28;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.IPos       = pos;
	pMsg.Flag		= flag;
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}


//////////////////////////////////////////////////////////////////////////////
// [0x29] 아이템 사용으로 인한 특수 능력 시간 알림
// 0.96.40 (0x004291A0): the packet goes out as C3 (encrypted) and carries the number the caller passed
// (0.78.02 sent C1 and always 0).
void GCItemUseSpecialTimeSend(int aIndex, BYTE number, int time)
{
	PMSG_ITEMUSESPECIALTIME	pMsg;

	if( time > 65535 ) time = 65535;

	PHeadSetBE((LPBYTE)&pMsg, 0x29, sizeof( pMsg ));
	pMsg.Number     = number;
	pMsg.Time       = (WORD)time;
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}


//////////////////////////////////////////////////////////////////////////////
// [0x2A] 특정 아이템의 내구력을 알린다.
void GCItemDurSend(int aIndex, BYTE pos, BYTE dur, BYTE flag)
{
	PMSG_ITEMDUR	pMsg;
	
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x2A;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.IPos       = pos;
	pMsg.Dur		= dur;
	pMsg.Flag		= flag;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 0.96.40 (0x00429270): copy of GCItemDurSend, with the same packet. Name from S5.4. In the binary only
// the function at 0x00466130 calls it (user.cpp, batch L11a, not yet checked).
void GCItemDurSend2(int aIndex, BYTE pos, BYTE dur, BYTE flag)
{
	PMSG_ITEMDUR	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x2A;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.IPos       = pos;
	pMsg.Dur		= dur;
	pMsg.Flag		= flag;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

//////////////////////////////////////////////////////////////////////////////
// [0x0F] 날씨의 변화를 알린다.
void CGWeatherSend(int aIndex, BYTE weather)
{
	PMSG_WEATHER	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x0F;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Weather    = weather;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 0.96.40 (0x00429320): [0xF3][0x40] server command. With type 1, Cmd1 is the number of the message
// box the client opens. Name from S5.4.
void GCServerCmd(int aIndex, BYTE type, BYTE Cmd1, BYTE Cmd2)
{
	PMSG_SERVERCMD	ServerCmd;

	PHeadSubSetB((LPBYTE)&ServerCmd, 0xF3, 0x40, sizeof(ServerCmd));

	ServerCmd.CmdType = type;
	ServerCmd.X = Cmd1;
	ServerCmd.Y = Cmd2;

	DataSend(aIndex, (LPBYTE)&ServerCmd, ServerCmd.h.size);
}

// 0.96.40 (0x00429E30): sends to all characters on a map. S5.4 name.
void AllSendSameMapMsg(LPBYTE Msg, int size, BYTE mapnumber)
{
	for( int n=0; n<MAX_OBJECT; n++)
	{
		if( gObj[n].Connected == 3 && (gObj[n].Type == OBJTYPE_CHARACTER) &&
			gObj[n].MapNumber == mapnumber )
		{
			DataSend(n, (LPBYTE)Msg, size);
		}
	}
}

// 0.96.40 (0x0042B310): the client sends the checksum of one of the 22 watched functions
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		funcindex;		// +3
	DWORD		CheckSum;		// +4
} PMSG_PACKETCHECKSUM, *LPPMSG_PACKETCHECKSUM;

void GCPacketCheckSumRecv(LPBYTE aRecv, int aIndex)
{
	LPPMSG_PACKETCHECKSUM lpMsg = (LPPMSG_PACKETCHECKSUM)aRecv;

	gPacketCheckSum.AddCheckSum(aIndex, lpMsg->funcindex, lpMsg->CheckSum);
}
