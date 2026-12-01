// MapItem.cpp: implementation of the CMapItem class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "MapItem.h"
#include "User.h"
#include "Gamemain.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMapItem::CMapItem()
{
	Init();
}

CMapItem::~CMapItem()
{

}

//----------------------------------------------------------------------------
// 아이템을 초기화 한다.
void CMapItem::Init()
{
	VPCount = 0;
	m_State = OBJST_NONE;
	for( int n=0; n<MAXVIEWPORTOBJECT; n++)
	{
		memset((char*)&VpPlayer[n], 0, sizeof(VIEWPORT_PLAYER_STRUCT));
	}
}

//----------------------------------------------------------------------------
// 아이템을 생성한다.
void CMapItem::CreateItem(int type, int level, int x, int y, BYTE Option1, BYTE Option2, BYTE Option3, DWORD number)
{
	Init();
	m_Level = level;
	Convert(type, Option1,Option2,Option3);
	px			= x;
	py			= y;
	live		= 1;
	Give		= 0;
	m_State		= OBJST_CREATE;
	m_Time		= GetTickCount()+((1000*60)*5);
	m_LootTime	= GetTickCount()+(1000*gLootingTime);
	m_Number = number;
}

//----------------------------------------------------------------------------
// 아이템을 생성한다.  dur 포함
void CMapItem::CreateItem(int type, int level, int x, int y, float dur, BYTE Option1, BYTE Option2, BYTE Option3, BYTE NOption, DWORD number)
{
	Init();
	m_Level = level;
	m_Durability = dur;
	Convert(type, Option1,Option2,Option3, NOption);	// 0.96.40 (0x00446D00)
	px			= x;
	py			= y;
	live		= 1;
	Give		= 0;
	m_State		= OBJST_CREATE;
	// 0.96.40: 2 minutes on the ground (was 5); quest item stays 1 minute and only the owner picks it for 10.
	if( m_QuestItem == 0 )
	{
		m_Time		= GetTickCount()+((1000*60)*2);
		m_LootTime	= GetTickCount()+(1000*gLootingTime);
	}
	else
	{
		m_Time		= GetTickCount()+(1000*60);
		m_LootTime	= GetTickCount()+((1000*60)*10);
	}
	m_Number = number;	
}

//----------------------------------------------------------------------------
// 아이템을 생성한다.
void CMapItem::DropCreateItem(int type, int level, int x, int y, BYTE Option1, BYTE Option2, BYTE Option3, DWORD number)
{
	Init();
	m_Level = level;
	Convert(type, Option1,Option2,Option3);
	px      = x;
	py      = y;
	live    = 1;
	Give	= 0;
	m_State	= OBJST_CREATE;
	if( type == MAKE_ITEMNUM(14,11))
	{
		m_Time  = GetTickCount()+((1000*1));
	}
	else m_Time  = GetTickCount()+((1000*60)*5);
	m_LootTime	= GetTickCount()+(1000*gLootingTime);
	m_Number = number;
}

//----------------------------------------------------------------------------
// 아이템을 생성한다.  dur 포함
// 0.96.40 (0x00447040): carries the excellent option (NOption); durability is set before Convert;
// 2 minutes on the ground (was 5); a quest item stays 1 minute and only the owner picks it up for 10; the
// Archangel weapon (13,19 level 0 to 2) stays 15 minutes and anyone picks it up immediately.
void CMapItem::DropCreateItem(int type, int level, int x, int y, float dur, BYTE Option1, BYTE Option2, BYTE Option3, BYTE NOption, DWORD number)
{
	Init();
	m_Level = level;
	m_Durability = dur;
	Convert(type, Option1,Option2,Option3, NOption);
	px      = x;
	py      = y;
	live    = 1;
	Give	= 0;
	m_State	= OBJST_CREATE;
	if( m_QuestItem == 0 )
	{
		if( type == MAKE_ITEMNUM(14,11))
		{
			m_Time  = GetTickCount()+((1000*1));
		}
		else m_Time  = GetTickCount()+((1000*60)*2);
		m_LootTime	= GetTickCount()+(1000*gLootingTime);
	}
	else
	{
		if( type == MAKE_ITEMNUM(14,11))
		{
			m_Time  = GetTickCount()+((1000*1));
		}
		else m_Time  = GetTickCount()+(1000*60);
		m_LootTime	= GetTickCount()+((1000*60)*10);
	}
	m_Number = number;

	if( type == MAKE_ITEMNUM(13,19) && level >= 0 && level < 3 )
	{
		m_Time		= GetTickCount()+((1000*60)*15);
		m_LootTime	= GetTickCount();
	}
}

