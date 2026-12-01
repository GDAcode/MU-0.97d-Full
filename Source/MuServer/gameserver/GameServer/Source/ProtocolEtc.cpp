//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLETC.CPP
// T19: stubs of the 0.96.40 dispatch scaffold. Implemented: ping and server transfer (T53).
//----------------------------------------------------------------------------
#include "stdafx.h"
#include "..\\Include\\Prodef.h"
#include "User.h"
#include "Protocol.h"
#include "DSProtocol.h"
#include "Gamemain.h"
#include "GameServer.h"
#include "wsJoinServerCli.h"
#include "DBSockMng.h"
#include "..\\Common\\winutil.h"

// 0xCF to the DataServer (16 bytes): account at +0x03, index at +0x0E.
typedef struct
{
	PBMSG_HEAD	h;
	char		Account[MAX_IDSTRING];
	short		Number;
} SDHP_CHARACTER_TRANSFER, *LPSDHP_CHARACTER_TRANSFER;
static_assert(sizeof(SDHP_CHARACTER_TRANSFER) == 0x10, "SDHP_CHARACTER_TRANSFER");

// 0xCF from the DataServer: index at +0x0E, result at +0x10.
typedef struct
{
	PBMSG_HEAD	h;
	char		Account[MAX_IDSTRING];
	short		Number;
	BYTE		Result;
} SDHP_CHARACTER_TRANSFER_RESULT, *LPSDHP_CHARACTER_TRANSFER_RESULT;

// 0.96.40 (0x00429F50, 0x71): ping reply. The binary has nothing that sends 0x71 nor that
// writes iPingTime (+0x48): the handler only logs the difference.
void GCPingSendRecv(LPBYTE aRecv, int aIndex)
{
	int PingTime = GetTickCount() - gObj[aIndex].iPingTime;
	LogAdd("[%s][%s] Ping = %d ms", gObj[aIndex].AccountID, gObj[aIndex].Name, PingTime);
}

// 0.96.40 (0x0042B130, 0x99): server transfer request (CharTransfer). Without the guild check.
void CGReqMoveOtherServer(LPBYTE aRecv, int aIndex)
{
	if( !gEnableServerDivision )
		return;

	if( gObjIsConnectedGP(aIndex) == FALSE )
	{
		LogAddC(LOGC_RED, "error-L3 [%s][%d]", __FILE__, __LINE__);
		return;
	}

	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	if( lpObj->m_MoveOtherServer )
		return;

	lpObj->m_MoveOtherServer = TRUE;

	PMSG_DEFRESULT pResult;
	PHeadSetB((LPBYTE)&pResult, 0x99, sizeof(pResult));

	// 0x99 has only the document number, at +0x03
	if( gObjJoominCheck(aIndex, (char*)(aRecv+3)) == FALSE )
	{
		pResult.result = 0x00;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		lpObj->m_MoveOtherServer = FALSE;
		LogAddTD("[CharTrasfer] Fail (JoominNumber) [%s][%s]", lpObj->AccountID, lpObj->Name);
		GCServerMsgStringSend("문제 발생시 change@webzen.co.kr로 문의해 주시기바랍니다", lpObj->m_Index, 1);
		return;
	}

	GJSetCharacterInfo(lpObj, lpObj->m_Index);

	SDHP_CHARACTER_TRANSFER pCharTransfer;
	PHeadSetB((LPBYTE)&pCharTransfer, 0xCF, sizeof(pCharTransfer));
	pCharTransfer.Number = (short)aIndex;
	memcpy(pCharTransfer.Account, lpObj->AccountID, MAX_IDSTRING);

	cDBSMng.Send((char*)&pCharTransfer, sizeof(pCharTransfer));
	LogAddTD("[CharTrasfer] Request Character Trasfer [%s][%s]", lpObj->AccountID, lpObj->Name);
}

// 0.96.40 (0x00412CA0, DataServer 0xCF): server transfer result.
void DGMoveOtherServer(LPBYTE aRecv)
{
	LPSDHP_CHARACTER_TRANSFER_RESULT lpMsg = (LPSDHP_CHARACTER_TRANSFER_RESULT)aRecv;

	if( gObjIsConnectedGP(lpMsg->Number) == FALSE )
	{
		LogAddC(LOGC_RED, "error-L3 [%s][%d]", __FILE__, __LINE__);
		return;
	}

	LPOBJECTSTRUCT lpObj = &gObj[lpMsg->Number];

	if( lpMsg->Result != 0 )
	{
		PMSG_DEFRESULT pResult;
		PHeadSetB((LPBYTE)&pResult, 0x99, sizeof(pResult));
		pResult.result = 0x01;
		DataSend(lpMsg->Number, (LPBYTE)&pResult, pResult.h.size);

		LogAddTD("[CharTrasfer] Fail [%s][%s] (%d)", lpObj->AccountID, lpObj->Name, lpMsg->Result);
		lpObj->m_MoveOtherServer = FALSE;
		GCServerMsgStringSend("문제 발생시 change@webzen.co.kr로 문의해 주시기바랍니다", lpObj->m_Index, 1);
		return;
	}

	LogAddTD("[CharTrasfer] Success [%s][%s] (%d)", lpObj->AccountID, lpObj->Name, lpMsg->Result);

	GCServerMsgStringSend("접속이 종료됩니다.", lpObj->m_Index, 1);
	GCServerMsgStringSend("분할 서버로 접속해주시기 바랍니다.", lpObj->m_Index, 1);

	GJSetCharacterInfo(lpObj, lpObj->m_Index);

	lpObj->LoadWareHouseInfo = FALSE;

	gObjCloseSet(lpObj->m_Index, CL_SERVERLIST);
	lpObj->m_MoveOtherServer = FALSE;
}
