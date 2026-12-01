//----------------------------------------------------------------------------
// GAME SERVER - MONSTERITEMMNG.CPP
// Item lists by monster level of 0.96.40 (T38). Each function carries its address in
// GameServer.exe.
//----------------------------------------------------------------------------
#include "StdAfx.h"
#include <winsock2.h>
#include <windef.h>
#include "..\\Include\\Public.h"
#include "..\\Include\\ProDef.h"
#include "..\\Common\\Winutil.h"
#include "..\\Common\\zzzItem.h"
#include "Gameserver.h"
#include "GameMain.h"
#include "MonsterAttr.h"
#include "MonsterItemMng.h"

extern CMonsterAttr		gMAttr;

CMonsterItemMng g_MonsterItemMng;

CMonsterItemMng::CMonsterItemMng()
{
	memset(m_MonsterInvenItems, 0, sizeof(m_MonsterInvenItems));
	memset(m_iMonsterInvenItemCount, 0, sizeof(m_iMonsterInvenItemCount));
	memset(MonsterName, 0, sizeof(MonsterName));
}

CMonsterItemMng::~CMonsterItemMng()
{
	Clear();
}

// The binary does not have this function: Init allocates again on every call, without freeing the
// previous lists. Here they are freed before rebuilding.
void CMonsterItemMng::Clear()
{
	for( int i=0; i<MAX_LEVEL_MONSTER; i++)
	{
		if( m_MonsterInvenItems[i] )
		{
			delete [] m_MonsterInvenItems[i];
			m_MonsterInvenItems[i] = NULL;
		}
	}
	memset(m_iMonsterInvenItemCount, 0, sizeof(m_iMonsterInvenItemCount));
}

//----------------------------------------------------------------------------
// 0.96.40 (0x0040BF50): 150 lists of 1000 items; for each monster class from 0 to 199 that
// exists in Monster.txt, fills the list of its level.
//----------------------------------------------------------------------------
void CMonsterItemMng::Init()
{
	int i;

	Clear();

	for( i=0; i<MAX_LEVEL_MONSTER; i++)
	{
		m_MonsterInvenItems[i] = new CItem [MAX_MONSTER_LEVEL_ITEM_COUNT];
	}

	for( i=0; i<200; i++)
	{
		LPMONSTER_ATTRIBUTE lpm = gMAttr.GetAttr(i);
		if( lpm )
		{
			strcpy(MonsterName, lpm->m_Name);
			gObjGiveItemSearch(lpm->m_Level, lpm->m_MaxItemLevel);
		}
	}
}

//----------------------------------------------------------------------------
// 0.96.40 (0x0040C190): puts an item in the level's list. Durability is the base one; that of 13/10
// (transformation ring) is drawn from 100 to 199. The binary accepts level 150 and writes outside
// the list; here 150 is rejected.
//----------------------------------------------------------------------------
BYTE CMonsterItemMng::InsertItem(int monsterlevel, int type, int index, int itemlevel, int op1, int op2, int op3)
{
	if( monsterlevel >= MAX_LEVEL_MONSTER || monsterlevel < 0 ) return 0xFF;

	int itemcount = m_iMonsterInvenItemCount[monsterlevel];
	if( itemcount >= MAX_MONSTER_LEVEL_ITEM_COUNT ) return 0xFF;

	CItem * item = &m_MonsterInvenItems[monsterlevel][itemcount];
	int item_type = (type*MAX_ITEM_INDEX)+index;

	item->m_Level = itemlevel;
	item->Convert(item_type, (BYTE)op1, (BYTE)op2, (BYTE)op3, 0, 1);

	if( type == 13 && index == 10 )
	{
		item->m_Durability = (float)((rand()%100)+100);
	}
	else
	{
		item->m_Durability = item->m_BaseDurability;
	}

	m_iMonsterInvenItemCount[monsterlevel] = itemcount+1;
	return 0;
}

//----------------------------------------------------------------------------
// 0.96.40 (0x0040C2C0): an item drawn from the level's list, or NULL.
//----------------------------------------------------------------------------
CItem * CMonsterItemMng::GetItem(int monsterlevel)
{
	if( monsterlevel >= MAX_LEVEL_MONSTER || monsterlevel < 0 ) return NULL;

	int itemcount = m_iMonsterInvenItemCount[monsterlevel];
	if( itemcount <= 0 ) return NULL;

	int itemindex = rand()%itemcount;
	return &m_MonsterInvenItems[monsterlevel][itemindex];
}

//----------------------------------------------------------------------------
// 0.96.40 (0x0040C340): fills the list of a monster level, drawing group and index until it has
// 1000 items. 1 in 50 draws gives an orb (12/7 to 12/14 and 12/16 to 12/19) or a book (15/x).
// Rare items (13/0 to 13/7, 13/14, 12/15, and from group 14 numbers 9, 10, 13, 14, 16, 17, 18 and 22) only
// get in 1 time in 8 (12/15, 1 in 4) and if the monster level allows; the Devil Square eye and key
// (14/17 and 14/18) have their own rate and level from the monster level.
//----------------------------------------------------------------------------
void CMonsterItemMng::gObjGiveItemSearch(int monsterlevel, int maxlevel)
{
	int result;
	int incount = 0;
	int type, index;

	if( monsterlevel >= MAX_LEVEL_MONSTER || monsterlevel < 0 )
	{
		LogAdd("error-L3 : Monster Level Overflow~ %s %d", __FILE__, __LINE__);
		return;
	}

	int BallTable[12] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 18, 19 };

	// Guard the binary does not have: if no item fits the level, its loop never ends.
	int trycount = 0;

	while( TRUE )
	{
		if( ++trycount > 3000000 )
		{
			LogAdd("error-L3 : MonsterItemMng level %d : %d item(s) [%s]", monsterlevel, m_iMonsterInvenItemCount[monsterlevel], MonsterName);
			return;
		}
		do
		{
			if( (rand()%50) == 0 )
			{
				if( (rand()%2) == 0 )
				{
					type  = 12;
					index = BallTable[rand()%12];
				}
				else
				{
					type  = 15;
					index = rand()%MAX_ITEM_INDEX;
				}
			}
			else
			{
				type  = rand()%16;
				index = rand()%MAX_ITEM_INDEX;
			}
		}
		while( type == 13 && index == 3 );	// o Dinorant nunca entra

		if( (type == 13 && index < 8) ||
			(type == 14 && (index == 9 || index == 10 || index == 13 || index == 14 || index == 16 ||
							index == 17 || index == 18 || index == 22)) ||
			(type == 12 && index == 15) ||
			(type == 13 && index == 14) )
		{
			int perc = rand()%8;
			BOOL bCheckDevil = FALSE;

			if( type == 12 && index == 15 )
			{
				perc = rand()%4;
			}
			if( type == 14 && index == 17 )
			{
				perc = rand()%gEyesOfDevilSquareDropRate;
				bCheckDevil = TRUE;
				if( gDevilSquareEvent == 0 ) perc = 1;
			}
			if( type == 14 && index == 18 )
			{
				perc = rand()%gKeyOfDevilSquareDropRate;
				bCheckDevil = TRUE;
				if( gDevilSquareEvent == 0 ) perc = 1;
			}

			if( perc == 0 )
			{
				if( bCheckDevil )
				{
					if( (rand()%5) != 0 )
					{
						int devilitemlevel;

						if( monsterlevel < 16 )			devilitemlevel = 0;
						else if( monsterlevel < 41 )	devilitemlevel = 1;
						else if( monsterlevel < 55 )	devilitemlevel = 2;
						else if( monsterlevel < 67 )	devilitemlevel = 3;
						else							devilitemlevel = 4;

						if( devilitemlevel != 0 )
						{
							if( InsertItem(monsterlevel, type, index, devilitemlevel, 0, 0, 0) != 0xFF )
							{
								incount++;
								if( incount > MAX_MONSTER_LEVEL_ITEM_COUNT-1 ) return;
							}
						}
					}
				}
				else
				{
					if( zzzItemLevel(type, index, monsterlevel) == TRUE )
					{
						if( InsertItem(monsterlevel, type, index, 0, 0, 0, 0) != 0xFF )
						{
							incount++;
							if( incount > MAX_MONSTER_LEVEL_ITEM_COUNT-1 ) return;
						}
					}
				}
			}
		}
		else
		{
			result = GetLevelItem(type, index, monsterlevel);
			if( result >= 0 )
			{
				BOOL bInsert = TRUE;

				if( (type == 13 && index == 10) || (type == 12 && index == 11) )
				{
					// transformation ring and summoning orb: the level is what GetLevelItem gave
				}
				else if( result > maxlevel )
				{
					bInsert = FALSE;
				}
				else
				{
					if( type == 12 && index != 11 ) result = 0;
					if( type == 4 && (index == 7 || index == 15) ) result = 0;	// virote e flecha
				}

				if( bInsert )
				{
					if( InsertItem(monsterlevel, type, index, result, 0, 0, 0) != 0xFF )
					{
						incount++;
						if( incount > MAX_MONSTER_LEVEL_ITEM_COUNT-1 ) return;
					}
				}
			}
		}

		if( m_iMonsterInvenItemCount[monsterlevel] >= MAX_MONSTER_LEVEL_ITEM_COUNT ) return;
	}
}
