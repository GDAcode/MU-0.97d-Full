#include "GInclude.h"
#include "Main.h"
#include "TDbManager.h"
#include "TRSManager.h"
#include "RSProtocol.h"

//-------------------------------------------------------------------------------------------------------------------------------------------
// RankingServer protocol (the same as "RankingServer Source/Sources/RSProtocol.cpp"), with the
// module's own database connection (g_RSDbManager): the DataServer's has no lock and cannot
// be shared with another port.
//-------------------------------------------------------------------------------------------------------------------------------------------

void RSProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize)
{
	switch ( HeadCode )
	{
		case 0x01:
		{
			DevilSqureScore((PMSG_ANS_EVENTUSERSCORE *)aRecv);
		}
		break;

		case 0x02:
		{
			RankUpdate();
		}
		break;

		case 0x03:
		{
			// Keep-alive of the GameServer (CDevilSquare::SendLiveCall, C1 03 03, every ~65 s): nothing to do.
			// The original RankingServer also ignored it; without this case it fell into "unknown packet".
		}
		break;

		default:
#ifdef DEBUG
			g_Log.LogAdd(g_Colors.Red(), "[RS_ProtocolCore] :: unknown packet Head(%02X) Size(%d)", HeadCode, iSize);
			g_Log.LogPacket_XS(g_Colors.Red(), "RS_ProtocolCore", aRecv);
#endif
			return;
	}
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void DevilSqureScore(PMSG_ANS_EVENTUSERSCORE * lpMsg)
{
	g_RSManager.OnMessage("[RSProtocol][DevilSqureScore] :: Server: %d-%d, Square: %d, Account: %s, Char: %s, Class: %d, Score: %d",
		((lpMsg->ServerCode / 20) + 1), ((lpMsg->ServerCode % 20) + 1), lpMsg->SquareNum, lpMsg->AccountID, lpMsg->GameID,
		lpMsg->Class, lpMsg->Score);
	// ----
	g_RSDbManager.ExecFormat("EXEC SP_POINT_ACCUMULATION '%d', '%d', '%s', '%s', '%d', '%d'",
		(lpMsg->ServerCode / 20 + 1), lpMsg->SquareNum, lpMsg->AccountID, lpMsg->GameID, lpMsg->Class, lpMsg->Score);
	// ----
	g_RSDbManager.Clear();
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void RankUpdate()
{
	g_RSManager.OnMessage("[RSProtocol][RankUpdate] :: update");
	// ----
	g_RSDbManager.Exec("EXEC SP_RANKING");
}
//-------------------------------------------------------------------------------------------------------------------------------------------
