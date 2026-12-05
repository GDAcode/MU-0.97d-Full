//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLGUILD.CPP
// Split from protocol.cpp in T04: guild and guild war (T45). Functions moved unchanged.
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
#include "GameServer.h"
#include "resource.h"
#include <commctrl.h>

//----------------------------------------------------------------------------
// E X T E R N
//----------------------------------------------------------------------------
extern CwsGameServer	wsGServer;
extern wsJoinServerCli  wsJServerCli;
extern wsJoinServerCli  wsDataCli;
extern wsJoinServerCli  wsExDbCli;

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
//----------------------------------------------------------------------------
//----------------------------------------------------------------------------
//----------------------------------------------------------------------------
void CGGuildRequestRecv(LPPMSG_GUILDJOINQ lpMsg, int aIndex)	// 0x004201C0
{
	PMSG_GUILDQUESTSEND pMsg;
	int number;

	number = MAKEWORD(lpMsg->NumberL, lpMsg->NumberH);
	if( number < 0 || number > MAX_OBJECT-1 ) return; 

	if( PacketCheckTime(&gObj[aIndex]) == FALSE ) return;

	// 사용자가 있는지 검사.
	if( gObjIsConnected(&gObj[number]) == FALSE ) {
		GCResultSend(aIndex, 0x51, 0x03);
		return;
	}

	// 자신이 요청하거나 거래중 일때도 
	if( gObj[aIndex].m_IfState.use > 0 ) {
		GCResultSend(aIndex, 0x51, 0x06);
		return;
	}
		
	// 다른일을 하고 있는지 체크 
	if( gObj[number].m_IfState.use > 0 ) {
		GCResultSend(aIndex, 0x51, 0x06);
		return;
	}
	

	// 0.96.40 (0x004202BF): refuses with Level < 6 (CMP edx, 6 / JGE); the base refused Level <= 6.
	if( gObj[aIndex].Level < 6 )
	{
		GCResultSend(aIndex, 0x51, 0x07);
		return;		
	}

	
	// 현재 길드에 가입되어 있으면 리턴..
	if( gObj[aIndex].GuildNumber > 0 ) 
	{
		GCResultSend(aIndex, 0x51, 0x05);
		return;		
	}

	if( (gObj[number].m_Option&OPTION_TRADE) != OPTION_TRADE )
	{
		GCResultSend(aIndex, 0x51, 0x00);
		return;
	}

	// 상대가 길드가 있고..  마스터 일때만..
	if( gObj[number].GuildNumber > 0 ) {
		if(strcmp(gObj[number].lpGuild->Names[0], gObj[number].Name)!=0)
		{
			GCResultSend(aIndex, 0x51, 0x04);	// 요청한 사용자가 길드마스터가 아니다.
			return;
		}
		if( gObj[number].lpGuild->WarState ) // 전쟁 중 일때는 가입 할 수 없다.
		{
			GCResultSend(aIndex, 0x51, 0x06);
			return;
		}
		// 최대 인원을 넘었다.
		if( gObj[number].lpGuild->TotalCount >= (gObj[number].Level/10) )
		{
			GCResultSend(aIndex, 0x51, 0x02);
			return;
		}
	}
	else
	{
		GCResultSend(aIndex, 0x51, 0x04);	// 요청한 사용자가 길드마스터가 아니다.
		return;
	}
	
	gObj[aIndex].m_IfState.use    = 1;
	gObj[aIndex].m_IfState.type   = I_GUILD;
	gObj[aIndex].m_IfState.state  = 0;
	gObj[number].m_IfState.use    = 1;
	gObj[number].m_IfState.type   = I_GUILD;
	gObj[number].m_IfState.state  = 0;
	gObj[aIndex].TargetNumber     = number;
	gObj[number].TargetNumber     = aIndex;
	gObj[aIndex].m_InterfaceTime  = GetTickCount();
	gObj[number].m_InterfaceTime  = GetTickCount();

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x50;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.NumberH    = HIBYTE(aIndex);
	pMsg.NumberL    = LOBYTE(aIndex);
	DataSend(number, (LPBYTE)&pMsg, pMsg.h.size);
}

// 길드 가입 요청에 대한 결과..
void CGGuildRequestResultRecv(LPPMSG_GUILDQRESULT lpMsg, int aIndex)	// 0x00420670
{
	int		number;	
	BYTE	result=0x00;
	int		pnumber=-1;

	if( PacketCheckTime(&gObj[aIndex]) == FALSE ) return;

	number = MAKEWORD(lpMsg->NumberL, lpMsg->NumberH);
	if( number < 0 || number > MAX_OBJECT-1 ) return;

	// SECURITY FIX N7 (2026-12-03): the answer must match a real pending request. aIndex is the guild
	// master who received 0x50 from 'number' (CGGuildRequestRecv put both in I_GUILD, each pointing at the
	// other). Before, any guild member could send 0x51 with the index of any online player and put him in
	// the guild without asking him, skipping the member limit too.
	if( !(gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == I_GUILD && gObj[aIndex].TargetNumber == number) )
	{
		return;
	}
	if( !(gObj[number].m_IfState.use && gObj[number].m_IfState.type == I_GUILD && gObj[number].TargetNumber == aIndex) )
	{
		return;
	}
	if( lpMsg->Result != 0x00 )
	{
		if( gObj[aIndex].GuildNumber <= 0 || gObj[aIndex].lpGuild == NULL ||
			strcmp(gObj[aIndex].lpGuild->Names[0], gObj[aIndex].Name) != 0 ||	// only the master accepts
			gObj[number].GuildNumber > 0 ||
			gObj[aIndex].lpGuild->WarState ||
			gObj[aIndex].lpGuild->TotalCount >= (gObj[aIndex].Level/10) )
		{
			GCResultSend(number, 0x51, 0x00);
			gObj[aIndex].m_IfState.use = 0;
			gObj[number].m_IfState.use = 0;
			return;
		}
	}

	// OK를 눌렀다면..
	// 사용자가 있는지 검사.
	if( gObjIsConnected(&gObj[number]) == FALSE ) 
	{		
		GCResultSend(aIndex, 0x51, 0x02);	// 상대가 접속을 종료했다.
	}
	else result = 0x01;
	
	// CANCEL 을 눌렀다면
	if( lpMsg->Result == 0x00 ) 
	{		
		result = 0x00;
		GCResultSend(number, 0x51, 0x00);
	}

	if( result == 0x01 )
	{
		if( gObj[aIndex].GuildNumber > 0 )
		{
			GDGuildMemberAdd(number, gObj[aIndex].lpGuild->Name, gObj[number].Name);
		}
	}
	
	if(gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == I_GUILD )
	{
		gObj[aIndex].m_IfState.use      = 0;
	}
	
	if(gObj[number].m_IfState.use && gObj[number].m_IfState.type == I_GUILD )
	{
		gObj[number].m_IfState.use		= 0;
	}
}


//----------------------------------------------------------------------------
// [0x52] 길드원 리스트를 보여달라고 요청했다.
void CGGuildListAll(int pnumber)	// 0x004208B0
{
	PMSG_GUILDLISTCOUNT		pCount;
	PMSG_GUILDLIST			pList;
	
	char sendbuf[512];
	int  lOfs=0;
	int  number;
	int  n;
	BOOL guildmaster=FALSE;
	
	pCount.h.c			= PMHC_WORD;
	pCount.h.headcode	= 0x52;
	pCount.Result       = 0x00;
	pCount.Count		= 0;
	
	lOfs += sizeof(pCount);

	pCount.h.sizeH = HIBYTE(lOfs);
	pCount.h.sizeL = LOBYTE(lOfs);
	if( gObj[pnumber].GuildNumber < 1 ) 
	{
		DataSend(pnumber, (LPBYTE)&pCount, lOfs);
		return;
	}

	pCount.Count		= gObj[pnumber].lpGuild->Count;
	pCount.TotalScore   = gObj[pnumber].lpGuild->TotalScore;
	pCount.Score        = gObj[pnumber].lpGuild->PlayScore;
	
	pCount.Result = 0x01;

	//if( strcmp(gObj[pnumber].Name, gObj[pnumber].lpGuild->Names[0]) == 0)
	{
		guildmaster = TRUE;
	}
	if( pCount.Count == 0 ) return;
	//if( guildmaster == TRUE )
	{
		pCount.Count = 0;
		for( n=0; n<MAX_GUILD; n++)
		{			
			number = gObj[pnumber].lpGuild->Use[n];
			if( number > 0 )
			{			
				memset(&pList, 0, sizeof(pList));
				memcpy(pList.Name,  gObj[pnumber].lpGuild->Names[n], MAX_IDSTRING);
				pList.Number    = gObj[pnumber].lpGuild->pServer[n];
				pList.ConnectAServer = gObj[pnumber].lpGuild->pServer[n]&0x7F;
				if( gObj[pnumber].lpGuild->pServer[n] >= 0 )
				{
					pList.ConnectAServer |= 0x80;
				}
				memcpy(sendbuf+lOfs, (char*)&pList, sizeof(PMSG_GUILDLIST));
				lOfs += sizeof(PMSG_GUILDLIST);
				pCount.Count++;
			}
		}
	}
	/*else
	{
		if( pCount.Count == 0 ) return;

		pCount.Count = 0;
		for( n=0; n<MAX_GUILD; n++)
		{			
			if( (n == 0) || (gObj[pnumber].lpGuild->Use[n]) )
			{
				// 길마와 접속해 있는 사용자만.
				number = gObj[pnumber].lpGuild->Index[n];
				//if( number > 0 || n == 0)
				{
					memset(&pList, 0, sizeof(pList));
					memcpy(pList.Name,  gObj[pnumber].lpGuild->Names[n], MAX_IDSTRING);
					pList.Number    = gObj[pnumber].lpGuild->pServer[n];
					pList.ConnectAServer = gObj[pnumber].lpGuild->pServer[n]&0x7F;
					if( gObj[pnumber].lpGuild->pServer[n] >= 0 )
					{
						pList.ConnectAServer |= 0x80;
					}
					memcpy(sendbuf+lOfs, (char*)&pList, sizeof(PMSG_GUILDLIST));
					lOfs += sizeof(PMSG_GUILDLIST);
					pCount.Count++;
				}
			}
		}
*/
		/*
		pCount.Count = 0;
		for( n=0; n<MAX_GUILD; n++)
		{			
			if( (n == 0) || (gObj[pnumber].lpGuild->Use[n]) )	// 길마와 접속해 있는 사용자만.
			{
				number = gObj[pnumber].lpGuild->Index[n];
				if( number > 0 || n == 0)
				{
					memset(&pList, 0, sizeof(pList));
					memcpy(pList.Name,  gObj[pnumber].lpGuild->Names[n], MAX_IDSTRING);
					pList.Number    = n;
					memcpy(sendbuf+lOfs, (char*)&pList, sizeof(PMSG_GUILDLIST));
					lOfs += sizeof(PMSG_GUILDLIST);
					pCount.Count++;
				}
			}
		}
		*/
	//}

	pCount.h.sizeH = HIBYTE(lOfs);
	pCount.h.sizeL = LOBYTE(lOfs);
	memcpy(sendbuf, (char*)&pCount, sizeof(pCount));
	
	DataSend(pnumber, (LPBYTE)sendbuf, lOfs);
}

//----------------------------------------------------------------------------
// [0x53] 길드원중 탈퇴 요청
void CGGuildDelUser(LPPMSG_GUILDDELUSER lpMsg, int aIndex)	// 0x00420BF0
{
	char joomin[14];
	char memberid[MAX_IDSTRING+1];
	char guildname[MAX_IDSTRING+1];

	if( PacketCheckTime(&gObj[aIndex]) == FALSE ) return;

	PMSG_GUILDDELUSER_RESULT	pMsg;

	// 길드에 속해있지 않다면.
	if( gObj[aIndex].GuildNumber < 1 ) return;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x53;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Result		= 0x03;

	if ( gGuildDestroy == 0 )
	{
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}
	memset(memberid, 0, MAX_IDSTRING+1);
	memset(guildname, 0, MAX_IDSTRING+1);

	// SECURITY FIX (2026-12-02): lpGuild can still be NULL right after a guild change.
	if( gObj[aIndex].lpGuild == NULL ) return;

	memcpy(memberid, lpMsg->Name, MAX_IDSTRING);
	strcpy(guildname, gObj[aIndex].lpGuild->Name);

	// SECURITY FIX (2026-12-02): the name to remove comes from the packet. A member could remove any other
	// name (only the master may kick) and the name went to the ExDB query. The master may only remove names
	// that are in his own guild; any other member may only leave himself.
	if( strcmp(gObj[aIndex].lpGuild->Names[0], gObj[aIndex].Name) == 0 )
	{
		BOOL bIsMember = FALSE;

		for( int n = 0; n < MAX_GUILD; n++ )
		{
			if( gObj[aIndex].lpGuild->Use[n] && strcmp(gObj[aIndex].lpGuild->Names[n], memberid) == 0 )
			{
				bIsMember = TRUE;
				break;
			}
		}
		if( bIsMember == FALSE )
		{
			pMsg.Result = 0x00;
			DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
			return;
		}
	}
	else
	{
		memset(memberid, 0, MAX_IDSTRING+1);
		memcpy(memberid, gObj[aIndex].Name, MAX_IDSTRING);
	}

	// 길드 마스터 인가??
	if( strcmp(gObj[aIndex].lpGuild->Names[0], gObj[aIndex].Name) == 0 )
	{	
		memset(joomin, 0, 14);
		// 0.96.40 (0x00420D02): copies 10 bytes of the identification number; the base copied 7.
		memcpy(joomin, lpMsg->JoominNumber, 10);
		
		//if( strcmp( joomin, gObj[aIndex].LastJoominNumber) == 0 )
		if( gObjJoominCheck(aIndex, joomin) == TRUE )
		{
			if( strcmp(memberid, gObj[aIndex].Name) == 0 ) // 길마 삭제..  길드 폭파인가?
			{
				GDGuildDestroySend(aIndex, gObj[aIndex].lpGuild->Name, gObj[aIndex].Name);
			}
			else // 아니면 제외인가?	
			{
				GDGuildMemberDel(aIndex, guildname, memberid);
			}
		}
		else
		{
			pMsg.Result = 0x00;
			DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
			return;
		}
	}
	else 
	{
		memset(joomin, 0, 14);
		// 0.96.40 (0x00420DC3): copies 10 bytes of the identification number; the base copied 7.
		memcpy(joomin, lpMsg->JoominNumber, 10);
		//if( strcmp( joomin, gObj[aIndex].LastJoominNumber) == 0 )
		if( gObjJoominCheck(aIndex, joomin) == TRUE )
		{
			// 길드원이 길드 탙퇴를 원한다.
			GDGuildMemberDel(aIndex, guildname, memberid);
		}
		else GCServerMsgStringSend(lMsg.Get(1132), aIndex, 1);
	}
}


// [0x53] 길드에서 유저를 제외 시킨다고.. 메시지를 보낸다.
void GCGuildDelUserResult(int aIndex, BYTE Result)	// 0x00420EC0
{
	PMSG_GUILDDELUSER_RESULT	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x53;
	pMsg.h.size		= sizeof(pMsg);
	pMsg.Result		= Result;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}


// SC [0x54] 길드 마스터가 되겠냐고 물어본다.
void GCGuildMasterQuestionSend(int aIndex)	// 0x00420F10
{
	PMSG_GUILDMASTERQUESTION	pMsg;
	
	if( gObj[aIndex].m_IfState.use > 0 ) return;
	
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x54;
	pMsg.h.size		= sizeof( pMsg );

	gObj[aIndex].m_IfState.use    = 1;
	gObj[aIndex].m_IfState.type   = I_GUILDCREATE;
	gObj[aIndex].m_IfState.state  = 0;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// CS [0x54] 길드 마스터가 되겠냐는 요청에 대한 대답
void CGGuildMasterAnswerRecv(LPPMSG_GUILDMASTERANSWER lpMsg, int aIndex)	// 0x00421010
{
	if( lpMsg->Result == 0x01 )	// 길드마스터가 되겠다!
	{
		if( gObjGuildMasterCapacityTest(&gObj[aIndex]) == FALSE )	// 체크해보니 넌 길마될 자격이 없다.
		{
			if( gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == I_GUILDCREATE )
			{
				gObj[aIndex].m_IfState.use = 0;
			}
			return;
		}
		GCGuildMasterManagerRun(aIndex);
	}
	else
	{
		if( gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == I_GUILDCREATE )
			gObj[aIndex].m_IfState.use    = 0;
	}
}

//----------------------------------------------------------------------------
// SC [0x55] 길드 마스터가 될 수 있으니 길드 메니져를 실행하라
void GCGuildMasterManagerRun(int aIndex)	// 0x00421160
{
	PMSG_GUILDMASTERMANAGER_RUN	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x55;
	pMsg.h.size		= sizeof( pMsg );

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// CS [0x55] 길드 메니져 완료 (저장)
void CGGuildMasterInfoSave(int aIndex, LPPMSG_GUILDINFOSAVE lpMsg)	// 0x004211B0
{
	char GuildName[MAX_GUILDNAMESTRING+1];
	int len;

	// SECURITY FIX (2026-12-02): 0x55 created the guild without asking for anything: no guild master NPC dialog,
	// no level, already in a guild, guild creation disabled, or not even in game. The NPC (NpcTalk.cpp) opens
	// the I_GUILDCREATE interface only after those tests, so 0x55 now requires that interface and repeats them.
	if( gObjIsConnectedGP(aIndex) == FALSE ) return;

	if( !(gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == I_GUILDCREATE) ||
		gObj[aIndex].GuildNumber > 0 || gGuildCreate == FALSE ||
		gObjGuildMasterCapacityTest(&gObj[aIndex]) != 1 )
	{
		if( gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == I_GUILDCREATE )
		{
			gObj[aIndex].m_IfState.use = 0;
		}
		return;
	}

	GuildName[MAX_GUILDNAMESTRING] = '\0';
	memcpy(GuildName, lpMsg->GuildName, MAX_GUILDNAMESTRING);
	
	len = strlen(GuildName);

	if( len <= 2 || len > 8 )
	{
		PMSG_GUILDCREATED_RESULT	pMsg;
		pMsg.h.c		= PMHC_BYTE;
		pMsg.h.headcode	= 0x56;
		pMsg.h.size		= sizeof( pMsg );
		pMsg.Result		= 0x02;

		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

		if( gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == I_GUILDCREATE )
		{
			gObj[aIndex].m_IfState.use    = 0;
		}
		return;
	}
	// 길드 생성
	GDGuildCreateSend(aIndex, GuildName, gObj[aIndex].Name, lpMsg->Mark);
	
	if( gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == I_GUILDCREATE )
		gObj[aIndex].m_IfState.use    = 0;
}

// CS [0x57] 길드 메니져 취소 ( 길드 생성 취소 )
void CGGuildMasterCreateCancel(int aIndex)	// 0x00421360
{
	if( gObj[aIndex].GuildNumber > 0 ) return;
	if( gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == I_GUILDCREATE )
		gObj[aIndex].m_IfState.use    = 0;
}


// SC [0x5C] 길드에 가입한 순간 뷰포트에 보여지기 위해
void GCGuildViewportNowPaint(int aIndex, char *guildname, BYTE *Mark)
{
	PMSG_GUILDVIEWPORT_NOW	pMsg;
	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];

	pMsg.h.c			= PMHC_BYTE;
	pMsg.h.headcode		= 0x5C;
	pMsg.h.size			= sizeof( pMsg );
	pMsg.NumberH		= HIBYTE( aIndex );
	pMsg.NumberL		= LOBYTE( aIndex );
	memcpy(pMsg.GuildName, guildname, MAX_GUILDNAMESTRING);
	memcpy(pMsg.Mark, Mark, 32);

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	MsgSendV2(lpObj, (LPBYTE)&pMsg, pMsg.h.size);
}

// SC [0x5D] 길드에 가입 해제한 순간 뷰포트에 보여지기 위해
void GCGuildViewportDelNow(int aIndex)
{
	PMSG_GUILDDEL_VIEWPORT_NOW	pMsg;
	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];

	pMsg.h.c			= PMHC_BYTE;
	pMsg.h.headcode		= 0x5D;
	pMsg.h.size			= sizeof( pMsg );
	pMsg.NumberH		= HIBYTE( aIndex );
	pMsg.NumberL		= LOBYTE( aIndex );

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	MsgSendV2(lpObj, (LPBYTE)&pMsg, pMsg.h.size);
}

void GCManagerGuildWarEnd(char *GuildName)	// 0x00421570
{
	// 첫번째 길드가 있는지 체크
	LPGUILD_INFO lpNode = Guild.SearchGuild(GuildName);
	
	if( lpNode == NULL ) return;
	
	int n=0;
	int warmaster=-1;
	
	// 상대 길드의 마스터가 존재하는가?
	while( 1 )
	{
		if( gObj[n].Type == OBJTYPE_CHARACTER )
		{
			if( gObj[n].Connected > 2 )
			{
				if( gObj[n].Name[0] == lpNode->Names[0][0] )
				{
					if( strcmp(gObj[n].Name, lpNode->Names[0] ) == 0 ) // 길마일떈..
					{
						warmaster = n;
						break;
					}
				}
			}
		}
		if( n < MAX_OBJECT-1 ) n++;
		else break;
	}
	if( warmaster >= 1 )	// 상대 길드마스터가 존재한다면.. 전쟁 끝났다고 알림
	{
		BYTE r1, r2;
		r1 = 0x00;
		r2 = 0x00;
		if( lpNode != NULL && lpNode->lpTargetGuildNode != NULL )
		{
			// 0.96.40 (0x00421662): a 0 to 0 score gives 6 and 6; otherwise, always 0 and 1. The base compared the scores.
			if( lpNode->PlayScore == 0 && lpNode->lpTargetGuildNode->PlayScore == 0 )
			{
				r1 = 0x06;
				r2 = 0x06;
			}
			else
			{
				r1 = 0x00;
				r2 = 0x01;
			}
		}
		
		if( lpNode->WarType == BTT_SOCCER )
		{
			gBattleGroundEnable(lpNode->BattleGroundIndex, 0);			
			gObjGuildWarEndSend(lpNode, lpNode->lpTargetGuildNode, r1, r2);
			gObjGuildWarEnd(lpNode, lpNode->lpTargetGuildNode);
			cManager.BattleInfoSend(GetBattleTeamName(0, 0), 255, GetBattleTeamName(0, 1), 255);
		}
		else
		{
			gObjGuildWarEndSend(lpNode, lpNode->lpTargetGuildNode, r1, r2);	
			gObjGuildWarEnd(lpNode, lpNode->lpTargetGuildNode);
		}
	}
}


// 운영자가 강제로 길드 전생을 시킨다.
void GCManagerGuildWarSet(char *GuildName1, char *GuildName2, int type)	// 0x004217E0
{
	// 첫번째 길드가 있는지 체크
	LPGUILD_INFO lpNode = Guild.SearchGuild(GuildName1);
	
	if( lpNode == NULL ) return;
	
	int n=0;
	int warmaster=-1;
	
	// 상대 길드의 마스터가 존재하는가?
	while( 1 )
	{
		if( gObj[n].Type == OBJTYPE_CHARACTER )
		{
			if( gObj[n].Connected > 2 )
			{
				if( gObj[n].Name[0] == lpNode->Names[0][0] )
				{
					if( strcmp(gObj[n].Name, lpNode->Names[0] ) == 0 ) // 길마일떈..
					{
						warmaster = n;
						break;
					}
				}
			}
		}
		if( n < MAX_OBJECT-1 ) n++;
		else break;
	}
	if( warmaster >= 1 )	// 상대 길드마스터가 존재한다면.. 전쟁선포
	{
		GCGuildWarRequestResult(GuildName2, warmaster, type);
	}
}

// SECURITY FIX N6 (2026-12-03): which guild challenged the master in each slot (set when 0x61 is sent
// to him). Only that master may answer 0x61; before, the declaring master (or any member of either
// guild) could answer for the other side and start the war (and the BattleSoccer teleport) by himself.
static LPGUILD_INFO s_PendingWarFrom[MAX_OBJECT];

// SC [0x60] 전쟁을 요청한 결과 
void GCGuildWarRequestResult(char *GuildName, int aIndex, int type)	// 0x00421910
{
	PMSG_GUILDWARREQUEST_RESULT	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x60;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Result     = 0x03;
	
	if( gObj[aIndex].GuildNumber < 1 )
	{
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}
	LPGUILD_INFO lpMyGuild = gObj[aIndex].lpGuild;
	
	if( lpMyGuild == NULL ) 
	{
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if( lpMyGuild->WarState == 1 || lpMyGuild->WarDeclareState == 1 ) 
	{
		pMsg.Result     = 0x04;
		LogAdd(lMsg.Get(490),lpMyGuild->WarState, lpMyGuild->WarDeclareState, lpMyGuild->Name);
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}
	// 0.96.40 (0x00421A1A): master who requests with m_PK_Level >= 6 (murderer) is refused with 4.
	if( gObj[aIndex].m_PK_Level >= 6 )
	{
		pMsg.Result     = 0x04;
		LogAdd("Error on declaring war : GuildMaster Is Murderer 0x04 %s %s", lpMyGuild->Names[0], gObj[aIndex].Name);
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}
	// 길드 마스터가 아니면 전쟁을 선포할 수 없다.
	if( strcmp(lpMyGuild->Names[0], gObj[aIndex].Name) != 0 )
	{
		pMsg.Result     = 0x05;
		LogAdd(lMsg.Get(491),lpMyGuild->Names[0], gObj[aIndex].Name);
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}
	// 자신의 길드에는 전쟁을 선포할수 없다.
	if( strcmp(lpMyGuild->Name, GuildName) == 0 )
	{
		return;
	}
	
	char _guildname[MAX_GUILDNAMESTRING+1];

	memset( _guildname, 0, MAX_GUILDNAMESTRING+1);
	memcpy( _guildname, GuildName, MAX_GUILDNAMESTRING);

	// 상대 길드가 있는지 체크
	LPGUILD_INFO lpNode = Guild.SearchGuild(_guildname);
	if( lpNode != NULL )
	{
		if( lpNode->WarState == 1 || lpNode->WarDeclareState == 1)	// 상대가 전쟁중 이라면..
		{
			pMsg.Result     = 0x04;
			LogAdd(lMsg.Get(490),lpNode->WarState, lpNode->WarDeclareState, lpNode->Name);
			DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
			return;
		}
		
		int n=0;
		int warmaster=-1;

		// 상대 길드의 마스터가 존재하는가?
		while( 1 )
		{
			if( gObj[n].Type == OBJTYPE_CHARACTER )
			{
				if( gObj[n].Connected > 2 )
				{
					if( gObj[n].Name[0] == lpNode->Names[0][0] )
					{
						if( strcmp(gObj[n].Name, lpNode->Names[0] ) == 0 ) // 길마일떈..
						{
							// 0.96.40 (0x00421C4C): target master with m_PK_Level >= 6 (murderer): refuses with 4.
							// The log uses the master and the requester's name, as in the binary (0x00421C77).
							if( gObj[n].m_PK_Level >= 6 )
							{
								pMsg.Result     = 0x04;
								LogAdd("Error on declaring war : Target GuildMaster Is Murderer 0x04 %s %s", lpMyGuild->Names[0], gObj[aIndex].Name);
								DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
								return;
							}
							warmaster = n;
							break;
						}
					}
				}
			}
			if( n < MAX_OBJECT-1 ) n++;
			else break;
		}
		if( warmaster >= 1 )	// 상대 길드마스터가 존재한다면.. 전쟁선포
		{
			// 요청 옵션 체크
			if( (gObj[warmaster].m_Option&OPTION_TRADE) != OPTION_TRADE )
			{
				pMsg.Result = 0x04;
				DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
				return;
			}
			pMsg.Result = 0x01;
			DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
			GCGuildWarRequestSend(lpMyGuild->Name, warmaster, type);
			s_PendingWarFrom[warmaster] = lpMyGuild;	// SECURITY FIX N6 (2026-12-03)
			lpMyGuild->WarDeclareState  = 1;
			lpNode->WarDeclareState     = 1;
			lpMyGuild->WarType			= type;
			lpNode->WarType             = type;
			
			// 0.96.40 (0x00421DA3): LogAddTD; a base usava LogAdd.
			LogAddTD(lMsg.Get(492), gObj[aIndex].AccountID, gObj[aIndex].Name, lpMyGuild->Name,lpNode->Name);
			strcpy(lpMyGuild->TargetGuildName, lpNode->Name);
			strcpy(lpNode->TargetGuildName, lpMyGuild->Name);
			lpMyGuild->lpTargetGuildNode = lpNode;
			lpNode->lpTargetGuildNode = lpMyGuild;
	
		}
		else
		{	// 상대 길마가 존재하지 않는다.
			pMsg.Result = 0x02;
			DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		}
	}
	else
	{
		pMsg.Result = 0x00; // 길드가 존재하지 않는다.
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	}
}

// 0x61 다른 길드가 전쟁을 선포했다.
void GCGuildWarRequestSend(char *GuildName, int aIndex, int type)	// 0x00421F90
{
	PMSG_GUILDWARSEND pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x61;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Type		= type;
	memcpy(pMsg.GuildName, GuildName, MAX_GUILDNAMESTRING);

	DataSend( aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	// 0.96.40 (0x00421FF0): LogAddTD; a base usava LogAdd.
	LogAddTD(lMsg.Get(493), GuildName);
}

// 0x61 전쟁 선포 요청에 대한 결과
// 0.96.40 (0x004220EC, 0x004221E7): the 0x60 reply is 4 bytes (PHeadSetB with 4).
static_assert(sizeof(PMSG_GUILDWARREQUEST_RESULT) == 4, "PMSG_GUILDWARREQUEST_RESULT");
void GCGuildWarRequestSendRecv(LPPMSG_GUILDWARSEND_RESULT lpMsg, int aIndex)	// 0x00422020
{
	PMSG_GUILDWAR_DECLARE pMsg;
	int count=0;
	int g_call = 0;
			
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x62;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Type		= 0;

	//if( gObj[aIndex].GuildNumber < 1 ) return;
	LPGUILD_INFO lpMyNode = gObj[aIndex].lpGuild;

	if( lpMyNode == NULL ) 
	{
		PMSG_GUILDWARREQUEST_RESULT	pResult;
				
		pResult.h.c			= PMHC_BYTE;
		pResult.h.headcode	= 0x60;
		pResult.h.size		= sizeof( pMsg );
		pResult.Result		= 0x00;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	// SECURITY FIX N6 (2026-12-03): only the master of the challenged guild answers, and only the
	// challenge he really received.
	if( aIndex < 0 || aIndex > MAX_OBJECT-1 ) return;
	if( strcmp(lpMyNode->Names[0], gObj[aIndex].Name) != 0 ||
		lpMyNode->lpTargetGuildNode == NULL ||
		s_PendingWarFrom[aIndex] != lpMyNode->lpTargetGuildNode )
	{
		return;
	}
	s_PendingWarFrom[aIndex] = NULL;

	pMsg.Type = lpMyNode->WarType;
	if( lpMsg->Result == 0x00 )
	{
		if( lpMyNode->lpTargetGuildNode != NULL )
		{
			if( lpMyNode->lpTargetGuildNode->WarDeclareState == 1 )
			{
				lpMyNode->lpTargetGuildNode->WarDeclareState = 0;
				lpMyNode->WarDeclareState = 0;

				PMSG_GUILDWARREQUEST_RESULT	pResult;
				
				pResult.h.c			= PMHC_BYTE;
				pResult.h.headcode	= 0x60;
				// 0.96.40 (0x004220EC): PHeadSetB(&pRes, 0x60, 4); a base mandava sizeof(pMsg) = 13.
				pResult.h.size		= sizeof( pResult );
				pResult.Result		= 0x06;
				if( lpMyNode->lpTargetGuildNode->Index[0] >= 0 )
				{
					DataSend(lpMyNode->lpTargetGuildNode->Index[0], (LPBYTE)&pResult, pResult.h.size);
				}
			}
		}
		return;
	}

	if( lpMyNode->WarDeclareState == 1 )	// 나의 전쟁 선포 상태를 체크해서 전쟁선포했다면..
	{   // 상대가 누군가?
		if( lpMyNode->lpTargetGuildNode != NULL )
		{
			if( lpMyNode->lpTargetGuildNode->WarDeclareState == 1 )
			{	
				PMSG_TELEPORT pTeleportMsg;
				if( lpMyNode->WarType == BTT_SOCCER )
				{
					PMSG_GUILDWARREQUEST_RESULT	pResult;
					
					lpMyNode->BattleGroundIndex = gCheckBlankBattleGround();
					//lpMyNode->BattleGroundIndex = 0;//gCheckBlankBattleGround();
					switch( lpMyNode->BattleGroundIndex )
					{
					// 0.96.40 (0x004221AB): CMP byte, 0xFF. BattleGroundIndex is BYTE, and the base's case -1 never matched.
					case 0xFF :	// 경기장이 꽊찼다.
						// 0.96.40 (0x004221B6): clears WarDeclareState and WarState of both guilds.
						lpMyNode->WarDeclareState					= 0;
						lpMyNode->WarState							= 0;
						lpMyNode->lpTargetGuildNode->WarDeclareState= 0;
						lpMyNode->lpTargetGuildNode->WarState		= 0;
						pResult.h.c			= PMHC_BYTE;
						pResult.h.headcode	= 0x60;
						// 0.96.40 (0x004221E7): PHeadSetB(&pRes, 0x60, 4); a base mandava sizeof(pMsg) = 13.
						pResult.h.size		= sizeof( pResult );
						// 0.96.40 (0x004221F7): resultado 4; a base mandava 0.
						pResult.Result		= 0x04;
						DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
						return;
						//case 0 :	pTeleportMsg.MoveNumber = 51;	
						//			gBSGround[0]->Enable(TRUE);
						//	break;
					default:	pTeleportMsg.MoveNumber = 51;	
						lpMyNode->lpTargetGuildNode->BattleGroundIndex = lpMyNode->BattleGroundIndex;
						
						// 축구공 이동
						if( gBSGround[0]->m_BallIndex >= 0 )
							gObjMonsterRegen(&gObj[gBSGround[0]->m_BallIndex]);

						BattleSoccerGoalEnd(0);
						
						lpMyNode->PlayScore = 0;
						lpMyNode->lpTargetGuildNode->PlayScore = 0;

						gBattleGroundEnable(lpMyNode->BattleGroundIndex, TRUE);
						gSetBattleTeamMaster(lpMyNode->BattleGroundIndex, 0, lpMyNode->Name, lpMyNode);
						gSetBattleTeamMaster(lpMyNode->BattleGroundIndex, 1, lpMyNode->lpTargetGuildNode->Name, lpMyNode->lpTargetGuildNode);
						break;
					}
				}
				
				lpMyNode->WarDeclareState					= 2;
				lpMyNode->WarState							= 1;
				lpMyNode->lpTargetGuildNode->WarDeclareState= 2;
				lpMyNode->lpTargetGuildNode->WarState		= 1;
				lpMyNode->PlayScore							= 0;
				lpMyNode->lpTargetGuildNode->PlayScore		= 0;
								
				lpMyNode->BattleTeamCode					= 0;
				lpMyNode->lpTargetGuildNode->BattleTeamCode = 1;
						
				memset( pMsg.GuildName, 0, MAX_GUILDNAMESTRING);
				memcpy( pMsg.GuildName, lpMyNode->lpTargetGuildNode->Name, MAX_GUILDNAMESTRING);

				pMsg.TeamCode	= lpMyNode->BattleTeamCode;
				count = 0;
				// 0.96.40 (0x00422539): x is declared outside the loop and advances for each teleported member.
				int x=60;
				for( int n=0; n<MAX_GUILD; n++)
				{
					if( lpMyNode->Use[n] )
					{
						if( lpMyNode->Index[n] >= 0 )
						{
							g_call = 0;

							// 길드원의 경우엔 파티원만 호출한다.
							if( n > 0 )
							{
								// 0.96.40 (0x004223ED): the party check only applies in BattleSoccer;
								// in a regular war all connected members are called.
								if( lpMyNode->WarType == BTT_SOCCER )
								{
									if( gObj[lpMyNode->Index[0]].PartyNumber >= 0 )
									{
										if( gObj[lpMyNode->Index[0]].PartyNumber == gObj[lpMyNode->Index[n]].PartyNumber )
										{
											g_call = 1;
										}
									}
								}
								else
								{
									g_call = 1;
								}
							}
							else if( n == 0 )
							{
								g_call = 1;
							}
							if( g_call )
							{
								DataSend( lpMyNode->Index[n], (LPBYTE)&pMsg, pMsg.h.size);
								// 0.96.40 (0x004224A3): LogAddTD; a base usava LogAdd.
								LogAddTD(lMsg.Get(494),lpMyNode->Name);
								GCGuildWarScore(lpMyNode->Index[n]);

								if( lpMyNode->WarType == BTT_SOCCER )
								{
									pTeleportMsg.MoveNumber = 51;
									// 0.96.40 (0x004224EE): sets IsInBattleGround before looking at PK.
									gObj[lpMyNode->Index[n]].IsInBattleGround = 1;
									// 0.96.40 (0x0042250D): a murderer (m_PK_Level >= 6) does not go to the field.
									if( gObj[lpMyNode->Index[n]].m_PK_Level < 6 )
									{
										gObjTeleport(lpMyNode->Index[n], 6, x++, 153);
										count++;
									}
								}
							}							
						}
					}
				}
				memset( pMsg.GuildName, 0, MAX_GUILDNAMESTRING);
				memcpy( pMsg.GuildName, lpMyNode->Name, MAX_GUILDNAMESTRING);


				pMsg.TeamCode	= lpMyNode->lpTargetGuildNode->BattleTeamCode;
				count = 0;
				// 0.96.40: x is declared outside the loop and advances for each teleported member, as in the first loop.
				x=59;
				for(int n=0; n<MAX_GUILD; n++)
				{
					if( lpMyNode->lpTargetGuildNode->Use[n] )
					{
						if( lpMyNode->lpTargetGuildNode->Index[n] >= 0 )
						{
							g_call = 0;

							// 길드원의 경우엔 파티원만 호출한다.
							if( n > 0 )
							{
								// 0.96.40 (0x00422603): the party check only applies in BattleSoccer;
								// in a regular war all connected members are called.
								if( lpMyNode->WarType == BTT_SOCCER )
								{
									// 0.96.40 (0x00422608): the party test is on the target guild's master.
									if( gObj[lpMyNode->lpTargetGuildNode->Index[0]].PartyNumber >= 0 )
									{
										if( gObj[lpMyNode->lpTargetGuildNode->Index[0]].PartyNumber == gObj[lpMyNode->lpTargetGuildNode->Index[n]].PartyNumber )
										{
											g_call = 1;
										}
									}
								}
								else
								{
									g_call = 1;
								}
							}
							else if( n == 0 )
							{
								g_call = 1;
							}
							if( g_call )
							{
								DataSend( lpMyNode->lpTargetGuildNode->Index[n], (LPBYTE)&pMsg, pMsg.h.size);
								// 0.96.40 (0x004226D7): LogAddTD; a base usava LogAdd.
								LogAddTD(lMsg.Get(494), lpMyNode->lpTargetGuildNode->Name);
								GCGuildWarScore(lpMyNode->lpTargetGuildNode->Index[n]);

								if( lpMyNode->lpTargetGuildNode->WarType == BTT_SOCCER )
								{
									// 0.96.40 (0x00422738): murderer (m_PK_Level >= 6) does not go to the field;
									// in this loop IsInBattleGround is only set after the PK (0x0042275E).
									if( gObj[lpMyNode->lpTargetGuildNode->Index[n]].m_PK_Level < 6 )
									{
										gObj[lpMyNode->lpTargetGuildNode->Index[n]].IsInBattleGround = 1;
										gObjTeleport(lpMyNode->lpTargetGuildNode->Index[n], 6, x++, 164);
										//pTeleportMsg.MoveNumber = 52;
										//CGTeleportRecv(&pTeleportMsg, lpMyNode->lpTargetGuildNode->Index[n]);
										count++;
									}
								}
							}
						}
					}			
				}
				cManager.BattleInfoSend(GetBattleTeamName(0, 0), GetBattleTeamScore(0, 0), GetBattleTeamName(0, 1), GetBattleTeamScore(0, 1));
				
				if( lpMyNode->WarType == BTT_SOCCER )
				{
					gObjAddMsgSendDelay(&gObj[aIndex], MSG_BSSTART, aIndex, 1000*10);
				
					// 길드원 들에게 3초후에 경기가 시작됨을 알린다.
					GCServerMsgStringSendGuild(lpMyNode->lpTargetGuildNode, lMsg.Get(1154), 1);
					GCServerMsgStringSendGuild(lpMyNode, lMsg.Get(1154), 1);
				}
			}		
		}
	}
}

// 0x62 전쟁을 선포한다.
void GCGuildWarDeclare(int aIndex, char *_guildname)	// 0x00422A80
{
	PMSG_GUILDWAR_DECLARE pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x62;
	pMsg.h.size		= sizeof( pMsg );
	//pMsg.TeamCode	= 
	memcpy( pMsg.GuildName, _guildname, MAX_GUILDNAMESTRING);
	DataSend( aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 0x63 전쟁이 완료됬다.
void GCGuildWarEnd(int aIndex, BYTE result, char *_guildname)	// 0x00422AE0
{
	PMSG_GUILDWAR_END	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x63;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Result		= result;
	memcpy( pMsg.GuildName, _guildname, MAX_GUILDNAMESTRING);
	DataSend( aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 0x64 길드원 모두에게 점수를 보내준다.
void GCGuildWarScore(int aIndex)	// 0x00422B50
{
	PMSG_GUILDSCORE	pMsg;

	if( gObj[aIndex].GuildNumber < 1 ) return;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x64;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Score1		= 0;
	pMsg.Score2		= 0;
	pMsg.Type		= 0;

	if( gObj[aIndex].lpGuild != NULL )
	{
		pMsg.Score1		= gObj[aIndex].lpGuild->PlayScore;
		LogAdd("Score %s %d", gObj[aIndex].Name, gObj[aIndex].lpGuild->PlayScore);
	}
	if( gObj[aIndex].lpGuild->lpTargetGuildNode != NULL ) 
	{
		pMsg.Score2		= gObj[aIndex].lpGuild->lpTargetGuildNode->PlayScore;
		LogAdd("Target Score %s %d", gObj[aIndex].Name, gObj[aIndex].lpGuild->lpTargetGuildNode->PlayScore);
	}
	
	DataSend( aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 0.96.40 (0x0042CF60, timer 1008): requests the guild list from ExDB, once (T25).
void DGGuildListRequest()
{
	PBMSG_HEAD	pMsg;

	pMsg.c			= PMHC_BYTE;
	pMsg.size		= sizeof(pMsg);
	pMsg.headcode	= 0x40;
	wsExDbCli.DataSend((char*)&pMsg, pMsg.size);
}

// 0.96.40: guild list progress window (0x008D86BC dialog, 0x008D86C0 bar,
// 0x008D86C8 guilds received, 0x008D86CC total). Used here and in DGGuildList (DSProtocol.cpp).
HWND	ghGuildListDlg = NULL;
HWND	ghGuildListPrs = NULL;
int		gGuildListCount = 0;
int		gGuildListTotal = 0;

// 0.96.40 (0x0042D0A0): guild list window procedure. Only handles IDCANCEL and always
// returns FALSE.
BOOL CALLBACK GuildListDlgProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch( uMsg )
	{
	case WM_COMMAND :
		if( wParam == IDCANCEL )
		{
			EndDialog(ghGuildListDlg, 0);	// the binary uses the global, not the received hDlg
			ghGuildListDlg = NULL;
		}
		break;
	}
	return FALSE;
}

// 0.96.40 (0x0042D100, ExDB 0x41): guild list load progress. State 0 at the start
// (the GS stops announcing itself to the ConnectServer) and 1 at the end (announces again).
// The state is the progress window (dialog 141, IDD_GUILDLISTSTATE): handles 0 only if it does not
// exist and 1 only if it exists. DGGuildList (DSProtocol.cpp) advances the bar for each guild received.
void DGGuildListState(LPBYTE aRecv)
{
	BYTE State = aRecv[3];

	if( State == 0 )
	{
		if( !IsWindow(ghGuildListDlg) )
		{
			ghGuildListDlg = CreateDialogParam(NULL, MAKEINTRESOURCE(IDD_GUILDLISTSTATE), ghWnd, (DLGPROC)GuildListDlgProc, 0);
			ShowWindow(ghGuildListDlg, SW_SHOW);
			ghGuildListPrs = GetDlgItem(ghGuildListDlg, IDC_GUILDLIST_PROGRESS);
			// the binary reads the total as WORD for the range and as DWORD for the global (aRecv+4)
			SendMessage(ghGuildListPrs, PBM_SETRANGE, 0, (LPARAM)(*(WORD*)(aRecv+4)) << 16);
			gGuildListTotal = *(DWORD*)(aRecv+4);
			SendMessage(ghGuildListPrs, PBM_SETSTEP, 1, 0);
			gGuildListCount = 0;
			GameServerInfoSendStop();
		}
	}
	else if( State == 1 )
	{
		if( IsWindow(ghGuildListDlg) )
		{
			EndDialog(ghGuildListDlg, 0);
			GameServerInfoSendStart();
			ghGuildListDlg = NULL;
		}
	}
}
