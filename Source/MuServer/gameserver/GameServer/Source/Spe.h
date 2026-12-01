// StreamPacketEngine.h: interface for the CStreamPacketEngine class.
//
// 0.96.40 (T23): every packet arriving from the client passes through here in RecvDataParse (0x0043F230).
// It is S5.4's Spe.h with the binary's 1024-byte buffer (AddData 0x0043FDB0 compares with 0x400;
// ExtractPacket 0x0043FE80; XorData 0x004400A0).
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_STREAMPACKETENGINE_H__C0F4554E_77C8_4E5A_A27E_10A6E10A1364__INCLUDED_)
#define AFX_STREAMPACKETENGINE_H__C0F4554E_77C8_4E5A_A27E_10A6E10A1364__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAX_SPE_BUFFERSIZE	( 1024 )
#define SIZE_SPE_XORFILTER	( 32)

class CStreamPacketEngine_Server
{
public:
	CStreamPacketEngine_Server()
	{
		Clear();
	}
	virtual ~CStreamPacketEngine_Server()	{}
	void Clear( void)
	{
		m_wSize = 0;
	}

protected:
	WORD m_wSize;							// +0x04
	BYTE m_byBuffer[MAX_SPE_BUFFERSIZE];	// +0x06

protected:
	void XorData( int iStart, int iEnd, int iDir = 1)
	{
		if( iStart < iEnd )
		{
			LogAddC(LOGC_RED,"CStreamPacketEngine XorData Error %d,%d", iStart, iEnd);
			return;
		}

		BYTE byXorFilter[SIZE_SPE_XORFILTER] =
		{
			0xE7, 0x6D, 0x3A, 0x89, 0xBC, 0xB2, 0x9F, 0x73,
			0x23, 0xA8, 0xFE, 0xB6, 0x49, 0x5D, 0x39, 0x5D,
			0x8A, 0xCB, 0x63, 0x8D, 0xEA, 0x7D, 0x2B, 0x5F,
			0xC3, 0xB1, 0xE9, 0x83, 0x29, 0x51, 0xE8, 0x56
		};
		for ( int i = iStart; i != iEnd; i += iDir)
		{
			m_byBuffer[i] ^= ( m_byBuffer[i - 1] ^ byXorFilter[i%SIZE_SPE_XORFILTER]);
		}
	}

public:
	BOOL AddData( void *pSrc, WORD wSize)
	{
		if( ((m_wSize + wSize) >= MAX_SPE_BUFFERSIZE) || wSize == 0 )
		{
			LogAddC(LOGC_RED,"CStreamPacketEngine Adding Buffer Size Error %d", m_wSize + wSize);
			return FALSE;
		}

		memcpy( &m_byBuffer[m_wSize], pSrc, wSize);
		m_wSize += wSize;
		return TRUE;
	}

	int ExtractPacket( void *pTar)
	{
		WORD wSize;
		switch ( m_byBuffer[0])
		{
		case 0xC1:
			wSize = ( WORD)m_byBuffer[1];
			break;
		case 0xC2:
			wSize = ( ( WORD)m_byBuffer[1] << 8) + m_byBuffer[2];
			break;
		default:
			return ( 1);	// invalid packet
		}
		if ( m_wSize < wSize)
		{
			return ( 2);	// not complete packet
		}

		// extract
		XorData( ( int)wSize - 1, ( int)( ( m_byBuffer[0] == 0xC1) ? 3 : 4) - 1, -1);
		memcpy( pTar, m_byBuffer, wSize);

		// pull
		BYTE byTemp[MAX_SPE_BUFFERSIZE];
		m_wSize -= wSize;
		memcpy( byTemp, &m_byBuffer[wSize], m_wSize);
		memcpy( m_byBuffer, byTemp, m_wSize);
		return ( 0);	// success
	}
};

#endif // !defined(AFX_STREAMPACKETENGINE_H__C0F4554E_77C8_4E5A_A27E_10A6E10A1364__INCLUDED_)
