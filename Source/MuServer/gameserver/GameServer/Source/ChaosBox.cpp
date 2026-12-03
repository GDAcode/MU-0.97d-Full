#include "StdAfx.h"
#include "User.h"
#include "..\\Include\\Prodef.h"
#include "..\\Common\\winutil.h"
#include "..\\Include\\GMProtocol.h"
#include "..\\Include\\cb_protocol.h"
#include "wzUdp.h"
#include "protocol.h"
#include "Gamemain.h"
#include "DSProtocol.h"


extern WzUdp			gUdpSocCE;		// Chaos Event 
extern WzUdp			gUdpSocCER;		// Chaos Event 
extern void GCUserChaosBoxSend(LPOBJECTSTRUCT lpObj);

BOOL ChaosBoxCheck(LPOBJECTSTRUCT lpObj)
{	
	if( lpObj->pChaosBox == NULL ) 
	{
		return FALSE;
	}
	return TRUE;
}



BOOL ChaosBoxInit(LPOBJECTSTRUCT lpObj)
{
//	lpObj->ChaosMoney = 0;
	int n;

	if( lpObj->pChaosBox != NULL ) 
	{
		for( n=0; n<MAX_CHAOSBOXITEMS; n++)
		{
			lpObj->pChaosBox[n].Clear();
		}
		for( n=0; n<MAX_CHAOSBOXSIZE; n++)
		{
			lpObj->pChaosBoxMap[n] = 0xFF;
		}
		return TRUE;
	}
	
	lpObj->pChaosBox = new CItem [MAX_CHAOSBOXSIZE];
	if( lpObj->pChaosBox == NULL )
	{
		return FALSE;
	}

	lpObj->pChaosBoxMap = new BYTE [MAX_CHAOSBOXSIZE];
	if( lpObj->pChaosBoxMap == NULL )
	{
		delete [] lpObj->pChaosBox;	// SECURITY FIX (2026-12-02): allocated with new[], was freed with delete
		lpObj->pChaosBox = NULL;
		return FALSE;
	}
	for( n=0; n<MAX_CHAOSBOXSIZE; n++)
	{
		lpObj->pChaosBoxMap[n] = 0xFF;
	}
	return TRUE;
}

// 카오스 박스 믹스 후 아이템들 처리
BOOL ChaosBoxItemDown(LPOBJECTSTRUCT lpObj)
{
	int n;

	if( lpObj->pChaosBox == NULL )
	{
		return FALSE;
	}

	for( n=0; n<MAX_CHAOSBOXITEMS; n++)
	{
		if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(12,15) ||
			lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(14,13) ||
			lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(14,14) )
		{
			lpObj->pChaosBox[n].Clear();
		}
		else
		{
			int op;
			op = lpObj->pChaosBox[n].m_Option1;
			if( op > 0 )
				if( rand()%2 == 0 ) op--;
			lpObj->pChaosBox[n].m_Option1 = op;

			op = lpObj->pChaosBox[n].m_Option3;
			if( op > 0 )
				if( rand()%2 == 0 ) op--;
			lpObj->pChaosBox[n].m_Option3 = op;
			if( lpObj->pChaosBox[n].m_Level > 0 )
				lpObj->pChaosBox[n].m_Level = rand()%(lpObj->pChaosBox[n].m_Level);

			// 0.96.40 (0x00447450): rescales durability to the new level and rebuilds the item
			float levelitemdur = (float)ItemGetDurability(lpObj->pChaosBox[n].m_Type, lpObj->pChaosBox[n].m_Level, lpObj->pChaosBox[n].IsExtItem());
			lpObj->pChaosBox[n].m_Durability = levelitemdur*lpObj->pChaosBox[n].m_Durability/lpObj->pChaosBox[n].m_BaseDurability;
			lpObj->pChaosBox[n].Convert(lpObj->pChaosBox[n].m_Type, lpObj->pChaosBox[n].m_Option1, lpObj->pChaosBox[n].m_Option2,
				lpObj->pChaosBox[n].m_Option3, lpObj->pChaosBox[n].m_NewOption, 1);
		}
	}
	return TRUE;
}

// 0x00448D70: lists in the log what is in the Chaos Box
void LogChaosItem(LPOBJECTSTRUCT lpObj, char* sLogType)
{
	BYTE ExOption[8];

	for( int n=0; n<MAX_CHAOSBOXITEMS; n++)
	{
		if( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			ItemIsBufExOption(ExOption, &lpObj->pChaosBox[n]);

			LogAddTD("[%s] [%s][%s] CBMix [%d,%s,%d,%d,%d,%d]serial:[%d][%d] Ex:[%d,%d,%d,%d,%d,%d,%d]",
				sLogType, lpObj->AccountID, lpObj->Name, n, lpObj->pChaosBox[n].GetName(),
				lpObj->pChaosBox[n].m_Level,
				lpObj->pChaosBox[n].m_Option1,
				lpObj->pChaosBox[n].m_Option2,
				lpObj->pChaosBox[n].m_Option3,
				lpObj->pChaosBox[n].m_Number,
				(int)lpObj->pChaosBox[n].m_Durability,
				ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6]);
		}
	}
}

// 카오스박스 믹스 시킨다.
int ChaosBoxMix(LPOBJECTSTRUCT lpObj, BOOL & Result2)
{
	BYTE ExOption[8];
	int ChaosDiamond=0;
	int ChaosItems=0;

	if( lpObj->pChaosBox == NULL )
	{
		return 0;
	}

	int value=0;
	int add=0;
	int nv=0;

	Result2 = FALSE;
	lpObj->ChaosSuccessRate = 0;
	lpObj->ChaosMoney		= 0;

	for( int n=0; n<MAX_CHAOSBOXITEMS; n++)
	{
		if( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			// 0.96.40 (0x00447800): the common mix uses the item's old value (CItem::OldValue)
			lpObj->pChaosBox[n].OldValue();
			add = 0;
			nv  = 0;
			if( lpObj->pChaosBox[n].m_Level >= 4 && (lpObj->pChaosBox[n].m_Option3*4) >= 4 )
			{
				nv     = lpObj->pChaosBox[n].m_OldBuyMoney;
				value += lpObj->pChaosBox[n].m_OldBuyMoney;
				add = 1;
				if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(2,6) ||
					lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(4,6) ||
					lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(5,7) )
				{
					Result2 = TRUE;
				}
			}

			if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(12,15) )
			{
				value += lpObj->pChaosBox[n].m_OldBuyMoney;
				nv     = lpObj->pChaosBox[n].m_OldBuyMoney;
				ChaosDiamond++;
				add = 1;
			}
			else if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(14,13) ||
			         lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(14,14) )
			{
				value += lpObj->pChaosBox[n].m_OldBuyMoney;
				nv     = lpObj->pChaosBox[n].m_OldBuyMoney;
				add = 1;
			}
			if( add ) ChaosItems++;

			// 0.96.40: text 607 also carries the excellent option
			ItemIsBufExOption(ExOption, &lpObj->pChaosBox[n]);
			LogAdd(lMsg.Get(607), lpObj->AccountID, lpObj->Name, n, lpObj->pChaosBox[n].GetName(),
				lpObj->pChaosBox[n].m_Level,
				lpObj->pChaosBox[n].m_Option1,
				lpObj->pChaosBox[n].m_Option2,
				lpObj->pChaosBox[n].m_Option3,
				lpObj->pChaosBox[n].m_Number,
				(int)lpObj->pChaosBox[n].m_Durability, nv,
				ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6]);
		}
	}

	if( ChaosDiamond == 0 ) value = 0;
	if( ChaosItems < 2 ) value = 0;

	lpObj->ChaosSuccessRate = value/20000;
	if(lpObj->ChaosSuccessRate > 100)
		lpObj->ChaosSuccessRate = 100;

	lpObj->ChaosMoney = lpObj->ChaosSuccessRate*10000;
	LogAddTD("[%s][%s] CBMix need Zen : %d SuccessRate : %d",lpObj->AccountID, lpObj->Name, lpObj->ChaosMoney, lpObj->ChaosSuccessRate);
	return value;
}

//----------------------------------------------------------------------------
// 0.96.40: Devil Square invitation (eye 14/17 + key 14/18 + Jewel of Chaos = 14/19)
//----------------------------------------------------------------------------
// 0x004485C0 (LogDQChaosItem in S5.4)
void LogDQChaosItem(LPOBJECTSTRUCT lpObj)
{
	BYTE ExOption[8];

	for( int n=0; n<MAX_CHAOSBOXITEMS; n++)
	{
		if( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			ItemIsBufExOption(ExOption, &lpObj->pChaosBox[n]);
			LogAddTD("[DevilSquare] [%s][%s] CBMix [%d,%s,%d,%d,%d,%d]serial:[%d][%d] Ex:[%d,%d,%d,%d,%d,%d,%d]",
				lpObj->AccountID, lpObj->Name, n, lpObj->pChaosBox[n].GetName(),
				lpObj->pChaosBox[n].m_Level,
				lpObj->pChaosBox[n].m_Option1,
				lpObj->pChaosBox[n].m_Option2,
				lpObj->pChaosBox[n].m_Option3,
				lpObj->pChaosBox[n].m_Number,
				(int)lpObj->pChaosBox[n].m_Durability,
				ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6]);
		}
	}
}

// 0x004482E0 (CheckDevilSquareItem in S5.4). Returns 0 if there is another item or the eye or key is missing,
// 3 if eye and key have different levels, 1 with eye, key and Chaos, 2 with eye and key without Chaos.
BOOL CheckDevilSquareItem(LPOBJECTSTRUCT lpObj, int & eventitemcount, int & itemlevel)
{
	BOOL bChaoseGem = FALSE;
	BOOL bEyeOfDevil = FALSE;
	BOOL bKeyOfDevil = FALSE;

	eventitemcount = 0;

	BOOL FoundOtherItem = FALSE;
	int  level = -1;
	BOOL bLevelCheck = FALSE;

	LogAdd("[DevilSquare] Search DevilSquareItem");

	for( int n=0; n<MAX_CHAOSBOXITEMS; n++)
	{
		if( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(12,15) )
			{
				bChaoseGem = TRUE;
			}
			else if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(14,17) )
			{
				eventitemcount++;
				bEyeOfDevil = TRUE;
				if( level != lpObj->pChaosBox[n].m_Level )
				{
					if( level == -1 )	level = lpObj->pChaosBox[n].m_Level;
					else				bLevelCheck = TRUE;
				}
			}
			else if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(14,18) )
			{
				eventitemcount++;
				bKeyOfDevil = TRUE;
				if( level != lpObj->pChaosBox[n].m_Level )
				{
					if( level == -1 )	level = lpObj->pChaosBox[n].m_Level;
					else				bLevelCheck = TRUE;
				}
			}
			else
			{
				FoundOtherItem = TRUE;
			}
		}
	}

	itemlevel = level;

	if( FoundOtherItem )
	{
		LogAdd("[DevilSquare] Other DQItems Found");
		return 0;
	}
	if( bLevelCheck )
	{
		LogAdd("[DevilSquare] DiffLevel DQItems Found");
		return 3;
	}
	if( bChaoseGem && bEyeOfDevil && bKeyOfDevil )
	{
		LogDQChaosItem(lpObj);
		return 1;
	}
	if( bEyeOfDevil && bKeyOfDevil )
	{
		LogDQChaosItem(lpObj);
		return 2;
	}

	LogAdd("[DevilSquare] DQItems Not Found");
	return 0;
}

// 0x004487B0 (DevilSquareEventChaosMix no S5.4)
BOOL DevilSquareEventChaosMix(LPOBJECTSTRUCT lpObj, BOOL bCheckType, int iItemLevel)
{
	BOOL fail = TRUE;
	int  aIndex = lpObj->m_Index;

	PMSG_CHAOSMIXRESULT	pMsg;

	PHeadSetB((LPBYTE)&pMsg, 0x86, sizeof( pMsg ));
	pMsg.Result = 0x00;

	lpObj->ChaosLock = TRUE;

	LogAddTD("[DevilSquare] Chaos Mix Start");

	int nChaosNeedMoney;

	switch( iItemLevel )
	{
	case 0 :
		lpObj->ChaosSuccessRate = 60;
		nChaosNeedMoney = 10000;
		break;
	case 1 :
		lpObj->ChaosSuccessRate = gDQChaosSuccessRateLevel1;
		nChaosNeedMoney = 10000;
		break;
	case 2 :
		lpObj->ChaosSuccessRate = gDQChaosSuccessRateLevel2;
		nChaosNeedMoney = 20000;
		break;
	case 3 :
		lpObj->ChaosSuccessRate = gDQChaosSuccessRateLevel3;
		nChaosNeedMoney = 40000;
		break;
	case 4 :
		lpObj->ChaosSuccessRate = gDQChaosSuccessRateLevel4;
		nChaosNeedMoney = 70000;
		break;
	default :
		LogAdd("[DevilSquare] [%s][%s] Invalid DQItem Level [%d]", lpObj->AccountID, lpObj->Name, iItemLevel);
		pMsg.Result = 0x08;
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return TRUE;
	}

	if( (lpObj->Money-nChaosNeedMoney) < 0 )
	{
		LogAddTD("[DevilSquare] [%s][%s] CBMix Not Enough Money [%d] need zen [%d]", lpObj->AccountID, lpObj->Name, lpObj->Money, nChaosNeedMoney);
		pMsg.Result = 0x02;
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return TRUE;
	}

	int sorteio = rand()%100;
	if( bCheckType == 1 && sorteio < lpObj->ChaosSuccessRate )
	{
		ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0, MAKE_ITEMNUM(14,19), iItemLevel, 0, 0, 0, 0, -1, 0);
		fail = FALSE;
	}

	lpObj->Money -= nChaosNeedMoney;
	GCMoneySend(lpObj->m_Index, lpObj->Money);

	if( fail == TRUE )
	{
		ChaosBoxInit(lpObj);
		GCUserChaosBoxSend(lpObj);
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		LogAddTD("[DevilSquare] [%s][%s] CBMix Fail %d Money : %d-%d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->Money, nChaosNeedMoney);
		lpObj->ChaosLock = FALSE;
	}
	else
	{
		LogAddTD("[DevilSquare] [%s][%s] CBMix Success Rate:%d Money : %d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, nChaosNeedMoney);
	}
	gObjInventoryCommit(lpObj->m_Index);
	return TRUE;
}

//----------------------------------------------------------------------------
// 0.96.40: item +9 to +10 and +10 to +11
//----------------------------------------------------------------------------
// 0x00448B80 (LogPlusItemLevelChaosItem in S5.4)
void LogPlusItemLevelChaosItem(LPOBJECTSTRUCT lpObj)
{
	BYTE ExOption[8];

	for( int n=0; n<MAX_CHAOSBOXITEMS; n++)
	{
		if( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			ItemIsBufExOption(ExOption, &lpObj->pChaosBox[n]);
			LogAddTD("[PlusItemLevel] [%s][%s] CBMix [%d,%s,%d,%d,%d,%d]serial:[%d][%d] Ex:[%d,%d,%d,%d,%d,%d,%d]",
				lpObj->AccountID, lpObj->Name, n, lpObj->pChaosBox[n].GetName(),
				lpObj->pChaosBox[n].m_Level,
				lpObj->pChaosBox[n].m_Option1,
				lpObj->pChaosBox[n].m_Option2,
				lpObj->pChaosBox[n].m_Option3,
				lpObj->pChaosBox[n].m_Number,
				(int)lpObj->pChaosBox[n].m_Durability,
				ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6]);
		}
	}
}

// 0x00448F60 (PlusItemLevelChaosMix in S5.4; PlusItemLevelMix in Ghidra). +9 takes one Chaos, one
// Bless and one Soul and 2,000,000; +10 takes one Chaos, two Bless and two Soul and 4,000,000. Chance of
// 75 and 55 in 100, plus 20 with luck. On failure the box is emptied.
BOOL PlusItemLevelChaosMix(LPOBJECTSTRUCT lpObj)
{
	int ChaosGemCount = 0;
	int BlessGemCount = 0;
	int SoulGemCount = 0;
	int Plus9ItemCount = 0;
	int Plus10ItemCount = 0;
	int PlusItemPos = -1;
	int OtherItemFound = 0;

	for( int n=0; n<MAX_CHAOSBOXITEMS; n++)
	{
		if( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(12,15) )
			{
				ChaosGemCount++;
			}
			else if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(14,13) )
			{
				BlessGemCount++;
			}
			else if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(14,14) )
			{
				SoulGemCount++;
			}
			else if( lpObj->pChaosBox[n].m_Level == 9 )
			{
				Plus9ItemCount++;
				PlusItemPos = n;
			}
			else if( lpObj->pChaosBox[n].m_Level == 10 )
			{
				Plus10ItemCount++;
				PlusItemPos = n;
			}
			else
			{
				OtherItemFound++;
			}
		}
	}

	if( OtherItemFound ) return FALSE;

	lpObj->ChaosMoney = 0;

	int MixType = 0;

	if( Plus9ItemCount == 1 && ChaosGemCount == 1 && BlessGemCount == 1 && SoulGemCount == 1 && Plus10ItemCount == 0 )
	{
		MixType = 1;
		lpObj->ChaosMoney = 2000000;
	}
	else if( Plus10ItemCount == 1 && ChaosGemCount == 1 && BlessGemCount == 2 && SoulGemCount == 2 && Plus9ItemCount == 0 )
	{
		MixType = 2;
		lpObj->ChaosMoney = 4000000;
	}

	if( MixType == 0 ) return FALSE;

	PMSG_CHAOSMIXRESULT	pMsg;

	PHeadSetB((LPBYTE)&pMsg, 0x86, sizeof( pMsg ));
	pMsg.Result = 0x00;

	lpObj->ChaosLock = TRUE;

	LogPlusItemLevelChaosItem(lpObj);
	LogAddTD("[PlusItemLevel] Chaos Mix Start");

	if( (lpObj->Money-lpObj->ChaosMoney) < 0 )
	{
		LogAddTD("[PlusItemLevel] [%s][%s] CBMix Not Enough Money [%d] need zen [%d]", lpObj->AccountID, lpObj->Name, lpObj->Money, lpObj->ChaosMoney);
		pMsg.Result = 0x02;
		DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return TRUE;
	}

	lpObj->Money -= lpObj->ChaosMoney;
	GCMoneySend(lpObj->m_Index, lpObj->Money);

	if( lpObj->pChaosBox[PlusItemPos].m_Level == 9 )
		lpObj->ChaosSuccessRate = 75;
	else
		lpObj->ChaosSuccessRate = 55;

	if( lpObj->pChaosBox[PlusItemPos].m_Option2 )
		lpObj->ChaosSuccessRate += 20;

	if( (rand()%100) < lpObj->ChaosSuccessRate )
	{
		lpObj->pChaosBox[PlusItemPos].m_Level++;
		pMsg.Result = 0x01;

		CItem NewItem;

		float levelitemdur = (float)ItemGetDurability(lpObj->pChaosBox[PlusItemPos].m_Type, lpObj->pChaosBox[PlusItemPos].m_Level, lpObj->pChaosBox[PlusItemPos].IsExtItem());

		NewItem.m_Level      = lpObj->pChaosBox[PlusItemPos].m_Level;
		NewItem.m_Durability = levelitemdur*lpObj->pChaosBox[PlusItemPos].m_Durability/lpObj->pChaosBox[PlusItemPos].m_BaseDurability;
		NewItem.Convert(lpObj->pChaosBox[PlusItemPos].m_Type, lpObj->pChaosBox[PlusItemPos].m_Option1, lpObj->pChaosBox[PlusItemPos].m_Option2,
			lpObj->pChaosBox[PlusItemPos].m_Option3, lpObj->pChaosBox[PlusItemPos].m_NewOption, 1);
		NewItem.m_Number     = lpObj->pChaosBox[PlusItemPos].m_Number;

		ItemByteConvert(pMsg.ItemInfo, NewItem);
		ChaosBoxInit(lpObj);
		gObjChaosBoxInsertItemPos(lpObj->m_Index, NewItem, 0, -1);
		gObjChaosItemSet(lpObj->m_Index, 0, 1);

		DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		LogAddTD("[PlusItemLevel] [%s][%s] CBMix Success %d Money : %d-%d [%d]", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->Money, lpObj->ChaosMoney, NewItem.m_Level);
	}
	else
	{
		ChaosBoxInit(lpObj);
		GCUserChaosBoxSend(lpObj);
		DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		LogAddTD("[PlusItemLevel] [%s][%s] CBMix Fail %d Money : %d-%d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->Money, lpObj->ChaosMoney);
	}
	lpObj->ChaosLock = FALSE;
	return TRUE;
}

//----------------------------------------------------------------------------
// 0.96.40: Dinorant, fruit and wing
//----------------------------------------------------------------------------
// 0x00449750 (PegasiaChaosMix in S5.4; DinorantMix in Ghidra): ten full Uniria (13/2 with
// durability 255) and one Chaos, 500,000 zen, become a Dinorant (13/3). The chance is set to 70 and
// then to 100. Returns FALSE on failure, like the binary, and the caller moves on to the other mixes.
BOOL PegasiaChaosMix(LPOBJECTSTRUCT lpObj)
{
	lpObj->ChaosLock = TRUE;

	int UniriaCount = 0;
	int ChoasGemCount = 0;

	for( int n=0; n<MAX_CHAOSBOXITEMS; n++)
	{
		if( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(13,2) && lpObj->pChaosBox[n].m_Durability == 255 )
			{
				UniriaCount++;
			}
			else if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(12,15) )
			{
				ChoasGemCount++;
			}
		}
	}

	if( UniriaCount != 10 || ChoasGemCount != 1 )
	{
		lpObj->ChaosLock = FALSE;
		return FALSE;
	}

	PMSG_CHAOSMIXRESULT	pMsg;

	PHeadSetB((LPBYTE)&pMsg, 0x86, sizeof( pMsg ));
	pMsg.Result = 0x00;

	int nChaosNeedMoney = 500000;

	if( lpObj->Money < nChaosNeedMoney )
	{
		lpObj->ChaosLock = FALSE;
		pMsg.Result = 0x02;
		DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return TRUE;
	}

	LogChaosItem(lpObj, "DinorantMix");
	LogAddTD("[DinorantMix] Chaos Mix Start");

	lpObj->ChaosSuccessRate = 70;
	lpObj->Money -= nChaosNeedMoney;
	GCMoneySend(lpObj->m_Index, lpObj->Money);
	lpObj->ChaosSuccessRate = 100;

	if( (rand()%100) < lpObj->ChaosSuccessRate )
	{
		int Option3 = 0;

		if( (rand()%100) < 30 )
		{
			Option3 = 1<<(rand()%3);
			if( (rand()%5) == 0 )
			{
				Option3 |= 1<<(rand()%3);
			}
		}

		ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0, MAKE_ITEMNUM(13,3), 0, 255, 1, 0, Option3, -1, 0);
		gObjInventoryCommit(lpObj->m_Index);
		// lpObj->ChaosLock = FALSE;	// SECURITY FIX (2026-12-03): kept until the item arrives from the DataServer (ItemSerialCreateRecv); released here, the ingredients could be taken out of the box before they were deleted (audit N4)
		LogAddTD("[DinorantMix] [%s][%s] CBMix Success %d Money : %d-%d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->Money, nChaosNeedMoney);
		return TRUE;
	}

	ChaosBoxInit(lpObj);
	GCUserChaosBoxSend(lpObj);
	DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	LogAddTD("[DinorantMix] [%s][%s] CBMix Fail %d Money : %d-%d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->Money, nChaosNeedMoney);
	lpObj->ChaosLock = FALSE;
	return FALSE;
}

// 0x00449B80 (CircleChaosMix in S5.4; CircleMix in Ghidra): one 14/22 and one Chaos, 3,000,000 zen
// and level 10, become the fruit (13/15) of level 0 to 3, with 90 in 100 chance. When the items are not
// the mix ones, the binary exits without undoing ChaosLock (PegasiaChaosMix, next, undoes it).
BOOL CircleChaosMix(LPOBJECTSTRUCT lpObj)
{
	lpObj->ChaosLock = TRUE;

	int CreatureGemCount = 0;
	int ChoasGemCount = 0;

	for( int n=0; n<MAX_CHAOSBOXITEMS; n++)
	{
		if( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(14,22) )
			{
				CreatureGemCount++;
			}
			else if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(12,15) )
			{
				ChoasGemCount++;
			}
		}
	}

	if( CreatureGemCount != 1 || ChoasGemCount != 1 )
	{
		return FALSE;
	}

	PMSG_CHAOSMIXRESULT	pMsg;

	PHeadSetB((LPBYTE)&pMsg, 0x86, sizeof( pMsg ));
	pMsg.Result = 0x00;

	if( lpObj->Level < 10 )
	{
		pMsg.Result = 0x04;
		DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return TRUE;
	}

	int nChaosNeedMoney = 3000000;

	if( lpObj->Money < nChaosNeedMoney )
	{
		lpObj->ChaosLock = FALSE;
		pMsg.Result = 0x02;
		DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return TRUE;
	}

	LogChaosItem(lpObj, "CircleMix");
	LogAddTD("[CircleMix] Chaos Mix Start");

	lpObj->ChaosSuccessRate = 90;
	lpObj->Money -= nChaosNeedMoney;
	GCMoneySend(lpObj->m_Index, lpObj->Money);

	if( (rand()%100) < lpObj->ChaosSuccessRate )
	{
		int sorteio = rand()%100;
		int Level;

		if( sorteio < 30 )			Level = 0;
		else if( sorteio < 60 )		Level = 1;
		else if( sorteio < 80 )		Level = 2;
		else						Level = 3;

		ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0, MAKE_ITEMNUM(13,15), Level, 255, 1, 0, 0, -1, 0);
		gObjInventoryCommit(lpObj->m_Index);
		// lpObj->ChaosLock = FALSE;	// SECURITY FIX (2026-12-03): kept until the item arrives from the DataServer (ItemSerialCreateRecv); released here, the ingredients could be taken out of the box before they were deleted (audit N4)
		LogAddTD("[CircleMix] [%s][%s] CBMix Success %d Money : %d-%d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->Money, nChaosNeedMoney);
		return TRUE;
	}

	ChaosBoxInit(lpObj);
	GCUserChaosBoxSend(lpObj);
	DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	LogAddTD("[CircleMix] [%s][%s] CBMix Fail %d Money : %d-%d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->Money, nChaosNeedMoney);
	lpObj->ChaosLock = FALSE;
	return FALSE;
}

// 0x00449F90 (WingChaosMix in S5.4; WingLevel2Mix in Ghidra): one wing 12/0 to 12/2, one Chaos and one
// feather (13/14), 5,000,000 zen, become a wing 12/3 to 12/6. The chance is the wing value / 4,000,000
// plus the value of excellent items +4 or more / 40,000; above 60 it becomes 70. With the right items and
// zero chance, and when the items are not the mix ones, the binary exits without undoing ChaosLock. On
// failure the items vanish, but the box map stays as it was (the binary only calls Clear).
BOOL WingChaosMix(LPOBJECTSTRUCT lpObj)
{
	lpObj->ChaosLock = TRUE;

	int WingCount = 0;
	int ChoasGemCount = 0;
	int LokesFeathersCount = 0;
	int WingIndex = -1;
	int OtherItemValue = 0;
	int WingValue = 0;
	int n;

	for( n=0; n<MAX_CHAOSBOXITEMS; n++)
	{
		if( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if( lpObj->pChaosBox[n].m_Type >= MAKE_ITEMNUM(12,0) && lpObj->pChaosBox[n].m_Type <= MAKE_ITEMNUM(12,2) )
			{
				WingCount++;
				WingIndex = n;
				WingValue = lpObj->pChaosBox[n].m_BuyMoney;
			}
			else if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(12,15) )
			{
				ChoasGemCount++;
			}
			else if( lpObj->pChaosBox[n].m_Type == MAKE_ITEMNUM(13,14) )
			{
				LokesFeathersCount++;
			}
			else if( lpObj->pChaosBox[n].IsExtItem() && lpObj->pChaosBox[n].m_Level >= 4 &&
				( lpObj->pChaosBox[n].m_Type < MAKE_ITEMNUM(12,3) || lpObj->pChaosBox[n].m_Type > MAKE_ITEMNUM(12,6) ) )
			{
				OtherItemValue += lpObj->pChaosBox[n].m_BuyMoney;
			}
		}
	}

	if( WingCount != 1 || ChoasGemCount != 1 || LokesFeathersCount != 1 )
	{
		return FALSE;
	}

	PMSG_CHAOSMIXRESULT	pMsg;

	PHeadSetB((LPBYTE)&pMsg, 0x86, sizeof( pMsg ));
	pMsg.Result = 0x00;

	int nChaosNeedMoney = 5000000;

	if( lpObj->Money < nChaosNeedMoney )
	{
		lpObj->ChaosLock = FALSE;
		pMsg.Result = 0x02;
		DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return TRUE;
	}

	lpObj->ChaosSuccessRate  = WingValue/4000000;
	lpObj->ChaosSuccessRate += OtherItemValue/40000;

	if( lpObj->ChaosSuccessRate == 0 )
	{
		return FALSE;
	}

	LogChaosItem(lpObj, "WingMix");
	LogAddTD("[WingMix] Chaos Mix Start");

	if( lpObj->ChaosSuccessRate > 60 )
		lpObj->ChaosSuccessRate = 70;

	lpObj->Money -= nChaosNeedMoney;
	GCMoneySend(lpObj->m_Index, lpObj->Money);

	if( (rand()%100) < lpObj->ChaosSuccessRate )
	{
		int WingNum = rand()%4;
		int Option2 = 0;
		int Option3 = 0;
		int NOption = 0;

		int sorteiosorte = rand();
		int optionrand = rand()%100;
		int optionc = rand()%3;

		switch( optionc )
		{
		case 0 :
			if( optionrand < 4 )  Option3 = 3;
			break;
		case 1 :
			if( optionrand < 10 ) Option3 = 2;
			break;
		case 2 :
			if( optionrand < 20 ) Option3 = 1;
			break;
		}

		if( (rand()%5) == 0 )
		{
			NOption = 1<<(rand()%3);
		}
		if( (rand()%2) != 0 )
		{
			NOption |= 0x20;
		}
		if( (sorteiosorte%5) == 0 ) Option2 = 1;

		ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0, MAKE_ITEMNUM(12,3)+WingNum, 0, 0, 0, Option2, Option3, -1, NOption);
		gObjInventoryCommit(lpObj->m_Index);
		// lpObj->ChaosLock = FALSE;	// SECURITY FIX (2026-12-03): kept until the item arrives from the DataServer (ItemSerialCreateRecv); released here, the ingredients could be taken out of the box before they were deleted (audit N4)
		LogAddTD("[WingMix] [%s][%s] CBMix Success %d Money : %d-%d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->Money, nChaosNeedMoney);
		return TRUE;
	}

	for( n=0; n<MAX_CHAOSBOXITEMS; n++)
	{
		lpObj->pChaosBox[n].Clear();
	}
	GCUserChaosBoxSend(lpObj);
	DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	LogAddTD("[WingMix] [%s][%s] CBMix Fail %d Money : %d-%d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->Money, nChaosNeedMoney);
	lpObj->ChaosLock = FALSE;
	return FALSE;
}

//////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////


// 카오스 이벤트 아이템을 요청한다.
void CBUPS_ItemRequest(int aIndex, char *AccountId, char *Name)
{
	CB_PMSG_REQ_PRESENT	pMsg;

	// 0.96.40 (0x00447DA0)
	LogAddTD("[DevilSquare] 이벤트 경품 요청 [%s][%s]", AccountId, Name);

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x01;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Sequence	= aIndex;
	memcpy(pMsg.AccountId, AccountId, MAX_IDSTRING);
	memcpy(pMsg.GameId   , Name     , MAX_IDSTRING);

	gUdpSocCE.SendData((LPBYTE)&pMsg, pMsg.h.size);
}


void CBUPR_ItemRequestRecv(LPCB_PMSG_REQ_PRESENT_RESULT lpMsg);

// 
void ChaosEventProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen)
{
	switch( protoNum )
	{
	case 0x01 :
		CBUPR_ItemRequestRecv((LPCB_PMSG_REQ_PRESENT_RESULT)aRecv);
		break;
	}
}

// 0.96.40 (0x00447E80): event server reply. Without prize (-1) the Devil Square invitation comes out
// (14/19); with prize, the broadcast (text 1601), the confirmation to the event server, the
// item 15/31 in the box and result 5 to the client. In both cases it costs 10,000 zen.
void CBUPR_ItemRequestRecv(LPCB_PMSG_REQ_PRESENT_RESULT lpMsg)
{
	LPOBJECTSTRUCT	lpObj;
	char			szId[MAX_IDSTRING+1];
	char			szName[MAX_IDSTRING+1];
	char			szPresentName[MAX_PRESENTNAME+1];
	int				aIndex;
	PMSG_PRIZE_INFO	pMsg;

	szId[MAX_IDSTRING] = '\0';
	szName[MAX_IDSTRING] = '\0';
	memset(szPresentName, 0, sizeof(szPresentName));
	memcpy(szId,   lpMsg->AccountId, MAX_IDSTRING);
	memcpy(szName, lpMsg->GameId   , MAX_IDSTRING);
	memcpy(szPresentName, lpMsg->presentname, MAX_PRESENTNAME);

	aIndex = lpMsg->Sequence;

	if( gObjIsConnectedGP(aIndex) == FALSE )
	{
		LogAddC(LOGC_RED, "error-L3 [%s][%d]", __FILE__,__LINE__);
		return;
	}
	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	if( strcmp(szId, lpObj->AccountID) != 0)
	{
		LogAddC(LOGC_RED, "error-L3 [%s][%d][%s == %s]", __FILE__,__LINE__, szId, lpObj->AccountID);
		return;
	}
	if( strcmp(szName, lpObj->Name) != 0)
	{
		LogAddC(LOGC_RED, "error-L3 [%s][%d]", __FILE__,__LINE__);
		return;
	}

	if( lpMsg->present == -1 )
	{
		ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0, MAKE_ITEMNUM(14,19), 0, 0, 0, 0, 0, -1, 0);
		lpObj->Money -= 10000;
		GCMoneySend(lpObj->m_Index, lpObj->Money);
		lpObj->ChaosLock = FALSE;
		LogAddTD("[DevilSquare] [%s][%s] CBMix Success %d Money : %d-%d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->Money, lpObj->ChaosMoney);
		return;
	}

	char szTemp[256]="";

	wsprintf(szTemp, lMsg.Get(1601), szName, szPresentName);
	AllSendServerMsg(szTemp);

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x02;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.present	= lpMsg->present;
	pMsg.Seq_present= lpMsg->Seq_present;
	pMsg.servernumber=gGameServerCode;
	memcpy(pMsg.AccountID, lpMsg->AccountId, MAX_IDSTRING);
	memcpy(pMsg.GameID,    lpMsg->GameId, MAX_IDSTRING);
	gUdpSocCE.SendData((LPBYTE)&pMsg, pMsg.h.size);
	LogAddTD("[DevilSquare] Present Prize Notice %d(%s) %d %s %s", lpMsg->present, szPresentName, lpMsg->Seq_present, szId, szName);

	ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0, MAKE_ITEMNUM(15,31), 0, 255, 0, 0, 0, -1, 0);
	lpObj->Money -= 10000;
	GCMoneySend(lpObj->m_Index, lpObj->Money);

	PMSG_CHAOSMIXRESULT	pResult;

	PHeadSetB((LPBYTE)&pResult, 0x86, sizeof( pResult ));
	pResult.Result = 0x05;
	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
}
