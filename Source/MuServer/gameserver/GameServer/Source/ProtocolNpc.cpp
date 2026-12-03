//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLNPC.CPP
// Split from protocol.cpp in T04: NPC talk, buying and selling (T34). Functions moved unchanged.
//----------------------------------------------------------------------------
#include "stdafx.h"
#include <math.h>
#include <stdio.h>
#include "..\\Include\\Prodef.h"
#include "..\\Include\\SProdef.h"
#include "..\\Common\\winutil.h"
#include "..\\Include\\GMProtocol.h"
#include "..\\Include\\Public.h"
#include "User.h"
#include "Sprotocol.h"
#include "DSProtocol.h"
#include "wsGameServer.h"
#include "wsJoinServerCli.h"
#include "Gamemain.h"
#include "MapItem.h"
#include "Protocol.h"
#include "WhisperCash.h"
#include "PartyClass.h"
#include "Event.h"
#include "GMMng.h"
#include "giocp.h"
#include "Npctalk.h"
#include "GuildClass.h"
#include "MagicDamage.h"
#include "DBSockMng.h"
#include "ChaosBox.h"
#include "ConMember.h"
#include "SimpleModulus.h"
#include "BattleGround.h"
#include "BattleSoccer.h"
#include "NSerialCheck.h"

//----------------------------------------------------------------------------
// E X T E R N
//----------------------------------------------------------------------------
extern CwsGameServer	wsGServer;
extern wsJoinServerCli  wsJServerCli;
extern wsJoinServerCli  wsDataCli;

extern CWhisperCash	WhisperCash;
extern PartyClass		gParty;
extern CGuildClass		Guild;
extern CMagicDamage	MagicDamageC;

extern char gStalkProtocolId[];
extern BOOL gStalkProtocol;

extern CSimpleModulus g_SimpleModulusCS;
extern CSimpleModulus g_SimpleModulusSC;


extern CBattleSoccer*  gBSGround[];
extern NSerialCheck	gNSerialCheck[];


extern BOOL gObjMonsterRegen(LPOBJECTSTRUCT lpObj);
//----------------------------------------------------------------------------
// F U N C T I O N
//----------------------------------------------------------------------------

void MsgSendV2(LPOBJECTSTRUCT lpObj, LPBYTE Msg, int size);

void PChatProc(LPPMSG_CHATDATA lpChat, short aIndex);
void CGChatRecv(LPPMSG_CHATDATA_NUMBER lpMsg, int aIndex);
void CGChatWhisperRecv(LPPMSG_CHATDATA_WHISPER lpMsg, int aIndex);
void CGLiveClient(LPPMSG_CLIENTTIME lpClientTime, short aIndex);
void CGCheckMainRecv(LPPMSG_CHECK_MAINEXE_RESULT lpMsg, int aIndex);


// 서버 공지 0 : 하단, 1:왼쪽 
void GCServerMsgStringSend(char *szMsg, int aIndex, BYTE type);


void CGClientMsg(LPPMSG_CLIENTMSG lpMsg, int aIndex);
void PEchoProc(BYTE *aMsg, int aLen, short aIndex);
void PMoveProc(LPPMSG_MOVE lpMove, int aIndex);
void CGAttack(LPPMSG_ATTACK lpMsg, int aIndex);
void CGActionRecv(LPPMSG_ACTION lpMsg, int aIndex);
void CSPJoinIdPassRequest(LPPMSG_IDPASS lpMsg, int aIndex);
void CGPCharacterCreate(LPPMSG_CHARCREATE lpMsg, int aIndex);
void CGPCharDel(LPPMSG_CHARDELETE lpMsg, int aIndex);
//void CSPCreateAccountRequest(LPPMSG_ACCOUNTREQUEST lpMsg, short aIndex);
void CGPCharacterMapJoinRequest(LPPMSG_CHARMAPJOIN lpMsg, int aIndex);
void CGMonsterJoin(LPPMSG_MONSTERJOIN lpMsg, short aIndex);
void CGItemGetRequest(LPPMSG_ITEMGETREQUEST lpMsg, int aIndex);
void CGInventoryItemMove(LPPMSG_INVENTORYITEMMOVE lpMsg, int aIndex);
void CGTalkRequestRecv(LPPMSG_TALKREQUEST lpMsg, int aIndex);
void CGBuyRequestRecv(LPPMSG_BUYREQUEST lpMsg, int aIndex);
void CGSellRequestRecv(LPPMSG_SELLREQUEST lpMsg, int aIndex);
void CGUseItemRecv(LPPMSG_USEITEM lpMsg, int aIndex);
void CGLevelUpPointAdd(LPPMSG_LVPOINTADD lpMsg, int aIndex);
void CGTeleportRecv(LPPMSG_TELEPORT lpMsg, int aIndex);
void CGPosMagicAttackRecv(LPPMSG_POSMAGIC lpMsg, int aIndex);
void GCInventoryItemDeleteSend(int aInex, BYTE pos, BYTE flag);
void CGDurationMagicRecv(LPPMSG_DURATION_MAGIC_RECV lpMsg, int aIndex);
void CSPPasswordQuestionQuery(LPPMSG_PASSQUESTION_QUERY lpMsg, int aIndex);
void CSPPasswordQuery(LPPMSG_PASSQUERY lpMsg, int aIndex);
void CSPPasswordChange(LPPMSG_PASSCHANGE lpMsg, int aIndex);
void CGPartyList(int aIndex);
void CGPartyListAll(int pnumber);
void CGPartyRequestResultRecv(LPPMSG_PARTYREQUESTRESULT lpMsg, int aIndex);
void CGPartyDelUser(LPPMSG_PARTYDELUSER lpMsg, int aIndex);

void CGGuildRequestRecv(LPPMSG_GUILDJOINQ lpMsg, int aIndex);
void CGGuildRequestResultRecv(LPPMSG_GUILDQRESULT lpMsg, int aIndex);
void CGGuildMasterAnswerRecv(LPPMSG_GUILDMASTERANSWER lpMsg, int aIndex);
void CGGuildListAll(int pnumber);
void GCGuildDelUserSend(int aIndex);
void CGGuildMasterInfoSave(int aIndex, LPPMSG_GUILDINFOSAVE lpMsg);
void GCGuildMasterManagerRun(int aIndex);
void CGGuildDelUser(LPPMSG_GUILDDELUSER lpMsg, int aIndex);
void CGGuildMasterCreateCancel(int aIndex);
void GCGuildWarRequestSend(char *GuildName, int aIndex);
void GCGuildWarRequestSendRecv(LPPMSG_GUILDWARSEND_RESULT lpMsg, int aIndex);
void GCGuildWarScore(int aIndex);

void GCPartyDelUserSend(int aIndex);
void CGTradeRequestSend(LPPMSG_TRADE_REQUEST lpMsg, int aIndex);
BOOL GCTradeResponseSend(BYTE response, int aIndex, char* id);
void CGTradeMoneyRecv(LPPMSG_TRADE_GOLD lpMsg, int aIndex);
void CGTradeResponseRecv(LPPMSG_TRADE_RESPONSE lpMsg, int aIndex);
BOOL GCTradeMoneyOther(int aIndex, DWORD money);

BOOL GCTradeOkButtonSend(int aIndex, BYTE flag);
void CGTradeOkButtonRecv(LPPMSG_TRADE_OKBUTTON lpMsg, int aIndex);
void GCJoinResult(BYTE result, int aIndex);


void CGClientCloseMsg(LPPMSG_CLIENTCLOSE lpMsg, int aIndex);


void GCUserWarehouseSend(LPOBJECTSTRUCT lpObj);
void CGWarehouseMoneyInOut(int aIndex, LPPMSG_WAREHOUSEMONEYINOUT lpMsg);
void GCWarehouseInventoryMoneySend(int aIndex, BYTE result, int money, int wmoney);

void CGChaosBoxItemMixButtonClick(int aIndex);
void CGChaosBoxUseEnd(int aIndex);


extern void gSetBattleTeamMaster(int ground, int team, char * szname, LPGUILD_INFO lpGuild);
extern void gObjChaosItemSet(int aIndex, int itempos, BYTE set_byte);
extern BYTE gObjChaosBoxInsertItemPos(int aIndex, CItem item, int pos, int source);

//----------------------------------------------------------------------------
// [0x30] 어떤 캐릭터가 말을 걸겠다고 요청한다면..
//----------------------------------------------------------------------------
void CGTalkRequestRecv(LPPMSG_TALKREQUEST lpMsg, int aIndex)
{
	
	LPOBJECTSTRUCT lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	if( PacketCheckTime(lpObj) == FALSE ) return;

	// 종료중이면 말도 못걸고..
	if( gObj[aIndex].CloseType != -1 )
	{
		return;
	}
	
	int					DealerNumber;
	PMSG_TALKRESULT		pResult;
	PMSG_SHOPITEMCOUNT	pShopItemCount;
	BYTE				SendByte[1024];
	int					lOfs=0;

	// FIX (2026-12-03, found in game): a shop left open on the server blocked every NPC. The client closes the
	// shop without telling the server when the player walks away (SendCharacterWalkPath sends no C1 31 for a
	// shop); only an accepted move packet released it (PMoveProc), so a move that was refused or ignored left
	// I_SHOP set for good. A shop holds nothing, so asking for another NPC simply ends it.
	if( lpObj->m_IfState.use > 0 && lpObj->m_IfState.type == I_SHOP )
	{
		lpObj->TargetShopNumber = -1;
		lpObj->m_IfState.use    = 0;
		lpObj->m_IfState.type   = 0;
		lpObj->m_IfState.state  = 0;
	}

	// 자신이 요청하거나 거래중 일때도 
	if( lpObj->m_IfState.use > 0 )
	{
		return;
	}
	DealerNumber = MAKEWORD(lpMsg->NumberL, lpMsg->NumberH);
	
	if( (DealerNumber < 0) || (DealerNumber > MAX_OBJECT-1) )
	{
		//MsgBox("에러: 인덱스가 번위를 초과!! %s %d", __FILE__, __LINE__);
		return;
	}

	// 사용자와 상점맵과 다르면 리턴
	if( lpObj->MapNumber != gObj[DealerNumber].MapNumber ) return;
	
	// 상점과 너무 멀리 떨어져 있으면 안된다.
	if( (lpObj->X < gObj[DealerNumber].X-5) || (lpObj->X > gObj[DealerNumber].X+5) || 
		(lpObj->Y < gObj[DealerNumber].Y-5) || (lpObj->Y > gObj[DealerNumber].Y+5))
	{
		return;
	}
	// 상인인지 체크하고
	//
	int ShopNum = gObj[DealerNumber].ShopNumber;

	if( gObj[DealerNumber].Type == OBJTYPE_NPC )
	{
		if( NpcTalk(&gObj[DealerNumber], lpObj) == 1 ) return;
		//if( gObj[DealerNumber].Class == NPC_GUILDMASTER )
		//	return;
	}

	// 0.96.40 (0x0041B67C): NPC 234 only replies with result 5 (in S5.4, the server division one)
	if( gObj[DealerNumber].Class == 234 )
	{
		pResult.h.c				= PMHCE_BYTE;
		pResult.h.headcode		= 0x30;
		pResult.h.size			= sizeof( pResult );
		pResult.result			= 0x05;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if( (gObj[DealerNumber].Type == OBJTYPE_NPC) && (ShopNum < 0) ) 
	{	// 딜러가 아니면..
		return;
	}

	if( ShopNum < 11 )	// 상점들 일땐..
	{
		// 아이템도 없으면 리턴
		if( ShopC[ShopNum].ItemCount < 1 ) 
		{
			if( rand()%2 )
				ChatTargetSend(&gObj[DealerNumber], lMsg.Get(1143), aIndex);	// 술은 팔지 않아요~
			else ChatTargetSend(&gObj[DealerNumber], lMsg.Get(1144), aIndex);	// 요즘엔 장사가 통 안되서요
			return;
		}
		// PK 라면..
		if( lpObj->m_PK_Level > PK_LEVEL_DEFAULT+1 )
		{
			if( rand()%2 )
				ChatTargetSend(&gObj[DealerNumber], lMsg.Get(1145), aIndex);	// 자네한테는 아무것도 팔지 않겠네..
			else ChatTargetSend(&gObj[DealerNumber], lMsg.Get(1146), aIndex);	// 더이상 팔 물건이 없다네.. 다른데 가서 알아보게
			return;
		}
	}


	if( gMerryXMasNpcEvent == 1)
	{
		if( rand()%6 == 0 )
			ChatTargetSend(&gObj[DealerNumber], lMsg.Get(1147), aIndex);	// 메리 크리스마스!!
	}
	
	if( gHappyNewYearNpcEvent == 1 )
	{
		if( rand()%6 == 0 )
			ChatTargetSend(&gObj[DealerNumber], lMsg.Get(1148), aIndex);	// 새해 복 많이 받으세요~
	}
		
	lpObj->TargetShopNumber = ShopNum;
	lpObj->m_IfState.use    = 1;
	lpObj->m_IfState.type   = I_SHOP;
	lpObj->m_ShopTime		= 0;

	pResult.h.c				= PMHCE_BYTE;
	pResult.h.headcode		= 0x30;
	pResult.h.size			= sizeof( pResult );
	pResult.result			= 0x00;

	if( ShopNum == 11 )	// 창고 스타일
	{
		// 0.96.40 (0x0041B8F2): one warehouse request at a time; m_ReqWarehouseOpen is cleared when the list arrives
		if( gObj[aIndex].m_ReqWarehouseOpen )
		{
			return;
		}
		gObj[aIndex].m_ReqWarehouseOpen = 1;

		lpObj->m_IfState.type   = I_WAREHOUSE;
		lpObj->m_IfState.state	= 0;
	}
	else if( ShopNum == 12 )
	{
		if( bCanChaosBox == TRUE )
		{
			lpObj->m_IfState.type   = I_CHAOSBOX;
			lpObj->m_IfState.state	= 0;
			pResult.result     = 0x03;
			// 0.96.40 (0x0041B97E): the four Devil Square invitation chances go in the reply
			pResult.level1     = (BYTE)gDQChaosSuccessRateLevel1;
			pResult.level2     = (BYTE)gDQChaosSuccessRateLevel2;
			pResult.level3     = (BYTE)gDQChaosSuccessRateLevel3;
			pResult.level4     = (BYTE)gDQChaosSuccessRateLevel4;
			DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			// SECURITY FIX (2026-12-03): the box always opens empty. Left over from a box that was not closed
			// by 0x87, its items would also come back to the inventory with the new transaction (audit N3).
			ChaosBoxInit(lpObj);
			lpObj->ChaosLock = FALSE;
			gObjInventoryTrans(lpObj->m_Index);

			// 0.96.40: logs the opening and what the character has in the inventory and the vault
			LogAddTD("[%s][%s] Open Chaos Box", lpObj->AccountID, lpObj->Name);
			gObjItemTextSave(lpObj);
			gObjWarehouseTextSave(lpObj);
		}
		else 
		{
		}
	}
	else 
	{
		// 상인이 맞다면...  상점번호를 보내주고.. 
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
	}
	
	if( ShopNum == 11 )	// 창고일때는 자신의 창고 아이템을 보내준다.
	{
		gObj[aIndex].WarehouseCount = 0;	// 0.96.40 (0x0041BA5C)
		GDGetWarehouseList(aIndex, gObj[aIndex].AccountID);
	}
	else if( ShopNum == 12 )
	{
	}
	else
	{
		// 상점의 아이템 리스트를 보낸다.
		lOfs  = 0;
		lOfs += sizeof( pShopItemCount );
		int size = lOfs+ShopC[ShopNum].SendItemDataLen;
		
		pShopItemCount.h.c			= PMHC_WORD;
		pShopItemCount.h.headcode	= 0x31;
		pShopItemCount.h.sizeH		= HIBYTE(size);
		pShopItemCount.h.sizeL		= LOBYTE(size);
		pShopItemCount.Type			= 0;
		pShopItemCount.count		= ShopC[ShopNum].ItemCount;
		memcpy(SendByte, &pShopItemCount, sizeof( pShopItemCount ));
		memcpy(SendByte+lOfs, ShopC[ShopNum].SendItemData, ShopC[ShopNum].SendItemDataLen);

		DataSend(aIndex, (LPBYTE)SendByte, size);
	}
}

// [0x31] 유저의 창고 아이템을 보낸다.
void GCUserWarehouseSend(LPOBJECTSTRUCT lpObj)
{
	PMSG_SHOPITEMCOUNT	pMsg;
	BYTE				SendByte[1024];
	
	if( lpObj->m_IfState.type != I_WAREHOUSE )
	{
		return;
	}
		
	// 창고였는데.. 사용중이었다면..
	if( lpObj->m_IfState.type == I_WAREHOUSE && lpObj->m_IfState.state == 1 )
	{
		return;
	}
	int lOfs = sizeof( pMsg );
	
	pMsg.h.c			= PMHC_WORD;
	pMsg.h.headcode		= 0x31;
	pMsg.count			= 0;
	pMsg.Type			= 0;

	for( int n=0; n<MAX_WAREHOUSEITEMS; n++)
	{
		if( lpObj->pWarehouse[n].IsItem() == TRUE )
		{
			*(SendByte+lOfs) = n;
			lOfs += 1;
			ItemByteConvert( (SendByte+lOfs), lpObj->pWarehouse[n]);
			lOfs += 4;
			pMsg.count++;
		}
	}
	pMsg.h.sizeH		= HIBYTE(lOfs);
	pMsg.h.sizeL		= LOBYTE(lOfs);
	memcpy(SendByte, &pMsg, sizeof( pMsg ));
	DataSend(lpObj->m_Index, (LPBYTE)SendByte, lOfs);

	GCWarehouseInventoryMoneySend( lpObj->m_Index, 0x01, lpObj->Money, lpObj->WarehouseMoney);
	//LogAdd("%s] %d %d %d", lpObj->Name, lpObj->m_IfState.type, lpObj->m_IfState.state);

	if( lpObj->m_IfState.type == I_WAREHOUSE )
	{
		lpObj->m_IfState.state	= 1;
		lpObj->WarehouseSave	= TRUE;
	}
}


//----------------------------------------------------------------------------
// [0x32] 상점에서 아이템 사기 요청 
void CGBuyRequestRecv(LPPMSG_BUYREQUEST lpMsg, int aIndex)
{
	LPOBJECTSTRUCT lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];
	
	PMSG_BUYRESULT	pResult;
	
	pResult.h.c			= PMHC_BYTE;
	pResult.h.headcode	= 0x32;
	pResult.h.size		= sizeof(pResult );
	pResult.Result		= 0xFF; // 일단 실패로..

	if( PacketCheckTime(lpObj) == FALSE ) {
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;	
	}
	// 종료중이면..
	if( gObj[aIndex].CloseType != -1 )
	{
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
	

	if( gObj[aIndex].m_ShopTime == 0 )
	{
		gObj[aIndex].m_ShopTime = 1;
	}
	
	// 상점에서 살수 있는 최대 시간을 넘었다.
	if( gObj[aIndex].m_ShopTime > 60 )
	{
		if( lpObj->m_IfState.use && lpObj->m_IfState.type == I_SHOP )
		{
			lpObj->TargetShopNumber = -1;
			lpObj->m_IfState.use    = 0;
			lpObj->m_IfState.type   = 0;
		}
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
	int tShop;

	// 자신이 요청하거나 거래중 일때 사기 안되게 일단막고
	// SECURITY FIX N13 (2026-12-03): buying/selling needs a shop window really open on the server (the
	// TalkRequest at the NPC sets it, with the distance and PK checks). Before, use==0 was accepted with
	// the old TargetShopNumber, so anyone could trade from anywhere.
	if( lpObj->m_IfState.use == 0 || lpObj->m_IfState.type != I_SHOP )
	{
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
	tShop = lpObj->TargetShopNumber;
	
	if( tShop < 0 || (tShop > MAX_SHOP-1) ) {
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
	if( lpMsg->Pos > MAX_SHOPITEM-1 ) {
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
	// 0.96.40 (0x0041BF90): buying does not go through gObjCanItemTouch (0.78 did)
	if( ShopC[tShop].m_item[lpMsg->Pos].IsItem() ==  TRUE )	// 아이템이 있으면 성공으로
	{		
		// 사용자의 레벨이 되는지 체크하고..
		// 등등등의 체크를 한다음..
		// 사용자가 돈이 있는지 체크하고.. 
		if( lpObj->Money < ShopC[tShop].m_item[lpMsg->Pos].m_BuyMoney ) 
		{
			pResult.Result = 0xFF; // FALSE
		}
		else 
		{
			int insertitem=1;

			if( ShopC[tShop].m_item[lpMsg->Pos].m_Type >= ITEM_POTION &&
				ShopC[tShop].m_item[lpMsg->Pos].m_Type <= ITEM_POTION+8)	// 사과및 물약 시리즈라면..

			{
				int shop_item_dur =  (int)ShopC[tShop].m_item[lpMsg->Pos].m_Durability;
				if( shop_item_dur == 0 )
					shop_item_dur = 1;

				if( gObjSearchItem(&gObj[aIndex], ShopC[tShop].m_item[lpMsg->Pos].m_Type, shop_item_dur) == TRUE )
				{
					insertitem = 0;
					lpObj->Money -= ShopC[tShop].m_item[lpMsg->Pos].m_BuyMoney;
					if( lpObj->Money < 0 ) lpObj->Money = 0;
					GCMoneySend(aIndex, lpObj->Money);
				}
			}			
			if( insertitem )
			{
				// 아이템을 사용자의 인벤토리에 넣어본다..
				pResult.Result = gObjShopBuyInventoryInsertItem(aIndex, ShopC[tShop].m_item[lpMsg->Pos]);
				if( pResult.Result != 0xFF )
				{
					ItemByteConvert(pResult.ItemInfo, ShopC[tShop].m_item[lpMsg->Pos]);
					lpObj->Money -= ShopC[tShop].m_item[lpMsg->Pos].m_BuyMoney;
					if( lpObj->Money < 0 ) lpObj->Money = 0;
					GCMoneySend(aIndex, lpObj->Money);
					// 사용자한테 산만큼 감소시키고..
					if( ShopC[tShop].m_item[lpMsg->Pos].m_serial == 0 ) 
						// 0.96.40 (0x0041C46B): text 482 carries the price paid, not the money left
						LogAddTD(lMsg.Get(482),lpObj->AccountID, lpObj->Name, tShop, ShopC[tShop].m_item[lpMsg->Pos].m_BuyMoney, ShopC[tShop].m_item[lpMsg->Pos].GetName());
				}
			}
		}
	}
	
	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
}

//----------------------------------------------------------------------------
// [0x33] 상점에서 아이템 팔기 요청
void CGSellRequestRecv(LPPMSG_SELLREQUEST lpMsg, int aIndex)
{	
	PMSG_SELLRESULT	pResult;
	LPOBJECTSTRUCT lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];
		
	pResult.h.c			= PMHC_BYTE;
	pResult.h.headcode  = 0x33;
	pResult.h.size		= sizeof( pResult );
	pResult.Result		= 0;
	pResult.Money		= 0;

	// 종료중이면..
	if( gObj[aIndex].CloseType != -1 )
	{
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	// 자신이 요청하거나 거래중 일때 팔기 안되게 막고
	// SECURITY FIX N13 (2026-12-03): buying/selling needs a shop window really open on the server (the
	// TalkRequest at the NPC sets it, with the distance and PK checks). Before, use==0 was accepted with
	// the old TargetShopNumber, so anyone could trade from anywhere.
	if( lpObj->m_IfState.use == 0 || lpObj->m_IfState.type != I_SHOP )
	{
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
		
	if( PacketCheckTime(lpObj) == FALSE ) {
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	int tShop = lpObj->TargetShopNumber;
	if( tShop < 0 || (tShop > MAX_SHOP-1) ) 
	{
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	// 0.96.40 (0x0041C6FA): two-argument gObjCanItemTouch, type 3
	if( gObjCanItemTouch(lpObj, 3) == FALSE )	// 아이템을 이동할 수 없다면
	{
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	// 자신의 인벤토리에서 판다...
	// 어떤 상점에서는 안살수도 있으니 나중에 체크해야 한다.
	if( lpMsg->Pos > MAX_INVENTORY-1 )
	{
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		LogAdd(lMsg.Get(483),lpMsg->Pos);
		return;
	}	
	if( lpObj->pInventory[lpMsg->Pos].m_Type == MAKE_ITEMNUM(14,11) ) // 행운의 상자는 안팔리게..
	{
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
	// 0.96.40 (0x0041C78F): quest item cannot be sold
	if( lpObj->pInventory[lpMsg->Pos].m_QuestItem )
	{
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
	if( lpObj->pInventory[lpMsg->Pos].m_Type == MAKE_ITEMNUM(14,12) ) // 이벤트 아이템 중..
	{
		if( lpObj->pInventory[lpMsg->Pos].m_Level == 1 )	// 하트 아이템
		{
			pResult.Result = 1;
			pResult.Money  = lpObj->Money;		
			gObjInventoryItemSet(aIndex, lpMsg->Pos, 0xFF);
			lpObj->pInventory[lpMsg->Pos].Clear();
			DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			//LoveHeartEventSend(aIndex, gObj[aIndex].AccountID, gObj[aIndex].Name );
			return;
		}
	}	

	if( lpObj->pInventory[lpMsg->Pos].IsItem() == FALSE )
	{	// 아이템이 없으면 에러지머.. 잘못된 인덱스		
		pResult.Result = 0;
		pResult.Money  = lpObj->Money;
		LogAdd(lMsg.Get(484), __FILE__, __LINE__, lpObj->Name, lpMsg->Pos);
		LogAdd("ID:%s CharID:%s ", lpObj->AccountID, lpObj->Name);
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
	}
	else // 만약 아이템이 있다면 삭제시키고... 돈도 그만큼 삭감시켜야겠지?? 
	{
		lpObj->pInventory[lpMsg->Pos].Value();
		//gObjInventoryItemSet(aIndex, lpMsg->Pos, 0xFF);
		lpObj->Money = gObjMoneyAddCapped(lpObj->Money, lpObj->pInventory[lpMsg->Pos].m_SellMoney);	// SECURITY FIX (2026-12-02): capped, int zen used to wrap to negative
		pResult.Result = 1;
		pResult.Money = lpObj->Money;
		
		// 수정 20020703-02
		// 0.96.40 (0x0041C8C9): text 485 carries the shop, the amount received (not the money left),
		// the durability and the excellent option bytes
		BYTE NewOption[8];
		ItemIsBufExOption(NewOption, &lpObj->pInventory[lpMsg->Pos]);
		LogAddTD(lMsg.Get(485),
			lpObj->AccountID, 
			lpObj->Name,
			tShop,
			lpObj->pInventory[lpMsg->Pos].m_SellMoney,
			lpObj->pInventory[lpMsg->Pos].GetName(),
			lpObj->pInventory[lpMsg->Pos].m_Level,
			lpObj->pInventory[lpMsg->Pos].m_Option1,
			lpObj->pInventory[lpMsg->Pos].m_Option2,
			lpObj->pInventory[lpMsg->Pos].m_Option3,
			lpObj->pInventory[lpMsg->Pos].m_Number,
			(BYTE)lpObj->pInventory[lpMsg->Pos].m_Durability,
			NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6]
			);
				
		//lpObj->pInventory[lpMsg->Pos].Clear();
		gObjInventoryDeleteItem(aIndex, lpMsg->Pos);

		if( lpMsg->Pos == EQUIPMENT_RING_RIGHT || lpMsg->Pos == EQUIPMENT_RING_LEFT)
		{
			gObjChangeUse(&gObj[aIndex]);
		}
		gObjMakePreviewCharSet(aIndex);

	}
	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
}

// 0.96.40 (0x0042AB20, 0x31): the client closed the NPC window. Leaves the shop (or any
// other window in use) without replying.
void CGCloseWindow(int aIndex)
{
	if( gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type )
	{
		// SECURITY FIX (2026-12-03): trade, vault and chaos box have their own close packets (0x3D, 0x82, 0x87),
		// which save or undo what was moved. Clearing them here left the vault unsaved and the chaos box
		// transaction open, so the item could be duplicated (audit N2/N3). The client never sends C1 31
		// with these windows open.
		if( gObj[aIndex].m_IfState.type == I_TRADE || gObj[aIndex].m_IfState.type == I_WAREHOUSE ||
			gObj[aIndex].m_IfState.type == I_CHAOSBOX )
		{
			return;
		}
		if( gObj[aIndex].m_IfState.type == I_SHOP )
		{
			gObj[aIndex].TargetShopNumber = -1;
		}
		gObj[aIndex].m_IfState.state = 0;
		gObj[aIndex].m_IfState.type  = 0;
		gObj[aIndex].m_IfState.use   = 0;
	}
}

// 0.96.40 (0x0041CD60; GetNeedMoneyItemDurRepaire in S5.4): how much repairing the item costs.
// -1 if the item has no durability, 0 if there is nothing to repair. The price comes from a third of the
// buy value: 3 * root * root of root * wear + 1; a broken item multiplies by the item's
// rate (AllRepaireMoneyRate) and repair done from the inventory (RequestPos 1) costs 5% more.
int GetNeedMoneyItemDurRepaire(CItem *DurItem, int RequestPos)
{
	int iMoney = 0;
	int type = DurItem->m_Type;
	float ItemDurability = (float)DurItem->m_Durability;

	if( type == MAKE_ITEMNUM(13,10) )
		return 0;

	if( HasItemDurability(type) )
	{
		float Durability;
		float RepaireMoney = 0;

		Durability = DurItem->m_BaseDurability;

		if( ItemDurability == Durability )
			return 0;

		float persent = 1.f - (ItemDurability/Durability);
		int sellmoney = DurItem->m_BuyMoney/3;

		if( sellmoney >= 1000 )
			sellmoney = sellmoney/100*100;
		else if( sellmoney >= 100 )
			sellmoney = sellmoney/10*10;

		float fRoot = (float)sqrt((double)sellmoney);
		float fRootRoot = (float)sqrt(sqrt((double)sellmoney));
		RepaireMoney = 3.f * fRoot * fRootRoot;
		RepaireMoney *= persent;
		RepaireMoney++;

		if( ItemDurability <= 0 )
		{
			RepaireMoney *= GetAllRepairItemRate(type);
		}

		if( RequestPos == 1 )
		{
			RepaireMoney += RepaireMoney*0.05f;
		}

		iMoney = (int)RepaireMoney;

		if( iMoney >= 1000 )
		{
			iMoney = iMoney/100*100;
		}
		else if( iMoney > 10 )
		{
			iMoney = iMoney/10*10;
		}
	}
	else
	{
		iMoney = -1;
	}
	return iMoney;
}

// 0.96.40 (0x0041CF60): repairs an item and replies 0x34 with the remaining money (0 if it did not
// repair). Not repaired: group 14, 13/0 to 13/3, 13/10, 12/7 to 12/31, bolt and arrow.
void ItemDurRepaire(LPOBJECTSTRUCT lpObj, CItem *DurItem, int pos, int RequestPos)
{
	PMSG_ITEMDURREPAIR_RESULT pResult;

	PHeadSetB((LPBYTE)&pResult, 0x34, sizeof( pResult ));

	int itemtype = DurItem->m_Type;

	if( itemtype >= MAKE_ITEMNUM(14,0) ||
		(itemtype >= MAKE_ITEMNUM(13,0) && itemtype <= MAKE_ITEMNUM(13,3)) ||
		itemtype == MAKE_ITEMNUM(13,10) ||
		(itemtype >= MAKE_ITEMNUM(12,7) && itemtype <= MAKE_ITEMNUM(12,31)) ||
		itemtype == MAKE_ITEMNUM(4,7) ||
		itemtype == MAKE_ITEMNUM(4,15) )
	{
		pResult.Money = 0;
		DataSend(lpObj->m_Index, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	int result = GetNeedMoneyItemDurRepaire(DurItem, RequestPos);

	if( result <= 0 )
	{
		pResult.Money = 0;
		DataSend(lpObj->m_Index, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if( (lpObj->Money-result) < 1 )
	{
		pResult.Money = 0;
	}
	else
	{
		lpObj->Money -= result;
		pResult.Money = lpObj->Money;

		DurItem->m_Durability = (float)((int)DurItem->m_BaseDurability);
		DurItem->Convert(DurItem->m_Type, DurItem->m_Option1, DurItem->m_Option2, DurItem->m_Option3, DurItem->m_NewOption, 1);

		GCItemDurSend(lpObj->m_Index, pos, (BYTE)DurItem->m_Durability, 0);
	}
	DataSend(lpObj->m_Index, (LPBYTE)&pResult, pResult.h.size);
}

// 0.96.40 (0x0041D170, 0x34): item repair. Position 0xFF repairs everything; Requestpos 1 is
// repair from the inventory, only from level 50.
void CGModifyRequestItem(LPBYTE aRecv, int aIndex)
{
	LPPMSG_ITEMDURREPAIR lpMsg = (LPPMSG_ITEMDURREPAIR)aRecv;
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	PMSG_ITEMDURREPAIR_RESULT pResult;

	PHeadSetB((LPBYTE)&pResult, 0x34, sizeof( pResult ));
	pResult.Money = 0;

	if( gObj[aIndex].CloseType != -1 )
	{
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
}

	if( PacketCheckTime(lpObj) == FALSE )
	{
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if( lpMsg->Requestpos == 1 && gObj[aIndex].Level < 50 )
	{
		pResult.Money = 0;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	// SECURITY FIX N13 (2026-12-03): Requestpos 0 is the repair at the NPC; it needs the NPC shop window
	// open (the player is next to the NPC). Before, it worked from anywhere and skipped the level 50 rule.
	if( lpMsg->Requestpos > 1 )
	{
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
	if( lpMsg->Requestpos == 0 &&
		( lpObj->m_IfState.use == 0 || lpObj->m_IfState.type != I_SHOP ||
		  lpObj->TargetShopNumber < 0 || lpObj->TargetShopNumber > MAX_SHOP-1 ) )
	{
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if( lpMsg->Position == 0xFF )
	{
		for( int n = 0; n < MAX_INVENTORY; n++ )
		{
			if( lpObj->pInventory[n].IsItem() )
			{
				ItemDurRepaire(lpObj, &lpObj->pInventory[n], n, lpMsg->Requestpos);
			}
		}
		gObjCalCharacter(lpObj->m_Index);
		return;
	}

	if( lpMsg->Position > MAX_INVENTORY-1 )
	{
		return;
	}

	ItemDurRepaire(lpObj, &lpObj->pInventory[lpMsg->Position], lpMsg->Position, lpMsg->Requestpos);
	gObjCalCharacter(lpObj->m_Index);
}
