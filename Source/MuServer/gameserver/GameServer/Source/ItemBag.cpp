// ItemBag.cpp: implementation of the CItemBag class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "..\\Include\\ReadScript.h"
#include "DirPath.h"

#include "ItemBag.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
extern CDirPath		gDirPath;


CItemBag::CItemBag()
{
	static_assert(sizeof(CItemBag) == 0x268, "CItemBag: 0x268 bytes no 0.96.40");
	//Init();
}

CItemBag::~CItemBag()
{

}

// 0x00439A60
void CItemBag::Init(char * name)
{	
	BagObjectCount = 0;
	BagNormalItemCount = 0;
	BagExItemCount = 0;
	LoadItem(gDirPath.GetNewPath(name));	
}

// 0x00439AD0
void CItemBag::LoadItem(char *script_file)
{
	if((SMDFile=fopen(script_file,"r")) == NULL)	
	{
		LogAdd(lMsg.Get(453), script_file);
		return ;
	}
	
	SMDToken Token;
	int n=0;
	
	while( true )
	{
		Token = (*GetToken)();
		if(Token == END) break;
		if(Token == NUMBER)
		{
			n = BagObjectCount;
			BagObject[n].m_type = (int)TokenNumber;
			Token = (*GetToken)(); BagObject[n].m_index	= (int)TokenNumber;
			Token = (*GetToken)(); BagObject[n].m_level	= (int)TokenNumber;
			Token = (*GetToken)(); BagObject[n].m_op1	= (int)TokenNumber;
			Token = (*GetToken)(); BagObject[n].m_op2	= (int)TokenNumber;
			Token = (*GetToken)(); BagObject[n].m_op3	= (int)TokenNumber;
			
			//LogAdd("Item 추가 type:%d index:%d level:%d op1%d  op2:%d  op3:%d", BagObject[n].m_type, BagObject[n].m_index, BagObject[n].m_level, BagObject[n].m_op1, BagObject[n].m_op2,BagObject[n].m_op3);
			
			if( BagObject[n].m_op2 == 0 )
				BagNormalItemCount++;
			else
				BagExItemCount++;

			BagObjectCount++;
			if( BagObjectCount > MAX_ITEMBAG-1 ) break;
		}
	}
	fclose(SMDFile);
	
	LogAdd(lMsg.Get(454), script_file);
}

BYTE CItemBag::GetType(int n)
{
	if( n < 0 || n > MAX_ITEMBAG-1 ) return 0;
	return BagObject[n].m_type;
	
}

BYTE CItemBag::GetIndex(int n)
{
	if( n < 0 || n > MAX_ITEMBAG-1 ) return 0;
	return BagObject[n].m_index;
}

BYTE CItemBag::GetLevel(int n)
{
	if( n < 0 || n > MAX_ITEMBAG-1 ) return 0;
	return BagObject[n].m_level;
}

BYTE CItemBag::GetOp1(int n)
{
	if( n < 0 || n > MAX_ITEMBAG-1 ) return 0;
	return BagObject[n].m_op1;
}

BYTE CItemBag::GetOp2(int n)
{
	if( n < 0 || n > MAX_ITEMBAG-1 ) return 0;
	return BagObject[n].m_op2;
}

BYTE CItemBag::GetOp3(int n)
{
	if( n < 0 || n > MAX_ITEMBAG-1 ) return 0;
	return BagObject[n].m_op3;
}








