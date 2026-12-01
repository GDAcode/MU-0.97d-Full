#include "GInclude.h"
#include "Main.h"
#include "TDbManager.h"

#include "TServerManager.h"

//---------------------------------------------------------------------------------------------------------------------------------------------------------------------------

void RSProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize)
{

/*
00406B37   . 68 88144400    PUSH RankingS.00441488                   ; |Format = "EXEC SP_POINT_ACCUMULATION '%d', '%d', '%s', '%s', '%d', '%d'"

00406E5A   . 68 30154400    PUSH RankingS.00441530                   ; /Format = "EXEC SP_RANKING"

00402CD8  |. 807D F0 01     CMP BYTE PTR SS:[EBP-10],1
00402CDC  |. 74 08          JE SHORT RankingS.00402CE6
00402CDE  |. 807D F0 02     CMP BYTE PTR SS:[EBP-10],2
00402CE2  |. 74 1A          JE SHORT RankingS.00402CFE
*/

	g_Log.SetStatusText(g_Colors.White(), g_Colors.GreenYellow(), "%s ON_GO", MAIN_PROJECT_NAME);
	// ----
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
		/*
		case 0x0B:
		{
			EGReqBloodCastleEnterCount(aIndex, (PMSG_REQ_BLOODCASTLE_ENTERCOUNT *)aRecv);
		}
		break;
		*/
		default:
#ifdef DEBUG
			g_Log.LogAdd(g_Colors.Red(), "[RS_ProtocolCore] :: unknown packet Head(%02X) Size(%d)", HeadCode, iSize);
			g_Log.LogPacket_XS(g_Colors.Red(), "RS_ProtocolCore", aRecv);
#endif
			return;
	}
	// ----
	g_Log.SetStatusText(g_Colors.White(), g_Colors.SkyBlue(), "%s STATE_WAIT", MAIN_PROJECT_NAME);
}
//---------------------------------------------------------------------------------------------------------------------------------------------------------------------------

void DevilSqureScore(PMSG_ANS_EVENTUSERSCORE * lpMsg)
{
	g_ServerManager.OnMessage("[RSProtocol][DevilSqureScore] :: Server: %d-%d, Square: %d, Account: %s, Char: %s, Class: %d, Score: %d", 
		((lpMsg->ServerCode / 20) + 1), ((lpMsg->ServerCode % 20) + 1), lpMsg->SquareNum, lpMsg->AccountID, lpMsg->GameID, 
		lpMsg->Class, lpMsg->Score);
	// ----
	g_DbManager.ExecFormat("EXEC SP_POINT_ACCUMULATION '%d', '%d', '%s', '%s', '%d', '%d'",
		(lpMsg->ServerCode / 20 + 1), lpMsg->SquareNum, lpMsg->AccountID, lpMsg->GameID, lpMsg->Class, lpMsg->Score);
	// ----
	g_DbManager.Clear();
}
//---------------------------------------------------------------------------------------------------------------------------------------------------------------------------

void EGReqBloodCastleEnterCount(int aIndex,PMSG_REQ_BLOODCASTLE_ENTERCOUNT * lpMsg)
{
	PMSG_ANS_BLOODCASTLE_ENTERCOUNT pMsg = {0};
	// ----
	pMsg.h.c		= 0xC1;
	pMsg.h.headcode	= 0x0B;
	pMsg.h.size		= sizeof(pMsg);
	// ----
	memcpy(pMsg.AccountID, lpMsg->AccountID, sizeof(pMsg.AccountID));
	memcpy(pMsg.GameID, lpMsg->GameID, sizeof(pMsg.GameID));
	// ----
	pMsg.ServerCode = lpMsg->ServerCode;
	pMsg.iObjIndex	= lpMsg->iObjIndex;
	// ----
	if(g_DbManager.ExecFormat("EXEC SP_LEFT_ENTERCOUNT_BC '%s', '%s', '%d'", lpMsg->AccountID, lpMsg->GameID, lpMsg->ServerCode) == true)
	{
		pMsg.iLeftCount = g_DbManager.GetInt("LeftEnterCount");
	}
	else
	{
		pMsg.iLeftCount = -1;
	}
	// ----
	g_DbManager.Clear();
	// ----
	g_ServerManager.DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg));
}
//---------------------------------------------------------------------------------------------------------------------------------------------------------------------------

void BloodCastleScore_5TH(PMSG_ANS_BLOODCASTLESCORE_5TH * lpMsg)
{
	g_ServerManager.OnMessage("[RSProtocol][BloodCastleScore_5TH] :: SERVER:%d-%d, BRIDGE:%d, ACCNT:%s, CHAR:%s, CLASS:%d, SCORE:%d, LEFTTIME:%d, ALIVEPARTY:%d",
		lpMsg->ServerCode / 20 + 1,lpMsg->ServerCode % 20 + 1,lpMsg->BridgeNum,lpMsg->AccountID,lpMsg->GameID,lpMsg->Class,lpMsg->Score,lpMsg->iLeftTime,lpMsg->iAlivePartyCount);
	// ----
	g_DbManager.ExecFormat("EXEC SP_POINT_ACCM_BC_5TH '%d', '%d', '%s', '%s', '%d', '%d', '%d', '%d'",
		(lpMsg->ServerCode / 20 + 1), lpMsg->BridgeNum, lpMsg->AccountID, lpMsg->GameID, lpMsg->Class, 
		lpMsg->Score, lpMsg->iLeftTime, lpMsg->iAlivePartyCount);
	// ----
	g_DbManager.Clear();
}
//---------------------------------------------------------------------------------------------------------------------------------------------------------------------------

void RankUpdate()
{
	g_ServerManager.OnMessage("[RSProtocol][RankUpdate] :: update");
	// ----
	g_DbManager.Exec("EXEC SP_RANKING");
}
//---------------------------------------------------------------------------------------------------------------------------------------------------------------------------