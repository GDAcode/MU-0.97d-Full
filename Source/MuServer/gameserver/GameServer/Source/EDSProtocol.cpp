// EDSProtocol.cpp: protocol with ExDB (guild server).
//
// 0.96.40 (T25): dispatch (0x0042B350) and login (0x0042B4F0). In the binary the guild functions of this
// dispatch are in this file (0x0042B690..0x0042D100); here they stay in DSProtocol.cpp, where
// 0.78.02 had them, until T45.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "..\\Include\\Prodef.h"
#include "..\\Include\\SProdef.h"
#include "..\\common\\winutil.h"
#include "User.h"
#include "wsJoinServerCli.h"
#include "DSProtocol.h"
#include "Gamemain.h"
#include "EDSProtocol.h"

extern wsJoinServerCli	wsExDbCli;
extern int				GameServerPort;
extern char				szServerName[];

void GDCharCloseRecv(LPSDHP_USERCLOSE lpMsg);
void GDGuildCreateRecv(LPSDHP_GUILDCREATE_RESULT lpMsg);
void GDGuildDestroyRecv(LPSDHP_GUILDDESTROY_RESULT lpMsg);
void GDGuildMemberAddResult(LPSDHP_GUILDMEMBERADD_RESULT lpMsg);
void GDGuildMemberDelResult(LPSDHP_GUILDMEMBERDEL_RESULT lpMsg);
void DGGuildMemberInfo(LPSDHP_GUILDMEMBER_INFO lpMsg);
void DGGuildMasterListRecv(LPBYTE lpData);
void GDGuildScoreUpdateRecv(LPSDHP_GUILDSCOREUPDATE lpMsg);
void DGGuildNoticeRecv(LPSDHP_GUILDNOTICE lpMsg);
void DGGuildList(LPSDHP_GUILDCREATED lpMsg);

// 0x0042B350. These are the 11 opcodes (table at 0x0042B45B); there is no reply to login (0x00).
void ExDataServerProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen)
{
	switch( protoNum )
	{
	case 0x02 :
		GDCharCloseRecv((LPSDHP_USERCLOSE)aRecv);
		break;
	case 0x30 :
		GDGuildCreateRecv((LPSDHP_GUILDCREATE_RESULT)aRecv);
		break;
	case 0x31 :
		GDGuildDestroyRecv((LPSDHP_GUILDDESTROY_RESULT)aRecv);
		break;
	case 0x32 :
		GDGuildMemberAddResult((LPSDHP_GUILDMEMBERADD_RESULT)aRecv);
		break;
	case 0x33 :
		GDGuildMemberDelResult((LPSDHP_GUILDMEMBERDEL_RESULT)aRecv);
		break;
	case 0x35 :
		DGGuildMemberInfo((LPSDHP_GUILDMEMBER_INFO)aRecv);
		break;
	case 0x36 :
		DGGuildMasterListRecv(aRecv);
		break;
	case 0x37 :
		GDGuildScoreUpdateRecv((LPSDHP_GUILDSCOREUPDATE)aRecv);
		break;
	case 0x38 :
		DGGuildNoticeRecv((LPSDHP_GUILDNOTICE)aRecv);
		break;
	case 0x40 :
		DGGuildList((LPSDHP_GUILDCREATED)aRecv);
		break;
	case 0x41 :
		DGGuildListState(aRecv);
		break;
	}
}

// 0x0042B4F0: the same packet as DataServerLogin, through the ExDB socket.
void ExDataServerLogin()
{
	SDHP_SERVERINFO	   pInfo;

	pInfo.h.c		 = PMHC_BYTE;
	pInfo.h.size	 = sizeof(pInfo);
	pInfo.h.headcode = 0x00;
	pInfo.Port		 = GameServerPort;
	pInfo.Type		 = ST_GAMESERVER;
	pInfo.ServerCode = gGameServerCode;
	strcpy( pInfo.ServerName, szServerName);

	wsExDbCli.DataSend((char*)&pInfo, pInfo.h.size);
}

//----------------------------------------------------------------------------
// 0.96.40 (0x0042C460): [0x35] asks the ExDB for the guild of the character that entered the game.
// The reply (DGGuildMemberInfo) belongs to T45.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		NumberH;
	BYTE		NumberL;
	char		MemberID[MAX_IDSTRING];
} SDHP_GUILDMEMBER_INFO_REQUEST;

void DGGuildMemberInfoRequest(int aIndex)
{
	SDHP_GUILDMEMBER_INFO_REQUEST	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x35;
	pMsg.h.size		= sizeof(pMsg);
	pMsg.NumberH	= HIBYTE(aIndex);
	pMsg.NumberL	= LOBYTE(aIndex);
	memcpy(pMsg.MemberID, gObj[aIndex].Name, MAX_IDSTRING);

	wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size);
}
