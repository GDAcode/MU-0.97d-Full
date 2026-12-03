#include "WZATool.h"
//-------------------------------------------------------------------------------------------------------------------------------------------

static unsigned char bBuxCode[3]	=	{0xFC, 0xCF, 0xAB};	
//-------------------------------------------------------------------------------------------------------------------------------------------

void BuxConvert(char* buf, int size)
{
	int n = 0;
	// ----
	for (n=0;n<size;n++)
	{
		buf[n]^=bBuxCode[n%3];
	}
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool SQLSyntexCheck(char* SQLString, bool bAllowSpace)
{
	bool bReturn = false;
	// ----
	if(SQLString == NULL)	// SECURITY FIX (2026-12-02)
	{
		return false;
	}
	// ----
	char* temp = strchr(SQLString, 39);  // '
	// ----
	if(temp==0)
	{
		temp=strchr(SQLString, 32);  // Space
		// ----
		if(bAllowSpace || temp==0)
		{
			bReturn = true;
		}
		else
		{
			bReturn = false;
		}
	}
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool SQLSyntexCheckConvert(char* SQLString)
{
	// SECURITY FIX (2026-12-02): this doubled each quote into a 256-byte stack buffer with no limit and then
	// copied the longer result back over the caller's string (two overflows). Nothing calls it any more: all
	// queries go through CDataBase::ExecFormat / SqlQ, which escape quotes safely. It now only reports whether
	// the string is safe as it is (no quote) and never writes.
	if(SQLString == NULL)
	{
		return false;
	}
	return (strchr(SQLString, 39) == NULL);
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool SpaceSyntexCheck(char* string)
{
	bool bReturn = false;
	// ----
	char* temp = strchr(string, 32);
	// ----
	if(temp ==0 )
	{
		bReturn = true;
	}
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool validateName(char* name, bool allowNumbers)
{
	bool bReturn = true;
	// SECURITY FIX (2026-12-03) (audit N33): an empty name passed (the loop below never ran). The minimum length
	// for characters (4) is checked by the caller, since guild names use this too.
	if (name == NULL || name[0] == 0)
	{
		return false;
	}
	for (int i = 0; i < strlen(name); i++)
	{
		int iName = (int)name[i];
		if (iName >= 65 && iName <= 90)  // AZ
		{
			continue;
		}
		if (iName >= 97 && iName <= 122)  // az
		{
			continue;
		}
		if (allowNumbers && iName >= 48 && iName <= 57)  // 09
		{
			continue;
		}
		if (iName == 45 || iName == 95)  // -_
		{
			continue;
		}
		bReturn = false;
	}
	if (strstr(name, "--") != NULL)
	{
		bReturn = false;
	}
	return bReturn;
}

//-------------------------------------------------------------------------------------------------------------------------------------------

void GetTodayString(char* szDate)
{
	tm* today		= {0};
	time_t ltime	= {0};
	// ----
	time(&ltime);
	today=localtime(&ltime);
	// ----
	today->tm_year = today->tm_year +1900;
	// ----
	wsprintf(szDate, "%02d%02d%02d", today->tm_year , today->tm_mon +1 , today->tm_mday );
}
//-------------------------------------------------------------------------------------------------------------------------------------------

DWORD MakeAccountKey(LPTSTR lpszAccountID)
{
	int len = strlen(lpszAccountID);
	// ----
	if( len <= 0 )
	{
		return 0;
	}
	// ----
	DWORD dwKey = 0;
	// ----
	for(int i=0;i<len;i++)
	{
		dwKey += lpszAccountID[i] + 17;
	}
	// ----
	dwKey = (dwKey + (10 - len) * 17) % 256;
	// ----
	return dwKey % 256;
}

//-------------------------------------------------------------------------------------------------------------------------------------------	

void PHeadSubSetB(LPBYTE lpBuf, BYTE head, BYTE sub, int size)
{
	lpBuf[0]=0xC1;	// Packets
	lpBuf[1]=size;
	lpBuf[2]=head;
	lpBuf[3]=sub;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void PHeadSetW(LPBYTE lpBuf, BYTE head,  int size) 
{
	lpBuf[0]=0xC2;	// Packets Header
	lpBuf[1]=SET_NUMBERH(size);
	lpBuf[2]=SET_NUMBERL(size);
	lpBuf[3]=head;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool ParseHeaderPacket(LPBYTE Buffer, int * lpSize, BYTE * lpheadcode, BYTE * lpxcode)
{
	bool bReturn = true;
	// ----
	int Size;
	BYTE headcode;
	BYTE xcode;
	// ----
	if((Buffer[0] == 0xC1) || (Buffer[0] == 0xC3))
	{
		Size		= Buffer[1];
		headcode	= Buffer[2];
		xcode		= Buffer[0];
	}
	else if((Buffer[0] == 0xC2) || (Buffer[0] == 0xC4))
	{
		Size		= Buffer[1] * 256;
		Size		|=Buffer[2];
		headcode	= Buffer[3];
		xcode		= Buffer[0];
	}
	else
	{
		bReturn = false;
	}
	// ----
	lpSize		= &Size;
	lpheadcode	= &headcode;
	lpxcode		= &xcode;
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------