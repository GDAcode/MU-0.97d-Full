//----------------------------------------------------------------------------
// GAME SERVER - USERINVENTORY.CPP
// Split out of user.cpp in T04: drop, inventory, vault and Chaos Box on the object (T32, T36, T37, T38). Functions moved unchanged.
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



// 무기
// type, index, level, skill, option

// 몬스터의 아이템을 로드한다.
void gObjMonsterItemLoadScript(LPOBJECTSTRUCT lpObj, char *script_file)
{
	if((SMDFile=fopen(script_file,"r")) == NULL)	
	{
		MsgBox("file open error %s", script_file);
		return ;
	}
	SMDToken Token;
	int type;
	int index;
	int level;
	int op1;
	int op2;
	int op3;
	int incount=0;

	while( true )
	{
		Token = (*GetToken)();
		if(Token == END) break;
		if(Token == NUMBER)
		{
			type	= (int)TokenNumber;
			Token = (*GetToken)(); index	= (int)TokenNumber;
			Token = (*GetToken)(); level	= (int)TokenNumber;
			Token = (*GetToken)(); op1		= (int)TokenNumber;
			Token = (*GetToken)(); op2		= (int)TokenNumber;
			Token = (*GetToken)(); op3		= (int)TokenNumber;
			
			if( gObjMonsterInventoryInsertItem(lpObj, type, index, level, op1, op2, op3) != 0xFF )
			{
				//LogAdd("(%d)Item 추가(level:%d) : type:%d index:%d level:%d op1%d  op2:%d  op3:%d", lpObj->Class, lpObj->Level, type, index, level, op1, op2,op3);
				incount++;
				if( incount > MAX_INVENTORY-1 ) break;
			}
		}
	}
	fclose(SMDFile);
}


// 몬스터 캐릭터의 레벨과 비슷한 아이템 리스트를 만든다.
// 0.96.40 (0x00463530): index up to 32, Devil Square eye and key (14/17 and 14/18) with rate from
// commonserver.cfg and level by monster level, and stones 14/16.
void gObjGiveItemSearch(LPOBJECTSTRUCT lpObj, int maxlevel)
{
	int result;
	int count=256;
	int incount=0;
	int type;
	int index;
	BYTE InsertPos;
	
	memset(lpObj->pInventoryMap, 0xFF, 8*8);
	while(count--)
	{
		if( (rand()%40) == 0 )	// 법서 나올 확률
		{
			type = 15;
			index = rand()%MAX_ITEM_INDEX;
		}
		else
		{		
			type = rand()%MAX_ITEM_TYPE;
			index = rand()%MAX_ITEM_INDEX;
		}
		// type : 13, 14, 12일때 레벨에 상관없이..
		if( 
			((type==13) && (index<8)) || 
			((type == 14) && ((index == 9) || (index == 10) || (index == 13) || (index == 14) ||
							  (index == 16) || (index == 17) || (index == 18)) ) ||
			((type==12) && (index==15)) 
		)
		{
			int  perc = rand()%8;
			BOOL bDevilSquareItem = FALSE;

			if( type==12 && index==15 )
			{
				perc = rand()%4;
			}
			if( type==14 && index==17 )
			{
				perc = rand()%gEyesOfDevilSquareDropRate;
				bDevilSquareItem = TRUE;
			}
			if( type==14 && index==18 )
			{
				perc = rand()%gKeyOfDevilSquareDropRate;
				bDevilSquareItem = TRUE;
			}
			if( perc != 0 ) continue;

			if( bDevilSquareItem )
			{
				int devillevel;

				if( (rand()%5) == 0 ) continue;

				if( lpObj->Level < 16 )			devillevel = 0;
				else if( lpObj->Level < 41 )	devillevel = 1;
				else if( lpObj->Level < 55 )	devillevel = 2;
				else if( lpObj->Level < 67 )	devillevel = 3;
				else							devillevel = 4;

				if( devillevel == 0 ) continue;

				InsertPos = gObjMonsterInventoryInsertItem(lpObj, type, index, devillevel);
			}
			else
			{
				if( zzzItemLevel(type, index, lpObj->Level) != TRUE ) continue;

				InsertPos = gObjMonsterInventoryInsertItem(lpObj, type, index, 0);
			}
		}
		else
		{
			result = GetLevelItem(type, index, lpObj->Level);
			if( result < 0 ) continue;

			if( (type == 13 && index == 10) || 
				(type == 12 && index == 11) )
			{
				InsertPos = gObjMonsterInventoryInsertItem(lpObj, type, index, result);
			}
			else
			{
				if( result > maxlevel ) continue;

				if( type == 12)
				{
					if( index != 11 ) result = 0;
				}
				if( type == 12 && index == 11 )
				{

				}
				else if( result > maxlevel ) result = maxlevel;

				if( (type == 4 && index == 7) || (type == 4 && index == 15) )	// 석궁,화살 스킬 없이
				{
					result = 0;
				}
				
				InsertPos = gObjMonsterInventoryInsertItem(lpObj, type, index, result);
			}
		}

		if( InsertPos != 0xFF )
		{
			incount++;
			if( incount > MAX_INVENTORY-1 ) break;
		}
	}
}

// 0.96.40 (0x004639F0): puts the item at the given position of the monster's warehouse, without searching for a slot.
BYTE gObjWarehouseInsertItem(LPOBJECTSTRUCT lpObj, int type, int index, int level, int pos)
{
	CItem item;
	int item_type;

	// 0.96.40 (0x00463A0F): ItemGetNumberMake, which returns -1 for an item with no size in ItemAttribute
	item_type = ItemGetNumberMake(type, index);

	item.m_Level = level;
	item.Convert( item_type, 0, 0, 0);

	lpObj->pWarehouse[pos] = item;
	return (BYTE)pos;
}

// 0.96.40 (0x00463A90): second monster list, stored in the warehouse (pWarehouse), with the items of
// monster level minus 25; a monster of level up to 25 has none. S5.4 name.
void gObjGiveItemWarehouseSearch(LPOBJECTSTRUCT lpObj, int maxlevel)
{
	int result;
	int count=256;
	int incount=0;
	int type;
	int index;
	int ItemPos=0;

	int NeedLevel = lpObj->Level-25;
	if( NeedLevel <= 0 )
	{
		return;
	}

	memset(lpObj->pWarehouseMap, 0xFF, MAX_WAREHOUSEITEMS);
	lpObj->WarehouseCount = 0;
	while(count--)
	{
		if( (rand()%40) == 0 )
		{
			type = 15;
			index = rand()%MAX_ITEM_INDEX;
		}
		else
		{		
			type = rand()%MAX_ITEM_TYPE;
			index = rand()%MAX_ITEM_INDEX;
		}

		if( type == 13 && index == 3 )
		{
			continue;
		}

		if( 
			((type==13) && (index<8)) || 
			((type == 14) && ((index == 9) || (index == 10) || (index == 13) || (index == 14) ||
							  (index == 16) || (index == 17) || (index == 18)) ) ||
			((type==12) && (index==15)) 
		)
		{
			int perc = rand()%8;

			if( type==12 && index==15 )
			{
				perc = rand()%5;
			}
			if( type==14 && index==17 )
			{
				perc = 1;
			}
			if( type==14 && index==18 )
			{
				perc = 1;
			}

			if( perc == 0 )
			{
				if( zzzItemLevel(type, index, NeedLevel) == TRUE )
				{
					if( gObjWarehouseInsertItem(lpObj, type, index, 0, ItemPos) != 0xFF )
					{
						ItemPos++;
						incount++;
						if( incount > MAX_INVENTORY-1 ) break;
					}
				}
			}
		}
		else
		{
			result = GetLevelItem(type, index, NeedLevel);
			if( result >= 0 )
			{
				if( (type == 13 && index == 10) || 
					(type == 12 && index == 11) )
				{
					if( gObjWarehouseInsertItem(lpObj, type, index, 0, ItemPos) != 0xFF )
					{
						incount++;
						ItemPos++;
						if( incount > MAX_INVENTORY-1 ) break;
					}
				}
				else if( result <= maxlevel )
				{
					if( gObjWarehouseInsertItem(lpObj, type, index, 0, ItemPos) != 0xFF )
					{
						incount++;
						ItemPos++;
						if( incount > MAX_INVENTORY-1 ) break;
					}
				}
			}
		}
	}
	lpObj->WarehouseCount = ItemPos;
}

//----------------------------------------------------------------------------
// 인벤토리 아이템과 마법을 임시 버퍼에 저장 시킨다.
int gObjInventoryTrans(int aIndex)
{
	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) )
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return FALSE;
	}
	int n;

	if( gObj[aIndex].pTransaction == 1 )
	{
		LogAddTD("[%s][%s] error-L3 : pTransaction(%d) status error %s %d", gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[aIndex].pTransaction, __FILE__, __LINE__);
		// SECURITY FIX (2026-12-03): a transaction is still open (its window was closed without 0x87/0x3D).
		// Copying Inventory1 again would bring back what already left Inventory2 (into the chaos box or
		// onto the floor) and duplicate it (audit N3). What the player has now (Inventory2) is kept.
		gObjInventoryCommit(aIndex);
	}
	
	for( n=0; n<MAX_MAGIC; n++)
	{
		gObj[aIndex].m_lpMagicBack[n] = gObj[aIndex].Magic[n];
	}
	for( n=0; n<MAX_INVENTORY; n++)
	{
		gObj[aIndex].Inventory2[n] = gObj[aIndex].Inventory1[n];
	}
	memcpy(gObj[aIndex].InventoryMap2, gObj[aIndex].InventoryMap1, MAX_INVENTORYMAP);
	gObj[aIndex].InventoryCount2 = gObj[aIndex].InventoryCount1;
	gObjSetInventory2Pointer(&gObj[aIndex]);
	gObj[aIndex].pTransaction = 1;
	
	LogAddL("Trade Transaction (%s)", gObj[aIndex].Name );
	return TRUE;
}

//----------------------------------------------------------------------------
// 임시 버퍼에 저장된 내용을 적용시킨다.
int gObjInventoryCommit(int aIndex)
{
	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) )
	{
		LogAddTD("error : gObjInventoryCommit() - aIndex out of bound %s %d",__FILE__, __LINE__);
		return FALSE;
	}
	int n;

	if( gObj[aIndex].pTransaction == 0 ) 
	{
		LogAddTD("[%s][%s] error-L3 : pTransaction(%d) status error %s %d", gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[aIndex].pTransaction, __FILE__, __LINE__);
		return FALSE;
	}
	if( gObj[aIndex].pTransaction == 2 )
	{
		LogAddTD("[%s][%s] error-L3 : pTransaction(%d) status2", gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[aIndex].pTransaction);
		return TRUE;
	}

	for( n=0; n<MAX_INVENTORY; n++)
	{
		gObj[aIndex].Inventory1[n] = gObj[aIndex].Inventory2[n];
	}
	memcpy(gObj[aIndex].InventoryMap1, gObj[aIndex].InventoryMap2, MAX_INVENTORYMAP);
	gObj[aIndex].InventoryCount1 = gObj[aIndex].InventoryCount2;
	gObjSetInventory1Pointer(&gObj[aIndex]);
	gObj[aIndex].pTransaction = 2;
	
	LogAddL("Trade Commit (%s)", gObj[aIndex].Name );

	return TRUE;
}


int gObjInventoryRollback(int aIndex)
{
	int n;

	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) )
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return FALSE;
	}
	
	if( gObj[aIndex].pTransaction == 0 )
	{
		LogAddTD("[%s][%s] error-L3 : pTransaction(%d) status error %s %d", gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[aIndex].pTransaction, __FILE__, __LINE__);
		return FALSE;
	}
	
	// 롤백까지 완료된 상태..
	if( gObj[aIndex].pTransaction == 3 ) 
	{
		LogAddTD("[%s][%s] error-L3 : pTransaction(%d) status2", gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[aIndex].pTransaction);
		return TRUE;
	}

	for( n=0; n<MAX_MAGIC; n++)
	{
		gObj[aIndex].Magic[n] = gObj[aIndex].m_lpMagicBack[n];
	}
	
	for( n=0; n<MAX_INVENTORY; n++)
	{
		gObj[aIndex].Inventory2[n].Clear();
	}
	//memcpy(gObj[aIndex].InventoryMap1, gObj[aIndex].InventoryMap2, MAX_INVENTORYMAP);
	//gObj[aIndex].InventoryCount1 = gObj[aIndex].InventoryCount2;
	
	//memcpy(gObj[aIndex].InventoryMap1, gObj[aIndex].InventoryMap2, MAX_INVENTORYMAP);
	//gObj[aIndex].InventoryCount1 = gObj[aIndex].InventoryCount2;
	gObjSetInventory1Pointer(&gObj[aIndex]);
	gObj[aIndex].pTransaction = 3;

	LogAddL("Trade Rollback (%s)", gObj[aIndex].Name );
	return TRUE;
}

// 인벤토리에서 아이템을 크기만큼 다른값으로 넣는다.
void gObjInventoryItemSet(int aIndex, int itempos, BYTE set_byte)
{
	if( itempos < MAX_EQUIPMENT ) return;
	if( itempos > MAX_INVENTORY-1 ) return;
	
	int width, height;

	if( gObj[aIndex].pInventory[itempos].GetSize( width, height ) == FALSE ) 
	{
		LogAdd(lMsg.Get(527), __FILE__, __LINE__);
		return;
	}
	gObjInventoryItemBoxSet(aIndex, itempos, width, height, set_byte);	
}

// InventoryMap 을 어떤 값으로 세킹한다.
void gObjInventoryItemBoxSet(int aIndex, int itempos, int xl, int yl, BYTE set_byte)
{
	int itemposx, itemposy;
	int xx, yy;

	itemposx = (itempos-MAX_EQUIPMENT)%8;
	itemposy = (itempos-MAX_EQUIPMENT)/8;

	for( int y=0; y<yl; y++)
	{
		yy = itemposy+y;
		for( int x=0; x<xl; x++)
		{
			xx = itemposx+x;
			if( ExtentCheck(xx, yy, 8, 8) == TRUE )
			{
				*(gObj[aIndex].pInventoryMap+((itemposy+y)*8)+(itemposx+x)) = set_byte;
			}
			else {
				LogAdd("error : %s %d",__FILE__, __LINE__);
				return;
			}
		}
	}
}

// 
// 아이템을 인벤토리에서 삭제한다.
BYTE gObjInventoryDeleteItem(int aIndex, int itempos)
{
	//if( itempos ) 에러체크.. 해줄까??
	
	// 지우려는 아이템이 장비쪽(위쪽) 이면 그냥 삭제시키고..
	if( itempos < MAX_EQUIPMENT )
	{
		int result = gObjMagicDel(&gObj[aIndex], gObj[aIndex].pInventory[itempos].m_Special[0], (BYTE)gObj[aIndex].pInventory[itempos].m_Level);
		if( result >= 0 )
		{
			GCMagicListOneDelSend(aIndex, result, gObj[aIndex].pInventory[itempos].m_Special[0], (BYTE)gObj[aIndex].pInventory[itempos].m_Level, 0 );
		}

		gObj[aIndex].pInventory[itempos].Clear();
	}
	else // 아래쪽이면.
	{
		// 없어진 인벤토리 영역을 지운다.
		gObjInventoryItemSet(aIndex, itempos, 0xFF);
		gObj[aIndex].pInventory[itempos].Clear();
	}
	return TRUE;
}


// 창고에서 삭제한다.
BYTE gObjWarehouseDeleteItem(int aIndex, int itempos)
{
	// 없어진 인벤토리 영역을 지운다.
	gObjWarehouseItemSet(aIndex, itempos, 0xFF);
	gObj[aIndex].pWarehouse[itempos].Clear();
	return TRUE;
}

//  삭제한다.
BYTE gObjChaosBoxDeleteItem(int aIndex, int itempos)
{
	// 없어진 인벤토리 영역을 지운다.
	gObjChaosItemSet(aIndex, itempos, 0xFF);
	gObj[aIndex].pChaosBox[itempos].Clear();
	return TRUE;
}


// 
// 아이템을 인벤토리에 추가한다.
BYTE gObjInventoryInsertItem(int aIndex, int item_num)
{	
	int w, h;
	int map_num;
	int iwidth, iheight;
	BYTE blank=0;
	
	map_num = gObj[aIndex].MapNumber;	
	if( MapC[map_num].m_cItem[item_num].live == 0 ) 
	{
		
		return 0xFF;
	}

	if( MapC[map_num].m_cItem[item_num].GetSize(iwidth, iheight) == FALSE )
	{
		LogAdd(lMsg.Get(527), __FILE__, __LINE__);
		
		return 0xFF;
	}

	for( h=0; h<8; h++)
	{		
		for( w=0; w<8; w++)	
		{
			// 비어있는지 체크
			if( *(gObj[aIndex].pInventoryMap+(h*8)+w) == 0xFF )
			{
				blank = gObjInventoryRectCheck(aIndex, w, h, iwidth,iheight);
				// 
				if( blank == 0xFE )	goto GOTO_EndFunc;
				if( blank != 0xFF )	// 인벤토리에 자리가 있다면
				{
					gObj[aIndex].pInventory[blank] = MapC[map_num].m_cItem[item_num];
					//LogAdd("아이템 번호 : %d", gObj[aIndex].pInventory[blank].m_Number);
					gObjInventoryItemSet(aIndex, blank, (BYTE)gObj[aIndex].pInventory[blank].m_Type);
					return blank;
				}
			}
		}
	}

GOTO_EndFunc :

	
	return 0xFF;
}

DWORD gGetItemNumber()
{
	return gItemNumberCount;
}

void gPlusItemNumber()
{
	//gItemNumberCount++;
	//gItemNumberCount = 0;
	//LogAdd("아이템 번호 증가 : %d",gItemNumberCount);
}

BYTE gObjInventoryInsertItem(int aIndex, CItem item)
{
	int w, h;
	int iwidth, iheight;
	BYTE blank=0;

	if( item.GetSize(iwidth, iheight) == FALSE )
	{
		LogAdd(lMsg.Get(527), __FILE__, __LINE__);		
		return 0xFF;
	}
	for( h=0; h<8; h++)
	{
		for( w=0; w<8; w++)				
		{
			// 비어있는지 체크
			if( *(gObj[aIndex].pInventoryMap+(h*8)+w) == 0xFF )
			{				
				blank = gObjInventoryRectCheck(aIndex, w, h, iwidth,iheight);
				// 
				if( blank == 0xFE ) goto GOTO_EndFunc;
				if( blank != 0xFF )	{	// 인벤토리에 자리가 있다면
					gObj[aIndex].pInventory[blank] = item;
					//LogAdd("아이템 번호 : %d", item.m_Number);
					//gObj[aIndex].pInventory[blank].m_Number = gGetItemNumber();
					//gPlusItemNumber();
					gObjInventoryItemSet(aIndex, blank, (BYTE)gObj[aIndex].pInventory[blank].m_Type);

					//LogAdd("시리얼 검색");
					if( gObjInventorySearchSerialNumber(&gObj[aIndex], item.m_Number) == FALSE )
					{
						return 0xFF;
					}
					return blank;
				}
			}
		}
	}
GOTO_EndFunc :
	
	return 0xFF;
}

BYTE gObjInventoryInsertItem(int aIndex, CMapItem* item)
{
	int w, h;
	int iwidth, iheight;
	BYTE blank=0;
	CItem copyitem;

	if( item->GetSize(iwidth, iheight) == FALSE )
	{
		LogAdd(lMsg.Get(527), __FILE__, __LINE__);		
		return 0xFF;
	}


	for( h=0; h<8; h++)
	{
		for( w=0; w<8; w++)				
		{
			// 비어있는지 체크
			if( *(gObj[aIndex].pInventoryMap+(h*8)+w) == 0xFF )
			{				
				blank = gObjInventoryRectCheck(aIndex, w, h, iwidth,iheight);
				// 
				if( blank == 0xFE ) goto GOTO_EndFunc;
				if( blank != 0xFF )	{	// 인벤토리에 자리가 있다면
					// 0.96.40 (0x00469DE7): durability goes in before Convert, which also takes the excellent option
					copyitem.m_Level = item->m_Level;
					copyitem.m_Durability = item->m_Durability;
					copyitem.Convert(item->m_Type, item->m_Option1,item->m_Option2, item->m_Option3, item->m_NewOption);
					copyitem.m_Number     = item->m_Number;

					gObj[aIndex].pInventory[blank] = copyitem;
					//LogAdd("아이템 번호 : %d", item->m_Number);
					//gObj[aIndex].pInventory[blank].m_Number = gGetItemNumber();
					//gPlusItemNumber();
					gObjInventoryItemSet(aIndex, blank, (BYTE)gObj[aIndex].pInventory[blank].m_Type);

					/*
					if( gObjInventorySearchSerialNumber(&gObj[aIndex], item->m_Number) == FALSE )
					{
						return 0xFF;
					}
					*/
					return blank;
				}
			}
		}
	}
GOTO_EndFunc :
	
	return 0xFF;
}

// 아이템을 찾아서 내구력을 올린다.
BOOL gObjSearchItem(LPOBJECTSTRUCT lpObj, int item_type, int add_dur)
{	
	for( int n=MAX_EQUIPMENT; n<MAX_INVENTORY; n++)
	{
		if( lpObj->pInventory[n].IsItem() == TRUE )
		{
			if( lpObj->pInventory[n].m_Type == item_type )
			{
				if( ((int)lpObj->pInventory[n].m_Durability+add_dur) <= 3 )
				{
					lpObj->pInventory[n].m_Durability += add_dur;
					GCItemDurSend(lpObj->m_Index, n, (int)lpObj->pInventory[n].m_Durability, 0);
					//LogAdd("%s 내구력 %d", lpObj->pInventory[n].GetName(), (int)lpObj->pInventory[n].m_Durability);
					return TRUE;
				}				
			}			
		}
	}
	return FALSE;
}

// 지정 아이템의 내구력을 깍는다.
BOOL gObjSearchItemMinus(LPOBJECTSTRUCT lpObj, int pos, int m_dur)
{	
	int n=pos;
	
	if( n < 0 || n > MAX_INVENTORY-1 ) 
	{
		LogAdd("error-L4 : %s %d", __FILE__, __LINE__);
		return TRUE;
	}
	
	if( lpObj->pInventory[n].IsItem() == TRUE )
	{
		if( ((int)lpObj->pInventory[n].m_Durability-m_dur) > 0 )
		{
			lpObj->pInventory[n].m_Durability -= m_dur;
			GCItemDurSend(lpObj->m_Index, n, (int)lpObj->pInventory[n].m_Durability, 1);
			//LogAdd("%s 내구력 %d", lpObj->pInventory[n].GetName(), (int)lpObj->pInventory[n].m_Durability);
			return TRUE;
		}		
		else
		{
			//LogAdd("error-L4 : %s %d 내구력 소모됨", __FILE__, __LINE__);
		}
	}
	else
	{
		//LogAdd("error-L4 : %s %d", __FILE__, __LINE__);
	}
	return FALSE;
}


BYTE gObjShopBuyInventoryInsertItem(int aIndex, CItem item)
{
	int w, h;
	int iwidth, iheight;
	BYTE blank=0;


	if( item.GetSize(iwidth, iheight) == FALSE )
	{
		LogAdd(lMsg.Get(527), __FILE__, __LINE__);		
		return 0xFF;
	}

	for( h=0; h<8; h++)
	{
		for( w=0; w<8; w++)				
		{
			// 비어있는지 체크
			if( *(gObj[aIndex].pInventoryMap+(h*8)+w) == 0xFF )
			{				
				blank = gObjInventoryRectCheck(aIndex, w, h, iwidth,iheight);
				// 
				if( blank == 0xFE ) goto GOTO_EndFunc;
				if( blank != 0xFF )	{	// 인벤토리에 자리가 있다면
					gObj[aIndex].pInventory[blank] = item;
					
					//if( (item.m_serial >= MAKE_ITEMNUM(14,0)) &&
					//	(item.m_Type <= MAKE_ITEMNUM(14,10)) )	// 사과및 물약 시리즈이면.. 번호를 넣지 않는다.
					if( item.m_serial == 0)  
					{
						gObj[aIndex].pInventory[blank].m_Number = 0;
					}
					else
					{
						gObj[aIndex].pInventory[blank].m_Number = gGetItemNumber();
						gPlusItemNumber();
					}
					gObjInventoryItemSet(aIndex, blank, (BYTE)gObj[aIndex].pInventory[blank].m_Type);
					return blank;
				}
			}
		}
	}
GOTO_EndFunc :
	
	return 0xFF;
}


// 인벤토리에 아이템을 추가할수 있는지.. 추가할수 있으면 위치를 리턴..
BYTE gObjInventoryInsertItemTemp(LPOBJECTSTRUCT lpObj, CMapItem *Item)
{
	CItem item;
	int w, h;
	int iwidth, iheight;
	BYTE blank=0;
	
	if( Item->GetSize(iwidth, iheight) == FALSE )
	{
		LogAdd(lMsg.Get(527), __FILE__, __LINE__);
		return 0xFF;
	}

	for( h=0; h<8; h++)		
	{		
		for( w=0; w<8; w++)
		{
			// 비어있는지 체크
			if( *(lpObj->pInventoryMap+(h*8)+w) == 0xFF )
			{				
				blank = gObjInventoryRectCheck(lpObj->m_Index, w, h, iwidth,iheight);
				// 
				if( blank == 0xFE ) goto GOTO_EndFunc;
				if( blank != 0xFF )	{	// 인벤토리에 자리가 있다면					
					return blank;
				}
			}
		}
	}

GOTO_EndFunc :
	return 0xFF;
}

// 타입과 인덱스, 레벨을 넣어 인벤토리에 아이템을 추가한다.
BYTE gObjInventoryInsertItem(LPOBJECTSTRUCT lpObj, int type, int index, int level)
{
	CItem item;
	int w, h;
	int iwidth, iheight;
	BYTE blank=0;
	int item_type;

	item_type = type<<4;
	item_type += index;

	item.m_Level = level;
	item.Convert( item_type, 0);	
	
	if( item.GetSize(iwidth, iheight) == FALSE )
	{
		LogAdd(lMsg.Get(527), __FILE__, __LINE__);
		return 0xFF;
	}

	for( h=0; h<8; h++)		
	{		
		for( w=0; w<8; w++)
		{
			// 비어있는지 체크
			if( *(lpObj->pInventoryMap+(h*8)+w) == 0xFF )
			{				
				blank = gObjInventoryRectCheck(lpObj->m_Index, w, h, iwidth,iheight);
				// 
				if( blank == 0xFE ) goto GOTO_EndFunc;
				if( blank != 0xFF )	{	// 인벤토리에 자리가 있다면
					lpObj->pInventory[blank] = item;
					lpObj->pInventory[blank].m_Number = gGetItemNumber();
					gPlusItemNumber();
					gObjInventoryItemSet(lpObj->m_Index, blank, (BYTE)lpObj->pInventory[blank].m_Type);
					return blank;
				}			
			}
		}
	}

GOTO_EndFunc :
	return 0xFF;
}


// 타입과 인덱스, 레벨을 넣어 몬스터의 인벤토리에 아이템을 추가한다.
BYTE gObjMonsterInventoryInsertItem(LPOBJECTSTRUCT lpObj, int type, int index, int level, int op1, int op2, int op3)
{
	CItem item;
	int w, h;
	int iwidth, iheight;
	BYTE blank=0;
	int item_type;
	int a=0;
	
	
	// 0.96.40 (0x0046A890): ItemGetNumberMake (0x0046A8C0, -1 for item without size in ItemAttribute) and the
	// durability rolled before the Convert.
	item_type = ItemGetNumberMake(type, index);

	item.m_Level = level;
	if( type == 13 && index == 10 )
	{
		item.m_Durability = (float)100+(rand()%100);
	}

	item.Convert( item_type, op1, op2, op3);

	lpObj->pInventory[blank] = item;	
	iwidth = 1;
	iheight = 1;

	for( h=0; h<8; h++)
	{
		for( w=0; w<8; w++)
		{
			// 비어있는지 체크
			if( *(lpObj->pInventoryMap+(h*8)+w) == 0xFF )
			{
				blank = gObjInventoryRectCheck(lpObj->m_Index, w, h, iwidth,iheight);

				if( blank == 0xFE ) goto GOTO_EndFunc;
				if( blank != 0xFF )	
				{	// 인벤토리에 자리가 있다면
					lpObj->pInventory[blank] = item;
					
					*lpObj->pInventoryCount+=1;
					
					gObjInventoryItemBoxSet(lpObj->m_Index, blank, iwidth, iwidth, (BYTE)lpObj->pInventory[blank].m_Type);

					return blank;
				}			

			}
		}
	}

GOTO_EndFunc :

	return 0xFF;
}


// 어떤 유저의 인벤토리에 어떤걸 집어 넣으려고 하는데 비어있는지 체크
BYTE gObjInventoryRectCheck(int aIndex, int sx, int sy, int width, int height)
{
	int x, y;
	int blank = 0;

	// 가로세로 크기를 초과 했다면 
	if( (sx+width) > 8 ) return (BYTE)0xFF;
	if( (sy+height) > 8 ) return (BYTE)0xFE;

	int xx, yy;

	for( y=0; y<height; y++)
	{		
		yy = sy+y;
		for(x=0; x<width; x++)
		{
			xx = sx+x;
			if( ExtentCheck(xx, yy, 8, 8) == TRUE )
			{
				if( *(gObj[aIndex].pInventoryMap+((sy+y)*8)+(sx+x)) != 0xFF ) 
				{
					blank++;
					return (BYTE)0xFF;
				}
			}
			else 
			{
				LogAdd("error : %s %d",__FILE__, __LINE__);
				return (BYTE)0xFF;
			}
		}
	}

	if( blank == 0 ) return (BYTE)(MAX_EQUIPMENT+((sy*8)+sx));

	return (BYTE)0xFF;
}


// 아이템을 착용할수 있는지 체크한다.
BOOL gObjIsItemPut(LPOBJECTSTRUCT lpObj, CItem *lpItem, int pos)
{
	// 현재 착용하려는 아이템이 양손검이면 하나라도 들고 있는지 체크
	if( lpItem->m_TwoHand == TRUE )
	{		
		if( pos == EQUIPMENT_WEAPON_RIGHT ||
			pos == EQUIPMENT_WEAPON_LEFT )
		{
			if( lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT].IsItem() == TRUE )
			{
				if( (lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT].m_Type == MAKE_ITEMNUM(4,7)) ||
					(lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT].m_Type == MAKE_ITEMNUM(4,15)) )
				{					
				}	
				else return FALSE;
			}
			if( lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].IsItem() == TRUE )
			{
				if( (lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].m_Type == MAKE_ITEMNUM(4,7)) ||
					(lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].m_Type == MAKE_ITEMNUM(4,15)) )
				{					
				}	
				else return FALSE;
			}			
		}
	}
	
	if( pos == EQUIPMENT_WEAPON_LEFT )
	{
		// 오른손에 든 무기가 두손 무기라면 왼손에 찰수 없다.
		if( lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT].IsItem() == TRUE )
		{		
			// 활종류라면 착용할수 있다.
			if( (lpItem->m_Type == MAKE_ITEMNUM(4,7)) ||
				(lpItem->m_Type == MAKE_ITEMNUM(4,15)) )
			{					
			}
			else if( lpObj->pInventory[EQUIPMENT_WEAPON_RIGHT].m_TwoHand )
			{
				return FALSE;
			}
		}
	}

	// 대상 위치가 자신의 위치가 아니라면..
	if( lpItem->m_Part != pos ) 
	{
		if( pos == EQUIPMENT_WEAPON_LEFT ||
			pos == EQUIPMENT_WEAPON_RIGHT )
		{
			if( lpItem->m_Part == EQUIPMENT_WEAPON_LEFT ||
				lpItem->m_Part == EQUIPMENT_WEAPON_RIGHT )
			{
				
			}	
			else return FALSE;
		}
		else if( pos == EQUIPMENT_RING_LEFT )
		{
			if( lpItem->m_Part == EQUIPMENT_RING_RIGHT )
			{
			}
			else {
				return FALSE;
			}
		}
		else return FALSE;
	}	
	
	// 검부터 부츠까지는 힘과 민첩만 체크한다.
	if( lpItem->m_Type < MAKE_ITEMNUM(12,0) )	
	{
		if( lpObj->Strength < lpItem->m_RequireStrength ) return FALSE;
		if( lpObj->Dexterity< lpItem->m_RequireDexterity) return FALSE;
	}
	// 그리고  "수호천사" "사탄" "유니리아의 뿔" "얼음의 반지" "독의 반지" "번개의 목걸이" "불의 목걸이"
	// 는 착용 레벨을 확인한다.
	// 0.96.40 (0x0046AEA5): wings (12/0 to 12/6) check the level
	else if( lpItem->m_Type >= MAKE_ITEMNUM(12,0) && lpItem->m_Type <= MAKE_ITEMNUM(12,6) )
	{
		if( lpObj->Level < lpItem->m_RequireLevel ) return FALSE;
	}
	// 0.96.40: the range goes up to 13/15, inclusive
	else if( lpItem->m_Type >= MAKE_ITEMNUM(13,0) && lpItem->m_Type <= MAKE_ITEMNUM(13,15))
	{
		if( lpItem->m_Type == MAKE_ITEMNUM(13,10) )	// 변신 반지는 레벨(종류)에 따라 제한 레벨이 정해졌다.
		{
			if( lpItem->m_Level  <= 2 )
			{
				if( lpObj->Level < 20 ) return FALSE;
			}
			else if( lpObj->Level < 50 ) return FALSE;
		}
		// 0.96.40: Uniria (13/2) and Dinorant (13/3) cannot be equipped in Atlans (map 7)
		else if( lpItem->m_Type == MAKE_ITEMNUM(13,2) )
		{
			if( lpObj->MapNumber == 7 ) return FALSE;
			if( lpObj->Level < lpItem->m_RequireLevel ) return FALSE;
		}
		else if( lpItem->m_Type == MAKE_ITEMNUM(13,3) )
		{
			if( lpObj->MapNumber == 7 ) return FALSE;
			if( lpObj->Level < lpItem->m_RequireLevel ) return FALSE;
		}
		else 
		{
			if( lpObj->Level < lpItem->m_RequireLevel ) return FALSE;
		}
	}
	// 나머지는 착용 할 수 없다.
	// 0.96.40 (0x0046B000): the binary compares with 0xE00 (14<<8), not with item number 14/0
	else if( lpItem->m_Type > 0xE00 ) return FALSE;

	

	return TRUE;
}


// 어떤 유저의 창고에 아이템을 집어 넣으려고 하는데 비어있는지 체크
BYTE gObjWerehouseRectCheck(int aIndex, int sx, int sy, int width, int height)
{
	int x, y;
	int blank = 0;
	
	// 가로세로 크기를 초과 했다면 
	if( (sx+width) > 8 ) return (BYTE)0xFF;
	if( (sx+width) < 0 ) return (BYTE)0xFF;
	if( (sy+height) > 15 ) return (BYTE)0xFF;
	if( (sy+height) < 0  ) return (BYTE)0xFF;
	int xx, yy;

	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];

	for( y=0; y<height; y++)
	{		
		yy = sy+y;
		for(x=0; x<width; x++)
		{
			xx = sx+x;
			if( ExtentCheck(xx, yy, 8, 15) == TRUE )
			{
				if( *(gObj[aIndex].pWarehouseMap+((sy+y)*8)+(sx+x)) != 0xFF ) 
				{
					blank++;
					return (BYTE)0xFF;
				}
			}
			else 
			{
				LogAdd("error : %s %d",__FILE__, __LINE__);
				return (BYTE)0xFF;
			}
		}
	}

	if( blank == 0 ) return (BYTE)(((sy*8)+sx));

	return (BYTE)0xFF;
}


// 어떤 유저의 창고에 아이템을 집어 넣으려고 하는데 비어있는지 체크
BYTE gObjMapRectCheck(LPBYTE lpMapBuf, int sx, int sy, int ex, int ey, int width, int height)
{
	int x, y;
	int blank = 0;
	
	// 가로세로 크기를 초과 했다면 
	if( ((sx+width) > ex) || ((sx+width) < 0)) return (BYTE)0xFF;
	if( ((sy+height) > ey) || ((sy+height) < 0)) return (BYTE)0xFF;
	
	int xx, yy;
	
	for( y=0; y<height; y++)
	{		
		yy = sy+y;
		for(x=0; x<width; x++)
		{
			xx = sx+x;
			if( ExtentCheck(xx, yy, ex, ey) == TRUE )
			{
				if( *(lpMapBuf+((sy+y)*ex)+(sx+x)) != 0xFF ) 
				{
					blank++;
					return (BYTE)0xFF;
				}
			}
			else 
			{
				LogAdd("error : %s %d",__FILE__, __LINE__);
				return (BYTE)0xFF;
			}
		}
	}

	if( blank == 0 ) return (BYTE)(((sy*ex)+sx));

	return (BYTE)0xFF;
}


void gObjWarehouseItemBoxSet(int aIndex, int itempos, int xl, int yl, BYTE set_byte)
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
			if( ExtentCheck(xx, yy, 8, 15) == TRUE )
			{
				*(gObj[aIndex].pWarehouseMap+((itemposy+y)*8)+(itemposx+x)) = set_byte;
			}
			else {
				LogAdd("error : %d/%d  %s %d",xx,yy,__FILE__, __LINE__);
				return;
			}
		}
	}
}



// 창고에 아이템을 크기만큼 다른값으로 넣는다.
void gObjWarehouseItemSet(int aIndex, int itempos, BYTE set_byte)
{
	if( itempos < 0 ) return;
	if( itempos > MAX_WAREHOUSEITEMS-1 ) return;
	
	int width, height;

	if( gObj[aIndex].pWarehouse[itempos].GetSize( width, height ) == FALSE ) 
	{
		LogAdd(lMsg.Get(527), __FILE__, __LINE__);
		return;
	}
	gObjWarehouseItemBoxSet(aIndex, itempos, width, height, set_byte);	
}


void gObjChaosItemBoxSet(int aIndex, int itempos, int xl, int yl, BYTE set_byte)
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
				*(gObj[aIndex].pChaosBoxMap+((itemposy+y)*8)+(itemposx+x)) = set_byte;
			}
			else {
				LogAdd("error : %d/%d  %s %d",xx,yy,__FILE__, __LINE__);
				return;
			}
		}
	}
}



// 아이템을 크기만큼 다른값으로 넣는다.
void gObjChaosItemSet(int aIndex, int itempos, BYTE set_byte)
{
	if( itempos < 0 ) return;
	if( itempos > MAX_CHAOSBOXITEMS-1 ) return;
	
	int width, height;

	if( gObj[aIndex].pChaosBox[itempos].GetSize( width, height ) == FALSE ) 
	{
		LogAdd(lMsg.Get(527), __FILE__, __LINE__);
		return;
	}
	gObjChaosItemBoxSet(aIndex, itempos, width, height, set_byte);	
}


BYTE gObjChaosBoxInsertItemPos(int aIndex, CItem item, int pos, int source)
{
	if( pos < 0 || pos > MAX_CHAOSBOXITEMS-1 )
	{
		return 0xFF;
	}
	
	LPOBJECTSTRUCT	lpObj;

	BYTE			TempMap[MAX_CHAOSBOXITEMS];				// 인벤토리 임시 버퍼
	int				w, h, iwidth, iheight;
	int				blank;
	BOOL			useClass=FALSE;

	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	// 옮길 위치에 아이템이 존재하는가?
	if( lpObj->pChaosBox[pos].IsItem() == TRUE ) return 0xFF;

	// 옮길 아이템이 존재하는가?
	if( item.IsItem() == FALSE ) return 0xFF;
	
	w = pos%8;
	h = pos/8;
		
	if( ExtentCheck(w, h, 8, 4) == FALSE) return 0xFF;
	item.GetSize(iwidth, iheight);

	if( source >= 0 )
	{
		memcpy(TempMap, lpObj->pChaosBoxMap, MAX_CHAOSBOXITEMS);
		
		gObjChaosItemBoxSet(lpObj->m_Index, source, iwidth, iheight, 0xFF);
	}
	// 비어있지않다면.. 리턴..
	if( *(lpObj->pChaosBoxMap+(h*8)+w) != 0xFF ) 
	{
		if( source >= 0 )
		{
			memcpy(lpObj->pChaosBoxMap, TempMap, MAX_CHAOSBOXITEMS);
		}
		return 0xFF;
	}

	blank = gObjMapRectCheck(lpObj->pChaosBoxMap, w, h, 8, 4, iwidth, iheight);
	//	gObjWerehouseRectCheck(lpObj->m_Index, w, h, iwidth, iheight);
	
	if( blank == 0xFF )
	{
		if( source >= 0 )
		{
			memcpy(lpObj->pChaosBoxMap, TempMap, MAX_CHAOSBOXITEMS);
		}
		return 0xFF;
	}
	lpObj->pChaosBox[pos] = item;
	return pos;
}


// 창고의 특정 위치에 아이템을 추가한다.
BYTE gObjWarehouseInsertItemPos(int aIndex, CItem item, int pos, int source)
{
	if( pos < 0 || pos > MAX_WAREHOUSEITEMS-1 )
	{
		return 0xFF;
	}
	
	LPOBJECTSTRUCT	lpObj;

	BYTE			TempMap[MAX_WAREHOUSEITEMS];				// 인벤토리 임시 버퍼
	int				w, h, iwidth, iheight;
	int				blank;
	BOOL			useClass=FALSE;

	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	// 옮길 위치에 아이템이 존재하는가?
	if( lpObj->pWarehouse[pos].IsItem() == TRUE ) return 0xFF;

	// 옮길 아이템이 존재하는가?
	if( item.IsItem() == FALSE ) return 0xFF;
	
	w = pos%8;
	h = pos/8;
		
	if( ExtentCheck(w, h, 8, 15) == FALSE) return 0xFF;
	item.GetSize(iwidth, iheight);

	if( source >= 0 )
	{
		memcpy(TempMap, lpObj->pWarehouseMap, MAX_WAREHOUSEITEMS);
		gObjWarehouseItemBoxSet(lpObj->m_Index, source, iwidth, iheight, 0xFF);
	}
	// 비어있지않다면.. 리턴..
	if( *(lpObj->pWarehouseMap+(h*8)+w) != 0xFF ) 
	{
		if( source >= 0 )
		{
			memcpy(lpObj->pWarehouseMap, TempMap, MAX_WAREHOUSEITEMS);
		}
		return 0xFF;
	}

	blank = gObjWerehouseRectCheck(lpObj->m_Index, w, h, iwidth, iheight);
	
	if( blank == 0xFF )
	{
		if( source >= 0 )
		{
			memcpy(lpObj->pWarehouseMap, TempMap, MAX_WAREHOUSEITEMS);
		}
		return 0xFF;
	}
	lpObj->pWarehouse[pos] = item;
	return pos;
}

// 특정 위치에 아이템을 추가한다.
BYTE gObjInventoryInsertItemPos(int aIndex, CItem item, int pos, int RequestCheck)
{
	if( pos < 0 || pos >= MAX_INVENTORY ) // SECURITY FIX (2026-12-02): >= (was >, one past the array)
	{
		return 0xFF;
	}
	LPOBJECTSTRUCT	lpObj;
	BYTE			TempInventoryMap[8*8];				// 인벤토리 임시 버퍼
	int				w, h, iwidth, iheight;
	int				blank;
	BOOL			useClass=FALSE;

	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	// 옮길 위치에 아이템이 존재하는가?
	if( lpObj->pInventory[pos].IsItem() == TRUE ) return 0xFF;

	// 옮길 아이템이 존재하는가?
	if( item.IsItem() == FALSE ) return 0xFF;

	// 대상이 장비 착용 이라면
	if( pos < MAX_EQUIPMENT )
	{
		useClass = item.IsClass(lpObj->Class, lpObj->ChangeUP);	
		
		// 장착하려고 할때 자신의 장비가 아닐경우		
		if( useClass == FALSE )	
		{
			LogAdd(lMsg.Get(528));
			return 0xFF;
		}

		if( RequestCheck )
		{
			if( gObjIsItemPut(lpObj, &item, pos) == FALSE ) return 0xFF;
		}
	

		/*	 2002/03/20
		// 대상 위치가 자신의 위치가 아니라면..
		if( item.m_Part != pos ) 
		{
			if( pos == EQUIPMENT_WEAPON_LEFT ||
				pos == EQUIPMENT_WEAPON_RIGHT )
			{
				if( item.m_Part == EQUIPMENT_WEAPON_LEFT ||
					item.m_Part == EQUIPMENT_WEAPON_RIGHT )
				{
					
				}	
				else return 0x00;
			}
			else if( pos == EQUIPMENT_RING_LEFT )
			{
				if( item.m_Part == EQUIPMENT_RING_RIGHT )
				{
				}
				else {
					return 0x00;
				}
			}
			else return 0x00;
		}
		*/
	}
	else
	{
		w = (pos-MAX_EQUIPMENT)%8;
		h = (pos-MAX_EQUIPMENT)/8;
		
		if( ExtentCheck(w, h, 8, 8) == FALSE) return 0xFF;

		memcpy(TempInventoryMap, lpObj->pInventoryMap, 8*8);
		
		item.GetSize(iwidth, iheight);
		//gObjInventoryItemBoxSet(lpObj->m_Index, source, iwidth, iheight, 0xFF);	
		
		// 비어있지않다면.. 리턴..
		if( *(lpObj->pInventoryMap+(h*8)+w) != 0xFF ) {
			memcpy(lpObj->pInventoryMap, TempInventoryMap, 8*8);
			return 0xFF;
		}
		
		blank = gObjInventoryRectCheck(lpObj->m_Index, w, h, iwidth,iheight);
		
		if( blank >= 0xFE )
		{
			memcpy(lpObj->pInventoryMap, TempInventoryMap, 8*8);
			return 0x00;
		}
	}
		
	// 비어있다면 복사
	lpObj->pInventory[pos] = item;

	// 대상아이템 맵영역을 아이템이 있다고 채운다.
	if( pos > MAX_EQUIPMENT-1 )
	{
		gObjInventoryItemSet(aIndex, pos, 1);
	}		
	
	// 아이템에 스킬이 있으면 스킬 리스트에 추가한다.
	if( pos < MAX_EQUIPMENT )
	{
		CItem *lpItem;	
		lpItem = (CItem*)&lpObj->pInventory[pos];
		if( lpItem->m_Option1 )
		{
			int addskill = gObjWeaponMagicAdd(lpObj, lpItem->m_Special[0], (BYTE)lpItem->m_Level);
			if( addskill >= 0 ) {
				GCMagicListOneSend(lpObj->m_Index, addskill,lpItem->m_Special[0], (BYTE)lpItem->m_Level, 0);
			}
		}
	}	
	
	// 0.96.40 (0x0046BCE0): ends here; does not redo the CharSet nor send 0x25 (0.78 did both)
	return pos;
}

// 오브젝트에서 같은 아이템 시리얼 번호가 있는지 검사한다.
BOOL gObjInventorySearchSerialNumber(LPOBJECTSTRUCT lpObj, DWORD serial)
{
	DWORD s_num;
	int   count=0;
	int   n;

	if(gItemSerialCheck==FALSE) return TRUE;

#if (TESTSERVER==1 && LOCALCONNECT==1)
	return TRUE;
#endif

	if( serial == 0 ) return TRUE;

	for( n=0; n<MAX_INVENTORY; n++)
	{
		s_num = lpObj->pInventory[n].GetNumber();

		if( s_num != 0 && s_num == serial )	// 0이 아니고 시리얼 넘버와 같은 아이템이 있다면
		{			
			count++;
		}
	}
	
	if( count <= 1 ) return TRUE;
	
	for( n=0; n<MAX_INVENTORY; n++)
	{
		s_num = lpObj->pInventory[n].GetNumber();
		if( s_num != 0 && s_num == serial )	// 0이 아니고 시리얼 넘버와 같은 아이템이 있다면
		{
			// 0.96.40 (0x0046C050): goes out via LogAddTD, no color
			LogAddTD(lMsg.Get(529),lpObj->AccountID, lpObj->Name, lpObj->pInventory[n].GetName(), n, s_num);
			GCServerMsgStringSend(lMsg.Get(1102), lpObj->m_Index, 1);
			gObjUserKill(lpObj->m_Index);
			//gObjInventoryDeleteItem(lpObj->m_Index, n);
			/*ItemMovePathSave(lpObj->AccountID, lpObj->Name, lpObj->pInventory[n].m_Level, lpObj->MapNumber, 
						lpObj->X, lpObj->Y, lpObj->pInventory[n].GetName(), 
						lpObj->pInventory[n].m_Option1, 
						lpObj->pInventory[n].m_Option2,
						lpObj->pInventory[n].m_Option3, 
						lpObj->pInventory[n].m_serial);*/
		}
	}
	return FALSE;
}



// 창고 오브젝트에서 같은 아이템 시리얼 번호가 있는지 검사한다.
BOOL gObjWarehouseSearchSerialNumber(LPOBJECTSTRUCT lpObj, DWORD sirial)
{
	DWORD s_num;
	int   count=0;
	int   n;

#if (TESTSERVER==1)
	#if (LOCALCONNECT==1)
		return TRUE;
	#endif
#endif

	if(gItemSerialCheck==FALSE) return TRUE;

	if( sirial == 0 ) return TRUE;

	for( n=0; n<MAX_WAREHOUSEITEMS; n++)
	{
		s_num = lpObj->pWarehouse[n].GetNumber();

		if( s_num != 0 && s_num == sirial )	// 0이 아니고 시리얼 넘버와 같은 아이템이 있다면
		{			
			count++;
		}
	}
	
	if( count <= 1 ) return TRUE;
	
	for( n=0; n<MAX_WAREHOUSEITEMS; n++)
	{
		s_num = lpObj->pWarehouse[n].GetNumber();
		if( s_num != 0 && s_num == sirial )	// 0이 아니고 시리얼 넘버와 같은 아이템이 있다면
		{
			// 0.96.40 (0x0046C210): goes out through LogAddTD, without color
			LogAddTD(lMsg.Get(530), lpObj->AccountID, lpObj->Name, lpObj->pWarehouse[n].GetName(), n, s_num);
			GCServerMsgStringSend(lMsg.Get(1102), lpObj->m_Index, 1);
			gObjUserKill(lpObj->m_Index);
			//gObjInventoryDeleteItem(lpObj->m_Index, n);
			/*ItemMovePathSave(lpObj->AccountID, lpObj->Name, lpObj->pInventory[n].m_Level, lpObj->MapNumber, 
						lpObj->X, lpObj->Y, lpObj->pInventory[n].GetName(), 
						lpObj->pInventory[n].m_Option1, 
						lpObj->pInventory[n].m_Option2,
						lpObj->pInventory[n].m_Option3, 
						lpObj->pInventory[n].m_sirial);*/
		}
	}
	return FALSE;
}


// SECURITY FIX N16 (2026-12-03): same serial in the inventory and in the (loaded) vault = duplicated item.
static BOOL gObjInventoryWarehouseCrossSerialCheck(LPOBJECTSTRUCT lpObj, DWORD serial)
{
	if( gItemSerialCheck == FALSE ) return TRUE;
	if( serial == 0 ) return TRUE;
	if( lpObj->LoadWareHouseInfo == FALSE ) return TRUE;

	int inv=-1, ware=-1;
	for( int n=0; n<MAX_INVENTORY; n++ )
	{
		if( lpObj->pInventory[n].IsItem() && lpObj->pInventory[n].GetNumber() == serial ) { inv = n; break; }
	}
	if( inv < 0 ) return TRUE;
	for( int n=0; n<MAX_WAREHOUSEITEMS; n++ )
	{
		if( lpObj->pWarehouse[n].IsItem() && lpObj->pWarehouse[n].GetNumber() == serial ) { ware = n; break; }
	}
	if( ware < 0 ) return TRUE;

	LogAddTD("[CopyItem] [%s][%s] same serial %u in inventory (%d) and vault (%d): %s",
		lpObj->AccountID, lpObj->Name, serial, inv, ware, lpObj->pInventory[inv].GetName());
	GCServerMsgStringSend(lMsg.Get(1102), lpObj->m_Index, 1);
	gObjUserKill(lpObj->m_Index);
	return FALSE;
}

BYTE gObjInventoryMoveItem(int aIndex, BYTE source, BYTE target, int & durSsend, int & durTsend, BYTE sFlag, BYTE tFlag, LPBYTE siteminfo )
{
	LPOBJECTSTRUCT	lpObj;
	BYTE			TempInventoryMap[8*8];				// 인벤토리 임시 버퍼
	int				w, h, iwidth, iheight;
	int				blank;
	DWORD			s_num;
	CItem*			sitem;
	CItem*			titem;
	
	durSsend = 0;
	durTsend = 0;

	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	BOOL useClass=FALSE;

	if( sFlag == 2 || tFlag == 2 )
	{
		// 창고 사용이라는데.. 정말 창고 사용중이 아니면.. 아이템을 넣지 않는다.
		if( lpObj->m_IfState.type != I_WAREHOUSE ) 
		{
			LogAdd(lMsg.Get(531), lpObj->AccountID, lpObj->Name);
			return 0xFF;
		}
		else if( lpObj->m_IfState.state == 0 ) 
		{
			LogAdd(lMsg.Get(531), lpObj->AccountID, lpObj->Name);
			return 0xFF;
		}
	}

	// 옮길 아이템이 존재하는지 확인
	switch( sFlag )
	{
	case 0 :
		if( source < 0 || source > MAX_INVENTORY-1 )
		{
			LogAdd("error-L1 : %s %d", __FILE__, __LINE__);
			return 0xFF;
		}
		if( lpObj->pInventory[source].IsItem() == FALSE ) 
		{
			LogAdd(lMsg.Get(532), lpObj->AccountID, lpObj->Name, __LINE__);
			return 0xFF;
		}
		sitem = &lpObj->pInventory[source];

		// 0.96.40 (0x0046C5A5 to 0x0046C614): in Icarus (map 10) you cannot remove the Dinorant without wings
		// equipped, nor the wings without the Dinorant
		if( lpObj->MapNumber == 10 )
		{
			if( source == EQUIPMENT_HELPER )
			{
				if( sitem->m_Type == MAKE_ITEMNUM(13,3) )
				{
					if( lpObj->pInventory[EQUIPMENT_WING].IsItem() == FALSE )
					{
						return 0xFF;
					}
				}
			}
			else if( source == EQUIPMENT_WING )
			{
				if( lpObj->pInventory[EQUIPMENT_HELPER].m_Type != MAKE_ITEMNUM(13,3) )
				{
					return 0xFF;
				}
			}
		}
		break;
	case 2 :	// 창고 
		if( source < 0 || source > MAX_WAREHOUSEITEMS-1 )
		{
			LogAdd("error-L1 : %s %d", __FILE__, __LINE__);
			return 0xFF;
		}
		if( lpObj->pWarehouse[source].IsItem() == FALSE ) 
		{
			LogAdd(lMsg.Get(532), lpObj->AccountID, lpObj->Name, __LINE__);
			return 0xFF;
		}
		sitem = &lpObj->pWarehouse[source];
		break;
	case 3 :	// 카오스박스
		if( source < 0 || source > MAX_CHAOSBOXITEMS-1 )
		{
			LogAdd("error-L1 : %s %d", __FILE__, __LINE__);
			return 0xFF;
		}
		if( lpObj->pChaosBox[source].IsItem() == FALSE ) 
		{
			LogAdd(lMsg.Get(532), lpObj->AccountID, lpObj->Name, __LINE__);
			return 0xFF;
		}
		sitem = &lpObj->pChaosBox[source];
		//lpObj->ChaosSuccessRate -= (sitem->m_BuyMoney/20000);
		//lpObj->ChaosMoney -= lpObj->ChaosSuccessRate*100000;
		//LogAdd("[%s][%s]카오스 필요 젠 : %d 성공확률 : %d",lpObj->AccountID, lpObj->Name, lpObj->ChaosMoney, lpObj->ChaosSuccessRate);
		break;
	default :
		return 0xFF;
	}

	// SECURITY FIX N24 (2026-12-03): a quest item only moves inside the inventory. CGInventoryItemMove
	// checked the item info sent by the client, not the real item.
	if( !(sFlag == 0 && tFlag == 0) && sitem->m_QuestItem )
	{
		return 0xFF;
	}
	
	// 0.96.40 (0x0046C7BB): the type comes with 9 bits (ItemByteConvertRead, 0x004822F0), and the option with the
	// +16 bit; with the type in 1 byte, every item with index above 255 was refused.
	int  type;
	BYTE level, op1, op2, op3, dur;
	
	ItemByteConvert(siteminfo, type, level, op1, op2, op3, dur);
	
	if( (sitem->m_Type    != type  ) ||
		(sitem->m_Level   != level ) ||
		(sitem->m_Option1 != op1   ) ||
		(sitem->m_Option2 != op2   ) ||
		(sitem->m_Option3 != op3   ) )
	{
		LogAddC(LOGC_RED,lMsg.Get(533), type, level, op1, op2, op3, sitem->m_Type, sitem->m_Level, sitem->m_Option1, sitem->m_Option2, sitem->m_Option3);
		return 0xFF;
	}

	switch( tFlag )
	{
	case 0 : 
		if( target< 0 || target > MAX_INVENTORY-1 )
		{
			LogAdd("error-L1 : %s %d", __FILE__, __LINE__);
			return 0xFF;
		}
		titem = &lpObj->pInventory[target];
		break;
	case 2 :
		if( target< 0 || target > MAX_WAREHOUSEITEMS-1 )
		{
			LogAdd("error-L1 : %s %d", __FILE__, __LINE__);
			return 0xFF;
		}
		titem = &lpObj->pWarehouse[target];
		break;
	case 3 :
		if( target< 0 || target > MAX_CHAOSBOXITEMS-1 )
		{
			LogAdd("error-L1 : %s %d", __FILE__, __LINE__);
			return 0xFF;
		}
		titem = &lpObj->pChaosBox[target];
	
		if( sFlag == 0 )
		{
			if(sitem->m_Level < 4 && (sitem->m_Option3*4) < 4) 
			{
				// 0.96.40 (0x0046CA24 to 0x0046CAD7): besides the three from 0.78, (14,22), (13,14), the wings
				// (12,0) to (12,2), the Devil Square eye and key, the Uniria and the Blood Castle scroll and
				// bone are added
				if( sitem->m_Type == MAKE_ITEMNUM(12,15) ||
					sitem->m_Type == MAKE_ITEMNUM(14,13) ||
					sitem->m_Type == MAKE_ITEMNUM(14,14) ||
					sitem->m_Type == MAKE_ITEMNUM(14,22) ||
					sitem->m_Type == MAKE_ITEMNUM(13,14) ) 
				{

				}
				else if( sitem->m_Type >= MAKE_ITEMNUM(12,0) && sitem->m_Type <= MAKE_ITEMNUM(12,2) )
				{
				}
				else if( sitem->m_Type == MAKE_ITEMNUM(14,17) || sitem->m_Type == MAKE_ITEMNUM(14,18) )
				{
				}
				else if( sitem->m_Type == MAKE_ITEMNUM(13,2) )
				{
				}
				else if( sitem->m_Type == MAKE_ITEMNUM(13,16) || sitem->m_Type == MAKE_ITEMNUM(13,17) )
				{
				}
				else return 0xFF;
			}
		}

		//lpObj->ChaosSuccessRate += (titem->m_BuyMoney/20000);
		//lpObj->ChaosMoney += lpObj->ChaosSuccessRate*100000;
		//LogAdd("[%s][%s]카오스 필요 젠 : %d 성공확률 : %d",lpObj->AccountID, lpObj->Name, lpObj->ChaosMoney, lpObj->ChaosSuccessRate);
		break;
	default :
		return 0xFF;
	}	

	s_num = sitem->GetNumber();
	if( gObjInventorySearchSerialNumber(lpObj, s_num) == FALSE )
	{
		return 0xFF;
	}
	if( gObjWarehouseSearchSerialNumber(lpObj, s_num) == FALSE )
	{
		return 0xFF;
	}	
	// SECURITY FIX N16 (2026-12-03): the two checks above never compared the inventory with the vault, so a
	// copy kept in the other one was not seen. Before the move the item exists exactly once.
	if( gObjInventoryWarehouseCrossSerialCheck(lpObj, s_num) == FALSE )
	{
		return 0xFF;
	}

	// 대상 위치에 아이템이 있다면.. 
	if( titem->IsItem() == TRUE  ) 
	{
		int max_count=0;

		// 소스가 약물이고..
		if( sitem->m_Type >= ITEM_POTION && 
			sitem->m_Type <= ITEM_POTION+8) 
		{
			if( titem->m_Durability < 3 ) max_count = 3;
		}
		else if( (sitem->m_Type == MAKE_ITEMNUM(4,15)) ||
    		     (sitem->m_Type == MAKE_ITEMNUM(4,7) ) )
		{
			if( titem->m_Durability < 255 ) max_count = 255;
		}
		if( max_count )
		{			
			if( sFlag != 0 )	// 물약 겹치기는 인벤토리에서만.. 
				return 0xFF;

			// 대상이 같다면..
			// 0.96.40 (0x0046CBE6 to 0x0046CC06): only stacks if the level is also equal
			if( titem->m_Type == sitem->m_Type && titem->m_Level == sitem->m_Level )
			{
				// 최대값보다 작다면 겹치게 한다.
				int total = (int)titem->m_Durability;
				if( total < max_count )
				{
					int sdur = (int)max_count-(int)titem->m_Durability;
					if( sitem->m_Durability < sdur )
					{
						sdur = (int)sitem->m_Durability;
					}
					titem->m_Durability += sdur;
					sitem->m_Durability -= sdur;
					if( sitem->m_Durability > 0 )
					{
						durSsend = 1;
						durTsend = 1;
					}
					else 
					{
						switch( sFlag )
						{
						case 0 :
							gObjInventoryItemSet(lpObj->m_Index, source, 0xFF);
							sitem->Clear();
							GCInventoryItemDeleteSend(lpObj->m_Index, source, 0);
							durTsend = 1;
							break;
						}
						return 0x00;
					}
				}
			}
		}
		return 0xFF;
	}
	// 아이템이 없다면.. 아이템을 이동시킨다.


	// 대상아이템 처리
	switch( tFlag )
	{
	case 0 : 
		// 대상이 장비 착용 이라면
		if( target < MAX_EQUIPMENT )
		{
			// 0.96.40 (0x0046CD60 to 0x0046CDD5): in Icarus (map 10) the transformation ring does not go
			// to the fingers; the type is read from pInventory[source], whatever the source
			if( lpObj->MapNumber == 10 )
			{
				if( target == EQUIPMENT_RING_RIGHT )
				{
					if( sitem->m_Type == MAKE_ITEMNUM(13,10) )	// SECURITY FIX N25 (2026-12-03): the real source (vault/box index read pInventory out of bounds)
					{
						return 0xFF;
					}
				}
				else if( target == EQUIPMENT_RING_LEFT )
				{
					if( sitem->m_Type == MAKE_ITEMNUM(13,10) )	// SECURITY FIX N25 (2026-12-03)
					{
						return 0xFF;
					}
				}
			}

			useClass = sitem->IsClass(lpObj->Class, lpObj->ChangeUP);
			
			// 장착하려고 할때 자신의 장비가 아닐경우
			if( useClass == FALSE )	return 0xFF;

			if( gObjIsItemPut(lpObj, sitem, target) == FALSE ) return 0xFF;
			
			/* 2002/03/20
			// 대상 위치가 자신의 위치가 아니라면..
			if( sitem->m_Part != target ) 
			{
				if( target == EQUIPMENT_WEAPON_LEFT ||
					target == EQUIPMENT_WEAPON_RIGHT )
				{
					if( sitem->m_Part == EQUIPMENT_WEAPON_LEFT ||
						sitem->m_Part == EQUIPMENT_WEAPON_RIGHT )
					{
						//
					}
					else {
						return 0xFF;
					}
				}
				else if( target == EQUIPMENT_RING_LEFT )
				{
					if( sitem->m_Part == EQUIPMENT_RING_RIGHT )
					{
					}
					else {
						return 0xFF;
					}
				}
				else 
				{
					return 0xFF;
				}
			}
			*/
		}
		else // 대상이 인벤토리면..
		{
			w = (target-MAX_EQUIPMENT)%8;
			h = (target-MAX_EQUIPMENT)/8;
			if( ExtentCheck(w, h, 8, 8) == FALSE ) return 0xFF;
			
			sitem->GetSize(iwidth, iheight);
			
			memcpy(TempInventoryMap, lpObj->pInventoryMap, 8*8);
			switch( sFlag )
			{
			case 0 :	// 인벤토리에서 인벤토리
				if( source > MAX_EQUIPMENT-1 )
				{
					gObjInventoryItemBoxSet(lpObj->m_Index, source, iwidth, iheight, 0xFF);	
				}
				break;
			case 2 :	// 창고에서 인벤토리 
				break;
			}
			
			// 비어있지않다면.. 리턴..
			if( *(gObj[aIndex].pInventoryMap+(h*8)+w) != 0xFF ) {
				memcpy(lpObj->pInventoryMap, TempInventoryMap, 8*8);
				return 0xFF;
			}			
			blank = gObjInventoryRectCheck(lpObj->m_Index, w, h, iwidth,iheight);
			if( blank >= 0xFE )
			{
				memcpy(lpObj->pInventoryMap, TempInventoryMap, 8*8);
				return 0xFF;
			}
		}

		s_num = sitem->GetNumber();

		// 비어있다면 복사
		titem = sitem;

		switch( sFlag )
		{
		case 0 :
			lpObj->pInventory[target] = lpObj->pInventory[source];
			gObjInventoryDeleteItem(aIndex, source);
			break;
		case 2 :
			lpObj->pInventory[target] = lpObj->pWarehouse[source];
			gObjWarehouseDeleteItem(aIndex, source);
			break;
		case 3 : 
			lpObj->pInventory[target] = lpObj->pChaosBox[source];
			gObjChaosBoxDeleteItem(aIndex, source);
			break;
		}
		
		// 대상아이템 맵영역을 아이템이 있다고 채운다.
		if( target > MAX_EQUIPMENT-1 )
		{
			gObjInventoryItemSet(aIndex, target, 1);
		}	
		// 아이템에 스킬이 있으면 스킬 리스트에 추가한다.
		if( target < MAX_EQUIPMENT )
		{
			CItem *lpItem;
			lpItem = (CItem*)&lpObj->pInventory[target];
			if( lpItem->m_Option1 )
			{
				int addskill = gObjWeaponMagicAdd(&gObj[aIndex], lpItem->m_Special[0], (BYTE)lpItem->m_Level);
				if( addskill >= 0 ) {
					GCMagicListOneSend(aIndex, addskill, lpItem->m_Special[0], (BYTE)lpItem->m_Level, 0);
				}
			}
		}
		break;
	case 2 : // 대상이 창고이면..		
		{		
		BYTE ret;
		switch( sFlag )
		{
		case 0 :
			ret = gObjWarehouseInsertItemPos(aIndex, lpObj->pInventory[source], target, -1);
			break;
		case 2 :
			ret = gObjWarehouseInsertItemPos(aIndex, lpObj->pWarehouse[source], target, source);
			break;
		}
		
		if( ret == 0xFF )
		{
			return 0xFF;
		}
		}

		switch( sFlag )
		{
		case 0 :	// 인벤에서 창고로..
			lpObj->pWarehouse[target] = lpObj->pInventory[source];
			gObjInventoryDeleteItem(aIndex, source);
			break;
		case 2 :	// 창고에서 창고로
			lpObj->pWarehouse[target] = lpObj->pWarehouse[source];
			gObjWarehouseDeleteItem(aIndex, source);
			break;
		}		

		// 대상아이템 맵영역을 아이템이 있다고 채운다.
		gObjWarehouseItemSet(aIndex, target, 1);
		if( sFlag == 0 )
		{
			// 장비가 변경되었다면 CharSet을 다시 구성한다.
			if( source < MAX_EQUIPMENT )
			{
				if( source == EQUIPMENT_RING_RIGHT || source == EQUIPMENT_RING_LEFT)
				{
					if( lpObj->pWarehouse[target].m_Type == MAKE_ITEMNUM(13,10) )
					{
						gObjChangeUse(&gObj[aIndex]);
					}
				}
				gObjMakePreviewCharSet(aIndex);
				GCEquipmentChange(aIndex, source);
			}
		}
		return 0x02;
	case 3 :
		{		
		BYTE ret;
		switch( sFlag )
		{
		case 0 :
			ret = gObjChaosBoxInsertItemPos(aIndex, lpObj->pInventory[source], target, -1);
			break;
		case 3 :
			ret = gObjChaosBoxInsertItemPos(aIndex, lpObj->pChaosBox[source], target, source);
			break;
		}
		
		if( ret == 0xFF )
		{
			return 0xFF;
		}
		}

		switch( sFlag )
		{
		case 0 :	// 인벤에서 카오스박스로..
			lpObj->pChaosBox[target] = lpObj->pInventory[source];
			gObjInventoryDeleteItem(aIndex, source);
			break;
		case 3 :	// 카오스박스 에서 카오스박스로.
			lpObj->pChaosBox[target] = lpObj->pChaosBox[source];
			gObjChaosBoxDeleteItem(aIndex, source);
			break;
		}		

		// 대상아이템 맵영역을 아이템이 있다고 채운다.
		gObjChaosItemSet(aIndex, target, 1);
		if( sFlag == 0 )
		{
			// 장비가 변경되었다면 CharSet을 다시 구성한다.
			if( source < MAX_EQUIPMENT )
			{
				if( source == EQUIPMENT_RING_RIGHT || source == EQUIPMENT_RING_LEFT)
				{
					if( lpObj->pChaosBox[target].m_Type == MAKE_ITEMNUM(13,10) )
					{
						gObjChangeUse(&gObj[aIndex]);
					}
				}
				gObjMakePreviewCharSet(aIndex);
				GCEquipmentChange(aIndex, source);
			}
		}
		return 0x03;
	}

	if( sFlag == 0 )
	{
		// 장비가 변경되었다면 CharSet을 다시 구성한다.
		if( source < MAX_EQUIPMENT )
		{
			if( lpObj->pInventory[source].IsItem()== TRUE)
			{
				if( lpObj->pInventory[source].m_Type == MAKE_ITEMNUM(13,10) )
				{
					gObjChangeUse(&gObj[aIndex]);
					LogAdd(lMsg.Get(534), gObj[aIndex].Name, lpObj->pInventory[source].m_Level);
				}
			}
			else if( source == EQUIPMENT_RING_RIGHT || source == EQUIPMENT_RING_LEFT)
			{
				if( lpObj->pInventory[target].m_Type == MAKE_ITEMNUM(13,10) )
				{
					gObjChangeUse(&gObj[aIndex]);
				}
			}
			gObjMakePreviewCharSet(aIndex);
			GCEquipmentChange(aIndex, source);
		}
	}

	if( tFlag == 0 )
	{
		// 장비가 변경되었다면 CharSet을 다시 구성한다.
		if( target < MAX_EQUIPMENT )
		{
			if( lpObj->pInventory[target].m_Type == MAKE_ITEMNUM(13,10) )
			{
				gObjChangeUse(&gObj[aIndex]);
				LogAdd(lMsg.Get(534), gObj[aIndex].Name, lpObj->pInventory[target].m_Level);
			}
			gObjMakePreviewCharSet(aIndex);
			GCEquipmentChange(aIndex, target);
		}
	}
	
	//if( target < MAX_EQUIPMENT ) GCEquipmentChange(aIndex, target);
	//if( source < MAX_EQUIPMENT ) GCEquipmentChange(aIndex, source);

	return 0x00;
}

// 0.96.40 (0x0047D050): how many items of the type are in the inventory (equipment included).
// 0.96.40 (0x0047C9F0; gUserFindDevilSquareKeyEyes in S5.4): is there an eye (14/17) and key (14/18) of
// Devil Square in the inventory?
BOOL gUserFindDevilSquareKeyEyes(int aIndex)
{
	BOOL bFindKey  = FALSE;
	BOOL bFindEyes = FALSE;

	for( int n=0; n<MAX_INVENTORY; n++)
	{
		if( gObj[aIndex].pInventory[n].IsItem() == TRUE )
		{
			if( gObj[aIndex].pInventory[n].m_Type == MAKE_ITEMNUM(14,17) ) bFindEyes = TRUE;
			if( gObj[aIndex].pInventory[n].m_Type == MAKE_ITEMNUM(14,18) ) bFindKey  = TRUE;
		}
	}

	if( bFindKey && bFindEyes ) return TRUE;
	return FALSE;
}

// 0.96.40 (0x0047CD70; gObjFind10EventChip in S5.4, T51): are there 10 Renas (14/21, any level) in
// the inventory (equipment included)?
BOOL gObjFind10EventChip(int aIndex)
{
	int count = 0;

	for( int n=0; n<MAX_INVENTORY; n++)
	{
		if( gObj[aIndex].pInventory[n].IsItem() == TRUE )
		{
			if( gObj[aIndex].pInventory[n].m_Type == MAKE_ITEMNUM(14,21) )
			{
				count++;
				if( count >= 10 ) return TRUE;
			}
		}
	}
	return FALSE;
}

// 0.96.40 (0x0047CE30; gObjDelete10EventChip in S5.4, T51): deletes the first 10 Renas (14/21,
// any level) from the inventory, notifying the client of each one.
BOOL gObjDelete10EventChip(int aIndex)
{
	int count = 0;

	for( int n=0; n<MAX_INVENTORY; n++)
	{
		if( gObj[aIndex].pInventory[n].IsItem() == TRUE )
		{
			if( gObj[aIndex].pInventory[n].m_Type == MAKE_ITEMNUM(14,21) )
			{
				gObjInventoryDeleteItem(aIndex, n);
				GCInventoryItemDeleteSend(aIndex, (BYTE)n, 1);
				LogAddTD("[EventChip] [%s][%s] Delete Rena (%d)", gObj[aIndex].AccountID, gObj[aIndex].Name, n);
				count++;
				if( count >= 10 ) return TRUE;
			}
		}
	}
	return FALSE;
}

int gObjGetItemCountInInventory(int aIndex, int itemtype, int itemindex)
{
	int count = 0;
	for( int n = 0; n < MAX_INVENTORY; n++ )
	{
		if( gObj[aIndex].pInventory[n].IsItem() == TRUE )
		{
			if( gObj[aIndex].pInventory[n].m_Type == MAKE_ITEMNUM(itemtype, itemindex) )
			{
				count++;
			}
		}
	}
	return count;
}

// 0.96.40 (0x0047D110): the same count, by item number (gObjGetItemCountInIventory in S5.4).
int gObjGetItemCountInInventory(int aIndex, int itemnum)
{
	int count = 0;
	for( int n = 0; n < MAX_INVENTORY; n++ )
	{
		if( gObj[aIndex].pInventory[n].IsItem() == TRUE )
		{
			if( gObj[aIndex].pInventory[n].m_Type == itemnum )
			{
				count++;
			}
		}
	}
	return count;
}

// 0.96.40 (0x0047D1C0): deletes from the inventory up to count items of the requested type, from slot 0 onward,
// and exits on reaching count. Used by QuestClear (T49).
void gObjDelteItemCountInInventory(int aIndex, int itemtype, int itemindex, int count)
{
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];
	int delcount = 0;

	for( int n = 0; n < MAX_INVENTORY; n++ )
	{
		if( lpObj->pInventory[n].IsItem() == TRUE )
		{
			if( lpObj->pInventory[n].m_Type == MAKE_ITEMNUM(itemtype, itemindex) )
			{
				gObjInventoryDeleteItem(aIndex, n);
				GCInventoryItemDeleteSend(aIndex, (BYTE)n, 1);

				LogAddTD("[DeleteItem] [%s][%s] Delete (%d,%d)(%d)",
						 lpObj->AccountID, lpObj->Name, itemtype, itemindex, n);

				delcount++;
				if( delcount >= count )
					return;
			}
		}
	}
}
