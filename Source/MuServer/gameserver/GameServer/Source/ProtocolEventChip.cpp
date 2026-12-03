//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLEVENTCHIP.CPP
// T19: stubs do andaime de despacho do 0.96.40. EventChip, Rena e Stone (T51).
//----------------------------------------------------------------------------
#include "stdafx.h"
#include "..\\Include\\Prodef.h"
#include "User.h"
#include "Protocol.h"
#include "DSProtocol.h"
#include "Gamemain.h"
#include "GameServer.h"
#include "wsJoinServerCli.h"
#include "..\\Common\\winutil.h"

extern wsJoinServerCli	wsEvenChipServerCli;	// Event Server
extern HWND				ghWnd;

// 0.96.40 (0x04B9DC1C): EventChip NPC that asked for the Stones (NpcEventChipNPC); tells the result
// to the player in EGRecvEventChipInfo and EGRecvStoneInfo.
LPOBJECTSTRUCT	pEventObj = NULL;

//----------------------------------------------------------------------------
// Pacotes do EventChip (T51). Nomes do S5.4; layout e tamanhos do 0.96.40.
//----------------------------------------------------------------------------

// SC [0x94] EventChips/Stones and Muto number.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Type;			// +0x03 0: Rena, 1: Stone
	short		ChipCount;		// +0x04
	short		MutoNum[3];		// +0x06
}PMSG_EVENTCHIPINFO, *LPPMSG_EVENTCHIPINFO;

// CS [0x95] registra um EventChip.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Type;			// +0x03 0: Rena, 1: Stone
	BYTE		ChipPos;		// +0x04 inventory position without the 12 equipment slots
}PMSG_REGEVENTCHIP, *LPPMSG_REGEVENTCHIP;

// SC [0x95] resultado do registro.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Type;			// +0x03
	short		ChipCount;		// +0x04
}PMSG_REGEVENTCHIP_RESULT, *LPPMSG_REGEVENTCHIP_RESULT;

// SC [0x96] Muto number.
typedef struct
{
	PBMSG_HEAD	h;
	short		MutoNum[3];		// +0x04
}PMSG_GETMUTONUMBER_RESULT, *LPPMSG_GETMUTONUMBER_RESULT;

static_assert(sizeof(PMSG_EVENTCHIPINFO) == 12, "PMSG_EVENTCHIPINFO: 12 bytes (0x004390E0)");
static_assert(offsetof(PMSG_EVENTCHIPINFO, MutoNum) == 6, "PMSG_EVENTCHIPINFO::MutoNum");
static_assert(sizeof(PMSG_REGEVENTCHIP) == 5, "PMSG_REGEVENTCHIP: 5 bytes (0x00429FC0)");
static_assert(sizeof(PMSG_REGEVENTCHIP_RESULT) == 6, "PMSG_REGEVENTCHIP_RESULT: 6 bytes (0x00429FC0)");
static_assert(sizeof(PMSG_GETMUTONUMBER_RESULT) == 10, "PMSG_GETMUTONUMBER_RESULT: 10 bytes (0x0042A3F0)");
static_assert(offsetof(PMSG_GETMUTONUMBER_RESULT, MutoNum) == 4, "PMSG_GETMUTONUMBER_RESULT::MutoNum");

// GS -> Event Server [0x02] registra uma Rena.
typedef struct
{
	PBMSG_HEAD	h;
	int			iINDEX;			// +0x04
	BYTE		Pos;			// +0x08 ChipPos+12
	char		szUID[11];		// +0x09
}PMSG_REQ_REGISTER_EVENTCHIP, *LPPMSG_REQ_REGISTER_EVENTCHIP;

// GS -> Event Server [0x03] requests the Muto number.
typedef struct
{
	PBMSG_HEAD	h;
	int			iINDEX;			// +0x04
	char		szUID[11];		// +0x08
}PMSG_REQ_REGISTER_MUTONUM, *LPPMSG_REQ_REGISTER_MUTONUM;

// GS -> Event Server [0x04] troca as Renas por zen.
typedef struct
{
	PBMSG_HEAD	h;
	int			iINDEX;			// +0x04
	char		szUID[11];		// +0x08
}PMSG_REQ_RESET_EVENTCHIP, *LPPMSG_REQ_RESET_EVENTCHIP;

// GS -> Event Server [0x06] registra uma Stone.
typedef struct
{
	PBMSG_HEAD	h;
	int			iINDEX;			// +0x04
	BYTE		iPosition;		// +0x08 ChipPos+12
	char		szUID[11];		// +0x09
}PMSG_REQ_REGISTER_STONES, *LPPMSG_REQ_REGISTER_STONES;

static_assert(sizeof(PMSG_REQ_REGISTER_EVENTCHIP) == 0x14, "PMSG_REQ_REGISTER_EVENTCHIP: 20 bytes");
static_assert(offsetof(PMSG_REQ_REGISTER_EVENTCHIP, szUID) == 9, "PMSG_REQ_REGISTER_EVENTCHIP::szUID");
static_assert(sizeof(PMSG_REQ_REGISTER_MUTONUM) == 0x14, "PMSG_REQ_REGISTER_MUTONUM: 20 bytes");
static_assert(sizeof(PMSG_REQ_RESET_EVENTCHIP) == 0x14, "PMSG_REQ_RESET_EVENTCHIP: 20 bytes");
static_assert(sizeof(PMSG_REQ_REGISTER_STONES) == 0x14, "PMSG_REQ_REGISTER_STONES: 20 bytes");
static_assert(offsetof(PMSG_REQ_REGISTER_STONES, szUID) == 9, "PMSG_REQ_REGISTER_STONES::szUID");

// Event Server -> GS [0x01] EventChips and Muto number of the account.
typedef struct
{
	PBMSG_HEAD	h;
	int			iINDEX;			// +0x04
	char		szUID[11];		// +0x08
	char		bSUCCESS;		// +0x13
	short		nEVENT_CHIPS;	// +0x14
	int			iMUTO_NUM;		// +0x18
}PMSG_ANS_VIEW_EC_MN, *LPPMSG_ANS_VIEW_EC_MN;

// Event Server -> GS [0x02] resultado do registro de uma Rena.
typedef struct
{
	PBMSG_HEAD	h;
	int			iINDEX;			// +0x04
	BYTE		Pos;			// +0x08
	char		szUID[11];		// +0x09
	char		bSUCCESS;		// +0x14
	short		nEVENT_CHIPS;	// +0x16
}PMSG_ANS_REGISTER_EVENTCHIP, *LPPMSG_ANS_REGISTER_EVENTCHIP;

// Event Server -> GS [0x03] Muto number.
typedef struct
{
	PBMSG_HEAD	h;
	int			iINDEX;			// +0x04
	char		szUID[11];		// +0x08
	int			iMUTO_NUM;		// +0x14
}PMSG_ANS_REGISTER_MUTONUM, *LPPMSG_ANS_REGISTER_MUTONUM;

// Event Server -> GS [0x04] result of the Rena exchange.
typedef struct
{
	PBMSG_HEAD	h;
	int			iINDEX;			// +0x04
	char		szUID[11];		// +0x08
	char		bSUCCESS;		// +0x13
}PMSG_ANS_RESET_EVENTCHIP, *LPPMSG_ANS_RESET_EVENTCHIP;

// Event Server -> GS [0x05] account Stones.
typedef struct
{
	PBMSG_HEAD	h;
	int			iINDEX;			// +0x04
	char		szUID[11];		// +0x08
	char		bSUCCESS;		// +0x13
	int			iStoneCount;	// +0x14 0.96.40 reads only the low word
}PMSG_ANS_VIEW_STONES, *LPPMSG_ANS_VIEW_STONES;

// Event Server -> GS [0x06] resultado do registro de uma Stone.
typedef struct
{
	PBMSG_HEAD	h;
	int			iINDEX;			// +0x04
	BYTE		iPosition;		// +0x08
	char		szUID[11];		// +0x09
	char		bSUCCESS;		// +0x14
	int			iStoneCount;	// +0x18
}PMSG_ANS_REGISTER_STONES, *LPPMSG_ANS_REGISTER_STONES;

static_assert(offsetof(PMSG_ANS_VIEW_EC_MN, nEVENT_CHIPS) == 0x14, "PMSG_ANS_VIEW_EC_MN::nEVENT_CHIPS");
static_assert(offsetof(PMSG_ANS_VIEW_EC_MN, iMUTO_NUM) == 0x18, "PMSG_ANS_VIEW_EC_MN::iMUTO_NUM");
static_assert(offsetof(PMSG_ANS_REGISTER_EVENTCHIP, Pos) == 0x08, "PMSG_ANS_REGISTER_EVENTCHIP::Pos");
static_assert(offsetof(PMSG_ANS_REGISTER_EVENTCHIP, bSUCCESS) == 0x14, "PMSG_ANS_REGISTER_EVENTCHIP::bSUCCESS");
static_assert(offsetof(PMSG_ANS_REGISTER_EVENTCHIP, nEVENT_CHIPS) == 0x16, "PMSG_ANS_REGISTER_EVENTCHIP::nEVENT_CHIPS");
static_assert(offsetof(PMSG_ANS_REGISTER_MUTONUM, iMUTO_NUM) == 0x14, "PMSG_ANS_REGISTER_MUTONUM::iMUTO_NUM");
static_assert(offsetof(PMSG_ANS_RESET_EVENTCHIP, bSUCCESS) == 0x13, "PMSG_ANS_RESET_EVENTCHIP::bSUCCESS");
static_assert(offsetof(PMSG_ANS_VIEW_STONES, bSUCCESS) == 0x13, "PMSG_ANS_VIEW_STONES::bSUCCESS");
static_assert(offsetof(PMSG_ANS_VIEW_STONES, iStoneCount) == 0x14, "PMSG_ANS_VIEW_STONES::iStoneCount");
static_assert(offsetof(PMSG_ANS_REGISTER_STONES, iPosition) == 0x08, "PMSG_ANS_REGISTER_STONES::iPosition");
static_assert(offsetof(PMSG_ANS_REGISTER_STONES, bSUCCESS) == 0x14, "PMSG_ANS_REGISTER_STONES::bSUCCESS");
static_assert(offsetof(PMSG_ANS_REGISTER_STONES, iStoneCount) == 0x18, "PMSG_ANS_REGISTER_STONES::iStoneCount");

// 0.96.40 (0x004368B0): sends to the Event Server, reconnecting first if the connection dropped. Copy of
// DataSendRank (0x0042E3A0) with the EventChip globals, but on failure the binary clears
// IsDevilSquareEventConnected (0x0704E180), the Ranking Server's, and not IsEventChipServerConnected
// (Webzen copy error, kept).
void DataSendEventChip(char* pMsg, int size)
{
	if( !IsEventChipServerConnected && EventChipServerConnect )
	{
		wsEvenChipServerCli.Close();
		wsEvenChipServerCli.CreateSocket(ghWnd);
		if( GMEventChipServerConnect(gEventChipServerIp, WM_ASS_EVENTCHIPCLIMSG) == FALSE )
		{
			IsDevilSquareEventConnected = 0;
			LogAddTD("Can not connect Ranking Server");
			return;
		}
		IsEventChipServerConnected = 1;
	}

	if( IsEventChipServerConnected && EventChipServerConnect )
		wsEvenChipServerCli.DataSend(pMsg, size);
}

// 0.96.40 (0x00429FC0, 0x95): registers an EventChip. Type 0 sends the Rena (14/21 level 0) to the Event
// Server (0x02), Type 1 the Stone (14/21 level 1, 0x06). Without the S5.4 trade/chaos check and without
// type 4.
// SECURITY FIX N8 (2026-12-03): the Rena/Stone being registered. The Event Server answers later, and the answer used to
// delete whatever was at that position: moving the item away right after 0x95 got it counted AND kept,
// as many times as wanted (and could delete another player's item if the slot was reused). While the
// answer is pending (up to EVENTCHIP_LOCK_MS) the player's items cannot be touched (gObjCanItemTouch),
// and the answer only deletes the same item (position, type, serial) of the same account.
#define EVENTCHIP_LOCK_MS	15000
static struct
{
	BOOL	Active;
	DWORD	Tick;
	BYTE	Pos;
	short	Type;
	DWORD	Serial;
	char	Account[MAX_IDSTRING+1];
} s_EventChipPending[MAX_OBJECT];

BOOL gEventChipItemLocked(int aIndex)
{
	if( aIndex < 0 || aIndex > MAX_OBJECT-1 ) return FALSE;
	if( s_EventChipPending[aIndex].Active == FALSE ) return FALSE;
	if( GetTickCount() - s_EventChipPending[aIndex].Tick > EVENTCHIP_LOCK_MS ) return FALSE;
	return TRUE;
}

static void EventChipPendingSet(int aIndex, int Pos, CItem * sitem)
{
	s_EventChipPending[aIndex].Active = TRUE;
	s_EventChipPending[aIndex].Tick   = GetTickCount();
	s_EventChipPending[aIndex].Pos    = (BYTE)Pos;
	s_EventChipPending[aIndex].Type   = (short)sitem->m_Type;
	s_EventChipPending[aIndex].Serial = sitem->m_Number;
	memcpy(s_EventChipPending[aIndex].Account, gObj[aIndex].AccountID, MAX_IDSTRING);
	s_EventChipPending[aIndex].Account[MAX_IDSTRING] = 0;
}

// The answer is for this connected player, and the item registered is still there. Clears the pending state.
static BOOL EventChipPendingTake(int aIndex, int Pos, const char * szUID)
{
	if( aIndex < 0 || aIndex > MAX_OBJECT-1 ) return FALSE;
	if( gObjIsConnectedGP(aIndex) == FALSE ) return FALSE;
	if( s_EventChipPending[aIndex].Active == FALSE ) return FALSE;
	s_EventChipPending[aIndex].Active = FALSE;

	char szAcc[MAX_IDSTRING+1];
	memcpy(szAcc, szUID, MAX_IDSTRING);
	szAcc[MAX_IDSTRING] = 0;
	if( strcmp(szAcc, gObj[aIndex].AccountID) != 0 || strcmp(s_EventChipPending[aIndex].Account, gObj[aIndex].AccountID) != 0 )
		return FALSE;
	if( Pos != s_EventChipPending[aIndex].Pos || Pos < 0 || Pos >= MAX_INVENTORY )
		return FALSE;

	CItem * it = &gObj[aIndex].pInventory[Pos];
	if( !it->IsItem() || it->m_Type != s_EventChipPending[aIndex].Type || it->m_Number != s_EventChipPending[aIndex].Serial )
	{
		LogAddTD("[EventChip] [%s][%s] registered item is no longer at %d: not deleted", gObj[aIndex].AccountID, gObj[aIndex].Name, Pos);
		return FALSE;
	}
	return TRUE;
}

void GCRegEventChipRecv(LPBYTE aRecv, int aIndex)
{
	LPPMSG_REGEVENTCHIP lpMsg = (LPPMSG_REGEVENTCHIP)aRecv;

	// Type is BYTE; the binary still tests Type >= 0
	if( lpMsg->Type > 1 )
		return;

	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	if( lpObj->UseEventServer )
	{
		PMSG_REGEVENTCHIP_RESULT	Result;

		PHeadSetB((LPBYTE)&Result, 0x95, sizeof(Result));
		Result.ChipCount = -1;
		Result.Type = lpMsg->Type;
		LogAddTD("[EventChip] [%s][%s] Not Found EventChip (RegEventchip) #1 %d", lpObj->AccountID, lpObj->Name, lpMsg->ChipPos);
		DataSend(aIndex, (LPBYTE)&Result, Result.h.size);
		return;
	}

	int Pos = lpMsg->ChipPos + 12;
	// SECURITY FIX (2026-12-02): ChipPos comes from the packet (0-255); Pos indexed pInventory[76].
	if( Pos >= MAX_INVENTORY )
	{
		return;
	}
	CItem * sitem = &lpObj->pInventory[Pos];

	if( !sitem->IsItem() )
	{
		PMSG_REGEVENTCHIP_RESULT	Result;

		PHeadSetB((LPBYTE)&Result, 0x95, sizeof(Result));
		Result.ChipCount = -1;
		Result.Type = lpMsg->Type;
		LogAddTD("[EventChip] [%s][%s] Not Found EventChip (RegEventchip) #2 %d", lpObj->AccountID, lpObj->Name, lpMsg->ChipPos);
		DataSend(aIndex, (LPBYTE)&Result, Result.h.size);
		return;
	}

	lpObj->UseEventServer = 1;

	switch( lpMsg->Type )
	{
	case 0 :
		if( sitem->m_Type == MAKE_ITEMNUM(14,21) && sitem->m_Level == 0 )
		{
			PMSG_REQ_REGISTER_EVENTCHIP	pMsg;

			PHeadSetB((LPBYTE)&pMsg, 0x02, sizeof(pMsg));
			pMsg.iINDEX = aIndex;
			pMsg.Pos = (BYTE)Pos;
			strcpy(pMsg.szUID, lpObj->AccountID);
			EventChipPendingSet(aIndex, Pos, sitem);	// SECURITY FIX N8 (2026-12-03)
			DataSendEventChip((char*)&pMsg, sizeof(pMsg));
		}
		else
		{
			PMSG_REGEVENTCHIP_RESULT	Result;

			PHeadSetB((LPBYTE)&Result, 0x95, sizeof(Result));
			Result.ChipCount = -1;
			Result.Type = 0;
			LogAddTD("[EventChip] [%s][%s] Not Found EventChip (RegEventchip) #3 %d", lpObj->AccountID, lpObj->Name, lpMsg->ChipPos);
			DataSend(aIndex, (LPBYTE)&Result, Result.h.size);
			lpObj->UseEventServer = 0;
		}
		break;
	case 1 :
		if( sitem->m_Type == MAKE_ITEMNUM(14,21) && sitem->m_Level == 1 )
		{
			PMSG_REQ_REGISTER_STONES	pMsg;

			PHeadSetB((LPBYTE)&pMsg, 0x06, sizeof(pMsg));
			pMsg.iINDEX = aIndex;
			pMsg.iPosition = (BYTE)Pos;
			strcpy(pMsg.szUID, lpObj->AccountID);
			EventChipPendingSet(aIndex, Pos, sitem);	// SECURITY FIX N8 (2026-12-03)
			DataSendEventChip((char*)&pMsg, sizeof(pMsg));
			LogAddTD("[Stone] [%s][%s] Register Stone (Stone Pos:%d, Serial:%d)", lpObj->AccountID, lpObj->Name, lpMsg->ChipPos, sitem->m_Number);
		}
		else
		{
			PMSG_REGEVENTCHIP_RESULT	Result;

			PHeadSetB((LPBYTE)&Result, 0x95, sizeof(Result));
			Result.ChipCount = -1;
			Result.Type = 1;
			LogAddTD("[Stone] [%s][%s] Not Found EventChip (Stone Pos: %d)", lpObj->AccountID, lpObj->Name, lpMsg->ChipPos);
			DataSend(aIndex, (LPBYTE)&Result, Result.h.size);
			lpObj->UseEventServer = 0;
		}
		break;
	default :
		lpObj->UseEventServer = 0;
		break;
	}
}

// 0.96.40 (0x0042A3F0, 0x96): requests the Muto number. Needs 10 Renas in the inventory; the Event
// Server replies with 0x03 (EGRecvRegMutoNum), which deletes the 10.
void GCGetMutoNumRecv(LPBYTE aRecv, int aIndex)
{
	if( gObj[aIndex].MutoNumber != 0 )
	{
		char msg[256];

		wsprintf(msg, "이미 루가드의 숫자가 있습니다");
		GCServerMsgStringSend(msg, aIndex, 1);
		return;
	}

	if( gObj[aIndex].UseEventServer )
		return;

	gObj[aIndex].UseEventServer = 1;

	if( !gObjFind10EventChip(aIndex) )
	{
		PMSG_GETMUTONUMBER_RESULT	Result;

		PHeadSetB((LPBYTE)&Result, 0x96, sizeof(Result));
		Result.MutoNum[0] = -1;
		Result.MutoNum[1] = 0;
		Result.MutoNum[2] = 0;
		DataSend(aIndex, (LPBYTE)&Result, Result.h.size);
		gObj[aIndex].UseEventServer = 0;
		return;
	}

	PMSG_REQ_REGISTER_MUTONUM	pMsg;

	PHeadSetB((LPBYTE)&pMsg, 0x03, sizeof(pMsg));
	pMsg.iINDEX = aIndex;
	strcpy(pMsg.szUID, gObj[aIndex].AccountID);
	DataSendEventChip((char*)&pMsg, sizeof(pMsg));
	LogAddTD("[EventChip] [%s][%s] Request MutoNumber", gObj[aIndex].AccountID, gObj[aIndex].Name);
}

// 0.96.40 (0x0042A5C0, 0x97): closed the EventChip window. Nothing in the binary sets m_IfState.type 9;
// it stays as it is.
void GCUseEndEventChipRescv(int aIndex)
{
	if( !gObjIsConnectedGP(aIndex) )
	{
		LogAddC(LOGC_RED, "error-L3 [%s][%d]", __FILE__, __LINE__);
		return;
	}

	if( gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == 9 )
	{
		gObj[aIndex].m_IfState.state = 0;
		gObj[aIndex].m_IfState.type  = 0;
		gObj[aIndex].m_IfState.use   = 0;
	}
}

// 0.96.40 (0x0042A6E0, 0x98): exchanges Rena for zen (0x04 to the Event Server). No btType: the dispatch only
// passes aIndex.
void GCUseRenaChangeZenRecv(int aIndex)
{
	if( gObj[aIndex].UseEventServer )
		return;

	gObj[aIndex].UseEventServer = 1;

	PMSG_REQ_RESET_EVENTCHIP	pMsg;

	PHeadSetB((LPBYTE)&pMsg, 0x04, sizeof(pMsg));
	pMsg.iINDEX = aIndex;
	strcpy(pMsg.szUID, gObj[aIndex].AccountID);
	DataSendEventChip((char*)&pMsg, sizeof(pMsg));
	LogAddTD("[EventChip] [%s][%s] Request Change Rena", gObj[aIndex].AccountID, gObj[aIndex].Name);
}

// 0.96.40 (0x004367D0): despacho do que chega do Event Server. Nomes do S5.4.
void EventChipEventProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen)
{
	switch( protoNum )
	{
	case 0x01 :
		EGRecvEventChipInfo(aRecv);
		break;
	case 0x02 :
		EGResultRegEventChip(aRecv);
		break;
	case 0x03 :
		EGRecvRegMutoNum(aRecv);
		break;
	case 0x04 :
		EGRecvChangeRena(aRecv);
		break;
	case 0x05 :
		EGRecvStoneInfo(aRecv);
		break;
	case 0x06 :
		EGRecvRegStone(aRecv);
		break;
	case 0x07 :
		EGRecvDeleteStone(aRecv);
		break;
	}
}

// The Event Server replies do not check gObjIsConnected nor the account: they index gObj[iINDEX]
// directly, like the binary.

// 0.96.40 (0x004390E0, 0x01): how many EventChips and the account's Muto number. Stores both in the
// object and the NPC (pEventObj) says the number. The binary builds 0x94 and does not send it, nor reset
// UseEventServer.
void EGRecvEventChipInfo(LPBYTE aRecv)
{
	LPPMSG_ANS_VIEW_EC_MN lpMsg = (LPPMSG_ANS_VIEW_EC_MN)aRecv;
	LPOBJECTSTRUCT lpObj = &gObj[lpMsg->iINDEX];

	PMSG_EVENTCHIPINFO	eventchipeventinfo;

	PHeadSetB((LPBYTE)&eventchipeventinfo, 0x94, sizeof(eventchipeventinfo));
	eventchipeventinfo.ChipCount = lpMsg->nEVENT_CHIPS;
	lpObj->EventChipCount = lpMsg->nEVENT_CHIPS;
	lpObj->MutoNumber = lpMsg->iMUTO_NUM;
	eventchipeventinfo.Type = 0;

	if( lpMsg->iMUTO_NUM != 0 )
	{
		eventchipeventinfo.MutoNum[0] = lpMsg->iMUTO_NUM / 1000000;
		eventchipeventinfo.MutoNum[1] = lpMsg->iMUTO_NUM / 1000 - (lpMsg->iMUTO_NUM / 1000000) * 1000;
		eventchipeventinfo.MutoNum[2] = lpMsg->iMUTO_NUM % 1000;

		if( pEventObj )
		{
			char msg[256];

			wsprintf(msg, "행운의 숫자는 %03d-%03d-%03d 입니다", eventchipeventinfo.MutoNum[0], eventchipeventinfo.MutoNum[1], eventchipeventinfo.MutoNum[2]);
			ChatTargetSend(pEventObj, msg, lpObj->m_Index);
		}
	}
	else
	{
		if( pEventObj )
		{
			char msg[256];

			wsprintf(msg, "등록된 행운의 숫자가 없습니다");
			ChatTargetSend(pEventObj, msg, lpObj->m_Index);
		}
		eventchipeventinfo.MutoNum[0] = -1;
		eventchipeventinfo.MutoNum[1] = -1;
		eventchipeventinfo.MutoNum[2] = -1;
	}
}

// 0.96.40 (0x004392A0, 0x02): result of registering an EventChip. Result.Type is not written
// (whatever is on the stack goes out), as in the binary.
void EGResultRegEventChip(LPBYTE aRecv)
{
	LPPMSG_ANS_REGISTER_EVENTCHIP lpMsg = (LPPMSG_ANS_REGISTER_EVENTCHIP)aRecv;
	PMSG_REGEVENTCHIP_RESULT	Result;

	PHeadSetB((LPBYTE)&Result, 0x95, sizeof(Result));

	// SECURITY FIX N8 (2026-12-03): iINDEX came unchecked from the Event Server; only the pending item is deleted
	if( lpMsg->iINDEX < 0 || lpMsg->iINDEX > MAX_OBJECT-1 ) return;
	LPOBJECTSTRUCT lpObj = &gObj[lpMsg->iINDEX];
	int aIndex = lpMsg->iINDEX;
	BOOL bItemOk = EventChipPendingTake(aIndex, lpMsg->Pos, lpMsg->szUID);
	if( gObjIsConnectedGP(aIndex) == FALSE ) return;

	if( lpMsg->bSUCCESS == 0 || bItemOk == FALSE )
	{
		Result.ChipCount = -1;
		LogAddTD("[EventChip] [%s][%s] RegEventServer Fail (RegEventchip) %d", lpObj->AccountID, lpObj->Name, lpMsg->Pos);
	}
	else
	{
		Result.ChipCount = lpMsg->nEVENT_CHIPS;
		gObjInventoryDeleteItem(aIndex, lpMsg->Pos);
		GCInventoryItemDeleteSend(aIndex, lpMsg->Pos, 1);
		LogAddTD("[EventChip] [%s][%s] Delete EventChip (%d)", lpObj->AccountID, lpObj->Name, lpMsg->Pos);
	}

	DataSend(aIndex, (LPBYTE)&Result, Result.h.size);
	lpObj->UseEventServer = 0;
}

// 0.96.40 (0x004393E0, 0x03): Muto number registered. Checks the 10 Renas again and deletes them.
void EGRecvRegMutoNum(LPBYTE aRecv)
{
	LPPMSG_ANS_REGISTER_MUTONUM lpMsg = (LPPMSG_ANS_REGISTER_MUTONUM)aRecv;
	LPOBJECTSTRUCT lpObj = &gObj[lpMsg->iINDEX];
	int aIndex = lpMsg->iINDEX;

	PMSG_GETMUTONUMBER_RESULT	Result;

	PHeadSetB((LPBYTE)&Result, 0x96, sizeof(Result));

	if( !gObjFind10EventChip(aIndex) )
	{
		Result.MutoNum[0] = -1;
		Result.MutoNum[1] = 0;
		Result.MutoNum[2] = 0;
		DataSend(aIndex, (LPBYTE)&Result, Result.h.size);
		lpObj->UseEventServer = 0;
		return;
	}

	gObjDelete10EventChip(aIndex);

	Result.MutoNum[0] = lpMsg->iMUTO_NUM / 1000000;
	Result.MutoNum[1] = lpMsg->iMUTO_NUM / 1000 - (lpMsg->iMUTO_NUM / 1000000) * 1000;
	Result.MutoNum[2] = lpMsg->iMUTO_NUM % 1000;
	lpObj->MutoNumber = lpMsg->iMUTO_NUM;
	LogAddTD("[EventChip] [%s][%s] Make MutoNumber %d,%d,%d", lpObj->AccountID, lpObj->Name, Result.MutoNum[0], Result.MutoNum[1], Result.MutoNum[2]);
	DataSend(aIndex, (LPBYTE)&Result, Result.h.size);
	lpObj->UseEventServer = 0;
}

// 0.96.40 (0x00439580, 0x04): Rena for zen exchange, 3,000 per EventChip. Result.Type is not
// written, as in the binary.
void EGRecvChangeRena(LPBYTE aRecv)
{
	LPPMSG_ANS_RESET_EVENTCHIP lpMsg = (LPPMSG_ANS_RESET_EVENTCHIP)aRecv;
	PMSG_REGEVENTCHIP_RESULT	Result;

	PHeadSetB((LPBYTE)&Result, 0x95, sizeof(Result));

	LPOBJECTSTRUCT lpObj = &gObj[lpMsg->iINDEX];
	int aIndex = lpMsg->iINDEX;

	if( lpMsg->bSUCCESS )
	{
		lpObj->Money = gObjMoneyAddCapped(lpObj->Money, (__int64)lpObj->EventChipCount * 3000);	// SECURITY FIX (2026-12-02): capped, int zen used to wrap to negative
		GCMoneySend(aIndex, lpObj->Money);
		LogAddTD("[EventChip] [%s][%s] ChangeRena AddMoney(%d)", lpObj->AccountID, lpObj->Name, lpObj->EventChipCount * 3000);
	}
	else
	{
		LogAddTD("[EventChip] [%s][%s] ChangeRena Fail", lpObj->AccountID, lpObj->Name);
	}

	Result.ChipCount = 0;
	lpObj->EventChipCount = 0;
	DataSend(aIndex, (LPBYTE)&Result, Result.h.size);
	lpObj->UseEventServer = 0;
}

// 0.96.40 (0x004396D0, 0x05): how many Stones the account has (reply to the EventChip NPC). MutoNum
// of 0x94 is not written; ChatTargetSend goes without testing pEventObj and UseEventServer is not reset,
// as in the binary.
void EGRecvStoneInfo(LPBYTE aRecv)
{
	LPPMSG_ANS_VIEW_STONES lpMsg = (LPPMSG_ANS_VIEW_STONES)aRecv;
	LPOBJECTSTRUCT lpObj = &gObj[lpMsg->iINDEX];

	PMSG_EVENTCHIPINFO	Result;

	PHeadSetB((LPBYTE)&Result, 0x94, sizeof(Result));

	if( lpMsg->bSUCCESS )
		lpObj->EventChipCount = (WORD)lpMsg->iStoneCount;
	else
		lpObj->EventChipCount = -1;

	lpObj->MutoNumber = 0;
	Result.Type = 1;
	Result.ChipCount = (WORD)lpMsg->iStoneCount;
	DataSend(lpObj->m_Index, (LPBYTE)&Result, Result.h.size);

	char msg[128];

	wsprintf(msg, lMsg.Get(1177), (WORD)Result.ChipCount);
	ChatTargetSend(pEventObj, msg, lpObj->m_Index);
}

// 0.96.40 (0x004397F0, 0x06): result of registering a Stone. Result.Type is not written,
// as in the binary.
void EGRecvRegStone(LPBYTE aRecv)
{
	LPPMSG_ANS_REGISTER_STONES lpMsg = (LPPMSG_ANS_REGISTER_STONES)aRecv;
	PMSG_REGEVENTCHIP_RESULT	Result;

	PHeadSetB((LPBYTE)&Result, 0x95, sizeof(Result));

	// SECURITY FIX N8 (2026-12-03): iINDEX came unchecked from the Event Server; only the pending item is deleted
	if( lpMsg->iINDEX < 0 || lpMsg->iINDEX > MAX_OBJECT-1 ) return;
	LPOBJECTSTRUCT lpObj = &gObj[lpMsg->iINDEX];
	int aIndex = lpMsg->iINDEX;
	BOOL bItemOk = EventChipPendingTake(aIndex, lpMsg->iPosition, lpMsg->szUID);
	if( gObjIsConnectedGP(aIndex) == FALSE ) return;

	if( lpMsg->bSUCCESS && bItemOk )
	{
		Result.ChipCount = (short)lpMsg->iStoneCount;
		gObjInventoryDeleteItem(aIndex, lpMsg->iPosition);
		GCInventoryItemDeleteSend(aIndex, lpMsg->iPosition, 1);
		LogAddTD("[Stone] [%s][%s] Delete Stones", lpObj->AccountID, lpObj->Name);
	}
	else
	{
		Result.ChipCount = -1;
		LogAddTD("[Stone] [%s][%s] RegEventServer Fail (Stones : %d)", lpObj->AccountID, lpObj->Name, lpMsg->iStoneCount);
	}

	DataSend(aIndex, (LPBYTE)&Result, Result.h.size);
	lpObj->UseEventServer = 0;
}

// 0.96.40 (0x00439920, 0x07): result of the Stone deduction. Empty in the binary.
void EGRecvDeleteStone(LPBYTE aRecv)
{
}
