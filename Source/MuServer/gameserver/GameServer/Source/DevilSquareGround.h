// DevilSquareGround.h: interface for the CDevilSquareGround class.
//
// 0.96.40: layout from the binary. T17 brought what the DevilSquare.dat reader uses (Init, Set, SetBoss,
// SetBonus); T46, the rest of the event (player limit, bosses, ranking). S5.4 names
// (DevilSquareGround.h), without the #ifdefs later than 0.96.40.
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_DEVILSQUAREGROUND_H__4FC6F46A_C499_4AD3_A92A_B67AE8697DB7__INCLUDED_)
#define AFX_DEVILSQUAREGROUND_H__4FC6F46A_C499_4AD3_A92A_B67AE8697DB7__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <stddef.h>
#include "..\\Include\\Prodef.h"
#include "..\\Common\\Winutil.h"
#include "User.h"
#include "Protocol.h"

#define MAX_DEVILSQUARE						4		// 0.96.40: o DevilSquare_Load (0x0042E710) inicia 4
#define MAX_DEVILSQUAREMONSTERCOUNT			15
#define MAX_DEVILSQUARE_OBJCOUNT			20		// 0.96.40: 0x90 refuses with 20 in the square (0x00429390)

typedef struct
{
	BYTE		m_Type;					// 몬스터 Type
	int			m_RegenStartTime;		// Regen 시작시간
	int	 	    m_RegenEndTime;			// Regen 끝시간
}DevilSquareMonsterInfo, *LPDevilSquareMonsterInfo;

typedef struct
{
	BYTE		m_Type;					// 몬스터 Type
	int			m_RegenStartTime;		// Regen 시작시간
	int	 	    m_RegenEndTime;			// Regen 끝시간 (SetBoss does not write it)
	int			X;
	int			Y;
	int			TX;
	int			TY;
}DevilSquareBossMonsterInfo, *LPDevilSquareBossMonsterInfo;

static_assert(sizeof(DevilSquareMonsterInfo) == 0x0C, "DevilSquareMonsterInfo: passo 0xC no Set (0x00431920)");
static_assert(sizeof(DevilSquareBossMonsterInfo) == 0x1C, "DevilSquareBossMonsterInfo: passo 0x1C no SetBoss (0x004319C0)");
static_assert(offsetof(DevilSquareBossMonsterInfo, X) == 0x0C, "DevilSquareBossMonsterInfo::X");

// 0.96.40: in the binary it is a VC6 vector<LPOBJECTSTRUCT>, 16 bytes (allocator, _First, _Last,
// _End). Today's vector does not have that size, so the list is this one, with the same layout and only
// what the event uses (clear, push_back, size, begin, end).
class DevilSquareRankList
{
	BYTE				allocator;
	LPOBJECTSTRUCT*		_First;
	LPOBJECTSTRUCT*		_Last;
	LPOBJECTSTRUCT*		_End;

public:
	DevilSquareRankList();
	~DevilSquareRankList();

	void				clear()	{ _Last = _First; }
	void				push_back(LPOBJECTSTRUCT lpObj);
	int					size()	{ return (int)(_Last-_First); }
	LPOBJECTSTRUCT*		begin()	{ return _First; }
	LPOBJECTSTRUCT*		end()	{ return _Last; }
};

static_assert(sizeof(DevilSquareRankList) == 0x10, "DevilSquareRankList: vector do VC6, 16 bytes");

// 0.96.40: 0x3E4 bytes (stride of m_DevilSquareGround in DevilSquare_Load). The static_assert of each
// field is in the constructor, because the fields are private.
class CDevilSquareGround
{
	// 리젠될 몬스터 정보
	DevilSquareMonsterInfo			m_DevilSquareMonsterInfo[MAX_DEVILSQUAREMONSTERCOUNT];		// +0x004
	// 리젠될 보스 몬스터정보
	DevilSquareBossMonsterInfo		m_DevilSquareBossMonsterInfo[MAX_DEVILSQUAREMONSTERCOUNT];	// +0x0B8
	// 순위집계용 임시 테이블
	DevilSquareRankList				m_DevilSquareRankList;		// +0x25C
	// 순위집계 저장용 임시테이블 (0x10D bytes, mais 3 de alinhamento)
	PMSG_DEVILSQUARERESULT			m_DevilSquareScoreInfoTOP10;	// +0x26C
	// 광장 번호
	int								m_iIndex;					// +0x37C
	// 보너스 점수
	int								m_Bonus[4][2];				// +0x380
	// 광장의 인원수
	long							m_dwObjCount;				// +0x3A0
	// 0.96.40: only the destructor (0x00431730) fills this table; with the server running it is zero.
	int								m_BonusScoreTable[4][4];	// +0x3A4

public:
	CDevilSquareGround();
	virtual ~CDevilSquareGround();

	void		Init(int Index);
	void		Clear();
	// 보너스 점수를 설정
	void		SetBonus(int index, int zen, int exp);
	// 리젠될 몬스터 설정
	void		Set(BYTE type, int starttime, int endtime);
	// 보스 몬스터(한번만 등장) 설정
	void		SetBoss(BYTE type, int starttime, int x, int y, int tx, int ty);

	// 유저 카운트를 증가시킨다
	void		IncObjCount();
	long		GetObjCount();

	// 보스 몬스터 리젠
	void		RegenBossMonster(int currtime);
	// 현재 시간에 리스폰 될수 있는 Monster Type을 돌려준다
	BYTE		GetMonsterType(int currtime);

	// 랭킹 정보를 전송한다
	void		SendRankingInfo(LPOBJECTSTRUCT lpObj);

	// 점수를 클리어
	void		ClearScore();
	// 점수 정렬
	void		SortScore();
	// 정수 정렬을 위해서 객체 삽입
	void		InsertObj(LPOBJECTSTRUCT lpObj);
	// 각각의 객체에게 점수 전송
	void		SendScore();
};

#endif // !defined(AFX_DEVILSQUAREGROUND_H__4FC6F46A_C499_4AD3_A92A_B67AE8697DB7__INCLUDED_)
