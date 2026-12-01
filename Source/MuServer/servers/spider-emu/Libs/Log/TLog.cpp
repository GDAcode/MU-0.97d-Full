#include "TLog.h"
//-------------------------------------------------------------------------------------------------------------------------------------------

//-------------------------------------------------------------------------------------------------------------------------------------------
// # Developed by: S@nek[BoR] && Leo123[BoR];
// # Optimized by: S@nek[BoR];
// # Operating System: Windows;
// # IDE: Microsoft Visual Studio;
// # Last change: 14.04.2010 02-46;
//-------------------------------------------------------------------------------------------------------------------------------------------

TLog g_Log;
//-------------------------------------------------------------------------------------------------------------------------------------------

TLog::TLog()
{
	PrepareClass();
}
//-------------------------------------------------------------------------------------------------------------------------------------------

TLog::~TLog()
{
	DeleteObject(m_StatusFont.font);
	DeleteObject(m_LogFont.font);
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void TLog::PrepareClass()
{
	GetCurrentDate(& m_SysTime_Start);
	GetCurrentDate(& m_SysTime_Previous);
	// ----
	sprintf(m_szFolderPath, "Logs\0");
	sprintf(m_szFilePath, "Logs_%02d.%02d.%04d.log\0",
				m_SysTime_Start.wDay, m_SysTime_Start.wMonth, m_SysTime_Start.wYear);
	// ----
	m_StatusFont.Width			= 20;
	m_StatusFont.Height			= 90;
	m_StatusFont.font			= CreateFontA(
		m_StatusFont.Height, m_StatusFont.Width,
		0, 0, FW_DONTCARE, 0, 0, 0,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
		CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
		FIXED_PITCH, "Tahoma");
	// ----
	m_LogFont.Width				= 6;
	m_LogFont.Height			= 15;
	m_LogFont.font				= CreateFontA(
		m_LogFont.Height, m_LogFont.Width,
		0, 0, FW_DONTCARE, 0, 0, 0,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
		CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
		DEFAULT_PITCH | FF_DONTCARE, "Tahoma");
	// ----
	m_StatusColors.StandByBG	= RGB(255, 0, 0);
	m_StatusColors.ActiveBG		= CreateSolidBrush(RGB(110, 240, 120));
	m_StatusColors.StandByText	= RGB(255, 255, 255);
	m_StatusColors.ActiveText	= RGB(250, 250, 250);
	// ----
	m_iTextLengthKeep			= 0;
	m_iLineCount				= 0;
	m_lLineSeq					= 0;		// #115
	m_bPaintOff					= false;	// #115
	m_xPos						= 5;
	// ----
	// # Prepare File part;
	m_bNeedWriteLog				= true;
	memset(m_LogBuffFile, 0, sizeof(m_LogBuffFile));
	// ----
	memset(m_Log, 0, sizeof(m_Log));
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void TLog::SetHandle(HWND hWnd)
{
	m_hWnd				= hWnd;
};
//-------------------------------------------------------------------------------------------------------------------------------------------

void TLog::SetWriteLogStatus(bool bStatus)
{
	m_bNeedWriteLog		= bStatus;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void TLog::SetFolderPath(const char * szFolderPath)
{
	memset(m_szFolderPath, 0, sizeof(m_szFolderPath));
	memcpy(m_szFolderPath, szFolderPath, strlen(szFolderPath));
}
//-------------------------------------------------------------------------------------------------------------------------------------------
int test = 0;
void TLog::Run()
{
	// #115: with the ZoneEmu window, the new window list reads the buffer (CopyLinesSince); nothing is painted here
	if( m_bPaintOff == true )
	{
		return;
	}
	if( (IsWindowVisible(m_hWnd) == false) || (IsIconic(m_hWnd) == true) )
	{
		return;
	}
	// ----
	m_runSync.Lock();
	// ----
	if(test == 0)
		this->PaintStatus();
	else test++;
	Sleep(0);
	this->PaintLog();
	// ----
	m_runSync.Unlock();
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void TLog::PaintStatus()
{
	m_hDC					= GetDC(m_hWnd);
	// ----
	GetClientRect(m_hWnd, & m_Rect);
	// ----
	SelectObject(m_hDC, m_StatusFont.font);
	// ----
	TextWidth				= m_StatusTextLength * m_StatusFont.Width;
	xCenterPos				= (m_Rect.right - TextWidth) / 2;
	// ----
	m_Rect.bottom			= m_StatusFont.Height;
	// ----
	FillRect(m_hDC, & m_Rect, CreateSolidBrush(m_StatusColors.StandByBG));
	// ----
	OldBkMode				= SetBkMode(m_hDC, TRANSPARENT);
	// ----
	SetTextColor(m_hDC, m_StatusColors.StandByText);
	// ----
	TextOutA(m_hDC, xCenterPos-60, 0, m_DisplayerText, m_StatusTextLength);
	// ----
	SetBkMode(m_hDC, OldBkMode);
	ReleaseDC(m_hWnd, m_hDC);
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void TLog::PaintLog()
{
	m_hDC			= GetDC(m_hWnd);
	// ----
	GetClientRect(m_hWnd, & m_Rect);
	// ----
	m_Rect.top		= m_StatusFont.Height;
	// ----
	FillRect(m_hDC, & m_Rect, (HBRUSH)GetStockObject(0));
	// ----
	m_LinesPerSize	= m_Rect.bottom - m_Rect.top;
	// ----
	m_yPos			= m_Rect.bottom - (m_LinesPerSize % m_LogFont.Height) - m_LogFont.Height;
	// ----
	m_LinesPerSize	/= m_LogFont.Height;
	// ----
	i				= m_iLineCount - 1;
	// ----
	LOG_INFO * lpInfo;
	// ----
	for(j = 0; j < m_LinesPerSize; j++, i--)
	{
		if(i < 0)
		{
			i		= LOG_LINE_COUNT - 1;
		}
		// ----
		lpInfo		= & m_Log[i];
		// ----
		if(lpInfo->Len <= 0)
		{
			break;
		}
		// ----
		SelectObject(m_hDC, m_LogFont.font);
		SetTextColor(m_hDC, RGB(GetBValue(lpInfo->Color), GetGValue(lpInfo->Color), GetRValue(lpInfo->Color)));
		// ----
		TextOut(m_hDC, m_xPos, m_yPos, lpInfo->Text, lpInfo->Len);
		// ----
		m_yPos		-= m_LogFont.Height;
	}
	// ----
	ReleaseDC(m_hWnd, m_hDC);
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void TLog::LogTextAdd(COLORREF color, char * text, int len)
{
	m_Sync.Lock();
	// ----
	if(m_iLineCount == LOG_LINE_COUNT)
	{
		m_iLineCount		= 0;
	}
	// ----
	LOG_INFO * lpInfo		= & m_Log[m_iLineCount];
	// ----
	lpInfo->Color			= color;
	// ----
	memset(lpInfo->Text, 0, sizeof(lpInfo->Text));
	// #143: the window line has LOG_LINE_LENGTH bytes; the rest of a longer line only goes to the file
	if( len > (int)sizeof(lpInfo->Text) - 1 )
	{
		len = (int)sizeof(lpInfo->Text) - 1;
	}
	memcpy(lpInfo->Text, text, len);
	// ----
	lpInfo->Len				= len;
	// ----
	m_iLineCount++;
	m_lLineSeq++;	// #115
	// ----
	m_Sync.Unlock();
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void TLog::LogAddStr(COLORREF colorText, const char * pText)
{
	GetCurrentDate(& m_SysTime);
	// ----
	// #143: limited to the buffer size (_snprintf returns negative when it truncates)
	m_iTextLength	= _snprintf(m_LogBuff, sizeof(m_LogBuff) - 1, "[%02d:%02d:%02d]  %s\0",
		m_SysTime.wHour, m_SysTime.wMinute, m_SysTime.wSecond, pText);
	m_LogBuff[sizeof(m_LogBuff) - 1] = 0;
	if( m_iTextLength < 0 || m_iTextLength > (int)sizeof(m_LogBuff) - 1 )
	{
		m_iTextLength = (int)sizeof(m_LogBuff) - 1;
	}
	// ----
	LogTextAdd(colorText, m_LogBuff, m_iTextLength);
	// ----
	if( m_bNeedWriteLog == true )
	{
		if( IsDateDifferent(& m_SysTime, & m_SysTime_Previous) == true )
		{
			sprintf(m_szFilePath, "Logs_%02d.%02d.%04d_next_%02d.%02d.%04d.log\0",
				m_SysTime.wDay, m_SysTime.wMonth, m_SysTime.wYear,
				m_SysTime_Start.wDay, m_SysTime_Start.wMonth, m_SysTime_Start.wYear);
			// ----
			GetCurrentDate(& m_SysTime_Previous);
			// ----
			// Write Data in File;
			WriteDataInFile(m_LogBuffFile, m_iTextLengthKeep);
			// ----
			// Prepare array to next data;
			memset(m_LogBuffFile, 0, sizeof(m_LogBuffFile));
			m_iTextLengthKeep	= 0;
		}
		else
		{
			// #143: the line, the line break and the terminator sprintf writes must fit. With ">=" and the accumulated size
			// being exactly LOG_TEXT_FILE_LENGTH - 1, the terminator landed in m_szFilePath[0] and the log
			// file was never written again.
			if( m_iTextLengthKeep + m_iTextLength + 2 > LOG_TEXT_FILE_LENGTH )
			{
				// Write Data in File;
				WriteDataInFile(m_LogBuffFile, m_iTextLengthKeep);
				// ----
				// Prepare array to next data;
				memset(m_LogBuffFile, 0, sizeof(m_LogBuffFile));
				m_iTextLengthKeep	= 0;
			}
		}
		// ----
		// #143: the line alone does not fit in the file buffer (LOG_TEXT_FILE_LENGTH). Before, it was
		// copied anyway, over m_szFilePath, and writing to the file silently stopped.
		// Now what was stored is flushed and the line goes straight to the file.
		if( m_iTextLength + 2 > LOG_TEXT_FILE_LENGTH )
		{
			WriteDataInFile(m_LogBuffFile, m_iTextLengthKeep);
			memset(m_LogBuffFile, 0, sizeof(m_LogBuffFile));
			m_iTextLengthKeep	= 0;
			// ----
			WriteDataInFile(m_LogBuff, m_iTextLength);
			WriteDataInFile("\n", 1);
			return;
		}
		// Keep data in buff;
		memcpy(& m_LogBuffFile[m_iTextLengthKeep],
			m_LogBuff, m_iTextLength);
		// ----
		m_iTextLengthKeep	+= m_iTextLength;
		// ----
		sprintf(& m_LogBuffFile[m_iTextLengthKeep], "\n");
		// ----
		m_iTextLengthKeep	+= 1;
	}
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void TLog::VLogAddFormat(COLORREF colorText, const char *& AddressOfFmt)
{
	m_Sync.Lock();
	// ----
	PrepareLogBuff();
	// ----	
	va_start(m_pArguments, AddressOfFmt);		// the real address of fmt. m_pArguments = (va_list)_ADDRESSOF(v) + _INTSIZEOF(v)
	_vsnprintf(m_LogTempBuff, sizeof(m_LogTempBuff) - 1, AddressOfFmt, m_pArguments);	// #143: the buffer already comes zeroed
	va_end(m_pArguments);
	// ----
	LogAddStr(colorText, m_LogTempBuff);
	// ----
	m_Sync.Unlock();
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void TLog::LogAdd(COLORREF colorText, const char * fmt, ...)
{
	VLogAddFormat(colorText, fmt);
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void TLog::LogPacket_XS(COLORREF colorText, const char * name, LPBYTE aRecv)
{
	int size = sizeof(aRecv);
	if (size > 500)
		return;

	char byteBuffer[2];
	std::string s1;
	char pBuffer[2048];

	for (int i = 0; i < size; i++)
	{
		wsprintf(byteBuffer, "%02X", aRecv[i]);
		s1 += byteBuffer;
		s1 += " ";
	}

	std::copy(s1.begin(), s1.end(), pBuffer);
	pBuffer[s1.size() - 1] = '\0';
	LogAdd(colorText, "[%s] :: pBuffer[%s]", name, pBuffer);
}

//-------------------------------------------------------------------------------------------------------------------------------------------

void TLog::SetStatusText(COLORREF colorText, char * text, ...)
{
	PrepareStatusBuff();
	// ----
	va_start(m_pArguments, text);	
	m_StatusTextLength	= vsprintf(m_DisplayerText, text, m_pArguments);
	va_end(m_pArguments);
	// ----
	m_StatusColors.StandByText		= RGB(GetBValue(colorText), GetGValue(colorText), GetRValue(colorText));
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void TLog::SetStatusText(COLORREF colorText, COLORREF colorBG, char * text, ...)
{
	PrepareStatusBuff();
	// ----
	va_start(m_pArguments, text);	
	m_StatusTextLength	= vsprintf(m_DisplayerText, text, m_pArguments);
	va_end(m_pArguments);
	// ----
	m_StatusColors.StandByText		= RGB(GetBValue(colorText), GetGValue(colorText), GetRValue(colorText));
	m_StatusColors.StandByBG		= RGB(GetBValue(colorBG), GetGValue(colorBG), GetRValue(colorBG));
}
//-------------------------------------------------------------------------------------------------------------------------------------------

// #115: the lines put in m_Log after *pSeen, oldest to newest (at most the
// LOG_LINE_COUNT the buffer holds). Updates *pSeen and returns how many it copied.
int TLog::CopyLinesSince(LONG * pSeen, LOG_INFO * pOut, int iMax)
{
	m_Sync.Lock();
	// ----
	LONG lNew	= m_lLineSeq - *pSeen;
	if( lNew < 0 )				lNew = 0;
	if( lNew > LOG_LINE_COUNT )	lNew = LOG_LINE_COUNT;
	if( lNew > iMax )			lNew = iMax;
	// ----
	for( int k = 0; k < (int)lNew; k++ )
	{
		pOut[k]	= m_Log[(m_iLineCount - (int)lNew + k + LOG_LINE_COUNT * 2) % LOG_LINE_COUNT];
	}
	// ----
	*pSeen		= m_lLineSeq;
	// ----
	m_Sync.Unlock();
	// ----
	return (int)lNew;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

// #115: the status strip text (what PaintStatus used to draw)
void TLog::GetStatusText(char * szOut, int iSize)
{
	int iLen = m_StatusTextLength;
	if( iLen < 0 )			iLen = 0;
	if( iLen > iSize - 1 )	iLen = iSize - 1;
	memcpy(szOut, m_DisplayerText, iLen);
	szOut[iLen] = 0;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void TLog::WriteDataInFile(const char * szBuf, const int iSize)
{
	if( strlen(m_szFilePath) < 1 )
	{
		return;
	}
	// ----
	CreateDirectory(m_szFolderPath, NULL);
	// ----
	sprintf(m_szFullPath, "%s\\%s\0", m_szFolderPath, m_szFilePath);
	// ----
	m_fHandle	= fopen(m_szFullPath, "a");
	// ----
	if( m_fHandle != NULL )
	{
		fwrite(szBuf, iSize, 1, m_fHandle); // Binary;
		// ----
		fclose(m_fHandle);
	}
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool TLog::IsDateDifferent(LPSYSTEMTIME lpst1, LPSYSTEMTIME lpst2)
{
	return ((lpst1->wDay != lpst2->wDay) ||
		(lpst1->wMonth != lpst2->wMonth) ||
		(lpst1->wYear != lpst2->wYear) );
}
//-------------------------------------------------------------------------------------------------------------------------------------------