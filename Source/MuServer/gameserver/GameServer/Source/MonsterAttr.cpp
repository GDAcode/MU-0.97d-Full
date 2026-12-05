// MonsterAttr.cpp: implementation of the CMonsterAttr class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "..\\Include\\Readscript.h"
#include "MonsterAttr.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

extern int gMonsterHp;

CMonsterAttr::CMonsterAttr()
{

}

CMonsterAttr::~CMonsterAttr()
{

}

LPMONSTER_ATTRIBUTE CMonsterAttr::GetAttr(int aClass)
{
	for( int n=0; n<MAX_MONSTERATTRIBUTE; n++)
	{
		if( m_MonsterAttr[n].m_Index == aClass )
		{
			return (LPMONSTER_ATTRIBUTE)&m_MonsterAttr[n];
		}
	}
	return NULL;
}


void CMonsterAttr::LoadAttr(char *filename)
{
	if((SMDFile=fopen(filename,"r")) == NULL)	
	{
		MsgBox("load error %s", filename);
		return ;
	}
	SMDToken Token;
	
	int n=0;

	while( true )
	{
		Token = (*GetToken)();
		if(Token == END) break;
		if(Token == NUMBER)
		{
			m_MonsterAttr[n].m_Index = (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_Rate			= (int)TokenNumber;
			Token = (*GetToken)();
			// SECURITY FIX N35 (2026-12-03): the name (up to 99 chars) was strcpy'd into m_Name[20]
			strncpy(m_MonsterAttr[n].m_Name, TokenString, sizeof(m_MonsterAttr[n].m_Name)-1);
			m_MonsterAttr[n].m_Name[sizeof(m_MonsterAttr[n].m_Name)-1] = 0;
			Token = (*GetToken)(); m_MonsterAttr[n].m_Level			= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_Hp			= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_Mp			= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_DamageMin		= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_DamageMax		= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_Defense		= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_MagicDefense	= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_AttackRating	= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_Successfulblocking = (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_MoveRange		= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_AttackType	= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_AttackRange   = (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_ViewRange     = (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_MoveSpeed		= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_AttackSpeed	= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_RegenTime		= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_Attribute		= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_ItemRate		= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_MoneyRate		= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_MaxItemLevel	= (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_MonsterSkill	= (int)TokenNumber;	// 0.96.40
			Token = (*GetToken)(); m_MonsterAttr[n].m_Resistance[0] = (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_Resistance[1] = (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_Resistance[2] = (int)TokenNumber;
			Token = (*GetToken)(); m_MonsterAttr[n].m_Resistance[3] = (int)TokenNumber;

			m_MonsterAttr[n].m_Hp -= (int)(((float)m_MonsterAttr[n].m_Hp/100)*gMonsterHp);
			
			n++;
			if( n > MAX_MONSTERATTRIBUTE-1 ) 
			{
				MsgBox("Monster attribute max over %s %d", __FILE__, __LINE__);
				fclose(SMDFile);
				return;
			}
		}
	}
	fclose(SMDFile);
}
