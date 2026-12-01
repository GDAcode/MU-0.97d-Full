// MonsterItemMng.h: lists of items monsters drop, one per monster level (0.96.40).
//
// In 0.78.02 the drop came from each monster's inventory. In the 0.96.40 binary the regular drop comes from these
// lists (MonsterItemMng in Ghidra; S5.4 names). Object layout in the binary: +0x004 the 150
// pointers, +0x25C the 150 counts, +0x4B4 the name of the monster being built.
//////////////////////////////////////////////////////////////////////

#if !defined(MONSTERITEMMNG_H__INCLUDED_)
#define MONSTERITEMMNG_H__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAX_LEVEL_MONSTER				150
#define MAX_MONSTER_LEVEL_ITEM_COUNT	1000

class CMonsterItemMng
{
public:
	CMonsterItemMng();
	virtual ~CMonsterItemMng();

	void	Init();																	// 0x0040BF50
	void	Clear();
	BYTE	InsertItem(int monsterlevel, int type, int index, int itemlevel, int op1, int op2, int op3);	// 0x0040C190
	CItem *	GetItem(int monsterlevel);												// 0x0040C2C0
	void	gObjGiveItemSearch(int monsterlevel, int maxlevel);						// 0x0040C340

private:
	CItem *	m_MonsterInvenItems[MAX_LEVEL_MONSTER];
	int		m_iMonsterInvenItemCount[MAX_LEVEL_MONSTER];
	char	MonsterName[255];
};

extern CMonsterItemMng g_MonsterItemMng;

#endif // !defined(MONSTERITEMMNG_H__INCLUDED_)
