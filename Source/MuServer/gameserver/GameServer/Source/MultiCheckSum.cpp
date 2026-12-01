// MultiCheckSum.cpp: implementation of the CMultiCheckSum class.
// 0.96.40: up to ten checksum tables of the main (CheckSum.dat and CheckSum1.dat to CheckSum9.dat in the
// language folder). S5.4 names; the body is the binary's.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "..\\Include\\Prodef.H"
#include "User.h"
#include "MultiCheckSum.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMultiCheckSum	g_MultiChecksum;	// 0x07302CA8

CMultiCheckSum::CMultiCheckSum()
{
	Init();
}

CMultiCheckSum::~CMultiCheckSum()
{
}

void CMultiCheckSum::Init()
{
	for( int i = 0; i < MAX_CHECKSUM_FILE_COUNT; i++ )
	{
		m_dwLoaded[i] = FALSE;
	}
	m_sFilePath[0] = NULL;
}

// 0x0049C620
void CMultiCheckSum::SetFilePath(char* filepath)
{
	strcpy(m_sFilePath, filepath);
}

// 0x0049C660
BOOL CMultiCheckSum::LoadFile()
{
	char filenames[255];

	for( int i = 0; i < MAX_CHECKSUM_FILE_COUNT; i++ )
	{
		if( i == 0 )
		{
			wsprintf(filenames, "%s\\CheckSum.dat", m_sFilePath);
		}
		else
		{
			wsprintf(filenames, "%s\\CheckSum%d.dat", m_sFilePath, i);
		}

		if( LoadFile(filenames, i) )
		{
			m_dwLoaded[i] = TRUE;
			LogAddTD("Load Checksum file : %s", filenames);
		}
	}
	return TRUE;
}

// 0x0049C770
BOOL CMultiCheckSum::LoadFile(char* filename, int index)
{
	FILE * fp;

	fp = fopen(filename, "rb");
	if( fp == NULL )
	{
		return FALSE;
	}

	fread( m_dwgCheckSum[index], 1024 * sizeof ( DWORD), 1, fp);
	fclose(fp);
	return TRUE;
}

// 0x0049C7F0: in 0.96.40 the comparison is the reverse of S5.4's. Returns TRUE (with the log
// "Compare Success") when a loaded table DIFFERS from the key, and FALSE when all of them
// match (each with the log "Compare Fail"). The caller (CGCheckMainRecv, 0x00415570) disconnects
// on TRUE. The original's log with the right checksum really is "CheckSum0-Exe Compare Fail".
// "Compare Fail" has six fields and the binary passes five arguments: the fourth %d prints the
// address of AccountID and %s reads whatever is on the stack. Here %s gets an empty string.
BOOL CMultiCheckSum::CompareCheckSum(int aIndex, DWORD TableNum, DWORD Key)
{
	for( int i = 0; i < MAX_CHECKSUM_FILE_COUNT; i++ )
	{
		if( m_dwLoaded[i] )
		{
			if( m_dwgCheckSum[i][TableNum] != Key )
			{
				LogAddTD("CheckSum%d-Exe Compare Success [%s]", i, gObj[aIndex].AccountID);
				return TRUE;
			}
			else
			{
				LogAddTD("CheckSum%d-Exe Compare Fail %d %d %d %d [%s]",
						 i,
						 m_dwgCheckSum[i][TableNum],
						 Key,
						 TableNum,
						 gObj[aIndex].AccountID,
						 "");
			}
		}
	}
	return FALSE;
}
