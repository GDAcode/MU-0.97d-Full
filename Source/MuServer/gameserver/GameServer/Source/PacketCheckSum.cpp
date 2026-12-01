// PacketCheckSum.cpp: implementation of the CPacketCheckSum class.
// 0.96.40: checksum of the client functions, which arrives via 0x72. Names from S5.4; the body is the
// binary's (without the HACK_LOG and without the TESTSERVER of S5.4).
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "..\\Include\\Prodef.H"
#include "User.h"
#include "Protocol.h"
#include "GameMain.h"
#include "PacketCheckSum.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CPacketCheckSum gPacketCheckSum;	// 0x04B08CD8

// 0x0042D930
CPacketCheckSum::CPacketCheckSum()
{
	Init();
}

CPacketCheckSum::~CPacketCheckSum()
{
}

// 0x0042D9E0 (m_ChecksumTable is not zeroed)
void CPacketCheckSum::Init()
{
	m_ChecksumTableAllClearState = 0;
	memset(m_ChecksumTableClearState, 0, sizeof(m_ChecksumTableClearState));
	memset(m_ChecksumTableAVGCount, 0, sizeof(m_ChecksumTableAVGCount));
	memset(m_ChecksumTableAVG, 0, sizeof(m_ChecksumTableAVG));
	memset(PaketChecksum, 0, sizeof(PaketChecksum));
}

// 0x0042DA80: in 0.96.40 nobody calls it (no reference to the address nor thunk)
void CPacketCheckSum::Check(int aIndex)
{
	if( gObj[aIndex].m_InWebzen )
	{
		return;
	}

	for( int i = 0; i < MAX_PACKETCHECKSUMFUNC_COUNT; i++ )
	{
		if( PaketChecksum[aIndex].Check[i] == 0 )
		{
			LogAddTD("PacketCheckSum Error [%d][%s][%s] %d", aIndex, gObj[aIndex].AccountID, gObj[aIndex].Name, i);
			ClearCheckSum(aIndex);

			if( gDisconnectHackUser )
			{
				gObjCloseSet(aIndex, CL_EXIT);
			}
			return;
		}
	}

	LogAddTD("Check PacketCheckSum [%d][%s][%s]", aIndex, gObj[aIndex].AccountID, gObj[aIndex].Name);
	ClearCheckSum(aIndex);
}

// 0x0042DBC0
void CPacketCheckSum::ClearCheckSum(int aIndex)
{
	memset(&PaketChecksum[aIndex], 0, sizeof(PAKETCHECKSUM));
}

// 0x0042DC00: the mismatch only goes to the log; it does not disconnect
BOOL CPacketCheckSum::Add(int aIndex, int funcindex, DWORD checksum)
{
	if( gObj[aIndex].m_InWebzen )
	{
		return TRUE;
	}

	if( !m_ChecksumTableAllClearState )
	{
		PaketChecksum[aIndex].Check[funcindex] = checksum;
		return TRUE;
	}

	if( m_ChecksumTable[funcindex] == checksum )
	{
		PaketChecksum[aIndex].Check[funcindex] = checksum;
	}
	else
	{
		LogAddTD("PacketCheckSum : Compare Fail : [%d][%s][%s] (%d,%d)",
				 aIndex, gObj[aIndex].AccountID, gObj[aIndex].Name,
				 funcindex, checksum);
	}
	return TRUE;
}

// 0x0042DD00
void CPacketCheckSum::AddCheckSum(int aIndex, int funcindex, DWORD checksum)
{
	if( funcindex < 0 || funcindex >= MAX_PACKETCHECKSUMFUNC_COUNT )
	{
		LogAddTD("PacketCheckSum : Invalid FuncIndex : %d, %d", aIndex, funcindex);
		return;
	}

	Add(aIndex, funcindex, checksum);

	if( !m_ChecksumTableAllClearState && !m_ChecksumTableClearState[funcindex] )
	{
		m_ChecksumTableAVG[funcindex][m_ChecksumTableAVGCount[funcindex]%MAX_PACKETCHECKSUM] = checksum;
		m_ChecksumTableAVGCount[funcindex]++;

		LogAddTD("Insert PacketCheckSum %d, %d,%d", funcindex, m_ChecksumTableAVGCount[funcindex], checksum);

		if( m_ChecksumTableAVGCount[funcindex] >= MAX_PACKETCHECKSUM )
		{
			SetClearChecksumFunc(funcindex);
		}
	}
}

// 0x0042DE50
void CPacketCheckSum::SetClearChecksumFunc(int funcindex)
{
	int i;
	int iCount = 0;
	DWORD Checksum = m_ChecksumTableAVG[funcindex][0];

	for( i = 0; i < MAX_PACKETCHECKSUM; i++ )
	{
		if( m_ChecksumTableAVG[funcindex][i] == Checksum )
		{
			iCount++;
		}
	}

	if( iCount >= MAX_PACKETCHECKSUM-1 )
	{
		m_ChecksumTableClearState[funcindex] = TRUE;
		m_ChecksumTableAllClearState = TRUE;

		for( i = 0; i < MAX_PACKETCHECKSUMFUNC_COUNT; i++ )
		{
			if( !m_ChecksumTableClearState[i] )
			{
				m_ChecksumTableAllClearState = FALSE;
			}
			m_ChecksumTable[i] = m_ChecksumTableAVG[i][0];
		}

		if( m_ChecksumTableAllClearState )
		{
			LogAddTD("Complete Init Checksum");
			for( i = 0; i < MAX_PACKETCHECKSUMFUNC_COUNT; i++ )
			{
				m_ChecksumTable[i] = m_ChecksumTableAVG[i][0];
				LogAddTD("%d, %d", i, m_ChecksumTable[i]);
			}
		}
	}
}
