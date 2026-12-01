// StatMng.cpp: max fruit points per level (0.96.40, T27).
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "..\\Include\\define.h"
#include "StatMng.h"

CStatMng	gStatMng;

CStatMng::CStatMng()
{
	Init();
}

CStatMng::~CStatMng()
{
}

// 0x00459A40. The binary still sends each step to OutputDebugString; that was not ported.
void CStatMng::Init()
{
	int firstState		= 2;
	int MagumfirstState	= 2;

	for( int i=0; i<MAX_STAT_TABLE; i++ )
	{
		if( (i+1)%10 == 0 )
		{
			firstState		+= ((i+11)*2)/400+2;
			MagumfirstState	+= ((i+11)*2)/700+2;
		}
		gObjNormalAddStatTable[i]	= firstState;
		gObjMagumAddStatTable[i]	= MagumfirstState;
	}
}

// 0x00459B90: level from 1 to 350; outside that, 0.
int CStatMng::GetMaxStat(int level, int Class)
{
	if( level < 1 || level > 350 ) return 0;

	if( Class == CLASS_MAGUMSA )
	{
		return gObjMagumAddStatTable[level-1];
	}
	return gObjNormalAddStatTable[level-1];
}
