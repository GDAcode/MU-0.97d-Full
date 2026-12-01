// EledoradoEvent.cpp: implementation of the CEledoradoEvent class.
//
// 0.96.40: Eledorado event (golden monsters), T50. Five monsters: Gold Goblen, Titan,
// Gold Dercon, Devil Lizard King and Kantur (Tantaros), without the ones from the S5.4 revamp.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include <time.h>
#include "..\\Include\\Prodef.H"
#include "User.h"
#include "Protocol.h"
#include "Gamemain.h"
#include "MonsterSetBase.h"
#include "EledoradoEvent.h"


extern CMonsterSetBase	gMSetBase;		// 0x06344538

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
CEledoradoEvent gEledoradoEvent;		// 0x04B9DBC0 (static initializer 0x00434D60)

// 0.96.40 (0x00434DD0): zeroes the five times and puts -1 in the three Dercon maps; EventState
// is not touched (stays 0 from .bss).
CEledoradoEvent::CEledoradoEvent()
{
	GoldGoblenEventStartTime = 0;
	TitanEventStartTime = 0;
	GoldDerconEventStartTime = 0;
	DevilLizardKingEventStartTime = 0;
	KanturEventStartTime = 0;

	m_BossGoldDerconMapNumber[0] = -1;
	m_BossGoldDerconMapNumber[1] = -1;
	m_BossGoldDerconMapNumber[2] = -1;
}

// 0.96.40 (0x00434EB0)
CEledoradoEvent::~CEledoradoEvent()
{

}

// 0.96.40 (0x00434EE0): empty
void CEledoradoEvent::Init()
{
}

// 0.96.40 (0x00434F00)
void CEledoradoEvent::SetEventState(BOOL State)
{
	EventState = State;
}

// 0.96.40 (0x00434F30): the first time, waits for minutes 30 to 35 of the hour and spawns the five;
// afterwards, each one respawns when the commonserver.cfg time passes (minutes * 60000, unsigned).
void CEledoradoEvent::Run()
{
	if( !EventState )
		return;

	if( GoldGoblenEventStartTime == 0 )
	{	// 매시간 30분대에 실행되게 한다
		struct tm *today;
		time_t ltime;

		time( &ltime );
		today = localtime( &ltime );

		if( today->tm_min >= 30 && today->tm_min <= 35 )
		{
			DWORD TickCount = GetTickCount();
			GoldGoblenEventStartTime = TickCount;
			RegenGoldGoblen();
			TitanEventStartTime = TickCount;
			RegenTitan();
			GoldDerconEventStartTime = TickCount;
			RegenGoldDercon();
			DevilLizardKingEventStartTime = TickCount;
			RegenDevilLizardKing();
			KanturEventStartTime = TickCount;
			RegenKantur();
		}
	}
	else
	{
		DWORD TickCount = GetTickCount();

		if( TickCount - GoldGoblenEventStartTime > gEledoradoGoldGoblenRegenTime*60000 )
		{
			GoldGoblenEventStartTime = TickCount;
			RegenGoldGoblen();
		}

		if( TickCount - TitanEventStartTime > gEledoradoTitanRegenTime*60000 )
		{
			TitanEventStartTime = TickCount;
			RegenTitan();
		}

		if( TickCount - GoldDerconEventStartTime > gEledoradoGoldDerconRegenTime*60000 )
		{
			GoldDerconEventStartTime = TickCount;
			RegenGoldDercon();
		}

		if( TickCount - DevilLizardKingEventStartTime > gEledoradoDevilLizardKingRegenTime*60000 )
		{
			DevilLizardKingEventStartTime = TickCount;
			RegenDevilLizardKing();
		}

		if( TickCount - KanturEventStartTime > gEledoradoDevilTantarosRegenTime*60000 )
		{
			KanturEventStartTime = TickCount;
			RegenKantur();
		}
	}
}

// 0.96.40 (0x00435130): Gold Goblen (class 78) in Lorencia (0) or Noria (3)
void CEledoradoEvent::RegenGoldGoblen()
{
	int n  = 0;
	int MapNumber;
	int Map[2] = {0, 3};

	for( n=0; n<MAX_MONSTER; n++)
	{
		if( gObj[n].Class == 78 )
		{	// 황금 고블린
			gObj[n].Live	= 1;

			MapNumber = Map[rand()%2];

			gObj[n].MapNumber = MapNumber;
			while(!gMSetBase.GetBoxPosition(MapNumber, 50, 50, 200, 200, gObj[n].X,gObj[n].Y)){}

			gObj[n].Life = gObj[n].MaxLife;
			gObj[n].TX = gObj[n].X;
			gObj[n].TY = gObj[n].Y;
			gObj[n].MTX = gObj[n].X;
			gObj[n].MTY = gObj[n].Y;
			gObj[n].StartX = (BYTE)gObj[n].X;
			gObj[n].StartY = (BYTE)gObj[n].Y;

			gObj[n].m_State	= OBJST_CREATE;
			gObj[n].PathCount = 0;

			LogAddTD("Make GoldGoblen : %d, %d,%d", MapNumber, gObj[n].X, gObj[n].Y);
		}
	}
}

// 0.96.40 (0x004353D0): Titan (classe 53) em Devias (2); os soldados (54) em volta dele (±4)
void CEledoradoEvent::RegenTitan()
{
	int n  = 0;
	int MapNumber;

	for( n=0; n<MAX_MONSTER; n++)
	{
		if( gObj[n].Class == 53 )
		{	// 타이탄
			gObj[n].Live	= 1;

			MapNumber = 2;

			gObj[n].MapNumber = MapNumber;
			while(!gMSetBase.GetBoxPosition(MapNumber, 50, 50, 200, 200, gObj[n].X,gObj[n].Y)){}

			m_BossTitanMapNumber = gObj[n].MapNumber;
			m_BossTitanMapX = gObj[n].X;
			m_BossTitanMapY = gObj[n].Y;

			gObj[n].Life = gObj[n].MaxLife;
			gObj[n].TX = gObj[n].X;
			gObj[n].TY = gObj[n].Y;
			gObj[n].MTX = gObj[n].X;
			gObj[n].MTY = gObj[n].Y;
			gObj[n].StartX = (BYTE)gObj[n].X;
			gObj[n].StartY = (BYTE)gObj[n].Y;

			gObj[n].m_State	= OBJST_CREATE;
			gObj[n].PathCount = 0;

			LogAddTD("Make GoldTaitan : %d, %d,%d", MapNumber, gObj[n].X, gObj[n].Y);
		}
		else if( gObj[n].Class == 54 )
		{	// 솔저: a single attempt, without the loop
			gObj[n].Live	= 1;

			MapNumber = m_BossTitanMapNumber;
			gObj[n].MapNumber = MapNumber;
			gMSetBase.GetBoxPosition(MapNumber, m_BossTitanMapX-4, m_BossTitanMapY-4, m_BossTitanMapX+4, m_BossTitanMapY+4, gObj[n].X,gObj[n].Y);

			gObj[n].Life = gObj[n].MaxLife;
			gObj[n].TX = gObj[n].X;
			gObj[n].TY = gObj[n].Y;
			gObj[n].MTX = gObj[n].X;
			gObj[n].MTY = gObj[n].Y;
			gObj[n].StartX = (BYTE)gObj[n].X;
			gObj[n].StartY = (BYTE)gObj[n].Y;

			gObj[n].m_State	= OBJST_CREATE;
			gObj[n].PathCount = 0;
		}
	}
}

// 0.96.40 (0x004358A0): Gold Dercon (class 79). The first one draws Lorencia (0), Noria (3) or
// Devias (2) and the others go to the same map. The notice to everyone (AllSendServerMsg) is sent in
// 0.96.40 (in S5.4 it is commented out).
void CEledoradoEvent::RegenGoldDercon()
{
	int n  = 0;
	int MapNumber = -1;
	int Map[3] = {0, 3, 2};
	int	SelMap = -1;

	int count = 0;

	CheckGoldDercon(MapNumber);		// 0.96.40 (0x004358E7): -1

	for( n=0; n<MAX_MONSTER; n++)
	{
		if( gObj[n].Class == 79 )
		{	// 골드 데르콘
			gObj[n].Live	= 1;

			if(SelMap == -1 )
			{
				MapNumber = Map[rand()%3];
			}
			else
			{
				MapNumber = SelMap;
			}

			gObj[n].MapNumber = MapNumber;
			while(!gMSetBase.GetBoxPosition(MapNumber, 80, 80, 170, 170, gObj[n].X,gObj[n].Y)){}

			gObj[n].Life = gObj[n].MaxLife;
			gObj[n].TX = gObj[n].X;
			gObj[n].TY = gObj[n].Y;
			gObj[n].MTX = gObj[n].X;
			gObj[n].MTY = gObj[n].Y;
			gObj[n].StartX = (BYTE)gObj[n].X;
			gObj[n].StartY = (BYTE)gObj[n].Y;

			gObj[n].m_State	= OBJST_CREATE;
			gObj[n].PathCount = 0;

			LogAddTD("Make GoldDercon : %d, %d,%d", MapNumber, gObj[n].X, gObj[n].Y);

			if( SelMap == -1 )
			{
				char szTemp[256];
				strcpy(szTemp, "☆ ");		// 0x0050B064 (A1 D9 20 em CP949)

				switch( MapNumber )
				{
				case 0 : strcat(szTemp, lMsg.Get(2000)); break;
				case 2 : strcat(szTemp, lMsg.Get(2002)); break;
				case 3 : strcat(szTemp, lMsg.Get(2003)); break;
				}

				strcat(szTemp, lMsg.Get(1158));
				strcat(szTemp, " ☆");		// 0x0050B060
				AllSendServerMsg(szTemp);	// 0.96.40 (0x00435BC1)
			}

			m_BossGoldDerconMapNumber[count] = MapNumber;
			gObj[n].m_BossGoldDerconMapNumber = count;
			count++;

			SelMap = MapNumber;
		}
	}

	CheckGoldDercon(MapNumber);		// 0.96.40 (0x00435C03)
}

// 0.96.40 (0x00435CF0): Devil Lizard King (classe 80) em Atlans (7); os Evil Vepar (81) em volta (±4)
void CEledoradoEvent::RegenDevilLizardKing()
{
	int n  = 0;
	int MapNumber;

	for( n=0; n<MAX_MONSTER; n++)
	{
		if( gObj[n].Class == 80 )
		{	// 데블 리자드킹
			gObj[n].Live	= 1;

			MapNumber = 7;

			gObj[n].MapNumber = MapNumber;
			while(!gMSetBase.GetBoxPosition(MapNumber, 50, 50, 200, 200, gObj[n].X,gObj[n].Y)){}

			m_BossDevilLizardKingMapNumber = gObj[n].MapNumber;
			m_BossDevilLizardKingMapX = gObj[n].X;
			m_BossDevilLizardKingMapY = gObj[n].Y;

			gObj[n].Life = gObj[n].MaxLife;
			gObj[n].TX = gObj[n].X;
			gObj[n].TY = gObj[n].Y;
			gObj[n].MTX = gObj[n].X;
			gObj[n].MTY = gObj[n].Y;
			gObj[n].StartX = (BYTE)gObj[n].X;
			gObj[n].StartY = (BYTE)gObj[n].Y;

			gObj[n].m_State	= OBJST_CREATE;
			gObj[n].PathCount = 0;

			LogAddTD("Make GoldLizarKing : %d, %d,%d", MapNumber, gObj[n].X, gObj[n].Y);
		}
		else if( gObj[n].Class == 81 )
		{	// 베파: a single attempt, without the loop
			gObj[n].Live	= 1;

			MapNumber = m_BossDevilLizardKingMapNumber;
			gObj[n].MapNumber = MapNumber;
			gMSetBase.GetBoxPosition(MapNumber, m_BossDevilLizardKingMapX-4, m_BossDevilLizardKingMapY-4, m_BossDevilLizardKingMapX+4, m_BossDevilLizardKingMapY+4, gObj[n].X,gObj[n].Y);

			gObj[n].Life = gObj[n].MaxLife;
			gObj[n].TX = gObj[n].X;
			gObj[n].TY = gObj[n].Y;
			gObj[n].MTX = gObj[n].X;
			gObj[n].MTY = gObj[n].Y;
			gObj[n].StartX = (BYTE)gObj[n].X;
			gObj[n].StartY = (BYTE)gObj[n].Y;

			gObj[n].m_State	= OBJST_CREATE;
			gObj[n].PathCount = 0;
		}
	}
}

// 0.96.40 (0x004361C0): Kantur/Tantaros (class 82) in Tarkan (8); the wheels (83) around (±10).
// Only Tantaros has poison, ice, m_ViewState and Teleport zeroed directly in the fields.
void CEledoradoEvent::RegenKantur()
{
	int n  = 0;
	int MapNumber;

	for( n=0; n<MAX_MONSTER; n++)
	{
		if( gObj[n].Class == 82 )
		{	// 칸투르
			gObj[n].Live	= 1;

			MapNumber = 8;

			gObj[n].MapNumber = MapNumber;
			while(!gMSetBase.GetBoxPosition(MapNumber, 50, 50, 200, 200, gObj[n].X,gObj[n].Y)){}

			m_BossKanturMapNumber = gObj[n].MapNumber;
			m_BossKanturMapX = gObj[n].X;
			m_BossKanturMapY = gObj[n].Y;

			gObj[n].Life = gObj[n].MaxLife;
			gObj[n].TX = gObj[n].X;
			gObj[n].TY = gObj[n].Y;
			gObj[n].MTX = gObj[n].X;
			gObj[n].MTY = gObj[n].Y;
			gObj[n].StartX = (BYTE)gObj[n].X;
			gObj[n].StartY = (BYTE)gObj[n].Y;

			gObj[n].m_PoisonBeattackCount = 0;	// 0.96.40 (0x0043639C)
			gObj[n].m_ColdBeattackCount = 0;
			gObj[n].m_ViewState = 0;
			gObj[n].Teleport = 0;

			gObj[n].m_State	= OBJST_CREATE;
			gObj[n].PathCount = 0;

			LogAddTD("Make GoldTantarus : %d, %d,%d", MapNumber, gObj[n].X, gObj[n].Y);
		}
		else if( gObj[n].Class == 83 )
		{	// 칸투르 바퀴: a single attempt, without the loop, ±10
			gObj[n].Live	= 1;

			MapNumber = m_BossKanturMapNumber;
			gObj[n].MapNumber = MapNumber;
			gMSetBase.GetBoxPosition(MapNumber, m_BossKanturMapX-10, m_BossKanturMapY-10, m_BossKanturMapX+10, m_BossKanturMapY+10, gObj[n].X,gObj[n].Y);

			gObj[n].Life = gObj[n].MaxLife;
			gObj[n].TX = gObj[n].X;
			gObj[n].TY = gObj[n].Y;
			gObj[n].MTX = gObj[n].X;
			gObj[n].MTY = gObj[n].Y;
			gObj[n].StartX = (BYTE)gObj[n].X;
			gObj[n].StartY = (BYTE)gObj[n].Y;

			gObj[n].m_State	= OBJST_CREATE;
			gObj[n].PathCount = 0;
		}
	}
}

// 0.96.40 (0x004366E0): turns on the Dercon effect (event 3) on the map if one of the Dercons is still
// there, otherwise turns it off; and turns it off on the last other map that still has a Dercon.
void CEledoradoEvent::CheckGoldDercon(int MapNumber)
{
	if( !EventState )
		return;

	BOOL EventOn = FALSE;
	int  EventClearMapNumber = -1;

	for( int i=0; i<3; i++ )
	{
		if( m_BossGoldDerconMapNumber[i] != -1 )
		{
			if( m_BossGoldDerconMapNumber[i] == MapNumber )
			{
				EventOn = TRUE;
			}
			else
			{
				EventClearMapNumber = m_BossGoldDerconMapNumber[i];
			}
		}
	}

	if( EventClearMapNumber != -1 )
	{
		GCMapEventStateSend(EventClearMapNumber, 0, 3);
	}

	if( EventOn )
	{
		GCMapEventStateSend(MapNumber, 1, 3);
	}
	else
	{
		GCMapEventStateSend(MapNumber, 0, 3);
	}
}
