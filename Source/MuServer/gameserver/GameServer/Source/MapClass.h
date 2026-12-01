// MapClass.h: interface for the MapClass class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_MAPCLASS_H__4C9BD96B_B053_451C_AD21_838336A62833__INCLUDED_)
#define AFX_MAPCLASS_H__4C9BD96B_B053_451C_AD21_838336A62833__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "MapItem.h"
#include "..\\Common\\zzzPath.h"


#define MAX_TERRAIN_SIZE			256
#define MAX_TERRAIN_SIZE_MASK		255


typedef struct
{
	int PathNum;
	int PathX[MAX_PATH_FIND];
	int PathY[MAX_PATH_FIND];
	int CurrentPath;
} PATH_t;


// 0.96.40: 0x4DB68 bytes (MapC[17] at 0x06354C78; constructor 0x004431D0). The static_assert for each
// field is in the constructor, because the first fields are private.
class MapClass
{
	BYTE	m_Weather;			// 0 이면 보통 날씨, 1 비, 2 눈,
	BYTE	m_WeatherVariation;	// 날씨 변화 카운트
	DWORD	m_WeatherTimer;		// 날씨 변화 타이머
	DWORD	m_NextWeatherTimer;	// 다음 날씨 변화까지 시간

public :
	LPBYTE m_attrbuf;
	int    m_width;
	int    m_height;

	PATH     *path;
	// DATA
	//CMapBase	CMap;
	CMapItem	m_cItem[MAX_MAPITEM];
	int			m_ItemCount;
	
	RECT	gRegenRect[MAX_MAP];	// 0.96.40: [MAX_MAP], as in S5.4 (was [10])
	int		thisMapNumber;

public:

	void IndexAutoPlus();
	void SaveItemInfo();

	void GetLevelPos(short level, short & ox, short & oy );
	void GetMapPos(short Map, short & ox, short & oy );
	void GetRandomLengthPos(SHORT & x, SHORT & y, int length);
	void SearchStandAttr(short & x, short & y);

	int  AttrLoad(char *filename);
	void LoadMapAttr(char *filename, int MapNumber);
	BOOL CheckWall(int sx1,int sy1,int sx2,int sy2);
	BYTE CheckWall2(int sx1,int sy1,int sx2,int sy2);

	void ItemInit();
	//BOOL ItemCreate(int type, int level);
	BOOL ItemGive(int aIndex, int item_num);
	BOOL ItemDrop(int type, int level, float dur, int x, int y, BYTE Option1, BYTE Option2, BYTE Option3, BYTE NOption, DWORD number, int aIndex=-1);
	// Outside the binary: old form, without the excellent option, only until CGItemDropRequest (T32) passes
	// NOption. While it is used, a dropped excellent item loses the option on the ground.
	BOOL ItemDrop(int type, int level, float dur, int x, int y, BYTE Option1, BYTE Option2, BYTE Option3, DWORD number, int aIndex=-1)
	{
		return ItemDrop(type, level, dur, x, y, Option1, Option2, Option3, (BYTE)0, number, aIndex);
	}
	BOOL ItemDrop(int type, int level, int x, int y, BYTE Option1, BYTE Option2, BYTE Option3, DWORD number, int aIndex=-1);
	int  MonsterItemDrop(int type, int level, float dur, int x, int y, BYTE Option1, BYTE Option2, BYTE Option3, BYTE NOption, int aIndex, DWORD number=0);
	BOOL MoneyItemDrop(int money, int x, int y);
	void WeatherVariationProcess();
	BYTE GetWeather();
	void SetWeather(BYTE weather, BYTE variation);
	void StateSetDestroy();
	// FUNCTION

	bool PathFinding2(int sx,int sy,int tx,int ty,PATH_t *a);
	void SetStandAttr(int x, int y);
	void ClearStandAttr(int x, int y);
	BOOL GetStandAttr(int x, int y);
	BYTE GetAttr(int x, int y);

	void init() 
	{
		m_attrbuf = NULL;
		path      = new PATH;
		m_width   = 0;
		m_height  = 0;
	};
	void free() 
	{
		if( m_attrbuf != NULL ) 
		{	
			GlobalFree( m_attrbuf );
			m_attrbuf = NULL;
		}
		if( path != NULL )
		{
			delete path;
			path = NULL;
		}
	};

	MapClass();
	virtual ~MapClass();

};

extern BOOL MapNumberCheck(int map);

#endif // !defined(AFX_MAPCLASS_H__4C9BD96B_B053_451C_AD21_838336A62833__INCLUDED_)
