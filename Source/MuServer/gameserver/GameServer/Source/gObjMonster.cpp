#include "StdAfx.h"
#include <math.h>
#include <winsock2.h>
#include "..\\Include\\public.h"
#include "..\\Include\\ProDef.h"
#include "..\\Include\\SproDef.h"
#include "..\\Include\\GMProtocol.h"
#include "..\\Common\\ZzzPath.h"
#include "..\\Common\\Winutil.h"
#include "SProtocol.h"
#include "User.h"
#include "Gameserver.h"
#include "Gamemain.h"
#include "Protocol.h"
#include "WsGameServer.h"
#include "MonsterItemMng.h"
#include "gObjMonster.h"
#include "MonsterSetBase.h"
#include "DSProtocol.h"
#include "Event.h"
#include "MonsterAttr.h"
#include "PartyClass.h"
#include "QuestInfo.h"
#include "DevilSquare.h"
#include "BloodCastle.h"

extern CwsGameServer	wsGServer;
extern CMonsterSetBase	gMSetBase;
extern CMonsterAttr		gMAttr;
extern PartyClass		gParty;

BOOL PathFindMoveMsgSend(LPOBJECTSTRUCT lpObj);
int  gObjMonsterGetTargetPos(LPOBJECTSTRUCT lpObj);

void gObjMonsterBaseAct(LPOBJECTSTRUCT lpObj);
void gObjMonsterTrapAct(LPOBJECTSTRUCT lpObj);

void gObjMonsterDieGiveItem(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj);
void gObjMonsterAttack(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj );
void gObjMonsterHitDamageInit(LPOBJECTSTRUCT lpObj);
void gObjMonsterMagicAttack(LPOBJECTSTRUCT lpObj);

#define MON_ATTR_0		0	// 공격 당하기만 하는 몬스터
#define MON_ATTR_1		1	//
#define MON_ATTR_2		2	//
#define MON_ATTR_100	100	// 소환몬스터

void gObjMonsterMoveRegen(int x, int y, LPOBJECTSTRUCT lpObj)
{
	gMSetBase.GetBoxPosition(lpObj->MapNumber, x-1, y-1, x+1, y+1, lpObj->X, lpObj->Y);
	lpObj->TX = lpObj->X;
	lpObj->TY = lpObj->Y;
	lpObj->MTX = lpObj->X;
	lpObj->MTY = lpObj->Y;
	lpObj->StartX = (BYTE)lpObj->X;
	lpObj->StartY = (BYTE)lpObj->Y;
	//LogAdd("위치 이동 %d %d", x, y);
}

// 0.96.40 (0x00404850): returns FALSE when the monster does not come back now. With no free position, it stays
// dead and regeneration restarts; classes 53 to 56 and 78 to 83 do not come back through here (what puts
// them back is the event).
BOOL gObjMonsterRegen(LPOBJECTSTRUCT lpObj)
{
	int map[3] = { 0, 2, 3};

	gObjViewportListProtocolDestroy(lpObj);
	gObjViewportClose(lpObj);

	lpObj->m_ActState.Attack		= 0;
	lpObj->m_ActState.EmotionCount	= 0;
	lpObj->m_ActState.Escape		= 0;
	lpObj->m_ActState.Move			= 0;
	lpObj->m_ActState.Rest			= 0;
	lpObj->m_ActState.Emotion		= 0;
	lpObj->TargetNumber				= -1;
	lpObj->NextActionTime			= 5000;

	if( lpObj->Class == 43 )
	{
		lpObj->MapNumber = map[rand()%3];
		if( gMSetBase.GetBoxPosition(lpObj->MapNumber, 10, 10, 240, 240, lpObj->X, lpObj->Y) == FALSE )
		{
			lpObj->Live			= 0;
			lpObj->m_State		= OBJST_DYING;
			lpObj->RegenTime	= GetTickCount();
			lpObj->DieRegen		= 1;
			return FALSE;
		}
		lpObj->TX = lpObj->X;
		lpObj->TY = lpObj->Y;
		lpObj->MTX = lpObj->X;
		lpObj->MTY = lpObj->Y;
		lpObj->StartX = (BYTE)lpObj->X;
		lpObj->StartY = (BYTE)lpObj->Y;
	}
	else if( lpObj->Class == 44 )
	{
	}
	else if( lpObj->Class == 53 || lpObj->Class == 54 ||
			 lpObj->Class == 55 || lpObj->Class == 56)
	{
		return FALSE;
	}
	else if( lpObj->Class >= 78 && lpObj->Class <= 83 )
	{
		return FALSE;
	}
	else 
	{
		if( gMSetBase.GetPosition(lpObj->m_PosNum, lpObj->MapNumber, lpObj->X, lpObj->Y) == FALSE )
		{
			lpObj->Live			= 0;
			lpObj->m_State		= OBJST_DYING;
			lpObj->RegenTime	= GetTickCount();
			lpObj->DieRegen		= 1;
			return FALSE;
		}
		lpObj->MTX		= lpObj->X;
		lpObj->MTY		= lpObj->Y;
		lpObj->TX		= lpObj->X;
		lpObj->TY		= lpObj->Y;
		lpObj->StartX	= (BYTE)lpObj->X;
		lpObj->StartY	= (BYTE)lpObj->Y;
	}	
	gObjMonsterHitDamageInit(lpObj);
	return TRUE;
}

// 몬스터의 뷰포트에 캐릭터가 존재하는지..
int gObjMonsterViewportIsCharacter(LPOBJECTSTRUCT lpObj)
{
	int tObjNum;

	for(int n=0; n<MAX_MONVIEWPORTOBJECT; n++)
	{
		if( lpObj->VpPlayer2[n].state )
		{
			tObjNum = lpObj->VpPlayer2[n].number;
			if( tObjNum == lpObj->TargetNumber ) // 대상 유저와 같다면..
				return n;
		}
	}
	return -1;
}

void gObjMonsterHitDamageInit(LPOBJECTSTRUCT lpObj)
{
	for( int i=0; i<MAX_HITDAMAGE; i++)
	{
		lpObj->sHD[i].number = -1;
	}
	lpObj->sHDCount = 0;
}

// -타격을 한지 오래된 유저
// -접속을 종료한 사용자
// -다른 맵에있는 사용자
// -거리가 먼 사용자를 삭제한다.
int gObjMonsterHitDamageUserDel(LPOBJECTSTRUCT lpObj)
{
	int delok=0;
	int delindex=-1;

	for(int n=0; n<MAX_HITDAMAGE; n++)
	{
		if( lpObj->sHD[n].number >= 0 )
		{
			delok = 0;
			// 접속해 있고..
			if( gObjIsConnected(lpObj->sHD[n].number) == TRUE )
			{
				// 마지막 타격이 20초 지난 사용자는 잊어버린다.
				if( (GetTickCount()-(lpObj->sHD[n].LastHitTime)) > (1000*20) )
				{
					delok = 1;
				}
				// 같은 맵에 위치하지 않았다면..
				if( gObj[lpObj->sHD[n].number].MapNumber != lpObj->MapNumber )
				{
					delok = 1;
				}
				else	// 같은 맵에 있다면.. 위치를 체크한다.
				{
					// 0.96.40 (0x00404D70): 20-tile square around the monster, not the viewport
					if( gObjCheckTileArea(lpObj->m_Index, gObj[lpObj->sHD[n].number].X, gObj[lpObj->sHD[n].number].Y, 20) == FALSE )
					{
						delok = 1;	// 뷰 포트에 없다.
					}
				}
			}
			else delok = 1;	// 접속해 있지 않다면			
			if( delok == 1 ) {
				lpObj->sHD[n].number = -1;
				delindex = n;
				lpObj->sHDCount--;
			}
		}
	}
	return delindex;
}


//////////////////////////////////////////////////////////////////////////////
// 경험치 배분을 위해 몬스터에 타격을 가한 유저와 타격 값을 등록한다.
// lpObj		: 몬스터
// hit_player	: 타격을 가한 유저
// hit_damage	: 타격 값
void gObjMonsterSetHitDamage(LPOBJECTSTRUCT lpObj, int hit_player, int hit_damage )
{
	int blank=-1;

	for(int n=0; n<MAX_HITDAMAGE; n++)
	{
		if( lpObj->sHD[n].number >= 0 )
		{
			if( lpObj->sHD[n].number == hit_player )
			{
				lpObj->sHD[n].HitDamage   += hit_damage;
				lpObj->sHD[n].LastHitTime  = GetTickCount();
				if( lpObj->sHD[n].HitDamage > lpObj->MaxLife )
					lpObj->sHD[n].HitDamage = (int)lpObj->MaxLife;
				return;
			}
		}
		else {
			if( blank < 0 ) blank = n;
		}
	}

	if( blank < 0 )
	{
		// 빈 공간이 부족하다.. 공간을 확보하기 위해 지운다.
		blank = gObjMonsterHitDamageUserDel(lpObj);
	}
	
	// 기존 사용자가 아닐땐 빈공간에 새로 추가한다...
	// 이때.. 빈 공간이 없으면 추가할수 없기때문에.. 시간이 오래된 유저를 삭제한다.
	if( blank >= 0 )
	{
		lpObj->sHD[blank].number		= hit_player;
		lpObj->sHD[blank].HitDamage		= hit_damage;
		// 0.96.40 (0x00404F50): the first hit is also capped at max life; without this, whoever
		// kills with a hit larger than the life gets extra experience (and the monster drops extra zen)
		if( lpObj->sHD[blank].HitDamage > lpObj->MaxLife )
			lpObj->sHD[blank].HitDamage = (int)lpObj->MaxLife;
		lpObj->sHD[blank].LastHitTime	= GetTickCount();
		lpObj->sHDCount++;
	}
	else 
	{
		LogAdd("error-L2 : Hit Damage Set error");
	}
}

int gObjMonsterTopHitDamageUser(LPOBJECTSTRUCT lpMonObj)
{
//	int tObjNum;
	int MaxHitDamage=0;
	int MaxHitDamageUser=-1;
	
	for( int n=0; n<MAX_HITDAMAGE; n++)
	{
		if( lpMonObj->sHD[n].number >= 0 )
		{
			if( lpMonObj->sHD[n].HitDamage > MaxHitDamage ) 
			{
				MaxHitDamage = lpMonObj->sHD[n].HitDamage;
				MaxHitDamageUser = lpMonObj->sHD[n].number;
			}
		}
	}
	return MaxHitDamageUser;
}

// 0.96.40 (0x00405230): who last hit the monster, and at which sHD position they are.
// S5.4 name.
int gObjMonsterLastHitDamageUser(LPOBJECTSTRUCT lpMonObj, int & hitindex)
{
	int LastHitTime=0;
	int LastHitUser=-1;

	for( int n=0; n<MAX_HITDAMAGE; n++)
	{
		if( lpMonObj->sHD[n].number >= 0 )
		{
			if( lpMonObj->sHD[n].LastHitTime > (DWORD)LastHitTime )
			{
				LastHitTime = lpMonObj->sHD[n].LastHitTime;
				LastHitUser = lpMonObj->sHD[n].number;
				hitindex = n;
			}
		}
	}
	return LastHitUser;
}

// 0.96.40 (0x00405820): the Devil Square NPC (class 237). Without an invitation in the inventory or outside
// entry time, sends the message box (F3 40); at entry time, opens the window (0x30,
// result 4). S5.4 name (NpcTalk.cpp); in the binary the function sits with the monster ones.
BOOL NpcRusipher(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	if( !gDevilSquareEvent )
		return TRUE;

	int aIndex = lpObj->m_Index;

	if( !gUserFindDevilSquareInvitation(aIndex) )
	{	// 초대권이 없다
		GCServerCmd(lpObj->m_Index, 1, 2, 0);
	}
	else
	{
		if( g_DevilSquare.GetState() == DevilSquare_OPEN )
		{	// 악마의 광장으로 갈수 있는 창을 열라고 한다
			PMSG_TALKRESULT		pResult;

			pResult.h.c				= PMHCE_BYTE;
			pResult.h.headcode		= 0x30;
			pResult.h.size			= sizeof( pResult );
			pResult.result			= 0x04;
			DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);

			// 성공했을때. 인터페이스 사용한다는 체크를 해둔다
			lpObj->m_IfState.use    = 1;
			lpObj->m_IfState.type   = 12;
		}
		else
		{	// 악마의 광장에 들어 갈수 없는 시간이다
			GCServerCmd(lpObj->m_Index, 1, 3, 0);
		}
	}
	return TRUE;
}


// 몬스터가 해당 위치로 이동해도 되는지 체크하여 이동해도 되면 TRUE를 
// 이동할 수 없다면 FALSE를 리턴한다.
BOOL gObjMonsterMoveCheck(LPOBJECTSTRUCT lpObj, int tx, int ty)
{
	// 열받았을땐 이동해도 된다.
	if( lpObj->m_ActState.Emotion == 1 ) return TRUE;

	LPMONSTER_POSITION lpPos = (LPMONSTER_POSITION)&gMSetBase.m_Mp[lpObj->m_PosNum];

	if( lpPos->m_Dis < 1 ) return FALSE;

	tx -= lpObj->StartX;
	ty -= lpObj->StartY;

	int dis = (int)sqrt((double)((tx*tx)+(ty*ty)));

	if( dis > lpPos->m_Dis ) return FALSE;

	return TRUE;
}

// 상대방과 가장 가까운 위치를 얻는다.
int gObjMonsterGetTargetPos(LPOBJECTSTRUCT lpObj)
{
	int tpx, tpy, mtx, mty;
	int searchp=0, sn=0;
	int searchcount=7;
	BYTE attr;
	BOOL result;

	// 0.96.40 (0x004053FE): only gives up when it does not move (m_MoveRange 0) AND is held by skill 51.
	// 0.78.02 gave up whenever m_MoveRange was 0.
	if( lpObj->m_MoveRange == 0 && lpObj->m_SkillHarden != 0 ) return FALSE;
	LPOBJECTSTRUCT lpTargetObj;

	if( !CHECK_LIMIT(lpObj->TargetNumber, MAX_OBJECT) ) return FALSE;

	lpTargetObj = (LPOBJECTSTRUCT)&gObj[lpObj->TargetNumber];

	if( lpTargetObj->Teleport )
	{
		return FALSE;
	}

	int vpn = gObjMonsterViewportIsCharacter(lpObj);
	if( vpn < 0 ) return FALSE;

	

	mtx = tpx = lpTargetObj->X;
	mty = tpy = lpTargetObj->Y;
	
	int dis;


	if( lpObj->m_AttackType >= 100 )
	{
		dis = lpObj->m_AttackRange+2;
	}
	else dis = lpObj->m_AttackRange;
	
	// 타겟 근처로 위치를 잡는다.
	if( lpObj->X < mtx ) tpx -= dis;
	if( lpObj->X > mtx ) tpx += dis;
	if( lpObj->Y < mty ) tpy -= dis;
	if( lpObj->Y > mty ) tpy += dis;

	searchp = GetPathPacketDirPos(lpTargetObj->X-tpx, lpTargetObj->Y-tpy)*2;
	if( MapC[lpObj->MapNumber].GetStandAttr( tpx, tpy) == FALSE )	// 갈수 없다면.
	{
		while(searchcount--)
		{
			mtx = lpTargetObj->X+RoadPathTable[searchp];
			mty = lpTargetObj->Y+RoadPathTable[searchp+1];
			
			//  자리가 비어있으면..
			attr= MapC[lpObj->MapNumber].GetAttr(mtx, mty);
			result = gObjMonsterMoveCheck(lpObj, mtx, mty);

			if( lpObj->Class == 249 )
			{
				if( ((attr&0x02) != 0x02) && (result==TRUE) )
				{
					lpObj->MTX = mtx;
					lpObj->MTY = mty;
					return TRUE;
				}
			}
			else
			{
				if(    ((attr&0x01) != 0x01) 
					&& ((attr&0x02) != 0x02) 
					&& ((attr&0x04) != 0x04) 
					&& ((attr&0x08) != 0x08) 
					&& (result==TRUE) )
				{
					lpObj->MTX = mtx;
					lpObj->MTY = mty;
					return TRUE;
				}
			}
			searchp += 2;

			if( searchp > 15 ) searchp = 0;
		}		
		return FALSE;
	}
	else
	{
		attr= MapC[lpObj->MapNumber].GetAttr(tpx, tpy);
		result = gObjMonsterMoveCheck(lpObj, mtx, mty);
		if( lpObj->Class == 249 )
		{
			if( ((attr&0x02) != 0x02) && (result==TRUE) ) 
			{
				lpObj->MTX = tpx;
				lpObj->MTY = tpy;
				return TRUE;
			}

		}
		else
		{
			if( ((attr&0x01) != 0x01) && 
				((attr&0x02) != 0x02) &&
				((attr&0x04) != 0x04) &&
				((attr&0x08) != 0x08) && 
				(result==TRUE) ) // 안전지대와 못 가는길이면..
			{
				lpObj->MTX = tpx;
				lpObj->MTY = tpy;
				return TRUE;
			}
		}
	}
	return FALSE;
}


// 상대에 가장 가까운 위치를 얻는다.
int gObjGetTargetPos(LPOBJECTSTRUCT lpObj, int sx, int sy, int & tx, int & ty)
{
	int tpx, tpy, mtx, mty;
	int searchp=0, sn=0;
	int searchcount=7;
	BYTE attr;
	//BOOL result;
	
	mtx = tpx = sx;
	mty = tpy = sy;
	
	int dis;

	// 공격 형태가 100을 넘으면.. 공격길이를 2배로..
	if( lpObj->m_AttackType >= 100 )
	{
		dis = lpObj->m_AttackRange+2;
	}
	else dis = lpObj->m_AttackRange;
	
	// 타겟 근처로 위치를 잡는다.
	if( lpObj->X < mtx ) tpx -= dis;
	if( lpObj->X > mtx ) tpx += dis;
	if( lpObj->Y < mty ) tpy -= dis;
	if( lpObj->Y > mty ) tpy += dis;

	searchp = GetPathPacketDirPos(sx-tpx, sy-tpy)*2;
	if( MapC[lpObj->MapNumber].GetStandAttr( tpx, tpy) == FALSE )	// 갈수 없다면.
	{
		while(searchcount--)
		{
			mtx = sx+RoadPathTable[searchp];
			mty = sy+RoadPathTable[searchp+1];
			
			//  자리가 비어있으면..
			attr= MapC[lpObj->MapNumber].GetAttr(mtx, mty);
			//result = gObjMonsterMoveCheck(lpObj, mtx, mty);

			/*if( lpObj->Class == 249 )
			{
				if( ((attr&0x02) != 0x02) && (result==TRUE) )
				{
					lpObj->MTX = mtx;
					lpObj->MTY = mty;
					return TRUE;
				}
			}
			else
			{*/
				if(    ((attr&0x01) != 0x01) 
					&& ((attr&0x02) != 0x02) 
					&& ((attr&0x04) != 0x04) 
					&& ((attr&0x08) != 0x08)) 
					//&& (result==TRUE) )
				{
					tx = mtx;
					ty = mty;
					return TRUE;
				}
			//}
			searchp += 2;

			if( searchp > 15 ) searchp = 0;
		}		
		return FALSE;
	}
	else
	{
		attr= MapC[lpObj->MapNumber].GetAttr(tpx, tpy);
		//result = gObjMonsterMoveCheck(lpObj, mtx, mty);
		/*if( lpObj->Class == 249 )
		{
			if( ((attr&0x02) != 0x02) && (result==TRUE) ) 
			{
				lpObj->MTX = tpx;
				lpObj->MTY = tpy;
				return TRUE;
			}

		}
		else
		{*/
		if( lpObj->m_Attribute>= 100 )
		{
			if(	((attr&0x02) != 0x02) &&
				((attr&0x04) != 0x04) &&
				((attr&0x08) != 0x08) )
				//(result==TRUE) ) // 안전지대와 못 가는길이면..
			{
				tx = tpx;
				ty = tpy;
				return TRUE;
			}
		}
		else
		{
			if( ((attr&0x01) != 0x01) && 
				((attr&0x02) != 0x02) &&
				((attr&0x04) != 0x04) &&
				((attr&0x08) != 0x08) )
				//(result==TRUE) ) // 안전지대와 못 가는길이면..
			{
				tx = tpx;
				ty = tpy;
				return TRUE;
			}
		}
	}
	return FALSE;
}

// 몬스터의 공격 대상을 나의 적으로 세팅한다.
int gObjCallMonsterSetEnemy(LPOBJECTSTRUCT lpObj, int Target)
{
	if( lpObj->Type != OBJTYPE_CHARACTER ) return -1;	
	LPOBJECTSTRUCT lpCallObj;

	lpCallObj = (LPOBJECTSTRUCT)&gObj[lpObj->m_RecallMon];

	if( lpCallObj->TargetNumber >= 0 ) return -1;

	if( lpCallObj->TargetNumber != Target )
	{
	//if( lpCallObj->TargetNumber = 0 )
		lpCallObj->TargetNumber = Target;
		//LogAdd("주인 공격 몬스터 세팅 %d", Target);
		lpCallObj->m_ActState.EmotionCount = 30;
		lpCallObj->m_ActState.Emotion = 1;
	}
	return -1;
}

int gObjMonsterSearchEnemy(LPOBJECTSTRUCT lpObj, BYTE objtype)
{
	int n;
	int tx, ty;
	int dis;
	int mindis=lpObj->m_ViewRange;
	int searchtarget=-1;
	int tObjNum;
	int count=3;
	int t1, t2;

	t1 = objtype;//&OBJTYPE_CHARACTER;
	t2 = objtype;//&OBJTYPE_MONSTER;

	for( n=0; n<MAX_MONVIEWPORTOBJECT; n++)
	{
		tObjNum = lpObj->VpPlayer2[n].number;
		if( tObjNum >= 0 )
		{
			if( (gObj[tObjNum].Type == t1 ||
				gObj[tObjNum].Type == t2 ) &&
				gObj[tObjNum].Live)	// 유저가 할당되어 있다면..
			{
				if( (gObj[tObjNum].Class >= 100 && gObj[tObjNum].Class < 110) ||
					(gObj[tObjNum].Type==OBJTYPE_MONSTER&&gObj[tObjNum].m_RecallMon>=0) )
				{
				}
				else
				{
				if( (gObj[tObjNum].Authority&AUTHORITY_ADMIN) != AUTHORITY_ADMIN ) 
				{
				if( !gObj[tObjNum].Teleport )
				{
					tx = lpObj->X-gObj[tObjNum].X;
					ty = lpObj->Y-gObj[tObjNum].Y;
					
					dis = (int)sqrt((double)((tx*tx)+(ty*ty)));
					lpObj->VpPlayer2[n].dis = dis;
					//if( dis <= 3 )	// 최소 영역에 들어오고..
					{	// 다른 애들보다 가까이 있다면..
						if( dis < mindis ) 
						{					
							searchtarget = tObjNum;
							mindis = dis;
						}
					}
				}
				}
				}
			}
		}
	}

	return searchtarget;
}

int gObjGuardSearchEnemy(LPOBJECTSTRUCT lpObj)
{
	int n;
	int tx, ty;
	int dis;
	int mindis=lpObj->m_ViewRange;
	int searchtarget=-1;
	int tObjNum;
	BYTE attr;

	for( n=0; n<MAX_MONVIEWPORTOBJECT; n++)
	{
		tObjNum = lpObj->VpPlayer2[n].number;
		if( tObjNum >= 0 )
		{
			//if( gObj[tObjNum].Type == objtype && gObj[tObjNum].Live)	// 유저가 할당되어 있다면..
			//if( gObj[tObjNum].Live)	// 유저가 할당되어 있다면..
			if( (gObj[tObjNum].Type == OBJTYPE_CHARACTER&&
				gObj[tObjNum].m_PK_Level > PK_LEVEL_DEFAULT+1) )
			{
				attr= MapC[gObj[tObjNum].MapNumber].GetAttr(gObj[tObjNum].X, gObj[tObjNum].Y);

				if( (attr&0x01) != 0x01 )
				{
					tx = lpObj->X-gObj[tObjNum].X;
					ty = lpObj->Y-gObj[tObjNum].Y;
					
					dis = (int)sqrt((double)((tx*tx)+(ty*ty)));
					lpObj->VpPlayer2[n].dis = dis;
					//if( dis <= 3 )	// 최소 영역에 들어오고..
					{	// 다른 애들보다 가까이 있다면..
						if( dis < mindis ) {
							searchtarget = tObjNum;
							mindis = dis;
						}
					}
				}
			}
		}
	}
	return searchtarget;
}

void gObjMonsterStateProc(LPOBJECTSTRUCT lpObj, int aMsgCode, int aIndex)
{
	switch( aMsgCode )
	{
	case 0 :	// 공격당했다.
		if( lpObj->m_Attribute == 0 ) return;	// 공격당하기만 하는 캐릭터라면..
		
		if( gObj[aIndex].Live == 0 ||
			gObj[aIndex].m_State != OBJST_PLAYING ) return;	// 상대가 죽어있다면..

		if( lpObj->m_ActState.Emotion == 0 ) 
		{
			lpObj->m_ActState.Emotion = 1;
			lpObj->m_ActState.EmotionCount = 10;
		}
		else if( lpObj->m_ActState.Emotion == 1 ) 
		{
			lpObj->m_ActState.EmotionCount = 10;
		}
		if( !lpObj->m_ActState.Attack && lpObj->PathStartEnd == 0 )	// 공격중이아니면..
		{			
			if( CHECK_LIMIT(aIndex, MAX_OBJECT ) )
			{
				//int tuser = lpObj->TargetNumber;
				int map = gObj[aIndex].MapNumber;
				BYTE attr ;

				int dis = gObjCalDistance(lpObj, &gObj[aIndex]);
				int attackRange;

				if( lpObj->m_AttackType >= 100 )
				{
					attackRange = lpObj->m_AttackRange+2;
				}
				else attackRange = lpObj->m_AttackRange;

				if( dis <= attackRange )
				{
					if( gObj[aIndex].m_RecallMon >= 0 )
					{						
						if( lpObj->m_RecallMon )
						{
							// 소환몬스터일 경우 몬스터만 공격 가능
							if( gObj[aIndex].Type == OBJTYPE_MONSTER)
							{
								lpObj->TargetNumber = aIndex;	// 공격상대로 지정하고
							}
						}
						else
						{
							lpObj->TargetNumber = aIndex;	// 공격상대로 지정하고
						}
					}
					else {
						if( (rand()%3) == 0 )
						{
							
							if( lpObj->m_RecallMon )
							{
								// 소환몬스터일 경우 몬스터만 공격 가능
								if( gObj[aIndex].Type == OBJTYPE_MONSTER)
								{
									lpObj->TargetNumber = aIndex;	// 공격상대로 지정하고
								}
							}
							else
							{
								lpObj->TargetNumber = aIndex;	// 공격상대로 지정하고
							}
							
							
						}
					}
				}
				// 벽이 있다면 공격을 안한다.
				else 
				{
					BYTE wall=0;
					wall = MapC[map].CheckWall2(lpObj->X, lpObj->Y, gObj[aIndex].X, gObj[aIndex].Y);

					if( wall == 0x01 )
					{
						attr = MapC[map].GetAttr(gObj[aIndex].X, gObj[aIndex].Y);
						if( (attr&0x01) != 0x01)
						{
							if( lpObj->TargetNumber < 0 ) // 공격상대가 없다면..
							{
								lpObj->TargetNumber = aIndex;	// 공격상대로 지정하고
							}
						}
					}
					else if( wall == 0x02 ) // 캐릭터가 앞에 있으면..
					{
					}
					else {	// 벽이거나 중간에 막혀 있다면..
						//lpObj->TargetNumber = aIndex;	// 공격상대로 지정하고	
					}
				}
			}
		}
		else 
		{	// 공격중일때는 계속 공격한다.. 어떤 넘은 상대를 바꾼다..
			if( ((rand()%2) == 1) && lpObj->PathStartEnd == 0 )
			{
				int tuser = lpObj->TargetNumber;
				int map = gObj[tuser].MapNumber;
				// 벽이 있다면 공격을 안한다.

				int dis = gObjCalDistance(lpObj, &gObj[aIndex]);
				int attackRange;

				if( lpObj->m_AttackType >= 100 )
				{
					attackRange = lpObj->m_AttackRange+2;
				}
				else attackRange = lpObj->m_AttackRange;

				if( dis <= attackRange )
				{
					lpObj->m_ActState.Attack = 1;
					lpObj->TargetNumber = aIndex;	// 공격상대로 지정하고
				}
				else if( MapC[map].CheckWall2(lpObj->X, lpObj->Y, gObj[tuser].X, gObj[tuser].Y) == TRUE )
				{
					lpObj->m_ActState.Attack = 1;
					lpObj->TargetNumber = aIndex;	// 공격상대로 지정하고
				}
			}
			else 
			{
				int centerlife = (int)(lpObj->MaxLife);	
				centerlife >>= 1;	// maxlife/2
				if( lpObj->Life < centerlife )
				{
					if( lpObj->m_Attribute != 2 )	//
					{
						lpObj->m_ActState.Emotion = 2;	// 도망간다.
						lpObj->m_ActState.EmotionCount = 2;
					}
				}
			}
		}
		break;
	case 1 :	// 내가죽었다
		gObjMonsterDieGiveItem(lpObj, &gObj[aIndex]);
		lpObj->NextActionTime = 500;
		if( lpObj->m_RecallMon >= 0 )
		{
			gObjMonsterCallKill(lpObj->m_RecallMon);
		}
		break;
	case 2 :	// 강한 공격을 당했다. (뒤로 물러난다)
		// 0.96.40 (0x004061F0): in maps 11 to 16 nobody is pushed; outside them, class 131 does not
		// push classes 132 to 134.
		if( gObj[aIndex].Live )
		{
			if( !(gObj[aIndex].MapNumber >= 11 && gObj[aIndex].MapNumber <= 16) )
			{
				if( gObj[aIndex].Class == 131 && lpObj->Class >= 132 && lpObj->Class <= 134 )
				{
					return;
				}
				gObjBackSpring(lpObj, &gObj[aIndex]);
			}
		}
		break;
	case 3 :	// 공격 대상자가 죽었다..
		lpObj->TargetNumber = -1;
		lpObj->LastAttackerID = -1;	// 0.96.40 (0x004061F0)
		lpObj->m_ActState.Emotion = 0;
		lpObj->m_ActState.Attack = 0;
		lpObj->m_ActState.Move = 0;
		lpObj->NextActionTime = 1000;
		break;
	case 4 :	// 공격을 당해 잠시 머뭇거린다.
		lpObj->m_ActState.Emotion = 3;
		lpObj->m_ActState.EmotionCount = 1;
		break;
	case 5 :
		gObjMemFree(lpObj->m_Index);
		break;
	case 6 : 
		if( gObj[aIndex].Live )
			gObjBackSpring2(lpObj, &gObj[aIndex], 2);
		break;
	case 7 : 
		if( gObj[aIndex].Live )
			gObjBackSpring2(lpObj, &gObj[aIndex], 3);
		break;
	}
}

extern int gCheckGoal(int x, int y, int & ground);
extern BOOL gBattleSoccerScoreUpdate(int ground, int team);

void gObjMonsterProcess(LPOBJECTSTRUCT	lpObj)
{
	gObjMsgProc(lpObj);
	if( lpObj->Live == 0 ) return;

	if( (GetTickCount()-lpObj->CurActionTime) < (lpObj->NextActionTime+lpObj->DelayActionTime) ) return;
	lpObj->CurActionTime = GetTickCount();

	// 0.96.40 (0x00406B2A): in Blood Castle the gate (131) and the statue (132 to 134) do not act
	if( CHECK_BLOODCASTLE(lpObj->MapNumber) )
	{
		if( lpObj->Class == 131 ) return;
		if( CHECK_LIMIT(lpObj->Class-BC_SAINT_STATUE_1, 3) ) return;
	}
	
	// 0.96.40 (0x00406AC0): on maps 11 to 16 classes 131 to 134 (Blood Castle gate and statues)
	// do not act; the trap range goes up to 110.
	if( lpObj->MapNumber >= 11 && lpObj->MapNumber <= 16 )
	{
		if( lpObj->Class == 131 ) return;
		if( lpObj->Class >= 132 && lpObj->Class <= 134 ) return;
	}
	
	if( lpObj->Class >= 100 && lpObj->Class <= 110 )	// 트랩일때
	{
		gObjMonsterTrapAct(lpObj);
	}
	else if( lpObj->Class == 200 )
	{
		int ground;
		int team;
		team = gCheckGoal(lpObj->X, lpObj->Y, ground);
		if( team >= 0 )
		{
			gObjMonsterRegen(lpObj);
			gBattleSoccerScoreUpdate(ground, team);
			return;
		}
	}
	else 
	{
		gObjMonsterBaseAct(lpObj);
	}
	
	if( lpObj->m_Attribute == 100 )
	{
		if( lpObj->m_RecallMon >= 0 && lpObj->m_RecallMon < MAX_OBJECT )
		{
			LPOBJECTSTRUCT lpCallObj;
			int				CallMonMove=0;
			lpCallObj = &gObj[lpObj->m_RecallMon];
			
			if( lpObj->MapNumber != lpCallObj->MapNumber ) CallMonMove = 1;
			if( (gObjCalDistance(lpCallObj, lpObj)) > 14 ) CallMonMove = 1;
			
			if( CallMonMove == 1 ) 
			{
				gObjTeleportMagicUse(lpObj->m_Index, (BYTE)lpCallObj->X+1, (BYTE)lpCallObj->Y);
				lpObj->MapNumber = lpCallObj->MapNumber;
				//LogAdd("위치 이동 %d %d", lpCallObj->X+1, lpCallObj->Y);
				return;
			}			

		}
	}

	if( lpObj->m_ActState.Move )
	{
		if( PathFindMoveMsgSend(lpObj) == TRUE )
		{
			lpObj->m_ActState.Move = 0;			
		}
		lpObj->m_ActState.Move = 0;		
		/*if( (rand()%3)== 0 )
		{
			lpObj->TargetNumber = -1;
			lpObj->m_ActState.Emotion = 1;
			LogAdd("이동후 다른짓 하기..");
		}
		*/
	}
	else if( lpObj->m_ActState.Attack == 1 )
	{
		int AttackType = lpObj->m_AttackType;
		int MagicAttack=0;

		if( AttackType >= 100 )
		{
			if( (rand()%5) == 0 )	// 5 분의 1
			{
				AttackType -= 100;
				MagicAttack = 1;
			}
			else 
			{
				AttackType = 0;
			}
		}
		if( MagicAttack || lpObj->m_AttackType == 50 )
		{
			if( lpObj->TargetNumber >= 0 )
			{	
				// 0.96.40 (0x00406AC0): a target that left the game or is leaving is also dropped
				if( gObj[lpObj->TargetNumber].Connected < 3 || gObj[lpObj->TargetNumber].CloseCount != -1 )
				{
					lpObj->TargetNumber = -1;
					lpObj->m_ActState.Emotion = 0;
					lpObj->m_ActState.Attack = 0;
					lpObj->m_ActState.Move = 0;
					lpObj->NextActionTime = 1000;
				}
				else
				{
					if( !gObj[lpObj->TargetNumber].Live )
					{
						lpObj->TargetNumber = -1;
						lpObj->m_ActState.Emotion = 0;
						lpObj->m_ActState.Attack = 0;
						lpObj->m_ActState.Move = 0;
						lpObj->NextActionTime = 1000;
						//if( lpObj->m_Attribute == 100 )	LogAdd("상대가 죽었다.. 차분히 기다린다.");
					}
					else {
						if( !gObj[lpObj->TargetNumber].Teleport )
						{
							gObjMonsterMagicAttack(lpObj);
						}
					}
				}
			}
		}
		else
		{
			if( lpObj->TargetNumber >= 0 )
			{	
				// 0.96.40 (0x00406AC0): a target that left the game or is leaving is also dropped
				if( gObj[lpObj->TargetNumber].Connected < 3 || gObj[lpObj->TargetNumber].CloseCount != -1 )
				{
					lpObj->TargetNumber = -1;
					lpObj->m_ActState.Emotion = 0;
					lpObj->m_ActState.Attack = 0;
					lpObj->m_ActState.Move = 0;
					lpObj->NextActionTime = 1000;
				}
				else
				{
					if( !gObj[lpObj->TargetNumber].Live )
					{
						lpObj->TargetNumber = -1;
						lpObj->m_ActState.Emotion = 0;
						lpObj->m_ActState.Attack = 0;
						lpObj->m_ActState.Move = 0;
						lpObj->NextActionTime = 1000;
						//if( lpObj->m_Attribute == 100 )	LogAdd("상대가 죽었다.. 차분히 기다린다.");
					}
					else {
						if( !gObj[lpObj->TargetNumber].Teleport )
						{
							gObjMonsterAttack(lpObj, &gObj[lpObj->TargetNumber]);
						}
					}				
				}
			}
		}
		lpObj->m_ActState.Attack = 0;
	}
	else {
/*		if( lpObj->Class == 255 )
		{
			if( (rand()%1000) == 1 ) 
			{
				char sztemp[256];
				if( lpObj->VPCount > 5 )
				{
					wsprintf(sztemp,"어머 손님들 안녕하세요~");
				}
				else 
				{
					wsprintf(sztemp,"손님이 별로 없네~");
				}
				if( strlen(sztemp) ) ChatSend(lpObj, sztemp);
			}
		}*/
	}
}

void gObjMonsterMagicAttack(LPOBJECTSTRUCT lpObj)
{
	int tObjNum;
	int  count=0;
	PMSG_BEATTACK_COUNT	pCount;
	PMSG_BEATTACK		pAttack;
	BYTE AttackSendBuff[256];
	int  ASBOfs=0;
	PMSG_DURATION_MAGIC_RECV pDuration;
	
	pDuration.MagicNumber = 0;
	pDuration.Dir = 0;
	pDuration.X = (BYTE)lpObj->X;
	pDuration.Y = (BYTE)lpObj->Y;
	CGDurationMagicRecv(&pDuration, lpObj->m_Index);
		
	pCount.h.c = PMHC_BYTE;
	pCount.h.headcode = 0x1D;
	pCount.h.size = 0;
	pCount.MagicNumber = 0;
	pCount.Serial = 0;
	pCount.Count = 0;
	pCount.X = (BYTE)lpObj->X;
	pCount.Y = (BYTE)lpObj->Y;
	ASBOfs = sizeof( pCount );
	
	while(1)
	{
		if( lpObj->VpPlayer2[count].state )
		{
			if( lpObj->VpPlayer2[count].type == OBJTYPE_CHARACTER )
			{
				tObjNum = lpObj->VpPlayer2[count].number;
				if( tObjNum >= 0 )
				{
					// 0.96.40 (0x00407220): range 6 (was 3); class 77 targets everyone it sees
					if( lpObj->Class == 77 || gObjCalDistance( lpObj, &gObj[tObjNum]) < 6 )
					{
						pAttack.NumberH = HIBYTE(tObjNum);
						pAttack.NumberL = LOBYTE(tObjNum);
						memcpy( AttackSendBuff+ASBOfs, (char*)&pAttack, sizeof( pAttack ));
						ASBOfs += sizeof( pAttack );
						pCount.Count++;
					}
				}
			}
		}
		count++;
		if( count > MAX_MONVIEWPORTOBJECT-1 )
		{
			break;
		}
	}
	if( pCount.Count > 0 )
	{			
		pCount.h.size = ASBOfs;
		memcpy(AttackSendBuff, (char*)&pCount, sizeof(pCount));
		CGBeattackRecv(AttackSendBuff, lpObj->m_Index, 1);
	}
}

// 0.96.40 (0x004074D0): classes 89, 95, 112, 118, 124 and 130 always attack with magic, picking
// between the 1st and 2nd of the list; 66, 73 and 77 always with the 1st. The others, regular hit, or the magic
// at position 0 when the attack type is not 0.
void gObjMonsterAttack(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj )
{
	int AttackType = lpObj->m_AttackType;

	if( AttackType >= 100 ) AttackType = 0;

	if( lpObj->Class == 89 || lpObj->Class == 95 || lpObj->Class == 112 ||
		lpObj->Class == 118 || lpObj->Class == 124 || lpObj->Class == 130 )
	{
		PMSG_MAGICATTACK pAttackMsg;
		pAttackMsg.MagicNumber = (rand()%2)+1;
		pAttackMsg.NumberH = HIBYTE(lpObj->TargetNumber);
		pAttackMsg.NumberL = LOBYTE(lpObj->TargetNumber);
		pAttackMsg.Dis     = 0;
		CGMagicAttack(&pAttackMsg, lpObj->m_Index);
		return;
	}
	if( lpObj->Class == 66 || lpObj->Class == 73 || lpObj->Class == 77 )
	{
		PMSG_MAGICATTACK pAttackMsg;
		pAttackMsg.MagicNumber = 1;
		pAttackMsg.NumberH = HIBYTE(lpObj->TargetNumber);
		pAttackMsg.NumberL = LOBYTE(lpObj->TargetNumber);
		pAttackMsg.Dis     = 0;
		CGMagicAttack(&pAttackMsg, lpObj->m_Index);
		return;
	}

	switch(AttackType)
	{
	case 0 :	// 일반 공격
		{
		PMSG_ATTACK pAttackMsg;
		pAttackMsg.AttackAction = AT_ATTACK1;
		pAttackMsg.DirDis       = lpObj->Dir;
		pAttackMsg.NumberH		= HIBYTE(lpObj->TargetNumber);
		pAttackMsg.NumberL		= LOBYTE(lpObj->TargetNumber);
		CGAttack(&pAttackMsg, lpObj->m_Index);
		}
		break;
	default :
		{
		PMSG_MAGICATTACK pAttackMsg;
		pAttackMsg.MagicNumber = 0;//(BYTE)lpObj->m_AttackType;
		pAttackMsg.NumberH = HIBYTE(lpObj->TargetNumber);
		pAttackMsg.NumberL = LOBYTE(lpObj->TargetNumber);
		pAttackMsg.Dis     = 0;
		CGMagicAttack(&pAttackMsg, lpObj->m_Index);
		}
		break;
	}
}


/*void gObjMonsterGetTargetPos(LPOBJECTSTRUCT lpObj)
{
	int tpx, tpy, mtx, mty;
	int searchp=0;
	int searchcount=7;

	if( lpObj->TargetNumber < 0 ) return;

	int tObjNum = lpObj->VpPlayer[lpObj->TargetNumber].number;
	
	if( gObj[tObjNum].Live < 1 ) return;
	
	mtx = tpx = gObj[tObjNum].X;
	mty = tpy = gObj[tObjNum].Y;
	
	// 자신에게 가까운 위치를 잡는다.
	if( lpObj->X < mtx ) tpx = mtx-1;
	if( lpObj->X > mtx ) tpx = mtx+1;
	if( lpObj->Y < mty ) tpy = mty-1;
	if( lpObj->Y > mty ) tpy = mty+1;

	//searchp = GetPathPacketDirPos(gObj[tObjNum].X-tpx, gObj[tObjNum].Y-tpy)*2;

	while(searchcount--)
	{
		mtx = gObj[tObjNum].X+RoadPathTable[searchp];
		mty = gObj[tObjNum].Y+RoadPathTable[searchp+1];
		//  자리가 비어있으면..
		if( MapC[lpObj->MapNumber].GetStandAttr( mtx, mty) == FALSE )
		{
			//PathFindMoveMsgSend(lpObj, mtx, mty, gObj[tObjNum].X, gObj[tObjNum].Y);
			break;
		}
		searchp += 2;
		if( searchp > 15 ) searchp = 0;
	}
}
*/

// 이동하고자 하는곳까지의 이동패스를 찾아 이동했다면 이동 패킷을 만들어 보낸다.
BOOL PathFindMoveMsgSend(LPOBJECTSTRUCT lpObj)
{
	// 0.96.40 (0x004077D0): held by skill 51 does not send movement
	if( lpObj->m_SkillHarden != 0 ) return FALSE;

	PATH_t			path;
	
	
	PMSG_MOVE		pMove;
	pMove.h.c		 = PMHC_BYTE;
	pMove.h.headcode = 0x10;
	pMove.h.size     = sizeof( pMove );
	pMove.X          = (BYTE)lpObj->X;
	pMove.Y			 = (BYTE)lpObj->Y;
		
	BYTE bPath[MAX_PATHDIR];
		
	if( MapC[lpObj->MapNumber].PathFinding2(lpObj->X, lpObj->Y, lpObj->MTX, lpObj->MTY, &path) == TRUE)
	{
		int tx, ty, sx, sy;
		BYTE pos=0;
		
		memset(bPath, 0, MAX_PATHDIR);
		
		bPath[0] = (lpObj->Dir<<4)+((path.PathNum-1)&0x0F);
		
		sx = lpObj->X;
		sy = lpObj->Y;
		lpObj->PathX[0] = lpObj->X;
		lpObj->PathY[0] = lpObj->Y;
		lpObj->PathDir[0] = lpObj->Dir;
		for( int n=1; n<path.PathNum; n++)
		{
			tx = path.PathX[n];
			ty = path.PathY[n];

			pos = GetPathPacketDirPos( tx-sx, ty-sy);

			lpObj->PathX[n] = tx;
			lpObj->PathY[n] = ty;
			lpObj->PathDir[n] = pos;
			
			sx = tx;
			sy = ty;
			if( (n%2) == 1 ) {
				bPath[(n+1)/2] = pos<<4;
			}
			else bPath[(n+1)/2] |= pos;
		}
		//--------
		lpObj->Dir       = bPath[0]>>4;
		lpObj->PathCount = (bPath[0]&0x0f);
		lpObj->PathCur   = 1;
		lpObj->PathTime  = GetTickCount();
		//lpObj->X         = lpObj->MTX;
		//lpObj->Y         = lpObj->MTY;
		
		//AttackDir = lpObj->Dir;//GetPathPacketDirPos( rtx-sx, rty-sy);
		bPath[0] &= 0x0F;
		bPath[0] |= pos<<4;

		memcpy(pMove.Path, bPath, MAX_PATHDIR);
		
		if( lpObj->PathCount > 0 )
		{
			MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
			MapC[lpObj->MapNumber].SetStandAttr(sx, sy);
			lpObj->m_OldX = sx;
			lpObj->m_OldY = sy;
		}
		PMoveProc(&pMove, lpObj->m_Index);
		//vChatSend(lpObj, "이동시작 %d / %d  -> %d / %d", lpObj->X, lpObj->Y, lpObj->MTX, lpObj->MTY);
		return TRUE;
	}
	return FALSE;
}


// 몬스터가 다른곳으로 이동해 본다.
void gObjMonsterMoveAction(LPOBJECTSTRUCT lpObj)
{
	// 0.96.40 (0x00407C90): held by skill 51 (m_SkillHarden) does not move; guard 247 moves like 249.
	if( lpObj->m_SkillHarden != 0 ) return;

	int maxmoverange = (lpObj->m_MoveRange*2)+1;
	int searchc=10;
	BYTE tpx, tpy;
	lpObj->NextActionTime = 1000;
				
	while(searchc--)
	{
		__try
		{
			tpx = (lpObj->X-lpObj-> m_MoveRange)+(rand()%maxmoverange);
			tpy = (lpObj->Y-lpObj->m_MoveRange)+(rand()%maxmoverange);		
		}
		__except( maxmoverange = 1, EXCEPTION_EXECUTE_HANDLER )
		{
		}
		
		// 너무 멀리 가지 않았나?? 체크
		BOOL mchk = gObjMonsterMoveCheck(lpObj, tpx, tpy);
		/*if( mchk == FALSE )
		{
			tpx = lpObj->StartX;
			tpy = lpObj->StartY;
			mchk = TRUE;
		}*/
		BYTE attr = MapC[lpObj->MapNumber].GetAttr(tpx, tpy);
		// 경비병일땐 안전지대도 갈수 있다.
		if( (lpObj->Class == 249 || lpObj->Class == 247) && mchk )
		{
			if( ((attr&0x02)!=0x02) )
			{
				lpObj->MTX = tpx;
				lpObj->MTY = tpy;
				lpObj->m_ActState.Move = 1;
				lpObj->NextActionTime = 3000;
				break;
			}
		}
		else 
		{
			if( ((attr&0x01)!=0x01) && 
				((attr&0x02)!=0x02) && 
				((attr&0x04)!=0x04) && 
				((attr&0x08)!=0x08) && 
				mchk )
			{
				lpObj->TargetNumber       = -1;
				lpObj->m_ActState.Attack  = 0;
				lpObj->NextActionTime     = 500;
				lpObj->m_ActState.Emotion = 0;
				lpObj->MTX = tpx;
				lpObj->MTY = tpy;
				lpObj->m_ActState.Move = 1;
				//lpObj->NextActionTime = 1000;
				break;
			}			
		}
	}
}

void gObjMonsterBaseAct(LPOBJECTSTRUCT lpObj)
{
	LPOBJECTSTRUCT lpTargetObj=NULL;

	if( lpObj->TargetNumber >= 0 )
		lpTargetObj = (LPOBJECTSTRUCT)&gObj[lpObj->TargetNumber];
	else lpObj->m_ActState.Emotion = 0; 
	
	if( lpObj->m_ActState.Emotion == 0 )	// 보통..
	{
		if( lpObj->m_Attribute != 0 )	//
		{
			if( lpObj->m_ActState.Attack )	// 이전에 공격중 이었다면..
			{
				lpObj->m_ActState.Attack = 0;
				lpObj->TargetNumber = -1;
				lpObj->NextActionTime = 500;
				//if( lpObj->m_Attribute == 100 )	LogAdd("공격중 이었다면 잠깐 쉰다.");
			}
			
			int actcode1 = (rand()%2);

			if( lpObj->m_Attribute == 100 )
			{
				actcode1 = 1;
			}

			// 잠깐 쉬고.. 
			if( actcode1 == 0 )
			{
				//if( lpObj->m_Attribute == 100 )	LogAdd("잠깐 쉰다.");
				lpObj->m_ActState.Rest = 1;
				lpObj->NextActionTime = 500;
				//lpObj->NextActionTime = 1;
			}
			// 다른곳으로 이동 해 본다.
			else if( lpObj->m_MoveRange>0 && lpObj->m_SkillHarden == 0 )	// 0.96.40 (0x00407FD0)
			{
				if( lpObj->m_Attribute != 100 )
				{
					gObjMonsterMoveAction(lpObj);
				} 
				else
				{
					int tx=0, ty=0;
					if( lpObj->m_RecallMon >= 0 )
					{
						LPOBJECTSTRUCT lpRecallObj;						
						if( gObj[lpObj->m_RecallMon].Connected > 2 )
						{
							lpRecallObj = &gObj[lpObj->m_RecallMon];
							if( !lpRecallObj->m_Rest )
							{
								if( gObjGetTargetPos(lpObj, lpRecallObj->X, lpRecallObj->Y, tx, ty)==TRUE)
								{
									lpObj->MTX = tx;
									lpObj->MTY = ty;
									lpObj->m_ActState.Move = 1;
									lpObj->NextActionTime = 1000;
									//if( lpObj->m_Attribute == 100 )	LogAdd("주인 곁으로 이동해본다.");
									//lpObj->NextActionTime = 0;
								}
							}
						}
						//gObjMonsterMoveRegen(gObj[lpObj->m_RecallMon].X, gObj[lpObj->m_RecallMon].Y, lpObj);
					}
				}
			}

			// 적을 찾아다닌다.
			// 0.96.40 (0x00407FD0): the crossbow guard (247) also only seeks PKs. With only 249, 247
			// hunted any player, like a common monster.
			if( lpObj->Class == 249 || lpObj->Class == 247 )
			{
				// 수호길드 모집안내.. 행사 안내 
				if( gEvent1 )
				{
					if( (rand()%30) == 0 )
					{
						if( lpObj->m_PK_Count == 0 )
						{
							ChatSend(lpObj, "하트 아이템을 상점에 주세요. 푸짐한 경품 이벤트 중");
							lpObj->m_PK_Count = 0;
						}
					}
				}

				lpObj->TargetNumber = gObjGuardSearchEnemy(lpObj);
				
				if( lpObj->TargetNumber >= 0 )
				{
					if( gObj[lpObj->TargetNumber].Class >= 248 )
					{
						lpObj->TargetNumber = -1;
					}
				}
			}
			else 
			{
				if( lpObj->m_Attribute == MON_ATTR_100 )
				{
					//lpObj->TargetNumber = gObjCallMonsterSetEnemy(lpObj);
					//if( lpObj->TargetNumber == -1 )
					//{
						lpObj->TargetNumber = gObjMonsterSearchEnemy(lpObj, OBJTYPE_MONSTER);
						if( lpObj->m_Attribute == 100 )	
						{
							//if( lpObj->TargetNumber>=0) LogAdd("적을 찾아 이동한다.");
						}

					//}
					//else LogAdd("주인 공격 몬스터 세팅 %d", lpObj->TargetNumber);

				}
				else lpObj->TargetNumber = gObjMonsterSearchEnemy(lpObj, OBJTYPE_CHARACTER);
			}
			
			// 적이 발견되면 열받아서 적을 향해 돌격~~
			if( lpObj->TargetNumber >= 0 )
			{
				lpObj->m_ActState.EmotionCount = 30;
				lpObj->m_ActState.Emotion = 1;
				//if( lpObj->m_Attribute == 100 )	LogAdd("적을 향해 돌격");
			}
		}
	}
	else if( lpObj->m_ActState.Emotion == 1 )	// 열받음..
	{		
		if( lpObj->m_ActState.EmotionCount > 0 ) lpObj->m_ActState.EmotionCount--;
		else {
			lpObj->m_ActState.Emotion = 0;
		}
		if( lpObj->TargetNumber >= 0 && lpObj->PathStartEnd == 0 )	// 공격 대상이 있으면..
		{
			// 0.96.40 (0x00407FD0): in maps 11 to 16, now and then the monster switches target to
			// whoever hit it last (LastAttackerID), or forgets who it was.
			if( lpObj->MapNumber >= 11 && lpObj->MapNumber <= 16 )
			{
				int iRand = rand()%10;
				if( iRand == 3 )
				{
					lpObj->LastAttackerID = -1;
				}
				if( iRand == 1 )
				{
					if( lpObj->LastAttackerID != -1 && lpObj->LastAttackerID != lpObj->TargetNumber )
					{
						if( gObj[lpObj->LastAttackerID].Connected > 2 &&
							lpObj->MapNumber == gObj[lpObj->LastAttackerID].MapNumber )
						{
							lpObj->TargetNumber = lpObj->LastAttackerID;
							lpTargetObj = &gObj[lpObj->LastAttackerID];
						}
					}
				}
			}

			int dis = gObjCalDistance(lpObj, lpTargetObj);
			
			int attackRange;
			if( lpObj->m_AttackType >= 100 )
			{
				attackRange = lpObj->m_AttackRange+2;
			}
			else attackRange = lpObj->m_AttackRange;

			//if( lpObj->m_Attribute == 100 )	LogAdd("공격대상 체크1 거리 : %d", dis);

			if(  dis <= attackRange )
			{			//lpObj->m_ActState.Attack = 1;
				int tuser = lpObj->TargetNumber;
				int map = gObj[tuser].MapNumber;
				BYTE attr ;
				if( MapC[map].CheckWall(lpObj->X, lpObj->Y, gObj[tuser].X, gObj[tuser].Y) == TRUE )
				{
					attr = MapC[map].GetAttr(gObj[tuser].X, gObj[tuser].Y);
					if( (attr&0x01) != 0x01)// 안전 속성이 아니면
					{
						lpObj->m_ActState.Attack = 1;
					}
					else {	// 안전 속성에 있다면.
						lpObj->TargetNumber = -1;
						lpObj->m_ActState.EmotionCount = 30;
						lpObj->m_ActState.Emotion = 1;					
					}
					lpObj->Dir = GetPathPacketDirPos( lpTargetObj->X-lpObj->X, lpTargetObj->Y-lpObj->Y);
					lpObj->NextActionTime = lpObj->m_AttackSpeed;
					if( lpObj->m_Attribute == 100 )	{
						//LogAdd("근처로 가서 공격한다. 다음 액선 시간 %d",lpObj->NextActionTime);
					}
				}
			}
			else 
			{
				if( gObjMonsterGetTargetPos(lpObj) == TRUE )
				{
					if( MapC[lpObj->MapNumber].CheckWall(lpObj->X, lpObj->Y, lpObj->MTX, lpObj->MTY) == TRUE )
					{
						lpObj->m_ActState.Move = 1;
						//lpObj->m_ActState.Attack = 1;
						lpObj->NextActionTime = 400;
						//lpObj->NextActionTime = 0;
						lpObj->Dir = GetPathPacketDirPos( lpTargetObj->X-lpObj->X, lpTargetObj->Y-lpObj->Y);
						//if( lpObj->m_Attribute == 100 )	LogAdd("몬스터 근처로 이동 %d",lpObj->NextActionTime);
					}
					else
					{
						gObjMonsterMoveAction(lpObj);
						lpObj->m_ActState.Emotion = 3;
						lpObj->m_ActState.EmotionCount = 10;
						//if( lpObj->m_Attribute == 100 )	LogAdd("몬스터 근처로 이동2 %d",lpObj->m_ActState.EmotionCount);
					}
				}
				else 
				{
					/*lpObj->TargetNumber = -1;
					lpObj->m_ActState.Attack = 0;
					lpObj->NextActionTime = 500;
					lpObj->m_ActState.Emotion = 3;
					lpObj->m_ActState.EmotionCount = 5;
					*/
					gObjMonsterMoveAction(lpObj);
					//if( lpObj->m_Attribute == 100 )	LogAdd("몬스터 근처로 이동3 %d",lpObj->m_ActState.EmotionCount);
				}
			}
		}
		else {			
		}
	}
	else if( lpObj->m_ActState.Emotion == 2 )	// 비열해졌다.
	{
		// 잠깐 도망가 본다.
		if( lpObj->m_ActState.EmotionCount > 0 ) lpObj->m_ActState.EmotionCount--;
		else {
			lpObj->m_ActState.Emotion = 0;
		}
		lpObj->m_ActState.Move = 1;
		lpObj->NextActionTime = 800;

		if( lpTargetObj!=NULL)
		{
			int tdir = GetPathPacketDirPos( lpTargetObj->X-lpObj->X, lpTargetObj->Y-lpObj->Y)*2;
			
			lpObj->MTX += RoadPathTable[tdir]*-3;	// 일단 도망간다.
			lpObj->MTY += RoadPathTable[tdir+1]*-3;
		}
		//if( lpObj->m_Attribute == 100 )	LogAdd("도망간다.");
	}
	else if( lpObj->m_ActState.Emotion == 3 )	// 잠시 데미지를 입어 지연을 준다.
	{
		if( lpObj->m_ActState.EmotionCount > 0 ) lpObj->m_ActState.EmotionCount--;
		else {
			lpObj->m_ActState.Emotion = 0;
		}
		lpObj->m_ActState.Move = 0;
		lpObj->m_ActState.Attack = 0;
		lpObj->NextActionTime = 400;
		//if( lpObj->m_Attribute == 100 )	LogAdd("데미지후 지연");
	}
}


// 트랩이 공격할때 적을 찾는다.
// 0.96.40 (0x00408BF0)
void gObjTrapAttackEnemySearchX(LPOBJECTSTRUCT lpObj, int count)
{
	int  tObjNum;

	lpObj->TargetNumber = -1;

	int pos = lpObj->X;
	int y   = lpObj->Y;
	for( int n=0; n<count; n++)
	{
		pos++;
		for( int i=0; i<MAX_MONVIEWPORTOBJECT; i++)
		{
			tObjNum = lpObj->VpPlayer2[i].number;
			if( tObjNum >= 0  )
			{
				if( gObj[tObjNum].Type == OBJTYPE_CHARACTER && gObj[tObjNum].Live )
				{
					if( (y == gObj[tObjNum].Y) && (pos == gObj[tObjNum].X) )
					{
						if( (gObj[tObjNum].Authority&AUTHORITY_ADMIN) != AUTHORITY_ADMIN ) 
						{
							lpObj->TargetNumber = tObjNum;
							return;	// 0.96.40: keeps the first one found
						}
					}
				}
			}
		}
	}
}

// 0.96.40 (0x00408D50)
void gObjTrapAttackEnemySearchY(LPOBJECTSTRUCT lpObj, int count)
{
	int  tObjNum;

	lpObj->TargetNumber = -1;

	int pos = lpObj->Y;
	int x   = lpObj->X;
	for( int n=0; n<count; n++)
	{
		pos--;
		for( int i=0; i<MAX_MONVIEWPORTOBJECT; i++)
		{
			tObjNum = lpObj->VpPlayer2[i].number;
			if( tObjNum >= 0) 
			{
				if( gObj[tObjNum].Type == OBJTYPE_CHARACTER && gObj[tObjNum].Live )
				{
					if( (pos == gObj[tObjNum].Y) && (x == gObj[tObjNum].X) )
					{
						if( (gObj[tObjNum].Authority&AUTHORITY_ADMIN) != AUTHORITY_ADMIN ) 
						{
							lpObj->TargetNumber = tObjNum;
							return;	// 0.96.40: keeps the first one found
						}
					}
				}
			}
		}
	}
}

// 0.96.40 (0x00408EB0): igual ao 0.78.02
void gObjTrapAttackEnemySearch(LPOBJECTSTRUCT lpObj)
{
	int  tObjNum;
	lpObj->TargetNumber = -1;
	for( int i=0; i<MAX_MONVIEWPORTOBJECT; i++)
	{
		tObjNum = lpObj->VpPlayer2[i].number;
		if( tObjNum >= 0 )
		{
			if( gObj[tObjNum].Type == OBJTYPE_CHARACTER && gObj[tObjNum].Live )
			{
				if( (lpObj->Y == gObj[tObjNum].Y) && (lpObj->X == gObj[tObjNum].X) )
				{
					if( (gObj[tObjNum].Authority&AUTHORITY_ADMIN) != AUTHORITY_ADMIN ) 
					{
						lpObj->TargetNumber = tObjNum;
						return;
					}
				}
			}
		}
	}	
}

void gObjMonsterTrapAct(LPOBJECTSTRUCT lpObj)
{
	if( lpObj->VPCount2 < 1 ) return;

	if( lpObj->m_AttackRange > 0 )
	{
		if( lpObj->Dir == 3 )
		{
			gObjTrapAttackEnemySearchX(lpObj, lpObj->m_AttackRange+1);
		}
		else if( lpObj->Dir == 1 )
		{
			gObjTrapAttackEnemySearchY(lpObj, lpObj->m_AttackRange+1);
		}
	}
	else gObjTrapAttackEnemySearch(lpObj);

	if( lpObj->TargetNumber >= 0 ) {
		lpObj->m_ActState.Attack = 1;
		lpObj->NextActionTime = lpObj->m_AttackSpeed;	// 공격후는 시간을 좀더 지연시킴
	}
	else lpObj->NextActionTime = lpObj->m_MoveSpeed;	// 공격을 안할때는 빨리 체킹하기 위해.. movespeed 를 사용..
}

//----------------------------------------------------------------------------
// 0.96.40 (0x00409100, BoxExcOptionRand in Ghidra; name from S5.4): excellent option rolled for an item dropped by a monster. One of the 6 bits;
// if bit 1 (0x02) comes out, half of the time it rolls again; 1 time in 4 it gets a second bit.
//----------------------------------------------------------------------------
BYTE NewOptionRand(int level)
{
	BYTE NOption = 0;

	NOption = 1<<(rand()%6);

	if( (NOption&0x02) != 0 )
	{
		if( (rand()%2) != 0 )
		{
			NOption = 1<<(rand()%6);
		}
	}

	if( (rand()%4) == 0 )
	{
		NOption |= 1<<(rand()%6);
	}
	return NOption;
}

//----------------------------------------------------------------------------
// 0.96.40 (0x004093F0): in Devil Square (map 9) these items skip the 1-in-10 cut:
// set pieces 17, 18 and 19 (groups 7 to 11), swords 0/17 and 0/18, orbs 12/12 to 12/19 (except
// 12/15), bow 4/17 and staff 5/9.
//----------------------------------------------------------------------------
BOOL IsCanNotItemDtopInDevilSquare(int ItemType)
{
	int checkitemtype  = ItemType/MAX_ITEM_INDEX;
	int checkitemindex = ItemType%MAX_ITEM_INDEX;

	if( checkitemtype >= 7 && checkitemtype <= 11 )
	{
		if( checkitemindex == 17 || checkitemindex == 18 || checkitemindex == 19 ) return FALSE;
	}
	else if( checkitemtype == 0 )
	{
		if( checkitemindex == 17 || checkitemindex == 18 ) return FALSE;
	}
	else if( checkitemtype == 12 )
	{
		if( checkitemindex == 12 || checkitemindex == 13 || checkitemindex == 14 || checkitemindex == 16 ||
			checkitemindex == 17 || checkitemindex == 18 || checkitemindex == 19 ) return FALSE;
	}
	else if( ItemType == MAKE_ITEMNUM(4,17) || ItemType == MAKE_ITEMNUM(5,9) )
	{
		return FALSE;
	}
	return TRUE;
}

//----------------------------------------------------------------------------
// 0.96.40 (0x0040A670, name from S5.4): event drops, tested before the common drop. Each event
// drops a 14/11 box of its own level (durability 255); Blood Castle drops the 14/21 stone
// and the two entry items, 13/16 and 13/17 (durability 128). Returns TRUE if it dropped.
// The binary is called with (lpObj, lpTargetObj), but only uses lpObj.
//----------------------------------------------------------------------------
static int gEventBloodCastleItemLevel(int MonsterLevel)
{
	if( MonsterLevel < 32 ) return 1;
	if( MonsterLevel < 45 ) return 2;
	if( MonsterLevel < 57 ) return 3;
	if( MonsterLevel < 68 ) return 4;
	if( MonsterLevel < 76 ) return 5;
	return 6;
}

BOOL gEventMonsterItemDrop(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj)
{
	int type, level, x, y;
	float dur=0;
	int Option1 = 0;
	int Option2 = 0;
	int Option3 = 0;

	// Fireworks (box level 2): map up to 7, whoever dealt the most damage as a party, monster of level 17 or more.
	// The binary does not have the gLanguage == 0 branch of S5.4.
	if( gFireCrackerEvent && lpObj->MapNumber <= 7 )
	{
		int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
		if( MaxHitUser != -1 )
		{
			int partycount = gParty.GetPartyCount(gObj[MaxHitUser].PartyNumber);
			if( partycount > 0 )
			{
				LPMONSTER_ATTRIBUTE lpattr = gMAttr.GetAttr(lpObj->Class);
				if( lpattr && lpattr->m_Level >= 17 )
				{
					if( (rand()%10000) < gFireCrackerDropRate )
					{
						dur  = 255;
						x    = lpObj->X;
						y    = lpObj->Y;
						level= 2;
						type = ItemGetNumberMake(14, 11);
						ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);
						return TRUE;
					}
				}
			}
		}
	}

	// Christmas Star (box level 1): only in Devias
	if( gXMasEvent && lpObj->MapNumber == 2 )
	{
		if( (rand()%10000) < g_XMasEvent_StarOfXMasDropRate )
		{
			dur  = 255;
			x    = lpObj->X;
			y    = lpObj->Y;
			level= 1;
			type = ItemGetNumberMake(14, 11);
			int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
			ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);
			return TRUE;
		}
	}

	// Heart of love (box level 3)
	if( gHeartOfLoveEvent )
	{
		if( gLanguage == 2 )
		{
			LPMONSTER_ATTRIBUTE lpattr = gMAttr.GetAttr(lpObj->Class);
			if( lpattr && lpattr->m_Level >= 15 )
			{
				if( (rand()%10000) < gHeartOfLoveDropRate )
				{
					dur  = 255;
					x    = lpObj->X;
					y    = lpObj->Y;
					level= 3;
					type = ItemGetNumberMake(14, 11);
					int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
					ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);
					return TRUE;
				}
			}
		}
		else if( lpObj->MapNumber < 7 )
		{
			LPMONSTER_ATTRIBUTE lpattr = gMAttr.GetAttr(lpObj->Class);
			if( lpattr && lpattr->m_Level >= 17 )
			{
				if( (rand()%10000) < gHeartOfLoveDropRate )
				{
					dur  = 255;
					x    = lpObj->X;
					y    = lpObj->Y;
					level= 3;
					type = ItemGetNumberMake(14, 11);
					int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
					ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);
					return TRUE;
				}
			}
		}
	}

	// Medals: silver (level 5) on maps 1 and 2, gold (level 6) on maps 4, 7 and 8
	if( gMedalEvent )
	{
		if( lpObj->MapNumber == 1 || lpObj->MapNumber == 2 )
		{
			if( (rand()%10000) < gSilverMedalDropRate )
			{
				dur  = 255;
				x    = lpObj->X;
				y    = lpObj->Y;
				level= 5;
				type = ItemGetNumberMake(14, 11);
				int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
				ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);
				return TRUE;
			}
		}
		else if( lpObj->MapNumber == 4 || lpObj->MapNumber == 7 || lpObj->MapNumber == 8 )
		{
			if( (rand()%10000) < gGoldMedalDropRate )
			{
				dur  = 255;
				x    = lpObj->X;
				y    = lpObj->Y;
				level= 6;
				type = ItemGetNumberMake(14, 11);
				int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
				ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);
				return TRUE;
			}
		}
	}

	// Gold box of the chip event (level 7)
	if( gEventChipEvent )
	{
		if( (rand()%10000) < gBoxOfGoldDropRate )
		{
			dur  = 255;
			x    = lpObj->X;
			y    = lpObj->Y;
			level= 7;
			type = ItemGetNumberMake(14, 11);
			int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
			ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);
			return TRUE;
		}
	}

	// Blood Castle: items drop outside maps 11 to 16
	if( g_bBloodCastle )
	{
		if( !(lpObj->MapNumber >= 11 && lpObj->MapNumber <= 16) )
		{
			if( g_bStoneItemDrop )
			{
				if( (rand()%10000) < g_iStoneDropRate )
				{
					dur  = 128;
					x    = lpObj->X;
					y    = lpObj->Y;
					level= 1;
					type = ItemGetNumberMake(14, 21);
					int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
					ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);
					return TRUE;
				}
			}

			if( (rand()%10000) < g_iAngelKingsPaperDropRate )
			{
				dur  = 128;
				x    = lpObj->X;
				y    = lpObj->Y;
				level= gEventBloodCastleItemLevel(lpObj->Level);
				type = ItemGetNumberMake(13, 16);
				int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
				ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);
				return TRUE;
			}

			if( (rand()%10000) < g_iBloodBoneDropRate )
			{
				dur  = 128;
				x    = lpObj->X;
				y    = lpObj->Y;
				level= gEventBloodCastleItemLevel(lpObj->Level);
				type = ItemGetNumberMake(13, 17);
				int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
				ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);
				return TRUE;
			}
		}
	}
	return FALSE;
}

//----------------------------------------------------------------------------
// 0.96.40 (0x004094E0): what the monster drops on death. The common drop comes from the monster's
// level list (CMonsterItemMng); 1 in 120, tries an excellent from the monster's warehouse list
// (gObjGiveItemWarehouseSearch). The item comes out reserved for whoever dealt the most damage.
// Before the common drop come gEventMonsterItemDrop (0x0040A670) and CQuestInfo::MonsterItemDrop
// (0x0043D6F0); if one of them drops an item, the common drop (and zen) does not run.
//----------------------------------------------------------------------------
void gObjMonsterDieGiveItem(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj)
{
	int type, level, x, y;
	float dur=0;
	int Option1 = 0;
	int Option2 = 0;
	int Option3 = 0;
	BYTE NOption = 0;
	BOOL item_drop = FALSE;
	int n;
	CItem * DropItem = NULL;

	if( lpObj->Class == 249 || lpTargetObj->Class == 249 ||
		lpObj->Class == 247 || lpTargetObj->Class == 247 ) return;

	if( lpObj->m_RecallMon >= 0 ) // 소환 몬스터는 아이템이나 돈을 떨구지 않는다.
	{
		return;
	}

	if( lpObj->Class == 131 ) return;
	if( lpObj->Class >= 132 && lpObj->Class <= 134 ) return;

	int itemrate=lpObj->m_ItemRate;
	int moneyrate=lpObj->m_MoneyRate;

	if( itemrate < 1 ) itemrate = 1;
	if( moneyrate < 1 ) moneyrate = 1;

	if( lpObj->Class == 44 )	// 환수 드래곤 일 경우
	{
		dur  = 255;
		x    = lpObj->X;
		y    = lpObj->Y;
		level= 0;
		if( (rand()%4) > 0 )
		{
			for( n=0; n<4; n++)
			{
				int mx, my;
				mx   = lpObj->X-2;
				my   = lpObj->Y-2;
				mx  += rand()%3;
				my  += rand()%3;
				MapC[lpObj->MapNumber].MoneyItemDrop(10000, mx ,my);
			}
			return;
		}
		if( (rand()%3) < 2 )
		{
			int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
			type = ItemGetNumberMake(14, 13);
			ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);
			return;
		}
		else
		{
			int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
			type = ItemGetNumberMake(14, 14);
			ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);
			return;
		}
	}
	else if( lpObj->Class == 43 || lpObj->Class == 53 )	// 43: level 0; 53: level 9
	{
		dur  = 255;
		x    = lpObj->X;
		y    = lpObj->Y;
		level= ( lpObj->Class == 53 ) ? 9 : 0;
		type = ItemGetNumberMake(14, 11);
		int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
		ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);
		return;
	}
	else if( lpObj->Class == 55 )
	{
		if( AttackEvent55BagOpen(lpObj) == TRUE ) return;
		itemrate = 1;
	}
	else if( lpObj->Class == 78 || lpObj->Class == 79 || lpObj->Class == 80 || lpObj->Class == 82 )
	{
		// golden: box 14/11 level 8, 10, 11 and 12
		int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
		dur  = 255;
		x    = lpObj->X;
		y    = lpObj->Y;
		if( lpObj->Class == 78 )		level = 8;
		else if( lpObj->Class == 79 )	level = 10;
		else if( lpObj->Class == 80 )	level = 11;
		else							level = 12;
		type = ItemGetNumberMake(14, 11);
		ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);
		return;
	}

	if( gEventMonsterItemDrop(lpObj, lpTargetObj) ) return;
	if( g_QuestInfo.MonsterItemDrop(lpObj) ) return;

	int ExtDropPer = rand()%120;

	if( ExtDropPer == 1 )
	{
		// excellent: from the monster's chest list
		int count = lpObj->WarehouseCount;
		if( count < 1 || count > MAX_WAREHOUSEITEMS-1 ) return;

		DropItem = &lpObj->pWarehouse[rand()%count];

		BOOL bSecondClassItem = FALSE;
		for( n=0; n<MAX_CLASSTYPE; n++)
		{
			if( DropItem->m_RequireClass[n] > 1 )
			{
				bSecondClassItem = TRUE;
				break;
			}
		}
		if( bSecondClassItem )
		{
			ExtDropPer = rand()%100;
		}
		if( ExtDropPer != 0 )
		{
			if( (rand()%itemrate) < gItemDropPer )
			{
				item_drop = TRUE;
			}
		}
	}
	else
	{
		if( (rand()%itemrate) < gItemDropPer )
		{
			DropItem = g_MonsterItemMng.GetItem(lpObj->Level);
			if( DropItem == NULL )	item_drop = FALSE;
			else					item_drop = TRUE;
		}
	}

	if( item_drop )
	{
		if( DropItem->IsItem() == FALSE )
		{
			item_drop = FALSE;
		}
		if( lpObj->MapNumber == 9 )
		{
			if( IsCanNotItemDtopInDevilSquare(DropItem->m_Type) == FALSE )
			{
				if( (rand()%10) != 0 )
				{
					item_drop = FALSE;
				}
			}
		}
	}

	if( item_drop )
	{
		type = DropItem->m_Type;
		level= DropItem->m_Level;
		dur  = DropItem->m_Durability;
		x    = lpObj->X;
		y    = lpObj->Y;

		int option1rand, option2rand, option3rand, optionc;

		if( ExtDropPer == 1 )
		{
			option1rand = 100;
			option2rand = 1;
			option3rand = rand()%100;
			optionc     = rand()%3;
			NOption     = NewOptionRand(lpObj->Level);
			level       = 0;
		}
		else
		{
			option1rand = 6;
			option2rand = 4;
			option3rand = rand()%100;
			optionc     = rand()%3;
			NOption     = 0;
		}

		if((rand()%100) < option1rand ) Option1 = 1;
		if((rand()%100) < option2rand ) Option2 = 1;

		switch( optionc )
		{
		case 0 :
			if( option3rand < 4 ) Option3 = 3;
			break;
		case 1 :
			if( option3rand < 8 ) Option3 = 2;
			break;
		case 2 :
			if( option3rand < 12 ) Option3 = 1;
			break;
		}

		if( lpObj->Class == 43  )
		{
			Option1 = DropItem->m_Option1;
			Option2 = DropItem->m_Option2;
			Option3 = DropItem->m_Option3;
		}

		if( type == MAKE_ITEMNUM(12,15) ||
		    type == MAKE_ITEMNUM(14,13) ||
            type == MAKE_ITEMNUM(14,14) ||
            type == MAKE_ITEMNUM(14,16) )
		{
			Option1 = 0;
			Option2 = 0;
			Option3 = 0;
			NOption = 0;
		}

		int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
		if( DropItem->m_serial )
		{
			ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser, NOption);
		}
		else
		{
			MapC[lpObj->MapNumber].MonsterItemDrop(type, level, dur, x, y, Option1, Option2, Option3, NOption, MaxHitUser);
		}
	}
	else
	{
		if( lpObj->Money < 1 ) return;

		if( (rand()%moneyrate) < 10 )
		{
			x    = lpObj->X;
			y    = lpObj->Y;

			// 0.96.40 (0x0040A068): zen grows with the killer's excellent option, plus 7
			float money = (float)lpObj->Money;
			money += (money/100)*lpTargetObj->MonsterDieGetMoney;
			money += 7;

			if( lpObj->MapNumber == 9 )
			{
				int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
				if( MaxHitUser >= 0 )	// the binary does not check
				{
					gObj[MaxHitUser].m_nEventMoney += (int)money;
				}
			}
			else
			{
				MapC[lpObj->MapNumber].MoneyItemDrop((int)money, x ,y);
			}
		}
	}

	if( lpObj->Money < 1 ) return;
	if( lpObj->MapNumber == 9 ) return;

	if( (rand()%400) == 1 )
	{
		for( n=0; n<4; n++)
		{
			int mx, my;
			mx   = lpObj->X-2;
			my   = lpObj->Y-2;
			mx  += rand()%3;
			my  += rand()%3;
			MapC[lpObj->MapNumber].MoneyItemDrop(lpObj->Money, mx ,my);
		}
	}
	if( gEvent1ItemDropTodayPercent > 0 )
	{
		if( (rand()%gEvent1ItemDropTodayPercent) == 0 )
		{
			if( gEvent1ItemDropTodayCount < gEvent1ItemDropTodayMax )
			{
				gEvent1ItemDropTodayCount++;
				type = ItemGetNumberMake(14, 12);

				dur		= 0;
				x		= lpObj->X;
				y		= lpObj->Y;
				level	= 1;
				ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, 0, 0, 0);
				LoveHeartCreateSend();
			}
		}
	}
}
