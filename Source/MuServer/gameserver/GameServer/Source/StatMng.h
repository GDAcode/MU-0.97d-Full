// StatMng.h: maximum fruit points per level.
//
// 0.96.40 (T27): Init 0x00459A40, GetMaxStat 0x00459B90. Two tables of 450 (the common one at +4 and the
// MG one at +0x70C). S5.4 names (StatMng.h); the Dark Lord table and the reduction ones do not exist
// in the binary.
//////////////////////////////////////////////////////////////////////

#ifndef __STATMNG_H__
#define __STATMNG_H__

#define MAX_STAT_TABLE		450		// MAX_LEVEL (350) + 100

class CStatMng
{
	int		gObjNormalAddStatTable[MAX_STAT_TABLE];
	int		gObjMagumAddStatTable[MAX_STAT_TABLE];

public:
	CStatMng();
	virtual ~CStatMng();

	void	Init();
	int		GetMaxStat(int level, int Class);
};

extern CStatMng	gStatMng;

#endif
