//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLITEM.CPP
// Split out of protocol.cpp in T04: pick up, drop, move and equip item (T32). Functions moved unchanged.
//----------------------------------------------------------------------------
#include "stdafx.h"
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
#include "BloodCastle.h"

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


// 0.96.40: 0x25 is 9 bytes (C1 09 25 NumH NumL and the item's 4), at 0x0041A151 and 0x0041B3FA
static_assert(sizeof(PMSG_USEREQUIPMENTCHANGED) == 9, "PMSG_USEREQUIPMENTCHANGED: ItemInfo tem 4 bytes no 0.96.40");

extern void gSetBattleTeamMaster(int ground, int team, char * szname, LPGUILD_INFO lpGuild);
extern void gObjChaosItemSet(int aIndex, int itempos, BYTE set_byte);
extern BYTE gObjChaosBoxInsertItemPos(int aIndex, CItem item, int pos, int source);

//----------------------------------------------------------------------------
// 아이템을 주웠다는 요청이 오면 처리결과를 알린다.
//----------------------------------------------------------------------------
void CGItemGetRequest(LPPMSG_ITEMGETREQUEST lpMsg, int aIndex)
{
	int  item_num;
	int  map_num;
	PMSG_ITEMGETRESULT	pResult;

	pResult.h.c        = PMHCE_BYTE;
	pResult.h.headcode = 0x22;
	pResult.h.size     = sizeof( pResult );
	pResult.result     = 0xFF;

	if( gObjIsConnected(aIndex) == FALSE )
	{
		CloseClient ( aIndex );
		return;
	}

	// 종료중이면 아이템 가질수 없게
	if( gObj[aIndex].CloseType != -1 ) 
	{
		return;
	}
	
	// 거래&창고&카오스박스... 사용 중 일때는 아이템 습득을 할 수 없게..
	if( gObj[aIndex].m_IfState.use )
	{
		if( gObj[aIndex].m_IfState.type != I_SHOP )
		{
			GCServerMsgStringSend(lMsg.Get(1118), aIndex, 1);
			pResult.result = 0xFF;
			pResult.h.size -= 4;
			DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
			//return;
		}
	}


	//if( PacketCheckTime(&gObj[aIndex]) == FALSE ) return;

	item_num = MAKEWORD(lpMsg->NumberL, lpMsg->NumberH);
	if( !CHECK_LIMIT(item_num, MAX_MAPITEM ) ) 
	{
		LogAdd("error-L3 : %s %d", __FILE__, __LINE__);		
		pResult.result = 0xFF;
		pResult.h.size -= 4;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	map_num = gObj[aIndex].MapNumber;
	if( !CHECK_LIMIT(map_num, MAX_MAP ) ) 
	{
		LogAdd("error-L3 : %s %d", __FILE__, __LINE__);
		//return;
		pResult.result = 0xFF;
		pResult.h.size -= 4;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	int type, level, special;
	char szItemName[50];

	CMapItem * lpItem = (CMapItem*)(&MapC[map_num].m_cItem[item_num]);
	

	// 아이템이 있으면..
	if( lpItem->IsItem() == TRUE )
	{
		// 0.96.40 (0x00418905): a quest item cannot be picked up if there is already one of the same type in the inventory
		if( lpItem->m_QuestItem )
		{
			int itemcnt = gObjGetItemCountInInventory(aIndex, lpItem->m_Type);
			if( itemcnt > 0 )
			{
				LogAdd("[Quest] Too many have quest item [%s][%s] (%s) %d",
					gObj[aIndex].AccountID, gObj[aIndex].Name, lpItem->GetName(), itemcnt);
				pResult.result = 0xFF;
				pResult.h.size -= 4;
				DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
				return;
			}
		}

		type = lpItem->m_Type;
		level = lpItem->m_Level;
		special = lpItem->m_Special[0];
		
		/*lpItem->m_UserIndex = 0;
		// 아이템이 자신것이 아니라면.. 취소를 보낸다.
		if( lpItem->m_UserIndex != aIndex )
		{
			pResult.result = 0xFF;
			pResult.h.size -= 4;
			DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			LogAddL("error-L3 : 자신의 아이템이 아니다.%s %d/%d", gObj[aIndex].Name, aIndex, lpItem->m_UserIndex);
			return;
		}
		*/
		
		strcpy( szItemName, lpItem->GetName());

		// 돈일땐..
		if( lpItem->m_Type == GOLD_TYPE_INDEX )
		{
			if( MapC[map_num].ItemGive(aIndex, item_num) == TRUE )
			{
				WORD hiWord, loWord;

				gObj[aIndex].Money = gObjMoneyAddCapped(gObj[aIndex].Money, lpItem->m_BuyMoney);	// SECURITY FIX (2026-12-02): capped, int zen used to wrap to negative
				pResult.result = 0xFE;
				hiWord = HIWORD(gObj[aIndex].Money);
				loWord = LOWORD(gObj[aIndex].Money);
				pResult.Data[0] = HIBYTE(hiWord);
				pResult.Data[1] = LOBYTE(hiWord);
				pResult.Data[2] = HIBYTE(loWord);
				pResult.Data[3] = LOBYTE(loWord);
				//LogAddTD("[%s][%s] 돈 줍기 (돈:%d/%d)",gObj[aIndex].AccountID, gObj[aIndex].Name, lpItem->m_BuyMoney, gObj[aIndex].Money);
			}
			DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		}
		else 
		{
			/*int insertitem = 1;

			if( lpItem->m_Type >= ITEM_POTION &&
				lpItem->m_Type <= ITEM_POTION+8)	// 사과및 물약 시리즈라면..
			{
				int item_dur = (int)lpItem->m_Durability;
				if( item_dur == 0 )
					item_dur = 1;
					
				if( gObjSearchItem(&gObj[aIndex], lpItem->m_Type, item_dur) == TRUE )
				{
					if( MapC[map_num].ItemGive(aIndex, item_num) == TRUE )
					{
						insertitem = 0;
						pResult.result = 0xFF;
						pResult.h.size -= 1;
						wsGServer.DataSend(aIndex, (char*)&pResult, pResult.h.size);
						LogAddTD("[%s][%s][%d]%d/%d 겹치기   Serial:%d (%s:%d/level:%d/skill:%d/op2:%d/op3:%d)",gObj[aIndex].AccountID, gObj[aIndex].Name, map_num, gObj[aIndex].X, gObj[aIndex].Y, lpItem->m_Number, szItemName, type, level, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3);
					}
				}
			}
			if( insertitem )
			{*/
				// 아이템이 들어갈 자리가 있나?
				pResult.result = gObjInventoryInsertItemTemp(&gObj[aIndex], lpItem);
		
				if( pResult.result != 0xFF ) 
				{
					ItemByteConvert(pResult.Data, lpItem->m_Type, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, (BYTE)lpItem->m_Level, (BYTE)lpItem->m_Durability, lpItem->m_NewOption);
					if( MapC[map_num].ItemGive(aIndex, item_num) == TRUE )
					{
						BYTE Ret = gObjInventoryInsertItem(aIndex, lpItem);
						if(Ret == 0xFF)
						{
							pResult.result = 0xFF;
						}
						// 0.96.40 (0x00418BFB): the item goes with the 4 bytes; 0.78 removed one (pResult.h.size -= 1)
						DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);

						if( Ret == 0xFF) 
						{
							GCItemListSend(aIndex);
							//GCServerMsgStringSend("아이템 중복 코드 확인으로 인해 삭제되었습니다.", aIndex, 1);
						}
						else
						{
							// 0.96.40: text 477 also carries the excellent option bytes (ItemIsBufExOption, 0x0045DC00)
							BYTE NewOption[8];
							ItemIsBufExOption(NewOption, (CItem*)lpItem);
							LogAddTD(lMsg.Get(477),gObj[aIndex].AccountID, gObj[aIndex].Name, map_num, gObj[aIndex].X, gObj[aIndex].Y, lpItem->m_Number, szItemName, type, level, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3,
								NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6]);

							// Blood Castle (0x00418D2E): whoever picked up the Archangel's weapon
							if( map_num > 10 && map_num < 17 && g_BloodCastle.CheckQuestItemSerial(map_num-MAP_INDEX_BLOODCASTLE1, lpItem) )
							{
								g_BloodCastle.m_BridgeData[map_num-MAP_INDEX_BLOODCASTLE1].m_iBC_QUEST_ITEM_USER_INDEX = gObj[aIndex].m_Index;

								char szTempMsg[128];
								switch( lpItem->m_Level )
								{
								case 0 :
									wsprintf(szTempMsg, lMsg.Get(1174), gObj[aIndex].Name);
									g_BloodCastle.SendNoticeMessage(gObj[aIndex].MapNumber-MAP_INDEX_BLOODCASTLE1, szTempMsg);
									break;
								case 1 :
									wsprintf(szTempMsg, lMsg.Get(1175), gObj[aIndex].Name);
									g_BloodCastle.SendNoticeMessage(gObj[aIndex].MapNumber-MAP_INDEX_BLOODCASTLE1, szTempMsg);
									break;
								case 2 :
									wsprintf(szTempMsg, lMsg.Get(1176), gObj[aIndex].Name);
									g_BloodCastle.SendNoticeMessage(gObj[aIndex].MapNumber-MAP_INDEX_BLOODCASTLE1, szTempMsg);
									break;
								default :
									szTempMsg[0] = 0;
									break;
								}

								LogAddTD("[Blood Castle] (%d) (Account:%s, Name:%s) picked up Angel King's Weapon (%d)",
									map_num-MAP_INDEX_BLOODCASTLE1+1,
									gObj[aIndex].AccountID,
									gObj[aIndex].Name,
									lpItem->m_Level
									);
							}
						}
					}
					else
					{
						// 아이템을 누가 그새 먹었다.
						pResult.result = 0xFF;
						pResult.h.size -= 4;
						DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
					}
				}
				else 
				{
					pResult.result = 0xFF;
					pResult.h.size -= 4;
					DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
				}
			//}
		}		
	}
	else 
	{
		pResult.h.size -= 4;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
//		LogAdd("error-L3 : %s %d", __FILE__, __LINE__);
	}
}

//----------------------------------------------------------------------------
// [0x23] 유저가 아이템을 버리겠다고 요청 
// type : 0 = 버리기 
//        1 = 죽어서 떨구기
//----------------------------------------------------------------------------
BOOL CGItemDropRequest(LPPMSG_ITEMTHROW lpMsg, int aIndex, int drop_type)
{
	int CopyItem=0;

	if( PacketCheckTime(&gObj[aIndex]) == FALSE ) return FALSE;

	PMSG_ITEMTHROW_RESULT pResult;

	PHeadSetB((LPBYTE)&pResult, 0x23, sizeof( pResult ));
	pResult.Result		= 0x01;
	pResult.Ipos		= lpMsg->Ipos;		

	// 거래&창고&카오스박스... 사용 중 일때는 아이템을 버릴 수 없다.
	if( gObj[aIndex].m_IfState.use )
	{
		if( gObj[aIndex].m_IfState.type != I_SHOP ) 
		{
			pResult.Result = 0x00;
			return FALSE;
		}
	}
	
	// 0.96.40 (CGItemDropRequest, 0x004191B0): before the usual test there is an identical one only for outside Blood Castle
	if( !CHECK_BLOODCASTLE(gObj[aIndex].MapNumber) )
	{
		if( gObj[aIndex].CloseType != -1 )
		{
			pResult.Result = 0x00;
		}
	}

	// 종료중이면 드롭안되게..
	if( gObj[aIndex].CloseType != -1 ) 
	{
		pResult.Result = 0x00;		
	}
	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];

	if( lpMsg->Ipos == 0xFF ) 
	{
		LogAdd("error:%s %d", __FILE__, __LINE__);
		pResult.Result = 0x00;
	}
	
	// SECURITY FIX (2026-12-02): the result was set to 0 but pInventory[Ipos] was still read below with
	// Ipos up to 255 (the inventory has 76 slots). Stop here instead.
	if( lpMsg->Ipos < 0 || lpMsg->Ipos > MAX_INVENTORY-1 ) 
	{
		pResult.Result = 0x00;
		return FALSE;
	}
	
	// 0.96.40 (0x0041932C): two-argument gObjCanItemTouch, type 0
	if( gObjCanItemTouch(lpObj, 0) == FALSE )	// 아이템을 이동할 수 없다면
	{
		pResult.Result = 0x00;
	}

	// SECURITY FIX N26 (2026-12-03): the drop point comes from the client and was never compared with the
	// character: an item could be dropped anywhere on the map (remote hand-over to someone waiting there).
	// The client drops where the mouse points, inside the visible area, so the limit is the view range.
	if( abs((int)lpMsg->px - (int)lpObj->X) > 15 || abs((int)lpMsg->py - (int)lpObj->Y) > 15 )
	{
		pResult.Result = 0x00;
	}

	// 0.96.40 (IsItem at 0x00419392): in Icarus you cannot drop what keeps the character in the air
	if( gObj[aIndex].MapNumber == 10 )
	{
		if( lpMsg->Ipos == EQUIPMENT_HELPER )
		{
			if( lpObj->pInventory[lpMsg->Ipos].m_Type == MAKE_ITEMNUM(13,3) )
			{	// Dinorant only comes off if there is a wing
				if( !lpObj->pInventory[EQUIPMENT_WING].IsItem() )
				{
					pResult.Result = 0x00;
				}
			}
		}
		else if( lpMsg->Ipos == EQUIPMENT_WING )
		{	// wing only comes off if there is a Dinorant
			if( lpObj->pInventory[EQUIPMENT_HELPER].m_Type != MAKE_ITEMNUM(13,3) )
			{
				pResult.Result = 0x00;
			}
		}
	}

	// 0.96.40 (IsExtItem at 0x00419558): valuable items do not go to the ground: 13/0 to 13/3, Bless, Soul and Life,
	// wing 12/0 to 12/6, Chaos (12/15), item +5 or more below group 12 and excellent
	if( (lpObj->pInventory[lpMsg->Ipos].m_Type >= ITEM_HELPER &&
		 lpObj->pInventory[lpMsg->Ipos].m_Type <= ITEM_HELPER+3 ) ||
		(lpObj->pInventory[lpMsg->Ipos].m_Type == ITEM_POTION+13 ||
		 lpObj->pInventory[lpMsg->Ipos].m_Type == ITEM_POTION+14 ||
		 lpObj->pInventory[lpMsg->Ipos].m_Type == ITEM_POTION+16 ) ||
		(lpObj->pInventory[lpMsg->Ipos].m_Type >= ITEM_WING &&
		 lpObj->pInventory[lpMsg->Ipos].m_Type <= ITEM_WING+6 ) ||
		(lpObj->pInventory[lpMsg->Ipos].m_Type == ITEM_WING+15 ) ||
		((lpObj->pInventory[lpMsg->Ipos].m_Level > 4 && lpObj->pInventory[lpMsg->Ipos].m_Type < ITEM_WING) ||
		 (lpObj->pInventory[lpMsg->Ipos].IsExtItem()) ) )
	{
		pResult.Result = 0x00;
	}

	if( pResult.Result == 0x01 )
	{
		// 0.96.40 (0x0041959A): texts 479 and 480 carry the excellent option bytes (Ex:[...])
		BYTE NewOption[8];
		ItemIsBufExOption(NewOption, &lpObj->pInventory[lpMsg->Ipos]);

		int map_num = lpObj->MapNumber;	
		int type    = lpObj->pInventory[lpMsg->Ipos].m_Type;
		int level   = lpObj->pInventory[lpMsg->Ipos].m_Level;
		float dur   = lpObj->pInventory[lpMsg->Ipos].m_Durability;
		int ret     = lpObj->pInventory[lpMsg->Ipos].IsItem();
		BYTE Option1= lpObj->pInventory[lpMsg->Ipos].m_Option1;
		BYTE Option2= lpObj->pInventory[lpMsg->Ipos].m_Option2;
		BYTE Option3= lpObj->pInventory[lpMsg->Ipos].m_Option3;
		BYTE NOption= lpObj->pInventory[lpMsg->Ipos].m_NewOption;	// 0.96.40: goes to ItemDrop
		DWORD s_num = lpObj->pInventory[lpMsg->Ipos].m_Number;

		DWORD item_number = lpObj->pInventory[lpMsg->Ipos].m_Number;
		char szItemName[50]="Item";
		
		if( gObjInventorySearchSerialNumber(lpObj, item_number) == FALSE )
		{
			CopyItem = 1;
			pResult.Result = 0x00;
			ret = FALSE;
		}
		// 사용자가 버리려고 하는 아이템이 존재하는 아이템인가?	
		if( ret == TRUE ) 
		{		
			strcpy( szItemName, lpObj->pInventory[lpMsg->Ipos].GetName());
			
			if( type == MAKE_ITEMNUM(14,11) ) // 행운의 상자이면..
			{
				gObjInventoryDeleteItem(aIndex, lpMsg->Ipos);
				pResult.Result = 0x01;
				// 0.96.40 (after the gObjInventoryDeleteItem at 0x0041976E): the level of 14/11 tells which event box it is
				if( level == 1 )
				{
					StarOfXMasOpenEven(&gObj[aIndex]);
					LogAddTD("[%s][%s][%d]%d/%d Used box of StarOfXMas Serial:%d (%s:%d/level:%d/skill:%d/op2:%d/op3:%d)",lpObj->AccountID, lpObj->Name,lpObj->MapNumber, lpObj->X, lpObj->Y, s_num, szItemName, type, level, Option1, Option2, Option3);
				}
				else if( level == 2 )
				{
					FireCrackerOpenEven(&gObj[aIndex]);
					LogAddTD("[%s][%s][%d]%d/%d Used box of FireCracker Serial:%d (%s:%d/level:%d/skill:%d/op2:%d/op3:%d)",lpObj->AccountID, lpObj->Name,lpObj->MapNumber, lpObj->X, lpObj->Y, s_num, szItemName, type, level, Option1, Option2, Option3);
				}
				else if( level == 3 )
				{
					HeartOfLoveOpenEven(&gObj[aIndex]);
					LogAddTD("[%s][%s][%d]%d/%d Used box of HeartOfLove Serial:%d (%s:%d/level:%d/skill:%d/op2:%d/op3:%d)",lpObj->AccountID, lpObj->Name,lpObj->MapNumber, lpObj->X, lpObj->Y, s_num, szItemName, type, level, Option1, Option2, Option3);
				}
				else if( level == 6 )
				{
					GoldMedalOpenEven(&gObj[aIndex]);
					LogAddTD("[%s][%s][%d]%d/%d Used box of GoldMedal Serial:%d (%s:%d/level:%d/skill:%d/op2:%d/op3:%d)",lpObj->AccountID, lpObj->Name,lpObj->MapNumber, lpObj->X, lpObj->Y, s_num, szItemName, type, level, Option1, Option2, Option3);
				}
				else if( level == 5 )
				{
					SilverMedalOpenEven(&gObj[aIndex]);
					LogAddTD("[%s][%s][%d]%d/%d Used box of SilverMedal Serial:%d (%s:%d/level:%d/skill:%d/op2:%d/op3:%d)",lpObj->AccountID, lpObj->Name,lpObj->MapNumber, lpObj->X, lpObj->Y, s_num, szItemName, type, level, Option1, Option2, Option3);
				}
				else if( level == 7 )
				{
					EventChipOpenEven(&gObj[aIndex]);
					LogAddTD("[%s][%s][%d]%d/%d Used box of EventChip Serial:%d (%s:%d/level:%d/skill:%d/op2:%d/op3:%d)",lpObj->AccountID, lpObj->Name,lpObj->MapNumber, lpObj->X, lpObj->Y, s_num, szItemName, type, level, Option1, Option2, Option3);
				}
				else if( level == 8 )
				{
					EledoradoBoxOpenEven(&gObj[aIndex], level, 2, 50000);
					LogAddTD("[%s][%s][%d]%d/%d Used box of ElradoraBox-8 Serial:%d (%s:%d/level:%d/skill:%d/op2:%d/op3:%d)",lpObj->AccountID, lpObj->Name,lpObj->MapNumber, lpObj->X, lpObj->Y, s_num, szItemName, type, level, Option1, Option2, Option3);
				}
				else if( level == 9 )
				{
					EledoradoBoxOpenEven(&gObj[aIndex], level, 2, 100000);
					LogAddTD("[%s][%s][%d]%d/%d Used box of ElradoraBox-9 Serial:%d (%s:%d/level:%d/skill:%d/op2:%d/op3:%d)",lpObj->AccountID, lpObj->Name,lpObj->MapNumber, lpObj->X, lpObj->Y, s_num, szItemName, type, level, Option1, Option2, Option3);
				}
				else if( level == 10 )
				{
					EledoradoBoxOpenEven(&gObj[aIndex], level, 2, 150000);
					LogAddTD("[%s][%s][%d]%d/%d Used box of ElradoraBox-10 Serial:%d (%s:%d/level:%d/skill:%d/op2:%d/op3:%d)",lpObj->AccountID, lpObj->Name,lpObj->MapNumber, lpObj->X, lpObj->Y, s_num, szItemName, type, level, Option1, Option2, Option3);
				}
				else if( level == 11 )
				{
					EledoradoBoxOpenEven(&gObj[aIndex], level, 1, 200000);
					LogAddTD("[%s][%s][%d]%d/%d Used box of ElradoraBox1-11 Serial:%d (%s:%d/level:%d/skill:%d/op2:%d/op3:%d)",lpObj->AccountID, lpObj->Name,lpObj->MapNumber, lpObj->X, lpObj->Y, s_num, szItemName, type, level, Option1, Option2, Option3);
				}
				else if( level == 12 )
				{
					EledoradoBoxOpenEven(&gObj[aIndex], level, 0, 250000);
					LogAddTD("[%s][%s][%d]%d/%d Used box of ElradoraBox1-12 Serial:%d (%s:%d/level:%d/skill:%d/op2:%d/op3:%d)",lpObj->AccountID, lpObj->Name,lpObj->MapNumber, lpObj->X, lpObj->Y, s_num, szItemName, type, level, Option1, Option2, Option3);
				}
				else
				{
					LuckyBoxOpenEven(&gObj[aIndex]);
					LogAddTD(lMsg.Get(478),lpObj->AccountID, lpObj->Name,lpObj->MapNumber, lpObj->X, lpObj->Y, s_num, szItemName, type, level, Option1, Option2, Option3);
				}
			}
			else
			{	//
				// 아이템을 버릴 자리가 있는가??
				// 0.96.40 (0x00419E87): the item is reserved for whoever dropped it, except potions 14/0 to 14/10,
				// bolt (4/7) and arrow (4/15); the excellent option goes along
				int aAntiLootIndex = aIndex;

				if( ( type >= MAKE_ITEMNUM(14, 0) && type <= MAKE_ITEMNUM(14, 10) ) ||
					type == MAKE_ITEMNUM(4, 7) ||
					type == MAKE_ITEMNUM(4, 15) )
				{
					aAntiLootIndex = -1;
				}

				if( MapC[map_num].ItemDrop(type, level, dur, lpMsg->px, lpMsg->py, Option1, Option2, Option3, NOption, item_number, aAntiLootIndex) == TRUE )
				{   // 아이템 버리기에 성공하면..
					gObjInventoryDeleteItem(aIndex, lpMsg->Ipos);
					pResult.Result = 0x01;
					if( drop_type == 0 )
						LogAddTD(lMsg.Get(479),lpObj->AccountID, lpObj->Name,lpObj->MapNumber, lpObj->X, lpObj->Y, s_num, szItemName, type, level, Option1, Option2, Option3,
							NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6]);
					else LogAddTD(lMsg.Get(480),lpObj->AccountID, lpObj->Name,lpObj->MapNumber, lpObj->X, lpObj->Y, s_num, szItemName, type, level, Option1, Option2, Option3,
							NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6]);

				}
				else
				{
					// 버릴수 없다.
					pResult.Result = 0x00;
				}
			}
		}
		else {
			LogAdd(lMsg.Get(481));
			pResult.Result = 0x00;
		}
		
	}
	
	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);

	if( CopyItem )
	{
		GCItemListSend(aIndex);
	}

	if( pResult.Result == 0x01 )
	{
		// 장비를 교체 했다면 
		if( lpMsg->Ipos < MAX_EQUIPMENT ) 
		{
			if( lpMsg->Ipos == EQUIPMENT_RING_RIGHT || lpMsg->Ipos == EQUIPMENT_RING_LEFT)
			{
				gObjChangeUse(&gObj[aIndex]);
			}
			gObjMakePreviewCharSet(aIndex);
			
			PMSG_USEREQUIPMENTCHANGED	pChange;
			
			PHeadSetB((LPBYTE)&pChange, 0x25, sizeof( pChange ));
			pChange.NumberH    = HIBYTE( aIndex );
			pChange.NumberL	   = LOBYTE( aIndex );
						
			// 0.96.40 (0x0041A1B4): 0x25 carries the whole item (4 bytes); the second is replaced by position and level
			ItemByteConvert(pChange.ItemInfo, lpObj->pInventory[lpMsg->Ipos]);
			pChange.ItemInfo[1] = lpMsg->Ipos<<4;
			pChange.ItemInfo[1]|= LevelSmallConvert(aIndex, lpMsg->Ipos)&0x0F;
			
			DataSend(aIndex, (LPBYTE)&pChange, pChange.h.size);
			MsgSendV2(lpObj, (LPBYTE)&pChange, pChange.h.size);
		}
	}
	return pResult.Result;
}

// [0x24] 아이템 이동 결과 보냄
void GCItemMoveResultSend(int aIndex, BYTE result, BYTE pos, BYTE ItemInfo[])
{
	PMSG_INVENTORYITEMMOVE_RESULT	pMsg;

	pMsg.h.c			= PMHCE_BYTE;
	pMsg.h.headcode		= 0x24;
	pMsg.h.size			= sizeof(pMsg);
	pMsg.result			= result;
	pMsg.Pos			= pos;
	pMsg.ItemInfo[0]    = ItemInfo[0];
	pMsg.ItemInfo[1]    = ItemInfo[1];
	pMsg.ItemInfo[2]    = ItemInfo[2];
	pMsg.ItemInfo[3]    = ItemInfo[3];
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}


//----------------------------------------------------------------------------
// [0x24] 유저가 아이템 장착 요구(인벤토리에서 아이템 이동간에도 사용)
void CGInventoryItemMove(LPPMSG_INVENTORYITEMMOVE lpMsg, int aIndex)
{
	BYTE result;
	BYTE ItemInfo[4];
	
	if( PacketCheckTime(&gObj[aIndex]) == FALSE ) 
	{
		//GCResultSend(aIndex, 0x24, 0xFF);
		GCItemMoveResultSend(aIndex, 0xFF, 0, ItemInfo);
		return;
	}
	if( gObjIsConnectedGP(aIndex) == FALSE ) 
	{
		LogAddC(LOGC_RED, "[%s][%d] error-L3", __FILE__,__LINE__);
		GCItemMoveResultSend(aIndex, 0xFF, 0, ItemInfo);
		return;
	}

	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];
	int it_type = 0;

	// 0.96.40 (CGInventoryItemMove, 0x0041A6F0): while the warehouse is being opened no item moves
	if( lpObj->m_ReqWarehouseOpen )
	{
		LogAddC(LOGC_RED, "[%s][%d] error-L3", __FILE__,__LINE__);
		GCItemMoveResultSend(aIndex, 0xFF, 0, ItemInfo);
		return;
	}

	int source = lpMsg->source_item_num;
	int target = lpMsg->target_item_num;

	// 0.96.40 (CGInventoryItemMove, 0x0041A6F0): two-argument gObjCanItemTouch; 6 with the warehouse, 8 inside the inventory
	if( lpMsg->tFlag == 2 || lpMsg->sFlag == 2 )
		it_type = I_WAREHOUSE;
	if( lpMsg->tFlag == 0 && lpMsg->sFlag == 0 )
		it_type = 8;

	if( gObjCanItemTouch(lpObj, it_type) == FALSE )	// 아이템을 이동할 수 없다면
	{
		// with the lock, only bolt (4/7) and arrow (4/15) from inventory to equipment
		if( lpMsg->sItemInfo[0] == MAKE_ITEMNUM(4, 7) || lpMsg->sItemInfo[0] == MAKE_ITEMNUM(4, 15) )
		{
			if( target >= MAX_EQUIPMENT || source < MAX_EQUIPMENT )
			{
				GCItemMoveResultSend(aIndex, 0xFF, 0, ItemInfo);
				return;
			}
		}
		else
		{
			GCItemMoveResultSend(aIndex, 0xFF, 0, ItemInfo);
			return;
		}
	}

	if( lpObj->DieRegen ) 
	{
		// 죽어 있는 중에는 사용이 불가능 하다.
		GCItemMoveResultSend(aIndex, 0xFF, 0, ItemInfo);
		return;
	}

	ItemInfo[0] = lpMsg->sItemInfo[0];
	ItemInfo[1] = lpMsg->sItemInfo[1];
	ItemInfo[2] = lpMsg->sItemInfo[2];
	ItemInfo[3] = lpMsg->sItemInfo[3];

	if( lpMsg->sFlag == 3 || lpMsg->tFlag == 3 )		// 카오스박스 사용중이 아닐땐 아이템 이동이 안되게..
	{
		if( lpObj->m_IfState.use < 1 || lpObj->m_IfState.type != I_CHAOSBOX ) 
		{
			GCItemMoveResultSend(aIndex, 0xFF, 0, ItemInfo);
			LogAdd("[%s][%s] error-L1 : used not Chaosbox", gObj[aIndex].AccountID, gObj[aIndex].Name);
			return;
		}
		if( lpObj->ChaosLock == TRUE )	// 믹스 중이면 이동이 안되게..
		{
			LogAddTD("[%s][%s] error-L3 : CBMixing", gObj[aIndex].AccountID, gObj[aIndex].Name);	// 0.96.40: LogAddTD
			GCItemMoveResultSend(aIndex, 0xFF, 0, ItemInfo);
			return;
		}
	}
	if( lpMsg->sFlag == 2 || lpMsg->tFlag == 2 )		// 창고 사용중이 아닐땐 아이템 이동이 안되게..
	{
		if( lpObj->m_IfState.use < 1 || lpObj->m_IfState.type != I_WAREHOUSE ) 
		{
			GCItemMoveResultSend(aIndex, 0xFF, 0, ItemInfo);
			LogAdd("[%s][%s] error-L1 : used not Warehouse", gObj[aIndex].AccountID, gObj[aIndex].Name);
			return;
		}
	}

	// 2002/09/09 추가 
	// 거래창에서 인벤토리로 옮길시에 거래중인가 체크 되도록..
	if( lpMsg->sFlag == 1 && lpMsg->tFlag == 0 )
	{
		if( lpObj->m_IfState.use < 1 || lpObj->m_IfState.type != I_TRADE ) 
		{
			GCItemMoveResultSend(aIndex, 0xFF, 0, ItemInfo);
			LogAdd("[%s][%s] error-L1 : used not Trade", gObj[aIndex].AccountID, gObj[aIndex].Name);
			return;
		}
	}

	// 0.96.40 (CGInventoryItemMove, 0x0041A6F0): taking an item out of the warehouse costs the fee and needs the warehouse unlocked
	if( lpMsg->sFlag == 2 && lpMsg->tFlag == 0 )
	{
		int rZen = GetWarehouseUsedHowMuch(lpObj->Level, lpObj->WarehousePW);
		if( (lpObj->Money-rZen) < 1 && (lpObj->WarehouseMoney-rZen) < 1 )
		{
			GCItemMoveResultSend(aIndex, 0xFF, 0, ItemInfo);
			char msg[255];
			wsprintf(msg, lMsg.Get(1605), rZen);
			GCServerMsgStringSend(msg, lpObj->m_Index, 1);
			return;
		}
		if( bCanWarehouseLock == TRUE )
		{
			if( gObj[aIndex].WarehouseLock == 1 )
			{
				GCItemMoveResultSend(aIndex, 0xFF, 0, ItemInfo);
				GCServerMsgStringSend(lMsg.Get(1606), lpObj->m_Index, 1);
				return;
			}
		}
	}

	// 0.96.40 (CGInventoryItemMove, 0x0041A6F0): a quest item only moves within the inventory
	if( it_type != 8 )
	{
		int type = ItemInfo[0]+(((ItemInfo[3]&0x80)>>7)*256);
		ITEM_ATTRIBUTE * p = GetItemAttr(type);
		if( !p )
		{
			GCItemMoveResultSend(aIndex, 0xFF, 0, ItemInfo);
			return;
		}
		if( p->QuestItem )
		{
			GCItemMoveResultSend(aIndex, 0xFF, 0, ItemInfo);
			return;
		}
	}

	if( (lpMsg->sFlag == 0 && lpMsg->tFlag == 0) ||
		(lpMsg->sFlag == 2 && lpMsg->tFlag == 0) ||
		(lpMsg->sFlag == 0 && lpMsg->tFlag == 2) ||		
		(lpMsg->sFlag == 2 && lpMsg->tFlag == 2) ||
		(lpMsg->sFlag == 0 && lpMsg->tFlag == 3) ||
		(lpMsg->sFlag == 3 && lpMsg->tFlag == 0) ||
		(lpMsg->sFlag == 3 && lpMsg->tFlag == 3) )
	{
		int durSsend, durTsend;

		result = gObjInventoryMoveItem(aIndex, source, target, durSsend, durTsend, lpMsg->sFlag, lpMsg->tFlag, ItemInfo);
		GCItemMoveResultSend(aIndex, result, target, ItemInfo);
		
		// SECURITY FIX N25 (2026-12-03): source/target are vault (0..119) or chaos box indexes when the flag
		// is not 0; pInventory has 76 entries. The durability packet only describes inventory slots.
		if( durSsend && lpMsg->sFlag == 0 && source < MAX_INVENTORY )
			GCItemDurSend(aIndex, source, (int)lpObj->pInventory[source].m_Durability, 0);

		if( durTsend && lpMsg->tFlag == 0 && target < MAX_INVENTORY )
			GCItemDurSend(aIndex, target, (int)lpObj->pInventory[target].m_Durability, 0);

		// 0.96.40 (CGInventoryItemMove, 0x0041A6F0): charges the warehouse fee from the inventory or, if not enough, from the warehouse itself
		if( result != 0xFF && lpMsg->sFlag == 2 && lpMsg->tFlag == 0 )
		{
			int rZen = GetWarehouseUsedHowMuch(lpObj->Level, lpObj->WarehousePW);
			if( lpObj->Money-rZen > 0 )
			{
				int oldmoney = lpObj->Money;
				lpObj->Money -= rZen;
				GCMoneySend(lpObj->m_Index, lpObj->Money);
				LogAdd("Pay WareHouse Money(In Inventory) : %d - %d = %d", oldmoney, rZen, lpObj->Money);
			}
			else if( lpObj->WarehouseMoney-rZen > 0 )
			{
				int oldmoney = lpObj->WarehouseMoney;
				lpObj->WarehouseMoney -= rZen;
				LogAdd("Pay WareHouse Money(In WareHouse) : %d - %d = %d", oldmoney, rZen, lpObj->WarehouseMoney);
				GCWarehouseInventoryMoneySend(aIndex, 0x01, lpObj->Money, lpObj->WarehouseMoney);
			}
		}
	}
	// 트레이드 내에서의 이동이면
	else if( lpMsg->sFlag == 1 && lpMsg->tFlag == 1 )
	{
		result = gObjTradeTradeMove(lpObj, source, target);
		GCItemMoveResultSend(aIndex, result, target, ItemInfo);
	}
	// 트레이드에서 인벤토리로의 이동이면
	else if( lpMsg->sFlag == 1 && lpMsg->tFlag == 0 )
	{
		result = gObjTradeInventoryMove(lpObj, source, target);
		
		if( result == 0xFF )
		{
			GCItemMoveResultSend(aIndex, 0xFF, target, ItemInfo);
			
			CGTradeCancelButtonRecv(aIndex);
		}
		else GCItemMoveResultSend(aIndex, result, target, ItemInfo);
		if( result == 0xFF )
		{
			lpObj->m_IfState.state = 0;
			GCItemListSend(aIndex);
		}
		if( lpObj->TargetNumber >= 0 )
		{
			lpObj->TradeOk = 0;
			gObj[gObj[aIndex].TargetNumber].TradeOk = 0;
			GCTradeOkButtonSend(lpObj->TargetNumber, 0x02);
			GCTradeOkButtonSend(aIndex, 0x00);
		}
	}
	// 인벤토리에서 트레이드로의 이동이면
	else if( lpMsg->sFlag == 0 && lpMsg->tFlag == 1 )
	{
		result = gObjInventoryTradeMove(lpObj, source, target);
		GCItemMoveResultSend(aIndex, result, target, ItemInfo);
	}
}


//----------------------------------------------------------------------------
// [0x25] 장비가 변화 되었다고 다른 플레이어 들한테 알린다.
//----------------------------------------------------------------------------
void GCEquipmentChange(int aIndex, int pos)
{
	PMSG_USEREQUIPMENTCHANGED	pChange;
	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];

	PHeadSetB((LPBYTE)&pChange, 0x25, sizeof( pChange ));
	pChange.NumberH    = HIBYTE( aIndex );
	pChange.NumberL	   = LOBYTE( aIndex );

	// 0.96.40 (GCEquipmentChange, 0x0041B3E0): 0x25 carries the whole item (4 bytes); the second is replaced by the position and level
	ItemByteConvert(pChange.ItemInfo, lpObj->pInventory[pos]);
	pChange.ItemInfo[1]  = pos<<4;
	pChange.ItemInfo[1] |= LevelSmallConvert(aIndex, pos)&0x0F;

	MsgSendV2(lpObj, (LPBYTE)&pChange, pChange.h.size);
}
