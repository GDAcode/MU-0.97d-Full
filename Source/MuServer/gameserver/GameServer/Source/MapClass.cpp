// MapClass.cpp: implementation of the MapClass class.
//
// 
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include <stdio.h>
#include "..\\Include\\prodef.h"
#include "..\\Common\\winutil.h"
#include "User.h"
#include "Protocol.h"
#include "wsGameServer.h"
#include "BloodCastle.h"
#include "MapClass.h"
#include "Event.h"
#include "GameMain.h"

//----------------------------------------------------------------------------
// E X T E R N
//----------------------------------------------------------------------------
extern CwsGameServer	wsGServer;


#define TERRAIN_SCALE     100.f
#define TERRAIN_SIZE      256
#define TERRAIN_SIZE_MASK 255


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////



// 0x004431D0
MapClass::MapClass()
{
	static_assert(sizeof(MapClass) == 0x4DB68, "MapClass: 0x4DB68 bytes no 0.96.40");
	static_assert(offsetof(MapClass, m_Weather) == 0x04, "MapClass::m_Weather");
	static_assert(offsetof(MapClass, m_WeatherVariation) == 0x05, "MapClass::m_WeatherVariation");
	static_assert(offsetof(MapClass, m_WeatherTimer) == 0x08, "MapClass::m_WeatherTimer");
	static_assert(offsetof(MapClass, m_NextWeatherTimer) == 0x0C, "MapClass::m_NextWeatherTimer");
	static_assert(offsetof(MapClass, m_attrbuf) == 0x10, "MapClass::m_attrbuf");
	static_assert(offsetof(MapClass, m_width) == 0x14, "MapClass::m_width");
	static_assert(offsetof(MapClass, m_height) == 0x18, "MapClass::m_height");
	static_assert(offsetof(MapClass, path) == 0x1C, "MapClass::path");
	static_assert(offsetof(MapClass, m_cItem) == 0x20, "MapClass::m_cItem");
	static_assert(offsetof(MapClass, m_ItemCount) == 0x4DA50, "MapClass::m_ItemCount");
	static_assert(offsetof(MapClass, gRegenRect) == 0x4DA54, "MapClass::gRegenRect");
	static_assert(offsetof(MapClass, thisMapNumber) == 0x4DB64, "MapClass::thisMapNumber");

	m_Weather = 0;
	m_WeatherTimer = GetTickCount();
	m_NextWeatherTimer = (10*1000)+(rand()%(10*1000));
	init();

	SetRect(&gRegenRect[0], 130,116,151,137);	// 로렌시아
	SetRect(&gRegenRect[1], 106,236,112,243);	// 던전 (0.96.40; o 0.78.02 repetia o de Lorencia)
	SetRect(&gRegenRect[2], 197, 35,218, 50);	// 데비아스
	SetRect(&gRegenRect[3], 174,101,187,125);   // 요정숲
	SetRect(&gRegenRect[4], 201, 70,213, 81);   // LOST TOWER
	SetRect(&gRegenRect[5],  89,135, 90,136);   // 쿤둔맵
	SetRect(&gRegenRect[6],  89,135, 90,136);   //
	SetRect(&gRegenRect[7],  14, 11, 27, 23);   // 아틀란스
	SetRect(&gRegenRect[8], 187, 54,203, 69);   // 0.96.40: map 8 (Tarkan). From 9 to 16 the binary puts nothing.

	m_ItemCount = 0;
}

MapClass::~MapClass()
{
	free();
}

// 맵 번호를 체크한다.
BOOL MapNumberCheck(int map)
{
	if( map < 0 || map > MAX_MAP-1 ) return FALSE;
	return TRUE;
}

// 레벨별 태어나는 위치를 얻는다.
void MapClass::GetLevelPos(short level, short & ox, short & oy )
{
	int x, y, levelpos=0;
	int loopcount=50;
	BYTE attr;
	int w, h;
	
	/*
	if( level > 0 && level <= 5 ) levelpos = 0;
	else if( level > 5 && level <= 10 ) levelpos = 1;
	else if( level > 10 && level <= 15 ) levelpos = 2;
	else levelpos = 3;
	*/
	while( loopcount-- )
	{
		w = gRegenRect[levelpos].right-gRegenRect[levelpos].left;
		h = gRegenRect[levelpos].bottom-gRegenRect[levelpos].top;
		
		__try
		{
			x = (short)(gRegenRect[levelpos].left+(rand()%w));
			y = (short)(gRegenRect[levelpos].top +(rand()%h));
		}
		__except( w=1, h=1, EXCEPTION_EXECUTE_HANDLER )
		{
		}
		
		attr = GetAttr(x, y);
		if( ((attr&0x04) != 0x04) && 
			//((attr&0x02) != 0x02) &&
			((attr&0x08) != 0x08)) 
		{
			ox = x;
			oy = y;
			return;
		}
	}
	LogAdd(lMsg.Get(460),__FILE__, __LINE__);
	x = gRegenRect[levelpos].left;
	y = gRegenRect[levelpos].top;
}


// 지정된 위치에서 지정된 거리 내로 아무 위치나 리턴한다.
void MapClass::GetRandomLengthPos(SHORT & x, SHORT & y, int length)
{
	int lc=10;
	int px, py;
	BYTE attr;
	int maxlen;
	
	if( length < 1 ) length = 1;
	maxlen = length*2;

	while(lc--)
	{
		px = (x-length)+(rand()%maxlen);
		py = (y-length)+(rand()%maxlen);
		
		attr = GetAttr(px, py);
		if( ((attr&0x04) != 0x04) && 
			((attr&0x08) != 0x08)) 
		{
			x = px;
			y = py;
			return;
		}
	}
}

// 레벨별 태어나는 위치를 얻는다.
void MapClass::GetMapPos(short Map, short & ox, short & oy )
{
	// 0.96.40 (0x00443AB0): map 8 (Tarkan) also has its own gRegenRect.
	if( Map != 8 )
	{
		if( Map > 4 && Map != 7 ) Map = 0;
	}

	int x, y, levelpos=Map;
	int loopcount=50;
	BYTE attr;
	int w, h;

	while( loopcount-- )
	{
		w = gRegenRect[levelpos].right-gRegenRect[levelpos].left;
		h = gRegenRect[levelpos].bottom-gRegenRect[levelpos].top;
		__try
		{
			x = (short)(gRegenRect[levelpos].left+(rand()%w));
			y = (short)(gRegenRect[levelpos].top +(rand()%h));
		}
		__except(w=1, h=1, EXCEPTION_EXECUTE_HANDLER )
		{
		}	

		attr = GetAttr(x, y);
		if( ((attr&0x04) != 0x04) && 
			//((attr&0x02) != 0x02) &&
			((attr&0x08) != 0x08)) 
		{
			ox = x;
			oy = y;
			return;
		}
	}
	LogAdd(lMsg.Get(460),__FILE__, __LINE__);
	x = gRegenRect[levelpos].left;
	y = gRegenRect[levelpos].top;
}

void MapClass::LoadMapAttr(char *filename, int MapNumber)
{
	if( AttrLoad(filename) == FALSE ) 
	{
		MsgBox(lMsg.Get(564));
	}
	thisMapNumber = MapNumber;
}

// 현재 맵의 날씨를 얻는다
BYTE MapClass::GetWeather()
{
	BYTE	weather;

	weather  = m_Weather<<4;
	weather |= m_WeatherVariation;
	

	return weather;
}

// 현재 맵의 날씨를 세팅한다.
void MapClass::SetWeather(BYTE a_weather, BYTE a_variation)
{
	LPOBJECTSTRUCT	lpObj;
	BYTE	weather;

	m_Weather = a_weather;
	m_WeatherVariation = a_variation;

	weather  = m_Weather<<4;
	weather |= m_WeatherVariation;

	// 0.96.40 (0x00443DA0): only the player positions, without looking at Type
	for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
	{
		lpObj = (LPOBJECTSTRUCT)&gObj[n];
		if( lpObj->Connected > 1 && lpObj->Live && (lpObj->MapNumber == thisMapNumber ) )
		{
			CGWeatherSend(n, weather);
		}
	}
}


void MapClass::WeatherVariationProcess()
{
	LPOBJECTSTRUCT	lpObj;
	BYTE	weather;

	if( (GetTickCount()-m_WeatherTimer) > m_NextWeatherTimer )
	{
		m_WeatherTimer		= GetTickCount();
		m_NextWeatherTimer  = (10*1000)+(rand()%(10*1000));
		m_WeatherVariation  = rand()%10;
		m_Weather		    = rand()%3;
		
		weather  = m_Weather<<4;
		weather |= m_WeatherVariation;
		
		// 0.96.40 (0x00443E80): player positions only, without looking at Type
		for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
		{
			lpObj = (LPOBJECTSTRUCT)&gObj[n];
			if( lpObj->Connected > 1 && lpObj->Live && (lpObj->MapNumber == thisMapNumber) )
			{
				CGWeatherSend(n, weather);
			}
		}
	}
}

//--------------------------------------------------------------------
// 게임에 사용되는 아이테 정보를 파일로 저장해 준다.
// *** 주의 !!!! 아이템이 생성 되므로 사용후 다시 컴파일 해야한다.
void MapClass::SaveItemInfo()
{
	FILE *fp;
	int item_type, count=0;
	
	fp = fopen("iteminfo.txt", "w");
	if( fp == NULL ) 
	{
		MsgBox("File create error %s %d", __FILE__, __LINE__);
		return;
	}
	//int i=0;
	for( int i=0; i<15; i++)
	{
		if( i== 0)
		{
			fprintf(fp, "               이름 : 최소데미지,최대데미지,내구력,요구힘,요구방어력\n");
		}
		else if( i == 6 )
		{
			fprintf(fp, "\n               이름 : 방어율,내구력,요구힘,요구방어력\n");
		}
		else if( i == 7 )
		{
			fprintf(fp, "\n               이름 : 방어력,마법방어력,내구력,요구힘,요구방어력\n");
		}
		
		for( int n=0; n<15; n++, count++)
		{
 		    item_type = ItemGetNumberMake( i, n);
			if( item_type >= 0 ) 
			{			
				m_cItem[count].CreateItem(item_type, 0, 180+n, 80+i, 0, 0, 0);
				if( i < 6 )
				{
					fprintf(fp, "%18s : %4d %4d %4d %4d %4d  \n", \
						m_cItem[count].GetName(), 						
						m_cItem[count].m_DamageMin, 
						m_cItem[count].m_DamageMax, 
						m_cItem[count].m_Durability, 
						m_cItem[count].m_RequireStrength, 
						m_cItem[count].m_RequireDexterity);
				}
				else if( i == 6 )
				{
					fprintf(fp, "%18s : %4d %4d %4d %4d  \n", \
						m_cItem[count].GetName(), 						
						m_cItem[count].m_SuccessfulBlocking,
						m_cItem[count].m_Durability, 
						m_cItem[count].m_RequireStrength, 
						m_cItem[count].m_RequireDexterity);
				}
				else if( i >= 7 && i <= 11)
				{
					fprintf(fp, "%18s : %4d %4d %4d %4d %4d  \n", \
						m_cItem[count].GetName(), 						
						m_cItem[count].m_Defense,
						m_cItem[count].m_MagicDefense,
						m_cItem[count].m_Durability, 
						m_cItem[count].m_RequireStrength, 
						m_cItem[count].m_RequireDexterity);
				}
			}
		}
	}

	fclose(fp);
}

//--------------------------------------------------------------------
// 아이템 정보를 초기화 한다.
void MapClass::ItemInit()
{
/*	//SaveItemInfo();
#ifndef _DEBUG_PROTOCOL
	return;
#endif		
	
*/	
	
//	int item_type;
//	int type;
//	int index;
	
	/*
	for( int n=0; n<200; n++)
	{
		type =  rand()%MAX_ITEM_TYPE;
		index = rand()%MAX_ITEM_INDEX;
		//index = 3;
		item_type = ItemGetNumberMake( type, index);
		if( item_type >= 0 ) 
		{	
			m_cItem[n].Clear();
			m_cItem[n].CreateItem(item_type, 8, 182+(rand()%50), 128+(rand()%20), 0, 1);
			//m_cItem[n].CreateItem(item_type, 8, 182, 128+n, 0, 0);//rand()%2);
			//m_cItem[n].CreateItem(item_type, 0, 182+n, 128, 0, 1);
		}
	}
	*/
	/*
	int n=0;
	int type = 0; 	int index =7;
	int level=0;
	int item_type;

	// 황동 세트
	type = 7; 	index =8; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 182,128, 0, 0, 1, 0);	n++;	
	*/
	/*
	type = 8; 	index =8; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 182,128, 0, 0, 0, 1 );	n++;

	type = 9; 	index =8; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 182,128, 0, 0, 0);	n++;
	
	type = 10; 	index =8; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 182,128, 0, 0, 0);	n++;

	type = 11; 	index =8; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level+1, 182,128, 0, 0, 0);	n++;

	type = 0; 	index =5; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 182,128, 0, 0, 0);	n++;
	
	type = 0; 	index =5; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 182,128, 0, 0, 0);	n++;
	
	// 스핑크스 세트
	type = 7; 	index =7; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 184,128, 0, 0, 0);	n++;	
	
	type = 8; 	index =7; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 184,128, 0, 0, 0);	n++;

	type = 9; 	index =7; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 184,128, 0, 0, 0);	n++;
	
	type = 10; 	index =7; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 184,128, 0, 0, 0);	n++;

	type = 11; 	index =7; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level+1, 184,128, 0, 0, 0);	n++;
	
	type = 5; 	index =3; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, 2, 184,128, 0, 0, 0);	n++;
	

	// 정령세트
	type = 7; 	index =13; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 186,128, 0, 0, 0);	n++;	
	
	type = 8; 	index =13; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 186,128, 0, 0, 0);	n++;

	type = 9; 	index =13; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 186,128, 0, 0, 0);	n++;
	
	type = 10; 	index =13; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 186,128, 0, 0, 0);	n++;

	type = 11; 	index =13; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level+1, 186,128, 0, 0, 0);	n++;
	
	type = 4; 	index =4; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 186,128, 1, 0, 0);	n++;

	// 서팬드석궁
	type = 4; 	index =12; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 150,128, 1, 0, 0);	n++;

	// 철판세트 

	type = 7; 	index =9; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 188,128, 0, 0, 0);	n++;	
	
	type = 8; 	index =9; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 188,128, 0, 0, 0);	n++;

	type = 9; 	index =9; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 188,128, 0, 0, 0);	n++;
	
	type = 10; 	index =9; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 188,128, 0, 0, 0);	n++;

	type = 11; 	index =9; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level+1, 188,128, 0, 0, 0);	n++;

	type = 0; 	index =13; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 188,128, 0, 0, 0);	n++;
	
	type = 0; 	index =13; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 188,128, 0, 0, 0);	n++;
	
	// 
	// 철판세트 
	level = 7;
	type = 7; 	index =9; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 200,128, 0, 0, 0);	n++;	
	
	type = 8; 	index =9; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 200,128, 0, 0, 0);	n++;

	type = 9; 	index =9; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 200,128, 0, 0, 0);	n++;
	
	type = 10; 	index =9; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 200,128, 0, 0, 0);	n++;

	type = 11; 	index =9; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 200,128, 0, 0, 0);	n++;

	type = 0; 	index =13; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 200,128, 1, 0, 0);	n++;
	
	type = 0; 	index =13; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 200,128, 1, 0, 0);	n++;

	// 스핑크스 세트
	type = 7; 	index =7; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 202,128, 0, 0, 0);	n++;	
	
	type = 8; 	index =7; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 202,128, 0, 0, 0);	n++;

	type = 9; 	index =7; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 202,128, 0, 0, 0);	n++;
	
	type = 10; 	index =7; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 202,128, 0, 0, 0);	n++;

	type = 11; 	index =7; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level+1, 202,128, 0, 0, 0);	n++;
	
	type = 5; 	index =4; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, 5, 202,128, 0, 0, 0);	n++;
	

	// 정령세트
	type = 7; 	index =13; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 186,128, 0, 0, 0);	n++;	
	
	type = 8; 	index =13; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 186,128, 0, 0, 0);	n++;

	type = 9; 	index =13; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 186,128, 0, 0, 0);	n++;
	
	type = 10; 	index =13; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 186,128, 0, 0, 0);	n++;

	type = 11; 	index =13; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level+1, 186,128, 0, 0, 0);	n++;
	
	type = 4; 	index =12; item_type = ItemGetNumberMake( type, index);
	m_cItem[n].CreateItem(item_type, level, 186,128, 1, 0, 0);	n++;
	*/
}

//--------------------------------------------------------------------
// 몬스터가 맵에 아이템을 떨군다.
// 0.96.40 (0x004443B0): takes the excellent option (NOption) before the owner. Returns the item
// position on the map, or -1 if it did not fit or if the spot does not accept items.
int MapClass::MonsterItemDrop(int type, int level, float dur, int x, int y, BYTE Option1, BYTE Option2, BYTE Option3, BYTE NOption, int aIndex, DWORD number)
{
	int  count, counttot=0;
	BYTE	attr;

	//못가는 곳이라면 아이템도 못 버리게..
	attr = GetAttr(x, y);
	if( ((attr&0x04) == 0x04) ||
		((attr&0x08) == 0x08) ) return -1;
	
	count = m_ItemCount;
	while( TRUE )
	{
		// 비어있는 공간을 찾아서..
		if( m_cItem[count].IsItem() == FALSE )
		{
			m_cItem[count].CreateItem(type, level, x, y, dur, Option1, Option2, Option3, NOption, number);
			m_cItem[count].m_UserIndex = aIndex;
			m_ItemCount++;
			if( m_ItemCount > MAX_MAPITEM-1 ) m_ItemCount = 0;
			return count;
		}
		count++;
		if( count > MAX_MAPITEM-1 ) count=0;
		counttot++;
		if( counttot > MAX_MAPITEM-1 ) break;
	}
	LogAdd(lMsg.Get(461), __FILE__, __LINE__);
	return -1;
}


//--------------------------------------------------------------------
// aIndex 유저가 맵에 아이템을 버린다.
// 0.96.40 (0x00444590): carries the excellent option (NOption) before the serial number.
BOOL MapClass::ItemDrop(int type, int level, float dur, int x, int y, BYTE Option1, BYTE Option2, BYTE Option3, BYTE NOption, DWORD number, int aIndex)
{
	int  count, counttot=0;
	BYTE	attr;

	//못가는 곳이라면 아이템도 못 버리게..
	attr = GetAttr(x, y);
	if( ((attr&0x04) == 0x04) ||
		((attr&0x08) == 0x08) ) return FALSE;
	
	count = m_ItemCount;
	while( TRUE )
	{
		// 비어있는 공간을 찾아서..
		if( m_cItem[count].IsItem() == FALSE )
		{
			m_cItem[count].DropCreateItem(type, level, x, y, dur, Option1, Option2, Option3, NOption, number);
			m_cItem[count].m_UserIndex = aIndex;
			m_ItemCount++;
			if( m_ItemCount > MAX_MAPITEM-1 ) m_ItemCount = 0;

			// Blood Castle (0x00444590): the Archangel weapon went back to the ground
			if( CHECK_BLOODCASTLE(thisMapNumber) && type == MAKE_ITEMNUM(13,19) && CHECK_LIMIT(level, 3) )
			{
				BLOODCASTLE_BRIDGE * lpBridge = &g_BloodCastle.m_BridgeData[thisMapNumber-MAP_INDEX_BLOODCASTLE1];
				if( lpBridge->m_nBC_QUESTITEM_SERIAL != -1 && number == (DWORD)lpBridge->m_nBC_QUESTITEM_SERIAL && lpBridge->m_iBC_QUEST_ITEM_USER_INDEX != -1 )
				{
					LogAddTD("[Blood Castle] (%d) (Account:%s, Name:%s) Dropped Angel King's Weapon (%d)",
						thisMapNumber-MAP_INDEX_BLOODCASTLE1+1,
						gObj[lpBridge->m_iBC_QUEST_ITEM_USER_INDEX].AccountID,
						gObj[lpBridge->m_iBC_QUEST_ITEM_USER_INDEX].Name,
						lpBridge->m_btBC_QUEST_ITEM_NUMBER
						);
					lpBridge->m_iBC_QUEST_ITEM_USER_INDEX = -1;
					lpBridge->m_btBC_QUEST_ITEM_NUMBER = 0;
				}
			}
			return TRUE;
		}
		count++;
		if( count > MAX_MAPITEM-1 ) count=0;
		counttot++;
		if( counttot > MAX_MAPITEM-1 ) return FALSE;
	}
	LogAdd(lMsg.Get(461), __FILE__, __LINE__);
	return FALSE;
}

//--------------------------------------------------------------------
// 유저가 맵에 아이템을 버린다.
BOOL MapClass::ItemDrop(int type, int level, int x, int y, BYTE Option1, BYTE Option2, BYTE Option3, DWORD number, int aIndex)
{
	int  count, counttot=0;
	BYTE	attr;

	//못가는 곳이라면 아이템도 못 버리게..
	attr = GetAttr(x, y);
	if( ((attr&0x04) == 0x04) ||
		((attr&0x08) == 0x08) ) return FALSE;
	
	count = m_ItemCount;
	while( TRUE )
	{
		// 비어있는 공간을 찾아서..
		if( m_cItem[count].IsItem() == FALSE )
		{
			m_cItem[count].DropCreateItem(type, level, x, y, Option1, Option2, Option3, number);
			m_cItem[count].m_UserIndex = aIndex;
			m_ItemCount++;
			if( m_ItemCount > MAX_MAPITEM-1 ) m_ItemCount = 0;

			// Blood Castle (0x00444940): here the binary only releases the weapon owner, without log
			if( CHECK_BLOODCASTLE(thisMapNumber) && type == MAKE_ITEMNUM(13,19) && CHECK_LIMIT(level, 3) )
			{
				BLOODCASTLE_BRIDGE * lpBridge = &g_BloodCastle.m_BridgeData[thisMapNumber-MAP_INDEX_BLOODCASTLE1];
				if( lpBridge->m_nBC_QUESTITEM_SERIAL != -1 && number == (DWORD)lpBridge->m_nBC_QUESTITEM_SERIAL )
					lpBridge->m_iBC_QUEST_ITEM_USER_INDEX = -1;
			}
			return TRUE;
		}
		count++;
		if( count > MAX_MAPITEM-1 ) count=0;
		counttot++;
		if( counttot > MAX_MAPITEM-1 ) return FALSE;
	}
	LogAdd(lMsg.Get(461), __FILE__, __LINE__);
	return FALSE;
}


//--------------------------------------------------------------------
// 돈을 맵에 떨어뜨린다.
BOOL MapClass::MoneyItemDrop(int money, int x, int y)
{
	int  count, counttot=0;
	
	BYTE	attr;

	//못가는 곳이라면 아이템도 못 버리게..
	attr = GetAttr(x, y);
	if( ((attr&0x04) == 0x04) ||
		((attr&0x08) == 0x08) ) return FALSE;

	count = m_ItemCount;
	while( TRUE )
	{

		// 비어있는 공간을 찾아서..
		if( m_cItem[count].IsItem() == FALSE )
		//if( m_cItem[count].live == 0 && m_cItem[count].m_State == OBJST_NONE )
		{
			//m_cItem[count].Clear();
			m_cItem[count].m_Type		= GOLD_TYPE_INDEX;
			m_cItem[count].m_SellMoney  = money;
			m_cItem[count].m_BuyMoney	= money;
			m_cItem[count].px			= x;
			m_cItem[count].py			= y;
			m_cItem[count].live			= 1;
			m_cItem[count].Give         = 0;
			m_cItem[count].m_State		= OBJST_CREATE;
			m_cItem[count].m_Time       = GetTickCount()+(1000*gZenDurationTime);	// 0.96.40 (0x00444BF0): ZenDurationTime do cfg
			m_cItem[count].m_LootTime	= 0;//GetTickCount()+(1000*gLootingTime);
			m_ItemCount++;
			if( m_ItemCount > MAX_MAPITEM-1 ) m_ItemCount = 0;
			return TRUE;
		}
		count++;
		if( count > MAX_MAPITEM-1 ) count=0;
		counttot++;
		if( counttot > MAX_MAPITEM-1 ) return FALSE;
	}
	return FALSE;
}


//--------------------------------------------------------------------
// 맵에서 아이템을 삭제한다.
BOOL MapClass::ItemGive(int aIndex, int item_num)
{	
	if( !CHECK_LIMIT( item_num, MAX_MAPITEM ) )
	{
		LogAdd(lMsg.Get(462), __FILE__, __LINE__);
		return FALSE;
	}

	if( gObj[aIndex].MapNumber != thisMapNumber )
	{
		LogAdd(lMsg.Get(463),__FILE__, __LINE__,  gObj[aIndex].MapNumber, gObj[aIndex].Name);
		return FALSE;
	}
	if( m_cItem[item_num].IsItem() == FALSE ) {
		LogAdd(lMsg.Get(464), __FILE__, __LINE__, gObj[aIndex].Name);
		return FALSE;
	}
	if( m_cItem[item_num].Give == 1 ) {
		return FALSE;
	}
	if( m_cItem[item_num].live == 0 ) 
	{
		return FALSE;
	}		

	int disx= m_cItem[item_num].px-gObj[aIndex].X;
	int disy= m_cItem[item_num].py-gObj[aIndex].Y;

	// 멀리 있는 아이템을 주울수 없다..
	if( disx > 2 || disx < -2 ) return FALSE;
	if( disy > 2 || disy < -2 ) return FALSE;

	int lootresult=1;

	if( gLootingTime > 0 )
	{
		if( m_cItem[item_num].m_UserIndex != -1 )
		{
			if( GetTickCount() < m_cItem[item_num].m_LootTime )
			{
				// 0.96.40 (0x00444E50): the three LogAddL of 0.78.02 (check, party, someone else's item) are not
				// in the binary
				// 자기 아이템이 아니면..
				if( aIndex != m_cItem[item_num].m_UserIndex )
				{
					lootresult = 0;
					// 파티가 있고..
					// 0.96.40 (0x00444E50): item de quest nem o grupo do dono pega
					if( m_cItem[item_num].m_QuestItem == 0 && gObj[aIndex].PartyNumber >= 0 )
					{
						// 나의 파티원 들 이라면..
						if( gObj[aIndex].PartyNumber == gObj[m_cItem[item_num].m_UserIndex].PartyNumber )
						{
							// Blood Castle (0x00445129): not even the party picks up another's Jewel of Chaos or weapon
							if( CHECK_BLOODCASTLE(gObj[aIndex].MapNumber) &&
								( m_cItem[item_num].m_Type == MAKE_ITEMNUM(12,15) ||
								  (m_cItem[item_num].m_Type == MAKE_ITEMNUM(13,19) && CHECK_LIMIT(m_cItem[item_num].m_Level, 3)) ) )
								lootresult = 0;
							else
							lootresult = 1;
						}
					}
				}
			}
		}
	}

	if( lootresult == 0 )
	{
		char szTemp[256];
		wsprintf(szTemp,lMsg.Get(1152), gObj[aIndex].Name);
		GCServerMsgStringSend(szTemp, aIndex, 1);
		return FALSE;
	}

	m_cItem[item_num].m_State	= OBJST_DIECMD;
	m_cItem[item_num].Give		= 1;
	m_cItem[item_num].live		= 0;



	//LogAdd("OBJST_DIECMD1");
	return TRUE;
}

//--------------------------------------------------------------------
// 한번 루프를 돌았을때 상태를 전환해준다.
void MapClass::StateSetDestroy()
{
	DWORD CurTime=GetTickCount();
	for( int n=0; n<MAX_MAPITEM; n++)
	{
		// 비어있는 공간을 찾아서..		
		// 시간이 지난 아이템은 삭제한다.
		if( m_cItem[n].IsItem() )
		{
			if( m_cItem[n].m_State == OBJST_CREATE )
			{
				m_cItem[n].m_State = OBJST_PLAYING;
			}
			else if( m_cItem[n].m_State == OBJST_DIECMD )
			{
				m_cItem[n].Clear();
				m_cItem[n].live = 0;
				m_cItem[n].Give = 1;
			}
		}
#if (TESTSERVER == 0)
		if( m_cItem[n].IsItem() )
		{
			if( m_cItem[n].m_State != OBJST_DIECMD )
			{
				if( CurTime > m_cItem[n].m_Time )
				{
					// 0.96.40 (0x004453B0): the log also carries the serial number
					LogAddTD(lMsg.Get(1100), m_cItem[n].GetName(), m_cItem[n].m_Type, m_cItem[n].m_Level, m_cItem[n].m_Special[0], m_cItem[n].m_Number);
					m_cItem[n].m_State	= OBJST_DIECMD;
				}
			}
		}
#endif
	}
}

//----------------------------------------------------------------------------
// 맵 속성을 읽는다.
int MapClass::AttrLoad(char *filename)
{
	FILE *fp;
	BYTE  head;
	
	fp = fopen(filename, "rb");
	
	if( fp == NULL ) { return FALSE; }

	fread(&head,     1, 1, fp);
	fread(&m_width,  1, 1, fp);
	fread(&m_height, 1, 1, fp);

	if( (m_width > MAX_TERRAIN_SIZE_MASK ) || (m_height > MAX_TERRAIN_SIZE_MASK) ) {
		MsgBox(lMsg.Get(563));
		fclose(fp);
		return FALSE;
	}
	if( m_attrbuf != NULL ) 
	{
		GlobalFree(m_attrbuf);
		m_attrbuf = NULL;
	}
	m_attrbuf = (LPBYTE)GlobalAlloc(GPTR, (MAX_TERRAIN_SIZE*MAX_TERRAIN_SIZE));
	fread(m_attrbuf, MAX_TERRAIN_SIZE, MAX_TERRAIN_SIZE, fp);
	
	fclose(fp);

	path->SetMapDimensions(MAX_TERRAIN_SIZE,MAX_TERRAIN_SIZE,m_attrbuf);
	return TRUE;
}

BYTE MapClass::GetAttr(int x, int y)
{
	if( x < 0 ) return 0x04;
	if( y < 0 ) return 0x04;
	if( x > m_width-1 ) return 0x04;
	if( y > m_height-1 ) return 0x04;
	
	return (BYTE)(m_attrbuf[(y*MAX_TERRAIN_SIZE)+x]);
}

// 특정위치의 
BOOL MapClass::GetStandAttr(int x, int y)
{
	if( x > m_width-1 ) return FALSE;
	if( y > m_height-1 ) return FALSE;
	BYTE attr;

	attr = m_attrbuf[(y*MAX_TERRAIN_SIZE)+x];
	
	if( (attr&0x02) == 0x02 ) return FALSE;
	if( (attr&0x04) == 0x04 ) return FALSE;
	if( (attr&0x08) == 0x08 ) return FALSE;
	
	return TRUE;
}

// 서있을 수 있는 자리를 찾아본다.
void MapClass::SearchStandAttr(short & x, short & y)
{
	int scount=10;
	int tx, ty, tindex;
	int subx=1;

	tx = x;
	ty = y;
	tindex = y*MAX_TERRAIN_SIZE;

	if( (tx-10) < 0 ) subx = 1;
	if( (tx+10) > MAX_TERRAIN_SIZE_MASK ) subx = -1;

	while(scount--)
	{
		if( ((m_attrbuf[tindex+tx]&0x04) != 0x04) && 
			((m_attrbuf[tindex+tx]&0x02) != 0x02) &&
			((m_attrbuf[tindex+tx]&0x08) != 0x08)) // 비어있다면..
		{
			x = tx;
			y = ty;
			return;
		}
		tx += subx;
	}
}

// 캐릭터가 서있는 맵에 비트를 추가한다.
void MapClass::SetStandAttr(int x, int y)
{
	if( x > m_width-1 ) return;
	if( y > m_height-1 ) return;
	m_attrbuf[(y*MAX_TERRAIN_SIZE)+x] |= 0x02;
}

// 캐릭터가 지나가서 맵에 비트를 삭제한다.
void MapClass::ClearStandAttr(int x, int y)
{
	if( x > m_width-1 ) return;
	if( y > m_height-1 ) return;
	if( (m_attrbuf[(y*MAX_TERRAIN_SIZE)+x]&0x02) == 0x02 ) m_attrbuf[(y*MAX_TERRAIN_SIZE)+x] &= 0xFD;
}

//int test;
bool MapClass::PathFinding2(int sx,int sy,int tx,int ty,PATH_t *a)
{
	bool Success = path->FindPath(sx,sy,tx,ty,true);
	if(!Success)
	{
		Success = path->FindPath(sx,sy,tx,ty,false);
	}
	if(Success)
	{
		int PathNum = path->GetPath();

		if( PathNum > 1 )
		{
			a->PathNum = PathNum;

			unsigned char *x = path->GetPathX();
			unsigned char *y = path->GetPathY();

			for(int i=0;i<a->PathNum;i++)
			{
				a->PathX[i] = x[i];
				a->PathY[i] = y[i];
			}
			a->CurrentPath = 0;
						
			return TRUE;
		}
	}
	return FALSE;
}

inline int TERRAIN_INDEX_REPEAT(int x,int y)
{
	return (y&TERRAIN_SIZE_MASK)*TERRAIN_SIZE+(x&TERRAIN_SIZE_MASK);
}

int MapClass::CheckWall(int sx1,int sy1,int sx2,int sy2)
{
	int Index = TERRAIN_INDEX_REPEAT(sx1,sy1);//sy1*256+sy1

    int nx1,ny1,d1,d2,len1,len2;
    int px1 = sx2-sx1;
    int py1 = sy2-sy1;
    if(px1 < 0  ) {px1 = -px1;nx1 =-1           ;} else nx1 = 1;
    if(py1 < 0  ) {py1 = -py1;ny1 =-TERRAIN_SIZE;} else ny1 = TERRAIN_SIZE;
    if(px1 > py1) {len1 = px1;len2 = py1;d1 = ny1;d2 = nx1;}
    else          {len1 = py1;len2 = px1;d1 = nx1;d2 = ny1;}

	int   error = 0,count = 0;
	float Shadow = 0.f;
    do
	{
		if((m_attrbuf[Index]&0x04) == 0x04) return 0;//벽
		//if((m_attrbuf[Index]&0x08) == 0x08) return 0;//땅뚤림
		error += len2;
		if(error > len1/2) 
		{
			Index += d1;
			error -= len1;
		}
		Index += d2;
	} while(++count <= len1);
	
	return 1;
}

// 가고자 하는 곳까지 막혀있지는 않은지..
BYTE MapClass::CheckWall2(int sx1,int sy1,int sx2,int sy2)
{
	int Index = TERRAIN_INDEX_REPEAT(sx1,sy1);//sy1*256+sy1

    int nx1,ny1,d1,d2,len1,len2;
    int px1 = sx2-sx1;
    int py1 = sy2-sy1;
    if(px1 < 0  ) {px1 = -px1;nx1 =-1           ;} else nx1 = 1;
    if(py1 < 0  ) {py1 = -py1;ny1 =-TERRAIN_SIZE;} else ny1 = TERRAIN_SIZE;
    if(px1 > py1) {len1 = px1;len2 = py1;d1 = ny1;d2 = nx1;}
    else          {len1 = py1;len2 = px1;d1 = nx1;d2 = ny1;}

	int   start=0;
	int   error = 0,count = 0;
	float Shadow = 0.f;
    do
	{
		if( start == 0 ) 
		{
			if((m_attrbuf[Index]&0x02) == 0x02) return 0x02;//케릭터
		}
		else start = 1;

		if((m_attrbuf[Index]&0x04) == 0x04) return 0x04;//벽
		error += len2;
		if(error > len1/2) 
		{
			Index += d1;
			error -= len1;
		}
		Index += d2;
	} while(++count <= len1);
	
	return 0x01;
}
