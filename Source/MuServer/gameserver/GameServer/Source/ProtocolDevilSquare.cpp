//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLDEVILSQUARE.CPP
// 0.96.40 (T46): client requests for Devil Square. Body from S5.4, checked against the binary.
//----------------------------------------------------------------------------
#include "stdafx.h"
#include "..\\Include\\Prodef.h"
#include "User.h"
#include "Protocol.h"
#include "DSProtocol.h"
#include "Gamemain.h"
#include "DevilSquare.h"
#include "BloodCastle.h"

// 0.96.40 (0x0047C940): looks for the invitation (14,19) in the inventory. In the binary it is in user.cpp.
BOOL gUserFindDevilSquareInvitation(int aIndex)
{
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	for(int  n=0; n<MAX_INVENTORY; n++)
	{
		if( lpObj->pInventory[n].IsItem() == TRUE )
		{
			if( lpObj->pInventory[n].m_Type == MAKE_ITEMNUM(14, 19) )
			{
				return TRUE;
			}
		}
	}
	return FALSE;
}

// 0.96.40 (0x00429390, 0x90): request to enter Devil Square. Results: 1 wrong invitation,
// 2 outside entry time, 3 level above the square, 4 level below, 5 square full; 0 entered.
// Squares by level (MG counts (level+1)/2*3): 1st from 10 to 99, 2nd from 100 to 179, 3rd from 180 to 249,
// 4th from 250 up; gates 58 to 61.
void GCReqmoveDevilSquare(LPBYTE aRecv, int aIndex)
{
	LPPMSG_REQ_MOVEDEVILSQUARE lpMsg = (LPPMSG_REQ_MOVEDEVILSQUARE)aRecv;

	if( aIndex < 0  || aIndex > MAX_OBJECT-1 )
	{
		LogAdd("return %s %d", __FILE__, __LINE__);
		return;
	}

	BYTE cSquareNumber = lpMsg->SquareNumber;
	BYTE cInvitationItemPos = lpMsg->InvitationItemPos-12;

	PMSG_RESULT_MOVEDEVILSQUARE pResult;
	PHeadSetB((LPBYTE)&pResult, 0x90, sizeof(pResult));
	pResult.Result = 0;

	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	// SECURITY FIX (2026-12-03): not with trade, vault or chaos box open: m_IfState is zeroed on entry and
	// they would be left without their save/undo (audit N3). The client comes here from the event NPC.
	if( lpObj->m_IfState.use && (lpObj->m_IfState.type == I_TRADE || lpObj->m_IfState.type == I_WAREHOUSE || lpObj->m_IfState.type == I_CHAOSBOX) )
	{
		return;
	}

	LogAddTD("[DevilSquare] [%s][%s] Request Move DevilSquare [%d][%d][%d]",
		   lpObj->AccountID, lpObj->Name, lpObj->Class, lpObj->Level, cSquareNumber+1);

	if( !CHECK_LIMIT(cInvitationItemPos, MAX_INVENTORY) )
	{	// 아이템이 없음
		pResult.Result = 1;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		LogAddTD("[DevilSquare] [%s][%s] Move DevilSquare Fail [%d][%d][%d]",
			   lpObj->AccountID, lpObj->Name, lpObj->Class, lpObj->Level, cSquareNumber+1);
		return;
	}

	if( !CHECK_LIMIT(cSquareNumber, MAX_DEVILSQUARE) )
	{	// 광장 번호가 잘못되었음
		pResult.Result = 1;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		LogAddTD("[DevilSquare] [%s][%s] Move DevilSquare Fail [%d][%d][%d]",
			   lpObj->AccountID, lpObj->Name, lpObj->Class, lpObj->Level, cSquareNumber+1);
		return;
	}

	if( g_DevilSquare.GetState() != DevilSquare_OPEN )
	{	// 현재 들어 갈수 있는 시간이 아니다
		pResult.Result = 2;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		LogAddTD("[DevilSquare] [%s][%s] Move DevilSquare Fail [%d][%d][%d]",
			   lpObj->AccountID, lpObj->Name, lpObj->Class, lpObj->Level, cSquareNumber+1);
		return;
	}

	if( g_DevilSquare.m_DevilSquareGround[cSquareNumber].GetObjCount() >= MAX_DEVILSQUARE_OBJCOUNT )
	{	// 광장 제한 인원수가 넘었다
		pResult.Result = 5;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		LogAddTD("[DevilSquare] [%s][%s] Move DevilSquare Fail [%d][%d][%d]",
			   lpObj->AccountID, lpObj->Name, lpObj->Class, lpObj->Level, cSquareNumber+1);
		return;
	}

	CItem* sitem = &lpObj->pInventory[cInvitationItemPos];
	if( sitem->m_Type != MAKE_ITEMNUM(14, 19) )
	{	// 아이템이 없음
		pResult.Result = 1;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		LogAddTD("[DevilSquare] [%s][%s] Move DevilSquare Fail [%d][%d][%d]",
			   lpObj->AccountID, lpObj->Name, lpObj->Class, lpObj->Level, cSquareNumber+1);
		return;
	}

	int	ItemLevel = sitem->m_Level;

	int level = lpObj->Level;
	if( lpObj->Class == CLASS_MAGUMSA )
	{	// 마검사는 레벨을 3/2으로 늘린다
		level = (((level+1)/2)*3);
	}

	if( ItemLevel != 0 )
	{
		if( ItemLevel != cSquareNumber+1 )
		{	// 초대권이 레벨이 있을때는 광장 번호와 비교 해야 된다
			pResult.Result = 1;
			DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			LogAddTD("[DevilSquare] [%s][%s] Move DevilSquare Invitation LevelError [%d][%d][%d][%d]",
				   lpObj->AccountID, lpObj->Name, lpObj->Class, lpObj->Level, cSquareNumber+1, ItemLevel);
			return;
		}
	}

	BOOL bEnterCheck = 0;	// 0이면 입장가능 1이면 자신의 레벨보다 낮은 곳에 갈려고 할때
							// 2면 자신의 레벨보다 높은 곳에 갈려고 할때
	BYTE movegateindex = 61;

	if( cSquareNumber == 0 )
	{	// 1광장
		if( level >= 100 )
		{
			bEnterCheck = 1;
		}
		if( level < 10 )
		{
			bEnterCheck = 2;
		}
		movegateindex = 58;
	}
	else if( cSquareNumber == 1 )
	{	// 2광장
		if( level >= 180 )
		{
			bEnterCheck = 1;
		}
		else if( level < 100 )
		{
			bEnterCheck = 2;
		}
		movegateindex = 59;
	}
	else if( cSquareNumber == 2 )
	{	// 3광장
		if( level >= 250 )
		{
			bEnterCheck = 1;
		}
		else if( level < 180 )
		{
			bEnterCheck = 2;
		}
		movegateindex = 60;
	}
	else
	{
		if( level < 250 )
		{	// 250 작으면.. 하위레벨은 한단계 위만 가능하다
			bEnterCheck = 2;
		}
	}

	if( bEnterCheck == 1)
	{
		pResult.Result = 3;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		LogAddTD("[DevilSquare] [%s][%s] Move DevilSquare Fail [%d][%d][%d][%d]",
			   lpObj->AccountID, lpObj->Name, lpObj->Class, lpObj->Level, cSquareNumber, ItemLevel);
		return;
	}
	else if( bEnterCheck == 2)
	{
		pResult.Result = 4;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		LogAddTD("[DevilSquare] [%s][%s] Move DevilSquare Fail [%d][%d][%d][%d]",
			   lpObj->AccountID, lpObj->Name, lpObj->Class, lpObj->Level, cSquareNumber, ItemLevel);
		return;
	}

	// 0.96.40: the invitation leaves the inventory before the log line, which therefore shows the name of
	// an item already deleted.
	gObjInventoryDeleteItem(aIndex, cInvitationItemPos);
	GCInventoryItemDeleteSend(aIndex, cInvitationItemPos, 1);
	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);

	LogAddTD("[DevilSquare] [%s][%s] Move DevilSquare success [%d][%d] RemoveItem[%s][%d][%d]",
		   lpObj->AccountID, lpObj->Name, lpObj->Level, cSquareNumber,
		   lpObj->pInventory[cInvitationItemPos].GetName(), cInvitationItemPos, ItemLevel);

	lpObj->m_nEventExp = 0;
	lpObj->m_nEventScore = 0;
	lpObj->m_nEventMoney = 0;
	lpObj->m_bDevilSquareIndex = movegateindex-58;
	lpObj->m_bDevilSquareAuth  = TRUE;

	lpObj->m_IfState.state = 0;
	lpObj->m_IfState.type  = 0;
	lpObj->m_IfState.use   = 0;

	gObjMoveGate(lpObj->m_Index, movegateindex);

	g_DevilSquare.m_DevilSquareGround[cSquareNumber].IncObjCount();
}

// 0.96.40 (0x00429C10, 0x91): request for the time left until opening. Type 1, Devil Square: closed,
// the minutes left; at entry time, 0; in game, what is left plus the closed time.
// Type 2, Blood Castle (the bridge comes from the cloak level): with the entry open, 0; otherwise the minutes
// from GetRemainTime.
void GCReqDevilSquareRemainTime(LPBYTE aRecv, int aIndex)
{
	LPPMSG_REQ_DEVILSQUARE_REMAINTIME lpMsg = (LPPMSG_REQ_DEVILSQUARE_REMAINTIME)aRecv;

	PMSG_RESULT_DEVILSQUARE_REMAINTIME	pResult;
	PHeadSetB((LPBYTE)&pResult, 0x91, sizeof(pResult));

	pResult.hEventType = 0;
	pResult.RemainTime = 0;

	switch( lpMsg->hEventType )
	{
	case 1 :	// 데빌스퀘어
		{
			pResult.hEventType = 1;

			if( g_DevilSquare.GetState() == DevilSquare_CLOSE )
			{
				pResult.RemainTime = g_DevilSquare.GetRemainTime();
			}
			else if( g_DevilSquare.GetState() == DevilSquare_OPEN )
			{
				pResult.RemainTime = 0;
			}
			else
			{
				pResult.RemainTime = g_DevilSquare.GetRemainTime()+g_DevilSquare.m_iCloseTime;
			}
		}
		break;

	case 2 :	// 블러드 캐슬
		{
			pResult.hEventType = 2;

			if( g_BloodCastle.GetCurrentState(lpMsg->btItemLevel-1) == BLOODCASTLE_STATE_CLOSED )
			{
				if( g_BloodCastle.CheckCanEnter(lpMsg->btItemLevel-1) )
				{
					pResult.RemainTime = 0;
				}
				else
				{
					pResult.RemainTime = g_BloodCastle.GetRemainTime(lpMsg->btItemLevel-1);
				}
			}
			else
			{
				pResult.RemainTime = g_BloodCastle.GetRemainTime(lpMsg->btItemLevel-1);
			}
		}
		break;
	}

	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
}
