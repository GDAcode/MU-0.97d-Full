// MagicDamage.h: interface for the CMagicDamage class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_MAGICDAMAGE_H__46975186_DBC4_428B_9854_61414B8B3BF4__INCLUDED_)
#define AFX_MAGICDAMAGE_H__46975186_DBC4_428B_9854_61414B8B3BF4__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


//번호		이름	필요레벨	사용마나량	거리

// 0.96.40: 0x4404 bytes (MagicDamageC at 0x04B9DCA8; the tokenizer globals start at
// 0x04BA20AC). Layout from Set (0x0043ACD0); names from S5.4. Each field's static_assert is in the
// constructor, because the fields are private.
class CMagicDamage
{
private :
	int  m_Damage[MAX_SKILL];						// +0x0004
	char m_Name[MAX_SKILL][50];						// +0x0404 (era [20] no 0.78.02)
	BYTE m_rLevel[MAX_SKILL];						// +0x3604
	WORD m_Mana[MAX_SKILL];							// +0x3704 (era BYTE)
	BYTE m_Distance[MAX_SKILL];						// +0x3904
	int  m_RequireEnergy[MAX_SKILL];				// +0x3A04
	BYTE m_RequireClass[MAX_SKILL][MAX_CLASSTYPE];	// +0x3E04
	WORD m_BrainPower[MAX_SKILL];					// +0x4204: AG cost (new column of skill(kor).txt)

	//int  m_Index[MAX_SKILL];	// 마법책 인덱스 (어떤 마법인가를 알려줌)
	int  Get(int skill);
	void Set(char *name, int skill, int damage, int rlevel, int mana, int bp, int dis, BYTE * ReqClass, int rEnergy);


public:
	CMagicDamage();
	virtual ~CMagicDamage();


	void Init();
	void LogSkillList(char *filename="..\\data\\skill.txt");
	void LogSkillNameList(char *filename);
	int  SkillGet(int skill);
	int  SkillGetMana(int skill);
	int  SkillGetRequireEnergy(int skill);
	int  SkillGetRequireClass(int Cclass, int skill);
	int  SkillGetRequireClass(int Cclass, int ChangeUP, int skill);	// 0.96.40 (0x0043B4C0)
	int  SkillGetBP(int skill);										// 0.96.40 (0x0043B320)
};

extern CMagicDamage	MagicDamageC;

#endif // !defined(AFX_MAGICDAMAGE_H__46975186_DBC4_428B_9854_61414B8B3BF4__INCLUDED_)
