// MapItem.h: interface for the CMapItem class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_MAPITEM_H__6DF7E787_85B8_4C31_8143_C081366A4436__INCLUDED_)
#define AFX_MAPITEM_H__6DF7E787_85B8_4C31_8143_C081366A4436__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "..\\Common\\zzzitem.h"

class CMapItem : public CItem
{
public:
	BYTE px;
	BYTE py;	
	
	BYTE live;
	BYTE Give;		// 누군가 벌써 주웠다..
	DWORD m_State;

	DWORD m_Time;
	int	  m_UserIndex;	// 누구의 아이템인가?
	DWORD m_LootTime;	// 탈취할수 있는 최소 시간
	
	VIEWPORT_PLAYER_STRUCT	VpPlayer[MAXVIEWPORTOBJECT];
	int VPCount;	
public :
	CMapItem();
	virtual ~CMapItem();
	
	void Init();
	void CreateItem(int type, int level, int x, int y, float dur, BYTE Option1, BYTE Option2, BYTE Option3, BYTE NOption, DWORD number=0);
	void CreateItem(int type, int level, int x, int y, BYTE Option1, BYTE Option2, BYTE Option3, DWORD number=0);
	void DropCreateItem(int type, int level, int x, int y, BYTE Option1, BYTE Option2, BYTE Option3, DWORD number);
	void DropCreateItem(int type, int level, int x, int y, float dur, BYTE Option1, BYTE Option2, BYTE Option3, BYTE NOption, DWORD number);
	//int  ViewportAdd(int aAddIndex, int aType, int aParent);
	//void ViewportDel(int aIndex, int aType);
};

// 0.96.40: 0x424 bytes (m_cItem stride in MapClass; Init 0x00446B40, CreateItem 0x00446D00). The
// vtable is at +0 and CItem (without vtable) at +4.
static_assert(sizeof(CMapItem) == 0x424, "CMapItem: 0x424 bytes no 0.96.40");
static_assert(offsetof(CMapItem, m_Number) == 0x04, "CMapItem::m_Number (CItem em +4)");
static_assert(offsetof(CMapItem, px) == 0x88, "CMapItem::px");
static_assert(offsetof(CMapItem, Give) == 0x8B, "CMapItem::Give");
static_assert(offsetof(CMapItem, m_State) == 0x8C, "CMapItem::m_State");
static_assert(offsetof(CMapItem, m_Time) == 0x90, "CMapItem::m_Time");
static_assert(offsetof(CMapItem, m_UserIndex) == 0x94, "CMapItem::m_UserIndex");
static_assert(offsetof(CMapItem, m_LootTime) == 0x98, "CMapItem::m_LootTime");
static_assert(offsetof(CMapItem, VpPlayer) == 0x9C, "CMapItem::VpPlayer");
static_assert(offsetof(CMapItem, VPCount) == 0x420, "CMapItem::VPCount");

#endif // !defined(AFX_MAPITEM_H__6DF7E787_85B8_4C31_8143_C081366A4436__INCLUDED_)
