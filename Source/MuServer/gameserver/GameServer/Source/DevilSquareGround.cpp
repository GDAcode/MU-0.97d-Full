// DevilSquareGround.cpp: implementation of the CDevilSquareGround class.
//
// 0.96.40: T17 brought what the DevilSquare.dat reader uses; T46, the rest (player limit, bosses
// and ranking). S5.4 body, checked function by function against the binary.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include <algorithm>
#include "DevilSquareGround.h"

#include "MonsterSetBase.h"
#include "Gamemain.h"
#include "DevilSquare.h"

extern CMonsterSetBase	gMSetBase;

// 0x004315C0: sorts by score; on a tie, the lower level comes first.
bool DevilSquareScoreSort(const LPOBJECTSTRUCT& lhs, const LPOBJECTSTRUCT& rhs)
{
	if( lhs->m_nEventScore == rhs->m_nEventScore )
	{	// 점수가 같으면 레벨이 낮은 사람이 우선
		if( lhs->Level < rhs->Level )
		{
			return TRUE;
		}
		else
		{
			return FALSE;
		}
	}

	if( lhs->m_nEventScore > rhs->m_nEventScore )
		return TRUE;
	return FALSE;
}

DevilSquareRankList::DevilSquareRankList()
{
	allocator = 0;
	_First = NULL;
	_Last = NULL;
	_End = NULL;
}

DevilSquareRankList::~DevilSquareRankList()
{
	if( _First != NULL ) free(_First);
	_First = NULL;
	_Last = NULL;
	_End = NULL;
}

void DevilSquareRankList::push_back(LPOBJECTSTRUCT lpObj)
{
	if( _Last == _End )
	{
		int count = (int)(_Last-_First);
		int newsize = ( count == 0 ) ? MAX_DEVILSQUARE_OBJCOUNT : count*2;
		LPOBJECTSTRUCT* p = (LPOBJECTSTRUCT*)realloc(_First, sizeof(LPOBJECTSTRUCT)*newsize);
		if( p == NULL ) return;
		_First = p;
		_Last = p+count;
		_End = p+newsize;
	}
	*_Last = lpObj;
	_Last++;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

// 0x00431660: builds the ranking vector (+0x25C, T46), sets the vtable and calls Init(0).
CDevilSquareGround::CDevilSquareGround()
{
	static_assert(sizeof(CDevilSquareGround) == 0x3E4, "CDevilSquareGround: 0x3E4 bytes no 0.96.40");
	static_assert(offsetof(CDevilSquareGround, m_DevilSquareMonsterInfo) == 0x004, "CDevilSquareGround::m_DevilSquareMonsterInfo");
	static_assert(offsetof(CDevilSquareGround, m_DevilSquareBossMonsterInfo) == 0x0B8, "CDevilSquareGround::m_DevilSquareBossMonsterInfo");
	static_assert(offsetof(CDevilSquareGround, m_DevilSquareRankList) == 0x25C, "CDevilSquareGround::m_DevilSquareRankList");
	static_assert(offsetof(CDevilSquareGround, m_DevilSquareScoreInfoTOP10) == 0x26C, "CDevilSquareGround::m_DevilSquareScoreInfoTOP10");
	static_assert(offsetof(CDevilSquareGround, m_iIndex) == 0x37C, "CDevilSquareGround::m_iIndex");
	static_assert(offsetof(CDevilSquareGround, m_Bonus) == 0x380, "CDevilSquareGround::m_Bonus");
	static_assert(offsetof(CDevilSquareGround, m_dwObjCount) == 0x3A0, "CDevilSquareGround::m_dwObjCount");
	static_assert(offsetof(CDevilSquareGround, m_BonusScoreTable) == 0x3A4, "CDevilSquareGround::m_BonusScoreTable");

	Init(0);
}

// 0x00431730. In the binary it is the destructor that fills the weight table per class and square, so
// InsertObj always adds zero while the server is up.
CDevilSquareGround::~CDevilSquareGround()
{
	// 광장 사냥점수 가중치 테이블
	m_BonusScoreTable[CLASS_WIZARD][0] = 0;
	m_BonusScoreTable[CLASS_WIZARD][1] = 0;
	m_BonusScoreTable[CLASS_WIZARD][2] = 0;
	m_BonusScoreTable[CLASS_WIZARD][3] = 170;

	m_BonusScoreTable[CLASS_KNIGHT][0] = 20;
	m_BonusScoreTable[CLASS_KNIGHT][1] = 90;
	m_BonusScoreTable[CLASS_KNIGHT][2] = 120;
	m_BonusScoreTable[CLASS_KNIGHT][3] = 400;

	m_BonusScoreTable[CLASS_ELF][0] = 10;
	m_BonusScoreTable[CLASS_ELF][1] = 10;
	m_BonusScoreTable[CLASS_ELF][2] = 10;
	m_BonusScoreTable[CLASS_ELF][3] = 200;

	m_BonusScoreTable[CLASS_MAGUMSA][0] = 0;
	m_BonusScoreTable[CLASS_MAGUMSA][1] = 0;
	m_BonusScoreTable[CLASS_MAGUMSA][2] = 0;
	m_BonusScoreTable[CLASS_MAGUMSA][3] = 0;
}

// 0x00431870
void CDevilSquareGround::Init(int Index)
{
	m_dwObjCount = 0;
	m_iIndex = Index;
	memset(m_DevilSquareMonsterInfo, 0xff, sizeof(DevilSquareMonsterInfo)*MAX_DEVILSQUAREMONSTERCOUNT);
	memset(m_DevilSquareBossMonsterInfo, 0xff, sizeof(DevilSquareBossMonsterInfo)*MAX_DEVILSQUAREMONSTERCOUNT);
}

// 0x004318F0
void CDevilSquareGround::Clear()
{
	m_dwObjCount = 0;
}

// 0x00431920
void CDevilSquareGround::Set(BYTE type, int starttime, int endtime)
{
	for( int i  = 0 ; i < MAX_DEVILSQUAREMONSTERCOUNT; i++)
	{
		if( m_DevilSquareMonsterInfo[i].m_Type == 0xff )
		{
			m_DevilSquareMonsterInfo[i].m_Type = type;
			m_DevilSquareMonsterInfo[i].m_RegenStartTime = starttime;
			m_DevilSquareMonsterInfo[i].m_RegenEndTime = endtime;
			return;
		}
	}
}

// 0x004319C0
void CDevilSquareGround::SetBoss(BYTE type, int starttime, int x, int y, int tx, int ty)
{
	for( int i  = 0 ; i < MAX_DEVILSQUAREMONSTERCOUNT; i++)
	{
		if( m_DevilSquareBossMonsterInfo[i].m_Type == 0xff )
		{
			m_DevilSquareBossMonsterInfo[i].m_Type = type;
			m_DevilSquareBossMonsterInfo[i].m_RegenStartTime = starttime;
			m_DevilSquareBossMonsterInfo[i].X = x;
			m_DevilSquareBossMonsterInfo[i].Y = y;
			m_DevilSquareBossMonsterInfo[i].TX = tx;
			m_DevilSquareBossMonsterInfo[i].TY = ty;
			return;
		}
	}
}

// 0x00431AC0. The reader calls SetBonus(rank, exp, zen): the S5.4 parameter names are
// swapped, but what goes to each position is the same as in the binary.
void CDevilSquareGround::SetBonus(int index, int zen, int exp)
{
	m_Bonus[index][0] = exp;
	m_Bonus[index][1] = zen;
}

// 0x00431B10
void CDevilSquareGround::IncObjCount()
{
	InterlockedIncrement(&m_dwObjCount);
}

// 0x00431B40
long CDevilSquareGround::GetObjCount()
{
	return m_dwObjCount;
}

// 0x00431B70: the boss spawns only once, at the set minute, inside the DevilSquare.dat box.
void CDevilSquareGround::RegenBossMonster(int currtime)
{
	for( int i  = 0 ; i < MAX_DEVILSQUAREMONSTERCOUNT; i++)
	{
		if( m_DevilSquareBossMonsterInfo[i].m_Type != 0xff )
		{
			if( currtime == m_DevilSquareBossMonsterInfo[i].m_RegenStartTime )
			{
				int n = gObjAdd();
				if( n >= 0 )
				{
					gObjSetMonster(n, m_DevilSquareBossMonsterInfo[i].m_Type);

					gObj[n].MapNumber = 9;
					gMSetBase.GetBoxPosition(gObj[n].MapNumber,
						m_DevilSquareBossMonsterInfo[i].X, m_DevilSquareBossMonsterInfo[i].Y,
						m_DevilSquareBossMonsterInfo[i].TX, m_DevilSquareBossMonsterInfo[i].TY,
						gObj[n].X,gObj[n].Y);

					LogAddTD("[DevilSquare] Boss %d %d %d create ", gObj[n].MapNumber, gObj[n].X, gObj[n].Y);

					gObj[n].TX = gObj[n].X;
					gObj[n].TY = gObj[n].Y;
					gObj[n].MTX = gObj[n].X;
					gObj[n].MTY = gObj[n].Y;
					gObj[n].StartX = (BYTE)gObj[n].X;
					gObj[n].StartY = (BYTE)gObj[n].Y;

					gObj[n].m_bDevilSquareIndex = m_iIndex;

					gObj[n].DieRegen	= 0;

					// 악마의 광장에서 보스 몬스터를 구분하기 위해 위치테이블의 값은 -1로 설정
					gObj[n].m_PosNum = -1;
					gObj[n].Live	= 1;
					gObj[n].m_State	= OBJST_CREATE;
				}
			}
		}
	}
}

// 0x00431F30: picks one of the valid types for the minute at random.
BYTE CDevilSquareGround::GetMonsterType(int currtime)
{
	BYTE	sTemp[MAX_DEVILSQUAREMONSTERCOUNT];
	int icount = 0;

	for( int i  = 0 ; i < MAX_DEVILSQUAREMONSTERCOUNT; i++)
	{
		if( m_DevilSquareMonsterInfo[i].m_Type != 0xff )
		{
			if( currtime >= m_DevilSquareMonsterInfo[i].m_RegenStartTime &&
				currtime <= m_DevilSquareMonsterInfo[i].m_RegenEndTime )
			{
				sTemp[icount++] = m_DevilSquareMonsterInfo[i].m_Type;
			}
		}
	}

	if( icount == 0 )
		return 0xff;

	return sTemp[rand()%icount];
}

// 0x00432000
void CDevilSquareGround::ClearScore()
{
	m_DevilSquareRankList.clear();
}

// 0x00432030. VC6's sort is not today's: between two players with the same score and the same
// level the order may come out different from the binary's.
void CDevilSquareGround::SortScore()
{
	std::sort(m_DevilSquareRankList.begin(), m_DevilSquareRankList.end(), DevilSquareScoreSort);
}

// 0x00432080
void CDevilSquareGround::InsertObj(LPOBJECTSTRUCT lpObj)
{
	if( lpObj->Authority != AUTHORITY_ADMIN )
	{	// 운영자는 점수에 포함되지 않는다
		// 가중치 적용
		if( lpObj->Class >= 0 && lpObj->Class < 4 &&
			lpObj->m_bDevilSquareIndex >= 0 && lpObj->m_bDevilSquareIndex < 4 )
		{
			lpObj->m_nEventScore += m_BonusScoreTable[lpObj->Class][lpObj->m_bDevilSquareIndex]/100;
		}
		m_DevilSquareRankList.push_back(lpObj);
	}
}

// 0x00432170: builds the 0x93 with the top ten and sends it to each one in the square, with their
// position, experience and zen in record 0.
void CDevilSquareGround::SendScore()
{
	if( m_DevilSquareRankList.size() < 1 )
	{	// 데이터가 없다
		return;
	}

	BYTE count = 1;
	int iUserCount = m_DevilSquareRankList.size();

	LPOBJECTSTRUCT* Itor = m_DevilSquareRankList.begin();
	for( ; Itor != m_DevilSquareRankList.end(); ++Itor)
	{
		memcpy(m_DevilSquareScoreInfoTOP10.Score[count].Name, (*Itor)->Name, 10);
		m_DevilSquareScoreInfoTOP10.Score[count].TotalScore = (*Itor)->m_nEventScore;

		if( iUserCount <= 6 )
		{
			if( count < 3 )
			{
				m_DevilSquareScoreInfoTOP10.Score[count].BonusZen = m_Bonus[count-1][0];
				m_DevilSquareScoreInfoTOP10.Score[count].BonusExp = m_Bonus[count-1][1];
			}
			else
			{
				m_DevilSquareScoreInfoTOP10.Score[count].BonusZen = m_Bonus[3][0];
				m_DevilSquareScoreInfoTOP10.Score[count].BonusExp = m_Bonus[3][1];
			}
		}
		else
		{
			int rate = ((count*100)/iUserCount);
			if( count == 1 )
			{	// 일등
				m_DevilSquareScoreInfoTOP10.Score[count].BonusZen = m_Bonus[0][0];
				m_DevilSquareScoreInfoTOP10.Score[count].BonusExp = m_Bonus[0][1];
			}
			else if( rate <= 30 )
			{	// 30%내
				m_DevilSquareScoreInfoTOP10.Score[count].BonusZen = m_Bonus[1][0];
				m_DevilSquareScoreInfoTOP10.Score[count].BonusExp = m_Bonus[1][1];
			}
			else if( rate <= 50 )
			{	// 50%내
				m_DevilSquareScoreInfoTOP10.Score[count].BonusZen = m_Bonus[2][0];
				m_DevilSquareScoreInfoTOP10.Score[count].BonusExp = m_Bonus[2][1];
			}
			else
			{	// 나머지
				m_DevilSquareScoreInfoTOP10.Score[count].BonusZen = m_Bonus[3][0];
				m_DevilSquareScoreInfoTOP10.Score[count].BonusExp = m_Bonus[3][1];
			}
		}
		count++;
		if( count >= 10 )
			break;
	}

	m_DevilSquareScoreInfoTOP10.Count = count;
	int	iSize = 3+(sizeof(DevilSquareScoreInfo)*count)+2;
	PHeadSetB((LPBYTE)&m_DevilSquareScoreInfoTOP10, 0x93, iSize);

	count = 1;
	Itor = m_DevilSquareRankList.begin();

	LogAddTD("[DevilSquare] Rank [%d]", m_iIndex);
	for( ; Itor != m_DevilSquareRankList.end(); ++Itor)
	{
		if( iUserCount <= 6 )
		{
			if( count < 3 )
			{
				m_DevilSquareScoreInfoTOP10.Score[0].BonusZen = m_Bonus[count-1][0];
				m_DevilSquareScoreInfoTOP10.Score[0].BonusExp = m_Bonus[count-1][1];
			}
			else
			{
				m_DevilSquareScoreInfoTOP10.Score[0].BonusZen = m_Bonus[3][0];
				m_DevilSquareScoreInfoTOP10.Score[0].BonusExp = m_Bonus[3][1];
			}
		}
		else
		{
			int rate = ((count*100)/iUserCount);
			if( count == 1 )
			{	// 일등
				m_DevilSquareScoreInfoTOP10.Score[0].BonusZen = m_Bonus[0][0];
				m_DevilSquareScoreInfoTOP10.Score[0].BonusExp = m_Bonus[0][1];
			}
			else if( rate <= 30 )
			{	// 30%내
				m_DevilSquareScoreInfoTOP10.Score[0].BonusZen = m_Bonus[1][0];
				m_DevilSquareScoreInfoTOP10.Score[0].BonusExp = m_Bonus[1][1];
			}
			else if( rate <= 50 )
			{	// 50%내
				m_DevilSquareScoreInfoTOP10.Score[0].BonusZen = m_Bonus[2][0];
				m_DevilSquareScoreInfoTOP10.Score[0].BonusExp = m_Bonus[2][1];
			}
			else
			{	// 나머지
				m_DevilSquareScoreInfoTOP10.Score[0].BonusZen = m_Bonus[3][0];
				m_DevilSquareScoreInfoTOP10.Score[0].BonusExp = m_Bonus[3][1];
			}
		}

		(*Itor)->Experience += m_DevilSquareScoreInfoTOP10.Score[0].BonusExp;
		gObjLevelUp((*Itor), m_DevilSquareScoreInfoTOP10.Score[0].BonusExp);

		(*Itor)->m_nEventMoney = m_DevilSquareScoreInfoTOP10.Score[0].BonusZen;
		(*Itor)->Money = gObjMoneyAddCapped((*Itor)->Money, (*Itor)->m_nEventMoney);	// SECURITY FIX (2026-12-02): capped, int zen used to wrap to negative

		// 돈을 보내고,
		GCMoneySend((*Itor)->m_Index, (*Itor)->Money);
		// 경험치를 보내고,
		GCKillPlayerExpSend((*Itor)->m_Index, 0xffff, m_DevilSquareScoreInfoTOP10.Score[0].BonusExp, 0, 0);
		// 랭킹서버에 정보를 보낸다
		SendRankingInfo((*Itor));

		LogAddTD("Rank :[%d] : [%s][%s][%d][%d][%d]", count, (*Itor)->AccountID, (*Itor)->Name, (*Itor)->m_nEventMoney, (*Itor)->m_nEventExp, (*Itor)->m_nEventScore);

		memcpy(m_DevilSquareScoreInfoTOP10.Score[0].Name, (*Itor)->Name, 10);
		m_DevilSquareScoreInfoTOP10.Score[0].TotalScore = (*Itor)->m_nEventScore;
		m_DevilSquareScoreInfoTOP10.MyRank = count++;

		DataSend((*Itor)->m_Index, (LPBYTE)&m_DevilSquareScoreInfoTOP10, iSize);

		(*Itor)->m_nEventScore = 0;
		(*Itor)->m_nEventMoney = 0;
		(*Itor)->m_nEventExp = 0;
	}
}

// 0x00432900: a player's score for the Ranking Server (C1 01, 0x28 bytes).
void CDevilSquareGround::SendRankingInfo(LPOBJECTSTRUCT lpObj)
{
	if( lpObj->m_nEventScore <= 0 )
		return;

	PMSG_ANS_EVENTUSERSCORE pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x01;
	pMsg.h.size		= sizeof( pMsg );

	pMsg.Score	= lpObj->m_nEventScore;
	pMsg.SquareNum = lpObj->m_bDevilSquareIndex;
	pMsg.Class = lpObj->Class;
	pMsg.ServerCode=gGameServerCode;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_IDSTRING);
	memcpy(pMsg.GameID,    lpObj->Name, MAX_IDSTRING);

	DataSendRank((char*)&pMsg, pMsg.h.size);
}
