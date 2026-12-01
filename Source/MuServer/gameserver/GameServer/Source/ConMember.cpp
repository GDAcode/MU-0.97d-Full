// ConMember.cpp: implementation of the CConMember class.
// 접속 가능한 유저 리스트 관리.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "ConMember.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

#include "..\\Include\\Readscript.h"


CConMember	ConMember;

CConMember::CConMember()
{	
}

CConMember::~CConMember()
{
}

void CConMember::Init()
{
	for( int n=0; n<MAX_CONNECTMEMBER; n++)
	{
		szAccount[n][0] = '\0';
	}
}

BOOL CConMember::IsMember(char *AccountID)
{
	for( int n=0; n<MAX_CONNECTMEMBER; n++)
	{
		if( szAccount[n][0] != '\0' )
		{
			if( strcmp(szAccount[n], AccountID) == 0 )
			{
				return TRUE;
			}
		}
	}
	return FALSE;
}

void CConMember::Load(char *filename)
{
	int count=0;

	Init();

	if((SMDFile=fopen(filename,"r")) == NULL)	
	{
		MsgBox(lMsg.Get(112), filename);
		return ;
	}
	SMDToken Token;
	
	int n=0;

	while( true )
	{
		Token = (*GetToken)();
		if(Token == END) break;
		if(Token == NAME )
		{
			strcpy(szAccount[count], TokenString);
			count++;
			if( count == MAX_CONNECTMEMBER )
			{
				MsgBox("Connect member overflow %s (Max: %d)", filename, MAX_CONNECTMEMBER);
				break;
			}
		}
	}
	fclose(SMDFile);
}
