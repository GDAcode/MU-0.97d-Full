//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLCHAT.CPP
// Split from protocol.cpp in T04: chat, server messages and whisper (T29). Functions moved unchanged.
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
#include "SendHackLog.h"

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
// 유저가 보낸 채팅데이터를 다른 사람들 에게 보낸다.
//----------------------------------------------------------------------------
void ChatSend(LPOBJECTSTRUCT lpObj, char *szChat)
{
	int len = strlen(szChat);

	if( len < 1 ) return;
	if( len > MAX_CHAT-1 ) return;

	PMSG_CHATDATA_NUMBER	pMsg;
	
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x01;
	pMsg.h.size		= sizeof(pMsg)-MAX_CHAT;
	pMsg.h.size	   += (BYTE)(len+1);
	
	strcpy(pMsg.chatmsg, szChat);

	pMsg.NumberH	= HIBYTE(lpObj->m_Index);
	pMsg.NumberL	= LOBYTE(lpObj->m_Index);

	MsgSendV2(lpObj, (LPBYTE)&pMsg, pMsg.h.size);
}

void vChatSend(LPOBJECTSTRUCT lpObj, char *szChat, ...)
{
	char szBuffer[256]="";
	va_list		pArguments;

	va_start(pArguments, szChat);
    vsprintf(szBuffer, szChat, pArguments);
    va_end(pArguments);
	
	int len = strlen(szBuffer);

	if( len < 1 ) return;
	if( len > MAX_CHAT-1 ) return;

	PMSG_CHATDATA_NUMBER	pMsg;
	
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x01;
	pMsg.h.size		= sizeof(pMsg)-MAX_CHAT;
	pMsg.h.size	   += (BYTE)(len+1);
	
	strcpy(pMsg.chatmsg, szBuffer);

	pMsg.NumberH	= HIBYTE(lpObj->m_Index);
	pMsg.NumberL	= LOBYTE(lpObj->m_Index);

	MsgSendV2(lpObj, (LPBYTE)&pMsg, pMsg.h.size);
}


void AllSendServerMsg(char *chatmsg)
{
	PMSG_NOTICE	pNotice;
	pNotice.h.c			= PMHC_BYTE;			
	pNotice.h.headcode	= 0x0D;
	pNotice.type		= 0;
	strcpy(pNotice.Notice, chatmsg);
	pNotice.h.size = 4+(strlen(pNotice.Notice)+1);

	// 0.96.40 (0x004159D0): the loop starts at the players (0x12C0)
	for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
	{
		if( gObj[n].Connected == 3 && (gObj[n].Type == OBJTYPE_CHARACTER) )
		{
			DataSend(n, (LPBYTE)&pNotice, pNotice.h.size);
		}
	}
}

//----------------------------------------------------------------------------
// 유저가 보낸 채팅데이터를 다른 사람들 에게 보낸다.
//----------------------------------------------------------------------------
void ChatTargetSend(LPOBJECTSTRUCT lpObj, char *szChat, int senduser)
{
	int len = strlen(szChat);

	if( len < 1 || len > MAX_CHAT-1 ) return;
	PMSG_CHATDATA_NUMBER	pMsg;
	pMsg.h.c = PMHC_BYTE;
	pMsg.h.headcode = 0x01;
	pMsg.h.size = sizeof(pMsg)-MAX_CHAT+len+1;
	strcpy(pMsg.chatmsg, szChat);
	pMsg.NumberH = HIBYTE(lpObj->m_Index);
	pMsg.NumberL = LOBYTE(lpObj->m_Index);
	pMsg.chatmsg[len+1] = '\0';
	DataSend(senduser, (LPBYTE)&pMsg, pMsg.h.size);
}


void PChatProc(LPPMSG_CHATDATA lpChat, short aIndex)
{	
	int n;
	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];
	int	number;
	int slen = strlen(lpChat->chatmsg);
	char szId[MAX_IDSTRING+1];

	// SECURITY FIX (2026-12-02): the text came without a terminator and h.size was relayed as sent.
	// Terminate it inside the struct and never relay more than the struct.
	if( lpChat->h.size > sizeof(PMSG_CHATDATA) ) lpChat->h.size = sizeof(PMSG_CHATDATA);
	lpChat->chatmsg[MAX_CHAT-1] = 0;
	slen = strlen(lpChat->chatmsg);

	if( slen < 1 ) return;
	//if( PacketCheckTime(lpObj) == FALSE ) return;

	szId[MAX_IDSTRING] = '\0';
	memcpy(szId, gObj[aIndex].Name, MAX_IDSTRING);
	memcpy(lpChat->chatid, szId, MAX_IDSTRING);

	// 0.96.40 (0x00415C1A): with WriteChatLog from the cfg, each message also goes to the chat
	// record (CHAT_LOG_DATA, via gSendHackLog). btType: 0 normal, 1 party, 2 guild, 4 guild notice.
	int				szTargetNameCount = 0;
	CHAT_LOG_DATA	pChatMsg;
	if( gWriteChatLog )
	{
		pChatMsg.h.c = PMHC_BYTE;
		pChatMsg.h.headcode = 0x02;
		memcpy(pChatMsg.AccountID, gObj[aIndex].AccountID, MAX_IDSTRING);
		memcpy(pChatMsg.Name, gObj[aIndex].Name, MAX_IDSTRING);
		pChatMsg.AccountID[MAX_IDSTRING] = NULL;
		pChatMsg.Name[MAX_IDSTRING] = NULL;
		pChatMsg.wServer = gGameServerCode;
		pChatMsg.btType = 0xFF;
	}
	switch( lpChat->chatmsg[0] )
	{
	case '!' :	// 공지
		if( slen > 2 )
		{
			// 공지가 가능한 캐릭터 라면..
			if( (lpObj->AuthorityCode&AUTHORITY_CODE_NOTICE) == AUTHORITY_CODE_NOTICE )
			{
				DataSend(aIndex, (LPBYTE)lpChat, lpChat->h.size);
				AllSendServerMsg(lpChat->chatmsg+1);
				LogAddTD(lMsg.Get(471), gObj[aIndex].AccountID, gObj[aIndex].Name, lpChat->chatmsg+1);
				if( gWriteChatLog )
				{	// 0x00415D0B: copies the text and exits without sending
					memcpy(pChatMsg.szChatMsg, lpChat->chatmsg+1, MAX_CHAT-1);
				}
				return;
			}
		}
		break;
	case '/' :	// 명령어
		if( slen > 2 )
		{
			//if( (lpObj->Authority&AUTHORITY_USER) != AUTHORITY_USER )	// 유저가 아니면 일단 운영 명령어를 시도한다.
			{
				cManager.ManagementProc(lpObj, lpChat->chatmsg, aIndex);
				return;
			}
		}
		break;
	}
	
	// 채팅 금지라면..
	if( (lpObj->Penalty&PENALTY_CHATBAN) == PENALTY_CHATBAN ) return;

	if( lpChat->chatmsg[0] == '~' )	// 파티 대화
	{
		if( lpObj->PartyNumber >= 0 )
		{
			int partycount = gParty.GetPartyCount(lpObj->PartyNumber);
			if( partycount >= 0 )
			{
				if( gWriteChatLog )
				{
					memcpy(pChatMsg.szChatMsg, lpChat->chatmsg+1, MAX_CHAT-1);
					pChatMsg.szChatMsg[MAX_CHAT] = NULL;
					pChatMsg.btType = 1;
				}
				for( n=0; n<MAX_PARTYUSER; n++)
				{
					number = gParty.m_PartyS[lpObj->PartyNumber].Number[n];
					if( number >= 0 )
					{
						DataSend(number, (LPBYTE)lpChat, lpChat->h.size);
						if( gWriteChatLog )
						{
							strcpy(pChatMsg.szTargetName[szTargetNameCount], gObj[number].Name);
							szTargetNameCount++;
						}
					}
				}
			}
		}
	}
	else if( lpChat->chatmsg[0] == '@' )	// 길드 대화
	{
		//DataSend(aIndex, (char*)lpChat, lpChat->h.size);
		if( lpObj->GuildNumber > 0 )	// 길드 인가?
		{
			if( lpChat->chatmsg[1] == '>' )	// 길드 공지 이다.
			{
				if( lpObj->Name[0] == lpObj->lpGuild->Names[0][0] )
				{
					if( strcmp(lpObj->Name, lpObj->lpGuild->Names[0] ) == 0 )	// 길마 일때만 가능
					{
						GDGuildNoticeSave(lpObj->lpGuild->Name, lpChat->chatmsg+2);
						LogAdd(lMsg.Get(472),lpObj->lpGuild->Name, lpChat->chatmsg);
						if( gWriteChatLog )
						{
							memcpy(pChatMsg.szChatMsg, lpChat->chatmsg+2, MAX_CHAT-2);
							pChatMsg.szChatMsg[MAX_CHAT] = NULL;
							pChatMsg.btType = 4;
						}
					}
				}
			}
			else
			{
				int count = lpObj->lpGuild->Count;
				if( count >= 0 )
				{
					for( n=0; n<MAX_GUILD; n++)
					{
						if( lpObj->lpGuild->Use[n] )
						{
							number = lpObj->lpGuild->Index[n];
							if( number >= 0 )
							{
								if( lpObj->lpGuild->Names[n][0] ==  gObj[number].Name[0] )
								{
									if( strcmp(lpObj->lpGuild->Names[n], gObj[number].Name) == 0 )
									{
										DataSend(number, (LPBYTE)lpChat, lpChat->h.size);
										//LogAdd("%d %s 님에게 길드 대화 보냄 ", number, gObj[number].Name);
									}
								}
							}
						}
					}
				}
				if( gWriteChatLog )
				{
					memcpy(pChatMsg.szChatMsg, lpChat->chatmsg+1, MAX_CHAT-1);
					pChatMsg.szChatMsg[MAX_CHAT] = NULL;
					pChatMsg.btType = 2;
				}
			}
			if( gWriteChatLog )
			{
				strcpy(pChatMsg.szTargetName[0], lpObj->GuildName);
				szTargetNameCount = 1;
			}
		}
	}
	else
	{
//		LogAdd("chat:%s] %s", gObj[aIndex].Name, lpChat->chatmsg);
		DataSend(aIndex, (LPBYTE)lpChat, lpChat->h.size);
		MsgSendV2(lpObj, (LPBYTE)lpChat, lpChat->h.size);
		if( gWriteChatLog )
		{
			memcpy(pChatMsg.szChatMsg, lpChat->chatmsg, MAX_CHAT);
			pChatMsg.szChatMsg[MAX_CHAT] = NULL;
			pChatMsg.btType = 0;
		}
	}

	// 0x00416174: the size subtracts one byte (not one name) per missing name, as in the binary
	if( gWriteChatLog && pChatMsg.btType != 0xFF )
	{
		pChatMsg.btType |= (BYTE)(szTargetNameCount<<4);
		pChatMsg.h.size = (BYTE)(sizeof(pChatMsg)-(5-szTargetNameCount));
		if( gWriteChatLog )
		{
			gSendHackLog.SendData((LPBYTE)&pChatMsg, pChatMsg.h.size);
		}
	}
}


void CGChatRecv(LPPMSG_CHATDATA_NUMBER lpMsg, int aIndex)
{
	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];
	
	if( PacketCheckTime(lpObj) == FALSE ) return;

	// SECURITY FIX (2026-12-02): the packet was relayed as sent, so the client chose whose index
	// (NumberH/L) the text appeared under, and the chat ban was ignored. Force the sender's own index,
	// terminate the text and cap the size.
	if( (lpObj->Penalty&PENALTY_CHATBAN) == PENALTY_CHATBAN ) return;
	if( lpMsg->h.size > sizeof(PMSG_CHATDATA_NUMBER) ) lpMsg->h.size = sizeof(PMSG_CHATDATA_NUMBER);
	lpMsg->NumberH = HIBYTE(aIndex);
	lpMsg->NumberL = LOBYTE(aIndex);
	lpMsg->chatmsg[MAX_CHAT-1] = 0;

	DataSend(aIndex, (LPBYTE)lpMsg, lpMsg->h.size);
	MsgSendV2(lpObj, (LPBYTE)lpMsg, lpMsg->h.size);
}

// 서버 메시지를 보낸다.
void GCServerMsgSend(BYTE msg, int aIndex)
{
	PMSG_SERVERMSG	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x0C;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.MsgNumber	= msg;
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// type  0 : 하단공지
// 1 : 왼쪽 공지
void GCServerMsgStringSend(char *szMsg, int aIndex, BYTE type)
{
	PMSG_NOTICE	pNotice;
	pNotice.h.c = PMHC_BYTE;
	pNotice.h.headcode = 0x0D;
	pNotice.type = type;
	strcpy(pNotice.Notice, szMsg);
	pNotice.h.size = 4+(strlen(pNotice.Notice)+1);
	DataSend(aIndex, (LPBYTE)&pNotice, pNotice.h.size);
}

// 길드에 서버 메시지 보낸다.
void GCServerMsgStringSendGuild(LPGUILD_INFO lpNode, char *szMsg, BYTE type)
{
	if( lpNode == NULL ) return;

	for( int n=0; n<MAX_GUILD; n++)
	{
		if( (lpNode->Use[n] > 0) && (lpNode->Index[n] >= 0) )
		{
			GCServerMsgStringSend(szMsg, lpNode->Index[n], type);
		}
	}
}

// 0x0B 이벤트 상태를 알린다.
void GCEventStateSend(int aIndex, BYTE state, BYTE event)
{
	PMSG_EVENT	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x0B;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Event		= event;
	pMsg.State      = state;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 0x0B 이벤트 상태를 알린다.
void GCMapEventStateSend(int map, BYTE state, BYTE event)
{
	PMSG_EVENT	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x0B;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Event		= event;
	pMsg.State      = state;

	for( int n=0; n<MAX_OBJECT; n++)
	{
		if( gObj[n].Connected == 3 && 
			gObj[n].Type == OBJTYPE_CHARACTER && 
			map == gObj[n].MapNumber )
		{
			DataSend(n, (LPBYTE)&pMsg, pMsg.h.size);
		}
	}
}

// 귓속말 기능
void CGChatWhisperRecv(LPPMSG_CHATDATA_WHISPER lpMsg, int aIndex)
{
	char tid[MAX_IDSTRING+1];
	PMSG_CHATDATA_WHISPER pWhisper;
	int  len;
	
	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];

	if( PacketCheckTime(lpObj) == FALSE ) return;

	// 채팅 금지라면..
	if( (lpObj->Penalty&PENALTY_CHATBAN) == PENALTY_CHATBAN ) return;

	tid[MAX_IDSTRING] = '\0';
	memcpy(tid, lpMsg->id, MAX_IDSTRING);

	int index = WhisperCash.AddCash(tid);
	
	// 사용자가 없다면..
	if( index < 0 )
	{
		GCServerMsgSend(0, aIndex);
	}
	else 
	{	// 사용자가 있다면 메시지를 보낸다.
		pWhisper.h.c    = PMHC_BYTE;
		pWhisper.h.headcode = 0x02;
		pWhisper.h.size = sizeof( pWhisper );
		// SECURITY FIX (2026-12-02): strcpy wrote 11 bytes into id[10], and the text had no terminator, so
		// strlen ran past it and up to ~255 bytes of server stack went to the other player.
		memcpy(pWhisper.id, gObj[aIndex].Name, MAX_IDSTRING);
		memcpy(pWhisper.chatmsg, lpMsg->chatmsg, MAX_CHAT);
		pWhisper.chatmsg[MAX_CHAT-1] = 0;
		len = strlen(pWhisper.chatmsg);
		if( len > 0 )
		{
			pWhisper.h.size -= MAX_CHAT;
			pWhisper.h.size += len+1;
			DataSend(index, (LPBYTE)&pWhisper, pWhisper.h.size);

			// 0.96.40 (0x00416826): whisper chat record (type 5, one name). The size is a fixed 0x92,
			// one byte more than the struct, as in the binary.
			if( gWriteChatLog )
			{
				union { CHAT_LOG_DATA d; BYTE b[0x92]; } pChatMsg;
				pChatMsg.d.h.c = PMHC_BYTE;
				pChatMsg.d.h.headcode = 0x02;
				memcpy(pChatMsg.d.AccountID, gObj[aIndex].AccountID, MAX_IDSTRING);
				memcpy(pChatMsg.d.Name, gObj[aIndex].Name, MAX_IDSTRING);
				pChatMsg.d.AccountID[MAX_IDSTRING] = NULL;
				pChatMsg.d.Name[MAX_IDSTRING] = NULL;
				pChatMsg.d.wServer = gGameServerCode;
				memcpy(pChatMsg.d.szChatMsg, lpMsg->chatmsg, MAX_CHAT);
				pChatMsg.d.szChatMsg[MAX_CHAT] = NULL;
				pChatMsg.d.btType = 5;
				strcpy(pChatMsg.d.szTargetName[0], gObj[index].Name);
				pChatMsg.d.btType |= 0x10;
				pChatMsg.d.h.size = 0x92;
				gSendHackLog.SendData((LPBYTE)&pChatMsg, 0x92);
			}
		}
	}
}
