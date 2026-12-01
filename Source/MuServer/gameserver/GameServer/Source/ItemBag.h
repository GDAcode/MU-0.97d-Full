// ItemBag.h: interface for the CItemBag class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_ITEMBAG_H__15EE26B2_9BF9_47CE_ADD7_9A0F6E06B825__INCLUDED_)
#define AFX_ITEMBAG_H__15EE26B2_9BF9_47CE_ADD7_9A0F6E06B825__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


// 0.96.40: 100 items per bag (CItemBag_ctor 0x00439940 builds 100 CItemBagAttr; the
// object is 0x268 bytes).
#define MAX_ITEMBAG		100

class CItemBagAttr
{
public :
	BYTE m_type;
	BYTE m_index;
	BYTE m_level;
	BYTE m_op1;
	BYTE m_op2;
	BYTE m_op3;

	CItemBagAttr()
	{
		m_type  =0;
		m_index =0;
		m_level =0;
		m_op1   =0;
		m_op2   =0;
		m_op3   =0;
	}
};


class CItemBag  
{

	CItemBagAttr BagObject[MAX_ITEMBAG];	// +0x004
	int			 BagObjectCount;			// +0x25C

	int			 BagNormalItemCount;		// +0x260 0.96.40: items with m_op2 == 0
	int			 BagExItemCount;			// +0x264 0.96.40: the others

public:

	
	CItemBag();
	virtual ~CItemBag();

	void Init(char * name = "eventitembag.txt");
	void LoadItem(char *script_file);
	int GetBagCount()
	{
		return BagObjectCount;
	}
	BYTE GetType(int n);
	BYTE GetIndex(int n);
	BYTE GetLevel(int n);
	BYTE GetOp1(int n);
	BYTE GetOp2(int n);
	BYTE GetOp3(int n);

	int	GetNormalItemCount(){return BagNormalItemCount;}	// 0x00436FD0
	int	GetExItemCount(){return BagExItemCount;}			// 0x00437000
};

#endif // !defined(AFX_ITEMBAG_H__15EE26B2_9BF9_47CE_ADD7_9A0F6E06B825__INCLUDED_)
