// MultiAttackHackCheck.cpp: 0.96.40 multi-attack anti-hack (CMultiAttackHackCheck).
// Insert has no caller in the binary: the object is only zeroed in gObjCharZeroSet.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "User.h"
#include "MultiAttackHackCheck.h"

static_assert(sizeof(MULTIATTACK_HACKCHECK_INFO) == 0x102, "MULTIATTACK_HACKCHECK_INFO deve ter 0x102 bytes (0.96.40)");
static_assert(sizeof(CMultiAttackHackCheck) == 0x2858, "CMultiAttackHackCheck deve ter 0x2858 bytes (0.96.40)");

// 0.96.40 (0x008D86D8): um por objeto, MAX_OBJECT x 0x2858 bytes.
CMultiAttackHackCheck	gMultiAttackHackCheck[MAX_OBJECT];

// 0.96.40 (0x0042D320)
CMultiAttackHackCheck::CMultiAttackHackCheck()
{
	Init();
}

CMultiAttackHackCheck::~CMultiAttackHackCheck()
{

}

// 0.96.40 (0x0042D3D0): zeroes the 40 records. The memset is 255 bytes, not 256 (as in the binary).
void CMultiAttackHackCheck::Init()
{
	m_iCount = 0;
	for( int i=0; i<MAX_MULTIATTACK_INFO; i++)
	{
		m_Entry[i].m_iTargetIndex = -1;
		memset(m_Entry[i].m_Count, 0, 255);
	}
}

// 0.96.40 (0x0042D460): counts the attacks of a serial on the same target. FALSE if over 6.
// Monsters and skill 12 are left out. No caller in the binary.
BOOL CMultiAttackHackCheck::Insert(int aTargetIndex, BYTE SkillNumber, BYTE Serial)
{
	if( gObj[aTargetIndex].Type == OBJTYPE_MONSTER )
	{
		return TRUE;
	}

	if( SkillNumber == 12 )
	{
		return TRUE;
	}

	for( int i=0; i<MAX_MULTIATTACK_INFO; i++)
	{
		if( m_Entry[i].m_iTargetIndex == aTargetIndex )
		{
			if( Serial == 0xFF && m_Entry[i].m_Count[0xFF] != 0 )
			{
				memset(m_Entry[i].m_Count, 0, 255);
			}

			m_Entry[i].m_Count[Serial]++;

			// both branches are the same in the binary
			if( SkillNumber == 9 )
			{
				if( m_Entry[i].m_Count[Serial] > 6 )
				{
					return FALSE;
				}
			}
			else
			{
				if( m_Entry[i].m_Count[Serial] > 6 )
				{
					return FALSE;
				}
			}
			// the binary does not leave the loop when it finds the target
		}
	}

	// always writes a new record at the end, even when it found the target above (as in the binary)
	m_Entry[m_iCount].m_iTargetIndex = aTargetIndex;
	m_Entry[m_iCount].m_Count[Serial]++;
	m_iCount++;

	if( m_iCount >= MAX_MULTIATTACK_INFO )
	{
		m_iCount = 0;
	}
	return TRUE;
}
