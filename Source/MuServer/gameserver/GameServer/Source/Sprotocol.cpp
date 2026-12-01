//----------------------------------------------------------------------------
// GAME SERVER - SPROTOCOL.CPP
// 서버와의 정보를 주고받는 프로토콜 처리 모듈
//----------------------------------------------------------------------------
#include "stdafx.h"
#include "..\\Include\\Prodef.h"
#include "..\\Include\\SProdef.h"
#include "User.h"
#include "Protocol.h"
#include "GameServer.h"
#include "wsGameServer.h"
#include "wsJoinServerCli.h"
#include "GameMain.h"
#include "DragonEvent.h"
#include "Shop.h"



//----------------------------------------------------------------------------
// E X T E R N
extern CwsGameServer	wsGServer;
extern wsJoinServerCli  wsJServerCli;
extern wsJoinServerCli  wsDataCli;
extern CDragonEvent*	DragonEvent;

//----------------------------------------------------------------------------
// F U N C T I O N 
//----------------------------------------------------------------------------
void GJPAccountFail(short number, char * Id, int DBNumber, int UserNumber );
void JGServerLoginResult(LPSDHP_RESULT lpMsg);
void JGPAccountRequest(LPSDHP_IDPASSRESULT lpMsg);

/*void JGCharacterCreateRequest(LPSDHP_CREATECHARRESULT lpMsg);
void JGCharDelRequest(LPSDHP_CHARDELETERESULT lpMsg);
//void JGAccountCreateResult(LPSDHP_ACCOUNTRESULT lpMsg);
void JGGetCharacterInfo(LPSDHP_DBCHAR_INFORESULT lpMsg);
void JGPPassQuestionQueryRecv(LPSDHP_PASSQUESTION_QUERY_RESULT lpMsg);
void JGPPassQueryRecv(LPSDHP_PASSQUERY_RESULT lpMsg);
void JGPPassChangeRecv(LPSDHP_PASSCHANGE_RESULT lpMsg);
*/
void GJPBillCeckRecv(LPSDHP_SDHP_BILLSEARCH_RESULT lpMsg);
void GJPUserKillRecv(LPSDHP_BILLKILLUSER lpMsg);
void JGPEventStart(LPSDHP_EVENTSTART lpMsg);
void JGOtherJoin(LPSDHP_OTHERJOINMSG lpMsg);
void JGPExitCodeRecv(LPSDHP_EXITMSG lpMsg);
void LoveHeartEventRecv(LPSDHP_LOVEHEARTEVENT_RESULT lpMsg );
void LoveHeartCreateRecv(LPSDHP_LOVEHEARTCREATERECV lpMsg);

void AllNoticeRecv(LPSDHP_NOTICE lpMsg);
void UserNoticeRecv(LPSDHP_USER_NOTICE lpMsg);

//----------------------------------------------------------------------------
// 0.96.40: the three opcodes that SProtocolCore (0x00412E70) gained. The packets arrive raw; the
// offsets are the binary's.

// [0x09] (0x00413930): the JoinServer orders the account disconnected. Account at +3 (10 bytes), index at
// +0x0E. Warns the player with text 1603 and closes like 0x07.
void GJPUserDisconnectRecv(LPBYTE aRecv)
{
	char szId[MAX_IDSTRING+1];
	int number;

	szId[MAX_IDSTRING] = '\0';
	memcpy(szId, aRecv+3, MAX_IDSTRING);
	number = *(short*)(aRecv+0x0E);

	if( gObjIsAccontConnect(number, szId) == FALSE )
	{
		return;
	}
	GCServerMsgStringSend(lMsg.Get(1603), number, 0);
	gObjUserKill(number);
}

// [0x61] (0x00413AC0): turns an event on and off. Type at +3, value at +4. Type 0 is the dragon (0
// ends; another value starts, if not running); 1 to 4, the item events.
void JGPEventControl(LPBYTE aRecv)
{
	switch( aRecv[3] )
	{
	case 0 :
		if( aRecv[4] == 0 )
		{
			DragonEvent->End();
		}
		else if( DragonEvent->GetState() == 0 )
		{
			DragonEvent->Start();
		}
		break;
	case 1 :
		gXMasEvent = aRecv[4];
		break;
	case 2 :
		gFireCrackerEvent = aRecv[4];
		break;
	case 3 :
		gHeartOfLoveEvent = aRecv[4];
		break;
	case 4 :
		gMedalEvent = aRecv[4];
		break;
	}
}

// [0x62] (0x00413BB0): reloads the options. Type at +3: 0 commonserver.cfg, 1 the monsters,
// 2 the shops, 3 all three.
void JGPOptionControl(LPBYTE aRecv)
{
	switch( aRecv[3] )
	{
	case 0 :
		ReadCommonServerInfo();
		break;
	case 1 :
		GameMonsterAllCloseAndReLoad();
		break;
	case 2 :
		ShopDataLoad();
		break;
	case 3 :
		ReadCommonServerInfo();
		GameMonsterAllCloseAndReLoad();
		ShopDataLoad();
		break;
	}
}

void SProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen)
{
	switch( protoNum )
	{
	case 0x00 :
		JGServerLoginResult((LPSDHP_RESULT)aRecv);
		break;
	case 0x01: // 인증요청 결과를 처리
		JGPAccountRequest((LPSDHP_IDPASSRESULT)aRecv);
		break;
	case 0x06 :	// 남은 시간 확인
		GJPBillCeckRecv((LPSDHP_SDHP_BILLSEARCH_RESULT)aRecv);
		break;
	case 0x07 :
		GJPUserKillRecv((LPSDHP_BILLKILLUSER)aRecv);
		break;
	case 0x08 :
		JGOtherJoin((LPSDHP_OTHERJOINMSG)aRecv);
		break;
	case 0x09 :	// 0.96.40 (0x00413930): disconnects the user (T25)
		GJPUserDisconnectRecv(aRecv);
		break;
	case 0x20 :
		JGPExitCodeRecv((LPSDHP_EXITMSG)aRecv);
		break;
	case 0x60 :
		JGPEventStart((LPSDHP_EVENTSTART)aRecv);
		break;
	case 0x61 :	// 0.96.40 (0x00413AC0): turns events on and off (T25)
		JGPEventControl(aRecv);
		break;
	case 0x62 :	// 0.96.40 (0x00413BB0): changes server option (T25)
		JGPOptionControl(aRecv);
		break;
	case 0x30 :
		LoveHeartEventRecv((LPSDHP_LOVEHEARTEVENT_RESULT)aRecv);
		break;
	case 0x40 :
		AllNoticeRecv((LPSDHP_NOTICE)aRecv);
		break;
	case 0x41 :
		UserNoticeRecv((LPSDHP_USER_NOTICE)aRecv);
		break;
	}
}

//----------------------------------------------------------------------------
// [0x00] 인증서버에 접속할때 이 프로그램의 정보를 보낸다.
//----------------------------------------------------------------------------
void GJServerLogin()
{
	SDHP_SERVERINFO	   pInfo;

	pInfo.h.c		 = PMHC_BYTE;
	pInfo.h.size	 = sizeof(pInfo);
	pInfo.h.headcode = 0x00;
	pInfo.Port		 = GameServerPort;
	pInfo.Type		 = ST_GAMESERVER;
	strcpy( pInfo.ServerName, szServerName);

	wsJServerCli.DataSend((char*)&pInfo, pInfo.h.size);
}

//----------------------------------------------------------------------------
// [0x00] 인증서버에 접속후 결과
//----------------------------------------------------------------------------
void JGServerLoginResult(LPSDHP_RESULT lpMsg)
{
	if( lpMsg->Result == FALSE )
	{
		LogAdd(lMsg.Get(466));
	}
	else 
	{
		JoinServerConnected = 1;
		gServerReady++;
		SendMessage(ghWnd, WM_ASS_CREATEGAMESERVER, 0, 0);
	}
}

//----------------------------------------------------------------------------
// [0x05] 유저가 접속을 종료했다. (ID)
//----------------------------------------------------------------------------
void GJPUserClose(char * szAccountID)
{
	SDHP_USERCLOSE_ID	pClose;

	pClose.h.c			= PMHC_BYTE;
	pClose.h.size		= sizeof( pClose );
	pClose.h.headcode	= 0x05;
	memcpy(pClose.szId, szAccountID, MAX_IDSTRING);
	wsJServerCli.DataSend((char*)&pClose, pClose.h.size);
}

//----------------------------------------------------------------------------
// [0xF1][0x01] 계정 인증 요청 결과를 클라이언트에게 보낸다.
//----------------------------------------------------------------------------
void JGPAccountRequest(LPSDHP_IDPASSRESULT lpMsg)
{
	char				szId[MAX_IDSTRING+1];
	int					aIndex;
	char				szJN[14]="";

	memset(szId, 0,         MAX_IDSTRING+1);
	memcpy(szId, lpMsg->Id, MAX_IDSTRING);
	memcpy(szJN, lpMsg->JoominNumber, 13);

	aIndex = (int)lpMsg->Number;

	// 0.96.40 (0x004131C0): 0x0F is login accepted with the account items locked;
	// the age check only applies to language 0.
	if( lpMsg->result == 0x01 || lpMsg->result == 0x0F )
	{
		// non pk 서버면 다 들어오고 아닐경우엔 15세 미만 접속 불가능
		if( gNonPK == 0 && gLanguage == 0 )
		{
			if( gJoomin15Check(szJN) == FALSE )
			{
				GJPAccountFail(aIndex, szId, lpMsg->DBNumber,  lpMsg->UserNumber);
				lpMsg->result = 0x11;	// 실패로 만들고..	사용자한테 실패라고 알린다.
			}
		}
	}

	if( lpMsg->result == 0x01 || lpMsg->result == 0x0F )
	{
		
		if( gObjSetAccountLogin(aIndex, szId,	lpMsg->UserNumber, 
												lpMsg->DBNumber, 
												szJN) == FALSE )
		{	// 인증 실패일경우.. (인증에도 알리고..)
			GJPAccountFail(aIndex, szId, lpMsg->DBNumber,  lpMsg->UserNumber);
			lpMsg->result = 0x04;	// 실패로 만들고..	사용자한테 실패라고 알린다.
		}
		else
		{
			LogAddTD(lMsg.Get(467), gObj[aIndex].Ip_addr, szId, lpMsg->UserNumber, lpMsg->DBNumber);
		}		
		if( lpMsg->UserNumber == 0 && lpMsg->DBNumber == 0 )
		{
			LogAddTD(lMsg.Get(468), szId, lpMsg->UserNumber, lpMsg->DBNumber);
		}
	}
	if( lpMsg->result == 0x0F )
	{
		lpMsg->result = 0x01;
		gObj[aIndex].m_cAccountItemBlock = 1;
	}
	gObj[aIndex].LoginMsgSnd = 0;
	if( gObj[aIndex].LoginMsgCount > 3 )
	{
		lpMsg->result = 0x08;
	}
	GCJoinResult(lpMsg->result, aIndex);
	
	// 3번 이상 실패하면..
	if( lpMsg->result != 0x01 )
	{
		if( gObj[aIndex].LoginMsgCount > 3 )
		{
			//wsGServer.Close(gObj[aIndex].m_socket);
			CloseClient ( aIndex );
		}
	}
}

// [0x02] 인증서버에 사용자 인증을 실패했다고 알린다.
void GJPAccountFail(short number, char * Id, int DBNumber, int UserNumber )
{
	SDHP_JOINFAIL		pMsg;

	memset( &pMsg, 0, sizeof( pMsg ));

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x02;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Number     = number;
	pMsg.DBNumber	= DBNumber;
	pMsg.UserNumber = UserNumber;
	
	strcpy( pMsg.Id, Id );

	wsJServerCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// [0x04] 인증서버에 사용자를 블럭 시키라고 한다.
void GJPAccountBlock(short number, char * Id, int DBNumber, int UserNumber, BYTE BlockCode )
{
	SDHP_COMMAND_BLOCK	pMsg;

	memset( &pMsg, 0, sizeof( pMsg ));

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x04;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Number     = number;
	pMsg.DBNumber	= DBNumber;
	pMsg.UserNumber = UserNumber;
	pMsg.BlockCode  = BlockCode;
	
	strcpy( pMsg.Id, Id );

	wsJServerCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// 0x06
void GJPBillCeckRecv(LPSDHP_SDHP_BILLSEARCH_RESULT lpMsg)
{
	int		aIndex = lpMsg->Number;
	char	szId[MAX_IDSTRING+1];
	char    EndsDays[13];


	szId[MAX_IDSTRING] = '\0';

	memcpy(szId, lpMsg->Id, MAX_IDSTRING);
	if( gObjIsAccontConnect(aIndex, szId) == FALSE )
	{
		return;
	}
	memset(EndsDays, 0, 13);
	memcpy(EndsDays, lpMsg->EndsDays, 12);
	if( m_ObjBill[aIndex].SetBill(lpMsg->cCertifyType, lpMsg->PayCode, lpMsg->EndTime, EndsDays) == TRUE )
	{
		gObjAddMsgSendDelay(&gObj[aIndex], MSG_BILLSEND, aIndex, 100);
	}
}

// 0x07
void GJPUserKillRecv(LPSDHP_BILLKILLUSER lpMsg)
{
	char szId[MAX_IDSTRING+1];
	int number;
	szId[MAX_IDSTRING] = '\0';

	memcpy(szId, lpMsg->Id, MAX_IDSTRING);
	number = lpMsg->Number;

	if( gObjIsAccontConnect(number, szId) == FALSE )
	{
		return;
	}
	gObjUserKill(number);
}

// 0x08 
void JGOtherJoin(LPSDHP_OTHERJOINMSG lpMsg)
{
	char szId[MAX_IDSTRING+1];

	szId[MAX_IDSTRING] = '\0';
	memcpy(szId, lpMsg->AccountID, MAX_IDSTRING);
	
	for( int n=0; n<MAX_OBJECT; n++)
	{
		if( gObj[n].Connected >= CSS_LOGINOK )
		{
			if( gObj[n].Type == OBJTYPE_CHARACTER )
			{
				if( gObj[n].AccountID[0] == szId[0] )
				{
					if( gObj[n].AccountID[1] == szId[1] )
					{
						if( strcmp( gObj[n].AccountID,szId) == 0 )
						{
							GCServerMsgStringSend(lMsg.Get(1131), n, 1);
							// 다른사용자가 접속을 시도하고 있습니다
							return;
						}
					}
				}
			}
		}
	}
}

// 0x20 인증서버에서 서버의 종료를 보냈다..
void JGPExitCodeRecv(LPSDHP_EXITMSG lpMsg)
{
	if( lpMsg->ExitCode[0] == 'F' &&
		lpMsg->ExitCode[1] == 'F' &&
		lpMsg->ExitCode[2] == 'X' )
	{
		SendMessage(ghWnd, WM_COMMAND, ID_MENU_THREECLOSE, NULL);
	}
}

void JGPEventStart(LPSDHP_EVENTSTART lpMsg)
{
	if ( lpMsg->Event == 1 )
	{
		if( DragonEvent->GetState() )
		{
			DragonEvent->End();
		}
		else DragonEvent->Start();
	}
}

// [0x30] 인증 서버에 러브하트 아이템을 저장시킨다.
void LoveHeartEventSend(int aIndex, char * AcountId, char* Name )
{
	SDHP_LOVEHEARTEVENT	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x30;
	pMsg.h.size		= sizeof( pMsg );
	memcpy(pMsg.Account, AcountId, MAX_IDSTRING);
	memcpy(pMsg.Name,	Name, MAX_IDSTRING);
	
	wsJServerCli.DataSend((char*)&pMsg, pMsg.h.size);
}

void LoveHeartEventRecv(LPSDHP_LOVEHEARTEVENT_RESULT lpMsg )
{
	char szName[MAX_IDSTRING+1];
	int  number;
	char Msg[256];

	szName[MAX_IDSTRING] = '\0';

	memcpy(szName, lpMsg->Name, MAX_IDSTRING);
	number = lpMsg->Number;

	LogAdd("러브 팡팡 이벤트 결과 받음 %s %d %x", szName, number, lpMsg->Result);
	// 이벤트 결과 타입
	switch( lpMsg->Result	)
	{
	case 0 :
		wsprintf(Msg, lMsg.Get(1104), number);
		{
		for( int n=0; n<MAX_OBJECT; n++)
		{
			if( gObj[n].Connected >= CSS_LOGINOK )
			{
				if( gObj[n].Type == OBJTYPE_CHARACTER )
				{
					if( gObj[n].Name[0] == szName[0] )
					{
						if( gObj[n].Name[1] == szName[1] )
						{
							if( strcmp( gObj[n].Name,szName) == 0 )
							{
								GCServerMsgStringSend(Msg, n, 1);
								wsprintf(Msg, lMsg.Get(1105));
								GCServerMsgStringSend(Msg, n, 1);
								return;
							}
						}
					}
				}
			}
		}
		}
		break;
	case 1 :
		wsprintf(Msg, lMsg.Get(1106), szName, number);
		AllSendServerMsg(Msg);
		break;
	}
}

void LoveHeartCreateSend()
{		
	SDHP_LOVEHEARTCREATE	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x31;
	pMsg.h.size		= sizeof( pMsg );
	wsJServerCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// 0x40
void AllNoticeRecv(LPSDHP_NOTICE lpMsg)
{
	char szNotice[61];
	szNotice[60] = '\0';
	
	memcpy(szNotice, lpMsg->Notice, 60);
	if( strlen( szNotice) > 1 )
	{
		AllSendServerMsg(szNotice);
	}
}

// 0x41
void UserNoticeRecv(LPSDHP_USER_NOTICE lpMsg)
{
	char szNotice[61];
	char szId[MAX_IDSTRING+1];

	szNotice[60] = '\0';
	szId[MAX_IDSTRING] = '\0';
	
	memcpy(szNotice, lpMsg->Notice, 60);
	memcpy(szId, lpMsg->szId, MAX_IDSTRING);
	if( strlen( szNotice) > 1 )
	{
		if( strlen( szId ) > 1 )
		{
			for( int n=0; n<MAX_OBJECT; n++)
			{
				if( gObj[n].Connected >= CSS_LOGINOK )
				{
					if( gObj[n].Type == OBJTYPE_CHARACTER )
					{
						if( gObj[n].AccountID[0] == szId[0] )
						{
							if( gObj[n].AccountID[1] == szId[1] )
							{
								if( strcmp( gObj[n].AccountID, szId) == 0 )
								{
									GCServerMsgStringSend(szNotice, n, 0);
									return;
								}
							}
						}
					}
				}
			}
		}
	}
}


/*
// 0x31 ZEN 아이템을 생성한다.
void LoveHeartCreateSend(BYTE MapNumber, BYTE x, BYTE y)
{	
	if( !gEvent1 ) return;

	SDHP_LOVEHEARTCREATE	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x31;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.MapNumber	= MapNumber;
	pMsg.x			= x;
	pMsg.y			= y;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

void LoveHeartCreateRecv(LPSDHP_LOVEHEARTCREATERECV lpMsg)
{
	if( !gEvent1 ) return;

	int mapnumber = lpMsg->MapNumber;
	int lItem = ItemGetNumberMake(14,12);

	int x   = lpMsg->x;
	int y   = lpMsg->y;

	if( mapnumber > 5 || mapnumber < 0 )
	{
		mapnumber = 0;
	}
	MapC[mapnumber].MonsterItemDrop(lItem, 0, 0, x+1, y+1, 0, 0, 0);
}
*/
