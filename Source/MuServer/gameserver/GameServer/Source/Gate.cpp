// Gate.cpp: implementation of the CGate class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "..\\Include\\public.h"
#include "..\\Include\\Readscript.h"
#include "Gate.h"
#include "MapClass.h"
#include "User.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
/*
// gate number , flag, mapnumber, x, y, x2, y2, target gate, Dir, Level
// flag : 1 : 들어갈수만 있는곳, 2 : 나갈수만 있는곳, 3 : 들어가고 나가고 모두 가능
// target gate : 이동하려는 gate number
// Level : 레벨 제한, 0이면 레벨제한이 없는거다. 20이면 20 이상만 이동할수 있다.

1  1 0 121 232 123 233 2   0   0 
2  2 1 107 247 110 247 0   1   0	//로렌시아 -> 던젼1층
*/

extern MapClass		MapC[];

CGate	gGateC;

CGate::CGate()
{
	
}

CGate::~CGate()
{

}

void CGate::Init()
{
	for( int n=0; n<MAX_GATE; n++)
	{
		m_This[n] = -1;
		m_Level[n] = 0;
	}
}

void CGate::Load(char *filename)
{
	Init();

	if((SMDFile=fopen(filename,"r")) == NULL)	
	{
		LogAdd("[%s] gate information load error", filename);
		return ;
	}
	SMDToken Token;

	int number;

	while( true )
	{
		Token = (*GetToken)();
		if(Token == END) break;
		if(Token == NUMBER)
		{
			// SECURITY FIX N18/N35 (2026-12-03): read the line into locals and only keep it when the gate
			// number fits the arrays (255 is the "no gate" mark in m_This) and the map exists. Before, any
			// number wrote outside the arrays and a map >= MAX_MAP sent the player to a MapC[] out of range.
			int iVal[9];
			number = (int)TokenNumber;
			for( int k=0; k<9; k++ ) { Token = (*GetToken)(); iVal[k] = (int)TokenNumber; }

			if( number < 0 || number > MAX_GATE-2 )
			{
				LogAdd("[%s] gate %d ignored: number out of range (0..%d)", filename, number, MAX_GATE-2);
				continue;
			}
			if( iVal[1] < 0 || iVal[1] > MAX_MAP-1 )
			{
				LogAdd("[%s] gate %d ignored: map %d out of range (0..%d)", filename, number, iVal[1], MAX_MAP-1);
				continue;
			}
			m_This[number]			= number;
			m_Flag[number]			= iVal[0];
			m_MapNumber[number]		= iVal[1];
			m_Sx[number]			= iVal[2];
			m_Sy[number]			= iVal[3];
			m_Ex[number]			= iVal[4];
			m_Ey[number]			= iVal[5];
			m_TargetGate[number]	= iVal[6];
			m_Dir[number]			= iVal[7] & 0x07;
			m_Level[number]			= iVal[8];
		}
	}
	fclose(SMDFile);

	// SECURITY FIX N18 (2026-12-03): a gate whose destination does not exist is disabled.
	for( int n=0; n<MAX_GATE; n++ )
	{
		if( m_This[n] == (BYTE)-1 ) continue;
		int gt = m_TargetGate[n];
		if( gt != 0 && m_This[gt] == (BYTE)-1 )
		{
			LogAdd("[%s] gate %d disabled: target gate %d does not exist", filename, n, gt);
			m_This[n] = -1;
		}
	}
	LogAdd("[%s] Gate information data load complete.", filename);
}

BOOL CGate::IsGate(int GateNumber)
{
	// 0.96.40 (0x00491430): text 451 carries the gate number, and the test is on the gate itself (the
	// 0.78.02 looked at the destination gate)
	if( GateNumber < 0 || GateNumber > MAX_GATE-1 )
	{
		LogAdd(lMsg.Get(451), GateNumber, __FILE__, __LINE__);
		return FALSE;
	}

	if( m_This[GateNumber] == (BYTE)-1 ) {
		LogAdd(lMsg.Get(452),__FILE__, __LINE__);
		return FALSE;
	}
	return TRUE;
}

int CGate::GetGate(int mgt, short &x, short &y, BYTE & MapNumber, BYTE & dir, short & Level)
{
	if( IsGate(mgt) == FALSE ) return -1;

	int gt = m_TargetGate[mgt];

	if( gt == 0 ) gt = mgt;

	// SECURITY FIX N18 (2026-12-03): the destination must exist and be on a valid map, and the walls are
	// tested on the destination map (before, on whatever map the caller passed in: usually the current one).
	if( IsGate(gt) == FALSE ) return -1;
	if( m_MapNumber[gt] > MAX_MAP-1 ) return -1;
	MapNumber = m_MapNumber[gt];
	int tx, ty;
	int loopcount=10;
	BYTE attr;

	while( loopcount-- )
	{
		if( (m_Ex[gt]-m_Sx[gt]) > 0 )
		{
			tx = m_Sx[gt]+(rand()%((m_Ex[gt]-m_Sx[gt])));
		}
		else tx = m_Sx[gt];

		if( (m_Ey[gt]-m_Sy[gt]) > 0 )
		{
			ty = m_Sy[gt]+(rand()%((m_Ey[gt]-m_Sy[gt])));
		}
		else ty = m_Sy[gt];

		attr = MapC[MapNumber].GetAttr(tx, ty);
		if( ((attr&0x04) != 0x04) && 
			((attr&0x02) != 0x02) &&
			((attr&0x08) != 0x08)) 
		{			
			break;
		}
	}
	x			= tx;
	y			= ty;
	MapNumber	= m_MapNumber[gt];
	dir			= m_Dir[gt];
	Level		= m_Level[gt];
	return gt;
}

// 게이트의 레벨을 얻는다
int CGate::GetLevel(int GateNumber)
{
	if( GateNumber < 0 || GateNumber > MAX_GATE-1 ) 
	{
		LogAdd(lMsg.Get(451),__FILE__, __LINE__);
		return -1;
	}
		
	return m_Level[GateNumber];
}

// 0.96.40 (0x004917F0): can the player use the gate? Needs the level (2/3 for the Magic
// Gladiator), to be on the gate's map and within 5 tiles of its area. The caller is CGTeleportRecv,
// before gObjMoveGate. Name from S5.4, which only checks the level.
BOOL CGate::CheckGateLevel(int aIndex, int GateNumber)
{
	LPOBJECTSTRUCT lpObj;
	lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];

	if( IsGate(GateNumber) == FALSE )
	{
		return FALSE;
	}

	int level = m_Level[GateNumber];

	if( lpObj->Class == CLASS_MAGUMSA )
	{
		if( level != 0 )
		{
			level = ((level/3)*2);
		}
	}

	if( lpObj->Level < level )
	{
		return FALSE;
	}

	if( lpObj->MapNumber != m_MapNumber[GateNumber] )
	{
		return FALSE;
	}

	// SECURITY FIX (2026-12-02): the position is the one the server validated (ProtocolMove.cpp,
	// MoveCheckClientPos); besides the server position, the cells of the validated path the character can
	// already have reached count, because the client walks faster than the server simulation.
	if( gObjMoveIsInRect(aIndex, m_Sx[GateNumber]-5, m_Sy[GateNumber]-5, m_Ex[GateNumber]+5, m_Ey[GateNumber]+5) == FALSE )
	{
		return FALSE;
	}
	return TRUE;
}
