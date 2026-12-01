// AttackEvent.cpp: implementation of the CAttackEvent class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "..\\Include\\Prodef.H"
#include "User.h"
#include "Protocol.h"
#include "MonsterSetBase.h"
#include "AttackEvent.h"
#include "GameMain.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

extern CMonsterSetBase	gMSetBase;
extern BOOL gObjMonsterRegen(LPOBJECTSTRUCT lpObj);


CAttackEvent::CAttackEvent()
{
	// 0.96.40 (0x00434530): only the Init; without the Start, the event never leaves state 0
	Init();
}

CAttackEvent::~CAttackEvent()
{

}


void CAttackEvent::Init()
{
	EventState = 0;
	EventStartTime = GetTickCount();
	m_MapNumber = 0;
}

void CAttackEvent::Start()
{
	EventState = 1;
	EventStartTime = GetTickCount();
}

void CAttackEvent::End()
{

}

// 0.96.40 (0x00434680): empty. The window calls it every second (0x00490551) and nothing happens;
// the strings "Attack Event Start", "End" and "Restart" do not exist in the binary.
void CAttackEvent::Run()
{
#if 0	// corpo do 0.78.02
	if( !EventState ) return;

	if( EventState == 1 )
	{
		if( (GetTickCount()-EventStartTime) > 3000 )
		{
			EventState = 2;				// 습격 이벤트 발생
			//GCMapEventStateSend(m_MapNumber, 1, 1);
			Active();
			EventStartTime = GetTickCount();
			LogAdd("Attack Event Start ");
			return;
		}
	}
	else if( EventState == 2 )
	{
		if( (GetTickCount()-EventStartTime) > ((1000*60)*gAttackEventRegenTime) )
		//if( (GetTickCount()-EventStartTime) > ((1000*60)*1) )
		{
			End();
			EventState = 3;
			EventStartTime = GetTickCount();
			LogAdd("Attack Event End");
		}
	}
	else if( EventState == 3 )
	{
		if( (GetTickCount()-EventStartTime) > ((1000*60)*gAttackEventRegenTime) )
		//if( (GetTickCount()-EventStartTime) > ((1000*30)) )
		{
			EventState = 0;
			Start();
			LogAdd("Attack Event Restart");
		}
	}
#endif
}


// 0.96.40 (0x004346A0): nobody calls it. The loop goes up to MAX_MONSTER (0x1068), does not check the Type and
// repeats GetBoxPosition until it finds a position.
void CAttackEvent::Active()
{
	int n;
	
	for( n=0; n<MAX_MONSTER; n++)
	{
		{			
			if( gObj[n].Class == 53 || 
				gObj[n].Class == 54 )
			{
				gObj[n].Live	= 1;
			
				
				if( gObj[n].Class == 53 )
				{
					m_MapNumber = 2;
					//m_MapNumber = 0;

					gObj[n].MapNumber = m_MapNumber;
					
					while( !gMSetBase.GetBoxPosition(m_MapNumber, 10, 10, 240, 240, gObj[n].X,gObj[n].Y) ) ;
					//gMSetBase.GetBoxPosition(m_MapNumber, 127, 202, 130, 220, gObj[n].X,gObj[n].Y);
					//gMSetBase.GetBoxPosition(m_MapNumber, 194, 143, 195, 144, gObj[n].X,gObj[n].Y);

					m_BossMap53  = gObj[n].MapNumber;
					m_BossMapX53 = gObj[n].X;
					m_BossMapY53 = gObj[n].Y;
					LogAdd("event %d %d %d create ", m_BossMap53, m_BossMapX53, m_BossMapY53);
				}
				else
				{
					m_MapNumber = m_BossMap53;
					gObj[n].MapNumber = m_MapNumber;

					while( !gMSetBase.GetBoxPosition(m_MapNumber, m_BossMapX53-4, m_BossMapY53-4, m_BossMapX53+4, m_BossMapY53+4, gObj[n].X,gObj[n].Y) ) ;
				}
				
				gObj[n].TX = gObj[n].X;
				gObj[n].TY = gObj[n].Y;
				gObj[n].MTX = gObj[n].X;
				gObj[n].MTY = gObj[n].Y;
				gObj[n].StartX = (BYTE)gObj[n].X;
				gObj[n].StartY = (BYTE)gObj[n].Y;

				gObj[n].m_State	= OBJST_CREATE;	
				
			}
			else if( gObj[n].Class == 55 || 
				gObj[n].Class == 56 )
			{
				gObj[n].Live	= 1;
				if( gObj[n].Class == 55 )
				{
					if( rand()%2 == 0 )
					{
						m_MapNumber = 0;
					}
					else m_MapNumber = 3;
					
					gObj[n].MapNumber = m_MapNumber;
					while( !gMSetBase.GetBoxPosition(m_MapNumber, 10, 10, 240, 240, gObj[n].X,gObj[n].Y) ) ;
					//gMSetBase.GetBoxPosition(m_MapNumber, 215, 167, 216, 168, gObj[n].X,gObj[n].Y);

					m_BossMap55  = gObj[n].MapNumber;
					m_BossMapX55 = gObj[n].X;
					m_BossMapY55 = gObj[n].Y;
					LogAdd("event %d %d %d create ", m_BossMap55, m_BossMapX55, m_BossMapY55);
				}
				else
				{
					m_MapNumber = m_BossMap55;
					gObj[n].MapNumber = m_MapNumber;

					while( !gMSetBase.GetBoxPosition(m_MapNumber, m_BossMapX55-4, m_BossMapY55-4, m_BossMapX55+4, m_BossMapY55+4, gObj[n].X,gObj[n].Y) ) ;

				}
				
				gObj[n].TX = gObj[n].X;
				gObj[n].TY = gObj[n].Y;
				gObj[n].MTX = gObj[n].X;
				gObj[n].MTY = gObj[n].Y;
				gObj[n].StartX = (BYTE)gObj[n].X;
				gObj[n].StartY = (BYTE)gObj[n].Y;

				gObj[n].m_State	= OBJST_CREATE;					
			}
		}
	}
}
