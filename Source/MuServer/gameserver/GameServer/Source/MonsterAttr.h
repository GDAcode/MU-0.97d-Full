// MonsterAttr.h: interface for the CMonsterAttr class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_MONSTERATTR_H__D5756E8D_828C_44CA_9C77_568100DFAC1C__INCLUDED_)
#define AFX_MONSTERATTR_H__D5756E8D_828C_44CA_9C77_568100DFAC1C__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <stddef.h>

#define MAX_MONSTERATTRIBUTE	255

typedef struct
{
	int  m_Index;
	int  m_Rate;
	char m_Name[20];
	int  m_Level;
	int  m_Hp;
	int  m_Mp;
	int  m_DamageMin;
	int  m_DamageMax;
	int  m_Defense;
	int  m_MagicDefense;
	int  m_AttackRating;
	int  m_Successfulblocking;
	int  m_MoveRange;			// 이동범위
	int  m_AttackRange;			// 공격범위	
	int	 m_AttackType;			// 공격형태
	int  m_ViewRange;			// 적을 범위안에서 찾을때 사용하는 범위
	int  m_MoveSpeed;
	int  m_AttackSpeed;
	int  m_RegenTime;
	int  m_Attribute;			// 몬스터 속성
	int  m_ItemRate;
	int  m_MoneyRate;
	int  m_MaxItemLevel;		// 떨어트리는 아이템 레벨 한계를 준다.
	BYTE m_Resistance[MAX_RESISTANCE];
	DWORD m_MonsterSkill;		// 0.96.40: coluna "skill" do Monster.txt (MONSTER_SKILL do S5.4)

} MONSTER_ATTRIBUTE, *LPMONSTER_ATTRIBUTE;

// 0.96.40: stride 0x74 in LoadAttr (0x0040B400), 255 entries. The offsets also match what
// gObjSetMonster (0x0045E6C0) reads from the attribute.
static_assert(sizeof(MONSTER_ATTRIBUTE) == 0x74, "MONSTER_ATTRIBUTE: 0x74 bytes no 0.96.40");
static_assert(offsetof(MONSTER_ATTRIBUTE, m_Name) == 0x08, "MONSTER_ATTRIBUTE::m_Name");
static_assert(offsetof(MONSTER_ATTRIBUTE, m_Level) == 0x1C, "MONSTER_ATTRIBUTE::m_Level");
static_assert(offsetof(MONSTER_ATTRIBUTE, m_Hp) == 0x20, "MONSTER_ATTRIBUTE::m_Hp");
static_assert(offsetof(MONSTER_ATTRIBUTE, m_MoveRange) == 0x40, "MONSTER_ATTRIBUTE::m_MoveRange");
static_assert(offsetof(MONSTER_ATTRIBUTE, m_AttackRange) == 0x44, "MONSTER_ATTRIBUTE::m_AttackRange");
static_assert(offsetof(MONSTER_ATTRIBUTE, m_AttackType) == 0x48, "MONSTER_ATTRIBUTE::m_AttackType");
static_assert(offsetof(MONSTER_ATTRIBUTE, m_MaxItemLevel) == 0x68, "MONSTER_ATTRIBUTE::m_MaxItemLevel");
static_assert(offsetof(MONSTER_ATTRIBUTE, m_Resistance) == 0x6C, "MONSTER_ATTRIBUTE::m_Resistance");
static_assert(offsetof(MONSTER_ATTRIBUTE, m_MonsterSkill) == 0x70, "MONSTER_ATTRIBUTE::m_MonsterSkill");

class CMonsterAttr
{
public :
	MONSTER_ATTRIBUTE m_MonsterAttr[MAX_MONSTERATTRIBUTE];

public:
	LPMONSTER_ATTRIBUTE GetAttr(int aClass);

	void LoadAttr(char *filename);
	CMonsterAttr();
	virtual ~CMonsterAttr();

};

// LoadAttr and GetAttr (0x0040B390) only use this+4 + n*0x74, n < 255. I found no global right after
// gMAttr (0x0634D8E8) that proves the end of the object: the size is the 0.78.02 one with the new stride.
static_assert(offsetof(CMonsterAttr, m_MonsterAttr) == 0x04, "CMonsterAttr::m_MonsterAttr");
static_assert(sizeof(CMonsterAttr) == 0x7390, "CMonsterAttr: vtable + 255 x 0x74");

#endif // !defined(AFX_MONSTERATTR_H__D5756E8D_828C_44CA_9C77_568100DFAC1C__INCLUDED_)
