//----------------------------------------------------------------------------
// GAME SERVER - USERVIEWPORT.CPP
// Split out of user.cpp in T04: viewport (T29). Functions moved unchanged.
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


// Globais definidos no user.cpp (T04).
extern CViewportGuild ViewGuildMng;
extern int gItemLoop;
extern int gItemLoop2;
extern int gItemLoopMax;
extern int gObjTotalUser;


//
//  
//
void gObjViewportPaint(HWND hWnd, short aIndex)
{
	int n;
	HDC hdc;
	char szTemp[256];
	int count=0, count2=0, count3=0, playerc=0, totalplayer=0;
	//short number;
	//RECT rect;

	if( !CHECK_LIMIT(aIndex, MAX_OBJECT ))
	{
		
		return;
	}

	hdc = GetDC(hWnd);
	
	// 0.96.40 (0x00470710): the binary does not count the two viewport lists; the two numbers in the
	// text always come out 0.
#if 0
	for( n=0; n<MAXVIEWPORTOBJECT; n++)
	{
		if( gObj[aIndex].VpPlayer[n].state )
		{
			count3++;
		}
	}
	
	for( n=0; n<MAXVIEWPORTOBJECT; n++)
	{
		if( gObj[aIndex].VpPlayer2[n].state )
		//if( gObj[aIndex].VpPlayer[n].number != -1 )
		{
			/*number = gObj[aIndex].VpPlayer2[n].number;
			rect.left = 400+gObj[number].X;
			rect.right= 400+gObj[number].X+3;
			rect.top  = 50+gObj[number].Y;			
			rect.bottom= 50+gObj[number].Y+3;
			FillRect(hdc, &rect, (HBRUSH)GetStockObject(BLACK_BRUSH));
			wsprintf(szTemp, "%d", n);
			TextOut(hdc, 400, 0, szTemp, strlen(szTemp));*/
			count2++;
		}
	}
#endif

/*
	if( gCurPaintType == 1 )
	{
		COLORREF prgb;
		int x, y;
		
		prgb = RGB(210,210,210);
		if( MapC[gCurPaintMapNumber].m_attrbuf != NULL )
		{
			for( y=0;y<255;y++)
			{
				for( x=0;x<255;x++)
				{
					if( //MapC[gCurPaintMapNumber].m_attrbuf[(y*MAX_TERRAIN_SIZE)+x])	
						//(MapC[gCurPaintMapNumber].m_attrbuf[(y*MAX_TERRAIN_SIZE)+x]&0x01) == 0x01 )
						(MapC[gCurPaintMapNumber].m_attrbuf[(y*MAX_TERRAIN_SIZE)+x]&0x04) == 0x04 ||
						(MapC[gCurPaintMapNumber].m_attrbuf[(y*MAX_TERRAIN_SIZE)+x]&0x08) == 0x08 )
					{
						rect.left = 400+y;
						rect.right= 400+y+2;
						rect.top  = 51+x;
						rect.bottom= 51+x+2;
						
						//FillRect(hdc, &rect, (HBRUSH)GetStockObject(LTGRAY_BRUSH));
						SetPixel(hdc, rect.left, rect.top, prgb);
					}
				}
			}
		}
	}	
	else
	{
		COLORREF prgb;
				
		prgb = RGB(255,0,0);
		for( int n=0; n<MAX_MAPITEM; n++)
		{
			// 비어있는 공간을 찾아서..		
			// 시간이 지난 아이템은 삭제한다.
			if( MapC[gCurPaintMapNumber].m_cItem[n].IsItem() )
			{
				rect.left = 400+MapC[gCurPaintMapNumber].m_cItem[n].py;
				rect.right= 400+MapC[gCurPaintMapNumber].m_cItem[n].py+2;
				rect.top  = 51+MapC[gCurPaintMapNumber].m_cItem[n].px;
				rect.bottom= 51+MapC[gCurPaintMapNumber].m_cItem[n].px+2;
						
				//FillRect(hdc, &rect, (HBRUSH)RGB(255,0,0));//(HBRUSH)GetStockObject(LTGRAY_BRUSH));
				SetPixel(hdc, rect.left, rect.top, prgb);
				SetPixel(hdc, rect.left+1, rect.top, prgb);
				SetPixel(hdc, rect.left, rect.top+1, prgb);
				SetPixel(hdc, rect.left+1, rect.top+1, prgb);
			}
		}
		
	}
*/	
	for( n=0; n<MAX_OBJECT; n++)
	{		
		if( gObj[n].Live && gObj[n].Connected && gCurPaintMapNumber == gObj[n].MapNumber)
		{				
			if( gObj[n].Type == OBJTYPE_CHARACTER )	
			{				
				
				/*rect.left  = 400+gObj[n].Y;
				rect.right = 400+gObj[n].Y+2;
				rect.top   = 51+gObj[n].X;			
				rect.bottom= 51+gObj[n].X+2;
				FillRect(hdc, &rect, (HBRUSH)GetStockObject(BLACK_BRUSH));
				*/
				playerc++;
			}
			else {
				
				//FillRect(hdc, &rect, (HBRUSH)GetStockObject(GRAY_BRUSH));
				/*if( gObj[n].m_RecallMon >= 0 )
				{
					rect.left  = 400+gObj[n].Y;
					rect.right = 400+gObj[n].Y+2;
					rect.top   = 51+gObj[n].X;			
					rect.bottom= 51+gObj[n].X+2;			
					FillRect(hdc, &rect, (HBRUSH)GetStockObject(BLACK_BRUSH));
				}*/
			}
			
		}
		if( gObj[n].Type == OBJTYPE_CHARACTER && gObj[n].Connected )
		{
			totalplayer ++;
		}
		else if( gObj[n].Connected )
		{
			count++;
		}
	}
	/*
	for( y=0; y<8; y++)
	{
		for( x=0; x<8; x++)
		{
			if( gObj[274].InventoryMap[y][x] == 0xFF )
			{
				rect.left = 350+(x*4);
				rect.right= 350+(x*4)+2;
				rect.top  = 51+(y*4);
				rect.bottom= 51+(y*4)+2;
				FillRect(hdc, &rect, (HBRUSH)GetStockObject(DKGRAY_BRUSH));
			}
			else FillRect(hdc, &rect, (HBRUSH)GetStockObject(BLACK_BRUSH));
		}
	}
	*/
	gObjTotalUser = totalplayer;
	//wsprintf(szTemp, "recv:%10d  send:%10d  COUNT:%d  VpCount:%d/%d", wsGServer.m_RecvSec,wsGServer.m_SendSec, count, gObj[0].VPCount, count2);
	wsprintf(szTemp, "COUNT:%d  TotalPlayer : %d  Player(%d):%d VpCount:%d(%d/%d) : item count:%d max:%d", count, totalplayer, aIndex, playerc, gObj[aIndex].VPCount, count3, count2, gItemLoop,gServerMaxUser);

	// 0.96.40 (0x00470710): active events appear at the end of the text
	if( gXMasEvent )
	{
		strcat(szTemp, ":StarOfXMas");
	}
	if( gFireCrackerEvent )
	{
		strcat(szTemp, ":FireCracker");
	}
	if( gHeartOfLoveEvent )
	{
		strcat(szTemp, ":HeartOfLove");
	}
	if( gMedalEvent )
	{
		strcat(szTemp, ":MedalEvent");
	}
	TextOut(hdc, 200, 0, szTemp, strlen(szTemp));
	ReleaseDC(hWnd, hdc);
	
}


static int FrustrumX[4];
static int FrustrumY[4];

//----------------------------------------------------------------------------
// x,y 중심으로 Frustrum을 생성한다.
void InitFrustrum()
{
	
	float CameraViewFar    = 2400.f;	// 위쪽 끝
	float CameraViewNear   = CameraViewFar*0.19f;// 아래 끝
	float CameraViewTarget = CameraViewFar*0.53f;// 캐릭터의 중앙 위치
	float WidthFar  = 1190.f;// 위쪽의 가로 폭
	float WidthNear = 550.f;// 아래쪽의 가로 폭
		
	vec3_t p[4];
	Vector(-WidthFar ,CameraViewFar -CameraViewTarget,0.f,p[0]);
	Vector( WidthFar ,CameraViewFar -CameraViewTarget,0.f,p[1]);
	Vector( WidthNear,CameraViewNear-CameraViewTarget,0.f,p[2]);
	Vector(-WidthNear,CameraViewNear-CameraViewTarget,0.f,p[3]);
	vec3_t Angle;
	float Matrix[3][4];
	Vector(0.f,0.f,45.f,Angle);
	AngleMatrix(Angle,Matrix);
    vec3_t Frustrum[4];
	for(int i=0;i<4;i++)
	{
		VectorRotate(p[i],Matrix,Frustrum[i]);
		FrustrumX[i] = (int)(Frustrum[i][0]*0.01f);
		FrustrumY[i] = (int)(Frustrum[i][1]*0.01f);
	}
}

void CreateFrustrum(int x,int y, int aIndex)
{
	LPOBJECTSTRUCT lpObj=(LPOBJECTSTRUCT)&gObj[aIndex];
	
	for(int i=0;i<4;i++)
	{
		lpObj->FrustrumX[i] = FrustrumX[i] + x;
		lpObj->FrustrumY[i] = FrustrumY[i] + y;
	}
}

// 
bool TestFrustrum2(int x,int y, int aIndex)
{
	int j = 3;
	LPOBJECTSTRUCT lpObj=(LPOBJECTSTRUCT)&gObj[aIndex];
	for(int i=0;i<4;j=i,i++)
	{
		int d = (lpObj->FrustrumX[i]-x) * (lpObj->FrustrumY[j]-y) -
	      		(lpObj->FrustrumX[j]-x) * (lpObj->FrustrumY[i]-y);
		if(d < 0.f) return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////////
// px,py가 유저 뷰포트안에 있는지 체크해준다.
BOOL gObjCheckViewport(int aIndex, int x, int y)
{
	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];
			// 일단 간단하게 사각 체크로..

	if( (x < (lpObj->X-15)) || (x > (lpObj->X+15)) ||
		(y < (lpObj->Y-15)) || (y > (lpObj->Y+15)) )
	{
		return FALSE;
	}
	
	int j = 3;
	for(int i=0;i<4;j=i,i++)
	{
		int d = (lpObj->FrustrumX[i]-x) * (lpObj->FrustrumY[j]-y) -
			(lpObj->FrustrumX[j]-x) * (lpObj->FrustrumY[i]-y);
		if(d < 0) return FALSE;
	}
		
	return TRUE;
}

// 0.96.40 (0x00461880, S5.4 name): is (x, y) within the square of "dis" tiles around the object?
BOOL gObjCheckTileArea(int aIndex, int x, int y, int dis)
{
	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];

	if( (x < (lpObj->X-dis)) || (x > (lpObj->X+dis)) ||
		(y < (lpObj->Y-dis)) || (y > (lpObj->Y+dis)) )
	{
		return FALSE;
	}
	return TRUE;
}

// 나를 보는 사용자의 뷰포트에서 내가 있으면 종료시킨다.
void gObjViewportClose(LPOBJECTSTRUCT lpObj)
{
	int tObjNum;
	int i;

	int MVL = MAXVIEWPORTOBJECT;
	if( lpObj->Type == OBJTYPE_MONSTER ) MVL = MAX_MONVIEWPORTOBJECT;

	if( lpObj->Connected == CSS_GAMEPLAYING )	// 게임 진행중이었으면..
	{
		for( int n=0; n<MVL; n++) 
		{
			if( lpObj->VpPlayer2[n].state )
			{
				if( lpObj->VpPlayer2[n].type != OBJTYPE_ITEM ) 
				{
					// 나를 보는 사용자의 뷰포트에 내가 있으면 종료시킨다.
					tObjNum = lpObj->VpPlayer2[n].number;
					i = 0;
					while(1)
					{
						if( gObj[tObjNum].VpPlayer[i].number == lpObj->m_Index && gObj[tObjNum].VpPlayer[i].type == lpObj->Type )
						{
							gObj[tObjNum].VpPlayer[i].state  = STVP_DESTROY;
							break;
						}
						if(i< MVL-1 ) i++;
						else {
							#if _DEBUG
							LogAdd(lMsg.Get(541), lpObj->m_Index,tObjNum);
							#endif
							break;
						}
					}
					i = 0;
					while(1)
					{
						if( gObj[tObjNum].VpPlayer2[i].number == lpObj->m_Index && gObj[tObjNum].VpPlayer2[i].type == lpObj->Type )
						{
							gObj[tObjNum].VpPlayer2[i].state  = 0;
							break;
						}
						if(i< MVL-1 ) i++;
						else {
							#if _DEBUG
							LogAdd(lMsg.Get(541),lpObj->m_Index,tObjNum);
							#endif
							break;
						}
					}

				}
			}
		}
	}
	gObjClearViewport(lpObj);
}

//////////////////////////////////////////////////////////////////////////////
// 오브젝트마다 뷰포트에 들어온 리스트를 생성한다.
void gObjViewportListCreate(short aIndex)
{
	int result;
	int n;
	LPOBJECTSTRUCT	lpObj;
	
	if(!CHECK_LIMIT(aIndex, MAX_OBJECT) ) return;

	lpObj = &gObj[aIndex];

	if( lpObj->Connected < CSS_GAMEPLAYING ) return;
	if( lpObj->RegenOk > 0 ) return;
	
	int mapnum = lpObj->MapNumber;

	gItemLoop2 = 0;
	
	
	if( lpObj->Type == OBJTYPE_CHARACTER )
	{
		MapClass * lpMapC = &MapC[mapnum];;
		// 아이템 체크
		for( n=0; n<MAX_MAPITEM; n++)
		{
			if( lpMapC->m_cItem[n].live )
			{
				gItemLoop2++;
				if( lpMapC->m_cItem[n].m_State == OBJST_CREATE ||
					lpMapC->m_cItem[n].m_State == OBJST_PLAYING )
				{
					//
					// 아이템이 유저의 근처에 있는지 체크해서
					if( gObjCheckViewport(aIndex, lpMapC->m_cItem[n].px, lpMapC->m_cItem[n].py) == TRUE )
					{
						// 유저 근처에 있다면 유저의 뷰포트에 추가한다.
						result = ViewportAdd(aIndex, n, OBJTYPE_ITEM);
					}
				}
			}
		}
	}

	if( aIndex == 0 )
	{
	//if( gItemLoop2 > gItemLoopMax )
	//{
		gItemLoopMax    = gItemLoop2;
		gItemLoop       = gItemLoop2;
		gCurPaintPlayer = aIndex;
	}
	/*if( aIndex == gCurPaintPlayer )	
	{
		gItemLoop = gItemLoop2;
	}
	*/

	int a = 1;
	LPOBJECTSTRUCT	lpTempObj;
		// 사용자일때는 모든 오브젝트 체크
	if( lpObj->Type == OBJTYPE_CHARACTER )
	{
		for( n=0; n<MAX_OBJECT; n++)
		{	
			lpTempObj = &gObj[n];
			if( (lpTempObj->Connected == CSS_GAMEPLAYING) &&  ( aIndex != n ) )
			{ // 게임을 진행중이고.. 자신을 뺀..
				if( lpTempObj->m_State == OBJST_CREATE ||
					lpTempObj->m_State == OBJST_PLAYING )
				{
					if( mapnum == lpTempObj->MapNumber ) 
					{ // 같은 맵에 있다면
						if( gObjCheckViewport(aIndex, lpTempObj->X, lpTempObj->Y) == TRUE )
						{ // 내 뷰포트에 있다면...
							result = ViewportAdd(aIndex, n, lpTempObj->Type);
						}
					}
				}
			}			
		}// for
	}
	else if( lpObj->Type == OBJTYPE_MONSTER )
	{
		// 0.96.40 (0x004710D0): the monster only looks at summons and players, by the index
		// range (from 4200 on), without checking m_RecallMon nor Type
		for( n=ALLOC_USEROBJECTSTART-MAX_CALLMONSTER; n<MAX_OBJECT; n++)
		{
			lpTempObj = &gObj[n];
			// 게임을 진행중이고.. 자신을 뺀..
						
			if( (lpTempObj->Connected == CSS_GAMEPLAYING) &&  ( aIndex != n ) )
			{		
				//if( lpTempObj->m_RecallMon >= 0 || lpTempObj->Type == OBJTYPE_CHARACTER )
				{
					// 소환된 몹 일경우 
					if( lpTempObj->m_State == OBJST_CREATE ||
						lpTempObj->m_State == OBJST_PLAYING )
					{
						if( mapnum == lpTempObj->MapNumber )
						{ // 같은 맵에 있다면
							if( gObjCheckViewport(aIndex, lpTempObj->X, lpTempObj->Y) == TRUE )
							{ // 내 뷰포트에 있다면...
								result = ViewportAdd(aIndex, n, gObj[n].Type);
							}
						}
					}					
				}				
			}
		}// for
	}
	
}

//----------------------------------------------------------------------------
// 내가 보는 화면에 사용자를 추가한다.
int ViewportAdd(int aIndex, int aAddIndex, int aType)
{
	int blank = -1;
	int count =  0;

	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];

	int MVL = MAXVIEWPORTOBJECT;
	if( lpObj->Type == OBJTYPE_MONSTER ) MVL = MAX_MONVIEWPORTOBJECT;

// 1. 먼저 유저가 등록되어 있는 유저인지 알아낸다.
// 2. 등록되어 있는 유저라면 리턴한다.
// 3. 등록이 안된 유저라면 등록한다.
	for( int n=0; n<MVL; n++)
	{
		if( lpObj->VpPlayer[n].state )
		{ // 유저가 등록되어있다면
			if( lpObj->VpPlayer[n].number == aAddIndex &&
				lpObj->VpPlayer[n].type == aType	) 
			{   // 등록되어있다면
				//if( lpObj->VpPlayer[n].state == 1 ) lpObj->VpPlayer[n].state = 2;
				return -1;
			}
		} 
		else 
		{
			if( blank < 0 )	blank = n;
		} 
	}
	if( blank < 0 ) 
	{
		//LogAdd("(%d)유저 리스트가 꽉찼다. MAX:%d [%s][%d]", aIndex, MVL, __FILE__, __LINE__);
		return -1;
	}
	lpObj->VpPlayer[blank].state     = STVP_CREATE;
	lpObj->VpPlayer[blank].number    = aAddIndex;
	lpObj->VpPlayer[blank].type      = aType;
	lpObj->VPCount++;

	// 추가하려는 오브젝트가 아이템이 아니라면..
	if( aType != OBJTYPE_ITEM )
	{
		// 나에게 정보를 보내달라고 알린다.
		ViewportAdd2( aAddIndex, aIndex, lpObj->Type );
	}
	return blank;
}


//----------------------------------------------------------------------------
// 나를 보고 있는 유저의 뷰포트에 나를 추가한다.??
int ViewportAdd2(int aIndex, int aAddIndex, int aType)
{
	int blank = -1;
	int count =  0;

	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];

	int MVL = MAXVIEWPORTOBJECT;
	if( lpObj->Type == OBJTYPE_MONSTER ) MVL = MAX_MONVIEWPORTOBJECT;

// 1. 먼저 유저가 등록되어 있는 유저인지 알아낸다.
// 2. 등록되어 있는 유저라면 리턴한다.
// 3. 등록이 안된 유저라면 등록한다.
	for( int n=0; n<MVL; n++)
	{
		if( lpObj->VpPlayer2[n].state )
		{ // 유저가 등록되어있다면
			if( lpObj->VpPlayer2[n].number == aAddIndex &&
				lpObj->VpPlayer2[n].type == aType	) 
			{   // 등록되어있다면
				return -1;
			}
		} 
		else 
		{
			if( blank < 0 )	blank = n;
		} 
	}
	if( blank < 0 ) 
	{
		//LogAdd("(%d)(%s)유저2 리스트가 꽉찼다. MAX:%d [%s][%d]", aIndex, gObj[aIndex].Name, MVL, __FILE__, __LINE__);
		return -1;
	}

	lpObj->VpPlayer2[blank].state  = STVP_CREATE;
	lpObj->VpPlayer2[blank].number = aAddIndex;
	lpObj->VpPlayer2[blank].type   = aType;
	lpObj->VPCount2++;
	return blank;
}

//////////////////////////////////////////////////////////////////////////////
// 뷰포트에서 빠져나간 오브젝트를 리스트에서 없앤다고 알린다.
void gObjViewportListDestroy(short aIndex)
{
	short tObjNum;
	int   n;
	
	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) ) return;

	if( gObj[aIndex].Connected < CSS_GAMEPLAYING ) return;
	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];
	
	int MVL = MAXVIEWPORTOBJECT;
	if( lpObj->Type == OBJTYPE_MONSTER ) MVL = MAX_MONVIEWPORTOBJECT;

	//CreateFrustrum(gObj[aIndex].X,gObj[aIndex].Y, aIndex);
	for( n=0; n<MVL; n++)
	{
		// 내 뷰포트의 오브젝트들..
		if( (lpObj->VpPlayer[n].state == STVP_CREATE ||
			lpObj->VpPlayer[n].state == STVP_PLAYING)) 
		{
			tObjNum = lpObj->VpPlayer[n].number;

			switch( lpObj->VpPlayer[n].type )
			{
			case OBJTYPE_ITEM :	// 아이템이다.
				{
				int mapnum = lpObj->MapNumber;
				// 아이템이 있다...
				
				if( MapC[mapnum].m_cItem[tObjNum].IsItem() == TRUE )
				{
					//아이템이 있는데...  지워야 한다면.. 지우고..
					if( MapC[mapnum].m_cItem[tObjNum].m_State == OBJST_DIECMD )//||
						//MapC[mapnum].m_cItem[tObjNum].m_State == OBJST_DELCMD)
					//if( MapC[mapnum].m_cItem[tObjNum].live == 0 || MapC[mapnum].m_cItem[tObjNum].m_State == OBJST_DIECMD )
					{
						lpObj->VpPlayer[n].state = STVP_DESTROY;
					}
					else
					{
						//LogAdd("Check.. viewport %d %d", MapC[mapnum].m_cItem[tObjNum].px, MapC[mapnum].m_cItem[tObjNum].py);
						if( gObjCheckViewport(aIndex, MapC[mapnum].m_cItem[tObjNum].px, MapC[mapnum].m_cItem[tObjNum].py) == FALSE )
						{ // 뷰포트 안에 없다면
							lpObj->VpPlayer[n].state = STVP_DESTROY;
						}
					}
				}
				else if( MapC[mapnum].m_cItem[tObjNum].live == 0 ||
						 MapC[mapnum].m_cItem[tObjNum].Give == 0 )
				{
					lpObj->VpPlayer[n].state = STVP_DESTROY;					
				}
				else 
				{					
					// 없으면 없앤다.
					lpObj->VpPlayer[n].state = STVP_DESTROY;
				}
				}
				break;
			//case OBJTYPE_CHARACTER :
			default:
				// 접속을 끊었거나 상대가 진짜 죽었으면 삭제시킨다.
				if( gObj[tObjNum].m_State == OBJST_CREATE && 
					gObj[tObjNum].Live == 0 ) 
				{
					lpObj->VpPlayer[n].state = STVP_DESTROY;
				}
				// OBJST_DELCMD
				if( gObj[tObjNum].Connected == 0 || 
					gObj[tObjNum].m_State == OBJST_DIECMD ||
					gObj[tObjNum].m_State == OBJST_DELCMD )	
				{
					lpObj->VpPlayer[n].state = STVP_DESTROY;
					//LogAddC(LOGC_RED,"순간이동 상대를 삭제시킨다. %s %s %d", gObj[aIndex].Name, gObj[tObjNum].Name, __LINE__);
				}
				else
				{
					if( gObjCheckViewport(aIndex, gObj[tObjNum].X, gObj[tObjNum].Y) == FALSE )
					{ // 상대가 뷰포트 안에 없다면
						lpObj->VpPlayer[n].state = STVP_DESTROY;
					}
				}
				break;
			}
			
		}
		
		// 나를 보는 사용자를 체크해서 
		if( (lpObj->VpPlayer2[n].state == STVP_CREATE ||
			lpObj->VpPlayer2[n].state == STVP_PLAYING)) 
		{
			tObjNum = lpObj->VpPlayer2[n].number;
			if( gObj[tObjNum].Connected < 3 )
			{
				lpObj->VpPlayer2[n].state = STVP_NONE;
				lpObj->VpPlayer2[n].number= -1;
				lpObj->VPCount2--;
			}
			else if( gObjCheckViewport(tObjNum, lpObj->X, lpObj->Y) == FALSE )
			{ // 상대가 나의 뷰포트 안에 없다면 나의 정보를 보내는 리스트에서 삭제
				lpObj->VpPlayer2[n].state = STVP_NONE;//STVP_DESTROY;
				lpObj->VpPlayer2[n].number= -1;
				lpObj->VPCount2--;
			}
		}
	} // for
}


BYTE  GuildInfoBuf[10000];
int	  GuildInfoOfs=0;
int   GuildInfoCount=0;
BYTE  GuildUserBuf[10000];
int	  GuildUserOfs=0;
int   GuildUserCount=0;
BYTE  SendGBufChange[5000];
int	  lOfsChange=0;
int   ChangeCount=0;

PMSG_VIEWPORTCREATE				pViewportCreate;
PMSG_VIEWPORTCREATE_CHANGE		pViewportCreateChange;
PMSG_VIEWPORTDESTROY			pViewportDestroy;
PMSG_MONSTER_VIEWPORTCREATE		pMonsterViewportCreate;
PMSG_CALLMONSTER_VIEWPORTCREATE pCallMonsterViewportCreate;

PWMSG_COUNT				pItemCount;
PMSG_ITEMVIEWPORTCREATE	pItemViewportCreate;
PMSG_VIEWPORTDESTROY	pItemViewportDestroy;


// 자신을 보고 있는 사용자한테 삭제를 알린다.
void gObjViewportListProtocolDestroy(LPOBJECTSTRUCT lpObj)
{
	//if( lpObj->Type != OBJTYPE_CHARACTER ) return;
	BYTE			sendBuf[5000];
	int				lOfs;
	int				count      = 0;
	PBMSG_COUNT		pCount;
	
	lOfs			= sizeof( PBMSG_COUNT );

	pViewportDestroy.NumberH = HIBYTE(lpObj->m_Index);
	pViewportDestroy.NumberL = LOBYTE(lpObj->m_Index);
	memcpy((sendBuf+lOfs), (char*)&pViewportDestroy, sizeof(PMSG_VIEWPORTDESTROY));
	lOfs += sizeof(PMSG_VIEWPORTDESTROY);
	count++;

	pCount.h.c        = PMHC_BYTE;
	pCount.h.headcode = PMHC_VIEWPORTDESTROY;
	pCount.h.size     = lOfs;
	pCount.count      = count;
	memcpy(sendBuf, (char*)&pCount, sizeof(PBMSG_COUNT));
	
	if( count < 1 )
	{
		return;
	}
	MsgSendV2(lpObj, sendBuf, lOfs);

	//LogAdd("뷰에서 삭제");
}


// 자신을 보고 있는 사용자한테 
void gObjViewportListProtocolCreate(LPOBJECTSTRUCT lpObj)
{
	int		n;
	int		tObjNum;
	BYTE	sendBuf[5000];
	int		lOfs;
	int		count      = 0;
	
	PWMSG_COUNT			pwCount;
	lOfs       = sizeof( pwCount);

	int MVL = MAXVIEWPORTOBJECT;
	if( lpObj->Type == OBJTYPE_MONSTER ) MVL = MAX_MONVIEWPORTOBJECT;

	if( lpObj->Type == OBJTYPE_CHARACTER ) 
	{
		if( lpObj->m_Change >= 0 )
		{
			pViewportCreateChange.NumberH	= HIBYTE(lpObj->m_Index);
			pViewportCreateChange.NumberL	= LOBYTE(lpObj->m_Index);
			
			pViewportCreateChange.NumberH |= (0x01<<7);	// 새로 생성된 것이면..

			//LogAdd("위치 설정 : %d %d",lpObj->X, lpObj->Y);
			pViewportCreateChange.X			= (BYTE)lpObj->X;
			pViewportCreateChange.Y			= (BYTE)lpObj->Y;
			pViewportCreateChange.TX		= (BYTE)lpObj->TX;
			pViewportCreateChange.TY		= (BYTE)lpObj->TY;
			pViewportCreateChange.Skin		= lpObj->m_Change;
			pViewportCreateChange.ViewSkillState	= lpObj->m_ViewSkillState;
			pViewportCreateChange.DirAndPkLevel  = lpObj->Dir<<4;
			pViewportCreateChange.DirAndPkLevel |= (lpObj->m_PK_Level&0x0F);
			
			memcpy(pViewportCreateChange.Id, lpObj->Name, MAX_IDSTRING);
			memcpy((sendBuf+lOfs), (char*)&pViewportCreateChange, sizeof(PMSG_VIEWPORTCREATE_CHANGE));
			lOfs += sizeof(PMSG_VIEWPORTCREATE_CHANGE);
			count++;

			if( count < 1 )
			{
				return;
			}
			pwCount.h.headcode  = 0x45;
		}
		else
		{			
			pViewportCreate.NumberH = HIBYTE(lpObj->m_Index);
			pViewportCreate.NumberL = LOBYTE(lpObj->m_Index);
			
			lpObj->CharSet[0] &= 0xF0;
			if( lpObj->m_State == OBJST_CREATE )
			{
				if( !lpObj->Teleport )
				{
					pViewportCreate.NumberH |= (0x01<<7);	// 새로 생성된 것이면..
				}
			}
			pViewportCreate.ViewSkillState = lpObj->m_ViewSkillState;
			lpObj->CharSet[0] |= (lpObj->m_ViewState&0x0F);

			//LogAdd("위치 설정2 : %d %d",lpObj->X, lpObj->Y);

			pViewportCreate.X       = (BYTE)lpObj->X;
			pViewportCreate.Y       = (BYTE)lpObj->Y;
			pViewportCreate.TX		= (BYTE)lpObj->TX;
			pViewportCreate.TY		= (BYTE)lpObj->TY;
			pViewportCreate.DirAndPkLevel = lpObj->Dir<<4;
			pViewportCreate.DirAndPkLevel |= (lpObj->m_PK_Level&0x0F);
			memcpy(&pViewportCreate.CharSet, lpObj->CharSet, sizeof(pViewportCreate.CharSet));
			memcpy(pViewportCreate.Id, lpObj->Name, MAX_IDSTRING);
			memcpy((sendBuf+lOfs), (char*)&pViewportCreate, sizeof(PMSG_VIEWPORTCREATE));
			lOfs += sizeof(PMSG_VIEWPORTCREATE);
			count++;

			if( count < 1 )
			{
				return;
			}
			pwCount.h.headcode  = PMHC_VIEWPORTCREATE;
		}

		pwCount.h.c         = PMHC_WORD;
		pwCount.h.sizeH     = HIBYTE(lOfs);
		pwCount.h.sizeL     = LOBYTE(lOfs);
		pwCount.count       = count;
		memcpy(sendBuf, (char*)&pwCount, sizeof(PWMSG_COUNT));
		DataSend(lpObj->m_Index, (LPBYTE)sendBuf, lOfs);
		
		//ViewGuildMng.Init();
		GuildInfoOfs=0;
		GuildInfoCount=0;
		GuildUserOfs=0;
		GuildUserCount=0;
		
		
		GuildInfoOfs=sizeof(PMSG_GUILDVIEWPORT_COUNT);
		GuildUserOfs=sizeof(PMSG_GUILDVIEWPORT_USERCOUNT);

		// 내가 길드에 가입되어 있다면..
		if( lpObj->GuildNumber )
		{
			PMSG_GUILDVIEWPORT_USER pGVUMsg;
			PMSG_GUILDVIEWPORT		pMsg;
			
			pMsg.NumberH = HIBYTE(lpObj->lpGuild->Number);
			pMsg.NumberL = LOBYTE(lpObj->lpGuild->Number);		
			strcpy(pMsg.GuildName, lpObj->lpGuild->Name);
			memcpy(pMsg.Mark, lpObj->lpGuild->Mark, 32);
			memcpy(GuildInfoBuf+GuildInfoOfs, &pMsg, sizeof(pMsg));
			GuildInfoOfs += sizeof(pMsg);
			GuildInfoCount++;
			
			pGVUMsg.NumberH = HIBYTE(lpObj->m_Index);
			pGVUMsg.NumberL = LOBYTE(lpObj->m_Index);
			pGVUMsg.GNumberH = HIBYTE(lpObj->lpGuild->Number);
			pGVUMsg.GNumberL = LOBYTE(lpObj->lpGuild->Number);						
			memcpy(GuildUserBuf+GuildUserOfs, &pGVUMsg, sizeof(pGVUMsg));
			GuildUserOfs += sizeof(pGVUMsg);
			GuildUserCount++;

			// 길드 정보를 미리 보내고..
			if ( GuildInfoCount )
			{
				PMSG_GUILDVIEWPORT_COUNT pGVCount;
				pGVCount.h.c		= PMHC_WORD;
				pGVCount.h.headcode = 0x5A;
				pGVCount.h.sizeH	= HIBYTE( GuildInfoOfs );
				pGVCount.h.sizeL	= LOBYTE( GuildInfoOfs );
				pGVCount.Count		= GuildInfoCount;
				memcpy(GuildInfoBuf, &pGVCount, sizeof(pGVCount));
			}
			// 길드 유저를 보낸다.
			if( GuildUserCount )
			{
				PMSG_GUILDVIEWPORT_USERCOUNT pGUCount;
				pGUCount.h.c		= PMHC_WORD;
				pGUCount.h.headcode = 0x5B;
				pGUCount.h.sizeH	= HIBYTE( GuildUserOfs );
				pGUCount.h.sizeL	= LOBYTE( GuildUserOfs );
				pGUCount.Count		= GuildUserCount;
				memcpy(GuildUserBuf, &pGUCount, sizeof(pGUCount));
				DataSend(lpObj->m_Index, (LPBYTE)GuildUserBuf, GuildUserOfs);
			}
		}
		for( n=0; n<MVL; n++)
		{
			if( lpObj->VpPlayer2[n].state ) 
			{
				tObjNum = lpObj->VpPlayer2[n].number;
				if( tObjNum >= 0 )
				{
					if(lpObj->VpPlayer2[n].type == OBJTYPE_CHARACTER)
					{
						DataSend(tObjNum, (LPBYTE)sendBuf, lOfs);
						if( GuildInfoCount )
						{
							DataSend(tObjNum, (LPBYTE)GuildInfoBuf, GuildInfoOfs);
						}
						if( GuildUserCount )
						{
							DataSend(tObjNum, (LPBYTE)GuildUserBuf, GuildUserOfs);
						}
					}
				}
			}
		}
	}
	else
	{	
		count = 0;
		if( lpObj->m_RecallMon >= 0 )
		{
			pCallMonsterViewportCreate.NumberH = HIBYTE(lpObj->m_Index);
			pCallMonsterViewportCreate.NumberL = LOBYTE(lpObj->m_Index);
			if( lpObj->m_State == OBJST_CREATE )
				pCallMonsterViewportCreate.NumberH |= (0x01<<7);	// 새로 생성된 것이면..
								
			pCallMonsterViewportCreate.Type    = lpObj->Class;
			pCallMonsterViewportCreate.ViewState = lpObj->m_ViewSkillState;
			pCallMonsterViewportCreate.X       = (BYTE)lpObj->X;
			pCallMonsterViewportCreate.Y       = (BYTE)lpObj->Y;
			pCallMonsterViewportCreate.TX      = (BYTE)lpObj->TX;
			pCallMonsterViewportCreate.TY      = (BYTE)lpObj->TY;
			pCallMonsterViewportCreate.Path    = lpObj->Dir<<4;

			if( lpObj->m_RecallMon >= 0 && lpObj->m_RecallMon < MAX_OBJECT-1 )
			{
				memcpy(pCallMonsterViewportCreate.Id, gObj[lpObj->m_RecallMon].Name, MAX_IDSTRING);
			}
			else memset(pCallMonsterViewportCreate.Id, 0, MAX_IDSTRING);								
									
			memcpy((sendBuf+lOfs), (char*)&pCallMonsterViewportCreate, sizeof(PMSG_CALLMONSTER_VIEWPORTCREATE));
			lOfs += sizeof(PMSG_CALLMONSTER_VIEWPORTCREATE);
			count++;
		}
		if( count > 0 )
		{
			PWMSG_COUNT			pwCount;
			pwCount.h.c         = PMHC_WORD;
			pwCount.h.headcode  = 0x1F;
			pwCount.h.sizeH     = HIBYTE(lOfs);
			pwCount.h.sizeL     = LOBYTE(lOfs);
			pwCount.count       = count;
			memcpy(sendBuf, (char*)&pwCount, sizeof(PWMSG_COUNT));
			MsgSendV2(lpObj, sendBuf, lOfs);
		}
	}
}


//////////////////////////////////////////////////////////////////////////////
// 뷰포트에 관련된 프로토콜을 처리한다.
void gObjViewportListProtocol(short aIndex)
{
	int n;
	
	if( gObj[aIndex].Connected < 3 ) return;

	PBMSG_COUNT				pCount;
	
	LPOBJECTSTRUCT			lpTargetObj;
	LPOBJECTSTRUCT			lpObj;

	lpObj = &gObj[aIndex];

	int	  lOfs_Item;
	int   count_Item;

	int   ItemStructSize = sizeof(pItemViewportCreate);
	int   lOfs;
	int	  MonlOfs;
	int   callMonlOfs;

	int   pMsgSize;
	short tObjNum;
	BYTE  count;
	BYTE  monstercount;
	BYTE  callmonstercount;
	BYTE  sendBuf[5000];
	BYTE  MonstersendBuf[5000];
	BYTE  callMonstersendBuf[5000];
	BYTE  ItemBuf[5000];
	
	GuildInfoOfs=0;
	GuildInfoCount=0;
	GuildUserOfs=0;
	GuildUserCount=0;
	ChangeCount=0;


	GuildInfoOfs=sizeof(PMSG_GUILDVIEWPORT_COUNT);
	GuildUserOfs=sizeof(PMSG_GUILDVIEWPORT_USERCOUNT);

	lOfsChange=sizeof( PWMSG_COUNT );

	//////////////////////////////////////////////////////////////////////////////
	// 뷰포트에서 사라진 사용자를 알린다.
	lOfs       = sizeof( PBMSG_COUNT );
	lOfs_Item  = sizeof( PWMSG_COUNT );
	count      = 0;
	count_Item = 0;

	if( lpObj->Type == OBJTYPE_CHARACTER ) // 사용자 일때..
	{
		for( n=0; n<MAXVIEWPORTOBJECT; n++)
		{
			if( lpObj->VpPlayer[n].state == STVP_DESTROY ) 
			{
				tObjNum = lpObj->VpPlayer[n].number;
				if( tObjNum >= 0 )
				{
					switch( lpObj->VpPlayer[n].type )
					{
					case OBJTYPE_CHARACTER :
					case OBJTYPE_MONSTER :
					case OBJTYPE_NPC :
						pViewportDestroy.NumberH = HIBYTE(tObjNum);
						pViewportDestroy.NumberL = LOBYTE(tObjNum);
						memcpy((sendBuf+lOfs), (char*)&pViewportDestroy, sizeof(PMSG_VIEWPORTDESTROY));
						lOfs += sizeof(PMSG_VIEWPORTDESTROY);
						count++;
						break;
					case OBJTYPE_ITEM :
						pItemViewportDestroy.NumberH = HIBYTE(tObjNum);
						pItemViewportDestroy.NumberL = LOBYTE(tObjNum);
						memcpy((ItemBuf+lOfs_Item), (char*)&pItemViewportDestroy, sizeof(pItemViewportDestroy));
						lOfs_Item += sizeof(PMSG_VIEWPORTDESTROY);
						count_Item++;
						break;
					}				
				}
				lpObj->VpPlayer[n].state = STVP_NONE;
				lpObj->VpPlayer[n].number = -1;
				lpObj->VPCount--;
			}
		}
	}
	else if( lpObj->Type == OBJTYPE_MONSTER || lpObj->Type ==  OBJTYPE_NPC)	// 몬스터 및 NPC 일때
	{
		for( n=0; n<MAX_MONVIEWPORTOBJECT; n++)
		{
			if( lpObj->VpPlayer[n].state == STVP_DESTROY ) 
			{
				lpObj->VpPlayer[n].state = STVP_NONE;
				lpObj->VpPlayer[n].number = -1;
				lpObj->VPCount--;
			}
		}
	}

	if( lpObj->Type == OBJTYPE_CHARACTER )
	{
		// 삭제된것이 있다면
		if( count > 0 )	
		{	
			pCount.h.c        = PMHC_BYTE;
			pCount.h.headcode = PMHC_VIEWPORTDESTROY;
			pCount.h.size     = lOfs;
			pCount.count      = count;
			memcpy(sendBuf, (char*)&pCount, sizeof(PBMSG_COUNT));
			DataSend(aIndex, sendBuf, lOfs);
		}
		// 삭제된 아이템이 있다면
		if( count_Item > 0 )
		{		
			pItemCount.h.c        = PMHC_WORD;
			pItemCount.h.headcode = 0x21;
			
			pItemCount.h.sizeH    = HIBYTE(lOfs_Item);
			pItemCount.h.sizeL    = LOBYTE(lOfs_Item);
			pItemCount.count      = count_Item;
			memcpy(ItemBuf, (char*)&pItemCount, sizeof(pItemCount));
			DataSend(aIndex, ItemBuf, lOfs_Item);
		}	
	}

	if( lpObj->Type == OBJTYPE_MONSTER || 
		lpObj->Type == OBJTYPE_NPC)
	{
		for( n=0; n<MAX_MONVIEWPORTOBJECT; n++)
		{
			if( lpObj->VpPlayer[n].state == STVP_CREATE ) 
			{
				lpObj->VpPlayer[n].state = STVP_PLAYING;
			}
		}
		return;
	}

	//------------------------------------------------------------------------
	// 나를 viewport 안에있는 다른 플레이어들에게 알린다.
	//------------------------------------------------------------------------
	count        = 0;
	monstercount = 0;
	count_Item   = 0;
	callmonstercount = 0;
	
	callMonlOfs = MonlOfs = lOfs  = sizeof( PWMSG_COUNT );
	lOfs_Item		= sizeof( PWMSG_COUNT );
	pMsgSize		= sizeof( PMSG_VIEWPORTCREATE );

	if( lpObj->Type == OBJTYPE_CHARACTER )
	{
		ViewGuildMng.Init();
		for( n=0; n<MAXVIEWPORTOBJECT; n++)
		{
			if( lpObj->VpPlayer[n].state == STVP_CREATE ) 
			{
				tObjNum = lpObj->VpPlayer[n].number;
				if( tObjNum >= 0 )
				{
					switch( lpObj->VpPlayer[n].type )
					{
					case OBJTYPE_CHARACTER :
						lpTargetObj = &gObj[tObjNum];
						
						if( lpTargetObj->m_Change >= 0 )
						{
							pViewportCreateChange.NumberH	= HIBYTE(tObjNum);
							pViewportCreateChange.NumberL	= LOBYTE(tObjNum);

							lpTargetObj->CharSet[0] &= 0xF0;
							if( lpTargetObj->m_State == OBJST_CREATE )
							{
								if( !lpTargetObj->Teleport )
								{
									pViewportCreateChange.NumberH |= (0x01<<7);	// 새로 생성된 것이면..
								}
							}
							pViewportCreateChange.X			= (BYTE)lpTargetObj->X;
							pViewportCreateChange.Y			= (BYTE)lpTargetObj->Y;
							pViewportCreateChange.TX		= (BYTE)lpTargetObj->TX;
							pViewportCreateChange.TY		= (BYTE)lpTargetObj->TY;
							pViewportCreateChange.Skin		= lpTargetObj->m_Change;
							pViewportCreateChange.ViewSkillState	= lpTargetObj->m_ViewSkillState;
							pViewportCreateChange.DirAndPkLevel  = lpTargetObj->Dir<<4;
							pViewportCreateChange.DirAndPkLevel |= (lpTargetObj->m_PK_Level&0x0F);
							
							memcpy(pViewportCreateChange.Id, lpTargetObj->Name, MAX_IDSTRING);
							memcpy((SendGBufChange+lOfsChange), (char*)&pViewportCreateChange, sizeof(PMSG_VIEWPORTCREATE_CHANGE));
							lOfsChange += sizeof(PMSG_VIEWPORTCREATE_CHANGE);
							ChangeCount++;
						}
						else
						{
							pViewportCreate.NumberH = HIBYTE(tObjNum);
							pViewportCreate.NumberL = LOBYTE(tObjNum);
							
							lpTargetObj->CharSet[0] &= 0xF0;
							if( lpTargetObj->m_State == OBJST_CREATE )
							{
								if( !lpTargetObj->Teleport )
								{
									pViewportCreate.NumberH |= (0x01<<7);	// 새로 생성된 것이면..
								}
							}
							pViewportCreate.ViewSkillState = lpTargetObj->m_ViewSkillState;
							lpTargetObj->CharSet[0] |= (lpTargetObj->m_ViewState&0x0F);
							pViewportCreate.X       = (BYTE)lpTargetObj->X;
							pViewportCreate.Y       = (BYTE)lpTargetObj->Y;
							pViewportCreate.TX		= (BYTE)lpTargetObj->TX;
							pViewportCreate.TY		= (BYTE)lpTargetObj->TY;
							pViewportCreate.DirAndPkLevel = lpTargetObj->Dir<<4;
							pViewportCreate.DirAndPkLevel |= (lpTargetObj->m_PK_Level&0x0F);
							memcpy(&pViewportCreate.CharSet, lpTargetObj->CharSet, sizeof(pViewportCreate.CharSet));
							memcpy(pViewportCreate.Id, lpTargetObj->Name, MAX_IDSTRING);
							memcpy((sendBuf+lOfs), (char*)&pViewportCreate, sizeof(PMSG_VIEWPORTCREATE));
							lOfs += sizeof(PMSG_VIEWPORTCREATE);
							count++;
						}
						if( lpObj->Type == OBJTYPE_CHARACTER )
						{
							if( lpTargetObj->GuildNumber )
							{
								PMSG_GUILDVIEWPORT_USER pGVUMsg;
								if( ViewGuildMng.Add(lpTargetObj->GuildNumber, lpTargetObj->m_Index) == TRUE)
								{
									PMSG_GUILDVIEWPORT	pMsg;
									pMsg.NumberH = HIBYTE(lpTargetObj->lpGuild->Number);
									pMsg.NumberL = LOBYTE(lpTargetObj->lpGuild->Number);		
									strcpy(pMsg.GuildName, lpTargetObj->lpGuild->Name);
									memcpy(pMsg.Mark, lpTargetObj->lpGuild->Mark, 32);
									memcpy(GuildInfoBuf+GuildInfoOfs, &pMsg, sizeof(pMsg));
									GuildInfoOfs += sizeof(pMsg);
									GuildInfoCount++;
									//LogAdd("뷰 : %s (%s)", lpTargetObj->lpGuild->Name, gObj[aIndex].Name);
								}
								pGVUMsg.NumberH = HIBYTE(lpTargetObj->m_Index);
								pGVUMsg.NumberL = LOBYTE(lpTargetObj->m_Index);
								pGVUMsg.GNumberH = HIBYTE(lpTargetObj->lpGuild->Number);
								pGVUMsg.GNumberL = LOBYTE(lpTargetObj->lpGuild->Number);						
								memcpy(GuildUserBuf+GuildUserOfs, &pGVUMsg, sizeof(pGVUMsg));
								GuildUserOfs += sizeof(pGVUMsg);
								GuildUserCount++;
							}
						}
						break;
					case OBJTYPE_MONSTER :
					case OBJTYPE_NPC :
						if( lpObj->Type == OBJTYPE_CHARACTER )
						{							
							lpTargetObj = &gObj[tObjNum];

							if( lpTargetObj->m_RecallMon >= 0 )
							{
								pCallMonsterViewportCreate.NumberH = HIBYTE(tObjNum);
								pCallMonsterViewportCreate.NumberL = LOBYTE(tObjNum);
								if( lpTargetObj->m_State == OBJST_CREATE )
									pCallMonsterViewportCreate.NumberH |= (0x01<<7);	// 새로 생성된 것이면..
								
								pCallMonsterViewportCreate.Type    = lpTargetObj->Class;
								pCallMonsterViewportCreate.ViewState = lpTargetObj->m_ViewSkillState;
								pCallMonsterViewportCreate.X       = (BYTE)lpTargetObj->X;
								pCallMonsterViewportCreate.Y       = (BYTE)lpTargetObj->Y;
								pCallMonsterViewportCreate.TX      = (BYTE)lpTargetObj->TX;
								pCallMonsterViewportCreate.TY      = (BYTE)lpTargetObj->TY;
								pCallMonsterViewportCreate.Path    = lpTargetObj->Dir<<4;								
								
								if( lpTargetObj->m_RecallMon >= 0 && lpTargetObj->m_RecallMon < MAX_OBJECT-1 )
								{
									memcpy(pCallMonsterViewportCreate.Id, gObj[lpTargetObj->m_RecallMon].Name, MAX_IDSTRING);
								}
								else memset(pCallMonsterViewportCreate.Id, 0, MAX_IDSTRING);								
								
								memcpy((callMonstersendBuf+callMonlOfs), (char*)&pCallMonsterViewportCreate, sizeof(PMSG_CALLMONSTER_VIEWPORTCREATE));
								callMonlOfs += sizeof(PMSG_CALLMONSTER_VIEWPORTCREATE);
								callmonstercount++;
							}
							else
							{
								pMonsterViewportCreate.NumberH = HIBYTE(tObjNum);
								pMonsterViewportCreate.NumberL = LOBYTE(tObjNum);
								if( lpTargetObj->m_State == OBJST_CREATE )
								{
									pMonsterViewportCreate.NumberH |= (0x01<<7);	// 새로 생성된 것이면..
								}
								pMonsterViewportCreate.Type    = lpTargetObj->Class;
								//pMonsterViewportCreate.ViewState = lpTargetObj->m_ViewState;
								pMonsterViewportCreate.ViewState = lpTargetObj->m_ViewSkillState;
								pMonsterViewportCreate.X       = (BYTE)lpTargetObj->X;
								pMonsterViewportCreate.Y       = (BYTE)lpTargetObj->Y;
								pMonsterViewportCreate.TX      = (BYTE)lpTargetObj->TX;
								pMonsterViewportCreate.TY      = (BYTE)lpTargetObj->TY;
								pMonsterViewportCreate.Path    = lpTargetObj->Dir<<4;
								memcpy((MonstersendBuf+MonlOfs), (char*)&pMonsterViewportCreate, sizeof(PMSG_MONSTER_VIEWPORTCREATE));
								MonlOfs += sizeof(PMSG_MONSTER_VIEWPORTCREATE);
								monstercount++;
							}
						}
						break;
					case OBJTYPE_ITEM :
						if( lpObj->Type == OBJTYPE_CHARACTER )
						{
							pItemViewportCreate.NumberH		= HIBYTE(tObjNum);
							pItemViewportCreate.NumberL		= LOBYTE(tObjNum);
							if( MapC[lpObj->MapNumber].m_cItem[tObjNum].m_State == OBJST_CREATE )
							{
								pItemViewportCreate.NumberH |= (0x01<<7);
							}
							pItemViewportCreate.px			= MapC[lpObj->MapNumber].m_cItem[tObjNum].px;
							pItemViewportCreate.py			= MapC[lpObj->MapNumber].m_cItem[tObjNum].py;
							pItemViewportCreate.ItemInfo[0] = (BYTE)MapC[lpObj->MapNumber].m_cItem[tObjNum].m_Type;
							
							// 만약 돈일땐
							if( MapC[lpObj->MapNumber].m_cItem[tObjNum].m_Type == GOLD_TYPE_INDEX )
							{
								WORD moneyh, moneyl;
								moneyh = HIWORD(MapC[lpObj->MapNumber].m_cItem[tObjNum].m_BuyMoney);
								moneyl = LOWORD(MapC[lpObj->MapNumber].m_cItem[tObjNum].m_BuyMoney);
								// 0.96.40 (0x00476496): the value goes in [1], [2] and [4]; [3] carries the 0x80
								// of the type (0x1CF). The zen entry has 9 bytes; the other items' entry, 8.
								pItemViewportCreate.ItemInfo[1] = LOBYTE(moneyh);
								pItemViewportCreate.ItemInfo[2] = HIBYTE(moneyl);
								pItemViewportCreate.ItemInfo[3] = 0x80;
								pItemViewportCreate.ItemInfo[4] = LOBYTE(moneyl);
								memcpy(ItemBuf+lOfs_Item, (char*)&pItemViewportCreate, sizeof(pItemViewportCreate));
								lOfs_Item += ItemStructSize;
							}				
							else {
								ItemByteConvert(pItemViewportCreate.ItemInfo, MapC[lpObj->MapNumber].m_cItem[tObjNum]);
								memcpy(ItemBuf+lOfs_Item, (char*)&pItemViewportCreate, sizeof(pItemViewportCreate));
								lOfs_Item += ItemStructSize-1;
							}
							count_Item++;
						}				
						break;
					}
				}			
				lpObj->VpPlayer[n].state = STVP_PLAYING;
			}
		}
	}
	// 일단은 몬스터일때는 정보들을 보내지 않는다.
	if( lpObj->Type == OBJTYPE_CHARACTER )
	{
		if( count > 0 ) 
		{
			PWMSG_COUNT			pwCount;
			pwCount.h.c         = PMHC_WORD;
			pwCount.h.headcode  = PMHC_VIEWPORTCREATE;
			pwCount.h.sizeH     = HIBYTE(lOfs);
			pwCount.h.sizeL     = LOBYTE(lOfs);
			pwCount.count       = count;
			memcpy(sendBuf, (char*)&pwCount, sizeof(PWMSG_COUNT));
			DataSend(aIndex, sendBuf, lOfs);
		}	
		if( ChangeCount > 0 )
		{
			PWMSG_COUNT			pwCount;
			pwCount.h.c         = PMHC_WORD;
			pwCount.h.headcode  = 0x45;
			pwCount.h.sizeH     = HIBYTE(lOfsChange);
			pwCount.h.sizeL     = LOBYTE(lOfsChange);
			pwCount.count       = ChangeCount;
			memcpy(SendGBufChange, (char*)&pwCount, sizeof(PWMSG_COUNT));
			DataSend(aIndex, SendGBufChange, lOfsChange);
		}			
		// 몬스터가 생성되었다면
		if( monstercount > 0 )
		{
			PWMSG_COUNT			pwCount;
			pwCount.h.c         = PMHC_WORD;
			pwCount.h.headcode  = PMHC_VIEWPORTMONSTERCREATE;
			pwCount.h.sizeH     = HIBYTE(MonlOfs);
			pwCount.h.sizeL     = LOBYTE(MonlOfs);
			pwCount.count       = monstercount;
			memcpy(MonstersendBuf, (char*)&pwCount, sizeof(PWMSG_COUNT));
			DataSend(aIndex, MonstersendBuf, MonlOfs);
		}
		if( callmonstercount > 0 )
		{
			PWMSG_COUNT			pwCount;
			pwCount.h.c         = PMHC_WORD;
			pwCount.h.headcode  = 0x1F;
			pwCount.h.sizeH     = HIBYTE(callMonlOfs);
			pwCount.h.sizeL     = LOBYTE(callMonlOfs);
			pwCount.count       = callmonstercount;
			memcpy(callMonstersendBuf, (char*)&pwCount, sizeof(PWMSG_COUNT));
			DataSend(aIndex, callMonstersendBuf, callMonlOfs);
		}
		
		// 아이템이 생성되었다면 
		if( count_Item > 0 )
		{
			PWMSG_COUNT			pwCount;
			pwCount.h.c         = PMHC_WORD;
			pwCount.h.headcode  = 0x20;
			pwCount.count       = count_Item;
			pwCount.h.sizeH     = HIBYTE(lOfs_Item);
			pwCount.h.sizeL     = LOBYTE(lOfs_Item);
			memcpy(ItemBuf, (char*)&pwCount, sizeof(pwCount));						
			DataSend(aIndex, ItemBuf, lOfs_Item);
		}
		// 길드 정보를 미리 보내고..
		if ( GuildInfoCount )
		{
			PMSG_GUILDVIEWPORT_COUNT pGVCount;
			pGVCount.h.c		= PMHC_WORD;
			pGVCount.h.headcode = 0x5A;
			pGVCount.h.sizeH	= HIBYTE( GuildInfoOfs );
			pGVCount.h.sizeL	= LOBYTE( GuildInfoOfs );
			pGVCount.Count		= GuildInfoCount;
			memcpy(GuildInfoBuf, &pGVCount, sizeof(pGVCount));
			DataSend(aIndex, GuildInfoBuf, GuildInfoOfs);
		}
		// 길드 유저를 보낸다.
		if( GuildUserCount )
		{
			PMSG_GUILDVIEWPORT_USERCOUNT pGUCount;
			pGUCount.h.c		= PMHC_WORD;
			pGUCount.h.headcode = 0x5B;
			pGUCount.h.sizeH	= HIBYTE( GuildUserOfs );
			pGUCount.h.sizeL	= LOBYTE( GuildUserOfs );
			pGUCount.Count		= GuildUserCount;
			memcpy(GuildUserBuf, &pGUCount, sizeof(pGUCount));
			DataSend(aIndex, GuildUserBuf, GuildUserOfs);			
		}
	}	
}
