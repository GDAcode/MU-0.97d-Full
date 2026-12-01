// ObjUseSkill.h: skill use by player and monster (0.96.40).
//
// In 0.78.02 this was gObjSkillUsed and the gObjSkill* in user.cpp. In binary 0.96.40 they are methods
// of a class with no data (thiscall with unused this); names are those of S5.4's CObjUseSkill.
//////////////////////////////////////////////////////////////////////

#if !defined(OBJUSESKILL_H__INCLUDED_)
#define OBJUSESKILL_H__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

class CObjUseSkill
{
public:
	BOOL	SpeedHackCheck(int aIndex);											// 0x004573C0
	BOOL	EnableSkill(BYTE Skill);											// 0x00457680
	int		GetUseMana(int aIndex, CMagicInf *lpMagic);							// 0x00457820
	int		GetUseBP(int aIndex, CMagicInf *lpMagic);							// 0x004578D0
	void	UseSkill(int aIndex, CMagicInf *lpMagic, BYTE x, BYTE y, BYTE dir);	// 0x00457970
	void	UseSkill(int aIndex, int aTargetIndex, CMagicInf *lpMagic);			// 0x00457B30
	BOOL	RunningSkill(int aIndex, int aTargetIndex, CMagicInf *lpMagic);		// 0x00457C70

	void	MaGumSkillDefenseDown(int aIndex, int aTargetIndex, int skill_level);	// 0x00458100
	void	KnightSkillAddLife(int aIndex, int skill_level);					// 0x00458210
	void	WizardMagicDefense(int aIndex, int aTargetIndex, int skill_level);	// 0x004586E0
	void	SkillDefense(int aIndex, int aTargetIndex, int skill_level);		// 0x00458840
	void	SkillAttack(int aIndex, int aTargetIndex, int skill_level);			// 0x004589D0
	void	SkillHealing(int aIndex, int aTargetIndex, int skill_level);		// 0x00458E40
};

extern CObjUseSkill gObjUseSkill;

#endif // !defined(OBJUSESKILL_H__INCLUDED_)
