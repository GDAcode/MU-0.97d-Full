//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLBLOODCASTLE.CPP
// T19: stubs do andaime de despacho do 0.96.40. Blood Castle (T47).
//----------------------------------------------------------------------------
#include "stdafx.h"
#include "..\\Include\\Prodef.h"
#include "User.h"
#include "Protocol.h"
#include "DSProtocol.h"
#include "BloodCastle.h"

// 0.96.40 (0x0042AC40, 0x9A): request to enter Blood Castle.
// Results: 1 wrong cloak, 2 outside entry time, 3 level above the bridge, 4 level below,
// 5 bridge full; 0 entered. Short version, from before S5.4: no PK, no entry count and no
// check whether the window is open. The bridge number in the packet only serves to know whether the entry
// is open; the cloak level (13,18) decides the bridge. With the right level result 0 goes out
// before looking for a slot, and again after; if there is no slot the client gets 0 and then 5.
void CGRequestEnterBloodCastle(LPBYTE aRecv, int iIndex)
{
	LPPMSG_REQ_MOVEBLOODCASTLE lpMsg = (LPPMSG_REQ_MOVEBLOODCASTLE)aRecv;

	if(!CHECK_LIMIT( iIndex, MAX_OBJECT ) )
	{
		LogAdd("return %s %d", __FILE__, __LINE__);
		return;
	}

	BYTE btBridgeNumber = lpMsg->iBridgeNumber-1;
	BYTE btInvisibleCourtItemPos = lpMsg->iItemPos;
	// SECURITY FIX (2026-12-02): the position comes from the packet (0-255) and indexed pInventory[76].
	if( btInvisibleCourtItemPos >= MAX_INVENTORY )
	{
		return;
	}
	// SECURITY FIX (2026-12-03): not with trade, vault or chaos box open: m_IfState is zeroed on entry and
	// they would be left without their save/undo (audit N3). The client comes here from the event NPC.
	if( gObj[iIndex].m_IfState.use && (gObj[iIndex].m_IfState.type == I_TRADE || gObj[iIndex].m_IfState.type == I_WAREHOUSE || gObj[iIndex].m_IfState.type == I_CHAOSBOX) )
	{
		return;
	}

	INT  iITEM_LEVEL = 0;

	PMSG_RESULT_MOVEBLOODCASTLE pResult;
	PHeadSetB((LPBYTE)&pResult, 0x9A, sizeof(pResult));
	pResult.Result = 0;

	if( (gObj[iIndex].Type != OBJTYPE_CHARACTER) || (gObj[iIndex].Connected <= 2) )
		return;

	if( !g_BloodCastle.CheckCanEnter(btBridgeNumber) )
	{	// 현재 들어 갈수 있는 시간이 아니다
		pResult.Result = 2;
		DataSend(iIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if( gObj[iIndex].pInventory[btInvisibleCourtItemPos].IsItem() == TRUE )
	{
		if( gObj[iIndex].pInventory[btInvisibleCourtItemPos].m_Type == MAKE_ITEMNUM(13, 18) )
		{
			iITEM_LEVEL = gObj[iIndex].pInventory[btInvisibleCourtItemPos].m_Level;
			if( !CHECK_LIMIT(iITEM_LEVEL, 8) )
			{
				pResult.Result = 1;
				DataSend(iIndex, (LPBYTE)&pResult, pResult.h.size);
				return;
			}
		}
		else
		{
			pResult.Result = 1;
			DataSend(iIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}
	}
	else
	{
		pResult.Result = 1;
		DataSend(iIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	// SECURITY FIX N21 (2026-12-03): the cloak level picks the bridge (iITEM_LEVEL-1). Level 0 or 7 read
	// g_sttBLOODCASTLE_LEVEL[-1]/[6] in CheckEnterLevel, and the entry window was checked on the bridge
	// number sent by the client, not on the bridge really entered.
	if( iITEM_LEVEL < 1 || iITEM_LEVEL > MAX_BLOODCASTLE_BRIDGE_COUNT )
	{
		pResult.Result = 1;
		DataSend(iIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
	if( !g_BloodCastle.CheckCanEnter(iITEM_LEVEL-1) )
	{
		pResult.Result = 2;
		DataSend(iIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	INT iRESULT = g_BloodCastle.CheckEnterLevel(iIndex, iITEM_LEVEL);
	if( iRESULT == 0 )
	{
		pResult.Result = 0;
		DataSend(iIndex, (LPBYTE)&pResult, pResult.h.size);
	}
	else if( iRESULT == -1 )
	{
		pResult.Result = 4;
		DataSend(iIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
	else if( iRESULT == 1 )
	{
		pResult.Result = 3;
		DataSend(iIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
	else
	{
		return;
	}

	INT iBC_INDEX = g_BloodCastle.EnterUserBridge(iITEM_LEVEL-1, iIndex);
	if( iBC_INDEX == -1 )
	{
		pResult.Result = 5;
		DataSend(iIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	gObjInventoryDeleteItem(iIndex, btInvisibleCourtItemPos);
	GCInventoryItemDeleteSend(iIndex, btInvisibleCourtItemPos, 1);
	DataSend(iIndex, (LPBYTE)&pResult, pResult.h.size);

	gObj[iIndex].m_cBloodCastleIndex	= iITEM_LEVEL-1;
	gObj[iIndex].m_cBloodCastleSubIndex	= iBC_INDEX;
	gObj[iIndex].m_iBloodCastleEXP		= 0;

	gObj[iIndex].m_IfState.state	= 0;
	gObj[iIndex].m_IfState.type		= 0;
	gObj[iIndex].m_IfState.use		= 0;

	g_BloodCastle.SearchUserDeleteQuestItem(iIndex);

	char szTemp[256];
	wsprintf(szTemp, lMsg.Get(1171), iITEM_LEVEL);
	GCServerMsgStringSend(szTemp, iIndex, 1);

	gObjMoveGate(iIndex, iITEM_LEVEL+(GATE_BLOODCASTLE_1-1));

	LogAddTD("[Blood Castle] (%d) (Account:%s, Name:%s) Entered Blood Castle", iITEM_LEVEL, gObj[iIndex].AccountID, gObj[iIndex].Name);
}
