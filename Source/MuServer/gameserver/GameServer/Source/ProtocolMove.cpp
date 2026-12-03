//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLMOVE.CPP
// Split from protocol.cpp in T04: movement and position (T29). Functions moved unchanged.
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
#include "BloodCastle.h"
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
//
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// SECURITY FIX (2026-12-02): position spoofing ("teleport by fake coordinate").
// The original stored whatever position the client sent in 0x10 (start of the path) and 0x11 (position
// set), even when the later checks failed, and CheckGateLevel and the Blood Castle limits trusted it: a
// client could claim to stand next to any gate of the map, behind a wall or past the Blood Castle bridge.
// A first fix only refused positions more than 15 cells away, which can be chained packet after packet and
// ignores walls. Now every position a client claims is checked against what the server validated before:
//
// 1. Geography: the position must be a walkable tile (no 0x04/0x08 attribute) and reachable, through walkable
//    tiles and in at most MOVE_REACH_STEPS steps, from a cell of the last validated path (or from the server
//    position after a teleport, a respawn or a knockback). Each step of a 0x10 path must also be a valid
//    direction (0-7; 8-15 read past RoadPathTable[16]) and a walkable tile: the path is cut at the first bad step.
// 2. Time: walking from the start of the last validated path to the claimed position (path index + steps)
//    may not be faster than one cell per MOVE_STEP_MS (5 cells/s; the 0.97d client runs at about 4 cells/s,
//    3.75 without wings), with MOVE_SLACK_STEPS cells of lag tolerance and at most MOVE_BANK_STEPS cells of
//    idle time saved. Chaining packets does not help: the virtual arrival time carries over.
// 3. On refusal the client is put back on the server position and nothing is stored. Refusals are
//    logged at most once every 5 s per character.
// FIX (2026-12-02, found in game): the record survived a logout, so logging in again on a cell of the last
// path made the server count the whole old path as walked "now" (refused for speed), and the 0x11 sent back
// only makes the 0.97d client jump in place while it keeps walking its path, so every later position was
// refused too and the character kept bouncing back. Now the record is cleared when the character enters the
// game (gObjMoveRecReset from gObjSetCharacter), the server's own position is always accepted, and the
// client is put back with 0x1C (flag 0, same map), the packet the original GS already uses for a refused
// teleport: the client places the hero there and stops it.
// The server's own calls (monsters, gObjSetPosition, knockback) are not checked. CheckGateLevel now uses the
// validated position (gObjMoveIsInRect).
//----------------------------------------------------------------------------
#define MOVE_STEP_MS		200
#define MOVE_SLACK_STEPS	2
#define MOVE_BANK_STEPS		3
#define MOVE_REACH_STEPS	3

typedef struct
{
	BOOL	Valid;
	char	Name[MAX_IDSTRING+1];
	BYTE	Map;
	BYTE	Count;
	BYTE	X[MAX_ROADPATH];
	BYTE	Y[MAX_ROADPATH];
	DWORD	Tv;			// virtual time of arrival at cell 0 at the maximum speed
} MOVE_RECORD;

static MOVE_RECORD	g_MoveRec[MAX_OBJECT];
static DWORD		g_MoveRejectLogTime[MAX_OBJECT];

static BOOL MoveTileWalkable(int map, int x, int y)
{
	if( x < 0 || y < 0 || x > 255 || y > 255 ) return FALSE;
	if( map < 0 || map > MAX_MAP-1 ) return FALSE;
	BYTE attr = MapC[map].GetAttr(x, y);
	return ( (attr&0x04) != 0x04 && (attr&0x08) != 0x08 );
}

// Is the record about this character, on this map, with the server position on one of its cells?
static BOOL MoveRecIsCurrent(LPOBJECTSTRUCT lpObj)
{
	MOVE_RECORD* r = &g_MoveRec[lpObj->m_Index];
	if( r->Valid == FALSE ) return FALSE;
	if( r->Map != lpObj->MapNumber ) return FALSE;
	if( strncmp(r->Name, lpObj->Name, MAX_IDSTRING) != 0 ) return FALSE;
	for( int k=0; k<r->Count; k++ )
	{
		if( r->X[k] == lpObj->X && r->Y[k] == lpObj->Y ) return TRUE;
	}
	return FALSE;
}

// The time debt carries over even when the reference is lost (teleport, knockback, 0x11 during a path), so
// it cannot be reset by making the record stale.
static DWORD MoveRecBaseTime(LPOBJECTSTRUCT lpObj)
{
	MOVE_RECORD* r = &g_MoveRec[lpObj->m_Index];
	DWORD now   = GetTickCount();
	DWORD floor = now - (MOVE_BANK_STEPS*MOVE_STEP_MS);
	if( r->Valid == FALSE || strncmp(r->Name, lpObj->Name, MAX_IDSTRING) != 0 ) return floor;
	DWORD tv = r->Tv;
	if( (int)(tv - floor) < 0 ) tv = floor;
	return tv;
}

static void MoveRecCommit(LPOBJECTSTRUCT lpObj, DWORD tv, BOOL bSingleCell = FALSE)
{
	MOVE_RECORD* r = &g_MoveRec[lpObj->m_Index];
	r->Valid = TRUE;
	memcpy(r->Name, lpObj->Name, MAX_IDSTRING);
	r->Name[MAX_IDSTRING] = 0;
	r->Map = (BYTE)lpObj->MapNumber;
	r->Tv  = tv;
	if( lpObj->PathCount > 0 && bSingleCell == FALSE )
	{
		int cnt = lpObj->PathCount;
		if( cnt > MAX_ROADPATH ) cnt = MAX_ROADPATH;
		for( int k=0; k<cnt; k++ )
		{
			r->X[k] = (BYTE)lpObj->PathX[k];
			r->Y[k] = (BYTE)lpObj->PathY[k];
		}
		r->Count = (BYTE)cnt;
	}
	else
	{
		r->X[0]  = (BYTE)lpObj->X;
		r->Y[0]  = (BYTE)lpObj->Y;
		r->Count = 1;
	}
}

// Called when the character enters the game (gObjSetCharacter): a record of a previous session of the same
// character must not be taken as the current path.
void gObjMoveRecReset(int aIndex)
{
	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) ) return;
	memset(&g_MoveRec[aIndex], 0, sizeof(g_MoveRec[aIndex]));
}

// Puts the client back on the server position. 0x11 is not enough: the 0.97d client only jumps in place
// and keeps walking its path (ReceiveMovePosition). 0x1C with flag 0 places the hero and stops it
// (ReceiveTeleport), as the original GS does for a refused teleport (ProtocolAttack.cpp).
static void MoveResyncClient(LPOBJECTSTRUCT lpObj)
{
	lpObj->PathCur      = 0;
	lpObj->PathCount    = 0;
	lpObj->PathStartEnd = 0;
	lpObj->TX           = (BYTE)lpObj->X;
	lpObj->TY           = (BYTE)lpObj->Y;

	GCTeleportSend(lpObj, 0, (BYTE)lpObj->MapNumber, (BYTE)lpObj->X, (BYTE)lpObj->Y, (BYTE)lpObj->Dir);
}

static void MoveRejectLog(LPOBJECTSTRUCT lpObj, const char* why, int x, int y)
{
	DWORD now = GetTickCount();
	if( now - g_MoveRejectLogTime[lpObj->m_Index] < 5000 ) return;
	g_MoveRejectLogTime[lpObj->m_Index] = now;
	LogAddC(LOGC_RED, "[Position] refused (%s) (%d,%d), server has map %d (%d,%d) [%s][%s]",
		why, x, y, lpObj->MapNumber, lpObj->X, lpObj->Y, lpObj->AccountID, lpObj->Name);
}

// Checks a position claimed by the client. On success newTv is the virtual arrival time to commit.
static BOOL MoveCheckClientPos(LPOBJECTSTRUCT lpObj, int x, int y, DWORD &newTv)
{
	const int R = MOVE_REACH_STEPS;
	const int W = 2*MOVE_REACH_STEPS+1;
	int map = lpObj->MapNumber;
	BOOL bCurrent = MoveRecIsCurrent(lpObj);
	MOVE_RECORD* r = &g_MoveRec[lpObj->m_Index];

	BOOL bServerPos = ( x == lpObj->X && y == lpObj->Y );

	// The server's own position is always valid: the server walked or put the character there. The time
	// debt is kept (capped at the slack), so stopping and starting again does not reset it.
	if( bServerPos )
	{
		DWORD now0 = GetTickCount();
		DWORD tv0  = MoveRecBaseTime(lpObj);
		if( (int)(tv0 - now0) > MOVE_SLACK_STEPS*MOVE_STEP_MS ) tv0 = now0 + MOVE_SLACK_STEPS*MOVE_STEP_MS;
		newTv = tv0;
		return TRUE;
	}

	if( MoveTileWalkable(map, x, y) == FALSE )
	{
		MoveRejectLog(lpObj, "wall", x, y);
		return FALSE;
	}

	// Steps from (x,y), through walkable tiles, to each cell of a (2R+1)x(2R+1) window.
	BYTE dist[W][W];
	memset(dist, 0xFF, sizeof(dist));
	int qx[W*W], qy[W*W], qh = 0, qt = 0;
	dist[R][R] = 0; qx[qt] = x; qy[qt] = y; qt++;
	while( qh < qt )
	{
		int cx = qx[qh], cy = qy[qh]; qh++;
		BYTE d = dist[cx-x+R][cy-y+R];
		if( d >= R ) continue;
		for( int dir=0; dir<8; dir++ )
		{
			int nx = cx + RoadPathTable[dir*2];
			int ny = cy + RoadPathTable[dir*2+1];
			if( nx < x-R || nx > x+R || ny < y-R || ny > y+R ) continue;
			if( dist[nx-x+R][ny-y+R] != 0xFF ) continue;
			if( MoveTileWalkable(map, nx, ny) == FALSE && !(nx == lpObj->X && ny == lpObj->Y) ) continue;
			dist[nx-x+R][ny-y+R] = d+1;
			qx[qt] = nx; qy[qt] = ny; qt++;
		}
	}

	// Cheapest way: index along the validated path + steps from that cell.
	int best = 0x7FFFFFFF;
	if( bCurrent )
	{
		for( int k=0; k<r->Count; k++ )
		{
			int dx = r->X[k]-x, dy = r->Y[k]-y;
			if( dx < -R || dx > R || dy < -R || dy > R ) continue;
			BYTE d = dist[dx+R][dy+R];
			if( d == 0xFF ) continue;
			if( k + d < best ) best = k + d;
		}
	}
	else
	{
		int dx = lpObj->X-x, dy = lpObj->Y-y;
		if( dx >= -R && dx <= R && dy >= -R && dy <= R && dist[dx+R][dy+R] != 0xFF ) best = dist[dx+R][dy+R];
	}
	if( best == 0x7FFFFFFF )
	{
		MoveRejectLog(lpObj, "unreachable", x, y);
		return FALSE;
	}

	// FIX (2026-12-02, found in game): while the record is the current path, the time counts from its own
	// start (r->Tv). MoveRecBaseTime floors the start at now - MOVE_BANK_STEPS, so the time spent walking a
	// path was only credited up to 3 cells: any new path that began on the 6th cell or later of the
	// previous one (a click far away, walked to the end while the server simulation is still behind) was
	// refused as too fast. The bank now limits only what is carried over to the next path.
	DWORD now   = GetTickCount();
	DWORD floor = now - (MOVE_BANK_STEPS*MOVE_STEP_MS);
	DWORD need  = (bCurrent ? r->Tv : MoveRecBaseTime(lpObj)) + (DWORD)(best*MOVE_STEP_MS);
	if( (int)(need - now) > MOVE_SLACK_STEPS*MOVE_STEP_MS )
	{
		MoveRejectLog(lpObj, "speed", x, y);
		return FALSE;
	}
	if( (int)(need - floor) < 0 ) need = floor;
	newTv = need;
	return TRUE;
}

// Is the character (by its validated position) inside the rectangle? Used by CheckGateLevel. Besides the
// server position, accepts the cells of the validated path the character can already have reached at the
// maximum speed (the client walks faster than the server simulation).
BOOL gObjMoveIsInRect(int aIndex, int sx, int sy, int ex, int ey)
{
	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) ) return FALSE;
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	if( lpObj->X >= sx && lpObj->X <= ex && lpObj->Y >= sy && lpObj->Y <= ey ) return TRUE;
	if( lpObj->Type != OBJTYPE_CHARACTER || MoveRecIsCurrent(lpObj) == FALSE ) return FALSE;

	MOVE_RECORD* r = &g_MoveRec[aIndex];
	DWORD now  = GetTickCount();
	DWORD base = r->Tv;	// FIX (2026-12-02): the start of the current path, not floored (see MoveCheckClientPos)
	for( int k=0; k<r->Count; k++ )
	{
		if( (int)(base + (DWORD)(k*MOVE_STEP_MS) - now) > MOVE_SLACK_STEPS*MOVE_STEP_MS ) break;
		if( r->X[k] >= sx && r->X[k] <= ex && r->Y[k] >= sy && r->Y[k] <= ey ) return TRUE;
	}
	return FALSE;
}

//----------------------------------------------------------------------------
// 유저의 이동 패킷을 처리한다.
//----------------------------------------------------------------------------
void PMoveProcEx(LPPMSG_MOVE lpMove, int aIndex, BOOL bClient);

void PMoveProc(LPPMSG_MOVE lpMove, int aIndex)
{
	PMoveProcEx(lpMove, aIndex, FALSE);
}

// SECURITY FIX (2026-12-02): 0x10 from the client. X, Y and the first path byte must be there (for a C3
// packet giocp passes the length 2 bytes short, hence the +2). Path bytes past the packet stay inside the
// receive buffer and every step is validated anyway.
void CGMoveRecv(LPPMSG_MOVE lpMove, int aIndex, int aLen)
{
	if( aLen+2 < (int)(sizeof(PBMSG_HEAD)+2+1) ) return;
	PMoveProcEx(lpMove, aIndex, TRUE);
}

void PMoveProcEx(LPPMSG_MOVE lpMove, int aIndex, BOOL bClient)
{
	PMSG_RECVMOVE	pMove;

	short n, pathtable;
	short ax, ay;
	int   sx, sy;
	DWORD newTv = 0;

	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) )
	{
		LogAdd("error-L3 : move protocol index error %s %d",__FILE__, __LINE__);
		return;
	}
	LPOBJECTSTRUCT	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	if( lpObj->Type != OBJTYPE_CHARACTER ) bClient = FALSE;

	// 0.96.40 (0x00424470): no log on refusals; the minimum interval is 100 ms (was 200).
	if( lpObj->RegenOk > 0 ) return;
	if( GetTickCount()-lpObj->m_LastMoveTime < 100 ) return;
	if( lpObj->Teleport ) return;

	// 0.96.40: frozen (m_SkillHarden) does not move; the client is put back where it is
	if( lpObj->m_SkillHarden != 0 )
	{
		gObjSetPosition(lpObj->m_Index, lpObj->X, lpObj->Y);
		return;
	}

	// SECURITY FIX (2026-12-02): the start of the path must be where the character can be (see above).
	if( bClient && MoveCheckClientPos(lpObj, lpMove->X, lpMove->Y, newTv) == FALSE )
	{
		// FIX (2026-12-03): the client has already closed a shop when it sends a path (see CGTalkRequestRecv);
		// a refused path must end it on the server too, as an accepted one does below.
		if( lpObj->m_IfState.use && lpObj->m_IfState.type == I_SHOP )
		{
			lpObj->TargetShopNumber = -1;
			lpObj->m_IfState.type   = 0;
			lpObj->m_IfState.use    = 0;
		}
		MoveResyncClient(lpObj);
		return;
	}

	lpObj->m_LastMoveTime = GetTickCount();

	lpObj->m_Rest    = 0;
	lpObj->PathCur   = 0;
	lpObj->Dir       = (lpMove->Path[0]>>4)&0x07;	// SECURITY FIX (2026-12-02): 8 directions, sent to the other clients
	lpObj->PathCount = (lpMove->Path[0]&0x0f);

	//#ifdef _DEBUG
	if( lpObj->PathCount > MAX_ROADPATH )
	{
		LogAdd("error-L3 : Path Count error %d id:%s %s %d", lpObj->PathCount, lpObj->AccountID, __FILE__, __LINE__);
		return;
	}
	for( n=0; n<MAX_ROADPATH; n++)
	{
		lpObj->PathX[n] = 0;
		lpObj->PathY[n] = 0;
		lpObj->PathOri[n] = 0;
	}
	//#endif

	// 시작 위치 세팅
	sx = lpMove->X;
	sy = lpMove->Y;	
	
	if( gObjCheckXYMapTile(lpObj) == TRUE ) return;
	
	ax = lpObj->PathX[0] = lpMove->X;
	ay = lpObj->PathY[0] = lpMove->Y;
	
	lpObj->PathDir[0] = lpObj->Dir;
	lpObj->PathStartEnd = 1;

	// SECURITY FIX (2026-12-02): PathCount is 4 bits (up to 15) and the +1 below made it 16, so the loop wrote
	// PathX/PathY/PathDir[15], one past the 15-entry arrays (into the next fields of the object). Keep the
	// last step out instead.
	if( lpObj->PathCount > MAX_ROADPATH-1 )
	{
		lpObj->PathCount = MAX_ROADPATH-1;
	}

	if( lpObj->PathCount > 0 )
	{
		lpObj->PathCur = 1;
		lpObj->PathCount += 1;
	}

	for( n=1; n<lpObj->PathCount; n++)
	{
		if( n%2 == 1 )
			 pathtable = (lpMove->Path[(n+1)/2]>>4);
		else pathtable = (lpMove->Path[(n+1)/2]&0x0f);

		// SECURITY FIX (2026-12-02): RoadPathTable has 8 directions (16 entries); 8-15 read past it. A client
		// path is also cut at the first step into a wall (see MoveCheckClientPos).
		if( pathtable > 7 ||
			(bClient && MoveTileWalkable(lpObj->MapNumber, ax+RoadPathTable[pathtable*2], ay+RoadPathTable[(pathtable*2)+1]) == FALSE) )
		{
			lpObj->PathCount = n;
			break;
		}

		ax += RoadPathTable[pathtable*2];
		ay += RoadPathTable[(pathtable*2)+1];

		lpObj->PathOri[n-1] = pathtable;
		lpObj->PathDir[n]   = (char)pathtable;
		lpObj->PathX[n]     = ax;
		lpObj->PathY[n]     = ay;
	}

	// SECURITY FIX (2026-12-02): cut down to the start only, there is no path (PathCur 1 would walk to PathX[1] = 0).
	if( lpObj->PathCount == 1 )
	{
		lpObj->PathCount = 0;
		lpObj->PathCur   = 0;
	}

	lpObj->TX     = (BYTE)ax;
	lpObj->TY     = (BYTE)ay;

	// 0.96.40 (0x00424704 onward): on the Blood Castle maps (11 to 16) movement depends on the event
	// state. Closed, nobody gets past Y 15. In game, before the start: whoever is already beyond
	// Y 17 goes back to the entrance (map gate) and nobody gets past Y 15; with the gate standing,
	// nobody gets past Y 76. Blocking means stopping in place and sending action 0x66.
	if( CHECK_BLOODCASTLE(lpObj->MapNumber) && lpObj->Type == OBJTYPE_CHARACTER )
	{
		int  iBridge = lpObj->MapNumber-MAP_INDEX_BLOODCASTLE1;
		BOOL bStop = FALSE;

		// SECURITY FIX (2026-12-02): the limits apply to every step of the path, not only to its end (a path
		// could go past the line and come back). The start was validated already.
		int iMaxY = lpObj->TY;
		for( int k=1; k<lpObj->PathCount && k<MAX_ROADPATH; k++ )
		{
			if( lpObj->PathY[k] > iMaxY ) iMaxY = lpObj->PathY[k];
		}

		switch( g_BloodCastle.GetCurrentState(iBridge) )
		{
		case BLOODCASTLE_STATE_CLOSED :
			if( iMaxY > 15 ) bStop = TRUE;
			break;
		case BLOODCASTLE_STATE_PLAYING :
			if( lpObj->Y > 17 && !g_BloodCastle.CheckPlayStart(iBridge) )
			{
				gObjMoveGate(lpObj->m_Index, lpObj->MapNumber+(GATE_BLOODCASTLE_1-MAP_INDEX_BLOODCASTLE1));
				return;
			}
			if( iMaxY > 15 && !g_BloodCastle.CheckPlayStart(iBridge) ) bStop = TRUE;
			else if( iMaxY > 76 && g_BloodCastle.m_BridgeData[iBridge].m_bCASTLE_DOOR_LIVE ) bStop = TRUE;
			break;
		}

		if( bStop )
		{
			lpObj->m_Rest         = 1;
			lpObj->PathCur        = 0;
			lpObj->PathCount      = 0;
			lpObj->PathStartEnd   = 0;
			gObjSetPosition(lpObj->m_Index, lpObj->X, lpObj->Y);

			PMSG_ACTIONRESULT	pActionResult;
			PHeadSetB((LPBYTE)&pActionResult, 0x18, sizeof( pActionResult ));
			pActionResult.NumberH		= HIBYTE(aIndex);
			pActionResult.NumberL		= LOBYTE(aIndex);
			pActionResult.ActionNumber	= 0x66;
			pActionResult.Dir			= lpObj->Dir;
			DataSend(lpObj->m_Index, (LPBYTE)&pActionResult, sizeof(pActionResult));
			return;
		}
	}

	pMove.h.headcode	= 0x10;
	pMove.h.c			= PMHC_BYTE;
	pMove.h.size		= sizeof(pMove);
	pMove.NumberH		= HIBYTE(aIndex);
	pMove.NumberL		= LOBYTE(aIndex);
	pMove.X				= (BYTE)ax;
	pMove.Y				= (BYTE)ay;
	pMove.Path          = lpObj->Dir<<4;
	
	if( lpObj->Type == OBJTYPE_CHARACTER )
	{
		if( lpObj->m_IfState.use ) 
		{
			if( lpObj->m_IfState.type == I_SHOP )	// 상점 거래중이었다면..
			{
				lpObj->TargetShopNumber = -1;	// 상점거래를 취소한다.
				lpObj->m_IfState.type   = 0;
				lpObj->m_IfState.use    = 0;
			}
		}
		if( gObjPositionCheck(lpObj) == FALSE ) 
		{
			lpObj->PathCur  = 0; 
			lpObj->PathCount= 0;
			ax				= lpObj->X;
			ay				= lpObj->Y;
			// SECURITY FIX (2026-12-02): the refused start is not stored either (it was, at the end).
			sx				= lpObj->X;
			sy				= lpObj->Y;
			lpObj->TX		= (BYTE)ax;
			lpObj->TY		= (BYTE)ay;			
			pMove.X			= (BYTE)ax;
			pMove.Y	  		= (BYTE)ay;
		}
		DataSend(aIndex, (LPBYTE)&pMove, pMove.h.size);
	}

	int MVL = MAXVIEWPORTOBJECT;
	if( lpObj->Type == OBJTYPE_MONSTER ) MVL = MAX_MONVIEWPORTOBJECT;

	// 나를 보고 있는 유저들에게 나의 행동을 보여준다.
	for( n=0; n<MVL; n++ )
	{
		if( lpObj->VpPlayer2[n].state == STVP_CREATE )
		{
			int number = lpObj->VpPlayer2[n].number;
			if( number >= 0 )	// 0.96.40: checks the number and sends only the character
			{
				if( (gObj[number].Connected > 1) && (gObj[number].Live) )	// 상대편이 접속해 있다면..
				{
					if( gObj[number].Type == OBJTYPE_CHARACTER )
						DataSend(lpObj->VpPlayer2[n].number, (LPBYTE)&pMove, pMove.h.size);
				}
				else
				{
					lpObj->VpPlayer2[n].number = -1;
					lpObj->VpPlayer2[n].state  = STVP_NONE;
					lpObj->VPCount2--;
				}
			}
		}
	}

	//---
	MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
	MapC[lpObj->MapNumber].SetStandAttr(lpObj->TX, lpObj->TY);
	lpObj->m_OldX = lpObj->TX;
	lpObj->m_OldY = lpObj->TY;
	lpObj->X  = sx;
	lpObj->Y  = sy;
	lpObj->m_ViewState = 0;

	// SECURITY FIX (2026-12-02): this path is now the reference for the next positions of the client.
	if( bClient ) MoveRecCommit(lpObj, newTv);
}

// 0.96.40 (0x0047CF50; gObjSetPosition in S5.4): puts the object at (x,y) through the 0x11 path.
void gObjSetPosition(int aIndex, int x, int y)
{
	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];
	PMSG_POSISTION_SET	pMove;

	pMove.h.c			= PMHC_BYTE;
	pMove.h.headcode	= 0x11;
	pMove.h.size		= sizeof( pMove );
	pMove.X				= (BYTE)x;
	pMove.Y				= (BYTE)y;

	lpObj->m_Rest = 0;

	MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
	MapC[lpObj->MapNumber].SetStandAttr(x, y);
	lpObj->m_OldX = x;
	lpObj->m_OldY = y;

	RecvPositionSetProc(&pMove, lpObj->m_Index);
}

//----------------------------------------------------------------------------
// 유저의 위치 세팅
//----------------------------------------------------------------------------
// SECURITY FIX (2026-12-02): 0x11 from the client. The position is checked like the start of a 0x10 path
// (MoveCheckClientPos) before RecvPositionSetProc stores it, and becomes the new reference when accepted.
void CGPositionSetRecv(LPPMSG_POSISTION_SET lpMove, int aIndex)
{
	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) ) return;
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];
	DWORD newTv = 0;

	if( lpObj->Type != OBJTYPE_CHARACTER || lpObj->Teleport )
	{
		RecvPositionSetProc(lpMove, aIndex);
		return;
	}
	if( MoveCheckClientPos(lpObj, lpMove->X, lpMove->Y, newTv) == FALSE )
	{
		MoveResyncClient(lpObj);
		return;
	}
	if( RecvPositionSetProc(lpMove, aIndex) == TRUE && lpObj->X == lpMove->X && lpObj->Y == lpMove->Y )
	{
		MoveRecCommit(lpObj, newTv, TRUE);
	}
}

// Returns TRUE when the position was stored and sent (SECURITY FIX (2026-12-02): it was void).
BOOL RecvPositionSetProc(LPPMSG_POSISTION_SET lpMove, int aIndex)
{
	short n;


	if( !CHECK_LIMIT(aIndex, MAX_OBJECT) )
	{
		LogAdd("error : move protocol index error %s %d",__FILE__, __LINE__);
		return FALSE;
	}
	LPOBJECTSTRUCT	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	if( PacketCheckTime(lpObj) == FALSE ) return FALSE;

	if( lpObj->Teleport ) return FALSE;

	// SECURITY FIX (2026-12-02): kept to undo the change when the check below fails (the original left the
	// refused position stored).
	int iOldX = lpObj->X, iOldY = lpObj->Y;
	BYTE btOldTX = lpObj->TX, btOldTY = lpObj->TY;

	// 시작 위치 세팅
	lpObj->X = lpMove->X;
	lpObj->Y = lpMove->Y;	
	
	if( gObjCheckXYMapTile(lpObj) == TRUE ) return FALSE;

	PMSG_RECV_POSISTION_SET pMove;

	pMove.h.headcode	= 0x11;
	pMove.h.c			= PMHC_BYTE;
	pMove.h.size		= sizeof(pMove);//lpMove->h.size+2;
	pMove.NumberH		= HIBYTE(aIndex);
	pMove.NumberL		= LOBYTE(aIndex);
	pMove.X				= (BYTE)lpMove->X;
	pMove.Y				= (BYTE)lpMove->Y;
		
	lpObj->TX     = (BYTE)lpMove->X;
	lpObj->TY     = (BYTE)lpMove->Y;

	// 0.96.40 (0x004250D0): the check is done here, with the new position already stored
	if( gObjPositionCheck(lpObj) == FALSE )
	{
		// SECURITY FIX (2026-12-02): put the previous position back.
		lpObj->X  = iOldX;
		lpObj->Y  = iOldY;
		lpObj->TX = btOldTX;
		lpObj->TY = btOldTY;
		return FALSE;
	}

	CreateFrustrum(lpObj->X,lpObj->Y, aIndex);

	if( lpObj->Type == OBJTYPE_CHARACTER )
		DataSend(aIndex, (LPBYTE)&pMove, pMove.h.size);

	int MVL = MAXVIEWPORTOBJECT;
	if( lpObj->Type == OBJTYPE_MONSTER ) MVL = MAX_MONVIEWPORTOBJECT;

	// 나를 보고 있는 유저들에게 나의 행동을 보여준다.
	for( n=0; n<MVL; n++ )
	{
		if( lpObj->VpPlayer2[n].type == OBJTYPE_CHARACTER)
		{
			if( lpObj->VpPlayer2[n].state == STVP_CREATE )
			{
				int number = lpObj->VpPlayer2[n].number;
				if( (gObj[number].Connected > 1) && (gObj[number].Live) )	// 상대편이 접속해 있다면..
					DataSend(lpObj->VpPlayer2[n].number, (LPBYTE)&pMove, pMove.h.size);
				else 
				{
					lpObj->VpPlayer2[n].number = -1;
					lpObj->VpPlayer2[n].state  = STVP_NONE;
					lpObj->VPCount2--;
				}
				
			}
		}
	}
	//---
	MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
	MapC[lpObj->MapNumber].SetStandAttr(lpObj->TX, lpObj->TY);
	lpObj->m_OldX = lpObj->TX;
	lpObj->m_OldY = lpObj->TY;
	return TRUE;
}
