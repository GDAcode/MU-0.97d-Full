#include "GInclude.h"
#include "Main.h"
#include "TDbManager.h"
#include "TESManager.h"
#include "ESProtocol.h"

//-------------------------------------------------------------------------------------------------------------------------------------------
// EventServer protocol inside the DataServer (#138). It is the "EventServer Source/Sources/
// ESProtocol.cpp" with the module's database connection (g_ESDbManager) and the port manager
// (g_ESManager). One fix: EGAnsDeleteStones passed only the account to a format that asks for the
// quantity and the account.
//-------------------------------------------------------------------------------------------------------------------------------------------

void ESProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize)
{

	/*
	Case 1 of switch 00402F9B
	00403543  "SELECT EventChips, Check_Code, MuttoNumber FROM T_MU2003_EVENT WHERE AccountID='%s'"

	Case 2 of switch 00402F9B
	00403713  "UPDATE T_MU2003_EVENT SET EventChips = EventChips + 1 WHERE AccountID = '%s'"

	Case 4 of switch 00402F9B
	00403AB3  "UPDATE T_MU2003_EVENT SET Check_Code = 2 WHERE AccountID = '%s'"

	Case 5 of switch 00402F9B
	004041E3  "SELECT StoneCount, Check_Code FROM T_BLOOD_CASTLE WHERE AccountID='%s'"

	Case 6 of switch 00402F9B
	004043CF  "UPDATE T_BLOOD_CASTLE SET StoneCount = StoneCount + 1 WHERE AccountID = '%s'"

	Case 7 of switch 00402F9B
	00404583  "SELECT StoneCount FROM T_BLOOD_CASTLE WHERE AccountID='%s'"

	Case 8 of switch 00402F9B
	00404F00  "EXEC SP_REG_SERIAL '%s', '%d', '%s', '%s', '%s'"

	Case 9 of switch 00402F9B
	00404753  "UPDATE T_BLOOD_CASTLE SET Check_Code = 2 WHERE AccountID = '%s'"

	Case 10 of switch 00402F9B
	004051C0  "EXEC SP_REG_RINGGIFT '%s', '%d'"

	Case 11 of switch 00402F9B
	004054C4  "SELECT FriendShipStoneCount, Check_Code FROM T_FRIENDSHIP_STONE WHERE AccountID='%s' and ServerCode = '%d' and CharName='%s'"

	Case 12 of switch 00402F9B
	004056CF  "EXEC SP_REG_FRIEND_STONE '%s', '%d', '%s'"

	Case 13 of switch 00402F9B
	004058C4  "SELECT FriendShipStoneCount FROM T_FRIENDSHIP_STONE WHERE AccountID='%s' and ServerCode = '%d' and CharName='%s'"

	Case 15 of switch 00402F9B
	00405AC2  "EXEC SP_REG_CC_OFFLINE_GIFT '%s', '%s', %d"

	Case 16 of switch 00402F9B
	00405CB2  "EXEC SP_REG_DL_OFFLINE_GIFT '%s', '%s', %d"
	*/

	switch (HeadCode)
	{
	case 0x01:
		EGAnsEventChipInfo(aIndex, (PMSG_REQ_VIEW_EC_MN *)aRecv);
		break;
	case 0x02:
		EGAnsRegEventChipInfo(aIndex, (PMSG_REQ_REGISTER_EVENTCHIP *)aRecv);
		break;
	case 0x04:
		EGAnsResetEventChip(aIndex, (PMSG_REQ_RESET_EVENTCHIP *)aRecv);
		break;
	case 0x05:
		EGAnsEventStoneInfo(aIndex, (PMSG_REQ_VIEW_EC_MN *)aRecv);
		break;
	case 0x06:
		EGAnsRegEventStoneInfo(aIndex, (PMSG_REQ_REGISTER_STONES *)aRecv);
		break;
	case 0x07:
		EGAnsDeleteStones(aIndex, (PMSG_REQ_DELETE_STONES *)aRecv);
		break;
	case 0x08:
		EGAns2AnivRegSerial(aIndex, (PMSG_REQ_2ANIV_SERIAL *)aRecv);
		break;
	case 0x09:
		EGAnsResetStoneInfo(aIndex, (PMSG_REQ_RESET_EVENTCHIP *)aRecv);
		break;
	case 0x10:
		EGAnsRegRingGift(aIndex, (PMSG_REQ_REG_RINGGIFT *)aRecv);
		break;
	case 0x15:
		EGAnsRegCCOfflineGift(aIndex, (PMSG_REQ_REG_CC_OFFLINE_GIFT *)aRecv);
		break;
	case 0x16:
		EGAnsRegDLOfflineGift(aIndex, (PMSG_REQ_REG_DL_OFFLINE_GIFT *)aRecv);
		break;
		/*
	case 0x17:
		EGAnsRegHTOfflineGift(aIndex, (PMSG_REQ_REG_HT_OFFLINE_GIFT *)aRecv);
		break;
		*/

	default:
#ifdef DEBUG
		g_Log.LogAdd(g_Colors.Red(), "[ES_ProtocolCore] :: unknown packet Head(%02X) Size(%d)", HeadCode, iSize);
		g_Log.LogPacket_XS(g_Colors.Red(), "ES_ProtocolCore", aRecv);
#endif
		return;
	}
	// ----
}

void EGAnsEventChipInfo(int aIndex,PMSG_REQ_VIEW_EC_MN * lpMsg)
{
	int test = SQL_NO_DATA;
	PMSG_ANS_VIEW_EC_MN pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0x01;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	memcpy(pMsg.szUID,lpMsg->szUID,sizeof(pMsg.szUID));
	pMsg.szUID[10] = 0;

	if(g_ESDbManager.ExecFormat("SELECT EventChips, Check_Code, MuttoNumber FROM T_MU2003_EVENT WHERE AccountID='%s'",lpMsg->szUID) == FALSE)
	{
		pMsg.bSUCCESS = FALSE;
	}
	else
	{
		if(g_ESDbManager.Fetch() != SQL_NO_DATA)
		{
			if(g_ESDbManager.GetInt("Check_Code") != 0)
			{
				pMsg.nEVENT_CHIPS = 0;
			}
			else
			{
				pMsg.nEVENT_CHIPS = (short)g_ESDbManager.GetInt("EventChips");
			}

			pMsg.iMUTO_NUM = g_ESDbManager.GetInt("MuttonNumber");
			pMsg.bSUCCESS = TRUE;
		}
		else
		{
			g_ESDbManager.Clear();
			if(g_ESDbManager.ExecFormat("INSERT INTO T_MU2003_EVENT (AccountID) VALUES ('%s')",pMsg.szUID) == FALSE)
			{
				pMsg.bSUCCESS = FALSE;
			}
			else
			{
				pMsg.nEVENT_CHIPS = 0;
				pMsg.iMUTO_NUM = 0;
				pMsg.bSUCCESS = TRUE;
			}
		}
	}

	g_ESDbManager.Clear();
	g_ESManager.DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg));
}

void EGAnsRegEventChipInfo(int aIndex,PMSG_REQ_REGISTER_EVENTCHIP * lpMsg)
{
	PMSG_ANS_REGISTER_EVENTCHIP pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0x02;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	pMsg.Pos = lpMsg->Pos;

	strcpy(pMsg.szUID,lpMsg->szUID);
	pMsg.szUID[10] = 0x00;
	pMsg.bSUCCESS = FALSE;

	if(g_ESDbManager.ExecFormat("UPDATE T_MU2003_EVENT SET EventChips = EventChips + 1 WHERE AccountID = '%s'",lpMsg->szUID))
	{
		g_ESDbManager.Clear();

		if(g_ESDbManager.ExecFormat("SELECT EventChips FROM T_MU2003_EVENT WHERE AccountID='%s'",lpMsg->szUID))
		{
			if(g_ESDbManager.Fetch() != SQL_NO_DATA)
			{
				pMsg.nEVENT_CHIPS = (short)g_ESDbManager.GetInt("EventChips");

				if(pMsg.nEVENT_CHIPS != -1)
				{
					pMsg.nEVENT_CHIPS = TRUE;
				}
			}
		}
	}

	g_ESDbManager.Clear();

	g_ESManager.DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg));
}

void EGAnsResetEventChip(int aIndex,PMSG_REQ_RESET_EVENTCHIP * lpMsg)
{
	PMSG_ANS_RESET_EVENTCHIP pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0x04;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	strcpy(pMsg.szUID,lpMsg->szUID);
	pMsg.szUID[10] = 0;

	if(g_ESDbManager.ExecFormat("UPDATE T_MU2003_EVENT SET Check_Code = 2 WHERE AccountID = '%s'",lpMsg->szUID))
	{
		pMsg.bSUCCESS = TRUE;
	}
	else
	{
		pMsg.bSUCCESS = FALSE;
	}

	g_ESDbManager.Clear();

	g_ESManager.DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg));
}

void EGAnsEventStoneInfo(int aIndex,PMSG_REQ_VIEW_EC_MN * lpMsg)
{
	PMSG_ANS_VIEW_STONES pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0x05;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	strcpy(pMsg.szUID,lpMsg->szUID);
	pMsg.szUID[10] = 0x00;

	if(g_ESDbManager.ExecFormat("SELECT StoneCount, Check_Code FROM T_BLOOD_CASTLE WHERE AccountID='%s'",lpMsg->szUID) == FALSE)
	{
		pMsg.bSUCCESS = FALSE;
	}
	else
	{
		if(g_ESDbManager.Fetch() != SQL_NO_DATA)
		{
			if(g_ESDbManager.GetInt("Check_Code") != 0)
			{
				pMsg.iStoneCount = 0;
			}
			else
			{
				pMsg.iStoneCount = g_ESDbManager.GetInt("StoneCount");
			}
			pMsg.bSUCCESS = TRUE;
		}
		else
		{
			g_ESDbManager.Clear();

			if(g_ESDbManager.ExecFormat("INSERT INTO T_BLOOD_CASTLE (AccountID) VALUES ('%s')",lpMsg->szUID))
			{
				pMsg.bSUCCESS = TRUE;
				pMsg.iStoneCount = 0;
			}
		}
	}

	g_ESDbManager.Clear();
	g_ESManager.DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg));
}

void EGAnsRegEventStoneInfo(int aIndex,PMSG_REQ_REGISTER_STONES * lpMsg)
{
	PMSG_ANS_REGISTER_STONES pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0x06;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	pMsg.iPosition = lpMsg->iPosition;
	strcpy(pMsg.szUID,lpMsg->szUID);
	pMsg.szUID[10] = 0x00;

	if(g_ESDbManager.ExecFormat("UPDATE T_BLOOD_CASTLE SET StoneCount = StoneCount + 1 WHERE AccountID = '%s'",lpMsg->szUID))
	{
		g_ESDbManager.Clear();
		if(g_ESDbManager.ExecFormat("SELECT StoneCount FROM T_BLOOD_CASTLE WHERE AccountID='%s'",lpMsg->szUID))
		{
			if(g_ESDbManager.Fetch() != SQL_NO_DATA)
			{
				pMsg.iStoneCount = g_ESDbManager.GetInt("StoneCount");

				if(pMsg.iStoneCount != -1)
				{
					pMsg.bSUCCESS = TRUE;
				}
			}
			else
			{
				pMsg.bSUCCESS = FALSE;
			}
		}
	}
	else
	{
		pMsg.bSUCCESS = FALSE;
	}

	g_ESDbManager.Clear();
	g_ESManager.DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg));
}

void EGAnsDeleteStones(int aIndex,PMSG_REQ_DELETE_STONES * lpMsg)
{
	PMSG_ANS_DELETE_STONES pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0x07;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	strcpy(pMsg.szUID,lpMsg->szUID);
	pMsg.szUID[10] = 0x00;

	pMsg.bSUCCESS = FALSE;

	if(g_ESDbManager.ExecFormat("SELECT StoneCount FROM T_BLOOD_CASTLE WHERE AccountID='%s'",lpMsg->szUID) == FALSE || g_ESDbManager.Fetch() == SQL_NO_DATA)
	{
		pMsg.bSUCCESS = FALSE;
	}
	else
	{
		int Stones = g_ESDbManager.GetInt("StoneCount");

		g_ESDbManager.Clear();

		if(Stones != -1 && Stones >= lpMsg->iStoneCount)
		{
			if(g_ESDbManager.ExecFormat("UPDATE T_BLOOD_CASTLE SET StoneCount = StoneCount - %d WHERE AccountID='%s'",lpMsg->iStoneCount,lpMsg->szUID) == FALSE)
			{

			}
			else
			{
				pMsg.bSUCCESS = TRUE;
				pMsg.iStoneCount = Stones - lpMsg->iStoneCount;
			}
		}
	}

	g_ESDbManager.Clear();
	g_ESManager.DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg));
}

void EGAns2AnivRegSerial(int aIndex,PMSG_REQ_2ANIV_SERIAL * lpMsg)
{
	PMSG_ANS_2ANIV_SERIAL pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0x08;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	strcpy(pMsg.szUID,lpMsg->szUID);

	if(g_ESDbManager.ExecFormat("EXEC SP_REG_SERIAL '%s', '%d', '%s', '%s', '%s'",lpMsg->szUID,lpMsg->iMEMB_GUID,lpMsg->SERIAL1,lpMsg->SERIAL2,lpMsg->SERIAL3) && g_ESDbManager.Fetch() != SQL_NO_DATA)
	{
		pMsg.btIsRegistered = (BYTE)g_ESDbManager.GetInt("RegResult");
		pMsg.iGiftNumber = g_ESDbManager.GetInt("F_Register_Section");

		if(pMsg.iGiftNumber == -1)
		{
			pMsg.btIsRegistered = 4;
		}
	}
	else
	{
		pMsg.btIsRegistered = 4;
	}

	g_ESDbManager.Clear();
	g_ESManager.DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg));
}

void EGAnsResetStoneInfo(int aIndex,PMSG_REQ_RESET_EVENTCHIP * lpMsg)
{
	PMSG_ANS_RESET_EVENTCHIP pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0x09;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	strcpy(pMsg.szUID,lpMsg->szUID);
	pMsg.szUID[10] = 0;

	if(g_ESDbManager.ExecFormat("UPDATE T_BLOOD_CASTLE SET Check_Code = 2 WHERE AccountID = '%s'",lpMsg->szUID) == FALSE)
	{
		pMsg.bSUCCESS = FALSE;
	}
	else
	{
		pMsg.bSUCCESS = TRUE;
	}

	g_ESDbManager.Clear();
	g_ESManager.DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg));
}

void EGAnsRegRingGift(int aIndex,PMSG_REQ_REG_RINGGIFT * lpMsg)
{
	PMSG_ANS_REG_RINGGIFT pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0x10;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	strcpy(pMsg.szUID,lpMsg->szUID);
	pMsg.szUID[10] = 0x10;

	pMsg.btIsRegistered = 0;

	if(g_ESDbManager.ExecFormat("EXEC SP_REG_RINGGIFT '%s', '%d'",lpMsg->szUID,lpMsg->btGiftKind) == FALSE || g_ESDbManager.Fetch() == SQL_NO_DATA)
	{

	}
	else
	{
		pMsg.btIsRegistered = (BYTE)g_ESDbManager.GetInt("RegResult");
		pMsg.btGiftKind = (BYTE)g_ESDbManager.GetInt("GiftKind");
		pMsg.btGiftSection = lpMsg->btGiftKind;

		if(pMsg.btIsRegistered == -1)
		{
			pMsg.btIsRegistered = 0;
		}
	}

	g_ESDbManager.Clear();
	g_ESManager.DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg));
}

void EGAnsRegCCOfflineGift(int aIndex,PMSG_REQ_REG_CC_OFFLINE_GIFT * lpMsg)
{
	PMSG_ANS_REG_CC_OFFLINE_GIFT pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0x15;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	pMsg.wServerCode = lpMsg->wServerCode;
	strcpy(pMsg.szUID,lpMsg->szUID);
	strcpy(pMsg.szNAME,lpMsg->szNAME);
	pMsg.szUID[10] = 0x00;
	pMsg.szNAME[10] = 0x00;
	
	pMsg.iResultCode = 0;

	if(g_ESDbManager.ExecFormat("EXEC SP_REG_CC_OFFLINE_GIFT '%s', '%s', %d",lpMsg->szUID,lpMsg->szNAME,lpMsg->wServerCode) == FALSE || g_ESDbManager.Fetch() == SQL_NO_DATA)
	{

	}
	else
	{
		pMsg.iResultCode = g_ESDbManager.GetInt("ResultCode");
		if(pMsg.iResultCode != -1)
		{
			g_ESDbManager.GetStr("GiftName",pMsg.szGIFT_NAME);
		}
	}

	g_ESDbManager.Clear();
	g_ESManager.DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg));
}

void EGAnsRegDLOfflineGift(int aIndex,PMSG_REQ_REG_DL_OFFLINE_GIFT * lpMsg)
{
	PMSG_ANS_REG_DL_OFFLINE_GIFT pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0x16;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	pMsg.wServerCode = lpMsg->wServerCode;
	strcpy(pMsg.szUID,lpMsg->szUID);
	strcpy(pMsg.szNAME,lpMsg->szNAME);
	pMsg.szUID[10] = 0x00;
	pMsg.szNAME[10] = 0x00;
	
	pMsg.iResultCode = 0;

	if(g_ESDbManager.ExecFormat("EXEC SP_REG_DL_OFFLINE_GIFT '%s', '%s', %d",lpMsg->szUID,lpMsg->szNAME,lpMsg->wServerCode) == FALSE || g_ESDbManager.Fetch() == SQL_NO_DATA)
	{

	}
	else
	{
		pMsg.iResultCode = g_ESDbManager.GetInt("ResultCode");
		if(pMsg.iResultCode != -1)
		{
			g_ESDbManager.GetStr("GiftName",pMsg.szGIFT_NAME);
		}
	}

	g_ESDbManager.Clear();
	g_ESManager.DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg));
}

void EGAnsRegHTOfflineGift(int aIndex,PMSG_REQ_REG_HT_OFFLINE_GIFT * lpMsg)
{
	PMSG_ANS_REG_HT_OFFLINE_GIFT pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0x17;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	pMsg.wServerCode = lpMsg->wServerCode;
	strcpy(pMsg.szUID,lpMsg->szUID);
	strcpy(pMsg.szNAME,lpMsg->szNAME);
	pMsg.szUID[10] = 0x00;
	pMsg.szNAME[10] = 0x00;
	
	pMsg.iResultCode = 0;

	if(g_ESDbManager.ExecFormat("EXEC SP_REG_HT_OFFLINE_GIFT '%s', '%s', %d",lpMsg->szUID,lpMsg->szNAME,lpMsg->wServerCode) == FALSE || g_ESDbManager.Fetch() == SQL_NO_DATA)
	{

	}
	else
	{
		pMsg.iResultCode = g_ESDbManager.GetInt("ResultCode");
		if(pMsg.iResultCode != -1)
		{
			g_ESDbManager.GetStr("GiftName",pMsg.szGIFT_NAME);
		}
	}

	g_ESDbManager.Clear();
	g_ESManager.DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg));
}
