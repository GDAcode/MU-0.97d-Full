//////////////////////////////////////////////////////////////////////////////
// 
//////////////////////////////////////////////////////////////////////////////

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
#include "DevilSquare.h"
#include "BloodCastle.h"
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
#include "EledoradoEvent.h"
#include "GMMng.h"
#include "MultiAttackHackCheck.h"
#include "BattleGround.h"
#include "BattleSoccer.h"
#include "ChaosBox.h"
#include "NSerialCheck.h"
#include "CLoginCount.h"
#include "PacketCheckSum.h"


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

CViewportGuild	ViewGuildMng;

//////////////////////////////////////////////////////////////////////////////
OBJECTSTRUCT	gObj[MAX_OBJECT];
int				gObjCount;
int				gObjMonCount;
int				gObjCallMonCount;

MessageStateMachine	gSMMsg[MAX_OBJECT][MAXMESSAGE];	// 메시지
BILL_CLASS	m_ObjBill[MAX_OBJECT];

HANDLE	hThread_gObjMove;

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
void gObjStateProc(LPOBJECTSTRUCT lpObj, int aMsgCode, int aIndex, int SubCode);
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

int gObjCSFlag=0;
// 8방향 각각 x,y 
short RoadPathTable[16] = {-1,-1,0,-1,1,-1,1,0,1,1,0,1,-1,1,-1,0};
int ConvertEquipment[16] = { 0,1,2,3,4,5,6,7,8,9,0,1,2,3,4,10};


int gItemLoop=0;
int gItemLoop2=0;
int gItemLoopMax=0;
int gObjTotalUser=0;
int gDisconnect=0;
int gServerMaxUser=500;
int aaaaaaaaa=0;
/*
//////////////////////////////////////////////////////////////////////////////
// 사용자의 이동을 담당하는 스레드이다.
// 현재는 1초에 한번씩 캐릭터를 이동시킨다.
DWORD WINAPI ThreadProc_gObjMove(  LPVOID lpParameter )
{		
	DWORD MoveTime;
	int   DelayTime;
	LPOBJECTSTRUCT	lpObj;

	
	while(1)
	{
		WaitForSingleObject(hThread_gObjMove, 100);	// 100ms에 한번만 실행
		
			
		for( int n=0; n<MAX_OBJECT; n++)
		{
			lpObj = (LPOBJECTSTRUCT)&gObj[n];
					
			// 게임을 진행중인 사용자만..
			if( lpObj->Connected == 3 )
			{
				if( lpObj->Type == OBJTYPE_MONSTER );
					//gObjMonsterProcess(lpObj);
				else gObjMsgProc(lpObj);

				if( lpObj->PathCount )
				{
					// 클라이언트가 한타일을 이동하는데 걸리는 시간 480ms
					
					if( lpObj->DelayLevel )
					{
						DelayTime = 300;
					}
					else DelayTime = 0;


					if( (lpObj->PathDir[lpObj->PathCur]%2) == 0 )
					{
						MoveTime = ((lpObj->m_MoveSpeed+DelayTime)*1.4);//sqrt((200*200)+(200*200));
					}
					else MoveTime = (lpObj->m_MoveSpeed+DelayTime); //400
					
					if( (GetTickCount()-lpObj->PathTime) > MoveTime )  
					{ 
//#ifdef _DEBUG
						if( lpObj->PathCur < MAX_ROADPATH ) 
						{
							lpObj->X   = lpObj->PathX[lpObj->PathCur];
							lpObj->Y   = lpObj->PathY[lpObj->PathCur];
							lpObj->Dir = lpObj->PathDir[lpObj->PathCur];
							lpObj->PathTime = GetTickCount();
							lpObj->PathCur++;
							//MapC[lpObj->MapNumber].SetStandAttr(lpObj->X, lpObj->Y);
							//lpObj->m_OldX = lpObj->X;
							//lpObj->m_OldY = lpObj->Y;
							//CreateFrustrum(lpObj->X,lpObj->Y, n);

							if( lpObj->PathCur >= lpObj->PathCount ) // 다 이동했다면..
							{
								lpObj->PathCur = 0;
								lpObj->PathCount = 0;
							}
							//continue;
						}
//#endif
						//MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
					}
					CreateFrustrum(lpObj->X,lpObj->Y, n);
				}
				//gObjRefillProcess(n, lpObj);
			}

		} // for( n )

	} // while(1)	
} 
*/


void MonsterAndMsgProc()
{		
	LPOBJECTSTRUCT	lpObj;

	for( int n=0; n<MAX_OBJECT; n++)
	{
		lpObj = (LPOBJECTSTRUCT)&gObj[n];
		
		// 게임을 진행중인 사용자만..
		if( lpObj->Connected == CSS_GAMEPLAYING )
		{
			if( lpObj->Type == OBJTYPE_MONSTER || lpObj->Type ==  OBJTYPE_NPC ) gObjMonsterProcess(lpObj);
			else 
			{
				gObjMsgProc(lpObj);
				CreateFrustrum(lpObj->X,lpObj->Y, n);
			}
		}
		else if( lpObj->Connected >= CSS_LOGINOK )
		{
			if( lpObj->Type == OBJTYPE_CHARACTER )
			{
				gObjMsgProc(lpObj);
				if( lpObj->Connected == CSS_GAMEPLAYING )
				{
					CreateFrustrum(lpObj->X,lpObj->Y, n);
				}
			}				
		}
	} // for( n )
}

// 몬스터를 움직인다.
void MoveMonsterProc()
{		
	DWORD MoveTime;
	int   DelayTime;
	LPOBJECTSTRUCT	lpObj;
	
	for( int n=0; n<MAX_OBJECT; n++)
	{		
		lpObj = (LPOBJECTSTRUCT)&gObj[n];
		
		// 게임을 진행중인 사용자만..
		if( lpObj->Connected == CSS_GAMEPLAYING )
		{
			if( lpObj->m_State == OBJST_PLAYING )
			{
				// 0.96.40 (0x00459EE3): frozen (m_SkillHarden) does not advance along the path
				if( lpObj->PathCount && lpObj->m_SkillHarden == 0 )
				{
					// 클라이언트가 한타일을 이동하는데 걸리는 시간 480ms
					
					if( lpObj->DelayLevel )
					{
						DelayTime = 300;
					}
					else DelayTime = 0;
					
					if( lpObj->Type == OBJTYPE_MONSTER && lpObj->m_RecallMon >= 100 )
						lpObj->m_MoveSpeed = 200;
					else lpObj->m_MoveSpeed = 400;

					if( (lpObj->PathDir[lpObj->PathCur]%2) == 0 )
					{
						MoveTime = (DWORD)((lpObj->m_MoveSpeed+DelayTime)*1.3);//sqrt((200*200)+(200*200));
					}
					else MoveTime = (lpObj->m_MoveSpeed+DelayTime); //400
					
					
					if( (GetTickCount()-lpObj->PathTime) > MoveTime )  
					{ 
						if( lpObj->PathCur < MAX_ROADPATH-1 ) 
						{
							lpObj->X   = lpObj->PathX[lpObj->PathCur];
							lpObj->Y   = lpObj->PathY[lpObj->PathCur];
							lpObj->Dir = lpObj->PathDir[lpObj->PathCur];

/*if( strcmp(lpObj->AccountID , "SaemSong") == 0 )
	{
		LogAdd("USER DIR : %d", lpObj->Dir);
	}*/
							lpObj->PathTime = GetTickCount();
							lpObj->PathCur++;
						
							if( lpObj->PathCur >= lpObj->PathCount ) // 다 이동했다면..
							{
								lpObj->PathCur = 0;
								lpObj->PathCount = 0;
								if( lpObj->Type == OBJTYPE_MONSTER || lpObj->Type == OBJTYPE_NPC )
								{
									lpObj->PathStartEnd = 0;
								}
							}
						}
					}
					
				}				
				CreateFrustrum(lpObj->X,lpObj->Y, n);
			}	
		}
		
	} // for( n )
}


void gObjRefillProcess(int aIndex, LPOBJECTSTRUCT lpObj)
{
	/*if( GetTickCount()-lpObj->LifeRefillTimer > 10000 )
	{
		if( (lpObj->Life+2) <= lpObj->MaxLife )
		{
			lpObj->Life += 2;
			GCReFillSend(aIndex, lpObj->Life, 0xff);
			lpObj->LifeRefillTimer = GetTickCount();
		}
	}*/
}

//////////////////////////////////////////////////////////////////////////////
// gObj 정보를 초기화 한다.
void gObjInit()
{
	gObjCount = ALLOC_USEROBJECTSTART;
	gObjMonCount = 0;
	gObjCallMonCount = MAX_MONSTER;
	for( int n=0; n<MAX_OBJECT; n++)
	{
		memset(&gObj[n], 0, sizeof(OBJECTSTRUCT));
		gObj[n].Type = 255;
		gObj[n].m_socket = INVALID_SOCKET;
		gObj[n].PathTime = GetTickCount();
		gObj[n].m_RecallMon= -1;
		
		gObj[n].m_lpMagicBack = new CMagicInf [MAX_MAGIC];
		_ASSERT( gObj[n].m_lpMagicBack );		

		gObj[n].Magic	   = new CMagicInf [MAX_MAGIC];
		_ASSERT( gObj[n].Magic );

		gObj[n].Inventory1 = new CItem [MAX_INVENTORY];
		_ASSERT( gObj[n].Inventory1 );		
		
		gObj[n].Inventory2 = new CItem [MAX_INVENTORY];
		_ASSERT( gObj[n].Inventory2 );

		gObj[n].InventoryMap1 = new BYTE [MAX_INVENTORYMAP];
		_ASSERT( gObj[n].InventoryMap1 );

		gObj[n].InventoryMap2 = new BYTE [MAX_INVENTORYMAP];
		_ASSERT( gObj[n].InventoryMap2 );

		gObj[n].Trade			= new CItem [MAX_TRADEITEM];
		_ASSERT( gObj[n].Trade );

		gObj[n].TradeMap		= new BYTE [MAX_TRADEITEM];
		_ASSERT( gObj[n].TradeMap );

		gObj[n].pWarehouse		= new CItem [MAX_WAREHOUSEITEMS];
		_ASSERT( gObj[n].pWarehouse );
	

		gObj[n].pWarehouseMap	= new BYTE [MAX_WAREHOUSEITEMS];
		_ASSERT( gObj[n].pWarehouseMap );
		
		gObj[n].WarehouseCount  = 0;
		gObj[n].pChaosBox		= NULL;

		/*gObj[n].pChaosBox       = new CItem [MAX_CHAOSBOXSIZE];
		_ASSERT( gObj[n].pChaosBox );
		gObj[n].pChaosBoxMap	= new BYTE [MAX_CHAOSBOXSIZE];
		_ASSERT( gObj[n].pChaosBoxMap );
		*/

		gObj[n].PerSocketContext = new PER_SOCKET_CONTEXT;
	}
	InitFrustrum();
}

void gObjEnd()
{	
	gObjAllDisconnect();
	gObjAllLogOut();
	//gObjAllDel();

	//CloseHandle(hThread_gObjMove);

	for( int n=0; n<MAX_OBJECT; n++)
	{
		if( gObj[n].m_lpMagicBack != NULL) 
			delete [] gObj[n].m_lpMagicBack;
		if( gObj[n].Inventory1 != NULL )
			delete [] gObj[n].Inventory1;
		if( gObj[n].Inventory2 != NULL )
			delete [] gObj[n].Inventory2;
		if( gObj[n].InventoryMap1 != NULL )
			delete [] gObj[n].InventoryMap1;
		if( gObj[n].InventoryMap2 != NULL )
			delete [] gObj[n].InventoryMap2;
		if( gObj[n].PerSocketContext != NULL )
			delete gObj[n].PerSocketContext;
		if( gObj[n].Trade != NULL ) 
			delete gObj[n].Trade;
		if( gObj[n].TradeMap != NULL )
			delete gObj[n].TradeMap;
		if( gObj[n].pWarehouse != NULL )
			delete gObj[n].pWarehouse;
		if( gObj[n].pWarehouseMap != NULL )
			delete gObj[n].pWarehouseMap;
		/*
		if( gObj[n].pChaosBox != NULL )
			delete gObj[n].pChaosBox;
		if( gObj[n].pChaosBoxMap != NULL )
			delete gObj[n].pChaosBoxMap;
		*/
	}
}

void gObjClearViewport(LPOBJECTSTRUCT lpObj)
{
	int i;
	for( i=0; i<MAXVIEWPORTOBJECT; i++) 
	{
		lpObj->VpPlayer[i].state   = STVP_NONE;
		lpObj->VpPlayer[i].number  = -1;
		lpObj->VpPlayer2[i].state  = STVP_NONE;
		lpObj->VpPlayer2[i].number = -1;
	}
	lpObj->VPCount = 0;
	lpObj->VPCount2 = 0;
}


// 종료를 알린다.
void gObjCloseSet(int aIndex, int Flag)
{
	if( aIndex < 0 || aIndex > MAX_OBJECT-1 ) return ;
	LPOBJECTSTRUCT	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];
	
	if( lpObj->CloseCount > 0 ) return;

	if( lpObj->Connected == CSS_GAMEPLAYING )
	{
		// 0.96.40 (0x0045AB34): whoever leaves Blood Castle drops the Archangel's weapon
		if( CHECK_BLOODCASTLE(lpObj->MapNumber) )
		{
			g_BloodCastle.SearchUserDropQuestItem(aIndex);
		}
		// 정당 방위 설정 중엔 자동 종료가 안된다.
		if( GetTickCount()-lpObj->MySelfDefenseTime  < (1000*30) )
		{
			GCServerMsgStringSend(lMsg.Get(1133), lpObj->m_Index, 1);
			return;
		}
		if( lpObj->m_IfState.use && 
			(lpObj->m_IfState.type == I_TRADE || 
			lpObj->m_IfState.type == I_WAREHOUSE||
			lpObj->m_IfState.type == I_CHAOSBOX))
		{
			switch( lpObj->m_IfState.type )
			{
			case I_TRADE :
				GCServerMsgStringSend(lMsg.Get(1134), lpObj->m_Index, 1);
				break;
			case I_WAREHOUSE :
				GCServerMsgStringSend(lMsg.Get(1135), lpObj->m_Index, 1);
				break;
			case I_CHAOSBOX :
				GCServerMsgStringSend(lMsg.Get(1151), lpObj->m_Index, 1);	// 카오스 박스를 닫은 후 종료하십시요.
				break;
			}
			return;
		}
	}

	lpObj->CloseCount	= 6;
	lpObj->CloseType	= Flag;
	
	/*switch( Flag )
	{
	case CL_SERVERLIST :
	case CL_EXIT :	// 완전 종료
		if( lpObj->Connected == CSS_GAMEPLAYING )
		{
			if( lpObj->CloseCount < 1 )
			{
				lpObj->CloseCount = 6;
				if( Flag == CL_SERVERLIST )
					lpObj->CloseType = CL_SERVERLIST;
				else lpObj->CloseType = CL_EXIT;
			}
		}
		break;
	
	case CL_BACK :
		// 거래 및 창고 사용 중엔 자동 종료가 안된다.
		if( lpObj->m_IfState.use == 1 && 
			(lpObj->m_IfState.type == I_TRADE || 
			lpObj->m_IfState.type == I_WAREHOUSE))
		{
			switch( lpObj->m_IfState.type )
			{
			case I_TRADE :
				GCServerMsgStringSend("거래창을 닫은 후 종료 하십시요.", lpObj->m_Index, 1);
				break;
			case I_WAREHOUSE :
				GCServerMsgStringSend("창고를 닫은 후 종료 하십시요.", lpObj->m_Index, 1);
				break;
			}
			return;
		}
		if( lpObj->Connected == CSS_GAMEPLAYING )
		{
			if( lpObj->CloseCount < 1 )
			{
				lpObj->CloseCount = 6;
				lpObj->CloseType = CL_BACK;
			}
		}
		else if( lpObj->Connected == CSS_CHARACTERVIEW )
		{
			GCCloseMsgSend(aIndex, 0x02);	// 서버선택으로
		}
		break;
	}
	*/
}

// 캐릭터 트래이드를 클리어한다.
void gObjCharTradeClear(LPOBJECTSTRUCT	lpObj)
{
	memset(lpObj->TradeMap, 0xFF, 4*8);
	for( int i=0; i<MAX_TRADEITEM; i++ ) lpObj->Trade[i].Clear();
	lpObj->TradeMoney = 0;
	lpObj->TradeOk    = 0;
}

// 0.96.40: gObjCharZeroSet at 0x0045AD90, in the binary order.
void gObjCharZeroSet(int aIndex)
{
	int i;
	LPOBJECTSTRUCT	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	memset(lpObj->Name,      0, MAX_IDSTRING);

	lpObj->m_Option		= OPTION_TRADE;
	lpObj->Life			= 0.f;
	lpObj->MaxLife		= 0.f;
	lpObj->AddLife		= 0;
	lpObj->AddMana		= 0;
	lpObj->Live			= 0;
	lpObj->Dir			= 0;
	lpObj->X			= 0;
	lpObj->Y			= 0;
	lpObj->TX			= 0;
	lpObj->TY			= 0;
	lpObj->MTX			= 0;
	lpObj->MTY			= 0;
	lpObj->MapNumber	= 0;
	lpObj->RegenTime	= 0;
	lpObj->m_State		= OBJST_NONE;
	lpObj->RegenOk		= 0;
	lpObj->lpAttackObj	= NULL;
	lpObj->PartyTargetUser	= -1;
	lpObj->m_MoveGateNumber	= -1;
	lpObj->CloseCount   = -1;
	lpObj->CloseType    = -1;
	lpObj->m_IfState.state = -1;
	lpObj->m_IfState.type  = -1;
	lpObj->m_IfState.use   = 0;
	lpObj->m_InterfaceTime = 0;
	lpObj->m_ActionNumber = 0;
	lpObj->m_State = 0;
	lpObj->m_StateSub =0;
	lpObj->m_ViewState = 0;
	lpObj->m_Rest = 0;
	lpObj->m_ViewSkillState = 0;
	lpObj->m_PoisonBeattackCount = 0;
	lpObj->m_ColdBeattackCount = 0;
	lpObj->TradeOk = 0;
	lpObj->sHDCount = 0;
	lpObj->PathCount = 0;
	lpObj->PathCur =0 ;
	lpObj->PathStartEnd = 0;
	lpObj->VPCount = 0;
	lpObj->VPCount2 = 0;
	lpObj->m_ShopTime = 0;
	lpObj->m_ManaFillCount = 0;

	lpObj->DamageMinus			= 0;
	lpObj->DamageReflect		= 0;
	lpObj->MonsterDieGetMoney	= 0;
	lpObj->MonsterDieGetLife	= 0;
	lpObj->MonsterDieGetMana	= 0;

	lpObj->m_CriticalDamage = 0;
	lpObj->m_ExcelentDamage = 0;

	lpObj->UseMagicNumber = 0;
	lpObj->UseMagicTime   = 0;
	lpObj->UseMagicCount  = 0;

	lpObj->OSAttackSerial = -1;
	lpObj->SASCount       = 0;
	lpObj->SkillAttackTime= GetTickCount();

	lpObj->m_AttackSpeed = 0;
	lpObj->m_MagicSpeed = 0;

	lpObj->m_TotalAttackTime = GetTickCount();
	lpObj->m_TotalAttackCount=0;
	lpObj->CheckSumTime		 = GetTickCount()+(1000*10);
	lpObj->CheckSumTableNum  = -1;

	lpObj->m_SumLastAttackTime = 0;
	lpObj->m_DetectCount = 0;
	lpObj->m_DetectSpeedHackTime = 0;
	lpObj->m_SpeedHackPenalty = 0;
	lpObj->m_DetectedHackKickCount = 0;

	lpObj->IsInBattleGround = 0;
	lpObj->m_dwPKTimer = GetTickCount();
	lpObj->CheckTickCount = 0;
	lpObj->m_AttackSpeedHackDetectedCount = 0;

	for( int n=0; n<MAXVIEWPORTOBJECT; n++)
	{
		lpObj->VpPlayer[n].state  = 0;
		lpObj->VpPlayer2[n].state = 0;
		lpObj->VpPlayer[n].number = -1;
		lpObj->VpPlayer2[n].number = -1;
	}
	lpObj->GuildNumber = 0;
	lpObj->lpGuild     = NULL;
	lpObj->PartyNumber	= -1;
	lpObj->PartyTargetUser = -1;
	lpObj->m_Drink		= 0;
	lpObj->Authority    = 0;
	lpObj->AuthorityCode= 0;
	lpObj->Penalty      = 0;
	lpObj->m_RecallMon  = -1;
	lpObj->m_Change		= -1;
	lpObj->LastAttackerID = -1;
	lpObj->m_NotAttackAreaCount = 0;
	lpObj->m_InWebzen	= 0;

	memset(lpObj->CharSet, 0, sizeof(lpObj->CharSet));

	for( i=0; i<MAXSELFDEFENSE; i++)
	{
		lpObj->SelfDefense[i]		= -1;
		lpObj->SelfDefenseTime[i]	= 0;
	}
	lpObj->MySelfDefenseTime	= 0;

	lpObj->m_MagicDefense		= 0;
	lpObj->m_SkillDefense		= 0;
	lpObj->m_SkillDefenseTime	= 0;
	lpObj->m_SkillAttack		= 0;
	lpObj->m_SkillAttackTime	= 0;
	lpObj->m_SkillAttack2		= 0;
	lpObj->m_SkillAttackTime2	= 0;
	lpObj->LoadWareHouseInfo	= FALSE;
	lpObj->m_SkillAddLife		= 0;
	lpObj->m_SkillAddLifeTime	= 0;
	lpObj->m_SkillHarden		= 0;
	lpObj->m_SkillHardenTime	= 0;
	lpObj->m_SkillMagumReduceDefense		= 0;
	lpObj->m_SkillMagumReduceDefenseTime	= 0;

	lpObj->m_SkyBossMonSheildLinkIndex		= -1;
	lpObj->m_SkyBossMonSheild				= 0;
	lpObj->m_SkyBossMonSheildTime			= 0;

	lpObj->m_MoveOtherServer	 = 0;
	lpObj->m_BossGoldDerconMapNumber = -1;

	lpObj->TargetNumber			= 0;
	lpObj->TargetShopNumber		= -1;	// SECURITY FIX N13 (2026-12-03): 0 is a valid shop
	lpObj->WarehouseMoney		= 0;
	lpObj->WarehouseSave	    = FALSE;
	lpObj->WarehouseLock        = 255;
	lpObj->WarehouseCount		= 0;
	lpObj->WarehousePW			= 0;
	lpObj->WarehouseUnfailLock	= 0;
	lpObj->m_bDevilSquareAuth	= FALSE;
	lpObj->m_TimeCount			= 0;
	lpObj->EventChipCount		= 0;
	lpObj->MutoNumber			= 0;
	lpObj->HaveWeaponInHand		= 0;
	lpObj->m_ReqWarehouseOpen	= 0;

	lpObj->m_MaxLifePower			= 0;
	lpObj->m_WizardSkillDefense		= 0;
	lpObj->m_WizardSkillDefenseTime	= 0;
	lpObj->m_PacketChecksumTime		= 0;
	lpObj->AddBP					= 0;
	lpObj->m_CheckLifeTime			= 0;

	memset(lpObj->m_Quest, 0xff, MAX_DBQUEST);
	lpObj->m_SendQuestInfo = FALSE;

	gPacketCheckSum.ClearCheckSum(lpObj->m_Index);	// 0.96.40 (0x0045B465)

	lpObj->m_LastTeleportTime = 0;
	lpObj->m_ClientHackLogCount = 0;
	lpObj->UseEventServer = 0;

	memset(lpObj->pWarehouseMap, 0xFF, MAX_WAREHOUSEITEMS);
	memset(lpObj->TradeMap, 0xFF, MAX_TRADEITEM);

	for( i=0; i<MAX_MAGIC; i++) lpObj->Magic[i].Clear();

	lpObj->MagicCount   = 0;

	for( i=0; i<MAXMESSAGE; i++)
	{
		gSMMsg[aIndex][i].MsgCode = -1;
	}

	for( i=0; i<MAX_WAREHOUSEITEMS; i++)	lpObj->pWarehouse[i].Clear();

	gMultiAttackHackCheck[aIndex].Init();	// 0.96.40 (0x0042D3D0): anti-hack de multi-attack

	lpObj->pTransaction = FALSE;
	gObjMonsterHitDamageInit(lpObj);
	gObjSetInventory1Pointer(&gObj[aIndex]);
	memset(lpObj->pInventoryMap, 0xFF, 8*8);
	gObjCharTradeClear(lpObj);
	for( i=0; i<MAX_WAREHOUSEITEMS; i++)	lpObj->pWarehouse[i].Clear();
	for( i=0; i<MAX_INVENTORY;		i++ )	lpObj->Inventory1[i].Clear();
	for( i=0; i<MAX_INVENTORY;		i++ )	lpObj->Inventory2[i].Clear();
	for( i=0; i<MAX_TRADEITEM;	    i++)    lpObj->Trade[i].Clear();

	gObjClearViewport(&gObj[aIndex]);
}

int gObjGetSocket(SOCKET socket)
{
	// 0.96.40 (0x0045B900): players only (from 0x12C0 onward)
	for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
	{
		if( gObj[n].Connected )
		{
			if( gObj[n].m_socket == socket )
			{
				return n;
			}
		}
	}
	return -1;
}

void gObjSetTradeOption(int aIndex, int option)
{
	if( gObjIsConnected(aIndex) == TRUE ) 
	{
		if( option == 0 ) 
		{
			gObj[aIndex].m_Option &= !OPTION_TRADE;
			GCServerMsgStringSend(lMsg.Get(1121), aIndex, 1);
		}
		else {
			gObj[aIndex].m_Option |= OPTION_TRADE;
			GCServerMsgStringSend(lMsg.Get(1120), aIndex, 1);
		}		
	}
}

// 맵이동 제한 레벨을 얻는다.
int GetMapMoveLevel(LPOBJECTSTRUCT lpObj, int mapnumber, int max_over)
{
	int overLevel=0;
	
	if( mapnumber > MAX_MAP-1 ) 
	{
		mapnumber = 0;
		LogAdd("error-L3 : map number not %s %d", __FILE__, __LINE__);
		return 0;
	}

	if( max_over )
	{
		overLevel = max_over;
	}
	else 
	{
		max_over  = MapMinUserLevel[mapnumber];
		overLevel = MapMinUserLevel[mapnumber];
	}
	
	// 마검사일때는 2/3 로 줄인다.
	if( lpObj->Class == CLASS_MAGUMSA )	
	{		
		if( overLevel > 0 )
		{
			if( max_over > 0 )
			{
				overLevel = ((max_over/3)*2);
			}
		}
	}

	return overLevel;
}


// DB Item 정보를 캐릭터에 세팅한다. (DB Version :  00)
// 0.96.40 (0x0045BB20, DbInventoryItemsLoad in Ghidra). ItemDbByte = 7 (old database, type as
// group*16+index) or 10 (9-bit type: the 9th is the 0x80 of byte 7, which also carries the excellent
// and the 3rd option bit).
void DbItemSetInByte(LPOBJECTSTRUCT lpObj, LPSDHP_DBCHAR_INFORESULT lpMsg, int ItemDbByte)
{
	int		n;
	int		itype;		// as it goes to CItem::Convert; -1 = do not load
	int		_type;		// always group*32+index, for the checks
	CItem	item;
	BYTE	OptionData;
	WORD	hiWord, loWord;

	// 아이템을 세팅한다.
	for( n=0; n<MAX_INVENTORY; n++)
	{
		LPBYTE lpDb = &lpMsg->dbInventory[n*ItemDbByte];

		itype = lpDb[0];

		if( ItemDbByte == MAX_ITEMDBBYTE )
		{
			if( (lpDb[7]&0x80) == 0x80 ) itype += 256;
			_type = itype;
		}
		else
		{
			_type = (itype/16)*MAX_ITEM_INDEX+(itype%16);
		}

		lpObj->pInventory[n].Clear();

		// Empty: 0xFF in the type with 0x80 of byte 7. The binary reads byte 7 also in the
		// 7-byte record (there it is already the first byte of the next record).
		if( lpDb[0] == 0xFF && (lpDb[7]&0x80) == 0x80 ) itype = -1;

		if( IsItem(_type) == FALSE ) itype = -1;

		// Devil's Eye and Key without durability, and Devil Square invitation with durability 255
		if( _type == MAKE_ITEMNUM(14,17) || _type == MAKE_ITEMNUM(14,18) )
		{
			if( lpDb[2] == 0 ) itype = -1;
		}
		if( _type == MAKE_ITEMNUM(14,19) )
		{
			if( lpDb[2] == 0xFF ) itype = -1;
		}

		if( itype != -1 )
		{
			item.m_Level = ((lpDb[1]>>3)&0xF);

			if( _type != MAKE_ITEMNUM(14,11) )
			{
				if( item.m_Level > 15 ) item.m_Level = 0;
			}

			OptionData     = lpDb[1];
			item.m_Option1 = (OptionData>>7)&0x01;
			item.m_Option2 = (OptionData>>2)&0x01;
			item.m_Option3 = OptionData&0x3;

			if( ItemDbByte == MAX_ITEMDBBYTE )
			{
				// The binary separates Dinorant (13,3) from the others, but both branches give the same bit
				if( _type == MAKE_ITEMNUM(13,3) )	item.m_Option3 |= (lpDb[7]&0x40)>>4;
				else								item.m_Option3 |= (lpDb[7]>>4)&0x04;
			}

			item.m_Durability = lpDb[2];

			if( ItemDbByte == MAX_ITEMDBBYTE_V00 )
			{
				item.Convert(itype, item.m_Option1, item.m_Option2, item.m_Option3, 0, 0);
			}
			else
			{
				item.Convert(itype, item.m_Option1, item.m_Option2, item.m_Option3, lpDb[7]&0x3F, 1);
			}

			// 포션의 경우 내구력 0일경우 1로..
			if( _type >= ITEM_POTION && _type <= ITEM_POTION+8 )
			{
				if( item.m_Durability == 0 ) item.m_Durability = 1;
				// 0x0045BE0E: in the reference GameServer.exe the cap of 3 potions per stack is
				// erased with 7 NOPs here (the vault, at 0x004119FE, still has it).
			}
			else if( _type != MAKE_ITEMNUM(13,10) )
			{
				if( item.m_Durability > item.m_BaseDurability ) item.m_Durability = item.m_BaseDurability;
			}

			lpObj->pInventory[n].m_Option1 = item.m_Option1;
			lpObj->pInventory[n].m_Option2 = item.m_Option2;
			lpObj->pInventory[n].m_Option3 = item.m_Option3;

			hiWord = MAKEWORD(lpDb[4], lpDb[3]);
			loWord = MAKEWORD(lpDb[6], lpDb[5]);

			item.m_Number		= MAKELONG(loWord, hiWord);

			gObjInventoryInsertItemPos(lpObj->m_Index, item, n, 0);
		}
	}
}

//----------------------------------------------------------------------------
// 캐릭터 정보를 세팅한다.
//----------------------------------------------------------------------------
BOOL gObjSetCharacter(BYTE *lpdata, int aIndex)
{
	int itype;
	int n;
	char szCharName[MAX_IDSTRING+1];

	LPSDHP_DBCHAR_INFORESULT lpMsg = (LPSDHP_DBCHAR_INFORESULT)lpdata;
	
	if( !CHECK_LIMIT(aIndex, MAX_OBJECT)  )
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return FALSE;
	}
	gObjMoveRecReset(aIndex);	// FIX (2026-12-02): no movement record of a previous session (ProtocolMove.cpp)
	LPOBJECTSTRUCT	lpObj;

	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];
	if( lpObj->Connected < CSS_LOGINOK )
	{
		return FALSE;
	}
	
	// 게임 플레이중인데 다시 세팅이 되었다면.. 종료시킨다.
	if( gObj[aIndex].Connected == CSS_GAMEPLAYING )	
	{
		LogAddC(LOGC_RED,lMsg.Get(498), gObj[aIndex].AccountID, gObj[aIndex].Name);
		return FALSE;
	}
	


	if( (lpMsg->Class) == 0  ||	(lpMsg->Class) == 16 ||
		(lpMsg->Class) == 32 ||	(lpMsg->Class) == 48 ||
		(lpMsg->Class) == 1  ||	(lpMsg->Class) == 17 ||	// 0.96.40 (0x0045C370): 2ª classe
		(lpMsg->Class) == 33 )
	{
		// 알려진 캐릭터이다.
	}
	else 
	{		
		return FALSE;
	}


	gObjCharZeroSet(aIndex);
	if( ChaosBoxInit(lpObj) == FALSE )
	{
		LogAdd("error-L1 : ChaosBox Init error %s %d", __FILE__, __LINE__);
	}
	lpObj->ChaosLock = FALSE;	// SECURITY FIX (2026-12-03): a mix left waiting on the DataServer does not carry over (audit N4)

	lpObj->m_PosNum     = 0;
	lpObj->Level		= lpMsg->Level;
	lpObj->LevelUpPoint = lpMsg->LevelUpPoint;
	lpObj->DbClass		= lpMsg->Class;
	lpObj->Class		= lpMsg->Class>>4;
	lpObj->ChangeUP		= lpMsg->Class&0x07;
	
	szCharName[MAX_IDSTRING] = '\0';
	memcpy(szCharName, lpMsg->Name, MAX_IDSTRING);
	strcpy(lpObj->Name, szCharName);
	//LogAdd("캐릭터 아이디 세팅 : [%s][%s] ", lpObj->AccountID, lpObj->Name);

	if( lpObj->Level < 1 )
	{
		LogAddC(LOGC_RED, "error : %s Level Zero", lpMsg->Name);
		return FALSE;
	}

	lpObj->X			= lpMsg->MapX;
	lpObj->Y			= lpMsg->MapY;
	lpObj->MapNumber	= lpMsg->MapNumber;

	lpObj->StartX       = (BYTE)lpObj->X;
	lpObj->StartY       = (BYTE)lpObj->Y;
	
	if( !CHECK_LIMIT(lpObj->MapNumber, MAX_MAP)  )
	{
		LogAdd("error : Map Number max over. %s %d",__FILE__, __LINE__);
		lpObj->MapNumber = 0;
		MapC[lpObj->MapNumber].GetMapPos(lpObj->MapNumber, lpObj->X, lpObj->Y );
	}
	
	// 레벨이 6보다 작으면 마을에서 태어나고 그 이상이면 종료한 곳에서 태어나게..
	if( lpObj->Level < 6 || lpObj->MapNumber == 9 )	// 0.96.40: also whoever left in Devil Square (map 9)
	{
		if( lpObj->Class == CLASS_ELF )	{
			lpObj->MapNumber = 3;
			MapC[lpObj->MapNumber].GetMapPos(lpObj->MapNumber, lpObj->X, lpObj->Y );
		}
		else {
			lpObj->MapNumber = 0;
			MapC[lpObj->MapNumber].GetLevelPos(lpObj->Level, lpObj->X, lpObj->Y );
		}
	}
	
	// 0.96.40: whoever logged out in Blood Castle (maps 11 to 16) returns in Devias
	if( lpObj->MapNumber >= 11 && lpObj->MapNumber < 17 )
	{
		lpObj->MapNumber = 2;
		MapC[lpObj->MapNumber].GetMapPos(lpObj->MapNumber, lpObj->X, lpObj->Y );
	}
	lpObj->m_cBloodCastleIndex		= -1;
	lpObj->m_cBloodCastleSubIndex	= -1;
	lpObj->m_iBloodCastleEXP		= 0;

	BYTE attr = MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y);
	if( ((attr&0x04) == 0x04 ) ||
		((attr&0x08) == 0x08 ) )
	{
		LogAdd(lMsg.Get(499));
		MapC[lpObj->MapNumber].GetMapPos(lpObj->MapNumber, lpObj->X, lpObj->Y);
	}

	int  result; 	
	short x, y;
	BYTE  mapNumber=0;
	BYTE  dir;
	short level;
	int  gt;
	int  userlevel = gObj[aIndex].Level;

	x = lpObj->X;
	y = lpObj->Y;
	dir = lpObj->Dir;
	level = lpObj->Level;
	mapNumber = lpObj->MapNumber;
	
	gt = 0;

	if( lpObj->MapNumber == 2 ) // 얼음맵에 있을땐 얼을 맵으로..
	{
		gt = 22;
	}
	else if( lpObj->MapNumber == 3 ) // 요정 마을에 있을땐 요정맵으로
	{
		gt = 27;
	}
	else if( lpObj->MapNumber == 4 ) // //탑1층 안전지대로 이동
	{
		gt = 42;
	}	

	if( gt > 0 )
	{
		result = gGateC.GetGate(gt, x, y, mapNumber, dir, level);
		if( result >= 0 )
		{
			// 0.96.40: the MG enters with 2/3 of the portal level
			if( lpObj->Class == CLASS_MAGUMSA && level > 0 )
			{
				level = (level/3)*2;
			}
			if( (level != 0) && ( lpObj->Level < level) )
			{
				if( lpObj->Class == CLASS_ELF )	{
					lpObj->MapNumber = 3;
					MapC[lpObj->MapNumber].GetMapPos(lpObj->MapNumber, lpObj->X, lpObj->Y );
				}
				else {
					lpObj->MapNumber = 0;
					MapC[lpObj->MapNumber].GetLevelPos(lpObj->Level, lpObj->X, lpObj->Y );
				}
			}			
		}
		else LogAdd("error : %d (%s %d)", result, __FILE__, __LINE__);
	}

	lpMsg->MapX         = (BYTE)lpObj->X;
	lpMsg->MapY         = (BYTE)lpObj->Y;

	lpObj->TX		  = lpMsg->MapX;
	lpObj->TY		  = lpMsg->MapY;
	lpObj->m_OldX	  = lpObj->X;
	lpObj->m_OldY	  = lpObj->Y;
	lpObj->Experience = lpMsg->Exp;
	lpObj->Strength   = lpMsg->Str;
	lpObj->Dexterity  = lpMsg->Dex;
	lpObj->Vitality   = lpMsg->Vit;
	lpObj->Energy     = lpMsg->Energy;
	// FIX HP 32 bits (2026-12-03): the 32-bit fields (the WORDs wrapped above 6553.5 of life/mana)
	lpObj->Life       = (float)lpMsg->Life32;
	lpObj->Life       /= 10;
	lpObj->MaxLife    = (float)lpMsg->MaxLife32;
	lpObj->MaxLife    /= 10;
	lpObj->Mana       = (float)lpMsg->Mana32;
	lpObj->Mana       /= 10;
	lpObj->MaxMana    = (float)lpMsg->MaxMana32;
	lpObj->MaxMana    /= 10;
	lpObj->Money	  = lpMsg->Money;

	// 0.96.40: nobody enters with less than 1 mana or life
	if( lpObj->Mana < 1.0f )
	{
		lpObj->Mana = 1.0f;
	}
	if( lpObj->Life < 1.0f )
	{
		lpObj->Life = 1.0f;
	}

	int total_point = lpObj->Strength+lpObj->Dexterity+lpObj->Vitality+lpObj->Energy+lpObj->LevelUpPoint;
	int ori_point;
	// 0.96.40: 7 points per level for the MG
	if( lpObj->Class == CLASS_MAGUMSA )
		ori_point = DCInfo.GetDefPoint(lpObj->Class)+((lpObj->Level-1)*7);
	else
		ori_point = DCInfo.GetDefPoint(lpObj->Class)+((lpObj->Level-1)*5);
		
	if( total_point != ori_point )
	{
		LogAddTD(lMsg.Get(500), lpObj->AccountID, lpObj->Name, total_point, ori_point);
	}
	
	// 0.96.40: the order of the terms is the binary's (0x0045CD4A and 0x0045CDFF)
	lpObj->MaxLife    = ((lpObj->Vitality-DCInfo.DefClass[lpObj->Class].Vitality)*DCInfo.DefClass[lpObj->Class].VitalityToLife)+\
		((lpObj->Level-1)*DCInfo.DefClass[lpObj->Class].LevelLife)+\
		DCInfo.DefClass[lpObj->Class].Life;

	if( lpObj->Life > lpObj->MaxLife )
	{
		lpObj->Life = lpObj->MaxLife;
	}

	lpObj->MaxMana    = ((lpObj->Energy-DCInfo.DefClass[lpObj->Class].Energy)*DCInfo.DefClass[lpObj->Class].EnergyToMana)+\
		((lpObj->Level-1)*DCInfo.DefClass[lpObj->Class].LevelMana)+\
		DCInfo.DefClass[lpObj->Class].Mana;

	if( lpObj->Mana > lpObj->MaxMana )
	{
		lpObj->Mana = lpObj->MaxMana;
	}

	lpObj->VitalityToLife = DCInfo.DefClass[lpObj->Class].VitalityToLife;
	lpObj->EnergyToMana   = DCInfo.DefClass[lpObj->Class].EnergyToMana;

	// 0.96.40
	gObjSetBP(aIndex);
	lpObj->BP = lpObj->MaxBP/2;
	gObjCalcMaxLifePower(aIndex);
	
	lpObj->m_PK_Count	  = lpMsg->PkCount;
	lpObj->m_PK_Level	  = lpMsg->PkLevel;
	lpObj->m_PK_Time	  = lpMsg->PkTime;

//#if (LOCALCONNECT==1)
//	lpObj->m_PK_Count	  = 0;
//	lpObj->m_PK_Level	  = 3;
//	lpObj->m_PK_Time	  = 0;
//#else
	lpObj->m_PK_Count	  = lpMsg->PkCount;
	lpObj->m_PK_Level	  = lpMsg->PkLevel;
	lpObj->m_PK_Time	  = lpMsg->PkTime;
//#endif

	// 0.96.40: with the hero system on, whoever is not PK enters as hero
	if( gApplyHeroSystem )
	{
		if( lpObj->m_PK_Level <= 3 )
		{
			lpObj->m_PK_Level = 2;
		}
	}
	
	lpObj->MaxRegenTime = 4000;
	lpObj->m_MoveSpeed	= 1000;

	// 0.96.40: quest state
	memcpy(lpObj->m_Quest, lpMsg->dbQuest, MAX_DBQUEST);
	if( lpObj->m_Quest[0] == 0 )
	{
		memset(lpObj->m_Quest, 0xFF, MAX_DBQUEST);
	}
	
	gObjSetInventory1Pointer(lpObj);

	// GUILD
	lpObj->GuildNumber  = 0;
	lpObj->lpGuild		= NULL;
		
	// 스킬을 추가한다.( 마법사는 마법이겠지? )
	if( lpObj->Class == CLASS_WIZARD ||
		lpObj->Class == CLASS_ELF	 ||
		lpObj->Class == CLASS_KNIGHT ||
		lpObj->Class == CLASS_MAGUMSA )
	{
		int EnergyBall=1;

		gObjMagicAddEnergyCheckOnOff(FALSE);	// 0.96.40

		for( n=0; n<MAX_MAGIC; n++)
		{
			itype = lpMsg->dbMagicList[n*3];
			if( itype != 0xFF )
			{
				if( itype == 17 )
				{
					EnergyBall = 0;
				}
				if( (itype != 18) && (itype != 19) && (itype != 20) && 
					(itype != 21) && (itype != 22) && (itype != 23) && (itype != 24) &&
					(itype != 25) && (itype != 49))	// 0.96.40: also 23 and 49
					gObjMagicAdd(lpObj, itype, (lpMsg->dbMagicList[(n*3)+1]&0x0F));
			}
		}
		// 마법사인데도 법서가 없다면.. 법서를 추가한다.
		if( lpObj->Class == CLASS_WIZARD )
		{
			if( EnergyBall == 1 )
			{
				gObjMagicAdd(lpObj, 17, 0);
				EnergyBall = 0;
			}
		}
		gObjMagicAddEnergyCheckOnOff(TRUE);
	}
	
	if( lpMsg->DbVersion == 0x00 ) DbItemSetInByte( lpObj, lpMsg, MAX_ITEMDBBYTE_V00);
	else DbItemSetInByte( lpObj, lpMsg, MAX_ITEMDBBYTE);
	/*
	// 아이템을 세팅한다.
	for( n=0; n<MAX_INVENTORY; n++)
	{
		itype = lpMsg->dbInventory[n*MAX_ITEMDBBYTE];

		lpObj->pInventory[n].Clear();
		
		if( itype != 0xFF )
		{
			CItem item;

			item.m_Level = ((lpMsg->dbInventory[(n*MAX_ITEMDBBYTE)+1]>>3)&0xF);
			if( item.m_Level > 9 )
			{
				item.m_Level = 9;
			}
			BYTE OptionData;

			OptionData = lpMsg->dbInventory[(n*MAX_ITEMDBBYTE)+1];
			item.m_Option1 = (OptionData>>7)&0x01;
			item.m_Option2 = (OptionData>>2)&0x01;
			item.m_Option3 = OptionData&0x3;
			
			item.Convert(itype, item.m_Option1, item.m_Option2, item.m_Option3, 0, 0);	// type in the old database format (T28)
			item.m_Option1 = (OptionData>>7)&0x01;
			item.m_Option2 = (OptionData>>2)&0x1;
			item.m_Option3 = OptionData&0x3;

			item.m_Durability = lpMsg->dbInventory[(n*MAX_ITEMDBBYTE)+2];
			
			if( itype >= (12<<4) && itype <= (12<<4)+2 ) 
			{
				item.m_Durability = 255;
			}

			if( itype >= ITEM_POTION && 
				itype <= ITEM_POTION+8) 
			{
				if( item.m_Durability == 0 ) item.m_Durability = 1;
			}

			lpObj->pInventory[n].m_Option1 = item.m_Option1;
			lpObj->pInventory[n].m_Option2 = item.m_Option2;
			lpObj->pInventory[n].m_Option3 = item.m_Option3;
			WORD hiWord, loWord;

			hiWord = MAKEWORD(lpMsg->dbInventory[(n*MAX_ITEMDBBYTE)+4], lpMsg->dbInventory[(n*MAX_ITEMDBBYTE)+3]);
			loWord = MAKEWORD(lpMsg->dbInventory[(n*MAX_ITEMDBBYTE)+6], lpMsg->dbInventory[(n*MAX_ITEMDBBYTE)+5]);			
			item.m_Number		= MAKELONG(loWord, hiWord);
			gObjInventoryInsertItemPos(lpObj->m_Index, item, n, 0);
		}
	}
	*/
	//------------------------------------------------------------------------
	lpObj->Live			= 1;
	lpObj->Type			= OBJTYPE_CHARACTER;
	lpObj->TargetNumber = -1;	// 대상 번호는 처음에 존재하지 않는다.
	lpObj->Connected	= CSS_GAMEPLAYING;
	
	gObjMakePreviewCharSet(aIndex);
	CreateFrustrum(lpObj->X, lpObj->Y, aIndex);
	MapC[lpObj->MapNumber].SetStandAttr(lpObj->X, lpObj->Y);
	lpObj->m_OldX = lpObj->X;
	lpObj->m_OldY = lpObj->Y;
	lpMsg->NextExp		= lpObj->NextExp;	// 다음 EXP 값을 넣는다.
	
	if( lpObj->Life == 0 )
	{
		lpObj->Live		= 1;
		lpObj->m_State  = OBJST_DYING;	// 죽어가고 있다고 알린다.
		lpObj->DieRegen	= 1;
		lpObj->RegenTime= GetTickCount();
	}
	else 
	{
		lpObj->m_State		= OBJST_CREATE;
	}
	
	// 0.96.40: bit 8 of CtlCode makes the character log in as administrator
	if( (lpMsg->CtlCode&0x08) == 0x08 )
	{
		lpObj->Authority = AUTHORITY_ADMIN;
		LogAddC(LOGC_RED,lMsg.Get(501), lpObj->AccountID, lpObj->Name);
		cManager.ManagerAdd(lpObj->Name, lpObj->m_Index);
	}
	// SECURITY FIX (2026-12-02): the original also made administrator any character whose name was or contained
	// "Webzen" / "webzen". The only name filter is the client's FilterName.bmd, so any player could create such a
	// character and get every GM command. Administrators now come only from the CtlCode bit stored in the
	// database (ZoneEditor: Characters > GM). Original branches:
	//   else if( strcmp(lpObj->Name, "Webzen") == 0 ) / strstr(Name, "webzen") / strstr(Name, "Webzen") -> AUTHORITY_ADMIN
	else lpObj->Authority = AUTHORITY_USER;
	
	// 0.96.40: the penalty starts at 0 and carries the account item block (8)
	lpObj->Penalty = 0;
	if( lpObj->m_cAccountItemBlock )
	{
		lpObj->Penalty |= 0x08;
	}
	if( (lpMsg->CtlCode&0x02) == 0x02 ) 
	{
		lpObj->Penalty |= PENALTY_ITEMDONTTOUCH;
		LogAddL("Penalty : Item Don't touch  %s %s", lpObj->AccountID, lpObj->Name);
	}	

	gObjAuthorityCodeSet(lpObj);

	LogAddTD(lMsg.Get(502), lpObj->m_Index, lpObj->AccountID, lpObj->Name);

	BYTE weather = MapC[lpObj->MapNumber].GetWeather();
	if( (weather>>4) > 0 ) CGWeatherSend(aIndex, weather);

	// 드래곤 이벤트가 진행중이면..
	if( DragonEvent->GetState() > 0 )
	{
		if( DragonEvent->GetMapNumber() == lpObj->MapNumber )
		{
			GCMapEventStateSend(lpObj->MapNumber, 1, 1);
		}
	}	
	gEledoradoEvent.CheckGoldDercon(lpObj->MapNumber);	// 0.96.40 (0x0045D582)
	GCCheckMainExeKeySend(aIndex);

	// 0.96.40: counts the in-game character by billing type
	if( m_ObjBill[aIndex].GetCertify() >= 0 && m_ObjBill[aIndex].GetCertify() < MAX_LOGIN_COUNT )
	{
		gLCount[m_ObjBill[aIndex].GetCertify()].Add();
	}
	return TRUE;
}

// 유저가 아이템을 건들수 있는지..
BOOL gObjCanItemTouch(LPOBJECTSTRUCT lpObj)
{
	if( (lpObj->Penalty&PENALTY_ITEMDONTTOUCH) == PENALTY_ITEMDONTTOUCH )
	{
		return FALSE;
	}
	return TRUE;
}

// 0.96.40 (0x0045DAD0): in the binary the function has the second argument, the use type. With
// penalty 8 only types 6 and 8 pass. The item callers still use the one-argument version.
extern BOOL gEventChipItemLocked(int aIndex);

BOOL gObjCanItemTouch(LPOBJECTSTRUCT lpObj, int type)
{
	if( (lpObj->Penalty&PENALTY_ITEMDONTTOUCH) == PENALTY_ITEMDONTTOUCH )
	{
		return FALSE;
	}
	// SECURITY FIX N8 (2026-12-03): a Rena/Stone is being registered on the Event Server (ProtocolEventChip.cpp)
	if( gEventChipItemLocked(lpObj->m_Index) )
	{
		return FALSE;
	}
	if( (lpObj->Penalty&8) == 8 )
	{
		if( type == 6 || type == 8 ) return TRUE;
		return FALSE;
	}
	return TRUE;
}

void gObjMagicTextSave(LPOBJECTSTRUCT lpObj)
{	
	int total=0;

	for(int n=0; n<MAX_MAGIC; n++)
	{
		if( lpObj->Magic[n].IsMagic() == TRUE )
		{
			// 0.96.40 (0x0045DB40): with date and time
			LogAddTD(lMsg.Get(503), lpObj->AccountID, lpObj->Name, n, lpObj->Magic[n].m_Skill);
			total++;
		}
	}
	//LogAddTD(lMsg.Get(503), lpObj->AccountID, lpObj->Name, total);
}

void gObjItemTextSave(LPOBJECTSTRUCT lpObj)
{	
	for(int n=0; n<MAX_INVENTORY; n++)
	{
		if( lpObj->pInventory[n].IsItem() == TRUE )
		{
			if( lpObj->pInventory[n].m_serial )
			{
				// 0.96.40 (0x0045DCD0): text 504 also carries the excellent option bytes
				BYTE NewOption[8];
				ItemIsBufExOption(NewOption, &lpObj->pInventory[n]);
				LogAddTD(lMsg.Get(504), lpObj->AccountID, lpObj->Name, n, lpObj->pInventory[n].GetName(), lpObj->pInventory[n].m_Level, lpObj->pInventory[n].m_Option1, lpObj->pInventory[n].m_Option2, lpObj->pInventory[n].m_Option3, lpObj->pInventory[n].m_Number, (BYTE)lpObj->pInventory[n].m_Durability,
					NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6]);
			}
		}
	}
	LogAddTD(lMsg.Get(505), lpObj->AccountID, lpObj->Name, lpObj->Money);
}

void gObjWarehouseTextSave(LPOBJECTSTRUCT lpObj)
{	
	for(int n=0; n<MAX_WAREHOUSEITEMS; n++)
	{
		if( lpObj->pWarehouse[n].IsItem() == TRUE )
		{
			if( lpObj->pWarehouse[n].m_serial )
			{
				// 0.96.40 (0x0045DF40): text 506 also carries the excellent option bytes
				BYTE NewOption[8];
				ItemIsBufExOption(NewOption, &lpObj->pWarehouse[n]);
				LogAddTD(lMsg.Get(506), lpObj->AccountID, lpObj->Name, n, lpObj->pWarehouse[n].GetName(), lpObj->pWarehouse[n].m_Level, lpObj->pWarehouse[n].m_Option1, lpObj->pWarehouse[n].m_Option2, lpObj->pWarehouse[n].m_Option3, lpObj->pWarehouse[n].m_Number, (BYTE)lpObj->pWarehouse[n].m_Durability,
					NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6]);
			}
		}
	}
	LogAddTD(lMsg.Get(507), lpObj->AccountID, lpObj->Name, lpObj->WarehouseMoney);
}

void gObjAuthorityCodeSet(LPOBJECTSTRUCT lpObj)
{
	if( (lpObj->Authority&AUTHORITY_USER) == AUTHORITY_USER )
	{		
	}
	else if( (lpObj->Authority&AUTHORITY_ADMIN) == AUTHORITY_ADMIN)
	{
		lpObj->AuthorityCode = AUTHORITY_CODE_FULLCONTROL;
	}
	else if( (lpObj->Authority&AUTHORITY_SERVERADMIN) == AUTHORITY_SERVERADMIN)
	{
	}
	else if( (lpObj->Authority&AUTHORITY_GM) == AUTHORITY_GM)
	{
		lpObj->AuthorityCode |= AUTHORITY_CODE_NOTICE;
		lpObj->AuthorityCode |= AUTHORITY_CODE_ACCOUNTBLOCK;
		lpObj->AuthorityCode |= AUTHORITY_CODE_DISCONNECT;
		lpObj->AuthorityCode |= AUTHORITY_CODE_SETPOSITION;
		lpObj->AuthorityCode |= AUTHORITY_CODE_COPYCHAR;
		lpObj->AuthorityCode |= AUTHORITY_CODE_CHATBAN;
	}
	else if( (lpObj->Authority&AUTHORITY_SUBGM) == AUTHORITY_SUBGM)
	{
	}
}

BOOL gObjSetPosMonster(int aIndex, int PosTableNum)//, int x, int y, int dir)
{
	LPOBJECTSTRUCT	lpObj;

	if( !CHECK_LIMIT(aIndex, MAX_OBJECT)  )
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return FALSE;
	}	

	if( !CHECK_LIMIT(PosTableNum, MAX_MONSTER)  )
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return FALSE;
	}	

	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];	

	lpObj->m_PosNum     = PosTableNum;
	lpObj->X			= gMSetBase.m_Mp[PosTableNum].m_X;
	lpObj->Y			= gMSetBase.m_Mp[PosTableNum].m_Y;
	lpObj->MapNumber	= gMSetBase.m_Mp[PosTableNum].m_MapNumber;

	// 0.96.40 (0x0045E2E0): the binary already writes these fields before rolling the position, so they
	// keep the file's X/Y when the roll fails.
	lpObj->TX			= lpObj->X;
	lpObj->TY			= lpObj->Y;
	lpObj->m_OldX		= lpObj->X;
	lpObj->m_OldY		= lpObj->Y;
	lpObj->Dir			= gMSetBase.m_Mp[PosTableNum].m_Dir;
	lpObj->StartX       = (BYTE)lpObj->X;
	lpObj->StartY       = (BYTE)lpObj->Y;

	// 0.96.40: 78 to 83 (the event's golden ones) also get no roll.
	if( lpObj->Class == 44 ||
		lpObj->Class == 53 ||
		lpObj->Class == 54 ||
		lpObj->Class == 55 ||
		lpObj->Class == 56 ||
		(lpObj->Class >= 78 && lpObj->Class <= 83) )
	{
	}
	else
	{
		if( gMSetBase.GetPosition(PosTableNum, lpObj->MapNumber, lpObj->X, lpObj->Y) == FALSE )
		{
			LogAdd(lMsg.Get(508), __FILE__, __LINE__);
			LogAdd("error-L2 : %d class : %d", PosTableNum, lpObj->Class);
			return FALSE;
		}
	}
	lpObj->TX			= lpObj->X;
	lpObj->TY			= lpObj->Y;
	lpObj->m_OldX		= lpObj->X;
	lpObj->m_OldY		= lpObj->Y;
	lpObj->Dir			= gMSetBase.m_Mp[PosTableNum].m_Dir;
	lpObj->StartX       = (BYTE)lpObj->X;
	lpObj->StartY       = (BYTE)lpObj->Y;

	return TRUE;
}

//----------------------------------------------------------------------------
// 몬스터 정보를 세팅한다.
//----------------------------------------------------------------------------
BOOL gObjSetMonster(int aIndex, int MonsterClass)
{
	int Level;

		
	LPOBJECTSTRUCT	lpObj;

	if( !CHECK_LIMIT(aIndex, MAX_OBJECT)  )
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return FALSE;
	}	

	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];	
	//else if( lpMsg->Index == 0 ) strcpy(gObj[aIndex].Name, "Monster");

	lpObj->ConnectCheckTime	= GetTickCount();

	
	lpObj->ShopNumber	= -1;
	lpObj->TargetNumber = -1;
	lpObj->m_RecallMon  = -1;
	//251, 255, 254, 249, 249, 249, 249
	switch(MonsterClass)
	{
	case 200 : gBSGround[0]->m_BallIndex = aIndex; break;
	case 236 : lpObj->ShopNumber = 13; break;	// 0.96.40
	case 238 : lpObj->ShopNumber = 12; break;	// 카오스 박스
	case 240 : lpObj->ShopNumber = 11; break;	// 창고지기
	case 242 : lpObj->ShopNumber = 10; break;	// 
	case 243 : lpObj->ShopNumber = 9; break;	// 
	case 246 : lpObj->ShopNumber = 8; break;	// 겨울 무기 상인
	case 245 : lpObj->ShopNumber = 7; break;	// 겨울 마법사
	case 244 : lpObj->ShopNumber = 6; break;	// 겨울 술집 상인
	case 239 : 
	case 253 : lpObj->ShopNumber = 5; break;	// 꼬마
	case 248 : lpObj->ShopNumber = 4; break;	// 떠돌이 상인
	case 250 : lpObj->ShopNumber = 3; break;
	case 251 : lpObj->ShopNumber = 0; break;
	case 255 : lpObj->ShopNumber = 1; break;
	case 254 : lpObj->ShopNumber = 2; break;	// 파시
	}
	
	/*if( MonsterClass == 44 )
	{
		LogAddC(LOGC_RED,"몬스터(%d) %d/%d", aIndex, lpObj->X, lpObj->Y);
	}
	else LogAdd("몬스터(%d) %d/%d", aIndex, lpObj->X, lpObj->Y);
	*/
	
	//------------------------------------------------------------------------
	lpObj->Connected	= CSS_GAMEPLAYING;	// 몬스터는 계정이 필요없으나 계정을 마쳤다고 가정한다.
	lpObj->Live			= 0;
	lpObj->m_State		= 0;
	if( (MonsterClass == 44 ||
		MonsterClass == 54 ||
		MonsterClass == 53 ||
		lpObj->Class == 55 ||
		lpObj->Class == 56 ||
		MonsterClass == 76 ||
		(MonsterClass >= 78 && MonsterClass <= 83)) )	// 44: 이벤트드래곤 이라서 처음엔 죽어있다가 시간이되면 살아난다.
	{
		// 0.96.40 (0x0045E6C0): also the Icarus boss shield (76) and the golden ones (78 to 83).
	}
	else
	{
		lpObj->Live		= 1;
		lpObj->m_State	= OBJST_CREATE;
	}

	// 0.96.40: NPC a partir de 232 (era 239).
	if( MonsterClass >= 232 )
	{
		lpObj->Type			= OBJTYPE_NPC;		// NPC
	}
	else
	{
		lpObj->Type			= OBJTYPE_MONSTER;	// 몬스터
	}

	// 0.96.40: the Icarus boss (77) creates its own shield (76) and stores its index.
	if( MonsterClass == 77 )
	{
		int ShieldIndex = gObjAdd();
		if( ShieldIndex < 0 )
		{
			MsgBox("천공보스몹 설정 실패");
			return FALSE;
		}
		if( gObjSetMonster(ShieldIndex, 76) == FALSE )
		{
			MsgBox("천공보스몹 설정 실패");
			return FALSE;
		}
		lpObj->m_SkyBossMonSheildLinkIndex = ShieldIndex;
		LogAddTD("SkyLand Boss Monster Setting!!");
	}
	if( MonsterClass == 76 )
	{
		LogAddTD("SkyLand Boss Shield Setting!!");
	}

	lpObj->Class		= MonsterClass;

	Level = lpObj->Level;

	LPMONSTER_ATTRIBUTE		lpm;

	lpm = gMAttr.GetAttr(lpObj->Class);

	if( lpm == NULL )
	{
		MsgBox(lMsg.Get(509),lpObj->Class, __FILE__,__LINE__);
		return FALSE;
	}
	strncpy(gObj[aIndex].Name, lpm->m_Name, MAX_IDSTRING);
	if( lpm->m_Level == 0 )
	{
		LogAdd(lMsg.Get(510),lpObj->Class, __FILE__,__LINE__);
	}
	lpObj->Level				= lpm->m_Level;
	lpObj->m_AttackSpeed		= lpm->m_AttackSpeed;
	lpObj->m_AttackDamageMin	= lpm->m_DamageMin;
	lpObj->m_AttackDamageMax	= lpm->m_DamageMax;
	lpObj->m_Defense			= lpm->m_Defense;
	lpObj->m_AttackRating		= lpm->m_AttackRating;
	lpObj->m_SuccessfulBlocking	= lpm->m_Successfulblocking;
	lpObj->Life					= (float)lpm->m_Hp;
	lpObj->MaxLife				= (float)lpm->m_Hp;
	lpObj->Mana					= (float)lpm->m_Mp;
	lpObj->MaxMana				= (float)lpm->m_Mp;
	lpObj->m_MoveRange			= lpm->m_MoveRange;
	lpObj->m_AttackSpeed		= lpm->m_AttackSpeed;
	lpObj->m_MoveSpeed			= lpm->m_MoveSpeed;
	lpObj->MaxRegenTime			= lpm->m_RegenTime*1000;
	lpObj->m_AttackRange		= lpm->m_AttackRange;
	lpObj->m_ViewRange			= lpm->m_ViewRange;
	lpObj->m_Attribute		    = lpm->m_Attribute;
	lpObj->m_AttackType			= lpm->m_AttackType;
	lpObj->m_ItemRate			= lpm->m_ItemRate;
	lpObj->m_MoneyRate			= lpm->m_MoneyRate;
	lpObj->Dexterity			= 0;	// 0.96.40
	*lpObj->pInventoryCount		= 0;	// 0.96.40
	memcpy(lpObj->m_Resistance,	lpm->m_Resistance, MAX_RESISTANCE);

	gObjSetInventory1Pointer(lpObj);

	if( lpObj->m_AttackType )
	{
		if( lpObj->m_AttackType >= 100 )
		{
			gObjMonsterMagicAdd(lpObj, (BYTE)(lpObj->m_AttackType-100), 1);
		}
		else gObjMonsterMagicAdd(lpObj, (BYTE)lpObj->m_AttackType, 1);

		// 0.96.40: extra skills per class (17 and 3), only for those with m_AttackType.
		if( lpObj->Class == 66 || lpObj->Class == 73 || lpObj->Class == 77 ||
			lpObj->Class == 89 || lpObj->Class == 95 || lpObj->Class == 112 ||
			lpObj->Class == 118 || lpObj->Class == 124 || lpObj->Class == 130 )
		{
			gObjMonsterMagicAdd(lpObj, 17, 1);
		}
		if( lpObj->Class == 89 || lpObj->Class == 95 || lpObj->Class == 112 ||
			lpObj->Class == 118 || lpObj->Class == 124 || lpObj->Class == 130 )
		{
			gObjMonsterMagicAdd(lpObj, 3, 1);
		}
	}
	/*
	switch( lpObj->Class )
	{
	case 43 :	// 이벤트 버지 드래곤
		gObjMonsterItemLoadScript(lpObj, "..\\data\\43monster.txt");
		break;	
	case 44 :	// 이벤트 환수드래곤
		gObjMonsterItemLoadScript(lpObj, "..\\data\\44monster.txt");
		break;
	default :
		
		gObjMonsterItemLoadScript(lpObj, "..\\data\\43monster.txt");
		break;
	}
	*/
	gObjGiveItemSearch(lpObj, lpm->m_MaxItemLevel);
	gObjGiveItemWarehouseSearch(lpObj, lpm->m_MaxItemLevel);	// 0.96.40 (0x00463A90)
	CreateFrustrum(lpObj->X, lpObj->Y, aIndex);
	MapC[lpObj->MapNumber].SetStandAttr(lpObj->X, lpObj->Y);
	lpObj->m_OldX = lpObj->X;
	lpObj->m_OldY = lpObj->Y;
	lpObj->LastAttackerID = -1;	// 0.96.40

	//------------------------------------------------------------------------
		
	return TRUE;
}

int gCurConnectUser=0;

void gObjDestroy(SOCKET aSocket, int client)
{
	if( client < 0 || client > MAX_OBJECT-1 ) return;
	if( gObj[client].Connected == 0 ) return;
	
	if( gObj[client].m_socket != aSocket ) return;
	
	gObj[client].Connected = 0;	
}

#include "ConMember.h"

//////////////////////////////////////////////////////////////////////////////
// 사용자가 접속했을때 gObj[]의 비어있는 곳에 유저를 추가한다.
// 성공하면 몇번째 추가되었는지를 리턴하고 실패하면 -1을 리턴한다.
// 0.96.40 (0x0045F0F0): accept first finds a free slot and only after binding the socket to IOCP
// occupies the object with gObjAdd.
short gObjAddSearch(SOCKET aSocket,char *ip)
{
	int count, totalcount=0;

	// 서버가 종료 되므로 더이상 접속을 받지 않는다.
	if( gDisconnect == 1 ) return -1;

	if( gObjTotalUser > gServerMaxUser )
	{
		if( acceptIP.IsIp(ip) == FALSE )	// 존재하지 않다면..
		{
			GCJoinSocketResult(0x04, aSocket);
			return -1;
		}
	}

	count = gObjCount;

	while( true )
	{
		if( gObj[count].Connected == 0 )
		{
			return (short)count;
		}
		count++;
		if( count >= MAX_OBJECT ) count = ALLOC_USEROBJECTSTART;
		totalcount++;
		if( totalcount >= MAX_USER )
		{
			break;
		}
	}
	return -1;
}

// 0.96.40 (0x0045F1E0)
short gObjAdd(SOCKET aSocket,char *ip, int aIndex)
{
	if( gObj[aIndex].Connected ) return -1;

	gObjCharZeroSet(aIndex);
	gNSerialCheck[aIndex].init();
	gObj[aIndex].LoginMsgSnd	= 0;
	gObj[aIndex].LoginMsgCount= 0;

	memset(gObj[aIndex].AccountID, 0, MAX_IDSTRING);

	gObj[aIndex].m_Index		= aIndex;
	gObj[aIndex].m_socket		= aSocket;
	gObj[aIndex].AutoSaveTime	= gObj[aIndex].ConnectCheckTime = GetTickCount();
	gObj[aIndex].Connected		= CSS_LOGIN;
	gObj[aIndex].CheckSpeedHack	= 0;
	gObj[aIndex].LoginMsgCount  = 0;
	gObj[aIndex].Magumsa		= 0;
	gObj[aIndex].Type			= OBJTYPE_CHARACTER;
	m_ObjBill[aIndex].Init();
	strcpy(gObj[aIndex].Ip_addr, ip);

	LogAddTD("connect : [%d][%s]", aIndex, ip);

	gObjCount++;

	if( gObjCount >= MAX_OBJECT ) gObjCount = ALLOC_USEROBJECTSTART;
	return (short)aIndex;
}

short gObjMonsterRecall()
{
	int number = gObjAdd();
	if( number < 0 ) return -1;
	//gObjSetMonster( number, );
	return -1;
}

// 게임서버에서 사용하는 NPC, MONSTER 는 이것으로 추가한다.
short gObjAdd()
{
	int count, totalcount=0;	
	
	count = gObjMonCount;

	while( true )
	{
		if( gObj[count].Connected == 0 ) 
		{
			gObjCharZeroSet(count);
			gObj[count].m_Index  = count;
			gObj[count].Connected = CSS_LOGIN;
			gObjMonCount++;
			if( gObjMonCount >= MAX_MONSTER ) gObjMonCount = 0;
			return (short)count;
		}
		count++;
		if( count >= MAX_MONSTER ) count = 0;
		totalcount++;
		if( totalcount >= MAX_MONSTER )
		{
			LogAdd(lMsg.Get(511),__FILE__, __LINE__);
			return -1;
		}
	}
	return -1;
}

// 0.96.40 (0x0045F560): summons live in MAX_MONSTER..ALLOC_USEROBJECTSTART-1.
short gObjAddCallMon()
{
	int count, totalcount=0;	
	
	count = gObjCallMonCount;

	while( true )
	{
		if( gObj[count].Connected == 0 ) 
		{
			gObjCharZeroSet(count);
			gObj[count].m_Index  = count;
			gObj[count].Connected = CSS_LOGIN;
			gObjCallMonCount++;
			if( gObjCallMonCount >= ALLOC_USEROBJECTSTART ) gObjCallMonCount = MAX_MONSTER;
			return (short)count;
		}
		count++;
		if( count >= ALLOC_USEROBJECTSTART ) count = MAX_MONSTER;
		totalcount++;
		if( totalcount >= MAX_CALLMONSTER )
		{
			LogAdd(lMsg.Get(511),__FILE__, __LINE__);
			return -1;
		}
	}
	return -1;
}

// 사용자를 강제 종료시킨다.
void gObjUserKill(int aIndex)
{
	LPOBJECTSTRUCT	lpObj;

	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];
	
	if( lpObj->CloseCount < 1 )
	{
		lpObj->CloseCount = 6;
		lpObj->CloseType  = CL_EXIT;
	}
}

void gObjAllLogOut()
{
	static int OneMsg=0;
	
	if( OneMsg == 0 )
	{
		OneMsg = 1;
		gObjAllDisconnect();
		/*for( n=0; n<MAX_OBJECT; n++)
		{
			if( gObj[n].Connected > 0 && (gObj[n].Type == OBJTYPE_CHARACTER) )
			{
				if( gObj[n].Connected == CSS_GAMEPLAYING )
				{
					gObjTradeSave(&gObj[n], n);
					GJSetCharacterInfo(&gObj[n], n);
					Sleep(300);
				}
				if( gObj[n].Connected > CSS_LOGIN ) GJPUserClose(gObj[n].AccountID);		// 인증서버에 사용자 종료를 알린다.
				Sleep(100);
			}
		}
		*/
		Sleep(1000);
		LogAddC(LOGC_RED, lMsg.Get(512));
		//SendMessage(ghWnd, WM_CLOSE, NULL , NULL);
	}
}

void gObjAllDisconnect()
{
	gDisconnect = 1;
	// 0.96.40 (0x0045F760): only the player range
	for(int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
	{
		if( gObj[n].Connected > 0 && (gObj[n].Type == OBJTYPE_CHARACTER) )
		{
			//wsGServer.Close(gObj[n].m_socket);
			CloseClient(n);
		}
	}

}

void gObjTradeSave(LPOBJECTSTRUCT	lpObj, int index)
{
	// 교환 중 이었다면..
	if( lpObj->m_IfState.use && lpObj->m_IfState.type == I_TRADE )
	{
		int tObjNum = lpObj->TargetNumber;
		if( tObjNum > 0 )
		{
			CGTradeResult(tObjNum, 0x00);
			char szTemp[256];
			wsprintf(szTemp, lMsg.Get(1101), lpObj->Name);
			GCServerMsgStringSend(szTemp, tObjNum, 1);
			gObjTradeCancel(tObjNum);
			LogAdd(lMsg.Get(513), gObj[tObjNum].AccountID, gObj[tObjNum].Name);
		}
		gObjTradeCancel(index);
		LogAdd(lMsg.Get(514), lpObj->AccountID, lpObj->Name);
	}
}

// 요금관련 문의
void gObjBillRequest(LPOBJECTSTRUCT lpObj)
{
	char	szMsg[128];
	
	if( m_ObjBill[lpObj->m_Index].GetPayCode() == BILLTYPE_JUNGYANG )
	{
		if( m_ObjBill[lpObj->m_Index].GetCertify() == CERTIFYTYPE_ACCOUNT )
		{
			wsprintf(szMsg, lMsg.Get(1109), m_ObjBill[lpObj->m_Index].GetEndTime());
		}
		// 0.96.40 (0x0045F960): by IP, only with remaining time (without it the text goes out unformatted)
		else if( m_ObjBill[lpObj->m_Index].GetCertify() == CERTIFYTYPE_IP && m_ObjBill[lpObj->m_Index].GetEndTime() != 0 )
		{
			wsprintf(szMsg, lMsg.Get(1110), m_ObjBill[lpObj->m_Index].GetEndTime());
		}
	}
	else if( m_ObjBill[lpObj->m_Index].GetPayCode() == BILLTYPE_JUNGACK )
	{
		char szTemp[20];
		
		szTemp[4] = '\0';
		strncpy(szTemp, m_ObjBill[lpObj->m_Index].GetEndsDays(), 4);
		int user_year = atoi(szTemp);
	
		strncpy(szTemp, m_ObjBill[lpObj->m_Index].GetEndsDays()+4, 2);
		szTemp[2] = '\0';
		int user_mon = atoi(szTemp);
	
		strncpy(szTemp, m_ObjBill[lpObj->m_Index].GetEndsDays()+6, 2);
		szTemp[2] = '\0';
		int user_day = atoi(szTemp);

		if( m_ObjBill[lpObj->m_Index].GetCertify() == CERTIFYTYPE_ACCOUNT )
		{
			wsprintf(szMsg, lMsg.Get(1111), user_year, user_mon, user_day);
		}
		else if( m_ObjBill[lpObj->m_Index].GetCertify() == CERTIFYTYPE_IP )
		{
			wsprintf(szMsg, lMsg.Get(1112),user_year, user_mon, user_day);
		}
	}
	else if( m_ObjBill[lpObj->m_Index].GetPayCode() == BILLTYPE_TIME )
	{
		char year[5]="", mon[3]="", day[3]="", hour[3]="", second[3]="";
		strncpy(year, m_ObjBill[lpObj->m_Index].GetEndsDays(), 4);
		strncpy(mon, m_ObjBill[lpObj->m_Index].GetEndsDays()+4, 2);
		strncpy(day, m_ObjBill[lpObj->m_Index].GetEndsDays()+6, 2);
		strncpy(hour, m_ObjBill[lpObj->m_Index].GetEndsDays()+8, 2);
		strncpy(second, m_ObjBill[lpObj->m_Index].GetEndsDays()+10, 2);
		wsprintf(szMsg, lMsg.Get(1500), m_ObjBill[lpObj->m_Index].GetEndTime(), year, mon, day, hour, second);
		// 0.96.40: the three new billing types also go to the log
		LogAddTD("[%s][%s] BillType : (Time) RemainPoint : (%d)", lpObj->AccountID, lpObj->Name, m_ObjBill[lpObj->m_Index].GetEndTime());
	}
	else if( m_ObjBill[lpObj->m_Index].GetPayCode() == BILLTYPE_DATE )
	{
		char year[5]="", mon[3]="", day[3]="";
		strncpy(year, m_ObjBill[lpObj->m_Index].GetEndsDays(), 4);
		strncpy(mon, m_ObjBill[lpObj->m_Index].GetEndsDays()+4, 2);
		strncpy(day, m_ObjBill[lpObj->m_Index].GetEndsDays()+6, 2);
		wsprintf(szMsg, lMsg.Get(1501), year, mon, day);
		LogAddTD("[%s][%s] BillType : (Date) RemainDate : (%s-%s-%s)", lpObj->AccountID, lpObj->Name, year, mon, day);
	}
	else if( m_ObjBill[lpObj->m_Index].GetPayCode() == BILLTYPE_NOCHARGE )
	{
		wsprintf(szMsg, lMsg.Get(1502));
		LogAddTD("[%s][%s] BillType : (NoCharge)", lpObj->AccountID, lpObj->Name);
	}
	else wsprintf(szMsg, lMsg.Get(1113));
	
	LogAdd(szMsg);
	GCServerMsgStringSend(szMsg, lpObj->m_Index, 1);
}

//////////////////////////////////////////////////////////////////////////////
// 
short gObjMemFree(int index)
{
	int i=0;
	LPOBJECTSTRUCT	lpObj;

	if( gDisconnect == 1 ) return -1;

	if( index < 0 || index > MAX_OBJECT ) {
		LogAdd("(%s)(%d) = index over error (%d)", __FILE__, __LINE__, index);
		return 0;
	}
	
	lpObj = (LPOBJECTSTRUCT)&gObj[index];
	if( lpObj->Connected < 1 )
		return 0;
	
	gObjTradeSave(lpObj, index);

	// 인증을 받았었다면.
	if( lpObj->Connected >= CSS_LOGINOK )
	{
		// 사용자였다면..
		if( lpObj->Type == OBJTYPE_CHARACTER )	
		{
			// 게임을 진행하던 상태라면.. 캐릭터를 저장한다.
			if( lpObj->Connected == CSS_GAMEPLAYING )
			{
				// 0.96.40 (0x00460248)
				if( CHECK_BLOODCASTLE(lpObj->MapNumber) )
				{
					g_BloodCastle.SearchUserDropQuestItem(lpObj->m_Index);
				}
				GJSetCharacterInfo(lpObj, index);
			}
			GJPUserClose(lpObj->AccountID);		// 인증서버에 사용자 종료를 알린다.
		}
	}	
	gObjViewportClose(lpObj);
	lpObj->Connected = 0;	// 사용 안함
	return 1;
}

// 게임 진행중 이었다면.. 게임에 관련된정보를 모두 종료시킨다.
int gObjGameClose(int aIndex)
{
	if( aIndex < 0 || aIndex > MAX_OBJECT ) {
		LogAdd("(%s)(%d) = index over error (%d)", __FILE__, __LINE__, aIndex);
		return 0;
	}
	LPOBJECTSTRUCT	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];
	
	// 게임 진행 중이 아니면 리턴..
	if( lpObj->Connected != CSS_GAMEPLAYING ) 
	{
		return FALSE;
	}
	if( lpObj->Type != OBJTYPE_CHARACTER ) 
	{
		LogAddTD(lMsg.Get(515), lpObj->AccountID, lpObj->Name );
		return FALSE;
	}

	//if( lpObj->Class == CLASS_ELF )
	{
		if( lpObj->m_RecallMon >= 0 ) gObjMonsterCallKill(lpObj->m_Index);
	}

	gObjMagicTextSave(lpObj);

	// Trade 종료..
	gObjTradeSave(lpObj, aIndex);

	if( (lpObj->Authority&AUTHORITY_ADMIN) == AUTHORITY_ADMIN )
	{
		cManager.ManagerDel(lpObj->Name);
	}

	// 만약 파티를 구성했었다면..
	if( lpObj->PartyNumber >= 0 )
	{
		int pindex = gParty.GetIndex(lpObj->PartyNumber, lpObj->m_Index, lpObj->DBNumber);
		if( pindex >= 0 )
		{
			PMSG_PARTYDELUSER pMsg;
			pMsg.Number = pindex;
			CGPartyDelUser( &pMsg, lpObj->m_Index);
		}		
	}
	// 길드에 가입되어 있다면..
	if( lpObj->GuildNumber > 0 )
	{
		if( lpObj->lpGuild->WarState == 1 )
		{
			gObjGuildWarMasterClose(lpObj);
		}		
		GDCharClose(lpObj->lpGuild->Name, lpObj->Name);
	}
	// 창고 사용중 종료되었다면...  
	if( lpObj->WarehouseSave == TRUE )
	{
		// 2002/09/09 창고 사용중 이었다면 무조건 저장시킨다.
		/*if( lpObj->m_IfState.type == I_WAREHOUSE && 
			lpObj->m_IfState.state == 1 )
		{*/
			GDSetWarehouseList(lpObj->m_Index);
		//}
	}	
	// 0.96.40 (0x004604C4)
	if( CHECK_BLOODCASTLE(lpObj->MapNumber) )
	{
		g_BloodCastle.SearchUserDropQuestItem(lpObj->m_Index);
	}
	// 캐릭터 저장
	GJSetCharacterInfo(lpObj, aIndex);

	// 화면에서 지움
	gObjViewportClose(lpObj);
	LogAddTD(lMsg.Get(516), lpObj->m_Index, lpObj->AccountID, lpObj->Name);
	
	memset(lpObj->Name, 0, MAX_IDSTRING);
	lpObj->Connected = CSS_CHARACTERVIEW;

	// 0.96.40 (0x00460560): removes the character from the login count
	if( m_ObjBill[aIndex].GetCertify() >= 0 && m_ObjBill[aIndex].GetCertify() < MAX_LOGIN_COUNT )
	{
		gLCount[m_ObjBill[aIndex].GetCertify()].Delete();
	}
	return TRUE;
}

//////////////////////////////////////////////////////////////////////////////
// 유저가 접속을 종료하면 리스트에서 삭제한다.
short gObjDel(int index)
{
	int i=0;
	LPOBJECTSTRUCT	lpObj;
	int UserConnectState;

	if( index < 0 || index > MAX_OBJECT ) {
		LogAdd("(%s)(%d) = index over error (%d)", __FILE__, __LINE__, index);
		return 0;
	}
	lpObj = (LPOBJECTSTRUCT)&gObj[index];
	if( lpObj->Connected < 1 )
		return 0;
	
	UserConnectState = lpObj->Connected;
	if( lpObj->Type == OBJTYPE_CHARACTER )
	{		
		gObjGameClose(index);
		if( UserConnectState >= CSS_LOGINOK )
		{
			// 인증서버에 사용자 종료를 알린다.		
			GJPUserClose(lpObj->AccountID);
			LogAddTD("(%d)logout-send : %s [%s]", index, lpObj->AccountID, lpObj->Ip_addr);
			memset(lpObj->AccountID, 0, MAX_IDSTRING);
			memset(lpObj->LastJoominNumber, 0, 14);
		}
		LogAddTD("(%d)logout : %s [%s]", index, lpObj->AccountID, lpObj->Ip_addr);
		IpCache.DelIp(lpObj->Ip_addr);
	}
	lpObj->Connected = 0;
	return 1;
}


//////////////////////////////////////////////////////////////////////////////
// 종료메시지를 보내어 몇초후에 유저의 접속을 종료시킨다.
short gObjSometimeClose(int index)
{
	if( gDisconnect == 1 ) return -1;

	if( index < 0 || index > MAX_OBJECT ) 
	{
		LogAdd("(%s)(%d) = index over error (%d)", __FILE__, __LINE__, index);
		return 0;
	}
//	gObjAddMsgSendDelay(&gObj[index], 5, index, 1000*5);	// 5초 후에 자동 종료하게 한다.
	
	LPOBJECTSTRUCT	lpObj;
	lpObj = (LPOBJECTSTRUCT)&gObj[index];

	gObjTradeSave(lpObj, index);

	if( lpObj->Connected > 1 )
	{
		if( lpObj->Type == OBJTYPE_CHARACTER )	
		{
			if( lpObj->Connected == 3 )
			{
				// 만약 파티를 구성했었다면..
				if( lpObj->PartyNumber >= 0 )
				{
					//gParty.Delete(lpObj->PartyNumber, lpObj->m_Index, lpObj->DBNumber);
					PMSG_PARTYDELUSER pMsg;
					
					int pindex = gParty.GetIndex(lpObj->PartyNumber, lpObj->m_Index, lpObj->DBNumber);
					if( pindex >= 0 )
					{
						pMsg.Number = pindex;
						CGPartyDelUser( &pMsg, lpObj->m_Index);
					}		
				}
			}
		}
	}
	return 1;
}

//----------------------------------------------------------------------------
// 접속해서 게임을 진행중인지?
BOOL gObjIsGamePlaing(LPOBJECTSTRUCT lpObj)
{
	if( lpObj->Connected < CSS_GAMEPLAYING ) return FALSE;
	return TRUE;
}

//----------------------------------------------------------------------------
// 접속해서 게임을 진행중인지?
BOOL gObjIsConnectedGP(int aIndex)
{
	if( aIndex < 0 || aIndex > MAX_OBJECT-1 )	 return FALSE;
	if( gObj[aIndex].Type != OBJTYPE_CHARACTER ) return FALSE;
	if( gObj[aIndex].Connected < CSS_GAMEPLAYING ) return FALSE;
	if( gObj[aIndex].CloseCount > 0 ) return FALSE;
	return TRUE;
}

//----------------------------------------------------------------------------
// 접속해서 게임을 진행중인지?
BOOL gObjIsConnected(LPOBJECTSTRUCT lpObj)
{
	if( lpObj->Type != OBJTYPE_CHARACTER ) return FALSE;
	if( lpObj->Connected < CSS_GAMEPLAYING ) return FALSE;
	if( lpObj->CloseCount > 0 ) return FALSE;
	return TRUE;
}

//----------------------------------------------------------------------------
// 접속해 있는지 검사
BOOL gObjIsConnected(int aIndex)
{
	if( aIndex < 0 || aIndex > MAX_OBJECT-1 ) return FALSE;
	if( gObj[aIndex].Connected < CSS_GAMEPLAYING ) return FALSE;
	return TRUE;
}

//----------------------------------------------------------------------------
// 접속해 있는지 검사 (DB 번호까지 같은지 검사)
BOOL gObjIsConnected(LPOBJECTSTRUCT lpObj, int dbnumber)
{
	if( lpObj->Connected < CSS_GAMEPLAYING ) return FALSE;
	if( lpObj->DBNumber != dbnumber ) return FALSE;
	return TRUE;
}

//----------------------------------------------------------------------------
// 체크하고자 하는 인덱스/계정 아이디가 맞는지
BOOL gObjIsAccontConnect(int aIndex, char *accountid)
{
	if( aIndex < 0 || aIndex > MAX_OBJECT-1 ) return FALSE;
	if( gObj[aIndex].Connected < 1 ) return FALSE;
	if( strlen( gObj[aIndex].AccountID ) < 1 ) return FALSE;
	if( strcmp(accountid, gObj[aIndex].AccountID) != 0 ) return FALSE;
	return TRUE;
}

// 주민등록 번호를 각각의 나라에 맞춰 체크한다.
BOOL gObjJoominCheck(int aIndex, char *szInJN)
{
	LPOBJECTSTRUCT lpObj;

	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	// 0.96.40 (0x00460B50): languages 1 and 5 compare 7 characters from the start, then fall into 2
	// (8 characters from +5), which falls into 4; the others, 7 characters from +6.
	switch( gLanguage )
	{
	case 1 :
	case 5 :
		if( strncmp( szInJN, lpObj->LastJoominNumber, 7) == 0 )
		{
			return TRUE;
		}
	case 2 :
		if( strncmp( szInJN, lpObj->LastJoominNumber+5, 8) == 0 )
		{
			return TRUE;
		}
	case 4 :		// 대만
		if( strlen( szInJN ) < 2 )
		{
			return FALSE;
		}
		// 첫자가 영문자인가?
		if( (szInJN[0] >= 'A' && szInJN[0] <= 'Z') || 
			(szInJN[0] >= 'a' && szInJN[0] <= 'z') )
		{
			// 대문자 일때는 소문자로 
			if( szInJN[0] >= 'A' && szInJN[0] <= 'Z' ) 
			{
				szInJN[0] = 'a'+(szInJN[0]-'A');
			}
			if( lpObj->LastJoominNumber[0] >= 'A' && lpObj->LastJoominNumber[0] <= 'Z' ) 
			{
				lpObj->LastJoominNumber[0] = 'a'+(lpObj->LastJoominNumber[0]-'A');
			}

			// 비교해서 같다면 성공
			if( strncmp(lpObj->LastJoominNumber, szInJN, 10) == 0 )
			{
				return TRUE;
			}
		}
		break;
	default :
		if( strncmp( szInJN, lpObj->LastJoominNumber+6, 7) == 0 )
		{
			return TRUE;
		}
		break;
	}	
	return FALSE;
}


// 0.96.40 (0x00460D30): compares 9 characters starting from the second of the stored number. In the binary
// nobody calls it. S5.4 name.
BOOL gObjTaiwanJoominCheck(int aIndex, char *szInJN)
{
	LPOBJECTSTRUCT lpObj;

	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	if( strlen( szInJN ) < 2 )
	{
		return FALSE;
	}
	if( strncmp(lpObj->LastJoominNumber+1, szInJN, 9) == 0 )
	{
		return TRUE;
	}
	return FALSE;
}

// 캐릭터가 서있는 곳을 체크해서 못가는 곳이라면 끊거나..이동시킨다.
BOOL gObjCheckXYMapTile(LPOBJECTSTRUCT lpObj)
{	
	if( lpObj->Type != OBJTYPE_CHARACTER ) return FALSE;

	// 0.96.40 (0x00460DA0): the administrator is left out, and whoever is in the wrong place goes directly
	// through gObjMoveGate (the source went through CGTeleportRecv)
	if( (lpObj->Authority&AUTHORITY_ADMIN) == AUTHORITY_ADMIN ) return FALSE;

#if( SPEEDHACK_CHECK == 0 )
		return FALSE;
#endif


#if (TESTSERVER == 1 )
	return FALSE;
#endif

	int x, y, mapnumber;
	
	x			= lpObj->X;
	y			= lpObj->Y;
	mapnumber	= lpObj->MapNumber;
	
	if( mapnumber > MAX_MAP-1 ) mapnumber = 0;

	int mapminlevel=MapMinUserLevel[mapnumber];

	if( lpObj->Class == CLASS_MAGUMSA )	// 마검사일때는 2/3 레벨로..
	{
		if( mapminlevel > 0 )
		{
			if( MapMinUserLevel[mapnumber] > 0 )
			{
				mapminlevel = MapMinUserLevel[mapnumber]-((MapMinUserLevel[mapnumber]/3)*2);
			}
		}
	}
	
	// 요정이 레벨 6이하인데 요정맵에 없다면..
	if( lpObj->Class == CLASS_ELF && lpObj->Level < 10 )	
	{
		if( lpObj->MapNumber != 3 )
		{
			LogAddTD(lMsg.Get(517), lpObj->Name, lpObj->MapNumber, lpObj->X, lpObj->Y);
			gObjMoveGate(lpObj->m_Index, 27);
		}
	}
	else if( mapminlevel > lpObj->Level ) // 그 외엔 모두 체크해서 못가게.. 막는다.
	{			
		// 요정이 레벨 6보다 작으면 요정맵에 있을수 있다.
		// 그렇지 않고 요정이 아니고 레벨 6보다 크다면.. 체크해서 이동시킨다.
			LogAddTD(lMsg.Get(517), lpObj->Name, lpObj->MapNumber, lpObj->X, lpObj->Y);
			gObjMoveGate(lpObj->m_Index, 17);
	}
		
	BYTE attr =  MapC[mapnumber].GetAttr(x, y);

	if( (attr&0x04) == 0x04 || ((attr&0x08) == 0x08)  )	// 못가는 곳에 가면 끊어버린다.
	{
		BYTE attr1 = MapC[mapnumber].GetAttr(x+2, y);
		BYTE attr2 = MapC[mapnumber].GetAttr(  x, y+2);
		BYTE attr3 = MapC[mapnumber].GetAttr(x-2, y);
		BYTE attr4 = MapC[mapnumber].GetAttr(  x, y-2);
		
		if( (attr1>0x01) && (attr2>0x01) &&
			(attr3>0x01) && (attr4>0x01) )
		{
			LogAddTD(lMsg.Get(517), lpObj->Name, lpObj->MapNumber, lpObj->X, lpObj->Y);
			gObjMoveGate(lpObj->m_Index, 17);
			return TRUE;
		}
	}
	return FALSE;
}

//----------------------------------------------------------------------------
// 계정사용을 허락한다.
//----------------------------------------------------------------------------
BOOL gObjSetAccountLogin(int aIndex, char* szId, int aUserNumber, int aDBNumber, char *JoominNumber)
{
	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) ) 
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return FALSE;
	}
	if( gObj[aIndex].Connected != CSS_LOGIN )
	{
		LogAddTD(lMsg.Get(518), aIndex, szId, aDBNumber, __FILE__, __LINE__);
		return FALSE;
	}
	// 인증을 요청한 사용자가 맞는지 재 확인 한다.
	if( strcmp(gObj[aIndex].AccountID, szId) != 0 )
	{
		LogAdd(lMsg.Get(519), szId);
		return FALSE;
	}

	gObj[aIndex].UserNumber = aUserNumber;
	gObj[aIndex].DBNumber   = aDBNumber;
	gObj[aIndex].Connected  = CSS_LOGINOK;
	strcpy(gObj[aIndex].LastJoominNumber, JoominNumber);


	return TRUE;
}

int gObjGetUserNumber(int aIndex)
{
	int usernumber;

	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) )
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return 0;
	}
	usernumber = gObj[aIndex].UserNumber;
	
	return usernumber;
}

//----------------------------------------------------------------------------
// 유저 번호와 DB번호를 넘겨준다.
//----------------------------------------------------------------------------
int gObjGetNumber(int aIndex, int & UN, int & DBN)
{
	if( aIndex < 0 || aIndex > MAX_OBJECT-1 )
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return FALSE;
	}
	UN = gObj[aIndex].UserNumber;
	DBN= gObj[aIndex].DBNumber;
	
	return 1;
}

// 아이디를 리턴한다.
char *gObjGetAccountId(int aIndex)
{
	if( aIndex < 0 || aIndex > MAX_OBJECT-1 )
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return NULL;
	}
	if( gObj[aIndex].Connected == CSS_LOGINOK ) // 인증을 받은 상태일떄만 아이디를 리턴한다.
	{
		return gObj[aIndex].AccountID;
	}
	return NULL;
}


//----------------------------------------------------------------------------
// 유저 아이디로 인덱스를 찾는다.
//----------------------------------------------------------------------------
int gObjGetIndex(char *szId)
{
	// 0.96.40 (0x004614E0): only the player range, without looking at the type
	for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
	{
		if( gObj[n].Connected >= CSS_GAMEPLAYING )
		{
			if( gObj[n].Name[0] == szId[0] )
			{
				if( strcmp(gObj[n].Name, szId) == 0 )
				{
					return n;
				}
			}
		}
	}
	return -1;
}

// 0.96.40 (0x0047CAF0): sends the GM how many players of each class there are between iMinLevel and
// iMaxLevel, and the total of players in game (command 214)
void gObjSendUserStatistic(int aIndex, int iMinLevel, int iMaxLevel)
{
	if( gDisconnect == 1 ) return;

	if( iMaxLevel < iMinLevel ) iMaxLevel = 350;

	int iClassCount[4] = { 0, 0, 0, 0 };
	int iTotalCount = 0;

	for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
	{
		LPOBJECTSTRUCT lpObj = &gObj[n];

		if( lpObj->Connected > CSS_LOGINOK )
		{
			if( lpObj->Level >= iMinLevel && lpObj->Level <= iMaxLevel )
			{
				iClassCount[lpObj->Class]++;
			}
			iTotalCount++;
		}
	}

	char szMsg[256];
	wsprintf(szMsg, "[%d]-[%d] Total %d %s %d %s %d %s %d %s %d", iMinLevel, iMaxLevel, iTotalCount,
		lMsg.Get(1900), iClassCount[0], lMsg.Get(1901), iClassCount[1],
		lMsg.Get(1902), iClassCount[2], lMsg.Get(1903), iClassCount[3]);
	GCServerMsgStringSend(szMsg, gObj[aIndex].m_Index, 1);
}

// 0.96.40 (0x0047CCC0): looks up the in-game player by name (commands 215 and 216)
LPOBJECTSTRUCT gObjFind(char* szName)
{
	if( gDisconnect == 1 ) return NULL;

	for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
	{
		LPOBJECTSTRUCT lpObj = &gObj[n];

		if( lpObj->Connected > CSS_LOGINOK )
		{
			if( lpObj->Name[0] == szName[0] )
			{
				if( strcmp(lpObj->Name, szName) == 0 )
				{
					return lpObj;
				}
			}
		}
	}
	return NULL;
}

// 해당 인덱스의 사용자가 맞는지, 접속 중인지 체크한다.
BOOL gObjUserIdConnectCheck(char *szId, int index)
{
	if( index < 0 || index > MAX_OBJECT ) {
		LogAdd("error : index error !! %s %d", __FILE__, __LINE__);
		return FALSE;
	}

	if( gObj[index].Connected < CSS_GAMEPLAYING ) return FALSE;
	if( gObj[index].Name[0] != szId[0] )		return FALSE;
	if( strcmp(gObj[index].Name, szId) == 0 )	return TRUE;
	
	return FALSE;
}

// 상대좌표를 가지고 패킷으로 보낼 방향과 위치를 얻는다.
BYTE GetPathPacketDirPos(int px, int py)
{
	BYTE pos=0;

	if( px <= -1 && py <= -1 ) { pos = 0;}
	else if( px <= -1 && py ==  0 ) { pos = 7; }
	else if( px <= -1 && py >=  1 ) { pos = 6; }
	else if( px ==  0 && py <= -1 ) { pos = 1; }
	else if( px ==  0 && py >=  1 ) { pos = 5; }
	else if( px >=  1 && py <= -1 ) { pos = 2; }
	else if( px >=  1 && py ==  0 ) { pos = 3; }
	else if( px >=  1 && py >=  1 ) { pos = 4; }

	return (BYTE)pos;
}


// 거리 계산..
int gObjCalDistance(LPOBJECTSTRUCT lpObj1, LPOBJECTSTRUCT lpObj2)
{
	if( (lpObj1->X == lpObj2->X) && 
		(lpObj1->Y == lpObj2->Y) )
	{
		return 0;
	}
	float tx = (float)(lpObj1->X-lpObj2->X);
	float ty = (float)(lpObj1->Y-lpObj2->Y);
			
	return (int)(sqrt((tx*tx)+(ty*ty)));
}

// 위치를 체크해서 이전보다 너무 많이 이동했을 경우엔 처리하지 않는다.
// 게임핵으로 좌표 수정
BOOL gObjPositionCheck(LPOBJECTSTRUCT lpObj)
{
	int ix = lpObj->m_OldX-lpObj->TX;
	int iy = lpObj->m_OldY-lpObj->TY;
	
	// 0.96.40 (0x00461800): the step is valid up to 14 cells from the last checked point (was 9)
	if( ix < -14 || ix > 14 ) return FALSE;
	if( iy < -14 || iy > 14 ) return FALSE;

	return TRUE;
}

// x, y 가 w, h 안의 범위내에 포함되어 있는가?
// 포함되어 있으면 TRUE
// 없으면 FALSE
BOOL ExtentCheck(int x, int y, int w, int h)
{
	if( x >= 0 && x < w &&
		y >= 0 && y < h )
	{
		return TRUE;
	}
	return FALSE;
}

void gObjSetInventory1Pointer(LPOBJECTSTRUCT lpObj)
{
	lpObj->pInventory		= (CItem*)lpObj->Inventory1;
	lpObj->pInventoryMap	= lpObj->InventoryMap1;
	lpObj->pInventoryCount	= (char*)&lpObj->InventoryCount1;
}

void gObjSetInventory2Pointer(LPOBJECTSTRUCT lpObj)
{
	lpObj->pInventory		= (CItem*)lpObj->Inventory2;
	lpObj->pInventoryMap	= lpObj->InventoryMap2;
	lpObj->pInventoryCount	= (char*)&lpObj->InventoryCount2;
}


// 0.96.40 (0x00461A20): carries the SubCode. With the queue full, the new message takes the place of the first
// one with code 2, 6 or 7.
void gObjAddMsgSend(LPOBJECTSTRUCT lpObj, int aMsgCode, int aIndex, int SubCode)
{
	int n;

	for( n=0; n<MAXMESSAGE; n++)
	{
		if( gSMMsg[lpObj->m_Index][n].MsgCode < 0 )
		{
			gSMMsg[lpObj->m_Index][n].MsgCode = aMsgCode;
			gSMMsg[lpObj->m_Index][n].MsgTime = GetTickCount();
			gSMMsg[lpObj->m_Index][n].SendUser= aIndex;
			gSMMsg[lpObj->m_Index][n].SubCode = SubCode;
			return;
		}
	}
	for( n=0; n<MAXMESSAGE; n++)
	{
		if( gSMMsg[lpObj->m_Index][n].MsgCode == 2 ||
			gSMMsg[lpObj->m_Index][n].MsgCode == 6 ||
			gSMMsg[lpObj->m_Index][n].MsgCode == 7 )
		{
			gSMMsg[lpObj->m_Index][n].MsgCode = aMsgCode;
			gSMMsg[lpObj->m_Index][n].MsgTime = GetTickCount();
			gSMMsg[lpObj->m_Index][n].SendUser= aIndex;
			gSMMsg[lpObj->m_Index][n].SubCode = SubCode;
			return;
		}
	}
}

// 0.96.40 (0x00461C30): carries the SubCode (the damage reflection value in message 10).
// With the queue full, the new message takes the place of the first one with code 2, 6 or 7 and, as in the
// binary, enters without the delay.
void gObjAddMsgSendDelay(LPOBJECTSTRUCT lpObj, int aMsgCode, int aIndex, int delay, int SubCode)
{
	int n;

	for( n=0; n<MAXMESSAGE; n++)
	{
		if( gSMMsg[lpObj->m_Index][n].MsgCode < 0 )
		{
			gSMMsg[lpObj->m_Index][n].MsgCode = aMsgCode;
			gSMMsg[lpObj->m_Index][n].MsgTime = GetTickCount()+delay;
			gSMMsg[lpObj->m_Index][n].SendUser= aIndex;
			gSMMsg[lpObj->m_Index][n].SubCode = SubCode;
			return;
		}
	}
	for( n=0; n<MAXMESSAGE; n++)
	{
		if( gSMMsg[lpObj->m_Index][n].MsgCode == 2 ||
			gSMMsg[lpObj->m_Index][n].MsgCode == 6 ||
			gSMMsg[lpObj->m_Index][n].MsgCode == 7 )
		{
			gSMMsg[lpObj->m_Index][n].MsgCode = aMsgCode;
			gSMMsg[lpObj->m_Index][n].MsgTime = GetTickCount();
			gSMMsg[lpObj->m_Index][n].SendUser= aIndex;
			gSMMsg[lpObj->m_Index][n].SubCode = SubCode;
			return;
		}
	}
}

// 상태를 변경및 처리한다.
void gObjMsgProc(LPOBJECTSTRUCT lpObj)
{
	int aIndex;

	aIndex = lpObj->m_Index;
	for( int n=0; n<MAXMESSAGE; n++)
	{
		if( gSMMsg[aIndex][n].MsgCode >= 0 )
		{
			if( GetTickCount() > gSMMsg[aIndex][n].MsgTime )
			{
				if( lpObj->Type == OBJTYPE_MONSTER || lpObj->Type == OBJTYPE_NPC)
					gObjMonsterStateProc(lpObj, gSMMsg[aIndex][n].MsgCode, gSMMsg[aIndex][n].SendUser);
				else gObjStateProc(lpObj, gSMMsg[aIndex][n].MsgCode, gSMMsg[aIndex][n].SendUser, gSMMsg[aIndex][n].SubCode);
				gSMMsg[aIndex][n].MsgCode = -1;
			}
		}
	}
}

// 0.96.40 (0x00461FD0): receives the message SubCode and handles 10, damage reflection.
void gObjStateProc(LPOBJECTSTRUCT lpObj, int aMsgCode, int aIndex, int SubCode)
{
	if( !CHECK_LIMIT(aIndex, MAX_OBJECT)  )
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return;
	}
	
	switch( aMsgCode )
	{
	case MSG_BEATTACK :		// 공격당했다.
		gObjBackSpring(lpObj, &gObj[aIndex]);
		break;
	case MSG_FILLENERGY :	// 에너지를 채워준다.
		gObjMonsterDieLifePlus(lpObj, &gObj[aIndex]);
		break;
	case MSG_BILLSEND :		// 과금 정보를 
		gObjBillRequest(lpObj);
		break;
	case MSG_GUILDWAREND :	// 길드 전쟁이 끝난 후 5초 후에 리셋 한다.
		if( lpObj->lpGuild != NULL && lpObj->lpGuild->lpTargetGuildNode != NULL )
		{
			gObjGuildWarEnd(lpObj->lpGuild, lpObj->lpGuild->lpTargetGuildNode);
		}
		break;
	case MSG_BSSTART :		// 배틀 사커를 시작한다.
		if( lpObj->lpGuild && lpObj->lpGuild->WarState && lpObj->lpGuild->WarType == 1)
		{
			BattleSoccerGoalStart(0);
		}
		break;
	case MSG_BSSTOP :
		if( lpObj->lpGuild && lpObj->lpGuild->WarState && lpObj->lpGuild->WarType == 1)
		{
			// 0.96.40: without the BattleGroundIndex check
			GCManagerGuildWarEnd(lpObj->lpGuild->Name);
		}
		break;
	case 10 :				// 0.96.40: returns the reflected damage to the attacker (SubCode)
		if( lpObj->DamageReflect )
		{
			gObjAttack(lpObj, &gObj[aIndex], NULL, 0, 0, SubCode);
		}
		break;
	}
}



int skillSuccess=0;

int gObjMonsterExpSingle(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int dmg, int tot_dmg);

// 레벨을 0-3까지의 레벨로 축소시킨다.
// 이것은 뷰포트에 다른 캐릭터의 모습(LEVEL)을 보여줄때 비트수를 줄이기 위해 사용..
// 주의!! : 이것은 스레드 동기화를 내부적으로 처리하지 않는다.
BYTE LevelSmallConvert(int aIndex, int inventoryindex)
{
	int level = gObj[aIndex].pInventory[inventoryindex].m_Level;
	
	if( level >= 11 ) return 7;
	else if( level == 10 ) return 6;
	else if( level == 9 ) return 5;
	else if( level == 8 ) return 4;
	else if( level == 7 ) return 3;
	else if( level >= 5 && level <= 6 ) return 2;
	else if( level >= 3 && level <= 4 ) return 1;
	return 0;
}

BYTE LevelSmallConvert(int level)
{
	if( level >= 11 ) return 7;
	else if( level == 10 ) return 6;
	else if( level == 9 ) return 5;
	else if( level == 8 ) return 4;
	else if( level == 7 ) return 3;
	else if( level >= 5 && level <= 6 ) return 2;
	else if( level >= 3 && level <= 4 ) return 1;
	return 0;
}


// 사용자 공격데미지 값을 계산한다.
void gObjAttackDamageCalc(int aIndex)
{
	
}

// CharSet은 다른 뷰포트의 사용자들에게 나의 모습을 보여주기 위해 최적화된 
// 버퍼이다... 다음 함수는 이 버퍼를 구성하는데 사용된다.
// 주의!!!  스레드 동기화가 사용된 곳에서 사용해야한다.
void gObjMakePreviewCharSet(int aIndex)
{
	BYTE index;

	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) )
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return;
	}
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	lpObj->CharSet[0]  = (lpObj->Class<<5)&0xE0;
	lpObj->CharSet[0] |= (lpObj->ChangeUP<<4)&0x10;
	
	if( lpObj->m_ActionNumber == AT_SIT1 )
		lpObj->CharSet[0] |= 2;
	else if( lpObj->m_ActionNumber == AT_POSE1 )
		lpObj->CharSet[0] |= 3;
	else lpObj->CharSet[0] |= 0;

	if( lpObj->pInventory[0].m_Type < 0 )
		index = 0xFF;
	else index = (BYTE)lpObj->pInventory[0].m_Type;
	lpObj->CharSet[1] = index;
	
	if( lpObj->pInventory[1].m_Type < 0 )
		index = 0xFF;
	else index = (BYTE)lpObj->pInventory[1].m_Type;
	lpObj->CharSet[2] = index;
	


	// 0.96.40 (0x0046FE30): with 32 items per group, each piece takes 4 bits in [3], [4] and [5] and the
	// 5th bit in [9]; 0x1F = no piece.
	short helmet = lpObj->pInventory[2].m_Type%MAX_ITEM_INDEX;
	if( lpObj->pInventory[2].m_Type < 0 ) helmet = 0x1F;
	short armor  = lpObj->pInventory[3].m_Type%MAX_ITEM_INDEX;
	if( lpObj->pInventory[3].m_Type < 0 ) armor = 0x1F;
	short pants  = lpObj->pInventory[4].m_Type%MAX_ITEM_INDEX;
	if( lpObj->pInventory[4].m_Type < 0 ) pants = 0x1F;
	short gloves = lpObj->pInventory[5].m_Type%MAX_ITEM_INDEX;
	if( lpObj->pInventory[5].m_Type < 0 ) gloves = 0x1F;
	short boots  = lpObj->pInventory[6].m_Type%MAX_ITEM_INDEX;
	if( lpObj->pInventory[6].m_Type < 0 ) boots = 0x1F;

	lpObj->CharSet[3] = (BYTE)(((helmet&0x0F)<<4) + (armor&0x0F));
	lpObj->CharSet[4] = (BYTE)(((pants&0x0F)<<4) + (gloves&0x0F));

	index = (BYTE)((boots&0x0F)<<4);

	// 날개와 헬퍼는 2비트씩
	if( lpObj->pInventory[7].m_Type < 0 ) index |= 0x0C;
	else index |=(lpObj->pInventory[7].m_Type&0x03)<<2;

	if( lpObj->pInventory[8].m_Type < 0 ) index |= 0x03;
	else index |=(lpObj->pInventory[8].m_Type&0x03);
	lpObj->CharSet[5] = index;

	int levelindex;

	levelindex  = ((int)LevelSmallConvert(aIndex, 0));
	levelindex |= ((int)LevelSmallConvert(aIndex, 1)<<3);
	levelindex |= ((int)LevelSmallConvert(aIndex, 2)<<6);
	levelindex |= ((int)LevelSmallConvert(aIndex, 3)<<9);
	levelindex |= ((int)LevelSmallConvert(aIndex, 4)<<12);
	levelindex |= ((int)LevelSmallConvert(aIndex, 5)<<15);
	levelindex |= ((int)LevelSmallConvert(aIndex, 6)<<18);

	lpObj->CharSet[6] = (BYTE)((levelindex>>16)&255);
	lpObj->CharSet[7] = (BYTE)((levelindex>> 8)&255);
	lpObj->CharSet[8] = (BYTE)((levelindex    )&255);

	lpObj->CharSet[9] = 0;
	if( helmet > 0x0F ) lpObj->CharSet[9]  = 0x80;
	if( armor  > 0x0F ) lpObj->CharSet[9] |= 0x40;
	if( pants  > 0x0F ) lpObj->CharSet[9] |= 0x20;
	if( gloves > 0x0F ) lpObj->CharSet[9] |= 0x10;
	if( boots  > 0x0F ) lpObj->CharSet[9] |= 0x08;

#if CHARSET_ASA_SPIDERMU
	// Wing in the distribution's main.exe 0.97d format (define.h), as in the character list
	// (DSProtocol.cpp): v = wing index, 8 = no wing; [5] bits 2-3 = v >> 3 and [9] bits 0-2 = v & 7.
	// Applies to the viewport (0x12) and equipment change (0x13).
	{
		int wt = lpObj->pInventory[7].m_Type;
		int v = 8;
		if( wt >= MAKE_ITEMNUM(12,0) && wt <= MAKE_ITEMNUM(12,6) ) v = wt - MAKE_ITEMNUM(12,0);
		lpObj->CharSet[5] = (BYTE)((lpObj->CharSet[5] & 0xF3) | (((v >> 3) & 0x03) << 2));
		lpObj->CharSet[9] = (BYTE)((lpObj->CharSet[9] & 0xF8) | (v & 0x07));
	}
#else
	// 2nd generation wings (12,3 to 12,6): 3 in [5] and the index minus 2 in [9]
	if( lpObj->pInventory[7].m_Type >= MAKE_ITEMNUM(12,3) && lpObj->pInventory[7].m_Type <= MAKE_ITEMNUM(12,6) )
	{
		lpObj->CharSet[5] |= 0x0C;
		lpObj->CharSet[9] |= (BYTE)(lpObj->pInventory[7].m_Type-2)&0x07;
	}
#endif

	// [10]: which pieces are excellent, and the Dinorant
	lpObj->CharSet[10] = 0;
	if( lpObj->pInventory[2].IsExtItem() ) lpObj->CharSet[10]  = 0x80;
	if( lpObj->pInventory[3].IsExtItem() ) lpObj->CharSet[10] |= 0x40;
	if( lpObj->pInventory[4].IsExtItem() ) lpObj->CharSet[10] |= 0x20;
	if( lpObj->pInventory[5].IsExtItem() ) lpObj->CharSet[10] |= 0x10;
	if( lpObj->pInventory[6].IsExtItem() ) lpObj->CharSet[10] |= 0x08;
	if( lpObj->pInventory[0].IsExtItem() ) lpObj->CharSet[10] |= 0x04;
	if( lpObj->pInventory[1].IsExtItem() ) lpObj->CharSet[10] |= 0x02;

	if( (lpObj->pInventory[8].m_Type&0x03) != 0 && lpObj->pInventory[8].m_Type > 0 )
	{
		lpObj->CharSet[10] |= 0x01;
	}

	gObjCalCharacter(aIndex);
}


//----------------------------------------------------------------------------
// 죽어있는 유저를 다시 살려라..
void gObjStateSetCreate(int aIndex)
{	
	LPOBJECTSTRUCT	lpObj=&gObj[aIndex];

	if( lpObj->Connected < 3 )
	{
		return;
	}

	// 죽어가고 있다면..
	if( lpObj->DieRegen == 1 )
	{
		if( GetTickCount()-lpObj->RegenTime > (lpObj->MaxRegenTime+1000) ) // 내가 죽었다가 다시 살아날때면..
		{			
			lpObj->DieRegen = 2;
			lpObj->m_State = OBJST_DIECMD;	// 이제 진짜 죽어라
		}
	}	
	//if( lpObj->m_State == OBJST_CREATE && lpObj->m_StateSub == 1 )
	if( lpObj->Teleport == 1 )
	{
		if( lpObj->DieRegen )
		{
			lpObj->Teleport = 0;
			//LogAddC(LOGC_RED,"순간이동 취소시킨다. %s %d", lpObj->Name, __LINE__);
		}
		else
		{
			if( GetTickCount()-lpObj->TeleportTime > 100 )
			{
				lpObj->Teleport = 2;
				//lpObj->m_State = OBJST_CREATE;
				//LogAddC(LOGC_RED,"순간이동 2 %s %d", lpObj->Name, __LINE__);
			}
		}
	}
	else if( lpObj->Teleport == 2 )
	{
		lpObj->Teleport = 3;
		//LogAddC(LOGC_RED,"순간이동 3 %s %d", lpObj->Name, __LINE__);
		
		if( lpObj->Type == OBJTYPE_CHARACTER )
		{
			lpObj->TX   = lpObj->X;
			lpObj->TY   = lpObj->Y;
			CreateFrustrum(lpObj->X,lpObj->Y, aIndex);
			GCTeleportSend(&gObj[aIndex], 0, lpObj->MapNumber, (BYTE)lpObj->X, (BYTE)lpObj->Y, lpObj->Dir);
			gObjViewportListProtocolCreate(lpObj);
			lpObj->Teleport = 0;			
		}
		else 
		{
			int x, y;

			if( lpObj->m_RecallMon>=0)
			{
				x = lpObj->X;
				y = lpObj->Y;
			}
			else
			{
				x = (lpObj->X-3)+((rand()%6));
				y = (lpObj->Y-3)+((rand()%6));
			}
			lpObj->X = x;
			lpObj->Y = y;
			lpObj->TX   = lpObj->X;
			lpObj->TY   = lpObj->Y;
			//CreateFrustrum(lpObj->X,lpObj->Y, aIndex);
			if( lpObj->m_RecallMon>=0)
			{
				gObjViewportListProtocolCreate(lpObj);
				lpObj->PathStartEnd       = 0;
				//lpObj->m_ActState.Emotion = 1;
			}
		}
	}

	if( lpObj->RegenOk == 2 ) // 맵간의 이동일 경우
	{
		if( lpObj->Type == OBJTYPE_CHARACTER )
		{
			lpObj->m_State = OBJST_CREATE;
			lpObj->RegenOk = 3;
			
			lpObj->X = lpObj->RegenMapX;
			lpObj->Y = lpObj->RegenMapY;
			lpObj->MapNumber = lpObj->RegenMapNumber;

			lpObj->TX   = lpObj->X;
			lpObj->TY   = lpObj->Y;
			CreateFrustrum(lpObj->X,lpObj->Y, aIndex);
			// 드래곤 이벤트가 진행중이면..
			if( DragonEvent->GetState() > 0 )
			{
				if( DragonEvent->GetMapNumber() == lpObj->MapNumber )
				{
					GCMapEventStateSend(lpObj->MapNumber, 1, 1);
				}
			}	

			gEledoradoEvent.CheckGoldDercon(lpObj->MapNumber);	// 0.96.40 (0x00472057)
		}
	}

	//(lpObj->Live     == 0 ) && 
		//(lpObj->m_State  == OBJST_CREATE) && 
		//(lpObj->DieRegen == 1 ) )  // 죽어있었다면... 다시 살려라..
	/*if( lpObj->DieRegen == 3 )
	{		
		PMSG_CHARREGEN	pMsg;
		lpObj->Live		= 1;
		lpObj->Life		= lpObj->MaxLife;
		lpObj->Mana		= lpObj->MaxMana;
		lpObj->m_State	= OBJST_CREATE;
		lpObj->m_PoisonBeattackCount= 0;
		lpObj->m_ColdBeattackCount	= 0;
		lpObj->m_ViewState			= 0;
		lpObj->SelfDefense			= -1;
		lpObj->SelfDefenseTime		= 0;
		lpObj->DieRegen				= 0;
				
		gObjClearViewport(lpObj);

		if( lpObj->Type == OBJTYPE_CHARACTER )
		{
			// 얼음맵 이었으면 얼음맵 마을로..
			if( lpObj->MapNumber == 2 )
			{
				//lpObj->MapNumber = 2;
				MapC[lpObj->MapNumber].GetMapPos(lpObj->MapNumber, lpObj->X, lpObj->Y );
			}
			else
			{
				lpObj->MapNumber = 0;
				MapC[lpObj->MapNumber].GetMapPos(lpObj->MapNumber, lpObj->X, lpObj->Y );
			}

			//LogAdd("MapNumber2 %d", lpObj->MapNumber);

			lpObj->TX   = lpObj->X;
			lpObj->TY   = lpObj->Y;
			CreateFrustrum(lpObj->X,lpObj->Y, aIndex);
			
			pMsg.h.c          = PMHC_BYTE;
			pMsg.h.headcode   = 0xF3;
			pMsg.h.size       = sizeof( pMsg );
			pMsg.subcode      = 0x04;
			pMsg.Dir          = lpObj->Dir;
			pMsg.MapX         = (BYTE)lpObj->X;
			pMsg.MapY         = (BYTE)lpObj->Y;
			pMsg.Life         = (WORD)lpObj->Life;
			pMsg.Life32       = (int)lpObj->Life;
			pMsg.Mana32       = (int)lpObj->Mana;
			pMsg.Mana         = (WORD)lpObj->Mana;
			pMsg.Exp		  = lpObj->Experience;
			pMsg.MapNumber    = lpObj->MapNumber;
			
			wsGServer.DataSend(aIndex, (char*)&pMsg, pMsg.h.size);
			LogAdd("다시 살린다.");
			//LogAdd("다시 살려라. %d (%d/%d)", aIndex, lpObj->X, lpObj->Y);
		}
		else 
		{			
			gObjMonsterRegen(lpObj);
			CreateFrustrum(lpObj->X,lpObj->Y, aIndex);
			//LogAdd("몬스터를 다시 살려라. %d (%d/%d)", aIndex, lpObj->X, lpObj->Y);
		}
	}
	*/
	
}

//----------------------------------------------------------------------------
// 뷰포트 사용자 상태를 플레이 상태로 바꾼다.
// 시간 초과한 사용자를 종료 시키기도 한다.
//----------------------------------------------------------------------------
void gObjSetState()
{
	int n;
	LPOBJECTSTRUCT	lpObj;
		
	for( n=0; n<MAX_OBJECT; n++ )
	{
		lpObj = &gObj[n];

		if( lpObj->Connected > 2 )
		{
			//if( gObj[n].m_State == OBJST_CREATE && (gObj[n].m_StateSub <2 )  ) // 생성되었다면.. Play 상태로 전환
			if( lpObj->m_State == OBJST_CREATE )
			{
				lpObj->m_State = OBJST_PLAYING;
				/*if( lpObj->m_StateSub == 1 )  // 생성이 되고 공간 이동을 사용했다면..
				{
					lpObj->m_StateSub = 0;
					lpObj->m_ViewState = 0;
				}*/
				if (lpObj->RegenOk == 3 )
				{
					lpObj->RegenOk = 0;
				}
			}	
			if( lpObj->Teleport == 3 )
			{
				lpObj->Teleport = 0;
				//LogAddC(LOGC_RED,"순간이동 0 %s %d", lpObj->Name, __LINE__);
				//gObjClearViewport(lpObj);

			}
			/*if( lpObj->m_State == OBJST_CREATE && (lpObj->RegenOk >= 3 )  ) // 생성되었다면.. Play 상태로 전환
			{
				lpObj->m_State     = OBJST_PLAYING;
				lpObj->m_StateSub  = 0;
				lpObj->m_ViewState = 0;
				lpObj->RegenOk     = 0;
			}
			*/

			if( lpObj->DieRegen == 2 )	// 죽었다.. 다시 부활해라..
			{				
				int iregen = 1;

				// 0.96.40 (0x004721F8): a Devil Square monster (map 9) respawns through the event, as
				// another type, and the loop moves to the next object.
				if( lpObj->MapNumber == 9 && lpObj->Type >= OBJTYPE_MONSTER )
				{
					g_DevilSquare.gDevilSquareMonsterRegen(lpObj);
					continue;
				}

				// 0.96.40 (0x00472233): Blood Castle monster (maps 11 to 16). Counts the kill, closes
				// the monster and boss goals, handles the gate (131) and the statue (132 to 134, which
				// drops the quest weapon) and deletes the object with no spawn point (m_PosNum -1).
				if( CHECK_BLOODCASTLE(lpObj->MapNumber) && lpObj->Type >= OBJTYPE_MONSTER )
				{
					int iBridge = lpObj->MapNumber-MAP_INDEX_BLOODCASTLE1;
					BLOODCASTLE_BRIDGE * lpBridge = &g_BloodCastle.m_BridgeData[iBridge];

					if( lpObj->Class == 89 || lpObj->Class == 95 || lpObj->Class == 112 ||
						lpObj->Class == 118 || lpObj->Class == 124 || lpObj->Class == 130 )
					{
						lpBridge->m_iBC_BOSS_MONSTER_KILL_COUNT++;
					}
					else
					{
						lpBridge->m_iBC_MONSTER_KILL_COUNT++;
					}

					if( g_BloodCastle.CheckMonsterKillCount(iBridge) )
					{
						if( !lpBridge->m_bBC_MONSTER_KILL_COMPLETE )
						{
							lpBridge->m_bBC_MONSTER_KILL_COMPLETE = true;
							lpBridge->m_iBC_MONSTER_MAX_COUNT = -1;

							PMSG_STATEBLOODCASTLE pMsg;
							PHeadSetB((LPBYTE)&pMsg, 0x9B, sizeof( pMsg ));
							pMsg.btPlayState		= BC_STATE_MONSTEREND;
							pMsg.wRemainSec			= 0;
							pMsg.wMaxKillMonster	= 0;
							pMsg.wCurKillMonster	= 0;
							pMsg.wUserHaveWeapon	= 0;
							pMsg.btWeaponNum		= 0xFF;
							g_BloodCastle.SendBridgeAnyMsg((LPBYTE)&pMsg, pMsg.h.size, iBridge);

							g_BloodCastle.ReleaseCastleBridge(iBridge);
							lpBridge->m_dwBC_TICK_DOOR_OPEN = GetTickCount()+BC_MAX_TICK_DOOR_OPEN;

							LogAddTD("[Blood Castle] (%d) All of the Monster Terminated -> %d", lpObj->MapNumber-10, lpBridge->m_iBC_MONSTER_KILL_COUNT);

							lpBridge->m_iBC_BOSS_MONSTER_MAX_COUNT = g_BloodCastle.GetCurrentLiveUserCount(iBridge)*BC_PERUSER_BOSS_MONSTER_KILL;
							if( lpBridge->m_iBC_BOSS_MONSTER_MAX_COUNT > 10 ) lpBridge->m_iBC_BOSS_MONSTER_MAX_COUNT = 10;
						}
						if( lpBridge->m_iBC_MONSTER_SUCCESS_MSG_COUNT < BC_MAX_MONSTER_SUCCESS_MSG )
						{
							lpBridge->m_iBC_MONSTER_SUCCESS_MSG_COUNT++;
							g_BloodCastle.SendNoticeMessage(iBridge, lMsg.Get(1168));
						}
					}

					if( lpBridge->m_bBC_MONSTER_KILL_COMPLETE && g_BloodCastle.CheckBossKillCount(iBridge) )
					{
						if( !lpBridge->m_bBC_BOSS_MONSTER_KILL_COMPLETE )
						{
							lpBridge->m_bBC_BOSS_MONSTER_KILL_COMPLETE = true;
							lpBridge->m_iBC_BOSS_MONSTER_MAX_COUNT = -1;
							g_BloodCastle.SetSaintStatue(iBridge);
							LogAddTD("[Blood Castle] (%d) All of the Boss Monster Terminated -> %d", lpObj->MapNumber-10, lpBridge->m_iBC_BOSS_MONSTER_KILL_COUNT);
						}
						if( lpBridge->m_iBC_BOSS_MONSTER_SUCCESS_MSG_COUNT < BC_MAX_MONSTER_SUCCESS_MSG )
						{
							lpBridge->m_iBC_BOSS_MONSTER_SUCCESS_MSG_COUNT++;
							g_BloodCastle.SendNoticeMessage(iBridge, lMsg.Get(1180));
						}
					}

					if( lpObj->Class == 131 )
					{
						g_BloodCastle.m_BridgeData[lpObj->m_cBloodCastleIndex].m_bCASTLE_DOOR_LIVE = FALSE;
						g_BloodCastle.m_BridgeData[lpObj->m_cBloodCastleIndex].m_bBC_DOOR_TERMINATE_COMPLETE = true;

						lpBridge->m_iBC_BOSS_MONSTER_MAX_COUNT = g_BloodCastle.GetCurrentLiveUserCount(iBridge)*BC_PERUSER_BOSS_MONSTER_KILL;
						if( lpBridge->m_iBC_BOSS_MONSTER_MAX_COUNT > 10 ) lpBridge->m_iBC_BOSS_MONSTER_MAX_COUNT = 10;

						g_BloodCastle.SendCastleDoorBlockInfo(lpObj->m_cBloodCastleIndex, false);
						g_BloodCastle.ReleaseCastleDoor(lpObj->m_cBloodCastleIndex);

						int iMaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
						if( iMaxHitUser == -1 )
						{
							g_BloodCastle.SendNoticeMessage(iBridge, lMsg.Get(1169));
							LogAddTD("[Blood Castle] (%d) Door Terminated -> %d)", lpObj->MapNumber-10, lpBridge->m_iBC_BOSS_MONSTER_KILL_COUNT);
						}
						else
						{
							char szMsg[256];
							wsprintf(szMsg, lMsg.Get(1178), gObj[iMaxHitUser].Name);
							g_BloodCastle.SendNoticeMessage(iBridge, szMsg);
							LogAddTD("[Blood Castle] (%d) Door Terminated -> %d [%s][%s]", lpObj->MapNumber-10,
								lpBridge->m_iBC_BOSS_MONSTER_KILL_COUNT, gObj[iMaxHitUser].AccountID, gObj[iMaxHitUser].Name);
						}

						if( g_BloodCastle.GetCurrentState(lpObj->m_cBloodCastleIndex) == BLOODCASTLE_STATE_PLAYING )
						{
							g_BloodCastle.SetBossMonster(lpObj->m_cBloodCastleIndex);
						}
					}

					if( CHECK_LIMIT(lpObj->Class-BC_SAINT_STATUE_1, 3) )
					{
						if( CHECK_BLOODCASTLE(lpObj->MapNumber) )
						{
							int iMaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
							if( iMaxHitUser == -1 )
							{
								g_BloodCastle.SendNoticeMessage(iBridge, lMsg.Get(1170));
								LogAddTD("[Blood Castle] (%d) a stone statue Of Saint Terminated -> %d", lpObj->MapNumber-10, lpBridge->m_iBC_BOSS_MONSTER_KILL_COUNT);
							}
							else
							{
								char szMsg[256];
								wsprintf(szMsg, lMsg.Get(1179), gObj[iMaxHitUser].Name);
								g_BloodCastle.SendNoticeMessage(iBridge, szMsg);
								LogAddTD("[Blood Castle] (%d) a stone statue Of Saint Terminated -> %d [%s][%s]", lpObj->MapNumber-10,
									lpBridge->m_iBC_BOSS_MONSTER_KILL_COUNT, gObj[iMaxHitUser].AccountID, gObj[iMaxHitUser].Name);
							}

							// the quest weapon drops at the statue's place, with the "special" map 248 to 253
							int iLootUser = gObjMonsterTopHitDamageUser(lpObj);
							int iLevel    = lpObj->Class-BC_SAINT_STATUE_1;
							int iType     = ItemGetNumberMake(13, 19);
							ItemSerialCreateSend(lpObj->m_Index, BC_MAPNUMBER_BASE_ULTIMATEWEAPON+lpObj->MapNumber,
								(BYTE)lpObj->X, (BYTE)lpObj->Y, iType, (BYTE)iLevel, 0, 0, 0, 0, iLootUser);
							lpBridge->m_btBC_QUEST_ITEM_NUMBER = (BYTE)iLevel;

							LogAddTD("[Blood Castle] (%d) Ultimate Weapon Dropped -> (%s)", lpObj->MapNumber-10,
								( iLevel == 0 ) ? "Staff" : ( ( iLevel == 1 ) ? "Sword" : "Crossbow" ));
						}
					}

					if( lpObj->m_PosNum == -1 )
					{
						gObjDel(lpObj->m_Index);
						continue;
					}
				}

				if( lpObj->Type >= OBJTYPE_MONSTER  )
				{
					if( lpObj->Class == 44 )
					{
						if( (DragonEvent->GetState()) == 0 )
						{
							iregen = 0;
						}
					}
					if( lpObj->Class == 53 || 
						lpObj->Class == 54 || 
						lpObj->Class == 55 || 
						lpObj->Class == 56 )
					{
						iregen = 0;
						lpObj->Life		= lpObj->MaxLife;
						lpObj->DieRegen	= 0;
					}
					// 0.96.40 (0x00472CDF): golden monsters (78 to 83) also do not return on their own
					if( lpObj->Class >= 78 && lpObj->Class <= 83 )
					{
						iregen = 0;
						lpObj->Life		= lpObj->MaxLife;
						lpObj->DieRegen	= 0;
					}
					// 0.96.40 (0x00472D25): when the Icarus boss (77) comes back, the shield (76) recovers its life
					if( lpObj->Class == 77 )
					{
						int ShieldIndex = lpObj->m_SkyBossMonSheildLinkIndex;
						if( ShieldIndex != -1 )
						{
							gObj[ShieldIndex].Life = gObj[ShieldIndex].MaxLife;
						}
					}

				}
		

				if( iregen )
				{
					PMSG_CHARREGEN	pMsg;
					lpObj->Life		= (lpObj->MaxLife+lpObj->AddLife);
					lpObj->Mana		= (lpObj->MaxMana+lpObj->AddMana);	// 0.96.40 (0x00472DA6)
					lpObj->Live		= 1;
					lpObj->m_PoisonBeattackCount= 0;
					lpObj->m_ColdBeattackCount	= 0;
					lpObj->m_ViewState			= 0;
					lpObj->Teleport				= 0;
					
					for( int i=0; i<MAXSELFDEFENSE; i++)
					{
						//lpObj->SelfDefense[i]		= -1;
						lpObj->SelfDefenseTime[i]	= 0;
					}
					
					gObjTimeCheckSelfDefense(lpObj);
					
					lpObj->m_ViewSkillState &= 0xFC;
					
					gObjClearViewport(lpObj);
					

					if( lpObj->Type == OBJTYPE_CHARACTER )
					{
						// 얼음맵 이었으면 얼음맵 마을로..

						if( lpObj->KillerType == KT_GUILDWARCHAR )
						{
							int wtype=0;
							if( (lpObj->lpGuild != NULL) )
							{
								if( lpObj->lpGuild->WarType == BTT_SOCCER )
								{
									wtype = 1;
								}
							}
							if( wtype == 0 ) 
								MapC[lpObj->MapNumber].GetRandomLengthPos(lpObj->X, lpObj->Y, 18);
							else 
							{
								if( lpObj->lpGuild->WarState )
								{
									int bgi = lpObj->lpGuild->BattleGroundIndex;
									gBattleGetTeamPosition(bgi, lpObj->lpGuild->BattleTeamCode, lpObj->X, lpObj->Y);
									// 0.96.40 (0x00472F55): without the log line 0.78.02 had here
								}
							}

						}
						else
						{
							// 던전과 로렌시아에선 로렌시아로..
							if( lpObj->MapNumber == 0 ||	// 로렌시아
								lpObj->MapNumber == 1 )		// 던전
							{
								lpObj->MapNumber = 0;
								MapC[lpObj->MapNumber].GetMapPos(lpObj->MapNumber, lpObj->X, lpObj->Y );
							}
							// 0.96.40 (0x00472FCD): whoever dies in Devil Square (9) returns in Noria (3)
							else if( lpObj->MapNumber == 9 )
							{
								// 0x004306E0: closes the score of whoever died in the event
								g_DevilSquare.DieProcDevilSquare(lpObj);
								lpObj->MapNumber = 3;
								MapC[lpObj->MapNumber].GetMapPos(lpObj->MapNumber, lpObj->X, lpObj->Y );
							}
							// 0.96.40 (0x00473038): whoever dies in Icarus (10) or in Blood Castle (11 to 16)
							// returns to Devias (2)
							else if( lpObj->MapNumber == 10 ||
									 (lpObj->MapNumber >= 11 && lpObj->MapNumber <= 16) )
							{
								lpObj->MapNumber = 2;
								MapC[lpObj->MapNumber].GetMapPos(lpObj->MapNumber, lpObj->X, lpObj->Y );
							}
							else // 다른곳은 각각의 리젠 지역으로..
							{
								MapC[lpObj->MapNumber].GetMapPos(lpObj->MapNumber, lpObj->X, lpObj->Y );
							}
						}
						
						//LogAdd("MapNumber2 %d", lpObj->MapNumber);
						
						lpObj->TX   = lpObj->X;
						lpObj->TY   = lpObj->Y;
						CreateFrustrum(lpObj->X,lpObj->Y, n);
						
						pMsg.h.c          = PMHCE_BYTE;
						pMsg.h.headcode   = 0xF3;
						pMsg.h.size       = sizeof( pMsg );
						pMsg.subcode      = 0x04;
						pMsg.Dir          = lpObj->Dir;
						pMsg.MapX         = (BYTE)lpObj->X;
						pMsg.MapY         = (BYTE)lpObj->Y;
						pMsg.Life         = (WORD)lpObj->Life;
			pMsg.Life32       = (int)lpObj->Life;
			pMsg.Mana32       = (int)lpObj->Mana;
						pMsg.Mana         = (WORD)lpObj->Mana;
						pMsg.Exp		  = lpObj->Experience;
						pMsg.MapNumber    = lpObj->MapNumber;
						pMsg.Money		  = lpObj->Money;
						pMsg.BP			  = (WORD)lpObj->BP;	// 0.96.40 (0x00473248)
						lpObj->PathCount  = 0;					// 0.96.40 (0x00473259)

						DataSend(n, (LPBYTE)&pMsg, pMsg.h.size);

						// 드래곤 이벤트가 진행중이면..
						if( DragonEvent->GetState() != 0 )
						{
							if( DragonEvent->GetMapNumber() == lpObj->MapNumber )
							{
								GCMapEventStateSend(lpObj->MapNumber, 1, 1);
							}
						}
						gEledoradoEvent.CheckGoldDercon(lpObj->MapNumber);	// 0.96.40 (0x004732DF)
					}
					else
					{
						/*if( lpObj->m_RecallMon >= 0 )
						{
							gObjMonsterCallKill(lpObj->m_RecallMon);
						}
						else */
						{
							// 0.96.40 (0x004732EA): if it did not return, it stays as it is
							if( gObjMonsterRegen(lpObj) == FALSE ) continue;
							CreateFrustrum(lpObj->X,lpObj->Y, n);
						}
					}
					lpObj->DieRegen	= 0;
					lpObj->m_State	= OBJST_CREATE;
				}
			}
		}
	}
	for( n=0; n<MAX_MAP; n++)
	{
		MapC[n].StateSetDestroy();
	}
}

// 1초단위로 실행되는 내용
void gObjSecondProc()
{
	int n;
	LPOBJECTSTRUCT	lpObj;
	
	if( gDisconnect == 1 ) return;

	for( n=0; n<MAX_OBJECT; n++ )
	{
		lpObj = &gObj[n];
		
		if( lpObj->Connected > 2 )
		{
			gObjSkillUseProc(lpObj);
			gObjSkillBeAttackProc(lpObj);
			if( lpObj->Type == OBJTYPE_CHARACTER )
			{
				gObjManaPotionFill(lpObj);
				gObjRestPotionFill(lpObj);
				gObjCheckXYMapTile(lpObj);

				// 0.96.40 (0x00473800): espera entre teleportes
				if( lpObj->Type == OBJTYPE_CHARACTER && lpObj->m_LastTeleportTime > 0 )
				{
					lpObj->m_LastTeleportTime--;
				}

				// 0.96.40 (0x004738D8): delayed death of whoever ran out of life from his own hit
				gObjDelayLifeCheck(n);

				// 0.96.40 (0x00466130): per-second wear of the transformation ring, the wings, the
				// rings and the pendant
				gObjSecondDurDown(lpObj);

				// 0.96.40 (0x00473907): party HP (packet 0x44) every second
				if( lpObj->PartyNumber >= 0 ) gParty.PartyMemberLifeSend(lpObj->PartyNumber);
				
				// 상점과 거래중이면 상점에서 있는 시간을 증가시킨다.
				if( lpObj->m_ShopTime >= 1 ) 
				{
					if( lpObj->m_ShopTime < 255 ) lpObj->m_ShopTime++;
				}
				/*if( lpObj->m_TotalAttackCount > 0 )
				{
					if( (GetTickCount()-lpObj->m_TotalAttackTime) > (1000*5))
					{
						lpObj->m_TotalAttackTime = GetTickCount();
						//LogAdd("%s lpObj->m_TotalAttackCount : %d (%d %d %d)", lpObj->Name, lpObj->m_TotalAttackCount, lpObj->MapNumber, lpObj->X, lpObj->Y);
						lpObj->m_TotalAttackCount = 0;
					}
				}*/
				int GroundOutCheck = 1;
				
				int bt_time = gCheckBattleGroundTimer();

				//if( bt_time > 0 )
				{
					if( (lpObj->Authority&AUTHORITY_ADMIN) == AUTHORITY_ADMIN ) 
					{
						GroundOutCheck = 0;					
						GCTimeViewSend(lpObj->m_Index, bt_time);
					}
				}

				if( lpObj->MapNumber == 6 && GroundOutCheck == 1 )
				{
					GroundOutCheck = 1;
					if( lpObj->lpGuild != NULL )
					{
						if( lpObj->lpGuild->WarState ) 
						{
							int ground = gCheckBattleGround(lpObj);
							if( ground != lpObj->lpGuild->BattleGroundIndex )
							{
								if( lpObj->lpGuild->WarType == BTT_SOCCER )
								{
									//PMSG_TELEPORT pTeleportMsg;
									//pTeleportMsg.MoveNumber = 51;
									//CGTeleportRecv(&pTeleportMsg, lpObj->m_Index);
									//gObjMoveGate(lpObj->m_Index, 50);
									GroundOutCheck = 0;
								}
								else
								{
									GroundOutCheck = 0;
								}
							}
							else GroundOutCheck = 0;
						}
					}
					else 
					{
						GroundOutCheck = 1;
					}
					if( GroundOutCheck )
					{
						int ground = gCheckBattleGround(lpObj);
						if ( ground >= 0 )
							gObjMoveGate(lpObj->m_Index, 17);	// 0.96.40: through portal 17 (was gObjTeleport 6,72,161)
					}
				}					
			}
		}
		
		if( (lpObj->Connected >= CSS_LOGINOK ) && (lpObj->Type == OBJTYPE_CHARACTER ) )
		{
			if( lpObj->CloseCount > 0 )
			{
				if( lpObj->CloseCount == 1 )	// 종료
				{
					if( lpObj->CloseType == CL_BACK )
					{
						if( gObjGameClose(lpObj->m_Index) == TRUE)
						{
							GCCloseMsgSend(lpObj->m_Index, 0x01);
						}
					}
					else if( lpObj->CloseType == CL_EXIT )
					{
						GCCloseMsgSend(lpObj->m_Index, 0x00);	// 프로그램을 종료하라고 한다.
						CloseClient(lpObj->m_Index);
					}
					else if( lpObj->CloseType == CL_SERVERLIST )
					{
						GCCloseMsgSend(lpObj->m_Index, 0x02);
					}
				}
				else
				{
					char szTemp[128];
					wsprintf(szTemp, lMsg.Get(1116), lpObj->CloseCount-1);
					GCServerMsgStringSend(szTemp, lpObj->m_Index, 1);
				}
				lpObj->CloseCount--;
			}
		}
		
		if( (lpObj->Connected > 2 ) && (lpObj->Type == OBJTYPE_CHARACTER ) )
		{
			// 5분에 한번씩 자동 저장
			if( (GetTickCount()-lpObj->AutoSaveTime) > (1000*60*10) )	// 0.96.40: 10 minutos (eram 5)
			{
				lpObj->AutoSaveTime = GetTickCount();
				GJSetCharacterInfo(lpObj, n);

				if( lpObj->m_NotAttackAreaCount > 5 )
				{
					LogAddTD("[%s][%s] Try Attack In Not Attack Area (%d)", lpObj->AccountID, lpObj->Name, lpObj->m_NotAttackAreaCount);
				}
			}
			
			if(lpObj->CheckSumTime > 0)
			{
				if( (GetTickCount()-lpObj->CheckSumTime) > 3000 )
				{
					CloseClient(n);
				}
			}
			gObjPkDownTimeCheck(lpObj, 1);
			gObjInterfaceTimeCheck(lpObj);
			gObjTimeCheckSelfDefense(lpObj);
		}
	
		if( lpObj->Connected == 1 || lpObj->Connected == 2 || lpObj->Connected == 3)
		{
			if( lpObj->Type == OBJTYPE_CHARACTER )
			{
				// 캐릭터 선택 및 게임 진행으로 넘어갔다면...
				if( lpObj->Connected >= CSS_CHARACTERVIEW )
				{
					if( (GetTickCount()-lpObj->ConnectCheckTime) > (1000*60) )	// 60초를 넘어가면 끊김으로 간주
					{
						ResponErrorCloseClient(n);	// 0.96.40 (era CloseClient)
						LogAddTD(lMsg.Get(542), lpObj->m_Index, lpObj->AccountID, lpObj->Name, lpObj->Ip_addr);
					}
				}
				else 
				{
					if( (GetTickCount()-lpObj->ConnectCheckTime) > (1000*30) )	// 30초를 넘어가면 끊김으로 간주
					{
						ResponErrorCloseClient(n);	// 0.96.40 (era CloseClient)
						LogAddTD(lMsg.Get(543), lpObj->m_Index, lpObj->AccountID, lpObj->Name, lpObj->Ip_addr);
					}
				}
			}
		}
	}
}

//----------------------------------------------------------------------------
// 현재 이동 패킷을 생성한다.
//----------------------------------------------------------------------------
int gObjCurMoveMake(BYTE path[], LPOBJECTSTRUCT lpObj)
{
	int cur      = lpObj->PathCur;
	int total    = lpObj->PathCount;
	int sendbyte = 1;
	
//	memset(path, 0, 8);

	path[0] = (lpObj->Dir<<4);			// 방향
	path[0] |= (BYTE)((total-cur)&0x0f);		// 자신의 위치 포함 개수

	if( (total-cur) < 0 ) {
		MsgBox("error : %s %d",__FILE__, __LINE__);
		path[0] &= 0xF0;
		return sendbyte;
	}
	
	if( total == 0 ) {
		path[0] &= 0xF0;
		return sendbyte;	// 이동을 안했다면
	}
	if( total == cur ) {
		path[0] &= 0xF0;
		return sendbyte;	// 이동이 끝났다면
	}
	
	for( int n=cur, i=1; n<total; n++, i++)
	{
		if( i%2 == 1 ) {
			path[(i+1)/2] = (lpObj->PathOri[n]<<4);
		}
		else { 
			path[(i+1)/2] |= (lpObj->PathOri[n]&0x0f);
		}
	}

	sendbyte += ((path[0]&0x0f)+1)/2;

//	LogAddHeadHex(1,(char*)path, 8);
//	LogAdd("path[0] : %x sendbyte:%d ",path[0], sendbyte);	
	return sendbyte;
}

// 캐릭터의 능력치를 다시 세팅한다.
// 지금은 사용 안한다.
void gObjAbilityReSet(LPOBJECTSTRUCT lpObj)
{
	lpObj->LevelUpPoint = (lpObj->Level-1)*5;
	
	lpObj->Strength		= DCInfo.DefClass[lpObj->Class].Strength;
	lpObj->Dexterity	= DCInfo.DefClass[lpObj->Class].Dexterity;
	lpObj->Vitality		= DCInfo.DefClass[lpObj->Class].Vitality;
	lpObj->Energy		= DCInfo.DefClass[lpObj->Class].Energy;
		
	lpObj->MaxLife		= DCInfo.DefClass[lpObj->Class].MaxLife;
	lpObj->MaxMana		= DCInfo.DefClass[lpObj->Class].MaxMana;	

	if( lpObj->Class == 0 )
	{
		lpObj->MaxLife		+= (float)(lpObj->Level-1)*0.5f;
		lpObj->MaxMana		+= (float)(lpObj->Level-1)*2;
		lpObj->Life			= lpObj->MaxLife;
		lpObj->Mana			= lpObj->MaxMana;
	}
	else
	{
		lpObj->MaxLife		+= (float)(lpObj->Level-1)*2;
		lpObj->MaxMana		+= (float)(lpObj->Level-1)*0.5f;
		lpObj->Life			= lpObj->MaxLife;
		lpObj->Mana			= lpObj->MaxMana;
	}
	CloseClient ( lpObj->m_Index );
}

// 몬스터를 소환한다.
BOOL gObjMonsterCall(int aIndex, int MonsterType, int x, int y)
{
	int result;

	// 0.96.40 (0x00459030): on map 10 (Icarus) summoning is not allowed, and the summoned monster comes from its
	// own index range (gObjAddCallMon).
	if( gObj[aIndex].MapNumber == 10 )
	{
		return FALSE;
	}

	if( gObj[aIndex].m_RecallMon >= 0 ) 
	{
		GCRecallMonLife(aIndex, 60, 0);
		gObjMonsterCallKill(aIndex);
		return FALSE;
		//return;
	}
	result = gObjAddCallMon();
		
	if( result >= 0 )
	{
		gObj[result].X = x;
		gObj[result].Y = y;
		gObj[result].MTX = x;
		gObj[result].MTY = y;
		gObj[result].Dir = 2;
		gObj[result].MapNumber = gObj[aIndex].MapNumber;
		
		gObjSetMonster(result, MonsterType);
		gObj[result].m_RecallMon = aIndex;

		gObj[result].m_Attribute	= 100;
		//gObj[result].m_MoveSpeed	= 100;
		gObj[result].TargetNumber	= -1;
		gObj[result].m_ActState.Emotion = 0;
		gObj[result].m_ActState.Attack = 0;
		gObj[result].m_ActState.EmotionCount = 0;
		gObj[result].PathCount		= 0;				
		gObj[aIndex].m_RecallMon	= result;
		
		gObj[result].m_MoveRange = 15;

		GCRecallMonLife(gObj[result].m_RecallMon, (int)gObj[result].MaxLife, (int)gObj[result].Life);
		return TRUE;
	}
	return FALSE;
}

void gObjMonsterCallKill(int aIndex)
{
	int callmon;
	if( gObj[aIndex].m_RecallMon < 0 ) return;	

	callmon = gObj[aIndex].m_RecallMon;

	if( callmon < 0 || callmon > MAX_OBJECT-1 ) return;
	if( gObj[callmon].Type != OBJTYPE_MONSTER ) return;
	if( gObj[callmon].m_RecallMon != aIndex ) return;
	
	if( gObj[aIndex].m_RecallMon >= 0 )
	{
		if( gObjIsConnected(gObj[aIndex].m_RecallMon)== TRUE)
		{
			gObj[gObj[aIndex].m_RecallMon].m_RecallMon = -1;
		}
	}
	gObj[aIndex].m_RecallMon = -1;
	gObjDel(callmon);
}

// 0x0045DC00: the six excellent option bits, one per byte, for the "Ex:[...]" logs
void ItemIsBufExOption(LPBYTE buf, CItem * lpItem)
{
	for( int i=0; i<8; i++) buf[i]=0;

	if( lpItem->IsExtLifeAdd()            ) buf[0] = 1;
	if( lpItem->IsExtManaAdd()            ) buf[1] = 1;
	if( lpItem->IsExtDamageMinus()        ) buf[2] = 1;
	if( lpItem->IsExtDamageReflect()      ) buf[3] = 1;
	if( lpItem->IsExtDefenseSuccessfull() ) buf[4] = 1;
	if( lpItem->IsExtMonsterMoney()       ) buf[5] = 1;
}

