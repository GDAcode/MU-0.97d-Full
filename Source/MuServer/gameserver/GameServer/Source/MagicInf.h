// MagicInf.h: interface for the CMagicInf class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_MAGICINF_H__3262D332_59D0_42C0_9C99_57C7BC827C81__INCLUDED_)
#define AFX_MAGICINF_H__3262D332_59D0_42C0_9C99_57C7BC827C81__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

class CMagicInf  
{
public:
	BYTE	m_Level;			// 마법 레벨
	BYTE	m_Skill;			// 마법 종류
	int     m_DamageMin;
	int     m_DamageMax;

public:
	CMagicInf();
	virtual ~CMagicInf();

	BOOL IsMagic();
	void Init();
	void Clear();
	int  Set(BYTE aType, BYTE aIndex, BYTE aLevel);
	int  Set(BYTE aSkill, BYTE aLevel);
	int  GetDamage();
};

extern int GetSkillNumberInex(int type, int Index, int level);

extern void MagicByteConvert(LPBYTE buf, CMagicInf Magici[], int maxmagic);
extern CMagicInf	DefMagicInf[];

#endif // !defined(AFX_MAGICINF_H__3262D332_59D0_42C0_9C99_57C7BC827C81__INCLUDED_)
