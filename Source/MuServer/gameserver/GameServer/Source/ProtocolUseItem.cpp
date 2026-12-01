//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLUSEITEM.CPP
// Split out of protocol.cpp in T04: item use (T33). Functions moved unchanged.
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


extern void gSetBattleTeamMaster(int ground, int team, char * szname, LPGUILD_INFO lpGuild);
extern void gObjChaosItemSet(int aIndex, int itempos, BYTE set_byte);
extern BYTE gObjChaosBoxInsertItemPos(int aIndex, CItem item, int pos, int source);


// 사용자가 아이템을 사용한다고..
// 0x26 
void CGUseItemRecv(LPPMSG_USEITEM lpMsg, int aIndex)
{
	int pos;
	CItem * citem;

	// 교환중일때는 아이템 사용을 할 수 없다.
	if( gObj[aIndex].m_IfState.use ) 
	{
		if( gObj[aIndex].m_IfState.type != I_SHOP )
		{
			GCReFillSend(aIndex, (WORD)gObj[aIndex].Life, 0xFD, 1);
			LogAdd("%s return %s %d", gObj[aIndex].Name, __FILE__, __LINE__);
			return;
		}
	}
	// 종료중이면 아이템에 손댈수 없게
	if( gObj[aIndex].CloseType != -1 ) 
	{		
		GCReFillSend(aIndex, (WORD)gObj[aIndex].Life, 0xFD, 1);
		LogAdd("%s return %s %d", gObj[aIndex].Name, __FILE__, __LINE__);
		return;
	}

	pos = lpMsg->inventoryPos;

	if( pos > MAX_INVENTORY-1 ) 
	{
		LogAdd(lMsg.Get(497), __FILE__, __LINE__);
		GCReFillSend(aIndex, (WORD)gObj[aIndex].Life, 0xFD, 1);
		LogAdd("%s return %s %d", gObj[aIndex].Name, __FILE__, __LINE__);
		return;
	}
	
	// 위치가 같다면 에러 리턴
	if( lpMsg->inventoryPos == lpMsg->invenrotyTarget ) 
	{
		GCReFillSend(aIndex, (WORD)gObj[aIndex].Life, 0xFD, 1);
		LogAdd("error-L1 : %s return %s %d", gObj[aIndex].Name, __FILE__, __LINE__);
		return;
	}

	citem = (CItem*)&gObj[aIndex].pInventory[pos];

	// 아이템이 존재하는가?
	if( citem->IsItem() )
	{
		// 0.96.40 (0x00427A70): the duplicated-item test applies to any item, not only to jewels
		if( gObjInventorySearchSerialNumber(&gObj[aIndex], citem->GetNumber()) == FALSE )
		{
			GCReFillSend(aIndex, (WORD)gObj[aIndex].Life, 0xFD, 1);
			LogAdd("error-L2 : CopyItem %s return %s %d", gObj[aIndex].Name, __FILE__, __LINE__);
			return;
		}

		// 0.96.40: item with m_serial is only used if the character can touch items
		if( citem->m_serial )
		{
			if( gObjCanItemTouch(&gObj[aIndex], 1) == FALSE )
			{
				GCReFillSend(aIndex, (WORD)gObj[aIndex].Life, 0xFD, 1);
				return;
			}
		}

		// 아이템이 어떤건가?
		if( citem->m_Type == MAKE_ITEMNUM(14,0) || 
			citem->m_Type == MAKE_ITEMNUM(14,1) ||
			citem->m_Type == MAKE_ITEMNUM(14,2) ||
			citem->m_Type == MAKE_ITEMNUM(14,3) )	// 만약 작은 물약이면..
		{
			int tLife = citem->m_Value*10-(gObj[aIndex].Level*2);
			if( tLife < 0 ) tLife = 0;
			// 0.96.40 (0x00427E2A to 0x00427EA5): 15, 30, 40 and 50% of max life (0.78 gave 10, 20, 30 and 40)
			switch(citem->m_Type)
			{
			case MAKE_ITEMNUM(14,0):
				tLife += (int)gObj[aIndex].MaxLife*15/100;
				break;
			case MAKE_ITEMNUM(14,1):
				tLife += (int)gObj[aIndex].MaxLife*30/100;
				break;
			case MAKE_ITEMNUM(14,2):
				tLife += (int)gObj[aIndex].MaxLife*40/100;
				break;
			case MAKE_ITEMNUM(14,3):
				tLife += (int)gObj[aIndex].MaxLife*50/100;
				break;
			}
			gObj[aIndex].FillLifeMax = (float)tLife;
			gObj[aIndex].FillLife	 = (float)tLife;
			//gObj[aIndex].Life     += tLife;
			//if( gObj[aIndex].Life > gObj[aIndex].MaxLife-1 ) gObj[aIndex].Life = gObj[aIndex].MaxLife;
			
			//GCReFillSend(aIndex, (WORD)gObj[aIndex].Life, pos, 1);
			//LogAdd("%s(%d) 물약 사용 : %d %f %f %f", gObj[aIndex].Name, aIndex, tLife, gObj[aIndex].MaxLife, gObj[aIndex].FillLifeMax, gObj[aIndex].FillLife);
			
			if( gObjSearchItemMinus( &gObj[aIndex], pos, 1) == FALSE )
			{
				gObjInventoryItemSet(aIndex, pos, 0xFF);
				gObj[aIndex].pInventory[pos].Clear();
				GCInventoryItemDeleteSend(aIndex, pos, 1);
			}
		}
		else if( citem->m_Type == MAKE_ITEMNUM(14,4) || 
				 citem->m_Type == MAKE_ITEMNUM(14,5) || 
				 citem->m_Type == MAKE_ITEMNUM(14,6) )

		{
			int tMana = citem->m_Value*10-(gObj[aIndex].Level);
			if( tMana < 0 ) tMana = 0;
			// 0.96.40 (0x00427FFB to 0x00428118): max mana counts the additional
			switch(citem->m_Type)
			{
			case MAKE_ITEMNUM(14,4):
				tMana += (int)(gObj[aIndex].MaxMana+gObj[aIndex].AddMana)*20/100;
				break;
			case MAKE_ITEMNUM(14,5):
				tMana += (int)(gObj[aIndex].MaxMana+gObj[aIndex].AddMana)*30/100;
				break;
			case MAKE_ITEMNUM(14,6):
				tMana += (int)(gObj[aIndex].MaxMana+gObj[aIndex].AddMana)*40/100;
				break;
			}
			gObj[aIndex].Mana += tMana;
			if( gObj[aIndex].Mana > (gObj[aIndex].MaxMana+gObj[aIndex].AddMana)-1 ) gObj[aIndex].Mana = gObj[aIndex].MaxMana+gObj[aIndex].AddMana;

			// 0.96.40 (0x0042814E): position 0xFF, flag 0 and AG along with it (0.78 sent the position and flag 1)
			GCManaSend(aIndex, (short)gObj[aIndex].Mana, 0xFF, 0, (WORD)gObj[aIndex].BP);
			
			if( gObjSearchItemMinus( &gObj[aIndex], pos, 1) == FALSE )
			{
				gObjInventoryItemSet(aIndex, pos, 0xFF);
				gObj[aIndex].pInventory[pos].Clear();
				GCInventoryItemDeleteSend(aIndex, pos, 1);
			}

		}
		else if( citem->m_Type == MAKE_ITEMNUM(14,8) )	// 회복물약 사용
		{
			if( gObjSearchItemMinus( &gObj[aIndex], pos, 1) == FALSE )
			{
				gObjInventoryItemSet(aIndex, pos, 0xFF);
				gObj[aIndex].pInventory[pos].Clear();
				GCInventoryItemDeleteSend(aIndex, pos, 1);
			}
			if( gObj[aIndex].m_PoisonBeattackCount ) 
			{
				gObj[aIndex].m_PoisonBeattackCount	= 0;
				gObj[aIndex].lpAttackObj			= NULL;
				GCMagicCancelSend(&gObj[aIndex], AT_SKILL_POISON);
			}
			if( gObj[aIndex].m_ColdBeattackCount) 
			{
				gObj[aIndex].m_ColdBeattackCount= 0;
				gObj[aIndex].DelayActionTime	= 0;
				gObj[aIndex].DelayLevel			= 0;
				gObj[aIndex].lpAttackObj		= NULL;
				GCMagicCancelSend(&gObj[aIndex], AT_SKILL_SLOW);
			}			
		}
		else if( citem->m_Type == MAKE_ITEMNUM(14,13) )	// 축복의보석
		{
			if( gObjItemLevelUp(&gObj[aIndex], lpMsg->inventoryPos, lpMsg->invenrotyTarget) == TRUE )
			{
				gObjInventoryItemSet(aIndex, pos, 0xFF);
				gObj[aIndex].pInventory[pos].Clear();
				GCInventoryItemOneSend(aIndex, lpMsg->invenrotyTarget);
				GCInventoryItemDeleteSend(aIndex, pos, 1);
			}
		}
		else if( citem->m_Type == MAKE_ITEMNUM(14,14) )	// 영혼의보석
		{
			if( gObjItemRandomLevelUp(&gObj[aIndex], lpMsg->inventoryPos, lpMsg->invenrotyTarget) == TRUE )
			{
				gObjInventoryItemSet(aIndex, pos, 0xFF);
				gObj[aIndex].pInventory[pos].Clear();
				GCInventoryItemOneSend(aIndex, lpMsg->invenrotyTarget);
				GCInventoryItemDeleteSend(aIndex, pos, 1);
			}
		}
		else if( citem->m_Type == MAKE_ITEMNUM(14,16) )	// 0.96.40: Jewel of Life
		{
			if( gObjItemRandomOption3Up(&gObj[aIndex], lpMsg->inventoryPos, lpMsg->invenrotyTarget) == TRUE )
			{
				gObjInventoryItemSet(aIndex, pos, 0xFF);
				gObj[aIndex].pInventory[pos].Clear();
				GCInventoryItemOneSend(aIndex, lpMsg->invenrotyTarget);
				GCInventoryItemDeleteSend(aIndex, pos, 1);
			}
			else
			{
				GCReFillSend(aIndex, (WORD)gObj[aIndex].Life, 0xFD, 1);
			}
		}
		else if( (citem->m_Type >= MAKE_ITEMNUM(15,0)) ||  // 마법 아이템 이라면
                 (citem->m_Type == MAKE_ITEMNUM(12,7)) ||  // 회오리 베기 구슬 아이템
			     ((citem->m_Type >= MAKE_ITEMNUM(12,8))&&(citem->m_Type <= MAKE_ITEMNUM(12,21))))	// 구슬 아이템 이라면
		{
			BYTE skillnumber;
			// 마법을 배운다... (추가시켜주고)

			// 0.96.40 (0x00427A70): orbs up to 12/21; checks the item's strength and agility; the type has
			// 32 items per group (was >>4 and &0x0F, from the time of 16).
			if( gObj[aIndex].Strength < citem->m_RequireStrength )
			{
				GCReFillSend(aIndex, (WORD)gObj[aIndex].Life, 0xFD, 1);
			}
			else if( gObj[aIndex].Dexterity < citem->m_RequireDexterity )
			{
				GCReFillSend(aIndex, (WORD)gObj[aIndex].Life, 0xFD, 1);
			}
			else if( citem->IsClass(gObj[aIndex].Class, gObj[aIndex].ChangeUP) == FALSE ) 
			{
				GCInventoryItemDeleteSend(aIndex, 0xFF, 1);
			}
			else
			{
				int addskill = gObjMagicAdd(&gObj[aIndex], (BYTE)(citem->m_Type/MAX_ITEM_INDEX), (BYTE)(citem->m_Type%MAX_ITEM_INDEX), (BYTE)citem->m_Level, skillnumber);
				if( addskill >= 0 )
				{
					gObjInventoryItemSet(aIndex, pos, 0xFF);
					GCMagicListOneSend(aIndex, addskill, skillnumber, (BYTE)citem->m_Level, 0);
					gObj[aIndex].pInventory[pos].Clear();
					GCInventoryItemDeleteSend(aIndex, pos, 1);
				}
				else {
					// 에러이다..
					GCInventoryItemDeleteSend(aIndex, 0xFF, 1);
				}
			}
		}
		else if( citem->m_Type == MAKE_ITEMNUM(14,10) )	// 마을 귀환 문서
		{
			// Blood Castle (0x0042875A): the scroll takes you out of the castle, so the Archangel weapon stays
			if( CHECK_BLOODCASTLE(gObj[aIndex].MapNumber) )
			{
				if( g_BloodCastle.GetCurrentState(gObj[aIndex].MapNumber-MAP_INDEX_BLOODCASTLE1) == BLOODCASTLE_STATE_PLAYING )
					g_BloodCastle.SearchUserDropQuestItem(aIndex);
				else
					g_BloodCastle.SearchUserDeleteQuestItem(aIndex);
			}

			// 0.96.40: whoever has the shop open leaves it
			if( gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == I_SHOP )
			{
				gObj[aIndex].TargetShopNumber = -1;
				gObj[aIndex].m_IfState.type   = 0;
				gObj[aIndex].m_IfState.use    = 0;
			}

			gObjInventoryItemSet(aIndex, pos, 0xFF);
			gObj[aIndex].pInventory[pos].Clear();
			GCInventoryItemDeleteSend(aIndex, pos, 1);
			
			if( gObj[aIndex].MapNumber == 2 ) // 얼음맵에 있을땐 얼을 맵으로..
			{
				gObjMoveGate(aIndex, 22);
			}
			else if( gObj[aIndex].MapNumber == 3 ) // 요정 마을에 있을땐 요정맵으로
			{
				gObjMoveGate(aIndex, 27);
			}
			else if( gObj[aIndex].MapNumber == 4 ) // //탑1층 안전지대로 이동
			{
				gObjMoveGate(aIndex, 42);
			}
			else if( gObj[aIndex].MapNumber == 7 )	// 0.96.40: from Atlans to the Atlans entrance
			{
				gObjMoveGate(aIndex, 49);
			}
			else if( gObj[aIndex].MapNumber == 8 )	// 0.96.40: from Tarkan to the Tarkan entrance
			{
				gObjMoveGate(aIndex, 57);
			}
			else if( CHECK_BLOODCASTLE(gObj[aIndex].MapNumber) )	// 0x0042894D: from the castle to Devias
			{
				gObjMoveGate(aIndex, 22);
			}
			else gObjMoveGate(aIndex, 17);
		}
		else if( citem->m_Type == MAKE_ITEMNUM(14,9) )	// 술을 사용했다..
		{
			// 0.96.40: the drink level says which one it is (1 lasts 180 seconds)
			int level = citem->m_Level;

			gObjInventoryItemSet(aIndex, pos, 0xFF);
			gObj[aIndex].pInventory[pos].Clear();
			GCInventoryItemDeleteSend(aIndex, pos, 1);
			gObjUseDrink(&gObj[aIndex], level);
		}
		else if( citem->m_Type == MAKE_ITEMNUM(14,20) )	// 0.96.40: 14/20, the attack potion (level 2)
		{
			gObjInventoryItemSet(aIndex, pos, 0xFF);
			gObj[aIndex].pInventory[pos].Clear();
			GCInventoryItemDeleteSend(aIndex, pos, 1);
			gObjUseDrink(&gObj[aIndex], 2);
		}
		else if( citem->m_Type == MAKE_ITEMNUM(13,15) )	// 0.96.40: fruta de status
		{
			gObjUsePlusStatFruit(aIndex, pos);
		}
		else
		{
			LogAdd("error-L3 : %s return %s %d %d %s", gObj[aIndex].Name, __FILE__, __LINE__, pos, "\xE9\x1F\xF2\x07");	// 0.96.40 (0x00428AB3): the binary passes the address of the CItem::GetName thunk (0x00401E9C), not the name; %s prints the thunk bytes (E9 1F F2 07)
			GCReFillSend(aIndex, (WORD)gObj[aIndex].Life, 0xFD, 1);
			
			//char szTemp[256];
			//wsprintf(szTemp, " %d 번째 아이템 사용 에러", pos);
			//GCServerMsgStringSend(szTemp, aIndex, 1);
		}
	}
	else
	{
		GCReFillSend(aIndex, (WORD)gObj[aIndex].Life, 0xFD, 1);

		LogAdd("error-L3 : %s return %s %d %d", gObj[aIndex].Name, __FILE__, __LINE__, pos);
		//char szTemp[256];
		//wsprintf(szTemp, " %d 번째 아이템 사용 에러", pos);
		//GCServerMsgStringSend(szTemp, aIndex, 1);
	}
}
