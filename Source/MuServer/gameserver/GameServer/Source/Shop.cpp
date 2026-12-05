// Shop.cpp: implementation of the CShop class.
// 상점 아이템 제어 클래스
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "..\\Common\\zzzitem.h"
#include "..\\Include\\ReadScript.h"
#include "Dirpath.h"
#include "Shop.h"

extern CDirPath		gDirPath;


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
CShop			ShopC[MAX_SHOP];

CShop::CShop()
{
}

CShop::~CShop()
{

}

//----------------------------------------------------------------------------
// 상점 정보를 초기화 한다.
//----------------------------------------------------------------------------
void CShop::Init()
{
	SendItemDataLen  = 0;
	ItemCount = 0;
	ZeroMemory(ShopInventoryMap, MAX_SHOPITEM);
}

//----------------------------------------------------------------------------
// 아이템을 상점 인벤토리에 추가한다.
//----------------------------------------------------------------------------
BOOL CShop::InsertItem(int type, int index, int level, int dur, int op1, int op2, int op3)
{
	int itemp;
	int width, height;
	int x, y;
	int blank=-1;

	// 0.96.40 (0x00484523): type*32+index directly, without ItemGetNumberMake (which rejects an item with no
	// size in ItemAttribute); the negative test stays
	itemp = MAKE_ITEMNUM( type, index );
	if( itemp < 0 )
	{	
		MsgBox(lMsg.Get(565), __FILE__, __LINE__, type, index);
		return FALSE;
	}

	ItemGetSize( itemp, width, height);

	if( width <= 0 || height <= 0 )	// SECURITY FIX N35 (2026-12-03): zero size would fill no cell
	{
		MsgBox(lMsg.Get(566), __FILE__, __LINE__);
		return FALSE;
	}

	for( y=0; y<15; y++)
	{
		for( x=0; x<8; x++)
		{
			// 비어있는지 체크
			if( ShopInventoryMap[(y*8)+x] == 0 )
			{
				blank = InentoryMapCheck( x, y, width, height);
				if( blank >= 0 ) goto SearchOk;
			}
		}
	}

	if( blank < 0 ) 
	{
		MsgBox("error-L2 : %s %d",__FILE__, __LINE__);
		return FALSE;
	}

SearchOk :	// GO TO

	m_item[blank].m_Level = level;
	// 0.96.40 (0x00484510): without durability in shopN.txt, the item's max applies; and it is
	// set before Convert, which uses the current durability.
	if( dur == 0 ) dur = ItemGetDurability(itemp, level, 0);
	m_item[blank].m_Durability = (float)dur;
	m_item[blank].Convert(itemp, op1, op2, op3, 0, 1);
	m_item[blank].Value();

	// 미리패킷 데이터를 만든다.
	SendItemData[SendItemDataLen] = blank;
	SendItemDataLen += 1;
	ItemByteConvert( (SendItemData+SendItemDataLen), m_item[blank] );
	SendItemDataLen += 4;
	ItemCount++;
	return TRUE;
}

//----------------------------------------------------------------------------
// 아이템을 넣을 자리가 있는지 체크
//----------------------------------------------------------------------------
int CShop::InentoryMapCheck(int sx, int sy, int width, int height)
{
	int x, y;
	int blank = 0;

	if( (sx+width) > 8 ) // 가로 크기를 넘었으면
	{
		return -1;
	}
	if( (sy+height) > 15 ) {
		return -1;
	}
	
	for( y=0; y<height; y++)
	{		
		for(x=0; x<width; x++)
		{
			if( ShopInventoryMap[((sy+y)*8)+(sx+x)] ) 
			{
				blank++;
				break;
			}
		}
	}
	if( blank == 0 ) 
	{
		for( y=0; y<height; y++)
		{
			for(x=0; x<width; x++)
			{
				ShopInventoryMap[((sy+y)*8)+(sx+x)] = 1;
			}
		}
		return ((sy*8)+sx);
	}
	return -1;
}

//----------------------------------------------------------------------------
// 사점에서 사용하게될 아이템들을 파일에서 읽어온다.
//----------------------------------------------------------------------------
int CShop::LoadShopItem(char *filename)
{
	Init();
	if((SMDFile=fopen(filename,"r")) == NULL)	
	{
		MsgBox("Shop data load error %s", filename);
		return FALSE;
	}

	SMDToken Token;

	int type, index, level, dur;
	int op1, op2, op3;
	while(true)
	{
		Token = (*GetToken)();
		if(Token == END) break;
		if(Token == NUMBER)
		{
			type  = (int)TokenNumber; 		
			Token = (*GetToken)();	index = (int)TokenNumber;		
			Token = (*GetToken)();	level = (int)TokenNumber;
			Token = (*GetToken)();	dur   = (int)TokenNumber;
			Token = (*GetToken)();	op1   = (int)TokenNumber;
			Token = (*GetToken)();	op2   = (int)TokenNumber;
			Token = (*GetToken)();	op3   = (int)TokenNumber;

			if( InsertItem(type, index, level, dur, op1, op2, op3) == FALSE )
			{
				MsgBox("error-L3 : %s %s %d", filename, __FILE__, __LINE__);
			}
		}
	}
	fclose(SMDFile);
	
	return TRUE;
}

// 상점데이터를 로딩한다.
BOOL ShopDataLoad()
{
	ShopC[0].LoadShopItem(gDirPath.GetNewPath("shop0.txt"));
	ShopC[1].LoadShopItem(gDirPath.GetNewPath("shop1.txt"));
	ShopC[2].LoadShopItem(gDirPath.GetNewPath("shop2.txt"));
	ShopC[3].LoadShopItem(gDirPath.GetNewPath("shop3.txt"));
	ShopC[4].LoadShopItem(gDirPath.GetNewPath("shop4.txt"));	
	ShopC[5].LoadShopItem(gDirPath.GetNewPath("shop5.txt"));
	ShopC[6].LoadShopItem(gDirPath.GetNewPath("shop6.txt"));
	ShopC[7].LoadShopItem(gDirPath.GetNewPath("shop7.txt"));
	ShopC[8].LoadShopItem(gDirPath.GetNewPath("shop8.txt"));
	ShopC[9].LoadShopItem(gDirPath.GetNewPath("shop9.txt"));
	ShopC[10].LoadShopItem(gDirPath.GetNewPath("shop10.txt"));
	
	LogAdd(lMsg.Get(465));
	return TRUE;
}
