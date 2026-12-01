// MagicDamage.cpp: implementation of the CMagicDamage class.
// 마법(스킬)마다의 데미지 값을 관리하는 클래스 
// 주의 : 스킬번호는 중복될 수 없다.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "..\\Include\\public.h"
#include "..\\Include\\Readscript.h"
#include "MagicInf.h"
#include "MagicDamage.h"


CMagicDamage	MagicDamageC;


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMagicDamage::CMagicDamage()
{
	//LogSkillList();

	// 0.96.40 layout (Set, 0x0043ACD0). In here because the fields are private.
	static_assert(sizeof(CMagicDamage) == 0x4404, "CMagicDamage: 0x4404 bytes no 0.96.40");
	static_assert(offsetof(CMagicDamage, m_Damage) == 0x0004, "CMagicDamage::m_Damage");
	static_assert(offsetof(CMagicDamage, m_Name) == 0x0404, "CMagicDamage::m_Name");
	static_assert(offsetof(CMagicDamage, m_rLevel) == 0x3604, "CMagicDamage::m_rLevel");
	static_assert(offsetof(CMagicDamage, m_Mana) == 0x3704, "CMagicDamage::m_Mana");
	static_assert(offsetof(CMagicDamage, m_Distance) == 0x3904, "CMagicDamage::m_Distance");
	static_assert(offsetof(CMagicDamage, m_RequireEnergy) == 0x3A04, "CMagicDamage::m_RequireEnergy");
	static_assert(offsetof(CMagicDamage, m_RequireClass) == 0x3E04, "CMagicDamage::m_RequireClass");
	static_assert(offsetof(CMagicDamage, m_BrainPower) == 0x4204, "CMagicDamage::m_BrainPower");
}

CMagicDamage::~CMagicDamage()
{

}

void CMagicDamage::Init()
{
	for( int n=0; n<MAX_SKILL; n++)
	{
		m_Damage[n] = -1;
		//m_Index[n]  = -1;
	}
}

// Skil.txt 를 읽어온다.
void CMagicDamage::LogSkillList(char *filename)
{
	Init();

	if((SMDFile=fopen(filename,"r")) == NULL)	
	{
		MsgBox(lMsg.Get(455), filename);
		return ;
	}
	SMDToken Token;
		
	int  n=0;
	int  number;
	char name[50];
	int  requireLevel;
	int  damage;
	int  mana;
	int  bp=0;
	int  dis;
	int  rEnergy;
	BYTE  RequireClass[MAX_CLASSTYPE];

	while( true )
	{
		Token = (*GetToken)();
		if(Token == END) break;
		if(Token == NUMBER)
		{
			// 0.96.40 (0x0043A4A0): 번호 이름 필요레벨 데미지 사용마나량 어빌리티 거리 요구에너지
			// and the 4 classes. AG (어빌리티) and energy are new columns.
			number = (int)TokenNumber;
			Token = (*GetToken)(); strcpy(name,TokenString);
			Token = (*GetToken)(); requireLevel = (int)TokenNumber;
			Token = (*GetToken)(); damage       = (int)TokenNumber;
			Token = (*GetToken)(); mana         = (int)TokenNumber;
			Token = (*GetToken)(); bp           = (int)TokenNumber;
			Token = (*GetToken)(); dis			= (int)TokenNumber;
			Token = (*GetToken)(); rEnergy      = (int)TokenNumber;

			Token = (*GetToken)(); RequireClass[0]	= (int)TokenNumber;
			Token = (*GetToken)(); RequireClass[1]	= (int)TokenNumber;
			Token = (*GetToken)(); RequireClass[2]	= (int)TokenNumber;
			Token = (*GetToken)(); RequireClass[3]	= (int)TokenNumber;

			Set(name, number, damage, requireLevel, mana, bp, dis, RequireClass, rEnergy);
			DefMagicInf[number].Set(number, 0);
		}
	}
	fclose(SMDFile);

	LogAdd(lMsg.Get(456), filename);
}

// 0.96.40 (0x0043ABA0): with Language != 0, the language skill file only replaces the names (number and
// name; the rest of the line is skipped by the loop).
void CMagicDamage::LogSkillNameList(char *filename)
{
	if((SMDFile=fopen(filename,"r")) == NULL)	
	{
		MsgBox(lMsg.Get(455), filename);
		return ;
	}
	SMDToken Token;

	int  number;
	char name[50];

	while( true )
	{
		Token = (*GetToken)();
		if(Token == END) break;
		if(Token == NUMBER)
		{
			number = (int)TokenNumber;
			Token = (*GetToken)(); strcpy(name,TokenString);

			strcpy(m_Name[number], name);
		}
	}
	fclose(SMDFile);

	LogAdd(lMsg.Get(456), filename);
}

//----------------------------------------------------------------------------
// 스킬값을 세팅한다.
//----------------------------------------------------------------------------
void CMagicDamage::Set(char *name, int skill, int damage, int rlevel, int mana, int bp, int dis, BYTE * ReqClass, int rEnergy)
{
	if( skill < 0 || skill > MAX_SKILL-1 ) 
	{
		MsgBox(lMsg.Get(457),__FILE__, __LINE__);
		return;
	}
	if( m_Damage[skill] != -1 ) 
	{
		MsgBox(lMsg.Get(562),__FILE__, __LINE__);
		return;
	}
	strcpy(m_Name[skill], name);
	
	m_Damage[skill]			= damage;
	m_rLevel[skill]			= rlevel;
	m_Mana[skill]			= mana;
	m_Distance[skill]		= dis;
	m_BrainPower[skill]		= bp;

	memcpy(m_RequireClass[skill], ReqClass, MAX_CLASSTYPE);

	// 0.96.40: energy comes from the file column (0.78.02 used a fixed 10). Divides by 10, not
	// by 100 like S5.4.
	m_RequireEnergy[skill]	= 20+rEnergy*(rlevel)*4/10;

	if( skill == 13 )
		LogAddL("skill:%d",m_RequireEnergy[skill]);

	if( skill == 30 ) m_RequireEnergy[skill] = 30;
	else if( skill == 31 ) m_RequireEnergy[skill] = 60;
	else if( skill == 32 ) m_RequireEnergy[skill] = 90;
	else if( skill == 33 ) m_RequireEnergy[skill] = 130;
	else if( skill == 34 ) m_RequireEnergy[skill] = 170;
	else if( skill == 35 ) m_RequireEnergy[skill] = 210;
	else if( skill == 36 ) m_RequireEnergy[skill] = 300;	// 솔져소환
	else if( skill == AT_SKILL_WHEEL ) m_RequireEnergy[skill] = 0;
	else if( skill == 42 ) m_RequireEnergy[skill] = 0;	// 분노의 일격 (AT_SKILL_BLOWOFFURY do S5.4)
	else if( skill == 43 ) m_RequireEnergy[skill] = 0;	// 블로우 (AT_SKILL_STRIKE)
	else if( skill == 47 ) m_RequireEnergy[skill] = 0;	// 창찌르기 (AT_SKILL_KNIGHTSPEAR)
	else if( skill == 48 ) m_RequireEnergy[skill] = 0;	// 스웰라이프 (AT_SKILL_KNIGHTADDLIFE)
	else if( skill == 49 ) m_RequireEnergy[skill] = 0;	// 레이드 슛 (AT_SKILL_KNIGHTDINORANT)
	else if( skill == 55 ) m_RequireEnergy[skill] = 0;	// 블러드 어택 (AT_SKILL_DEFENSEDOWN)
	else if( skill == 51 ) m_RequireEnergy[skill] = 0;	// 아이스애로우 (AT_SKILL_ELFHARDEN)
	else if( skill == 52 ) m_RequireEnergy[skill] = 0;	// 관통 (AT_SKILL_PENETRATION)
}

//----------------------------------------------------------------------------
// 원하는 스킬의 데미지 값을 얻는다.
//----------------------------------------------------------------------------
int CMagicDamage::Get(int skill)
{
	if( skill < 0 || skill > MAX_SKILL-1 ) 
	{
		LogAdd(lMsg.Get(457),__FILE__, __LINE__);
		return m_Damage[0];
	}
	if( m_Damage[skill] == -1 ) 
	{
		LogAdd(lMsg.Get(458),__FILE__, __LINE__);
		return m_Damage[0];
	}
	return m_Damage[skill];
}

//----------------------------------------------------------------------------
// 스킬번호를 이용하여 데미지 값을 얻는다.
//----------------------------------------------------------------------------
int CMagicDamage::SkillGet(int skill)
{	
	if( skill < 0 || skill > MAX_SKILL-1 ) 
	{
		LogAdd(lMsg.Get(457),__FILE__, __LINE__);
		return m_Damage[0];
	}
	if( m_Damage[skill] == -1 ) 
	{
		LogAdd(lMsg.Get(458),__FILE__, __LINE__);
		return m_Damage[0];
	}
//	LogAdd("skill:%d = %d", skill, m_Damage[skill]);

	return m_Damage[skill];
}

//----------------------------------------------------------------------------
// 스킬번호를 이용하여 데미지 값을 얻는다.
//----------------------------------------------------------------------------
int CMagicDamage::SkillGetMana(int skill)
{	
	if( skill < 0 || skill > MAX_SKILL-1 ) 
	{
		LogAdd(lMsg.Get(457),__FILE__, __LINE__);
		return m_Mana[0];
	}
	if( m_Damage[skill] == -1 ) 
	{
		LogAdd(lMsg.Get(458),__FILE__, __LINE__);
		return m_Damage[0];
	}
//	LogAdd("skill:%d = %d", skill, m_Mana[skill]);
	return m_Mana[skill];
}

//----------------------------------------------------------------------------
// 스킬번호를 이용하여 요구 에너지 능력치를 얻는다.
//----------------------------------------------------------------------------
int CMagicDamage::SkillGetRequireEnergy(int skill)
{	
	if( skill < 0 || skill > MAX_SKILL-1 ) 
	{
		LogAdd(lMsg.Get(457),__FILE__, __LINE__);
		return -1;
	}
	if( m_RequireEnergy[skill] == -1 ) 
	{
		LogAdd(lMsg.Get(458),__FILE__, __LINE__);
		return -1;
	}
//	LogAdd("skill:%d = %d", skill, m_Mana[skill]);

	return m_RequireEnergy[skill];
}

//----------------------------------------------------------------------------
// 스킬번호를 이용하여 사용가능한 클래스를 얻는다.
// Cclass : 캐릭터 종족
//----------------------------------------------------------------------------
int CMagicDamage::SkillGetRequireClass(int Cclass, int skill)
{	
	if( skill < 0 || skill > MAX_SKILL-1 ) 
	{
		LogAdd(lMsg.Get(457),__FILE__, __LINE__);
		return -1;
	}
	if( Cclass < 0 || Cclass > MAX_CLASSTYPE-1 ) 
	{
		LogAdd(lMsg.Get(458),__FILE__, __LINE__);
		return -1;
	}
	return m_RequireClass[skill][Cclass];
}

//----------------------------------------------------------------------------
// 0.96.40 (0x0043B4C0): the class column is 0 (not used), 1 (used) or 2 (2nd class only).
// Returns 1 if usable, 0 if not and -1 if the skill or the class does not exist.
//----------------------------------------------------------------------------
int CMagicDamage::SkillGetRequireClass(int Cclass, int ChangeUP, int skill)
{
	if( skill < 0 || skill > MAX_SKILL-1 )
	{
		LogAdd(lMsg.Get(457),__FILE__, __LINE__);
		return -1;
	}
	if( Cclass < 0 || Cclass > MAX_CLASSTYPE-1 )
	{
		LogAdd(lMsg.Get(458),__FILE__, __LINE__);
		return -1;
	}

	int requireclass = m_RequireClass[skill][Cclass];

	if( requireclass == 0 ) return 0;
	if( requireclass > 1 )
	{
		if( requireclass != ChangeUP+1 ) return 0;
	}
	return 1;
}

//----------------------------------------------------------------------------
// 0.96.40 (0x0043B320): AG spent by the skill.
//----------------------------------------------------------------------------
int CMagicDamage::SkillGetBP(int skill)
{
	if( skill < 0 || skill > MAX_SKILL-1 )
	{
		LogAdd(lMsg.Get(457),__FILE__, __LINE__);
		return 0;
	}
	if( m_Damage[skill] == -1 )
	{
		LogAdd(lMsg.Get(458),__FILE__, __LINE__);
		return 0;
	}
	return m_BrainPower[skill];
}
