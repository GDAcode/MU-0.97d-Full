// PacketCheckSum.h: interface for the CPacketCheckSum class.
// 0.96.40: new file relative to 0.78.02 (0x0042D8A0 to 0x0042E010). Names from S5.4.
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_PACKETCHECKSUM_H__CEAC2C2A_90BF_43E3_8388_9431ED9ED686__INCLUDED_)
#define AFX_PACKETCHECKSUM_H__CEAC2C2A_90BF_43E3_8388_9431ED9ED686__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAX_PACKETCHECKSUMFUNC_COUNT	22		// 0x16
#define MAX_PACKETCHECKSUM				100

typedef struct
{
	DWORD	Check[MAX_PACKETCHECKSUMFUNC_COUNT];
}PAKETCHECKSUM, * LPPAKETCHECKSUM;

class CPacketCheckSum
{
	PAKETCHECKSUM	PaketChecksum[MAX_OBJECT];										// +0x00004
	int		m_ChecksumTableAllClearState;											// +0x78504
	int		m_ChecksumTableClearState[MAX_PACKETCHECKSUMFUNC_COUNT];				// +0x78508
	int		m_ChecksumTableAVGCount[MAX_PACKETCHECKSUMFUNC_COUNT];					// +0x78560
	DWORD	m_ChecksumTableAVG[MAX_PACKETCHECKSUMFUNC_COUNT][MAX_PACKETCHECKSUM];	// +0x785B8
	DWORD	m_ChecksumTable[MAX_PACKETCHECKSUMFUNC_COUNT];							// +0x7A818

public:
	CPacketCheckSum();
	virtual ~CPacketCheckSum();

	void	Init();
	void	Check(int aIndex);
	void	ClearCheckSum(int aIndex);
	BOOL	Add(int aIndex, int funcindex, DWORD checksum);
	void	AddCheckSum(int aIndex, int funcindex, DWORD checksum);
	void	SetClearChecksumFunc(int funcindex);
};

extern CPacketCheckSum gPacketCheckSum;

#endif // !defined(AFX_PACKETCHECKSUM_H__CEAC2C2A_90BF_43E3_8388_9431ED9ED686__INCLUDED_)
