//----------------------------------------------------------------------------
// GAME SERVER - USERTRADE.CPP
// Split from user.cpp in T04: trade on the object (T35). Functions moved unchanged.
//----------------------------------------------------------------------------
#include "StdAfx.h"
#include <winsock2.h>
#include <windef.h>
#include <crtdbg.h> 
#include "..\\Include\\Public.h"
#include "..\\Include\\ProDef.h"
#include "..\\Include\\SproDef.h"
#include "..\\Include\\GMProtocol.h"
#include "..\\Common\\Winutil.h"
#include "..\\Common\\zzzItem.h"
#include "..\\Common\\Classdef.h"
#include "..\\Include\\ReadScript.h"
#include "Gameserver.h"
#include "SProtocol.h"
#include "Protocol.h"
#include "GameMain.h"
#include "zzzmathlib.h"
#include "MonsterSetBase.h"
#include "wsGameServer.h"
#include "MonsterAttr.h"
#include "gObjMonster.h"
#include "MagicInf.h"
#include "DSProtocol.h"
#include "User.h"
#include "MagicDamage.h"
#include "Gate.h"
#include "PartyClass.h"
#include "AcceptIp.h"
#include "IpCache.h"
#include "ViewportGuild.h"
#include "DragonEvent.h"
#include "GMMng.h"
#include "BattleGround.h"
#include "BattleSoccer.h"
#include "ChaosBox.h"
#include "NSerialCheck.h"


extern CwsGameServer	wsGServer;

extern CMonsterAttr		gMAttr;
extern CMonsterSetBase	gMSetBase;
extern classdef			DCInfo;
extern PartyClass		gParty;
extern int				gCurPaintPlayer;
extern CGuildClass		Guild;
extern CDragonEvent*	DragonEvent;
extern CBattleSoccer*	gBSGround[];
extern NSerialCheck	gNSerialCheck[];


//////////////////////////////////////////////////////////////////////////////



//////////////////////////////////////////////////////////////////////////////
int  ViewportAdd(int aIndex, int aAddIndex, int aType);
int  ViewportAdd2(int aIndex, int aAddIndex, int aType);
void ObjectMapJoinPositionSend(short aIndex);
BYTE gObjInventoryRectCheck(int aIndex, int sx, int sy, int iw, int ih);
BYTE gObjInventory2RectCheck(int aIndex, int sx, int sy, int iw, int ih);
void gObjRefillProcess(int aIndex, LPOBJECTSTRUCT lpObj);
BYTE gObjInventoryInsertItem(LPOBJECTSTRUCT lpObj, int type, int index, int level);
void gObjNextExpCal(LPOBJECTSTRUCT lpObj);
void gObjGiveItemSearch(LPOBJECTSTRUCT lpObj, int maxlevel);
void gObjMonsterItemLoadScript(LPOBJECTSTRUCT lpObj, char *script_file);
BYTE gObjMonsterInventoryInsertItem(LPOBJECTSTRUCT lpObj, int type, int index, int level, int op1=0, int op2=0, int op3=0);
void gObjSkillUseProc(LPOBJECTSTRUCT lpObj);
void gObjStateProc(LPOBJECTSTRUCT lpObj, int aMsgCode, int aIndex);
void gObjLifeCheck(LPOBJECTSTRUCT lpTargetObj, LPOBJECTSTRUCT lpObj, int AttackDamage, int DamageSendType, int MSBFlag);
void gObjSkillBeAttackProc(LPOBJECTSTRUCT lpObj);
void gObjViewportClose(LPOBJECTSTRUCT lpObj);
int  gObjMagicAdd(LPOBJECTSTRUCT lpObj, BYTE aSkill, BYTE Level);
int  gObjMagicDel(LPOBJECTSTRUCT lpObj, BYTE aSkill, BYTE Level);
void gObjManaPotionFill(LPOBJECTSTRUCT lpObj);
void gObjRestPotionFill(LPOBJECTSTRUCT lpObj);
BOOL TradeItemInventoryPutTest(int aIndex);
void gObjInventory2ItemBoxSet(int aIndex, int itempos, int xl, int yl, BYTE set_byte);
void gObjSetInventory1Pointer(LPOBJECTSTRUCT lpObj);
BOOL gObjUniriaSprite(LPOBJECTSTRUCT lpObj);
void gObjMonsterDieLifePlus(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTartObj);
void gObjTimeCheckSelfDefense(LPOBJECTSTRUCT lpObj);
BYTE gObjInventoryInsertItemPos(int aIndex, CItem item, int pos, int RequestCheck);
void gObjTradeSave(LPOBJECTSTRUCT	lpObj, int index);
void gObjSkillHealing(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int skill_level);
void gObjSkillDefense(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int skill_level);
void gObjSkillAttack(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int skill_level);
int  gObjWeaponMagicAdd(LPOBJECTSTRUCT lpObj, BYTE aSkill, BYTE Level);
int  gObjMonsterMagicAdd(LPOBJECTSTRUCT lpObj, BYTE aSkill, BYTE Level);
void gObjAuthorityCodeSet(LPOBJECTSTRUCT lpObj);
BOOL gObjTargetGuildWarCheck(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj);
BOOL gObjGuildWarCheck(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj);
BOOL gObjGuildWarMasterClose(LPOBJECTSTRUCT lpObj);
BOOL gObjGuildWarItemGive(LPGUILD_INFO lpWinGuild, LPGUILD_INFO lpLoseGuild);
BOOL gObjInventorySearchSerialNumber(LPOBJECTSTRUCT lpObj, DWORD serial);
void gObjViewportListProtocolCreate(LPOBJECTSTRUCT lpObj);

BYTE gObjWarehouseInsertItemPos(int aIndex, CItem item, int pos, int source);
BYTE gObjWarehouseDeleteItem(int aIndex, int itempos);

void gObjChaosItemSet(int aIndex, int itempos, BYTE set_byte);
BYTE gObjChaosBoxDeleteItem(int aIndex, int itempos);

void gObjChangeDurProc(LPOBJECTSTRUCT lpObj);
void gObjMonsterCallKill(int aIndex);
int gCheckBattleGround(LPOBJECTSTRUCT lpObj);
void gObjWingDurProc(LPOBJECTSTRUCT lpObj);

// 8방향 각각 x,y 



//----------------------------------------------------------------------------
//----------------------------------------------------------------------------
// 교환창을 체크해서 공간이 비어있는지 체크
BYTE gObjTradeRectCheck(int aIndex, int sx, int sy, int width, int height)
{
	int x, y;
	int blank = 0;

	// 가로세로 크기를 초과 했다면 
	if( (sx+width) > 8 ) return (BYTE)0xFF;
	if( (sy+height) > 4 ) return (BYTE)0xFF;
	
	int xx, yy;

	
	for( y=0; y<height; y++)
	{		
		yy = sy+y;
		for(x=0; x<width; x++)
		{
			xx = sx+x;
			if( ExtentCheck(xx, yy, 8, 4) == TRUE)
			{
				//*(gObj[aIndex].pWarehouseMap+((itemposy+y)*8)+(itemposx+x)) = set_byte;

				if( *(gObj[aIndex].TradeMap+(yy*8)+xx) != 0xFF ) 
				{
					blank++;
					return (BYTE)0xFF;
				}
			}
			else
			{
				LogAdd("error : %s %d", __FILE__, __LINE__);
				return (BYTE)0xFF;
			}
		}
	}

	if( blank == 0 ) return (BYTE)((sy*8)+sx);
	
	return (BYTE)(0xFF);
}



// TradeMap 을 어떤 값으로 세팅한다.
BOOL gObjTradeItemBoxSet(int aIndex, int itempos, int xl, int yl, BYTE set_byte)
{
	int itemposx, itemposy;
	int xx, yy;

	itemposx = itempos%8;
	itemposy = itempos/8;

	for( int y=0; y<yl; y++)
	{
		yy = itemposy+y;
		for( int x=0; x<xl; x++)
		{
			xx = itemposx+x;

			if( ExtentCheck(xx, yy, 8, 4) == TRUE )
			{
				*(gObj[aIndex].TradeMap+(yy*8)+xx) = set_byte;
			}
			else
			{
				LogAdd("error : %s %d",__FILE__, __LINE__);
				return FALSE;
			}
		}
	}
	return TRUE;
}


// 트레이드에서 인벤토리로..
BYTE gObjTradeInventoryMove(LPOBJECTSTRUCT lpObj, BYTE source, BYTE target)
{
	int iwidth, iheight;

	if( source >= MAX_TRADEITEM ) // SECURITY FIX (2026-12-02): >= (was >, one past the array)
	{
		LogAdd("error : %s %d", __FILE__, __LINE__);
		return 0xFF;
	}
	
	if( target >= MAX_INVENTORY ) // SECURITY FIX (2026-12-02): >= (was >, one past the array)
	{
		LogAdd("error : %s %d", __FILE__, __LINE__);
		return 0xFF;
	}

	if( lpObj->TargetNumber < 0 ) return 0xFF;

	// 옮기려는 아이템이 존재하는가?
	if( lpObj->Trade[source].IsItem() == FALSE )
	{
		return 0xFF;
	}
	
	// 거래가 취소되거나 거래중이 아니라면 아이템을 옮길수 없다.
	if( (lpObj->m_IfState.use == 0) || ( lpObj->m_IfState.type != I_TRADE ))
	{
		return 0xFF;
	}	
	if( gObjInventoryInsertItemPos(lpObj->m_Index, lpObj->Trade[source], target, 1) == 0xFF ) return 0xFF;
	
	DWORD s_num=0;
	s_num = lpObj->Trade[source].m_Number;
	lpObj->Trade[source].GetSize(iwidth, iheight);
	
	gObjTradeItemBoxSet(lpObj->m_Index, source, iwidth, iheight, 0xFF);
	
	lpObj->Trade[source].Clear();

	BYTE itembuf[3];
	ItemByteConvert(itembuf, lpObj->Trade[source]);	
	GCTradeOtherDel(lpObj->TargetNumber, source);

	if( gObjInventorySearchSerialNumber(lpObj, s_num) == FALSE )
	{
		return 0xFF;
	}

	if( target < MAX_EQUIPMENT ) 
	{
		if( lpObj->pInventory[target].IsItem()== TRUE)
		{
			if( lpObj->pInventory[target].m_Type == MAKE_ITEMNUM(13,10) )
			{
				gObjChangeUse(lpObj);
				LogAdd(lMsg.Get(534), lpObj->Name, lpObj->pInventory[target].m_Level);
			}
		}
		gObjMakePreviewCharSet(lpObj->m_Index);
		GCEquipmentChange(lpObj->m_Index, target);
	}
	return 0x00;
}

// 인벤토리에서 트레이드로 이동
BYTE gObjInventoryTradeMove(LPOBJECTSTRUCT lpObj, BYTE source, BYTE target)
{
	int h, w;
	int iwidth, iheight;

	if( source >= MAX_INVENTORY ) // SECURITY FIX (2026-12-02): >= (was >, one past the array)
	{
		LogAdd("error : %s %d", __FILE__, __LINE__);
		return 0xFF;
	}
	
	// 옮기려는 아이템이 존재하는가?
	if( lpObj->pInventory[source].IsItem() == FALSE )
	{
		return 0xFF;
	}
	// SECURITY FIX N24 (2026-12-03): quest items cannot be traded (checked on the real item, not on the
	// item info sent by the client)
	if( lpObj->pInventory[source].m_QuestItem )
	{
		return 0xFF;
	}
	
	if( lpObj->TargetNumber < 0 ) return 0xFF;
	// 거래가 취소되거나 거래중이 아니라면 아이템을 옮길수 없다.
	if( (lpObj->m_IfState.use == 0) || ( lpObj->m_IfState.type != I_TRADE ))
	{
		return 0xFF;
	}
	
	lpObj->pInventory[source].GetSize(iwidth, iheight);
	
	DWORD s_num = lpObj->pInventory[source].GetNumber();
	if( gObjInventorySearchSerialNumber(lpObj, s_num) == FALSE )
	{
		return 0xFF;
	}

	// 존재한다면 트레이드에 끼워넣는다.
	// 트레이드의 위치가 비어있는지 체크한다.
	
	int blank;

	w = target%8;
	h = target/8;

	if( ExtentCheck(w, h, 8, 4) == FALSE ) return 0xFF;

	// 비어있는지 체크
	if( *(lpObj->TradeMap+(h*8)+w) == 0xFF )
	{
		blank = gObjTradeRectCheck(lpObj->m_Index, w, h, iwidth,iheight);
		
		if( blank == 0xFF ) return 0xFF;
		else 	// 인벤토리에 자리가 있다면
		{	
			lpObj->Trade[blank] = lpObj->pInventory[source];
			
//			LogAdd("Trade : %d inventory:%d", lpObj->Trade[blank].m_Number, lpObj->pInventory[source].m_Number);

			gObjInventoryDeleteItem(lpObj->m_Index, source);
			//gObjInventoryItemSet(lpObj->m_Index, source, 0xFF);
			//lpObj->pInventory[source].Clear();

			gObjTradeItemBoxSet(lpObj->m_Index, blank, iwidth, iheight, (BYTE)lpObj->Trade[blank].m_Type);
		
			BYTE itembuf[4];

			ItemByteConvert(itembuf, lpObj->Trade[blank]);
			GCTradeOtherAdd(lpObj->TargetNumber, blank, itembuf[0],itembuf[1],itembuf[2], itembuf[3]);			

			if( source < MAX_EQUIPMENT ) 
			{				
				if( source == EQUIPMENT_RING_RIGHT || source == EQUIPMENT_RING_LEFT)
				{
					if( lpObj->Trade[blank].m_Type == MAKE_ITEMNUM(13,10) )
					{
						gObjChangeUse(lpObj);
					}
				}				
				gObjMakePreviewCharSet(lpObj->m_Index);
				GCEquipmentChange(lpObj->m_Index, source);
			}
			return 0x01;
		}			
	}
	return 0xFF;
}

// 트레이드에서 트레이드로 이동
BYTE gObjTradeTradeMove(LPOBJECTSTRUCT lpObj, BYTE source, BYTE target)
{
	int h, w;
	int iwidth, iheight;

	BYTE	TempTradeMap[4*8];				// 교환창 체크용 버퍼

	if( source >= MAX_TRADEITEM ) // SECURITY FIX (2026-12-02): >= (was >, one past the array)
	{
		LogAdd("error : %s %d", __FILE__, __LINE__);
		return 0xFF;
	}
	// SECURITY FIX (2026-12-02): target was used in Trade[target] without a bounds check.
	if( target >= MAX_TRADEITEM )
	{
		return 0xFF;
	}
	if( source == target ) 
	{
		LogAdd("error : %s %d", __FILE__, __LINE__);
		return 0xFF;
	}
	// 옮기려는 아이템이 존재하는가?
	if( lpObj->Trade[source].IsItem() == FALSE )
	{
		return 0xFF;
	}
	// 옮기려는 곳에 아이템이 존재하는가?
	if( lpObj->Trade[target].IsItem() == TRUE )
	{
		return 0xFF;
	}
	if( lpObj->TargetNumber < 0 ) return 0xFF;
	
	// 거래가 취소되거나 거래중이 아니라면 아이템을 옮길수 없다.
	if( (lpObj->m_IfState.use == 0) || ( lpObj->m_IfState.type != I_TRADE ))
	{
		return 0xFF;
	}
	
	lpObj->Trade[source].GetSize(iwidth, iheight);

	memcpy(TempTradeMap, lpObj->TradeMap, 4*8);
	// 일단은 지운다.
	
	gObjTradeItemBoxSet(lpObj->m_Index, source, iwidth, iheight, 0xFF);

	// 존재한다면 트레이드에 끼워넣는다.
	// 트레이드의 위치가 비어있는지 체크한다.
	int blank;

	w = target%8;
	h = target/8;

	if( ExtentCheck(w, h, 8, 4) == FALSE ) {
		memcpy(lpObj->TradeMap, TempTradeMap, 4*8);
		return 0xFF;
	}

	// 비어있는지 체크
	if( *(lpObj->TradeMap+(h*8)+w) == 0xFF )
	{
		blank = gObjTradeRectCheck(lpObj->m_Index, w, h, iwidth,iheight);
		
		if( blank == 0xFF ) {
			memcpy(lpObj->TradeMap, TempTradeMap, 4*8);
			return 0xFF;
		}
		else 	// 인벤토리에 자리가 있다면
		{	
			lpObj->Trade[blank] = lpObj->Trade[source];
			
			// 인벤토리의 정보는 지운다.			
			lpObj->Trade[source].Clear();
			GCTradeOtherDel(lpObj->TargetNumber, source);
			gObjTradeItemBoxSet(lpObj->m_Index, blank, iwidth, iheight, (BYTE)lpObj->Trade[blank].m_Type);
			BYTE itembuf[4];			
			ItemByteConvert(itembuf, lpObj->Trade[blank]);
			GCTradeOtherAdd(lpObj->TargetNumber, blank, itembuf[0],itembuf[1],itembuf[2], itembuf[3]);
			return 0x01;
		}
	}
	memcpy(lpObj->TradeMap, TempTradeMap, 4*8);
	return 0xFF;
}
/*
// 창고에서 창고로 아이템 이동
BOOL gObjTradeTradeMove(LPOBJECTSTRUCT lpObj, BYTE source, BYTE target)
{
	int		h, w;
	int		iwidth, iheight;
	BYTE	TempTradeMap[4*8];				// 교환창 체크용 버퍼

	// 창고가 실행중이 아니라면 종료시킨다.
	//if( lpObj->TargetNumber < 0 ) return 0x00;

	// 아이템에 범위를 넘었는지 체크한다.
	if( source > MAX_WAREHOUSEITEMS-1 )
	{
		LogAdd("error-L1 : %s %d", __FILE__, __LINE__);
		return FALSE;
	}
	if( source == target ) 
	{
		LogAdd("error-L3 : %s %d", __FILE__, __LINE__);
		return FLASE;
	}	
	
	// 옮기려는 아이템이 존재하는가?
	if( lpObj->pWarehouse[source].IsItem() == FALSE )
	{
		return FALSE;
	}
	
	// 옮기려는 곳에 아이템이 존재하는가?
	if( lpObj->pWarehouse[target].IsItem() == TRUE )
	{
		return FALSE;
	}	
	
	
	return 0x00;
}
*/


/*
void gObjTradeCancel(int aIndex)
{
	int number;

	if( gObj[aIndex].m_IfState.use != 1 ) return;

	number = gObj[aIndex].TargetNumber;
	if( number < 0 ) return;
	if( gObjIsConnected(number) == FALSE ) return;

	// 교환중인 사람이 내가 아니였다면..
	if( gObj[number].TargetNumber != aIndex ) return;

	gObj[aIndex].TargetNumber  = -1;
	gObj[aIndex].m_IfState.use = 0;
	gObj[number].TargetNumber  = -1;
	gObj[number].m_IfState.use = 0;

	gObjSetInventory1Pointer(&gObj[aIndex]);
	gObjSetInventory1Pointer(&gObj[number]);

	GCMoneySend(aIndex, gObj[aIndex].Money);
	GCMoneySend(number, gObj[number].Money);

	CGTradeResult(aIndex, 0x00);
	CGTradeResult(number, 0x00);
	GCItemListSend(aIndex);
	GCItemListSend(number);

	GCEquipmentSend(aIndex);
	GCEquipmentSend(number);
}
*/

// 거래를 취소시킨다.
void gObjTradeCancel(int aIndex)
{
	if( !CHECK_LIMIT(aIndex, MAX_OBJECT)  )
	{
		LogAdd("error : index error %s %d",__FILE__, __LINE__);
		return;
	}
	// 게임 플레이중이 아니라면.. 그냥 리턴..
	if( gObj[aIndex].Type != OBJTYPE_CHARACTER || gObj[aIndex].Connected != CSS_GAMEPLAYING ) 
	{
		LogAdd(lMsg.Get(535), gObj[aIndex].AccountID, gObj[aIndex].Name);
		return ;
	}	
	
	// 0.96.40 (0x0046EB90): the rollback only happens after the two m_IfState tests

	if( gObj[aIndex].m_IfState.use != 1 )
	{
		LogAdd(lMsg.Get(536), gObj[aIndex].AccountID, gObj[aIndex].Name);
		// 거래 Cancel 중 [거래중1]이 아니어서 리턴 [%s][%s]
		// 거래 취소 메시지가 왔는데..  나는 거래창을 사용중이 아니다.
		return;
	}
	if( gObj[aIndex].m_IfState.type != I_TRADE ) 
	{
		LogAdd(lMsg.Get(537),gObj[aIndex].AccountID, gObj[aIndex].Name);
		// 거래 Cancel 중 [거래중2]이 아니어서 리턴 [%s][%s]
		return;	// 트레이드 중이 아니었으며..
	}

	// 트레이드 중이었으면 취소시킨다.
	gObjInventoryRollback(aIndex);
	gObj[aIndex].TargetNumber  = -1;
	gObj[aIndex].m_IfState.use = 0;

	//int n;
	/*for( n=0; n<MAX_MAGIC; n++)
	{		
		gObj[aIndex].Magic[n] = gObj[aIndex].m_lpMagicBack[n];
	}
	*/
	gObjCharTradeClear(&gObj[aIndex]);
	//gObjSetInventory1Pointer(&gObj[aIndex]);
	GCMoneySend(aIndex, gObj[aIndex].Money);

	GCItemListSend(aIndex);
	GCEquipmentSend(aIndex);
	GCMagicListMultiSend(&gObj[aIndex]);
	gObjChangeUse(&gObj[aIndex]);
	LogAddTD(lMsg.Get(514),gObj[aIndex].AccountID, gObj[aIndex].Name);	// 거래취소
}

// InventoryMap 을 어떤 값으로 세킹한다.
// 중요!!!!  크리티컬 세션이 걸린 상태에서 함수호출해야 한다.
void gObjTempInventoryItemBoxSet(BYTE * TempMap, int itempos, int xl, int yl, BYTE set_byte)
{
	int itemposx, itemposy;

	itemposx = (itempos-MAX_EQUIPMENT)%8;
	itemposy = (itempos-MAX_EQUIPMENT)/8;

	for( int y=0; y<yl; y++)
	{
		for( int x=0; x<xl; x++)
		{
			*(TempMap+((itemposy+y)*8)+(itemposx+x)) = set_byte;
		}
	}
}


// 어떤 유저의 인벤토리에 어떤걸 집어 넣으려고 하는데 비어있는지 체크
BYTE gObjTempInventoryRectCheck(BYTE * TempMap, int sx, int sy, int width, int height)
{
	int x, y;
	int blank = 0;

	// 가로세로 크기를 초과 했다면 
	if( (sx+width) > 8 ) return (BYTE)0xFF;
	if( (sy+height) > 8 ) return (BYTE)0xFE;

	for( y=0; y<height; y++)
	{		
		for(x=0; x<width; x++)
		{
			if( *(TempMap+((sy+y)*8)+(sx+x)) != 0xFF ) 
			{
				blank++;
				return (BYTE)0xFF;
			}
		}
	}

	if( blank == 0 ) return (BYTE)(MAX_EQUIPMENT+((sy*8)+sx));

	return (BYTE)0xFF;
}


// 타입과 인덱스, 레벨을 넣어 인벤토리에 아이템을 추가한다.
BYTE gObjTempInventoryInsertItem(LPOBJECTSTRUCT lpObj, CItem item, BYTE * TempMap)
{
	int w, h;
	int iwidth, iheight;
	BYTE blank=0;

	if( item.GetSize(iwidth, iheight) == FALSE )
	{
		// 0.96.40 (0x0046F020): text 532 also carries the item type
		LogAdd(lMsg.Get(532), __FILE__, __LINE__, item.m_Type);
		return 0xFF;
	}

	for( h=0; h<8; h++)
	{
		for( w=0; w<8; w++)
		{
			// 비어있는지 체크
			if( *(TempMap+(h*8)+(w)) == 0xFF )
			{				
				blank = gObjTempInventoryRectCheck(TempMap, w, h, iwidth,iheight);
				// 
				if( blank == 0xFE ) goto GOTO_EndFunc;
				if( blank != 0xFF )	{	// 인벤토리에 자리가 있다면
					gObjTempInventoryItemBoxSet(TempMap, blank, iwidth, iheight, (BYTE)item.m_Type);
					return blank;
				}			
			}
		}
	}

GOTO_EndFunc :
	return 0xFF;
}


// 상대의 교환창 아이템을 내 인벤토리에 넣어도 되는지 테스트 한다.
BOOL TradeItemInventoryPutTest(int aIndex)
{
	BYTE	TempInventoryMap[8][8];			// 인벤토리 착용 체크용 버퍼
	int		number;
	int		result=TRUE;
	
	number = gObj[aIndex].TargetNumber;

	if( gObjIsConnected(number) == FALSE ) return FALSE;

	memcpy( TempInventoryMap, gObj[aIndex].pInventoryMap, 8*8);
	
	for( int n=0; n<MAX_TRADEITEM; n++)
	{
		// 아이템이 있다면..
		if( gObj[number].Trade[n].IsItem() == TRUE )
		{
			if( gObjTempInventoryInsertItem(&gObj[aIndex], gObj[number].Trade[n], (LPBYTE)TempInventoryMap) == 0xFF )
			{
				return FALSE;
			}
			else {
				result = TRUE;
			}
		}
	}
	if( result == TRUE ) return TRUE;
	return FALSE;
}

BOOL TradeitemInventoryPut(int aIndex)
{
	int		number;
	BYTE	insert;
	char    szItemName[50]="Item";
	
	number = gObj[aIndex].TargetNumber;
	if( gObjIsConnected(number) == FALSE ) return FALSE;
	for( int n=0; n<MAX_TRADEITEM; n++)
	{
		// 아이템이 있다면..
		if( gObj[number].Trade[n].IsItem() == TRUE )
		{
			insert = gObjInventoryInsertItem(aIndex, gObj[number].Trade[n]);
			if( insert != 0xFF )
			{
				strcpy(szItemName, gObj[number].Trade[n].GetName());
				
				// 0.96.40 (0x0046F300): text 538 carries each one's map and position
				// and the excellent option bytes (ItemIsBufExOption, 0x0045DC00)
				BYTE ExOption[8];
				ItemIsBufExOption(ExOption, &gObj[number].Trade[n]);

				LogAddTD(lMsg.Get(538), \
					gObj[number].AccountID, gObj[number].Name,
					gObj[number].MapNumber, gObj[number].X, gObj[number].Y,
					gObj[aIndex].AccountID, gObj[aIndex].Name,
					gObj[aIndex].MapNumber, gObj[aIndex].X, gObj[aIndex].Y,
					szItemName,
					gObj[number].Trade[n].m_Number,
					gObj[number].Trade[n].m_Level,
					gObj[number].Trade[n].m_Option1,
					gObj[number].Trade[n].m_Option2,
					gObj[number].Trade[n].m_Option3,
					ExOption[0], ExOption[1], ExOption[2], ExOption[3],
					ExOption[4], ExOption[5], ExOption[6]);
			}
			else {
				LogAdd("error : 이건 큰일나는일!!");
				return FALSE;
			}
		}
	}
	return TRUE;
}

// OK 버튼 눌렀을때 처리
void gObjTradeOkButton(int aIndex)
{
	BYTE result=0x01;

	int number = gObj[aIndex].TargetNumber;
	if( number < 0 ) 
	{
		return;
	}
	if( gObjIsConnected(number) == FALSE ) return;

	if( gObj[number].TargetNumber != aIndex )
	{
		LogAdd(lMsg.Get(539), gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[number].TargetNumber, gObj[number].TargetNumber);
		return;
	}

	// 둘 중 한사람이라도 OK가 안눌렸다면.. 리턴
	if( gObj[aIndex].TradeOk != 1 || gObj[number].TradeOk != 1 )
	{
		return;
	}

	if( TradeItemInventoryPutTest(aIndex) == TRUE )
	{
		if( TradeItemInventoryPutTest(number) == TRUE )
		{			
			result = 0x01;
		}
		else result = 0x02;
	}
	else result = 0x02;

	// 아이템 교환 성공
	if( result == 0x01 )
	{
		TradeitemInventoryPut(aIndex);
		TradeitemInventoryPut(number);
		gObjInventoryCommit(aIndex);
		gObjInventoryCommit(number);

		gObjMakePreviewCharSet(aIndex);
		gObjMakePreviewCharSet(number);

		gObj[aIndex].Money -= gObj[aIndex].TradeMoney;
		if( gObj[aIndex].Money < 0 ) gObj[aIndex].Money = 0;
		gObj[number].Money -= gObj[number].TradeMoney;
		if( gObj[number].Money < 0 ) gObj[number].Money = 0;
		gObj[aIndex].Money = gObjMoneyAddCapped(gObj[aIndex].Money, gObj[number].TradeMoney);	// SECURITY FIX (2026-12-02): capped, int zen used to wrap to negative
		gObj[number].Money = gObjMoneyAddCapped(gObj[number].Money, gObj[aIndex].TradeMoney);
		LogAddTD(lMsg.Get(540), gObj[aIndex].AccountID,gObj[aIndex].Name, gObj[number].AccountID, gObj[number].Name, gObj[aIndex].TradeMoney, gObj[number].TradeMoney);
		GJSetCharacterInfo(&gObj[aIndex], aIndex);
		GJSetCharacterInfo(&gObj[number], number);
	}
	else {
		result = 0x02;
		gObjTradeCancel(aIndex);
		gObjTradeCancel(number);
		CGTradeResult(aIndex, result);
		CGTradeResult(number, result);
		return;
	}

	gObj[aIndex].TargetNumber  = -1;
	gObj[aIndex].m_IfState.use = 0;
	gObj[number].TargetNumber  = -1;
	gObj[number].m_IfState.use = 0;
	gObj[aIndex].TradeOk = 0;
	gObj[number].TradeOk = 0;
	gObj[aIndex].TradeMoney = 0;
	gObj[number].TradeMoney = 0;

	GCMoneySend(aIndex, gObj[aIndex].Money);
	GCMoneySend(number, gObj[number].Money);

	CGTradeResult(aIndex, result);
	CGTradeResult(number, result);

	GCItemListSend(aIndex);
	GCItemListSend(number);
	
	for( int n=0; n<MAX_TRADEITEM; n++)
	{
		gObj[aIndex].Trade[n].Clear();
		gObj[number].Trade[n].Clear();
	}
	
}
