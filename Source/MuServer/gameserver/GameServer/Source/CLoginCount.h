// CLoginCount.h: counter of in-game characters per billing type.
//
// 0.96.40 (T27): gLCount[3] at 0x062D36E0; Init 0x0044AE70, Add 0x0044AEA0, Delete 0x0044AED0,
// Get 0x0044AF00. Names from S5.4 (CLoginCount.h).
//////////////////////////////////////////////////////////////////////

#ifndef __CLOGINCOUNT_H__
#define __CLOGINCOUNT_H__

#define MAX_LOGIN_COUNT		3

class CLoginCount
{
	int m_count;

public:
	CLoginCount();
	~CLoginCount();

	void Init();
	void Add();
	void Delete();
	int  Get();
};

extern CLoginCount	gLCount[MAX_LOGIN_COUNT];

#endif
