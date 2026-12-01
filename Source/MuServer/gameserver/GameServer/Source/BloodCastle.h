// BloodCastle.h: interface for the CBloodCastle class.
//
// 0.96.40 (T17): binary layout, constructor and the BloodCastle.dat reader (BloodCastle_Load,
// 0x00491FD0). The event (states, entry, score, reward) belongs to T47. S5.4 names
// (BloodCastle.h), without the #ifdefs later than 0.96.40.
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_BLOODCASTLE_H__B6D64999_D5F0_453A_BBC9_A8567758D31D__INCLUDED_)
#define AFX_BLOODCASTLE_H__B6D64999_D5F0_453A_BBC9_A8567758D31D__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <stddef.h>
#include <time.h>
#include "..\\Include\\Prodef.h"
#include "..\\Common\\Winutil.h"
#include "User.h"
#include "MapItem.h"

#define	MAX_BLOODCASTLE_BRIDGE_COUNT	6		// 0.96.40: Init, constructor and Load go up to 6
#define MAX_BLOODCASTLE_USER_COUNT		15		// 블러드 캐슬 각 다리의 총 유저수
#define MAX_BLOODCASTLE_BOSS_COUNT		20		// 각 다리에 출현할 수 있는 최대 보스몬스터의 수

#define CHECK_BLOODCASTLE(C_VALUE)		((C_VALUE)<11?FALSE:(C_VALUE)>16?FALSE:TRUE)
#define MAP_INDEX_BLOODCASTLE1			11
#define NPC_ANGELKING					232				// 0.96.40: 0xE8 (CheckAngelKingExist 0x0049BCE0)

#define BC_REWARD_CHAOSEGEM_LOOT_TIME	(5*60*1000)		// 혼석이 다른사람에게 루팅되지 않는 시간
#define BC_ANGEL_WEAPON_LOOT_TIME		(10*1000)		// 대천사의 무기들이 다른사람에게 루팅되지 않는 시간

#define BC_PERUSER_MONSTER_KILL			40				// 사용자 한명당 할당된 몬스터 제거수
#define BC_PERUSER_BOSS_MONSTER_KILL	2				// 사용자 한명당 할당된 보스 몬스터 제거수
#define	BC_MONSTER_KILL_EXP_PERCENT		50				// 블러드 캐슬에서 몬스터를 사냥했을 때 경험치의 반영비율 (ex> 50/100)
#define BC_MAX_MONSTER_SUCCESS_MSG		1
#define BC_MAX_TICK_DOOR_OPEN			(3*1000)		// 블러드캐슬의 각 다리에 할당된 몬스터를 다 잡은 후 성문이 열리기 전까지의 딜레이
#define BC_MAX_START_WAIT_TERM			(1*60)			// 블러드캐슬이 시작하기 전에 대기시간 (초)

#define BC_SAINT_STATUE_1				132				// 성자의 석상1
#define BC_SAINT_STATUE_2				133				// 성자의 석상2
#define BC_SAINT_STATUE_3				134				// 성자의 석상3

enum {
	BLOODCASTLE_STATE_NONE				=0,
	BLOODCASTLE_STATE_CLOSED			=1,
	BLOODCASTLE_STATE_PLAYING			=2,
	BLOODCASTLE_STATE_PLAYEND			=3
};

#define GATE_BLOODCASTLE_1				66

// 0.96.40: the tables below were read from the binary (address on each one). Where the value differs from
// S5.4 there is a note.
typedef struct _BLOOODCASTLE_LEVEL {
	INT iLOWER_BOUND;									// 하한선
	INT iUPPER_BOUND;									// 상한선
	INT iLOWER_BOUND_MAGUMSA;							// 하한선 - 마검사
	INT iUPPER_BOUND_MAGUMSA;							// 상한선 - 마검사
} BLOODCASTLE_LEVEL, * LPBLOODCASTLE_LEVEL;

static BLOODCASTLE_LEVEL g_sttBLOODCASTLE_LEVEL[MAX_BLOODCASTLE_BRIDGE_COUNT] = {	// 0x005137D8
	15,		80,			10,		60,
	81,		130,		61,		110,
	131,	180,		111,	160,
	181,	230,		161,	210,
	231,	280,		211,	260,
	281,	350,		261,	350,
	};

const BYTE	g_btCastleEntranceMapXY [MAX_BLOODCASTLE_BRIDGE_COUNT][4] = {	// 0x0050F6A8 (좌X, 상Y, 우X, 하Y)
	13,	15,	15,	23,
	13,	15,	15,	23,
	13,	15,	15,	23,
	13,	15,	15,	23,
	13,	15,	15,	23,
	13,	15,	15,	23,
	};

const BYTE	g_btCastleBridgeMapXY [MAX_BLOODCASTLE_BRIDGE_COUNT][4] = {		// 0x0050F6C0
	13,	70,	15,	75,
	13,	70,	15,	75,
	13,	70,	15,	75,
	13,	70,	15,	75,
	13,	70,	15,	75,
	13,	70,	15,	75,
	};

const BYTE	g_btCastleDoorMapXY [MAX_BLOODCASTLE_BRIDGE_COUNT][3][4] = {	// 0x0050F6D8
	13,	76,	15,	79, 11, 80, 25, 89, 8, 80, 10, 83,
	13,	76,	15,	79, 11, 80, 25, 89, 8, 80, 10, 83,
	13,	76,	15,	79, 11, 80, 25, 89, 8, 80, 10, 83,
	13,	76,	15,	79, 11, 80, 25, 89, 8, 80, 10, 83,
	13,	76,	15,	79, 11, 80, 25, 89, 8, 80, 10, 83,
	13,	76,	15,	79, 11, 80, 25, 89, 8, 80, 10, 83,
	};

const int g_iQuestWinExpendZEN[MAX_BLOODCASTLE_BRIDGE_COUNT][2] = {		// 0x0050F720 (0: winner and party; 1: the others)
	20000,		10000,
	50000,		25000,
	100000,		50000,
	150000,		80000,
	200000,		100000,
	250000,		120000,
};

const int g_iBC_ChoasMixSuccessRate [MAX_BLOODCASTLE_BRIDGE_COUNT] = {	// 0x0050F750
	80,
	80,
	80,
	80,
	80,
	80,
};

const int g_iBC_ChoasMixMoney [MAX_BLOODCASTLE_BRIDGE_COUNT] = {		// 0x0050F768 (S5.4: 50000 a 600000)
	8000,
	20000,
	40000,
	80000,
	120000,
	160000,
};

const int g_iBC_EventScore [MAX_BLOODCASTLE_BRIDGE_COUNT][5] = {		// 0x0050F780 (a coluna do vencedor difere do S5.4)
	600,		300,		1000,		800,		400,
	600,		300,		1005,		800,		400,
	600,		300,		1010,		800,		400,
	600,		300,		1015,		800,		400,
	600,		300,		1020,		800,		400,
	600,		300,		1025,		800,		400,
};

const int g_iBC_EventScore_Fail [MAX_BLOODCASTLE_BRIDGE_COUNT] = {		// 0x0050F7F8
	-300,
	-300,
	-300,
	-300,
	-300,
	-300,
};

enum {
	ADD_EXP_KILL_DOOR		= 0,
	ADD_EXP_KILL_STATUE		= 1,
	ADD_EXP_WIN_QUEST		= 2,
	ADD_EXP_PER_SEC			= 3,
};

const int g_iBC_Add_Exp [MAX_BLOODCASTLE_BRIDGE_COUNT][4] = {			// 0x0050F810
	20000,		20000,		5000,		160,
	50000,		50000,		10000,		180,
	80000,		80000,		15000,		200,
	90000,		90000,		20000,		220,
	100000,		100000,		25000,		240,
	110000,		110000,		30000,		260,
};

enum {
	BC_STATE_START		=0,
	BC_STATE_PLAY		=1,
	BC_STATE_END		=2,
	BC_STATE_MONSTEREND	=3,						// 몬스터 할당량 - 1 일때 클라이언트에 다리 내리라고 보냄
	BC_STATE_PLAY_BOSS	=4,
};

enum {
	BC_USER_ALIVE				=0,				// 그냥 생존자 (사용자 상태의 기본값)
	BC_USER_DEAD				=1,				// 사망자
	BC_USER_WINNER				=2,				// 우승자
	BC_USER_WINNER_PARTY_ALIVE	=3,				// 우승자의 파티원 (생존자)
	BC_USER_WINNER_PARTY_DEAD	=4,				// 우승자의 파티원 (사망자)
};

enum {
	BC_REWARD_WINNER,							// 우승자
	BC_REWARD_LOSER,							// 패배자
	BC_REWARD_ALIVE,							// 살아남은자
};

// Map cell attribute (MapClass::m_attrbuf). In S5.4 they live in MapClass.h; the bits come from the
// binary (BlockCastleEntrance 0x00497410 sets 4, BlockCastleBridge 0x00497630 sets 8).
#ifndef MAP_ATTR_BLOCK
#define MAP_ATTR_SAFTYZONE				0x01
#define MAP_ATTR_BLOCK					0x04
#define MAP_ATTR_HOLLOW					0x08
#endif

enum {
	BC_MSG_BEFORE_ENTER	= 3,					// [0x92] 입장 30초전의 메시지 타입
	BC_MSG_BEFORE_PLAY	= 4,					// [0x92] 경기시작 30초전의 메시지 타입
	BC_MSG_BEFORE_END	= 5,					// [0x92] 경기종료 30초전의 메시지 타입
	BC_MSG_BEFORE_QUIT	= 6,					// [0x92] 퇴장 30초전의 메시지 타입
};

// 0.96.40: "special" map that the created item carries so the DataServer returns it with its own
// handling. Jewel of Chaos = map + 230 (DropChaosGem 0x0049B1C0); quest weapon = map + 237
// (gObjSetState 0x00472150; ItemSerialCreateRecv 0x004122C0). In S5.4 the bases are 238 and 247.
enum {
	BC_MAPNUMBER_CHAOSGEM1		 = 241,
	BC_MAPNUMBER_CHAOSGEM6		 = 246,
	BC_MAPNUMBER_ULTIMATEWEAPON1 = 248,
	BC_MAPNUMBER_ULTIMATEWEAPON6 = 253,
};

#define BC_MAPNUMBER_BASE_CHAOSGEM				(BC_MAPNUMBER_CHAOSGEM1 - MAP_INDEX_BLOODCASTLE1)
#define BC_MAPNUMBER_BASE_ULTIMATEWEAPON		(BC_MAPNUMBER_ULTIMATEWEAPON1 - MAP_INDEX_BLOODCASTLE1)

// GS -> Ranking Server [0x07]: Blood Castle score. 0x28 bytes (SendRewardScore 0x0049B2A0).
typedef struct
{
	PBMSG_HEAD	h;
	CHAR		AccountID [MAX_IDSTRING];	// +0x03
	CHAR		GameID [MAX_IDSTRING];		// +0x0D
	INT			ServerCode;					// +0x18
	INT			Score;						// +0x1C
	INT			Class;						// +0x20
	INT			BridgeNum;					// +0x24
} PMSG_ANS_BLOODCASTLESCORE, * LPPMSG_ANS_BLOODCASTLESCORE;

static_assert(sizeof(PMSG_ANS_BLOODCASTLESCORE) == 0x28, "PMSG_ANS_BLOODCASTLESCORE: 0x28 bytes no 0.96.40");

typedef struct _BLOODCASTLE_USER {
	INT		m_iIndex;								// 입장한 사용자의 구조체
	INT		m_iEXP;									// 사용자가 얻은 경험치
	INT		m_iScore;								// 사용자가 얻은 점수
	INT		m_iUserState;							// 사용자의 상태 (나중에 보상을 하기위함)
	bool	m_bSendQuitMsg;							// 사용자가 블러드캐슬 밖으로 나갔을때 종료메시지를 이미 보내주었는가 아닌가? (초기값 : false)
	bool	m_bLiveWhenDoorBreak;					// 성문이 파괴되었을 때 살아있었는가?
} BLOODCASTLE_USER, * LPBLOODCASTLE_USER;

typedef struct _BLOODCASTLE_BRIDGE {
	CRITICAL_SECTION	m_critUserData;										// m_UserData[] 에 데이터 입출력을 보호하기 위함
	BLOODCASTLE_USER	m_UserData [MAX_BLOODCASTLE_USER_COUNT];			// 사용자 구조체
	INT					m_nBossMonsterPosNum[MAX_BLOODCASTLE_BOSS_COUNT];	// 보스몬스터의 MonsterSetBase에서의 위치
	INT					m_nSaintStatuePosNum;								// 성자의 석상의 MonsterSetBase 에서의 위치를 저장한다.
	INT					m_nCastleDoorPosNum;								// 성문의 MonsterSetBase 에서의 위치를 저장한다.
	INT					m_iTOTAL_EXP;										// 사용자들이 얻은 전체 경험치 ?
	INT					m_iMapNumber;										// 자신의 맵번호
	INT					m_iBridgeIndex;										// 자신의 다리번호
	INT					m_iMISSION_SUCCESS;									// 이 다리의 미션이 성공했다. (아니면 -1 맞으면 0 ~ 15의 사용자 인덱스)
	BOOL				m_bCASTLE_DOOR_LIVE;								// 다리의 문이 현재 살아있는지 죽었는지 표시
	INT					m_iBC_STATE;										// 현재 상태를 나타낸다.
	INT					m_iBC_REMAIN_MSEC;									// 다음 상태로 가기까지의 시간 (1/1000 초)
	INT					m_iBC_TICK_COUNT;									// 카운트 작업들을 하기위한 시간 (1/1000초)
	INT					m_iBC_NOTIFY_COUNT;									// 공지를 보내기 위한 카운터
	bool				m_bBC_MONSTER_KILL_COMPLETE;						// 몬스터 제거할당수를 달성하였는가 ?
	bool				m_bBC_BOSS_MONSTER_KILL_COMPLETE;					// 보스 몬스터 제거할당수를 달성하였는가 ?
	bool				m_bBC_DOOR_TERMINATE_COMPLETE;						// 성문이 부숴졌는가?
	bool				m_bBC_CAN_ENTER;									// 현재 입장 가능한가 ?
	bool				m_bBC_CAN_PARTY;									// 현재 파티 가능한가 ?
	bool				m_bBC_PLAY_START;									// 경기가 시작되었는가 ?
	bool				m_bBC_REWARDED;										// 이전에 보상을 받았는가?
	bool				m_bBC_MSG_BEFORE_ENTER;								// 30초알림 - 입장전에 보냈는가?
	bool				m_bBC_MSG_BEFORE_PLAY;								// 30초알림 - 경기시작전에 보냈는가?
	bool				m_bBC_MSG_BEFORE_END;								// 30초알림 - 경기종료전에 보냈는가?
	bool				m_bBC_MSG_BEFORE_QUIT;								// 30초알림 - 퇴장전에 보냈는가?
	float				m_iCastleStatueHealth;								// 다리별 성자의 석상의 체력
	float				m_iCastleDoorHealth;								// 다리별 성문의 체력
	INT					m_iBC_MONSTER_MAX_COUNT;							// 다리별 잡아야 하는 최대 몬스터 수
	INT					m_iBC_MONSTER_KILL_COUNT;							// 다리별 현재까지 잡은 몬스터 수
	INT					m_iBC_MONSTER_SUCCESS_MSG_COUNT;					// 다리별 할당량 몬스터를 채웠을때 성문공격 공지를 보낸 횟수
	DWORD				m_dwBC_TICK_DOOR_OPEN;								// 다리별 몬스터를 다 잡은 후 성문속성을 변경하기 위함
	INT					m_iBC_BOSS_MONSTER_MAX_COUNT;						// 다리별 잡아야 하는 최대 보스몬스터 수
	INT					m_iBC_BOSS_MONSTER_KILL_COUNT;						// 다리별 현재까지 잡은 보스 몬스터 수
	INT					m_iBC_BOSS_MONSTER_SUCCESS_MSG_COUNT;				// 다리별 할당량 보스 몬스터를 채웠을때 성문공격 공지를 보낸 횟수
	DWORD				m_nBC_QUESTITEM_SERIAL;								// 대천사의 절대무기 시리즈의 시리얼을 저장한다.
	INT					m_iBC_QUEST_ITEM_USER_INDEX;						// 대천사의 절대무기를 가신 사람의 인덱스를 저장한다.
	BYTE				m_btBC_QUEST_ITEM_NUMBER;							// 현재 다리의 대천사의 절대무기의 종류번호 (0:지팡이 / 1:검 / 2:석궁)
	INT					m_iAngelKingPosNum;									// 대천사의 몬스터 포지션 인덱스를 가지고 있는다.
	INT					m_iExtraEXP_Kill_Door_Party;						// 퀘스트 수행 중 성문을 파괴한 파티번호
	INT					m_iExtraEXP_Kill_Door_Index;						// 퀘스트 수행 중 성문을 파괴한 사용자번호
	CHAR				m_szKill_Door_AccountID[MAX_IDSTRING+1];			// 퀘스트 수행 중 성문을 파괴한 사용자계정명
	CHAR				m_szKill_Door_CharName[MAX_IDSTRING+1];				// 퀘스트 수행 중 성문을 파괴한 사용자케릭명
	INT					m_iExtraEXP_Kill_Statue_Party;						// 퀘스트 수행 중 석상을 파괴한 파티번호
	INT					m_iExtraEXP_Kill_Statue_Index;						// 퀘스트 수행 중 석상을 파괴한 사용자번호
	CHAR				m_szKill_Status_CharName[MAX_IDSTRING+1];			// 퀘스트 수행 중 석상을 파괴한 사용자케릭명
	CHAR				m_szKill_Status_AccountID[MAX_IDSTRING+1];			// 퀘스트 수행 중 성문을 파괴한 사용자계정명
	INT					m_iExtraEXP_Win_Quest_Party;						// 최후에 퀘스트를 성공한 파티번호
	INT					m_iExtraEXP_Win_Quest_Index;						// 최후에 퀘스트를 성공한 사용자번호
	CHAR				m_szWin_Quest_CharName[MAX_IDSTRING+1];				// 최후에 퀘스트를 성공한 사용자케릭명
	CHAR				m_szWin_Quest_AccountID[MAX_IDSTRING+1];			// 퀘스트 수행 중 성문을 파괴한 사용자계정명
} BLOODCASTLE_BRIDGE, * LPBLOODCASTLE_BRIDGE;

// 0.96.40: stride 0x260 per bridge (Init 0x00491C60, constructor 0x00491A00, Load). Offsets relative to the
// bridge; in the object, add 4 (vtable).
static_assert(sizeof(BLOODCASTLE_USER) == 0x14, "BLOODCASTLE_USER: 0x14 bytes no 0.96.40");
static_assert(sizeof(BLOODCASTLE_BRIDGE) == 0x260, "BLOODCASTLE_BRIDGE: 0x260 bytes no 0.96.40");
static_assert(offsetof(BLOODCASTLE_BRIDGE, m_nBossMonsterPosNum) == 0x144, "BLOODCASTLE_BRIDGE::m_nBossMonsterPosNum");
static_assert(offsetof(BLOODCASTLE_BRIDGE, m_nSaintStatuePosNum) == 0x194, "BLOODCASTLE_BRIDGE::m_nSaintStatuePosNum");
static_assert(offsetof(BLOODCASTLE_BRIDGE, m_nCastleDoorPosNum) == 0x198, "BLOODCASTLE_BRIDGE::m_nCastleDoorPosNum");
static_assert(offsetof(BLOODCASTLE_BRIDGE, m_iMapNumber) == 0x1A0, "BLOODCASTLE_BRIDGE::m_iMapNumber");
static_assert(offsetof(BLOODCASTLE_BRIDGE, m_iBridgeIndex) == 0x1A4, "BLOODCASTLE_BRIDGE::m_iBridgeIndex");
static_assert(offsetof(BLOODCASTLE_BRIDGE, m_iBC_STATE) == 0x1B0, "BLOODCASTLE_BRIDGE::m_iBC_STATE");
static_assert(offsetof(BLOODCASTLE_BRIDGE, m_iBC_REMAIN_MSEC) == 0x1B4, "BLOODCASTLE_BRIDGE::m_iBC_REMAIN_MSEC");
static_assert(offsetof(BLOODCASTLE_BRIDGE, m_iBC_TICK_COUNT) == 0x1B8, "BLOODCASTLE_BRIDGE::m_iBC_TICK_COUNT");
static_assert(offsetof(BLOODCASTLE_BRIDGE, m_iCastleStatueHealth) == 0x1CC, "BLOODCASTLE_BRIDGE::m_iCastleStatueHealth");
static_assert(offsetof(BLOODCASTLE_BRIDGE, m_iCastleDoorHealth) == 0x1D0, "BLOODCASTLE_BRIDGE::m_iCastleDoorHealth");
static_assert(offsetof(BLOODCASTLE_BRIDGE, m_iAngelKingPosNum) == 0x1FC, "BLOODCASTLE_BRIDGE::m_iAngelKingPosNum");

// 0.96.40: g_BloodCastle at 0x07301B18, vtable 0x0050F8CC. Nothing in the binary accesses beyond +0xE8C.
// The static_assert of each field is in the constructor.
class CBloodCastle
{
public:
	CBloodCastle();
	virtual ~CBloodCastle();

	/* 카오스 조합 관련 함수들 */
	INT		CheckChoasMixItem	(INT iIndex);				// 0 nothing; 1 to 6 item level; 8 other item; 9 level; 10 no Chaos; 11 one missing; 12 too many items; 14 character level
	bool	BloodCastleChaosMix (INT iIndex, INT iLEVEL);	// 블러드캐슬 입장권 (투망) 조합을 시작한다.

	/* 사용자 경험치 및 보상관련 함수들 */
	bool	AddExperience		(INT iIndex, INT iEXP);		// 사용자의 다리번호를 확인하고 경험치를 추가한다.
	INT		CalcSendRewardEXP	(INT iIndex, INT iEXP);		// 경험치를 계산하고 해당 사용자에게 보내준다.
	INT		CalcSendRewardZEN	(INT iIndex, INT iZEN);		// 젠을 계산하고 해당 사용자에게 보내준다.
	void	DropChaosGem		(INT iIndex);				// 특정 사용자가 있는 자리에 혼돈의 보석을 떨군다.
	void	SendRewardScore		(INT iIndex, INT iSCORE);	// 랭킹서버에 보상점수를 보낸다.
	void	GiveReward_Win		(INT iIndex, INT iBridgeIndex);
	void	GiveReward_Fail		(INT iBridgeIndex);

	/* 블러드캐슬 게임관리 함수들 */
	void	SearchUserDeleteQuestItem (INT iIndex);
	void	SearchUserDropQuestItem (INT iIndex);
	void	SetUserState (INT iIndex, INT iState);
	void	SendCastleEntranceBlockInfo (INT iBridgeIndex, bool bLive);
	void	SendCastleBridgeBlockInfo (INT iBridgeIndex, bool bLive);
	void	SendCastleDoorBlockInfo (INT iBridgeIndex, bool bLive);
	void	SendAllUserAnyMsg(LPBYTE lpMsg, INT iSize);
	void	SendBridgeAnyMsg(LPBYTE lpMsg, INT iSize, INT iBridgeIndex);
	void	SendNoticeMessage (INT iBridgeIndex, char * lpszMSG);
	void	SendNoticeScore (INT iBridgeIndex);
	void	SendNoticeState (INT iBridgeIndex, INT iPlayState);
	bool	CheckUserBridgeMember(INT iBridgeIndex, INT iIndex);
	INT		GetAliveUserTotalEXP (INT iBridgeIndex);

	void	BlockCastleEntrance		(INT iBridgeIndex);		// 특정 다리의 입구를 벽 속성으로 막는다.
	void	ReleaseCastleEntrance	(INT iBridgeIndex);
	void	BlockCastleBridge		(INT iBridgeIndex);		// 특정 다리를 뚫림 속성으로 막는다.
	void	ReleaseCastleBridge		(INT iBridgeIndex);
	void	BlockCastleDoor			(INT iBridgeIndex);		// 특정 다리의 성문의 벽 속성을 막는다.
	void	ReleaseCastleDoor		(INT iBridgeIndex);
	void	BlockSector(INT iMAP_NUM, INT iSTART_X, INT iSTART_Y, INT iEND_X, INT iEND_Y);
	void	ReleaseSector(INT iMAP_NUM, INT iSTART_X, INT iSTART_Y, INT iEND_X, INT iEND_Y);

	void	SetMonsterKillCount		(INT iBridgeIndex);
	bool	CheckMonsterKillCount	(INT iBridgeIndex);
	bool	CheckMonsterKillSuccess	(INT iBridgeIndex);
	bool	CheckBossKillCount		(INT iBridgeIndex);
	bool	CheckBossKillSuccess	(INT iBridgeIndex);
	bool	CheckEveryUserDie		(INT iBridgeIndex);
	bool	CheckAngelKingExist		(INT iBridgeIndex);
	INT		GetWhoGotUltimateWeapon	(INT iBridgeIndex);
	INT		GetCurrentLiveUserCount	(INT iBridgeIndex);

	/* 블러드캐슬 몬스터 관리 함수들 */
	void	ClearMonster	(INT iBridgeIndex, bool bClearCastleDoor);
	void	SetMonster		(INT iBridgeIndex);
	void	SetBossMonster	(INT iBridgeIndex);
	void	SetSaintStatue	(INT iBridgeIndex);

	/* 블러드캐슬 사용자 괸라 함수들 */
	INT		LeaveUserBridge (INT iBridgeIndex, INT iBridgeSubIndex, INT iUserIndex);
	INT		EnterUserBridge (INT iBridgeIndex, INT iUserIndex);
	INT		LevelUp (INT iIndex, INT iAddExp);				// 블러드캐슬 전용 레벨업 메서드

	/* 각종 상태반환 함수들 */
	INT		GetCurrentState(INT iBridgeIndex);
	INT		GetRemainTime(INT iBridgeIndex);				// 열리기 까지 남은 시간을 확인한다. (분단위)
	INT		GetCurrentRemainSec(INT iBridgeIndex);
	INT		GetExcelItemDropRate() { return m_iBC_EXCEL_ITEM_DROP; }
	INT		GetNormalItemDropRate() { return m_iBC_NORMAL_ITEM_DROP; }

	/* 각종 상태체크 함수들 */
	INT		CheckEnterLevel		(INT iIndex, INT iLevel);	// 0 ok, -1 too low, +1 too high, 2 other error
	INT		CheckEnterItem		(INT iIndex);				// 0 has none; otherwise the cape level
	INT		CheckQuestItem		(INT iIndex);				// -1 none; otherwise the weapon level
	bool	CheckWalk			(INT iIndex, INT iMoveX, INT iMoveY);
	bool	CheckCanEnter		(INT iBridgeIndex);
	bool	CheckCanParty		(INT iBridgeIndex);
	bool	CheckPlayStart		(INT iBridgeIndex);
	bool	CheckQuestItemSerial(INT iBridgeIndex, CMapItem * lpItem);
	bool	CheckUserHaveUlimateWeapon (INT iIndex);

	/* 블러드캐슬 스케쥴링 관련 함수들 */
	void	Run();											// 0.96.40: timer de 100 ms (WM_TIMER 0x3EC)
	void	Init (bool bEVENT_ENABLE = TRUE);
	void	Load (char* filename);							// 스크립트를 읽어서 필요한 데이터를 저장한다.
	void	LoadItemDropRate ();							// 0.96.40: 0x00492730
	void	SetState (INT iBridgeIndex, INT iBC_STATE);		// 특정 다리의 스케쥴러를 특정 상태로 변경한다.

private:
	void	CheckSync			(INT iBridgeIndex);
	void	ClearBridgeData		(INT iBridgeIndex);

	void	ProcState_None		(INT iBridgeIndex);
	void	ProcState_Closed	(INT iBridgeIndex);
	void	ProcState_Playing	(INT iBridgeIndex);
	void	ProcState_PlayEnd	(INT iBridgeIndex);

	void	SetState_None		(INT iBridgeIndex);
	void	SetState_Closed		(INT iBridgeIndex);
	void	SetState_Playing	(INT iBridgeIndex);
	void	SetState_PlayEnd	(INT iBridgeIndex);

public:
	BLOODCASTLE_BRIDGE m_BridgeData [MAX_BLOODCASTLE_BRIDGE_COUNT];		// +0x004 블러드캐슬 다리 구조체

private:
	BYTE	m_Reserved0E44[0x30];							// +0xE44: no access in the binary
	bool	m_bBC_EVENT_ENABLE;								// +0xE74 이벤트를 할것인가 아닌가 ?

	INT		m_iBC_TIME_MIN_OPEN;							// +0xE78 개방시간 (분) -> 몇분 전에 개방할 것인가?
	INT		m_iBC_TIME_MIN_PLAY;							// +0xE7C 게임시간	(분)
	INT		m_iBC_TIME_MIN_REST;							// +0xE80 게임 후 휴식시간	(분)

	INT		m_iBC_NORMAL_ITEM_DROP;							// +0xE84 몬스터들의 일반아이템 드롭율
	INT		m_iBC_EXCEL_ITEM_DROP;							// +0xE88 몬스터들의 엑셀아이템 드롭율
	INT		m_iBC_MONSTER_REGEN;							// +0xE8C 몬스터 리젠시간 (ms)
};

extern CBloodCastle g_BloodCastle;

#endif // !defined(AFX_BLOODCASTLE_H__B6D64999_D5F0_453A_BBC9_A8567758D31D__INCLUDED_)
