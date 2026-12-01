// MonsterSetBase.h: interface for the CMonsterSetBase class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_MONSTERSETBASE_H__80078AF6_D127_4DA9_98CE_1A6C89DF5A98__INCLUDED_)
#define AFX_MONSTERSETBASE_H__80078AF6_D127_4DA9_98CE_1A6C89DF5A98__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


#include <stddef.h>

// 0.96.40: 4200 positions (LoadSetBase 0x0040CFD0 and GetPosition 0x0040CBB0 compare against 0x1067).
#define MAX_MONSTER			4200
//#define MAX_CONNECTMON		30

typedef struct
{
	BYTE    m_ArrangeType;	// 몬스터 배치 타입
	BYTE    m_Type;
	BYTE	m_MapNumber;
	BYTE    m_Dis;		// 움직일수 있는 거리
	BYTE	m_X;
	BYTE	m_Y;
	BYTE	m_Dir;
	BYTE	m_W;	//
	BYTE	m_H;
} MONSTER_POSITION, *LPMONSTER_POSITION;



class CMonsterSetBase  
{
public:
	MONSTER_POSITION	m_Mp[MAX_MONSTER];
	int	m_Count;
public:
	void LoadSetBase(char *filename);
	CMonsterSetBase();
	virtual ~CMonsterSetBase();

	BOOL GetPosition(int TableNum, short MapNumber, short & x, short & y);
	BOOL GetBoxPosition(int mapnumber, int ax, int ay, int aw, int ah, short & mx, short& my);
	void SetBoxPosition(int TableNum, int mapnumber, int ax, int ay, int aw, int ah);

};

// 0.96.40: stride 9 per position starting at this+4 and m_Count at this+0x93AC. gMSetBase (0x06344538)
// ends where gMAttr (0x0634D8E8) starts: 0x93B0 bytes.
static_assert(sizeof(MONSTER_POSITION) == 9, "MONSTER_POSITION: 9 bytes");
static_assert(offsetof(MONSTER_POSITION, m_Dir) == 6, "MONSTER_POSITION::m_Dir");
static_assert(offsetof(MONSTER_POSITION, m_W) == 7, "MONSTER_POSITION::m_W");
static_assert(offsetof(CMonsterSetBase, m_Mp) == 0x04, "CMonsterSetBase::m_Mp");
static_assert(offsetof(CMonsterSetBase, m_Count) == 0x93AC, "CMonsterSetBase::m_Count");
static_assert(sizeof(CMonsterSetBase) == 0x93B0, "CMonsterSetBase: 0x93B0 bytes no 0.96.40");

#endif // !defined(AFX_MONSTERSETBASE_H__80078AF6_D127_4DA9_98CE_1A6C89DF5A98__INCLUDED_)
