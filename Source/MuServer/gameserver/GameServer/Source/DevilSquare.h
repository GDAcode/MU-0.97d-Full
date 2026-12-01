// DevilSquare.h: interface for the CDevilSquare class.
//
// 0.96.40: binary layout. T17 brought the DevilSquare.dat reader (DevilSquare_Load,
// 0x0042E710); T46, the event (states, thread, entry, scoring). Names from S5.4 (DevilSquare.h),
// without the #ifdefs later than 0.96.40.
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_DEVILSQUARE_H__2C2B8B0C_8A1B_4B2E_9D63_5B0B8D6B1F3A__INCLUDED_)
#define AFX_DEVILSQUARE_H__2C2B8B0C_8A1B_4B2E_9D63_5B0B8D6B1F3A__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define		DEVILSQUARE_SEC		1000
#define		DEVILSQUARE_MIN		1000*60

#include "DevilSquareGround.h"

enum eDevilSquareState
{
	DevilSquare_CLOSE,		// 닫혔다
	DevilSquare_OPEN,		// 들어 갈수 있다
	DevilSquare_PLAYING		// 끝났다
};

// GS -> Ranking Server [0x01]: a player's score. 0x28 bytes in 0.96.40 (0x004306E0,
// 0x00432900). In S5.4 it is in cb_protocol.h.
typedef struct
{
	PBMSG_HEAD	h;
	char		AccountID[MAX_IDSTRING];	// +0x03
	char		GameID[MAX_IDSTRING];		// +0x0D
	int			ServerCode;					// +0x18
	int			Score;						// +0x1C
	int			Class;						// +0x20
	int			SquareNum;					// +0x24
} PMSG_ANS_EVENTUSERSCORE, *LPPMSG_ANS_EVENTUSERSCORE;

static_assert(sizeof(PMSG_ANS_EVENTUSERSCORE) == 0x28, "PMSG_ANS_EVENTUSERSCORE: 0x28 bytes no 0.96.40");
static_assert(offsetof(PMSG_ANS_EVENTUSERSCORE, ServerCode) == 0x18, "PMSG_ANS_EVENTUSERSCORE::ServerCode");

// GS -> Ranking Server [0x03]: heartbeat, every minute (0x004313D0).
typedef struct
{
	PBMSG_HEAD	h;
} PMSG_ANS_EVENTLIVE, *LPPMSG_ANS_EVENTLIVE;

// 0.96.40: 0x1000 bytes (g_DevilSquare at 0x04B9C800; the DevilSquare.cpp tokenizer globals
// start at 0x04B9D800). The static_assert of each field is in the constructor.
class CDevilSquare
{
	eDevilSquareState		m_eState;			// +0x04
	DWORD					m_iTime;			// +0x08
	int						m_iRemainTime;		// +0x0C 현재 남은 시간
	int						m_iremainTimeSec;	// +0x10 남은 시간 초(카운트를 위해서)
	BOOL					m_bSendTimeCount;	// +0x14
	BOOL					m_bQuit;			// +0x18
	BOOL					m_bFlag;			// +0x1C
	UINT					m_hThread;			// +0x20

public:
	int						m_iCloseTime;		// +0x24 광장이 닫혀 있는 시간(분단위)
	int						m_iOpenTime;		// +0x28 광장에 들어 갈수 있는 시간(분단위)
	int						m_iPlaytime;		// +0x2C 광장에서 게임하는 시간
	CDevilSquareGround		m_DevilSquareGround[MAX_DEVILSQUARE];	// +0x30
	int						m_BonusScoreTable[4][4];				// +0xFC0

public:
	CDevilSquare();
	virtual ~CDevilSquare();

	void		Init();

	// 광장의 현재 상태
	void					SetState(eDevilSquareState eState);
	eDevilSquareState		GetState(){return m_eState;}

	// 악마의 광장 동작
	BOOL		Run();

	// 남은 시간 얻는다
	int			GetRemainTime(){return m_iRemainTime;}

	// 몬스터 설정 및 정리
	void		SetMonster();
	void		ClearMonstr();

	// 광장에서의 몬스터 리젠 처리
	void		gDevilSquareMonsterRegen(LPOBJECTSTRUCT lpObj);

	// 악마의 광장에서 죽었을때 처리를 해준다
	void		DieProcDevilSquare(LPOBJECTSTRUCT lpObj);

	// 광장에서의 경험치 처리
	int			gObjMonsterExpSingle(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int dmg, int tot_dmg);

	void		gObjExpParty(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int AttackDamage, int MSBFlag);

	// 이벤트 몬스터 점수분배
	void		gObjMonsterScoreDivision(LPOBJECTSTRUCT lpMonObj, LPOBJECTSTRUCT lpObj, int AttackDamage, int MSBFlag);

	// 스크립트 로드
	void		Load(char* filename);
	// 점수 계산
	void		CalcScore();

	void		SetClose();

private:
	void		SetOpen();
	void		SetPlaying();

	void		ProcClose();
	void		ProcOpen();
	void		ProcPlaying();

	// 광장 이벤트 시작한다고 알림
	void		SendEventStartMsg();
	// 악마의 광장 아이템 정리
	void		ItemClear();

	void		CheckSync();
	void		SendLiveCall();

	// 점수를 초기화 한다
	void		gObjScoreClear();

	// 비정상적인 유저가 있는지 확인한다
	void		CheckInvalidUser();
};

extern CDevilSquare	g_DevilSquare;
extern void DevilSquareEventProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen);
extern void DataSendRank(char* pMsg, int size);

#endif // !defined(AFX_DEVILSQUARE_H__2C2B8B0C_8A1B_4B2E_9D63_5B0B8D6B1F3A__INCLUDED_)
