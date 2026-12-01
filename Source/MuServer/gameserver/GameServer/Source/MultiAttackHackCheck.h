// MultiAttackHackCheck.h: anti-hack de multi-attack do 0.96.40 (CMultiAttackHackCheck).
//////////////////////////////////////////////////////////////////////

#if !defined(__MULTIATTACKHACKCHECK_H__)
#define __MULTIATTACKHACKCHECK_H__

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAX_MULTIATTACK_INFO	40

// 0.96.40: one record per target (0x102 bytes): the target index and a counter per attack serial.
typedef struct
{
	short	m_iTargetIndex;
	BYTE	m_Count[256];
} MULTIATTACK_HACKCHECK_INFO;

// 0.96.40: class with vtable (virtual destructor), m_iCount at +4 and the 40 records from +8.
// One object per player in gMultiAttackHackCheck (0x008D86D8).
class CMultiAttackHackCheck
{
public:
	CMultiAttackHackCheck();			// 0x0042D320
	virtual ~CMultiAttackHackCheck();

	void	Init();						// 0x0042D3D0
	BOOL	Insert(int aTargetIndex, BYTE SkillNumber, BYTE Serial);	// 0x0042D460

private:
	int		m_iCount;
	MULTIATTACK_HACKCHECK_INFO	m_Entry[MAX_MULTIATTACK_INFO];
};

extern CMultiAttackHackCheck	gMultiAttackHackCheck[];

#endif // !defined(__MULTIATTACKHACKCHECK_H__)
