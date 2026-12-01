// MagicInf.cpp: implementation of the CMagicInf class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "..\\Include\\public.h"
#include "MagicDamage.h"
#include "MagicInf.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

#define MAX_MAGICINF		255

CMagicInf	DefMagicInf[MAX_MAGICINF];

/*
void MagicInfInit()
{
	for( int n=0; n<MAX_MAGICINF; n++)
	{
		DefMagicInf[n].Clear();
	}
}
*/

CMagicInf::CMagicInf()
{
	Clear();	
}

CMagicInf::~CMagicInf()
{
	m_DamageMin = 0;
	m_DamageMax = 0;
}

void CMagicInf::Clear()
{
	m_Skill = 0xFF;
	m_Level = 0;
}

BOOL CMagicInf::IsMagic()
{
	if( m_Skill == 0xFF ) return FALSE;
	return TRUE;
}

// 인덱스 번호(아이템의 인덱스 번호)로 스킬 번호(마법 동작번호)를 얻는다.
int GetSkillNumberInex(int type, int Index, int level)
{
	int skillnumber=-1;

	if( type == 15 )	// 법서
	{
		if( Index >= 0 && Index < 16 )
		{
			skillnumber = AT_SKILL_POISON+Index;
		}
	}
	else if( type == 12 )
	{
		switch( Index )
		{
		case 7  :   skillnumber = AT_SKILL_WHEEL;   break;
		case 8  :	skillnumber = AT_SKILL_HEALING; break;
		case 9  :	skillnumber = AT_SKILL_DEFENSE; break;
		case 10 :	skillnumber = AT_SKILL_ATTACK;  break;
		case 11 : 
					skillnumber = AT_SKILL_CALLMON1+level;
			break;
		// 0.96.40 (0x0043B7B0): new orbs
		case 12 :	skillnumber = 42;	break;
		case 13 :	skillnumber = 47;	break;
		case 14 :	skillnumber = 48;	break;
		case 16 :	skillnumber = 55;	break;
		case 17 :	skillnumber = 52;	break;
		case 18 :	skillnumber = 51;	break;
		case 19 :	skillnumber = 43;	break;
				 
		}
	}
	return skillnumber;
}

// 마법책으로 배울때 세팅
int CMagicInf::Set(BYTE aType, BYTE aIndex, BYTE aLevel)
{
	int damage;

	if( m_Skill != 0xFF ) 
	{
		LogAdd(lMsg.Get(459),__FILE__, __LINE__);
		return -1;
	}
	m_Level = aLevel;
	// 마법 종류를 알려줘야한다.
	//if( aIndex >= 0 && aIndex < 16 )
	//{
		m_Skill = GetSkillNumberInex(aType, aIndex, aLevel);
	if( m_Skill < 0 ) m_Skill = AT_SKILL_POISON;
	//}
	//else 
	/*{
		m_Skill = AT_SKILL_POISON;
		LogAdd("인덱싱 오류 : (%s %d)", __FILE__, __LINE__);
	} */
	
	damage      = MagicDamageC.SkillGet(m_Skill);
	m_DamageMin = damage;
	m_DamageMax = damage+damage/2;

	return m_Skill;
}

int CMagicInf::GetDamage()
{
	int damage=0;

	if( m_Skill == 0xFF ) {
		LogAdd(lMsg.Get(458), __FILE__, __LINE__);
		return 0;
	}
	
	int subd = m_DamageMax-m_DamageMin;
	__try
	{
		damage = m_DamageMin+(rand()%(+1));
	}
	__except( subd = 1, EXCEPTION_EXECUTE_HANDLER )
	{
		LogAdd(lMsg.Get(111), __FILE__, __LINE__);
	}
	return damage;
}


int CMagicInf::Set(BYTE aSkill, BYTE aLevel)
{
	int damage;

	if( m_Skill != 0xFF ) 
	{
		//LogAdd(lMsg.Get(459),__FILE__, __LINE__);
		return -1;
	}
	m_Skill = aSkill;
	m_Level = aLevel;
	
	damage = MagicDamageC.SkillGet(m_Skill);
	m_DamageMin = damage;
	m_DamageMax = damage+damage/2;

	return m_Skill;
}

//----------------------------------------------------------------------------
// 아이템 정보를 3바이트 정보로 바꾼다.
//----------------------------------------------------------------------------
void MagicByteConvert(LPBYTE buf, CMagicInf Magici[], int maxmagic)
{
	int n=0;

	// type , index, Level, Dur, Special 
	//   4  ,   4  ,   5,   3,    8
	for( int index=0; index<maxmagic; index++)
	{
		buf[n]  = (BYTE)Magici[index].m_Skill;
		n++;
		buf[n]  = Magici[index].m_Level<<3;			// Level	  : 5bit
		//buf[n] |= Magici[index].&0x07;	// Durability : 3bit
		n++;
		buf[n] = 0;									// special    : 8bit
		n++;
	}
}
