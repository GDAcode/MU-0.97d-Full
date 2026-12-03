#include "TDataBase.h"
//-----------------------------------------------------------------------------------------------------------

//-----------------------------------------------------------------------------------------------------------
//# Rewrite & Devloped by Leo123[BoR] && [RCZ]ShadowKing
//# Basic Made by WebZen
//# 80% Finished , need rewrite GetAsBinary and SetAsBinary functions
//# Class Status : OK
//-----------------------------------------------------------------------------------------------------------

CDataBase::CDataBase(void)
{
	m_SQLErrorCount		= 1;
	m_AfftedRowCount 	= -1;
	m_Return			= SQL_SUCCESS;
	// ----
	memset(m_szTemp, 0, sizeof(m_szTemp));
	memset(m_szMsg,0 , sizeof(m_szMsg));
	memset(m_SqlState, 0, sizeof(m_SqlState));
	// ----
	SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, & m_hEnv);
	SQLSetEnvAttr(m_hEnv, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3,SQL_IS_INTEGER);
}
//-----------------------------------------------------------------------------------------------------------

CDataBase::~CDataBase(void)
{
	if (m_hStmt)SQLFreeHandle(SQL_HANDLE_STMT, m_hStmt);
	if (m_hDbc) SQLDisconnect(m_hDbc);
	if (m_hDbc) SQLFreeHandle(SQL_HANDLE_DBC, m_hDbc);
	if (m_hEnv) SQLFreeHandle(SQL_HANDLE_ENV, m_hEnv);
}
//-----------------------------------------------------------------------------------------------------------

bool CDataBase::Connect(const char * szHost, const char * szDataBase, const char * szUser, const char * szPassword)
{
	bool bReturn						= false;
	int	iRecored						= 1;
    SQLSMALLINT cbOutCon				= 0;
	// ----
	SQLCHAR InCon[255]					= {0};
	SQLCHAR OutCon[255]					= {0};
	SQLWCHAR szSQLState[MAX_DB_TEXT_LEN]	= {0};
	SQLWCHAR szSQLMsg[MAX_DB_TEXT_LEN]		= {0};
	// ----
	SQLAllocHandle(SQL_HANDLE_DBC, m_hEnv, & m_hDbc);
	// ----
	wsprintf((char *)InCon, "DRIVER=SQL Server;Server=%s;DATABASE=%s;UID=%s;PWD=%s;", szHost,
		szDataBase, szUser, szPassword);
	// ----
	// SECURITY FIX (2026-12-02): the whole connection string, database password included, was written to the
	// server window and to the log file. Log it with the password masked.
	{
		char szLogCon[512] = {0};
		_snprintf(szLogCon, sizeof(szLogCon) - 1, "DRIVER=SQL Server;Server=%s;DATABASE=%s;UID=%s;PWD=****;", szHost,
			szDataBase, szUser);
		OnMessage("%s", szLogCon);	// SECURITY FIX (2026-12-03): the text is data, never the printf format (a % from a player crashed the server)
	}
	// ----
	m_Return = SQLDriverConnect(m_hDbc, NULL, InCon, sizeof(InCon), OutCon,
		sizeof(OutCon), & cbOutCon, SQL_DRIVER_NOPROMPT);
	// ----
	if((m_Return == SQL_SUCCESS) || (m_Return == SQL_SUCCESS_WITH_INFO))
	{
		m_Return = SQLAllocHandle(SQL_HANDLE_STMT, m_hDbc, & m_hStmt);
		// ----
		if((m_Return == SQL_SUCCESS) || (m_Return == SQL_SUCCESS_WITH_INFO))
		{
			m_strHost = szHost;
			m_strDataBase = szDataBase;
			m_strUser = szUser;
			m_strPassword = szPassword;
			// ----
			bReturn  = true;
		}
		else
		{
			m_hStmt = 0;
		}
	}
	// ----
	return bReturn;
}
//-----------------------------------------------------------------------------------------------------------

bool CDataBase::Connect(const char * szDnsName)
{
	bool bReturn						= false;
	int	iRecored						= 1;
    SQLSMALLINT cbOutCon				= 0;
	// ----
	SQLCHAR InCon[255]					= {0};
	SQLCHAR OutCon[255]					= {0};
	SQLWCHAR szSQLState[MAX_DB_TEXT_LEN]	= {0};
	SQLWCHAR szSQLMsg[MAX_DB_TEXT_LEN]		= {0};
	// ----
	SQLAllocHandle(SQL_HANDLE_DBC, m_hEnv, & m_hDbc);
	// ----
	wsprintf((char *)InCon, "DATABASE=%s;DRIVER=SQL Server;Server=(local);", szDnsName);
	// ----
	OnMessage("%s", (char *)InCon);	// SECURITY FIX (2026-12-03): the text is data, never the printf format (a % from a player crashed the server)
	// ----
	m_Return = SQLDriverConnect(m_hDbc, NULL, InCon, sizeof(InCon), OutCon,
		sizeof(OutCon), & cbOutCon, SQL_DRIVER_NOPROMPT);
	// ----
	if((m_Return == SQL_SUCCESS) || (m_Return == SQL_SUCCESS_WITH_INFO))
	{
		m_Return = SQLAllocHandle(SQL_HANDLE_STMT, m_hDbc, & m_hStmt);
		// ----
		if((m_Return == SQL_SUCCESS) || (m_Return == SQL_SUCCESS_WITH_INFO))
		{
			m_strDnsName = szDnsName;
			// ----
			bReturn  = true;
		}
		else
		{
			m_hStmt = 0;
		}
	}
	// ----
	return bReturn;
}
//-----------------------------------------------------------------------------------------------------------

bool CDataBase::Reconnect()
{
	if(m_strDnsName.length() == 0)
	{
		return Connect(m_strHost.c_str(), m_strDataBase.c_str(), m_strUser.c_str(), m_strPassword.c_str());
	}
	else
	{
		return Connect(m_strDnsName.c_str());
	}
}
//-----------------------------------------------------------------------------------------------------------

bool CDataBase::Exec(const char * szQuery)
{
	bool bReturn = false;
	// ----
	Clear();	// #ShadowKing : clean the cursor before use it
	// ----
	m_Return = SQLExecDirect(m_hStmt, (SQLCHAR *)szQuery, SQL_NTS);
	// ----
	OnQuery("%s", szQuery);	// SECURITY FIX (2026-12-03): the text is data, never the printf format (a % from a player crashed the server)
	// ----
	if((m_Return == SQL_SUCCESS) || (m_Return == SQL_SUCCESS_WITH_INFO) || (m_Return == SQL_NO_DATA))
	{
		SQLRowCount(m_hStmt, & m_AfftedRowCount);
		SQLNumResultCols(m_hStmt, & m_nCol);
		// ----
		if (m_nCol > MAXCOL)
		{
			OnError("You have exceeded the maximum number of columns");
		}
		else if(m_nCol == 0)
		{
			Clear();
			// ----
			bReturn = true;
		}
		else
		{
			for (int i = 0 ; i < m_nCol ; i++)
			{
				SQLBindCol(m_hStmt, i+1, SQL_C_CHAR, m_Col[i], 255, & m_lCol[i]);
				SQLDescribeCol(m_hStmt, i+1, m_ColName[i], 30, NULL, NULL, NULL, NULL, NULL);
			}
			// ----
			bReturn = true;
		}
	}
	else
	{
		Diagnostic();
	}
	// ----
	return bReturn;
}
//-----------------------------------------------------------------------------------------------------------

const char * SqlQ(const char * s, size_t nMaxIn)
{
	static __declspec(thread) char	szRing[8][160];
	static __declspec(thread) int	iNext = 0;
	// ----
	char * szOut	= szRing[iNext];
	iNext			= (iNext + 1) % 8;
	// ----
	size_t nOut		= 0;
	// ----
	if(s != NULL)
	{
		for(size_t i = 0; i < nMaxIn && s[i] != 0; i++)
		{
			size_t nNeed = (s[i] == '\'') ? 2 : 1;
			// ----
			if(nOut + nNeed >= sizeof(szRing[0]))
			{
				break;
			}
			// ----
			szOut[nOut++] = s[i];
			// ----
			if(s[i] == '\'')
			{
				szOut[nOut++] = '\'';
			}
		}
	}
	// ----
	szOut[nOut] = 0;
	// ----
	return szOut;
}
//-----------------------------------------------------------------------------------------------------------

// SECURITY FIX (2026-12-02): SQL injection. Every %s in the EMU's queries sits inside quotes ('%s') and many of
// those strings come straight from client packets (character names, guild member names, account ids...).
// The old code pasted them with vsprintf, so a name like  'OR 1=1--  rewrote the query (one character delete
// wiped the whole Character table). Here every %s argument has each ' doubled to '', which is how SQL Server
// escapes a quote inside a string literal, so the value can never leave its quotes. The query is also built
// with a bound: a query that does not fit in m_szTemp is refused instead of overflowing the buffer.
// Supported conversions: %s, %d / %i / %u / %x / %X / %c (with optional flags, width, precision, h / l) and %%.
bool CDataBase::ExecFormat(const char * szQuery, ...)
{
	const size_t	nCap	= sizeof(m_szTemp);
	size_t			nOut	= 0;
	bool			bOk		= true;
	// ----
	va_start(m_pArgs, szQuery);
	// ----
	for(const char * p = szQuery; bOk == true && *p != 0; p++)
	{
		if(*p != '%')
		{
			if(nOut + 1 >= nCap) { bOk = false; break; }
			// ----
			m_szTemp[nOut++] = *p;
			// ----
			continue;
		}
		// ----
		const char * pStart = p++;
		// ----
		if(*p == '%')
		{
			if(nOut + 1 >= nCap) { bOk = false; break; }
			// ----
			m_szTemp[nOut++] = '%';
			// ----
			continue;
		}
		// ----
		while(*p == '-' || *p == '+' || *p == ' ' || *p == '#' || *p == '0') p++;
		while(*p >= '0' && *p <= '9') p++;
		// ----
		if(*p == '.')
		{
			p++;
			// ----
			while(*p >= '0' && *p <= '9') p++;
		}
		// ----
		while(*p == 'h' || *p == 'l') p++;
		// ----
		const char cConv = *p;
		// ----
		if(cConv == 's')
		{
			const char * szArg = va_arg(m_pArgs, const char *);
			// ----
			if(szArg == NULL) szArg = "";
			// ----
			for(; *szArg != 0; szArg++)
			{
				size_t nNeed = (*szArg == '\'') ? 2 : 1;
				// ----
				if(nOut + nNeed >= nCap) { bOk = false; break; }
				// ----
				m_szTemp[nOut++] = *szArg;
				// ----
				if(*szArg == '\'')
				{
					m_szTemp[nOut++] = '\'';
				}
			}
		}
		else if(cConv == 'd' || cConv == 'i' || cConv == 'u' || cConv == 'x' || cConv == 'X' || cConv == 'c')
		{
			char szSpec[32]	= {0};
			char szNum[64]	= {0};
			size_t nSpec	= (size_t)(p - pStart) + 1;
			// ----
			if(nSpec >= sizeof(szSpec)) { bOk = false; break; }
			// ----
			memcpy(szSpec, pStart, nSpec);
			// ----
			int iArg = va_arg(m_pArgs, int);
			// ----
			if(cConv == 'c' && iArg == '\'')	// a quote passed as %c would also leave the literal
			{
				iArg = ' ';
			}
			// ----
			int iLen = _snprintf(szNum, sizeof(szNum) - 1, szSpec, iArg);
			// ----
			if(iLen < 0 || nOut + (size_t)iLen >= nCap) { bOk = false; break; }
			// ----
			memcpy(&m_szTemp[nOut], szNum, iLen);
			nOut += iLen;
		}
		else
		{
			bOk = false;	// unsupported conversion (or a lone % at the end): refuse rather than guess
		}
	}
	// ----
	va_end(m_pArgs);
	// ----
	if(bOk == false)
	{
		m_szTemp[0] = 0;
		// ----
		OnError("[CDataBase][ExecFormat] :: query refused (too long or unsupported format): %.80s", szQuery);
		// ----
		return false;
	}
	// ----
	m_szTemp[nOut] = 0;
	// ----
	return Exec(m_szTemp);
}
//-----------------------------------------------------------------------------------------------------------

int CDataBase::FindCol(const char * szName)
{
	int iReturn = -1;
	// ----
	for (int i = 0 ; i < m_nCol ; i++)
	{
		if (stricmp(szName, (LPCTSTR)m_ColName[i]) == 0)
		{
			iReturn = i;
			// ----
			break;
		}
	}
	// ----
	return iReturn;
}
//-----------------------------------------------------------------------------------------------------------

int CDataBase::GetInt(int nCol)
{
	int iReturn = CQUERYNOCOL;
	// ----
	if (nCol <= m_nCol)
	{
		if (m_lCol[nCol] != SQL_NULL_DATA)
		{
			iReturn = atoi(m_Col[nCol]);
		}
		else
		{
			iReturn = CQUERYNULL;
		}
	}
	// ----
	return iReturn;
}
//-----------------------------------------------------------------------------------------------------------

int CDataBase::GetInt(const char *sCol)
{
	int iReturn = CQUERYNOCOL;
	int n		= -1;
	// ----
	n = FindCol(sCol);
	// ----
	if (n != -1)
	{
		iReturn = GetInt(n);
	}
	// ----
	return iReturn;
}
//-----------------------------------------------------------------------------------------------------------

__int64 CDataBase::GetInt64(int nCol)
{
	__int64 iReturn = CQUERYNOCOL;
	// ----
	if (nCol <= m_nCol)
	{
		if (m_lCol[nCol] != SQL_NULL_DATA)
		{
			iReturn = _atoi64(m_Col[nCol]);
		}
		else
		{
			iReturn = CQUERYNULL;
		}
	}
	// ----
	return iReturn;
}
//-----------------------------------------------------------------------------------------------------------

__int64 CDataBase::GetInt64(const char *sCol)
{
	__int64 iReturn = CQUERYNOCOL;
	int n		= -1;
	// ----
	n = FindCol(sCol);
	// ----
	if (n != -1)
	{
		iReturn = GetInt64(n);
	}
	// ----
	return iReturn;
}
//-----------------------------------------------------------------------------------------------------------

float CDataBase::GetFloat(int nCol)
{
	float fReturn = CQUERYNOCOL;
	// ----
	if (nCol <= m_nCol)
	{ 
		if (m_lCol[nCol] != SQL_NULL_DATA)
		{
			fReturn = (float)atof(m_Col[nCol]);
		}
		else
		{
			fReturn = CQUERYNULL;
		}
	}
	// ----
	return fReturn;
}
//-----------------------------------------------------------------------------------------------------------

float CDataBase::GetFloat(const char *sCol)
{
	float fReturn	= CQUERYNOCOL;
	int n			= -1;
	// ----
	n = FindCol(sCol);
	// ----
	if (n != -1)
	{
		fReturn = GetFloat(n);
	}
	// ----
	return fReturn;
}
//-----------------------------------------------------------------------------------------------------------

void CDataBase::GetStr(int nCol, char *buf)
{
	if (nCol > m_nCol)
	{
		buf[0] = '\0';
		return;
	}
	// ----
	if (m_lCol[nCol] == SQL_NULL_DATA) 
	{
		buf[0] = '\0';
	} 
	else 
	{
		lstrcpy(buf, m_Col[nCol]);
	}
}
//-----------------------------------------------------------------------------------------------------------

void CDataBase::GetStr(const char *sCol, char *buf)
{
	int n = -1;
	// ----
	n = FindCol(sCol);
	// ----
	if (n == -1)
	{
		buf[0] = '\0';
	} 
	else 
	{
		GetStr(n, buf);
	}
}
//-----------------------------------------------------------------------------------------------------------

int	CDataBase::GetIntExec(char * szQuery)
{
	int iReturn = CQUERYERROR;
	// ----
	if (Exec(szQuery)) 
	{
		if (Fetch() != SQL_NO_DATA)
		{	
			iReturn = GetInt(1);
			// ----
			Clear();
		}
		else
		{
			Clear();
			// ----
			iReturn = CQUERYEOF;
		}
	}
	// ----
	return iReturn;
}
//-----------------------------------------------------------------------------------------------------------

float CDataBase::GetFloatExec(char * szQuery)
{
	float fReturn = CQUERYERROR;
	// ----
	if (Exec(szQuery)) 
	{
		if (Fetch() != SQL_NO_DATA)
		{	
			fReturn = GetFloat(1);
			// ----
			Clear();
		}
		else
		{
			Clear();
			// ----
			fReturn = CQUERYEOF;
		}
	}
	// ----
	return fReturn;
}
//-----------------------------------------------------------------------------------------------------------

bool CDataBase::GetStrExec(char * szQuery, char * buf)
{
	bool bReturn = false;
	// ----
	if (Exec(szQuery))
	{
		if (Fetch() != SQL_NO_DATA)
		{
			GetStr(1,buf);
			// ----
			Clear();
			// ----
			bReturn = true;
		}
		else
		{
			Clear();
			// ----
			buf[0] = '\0';
		}
	}
	else
	{
		buf[0] = '\0';
	}
	// ----
	return bReturn;
}
//-----------------------------------------------------------------------------------------------------------

int CDataBase::GetAsBinaryN(LPTSTR lpszStatement, LPBYTE OUT lpszReturnBuffer, int nBufSize)
{/* add Clear(); before query */
	SQLINTEGER BufLen = 0;
	SQLCHAR SQLBinary[10000];
	SQLINTEGER lOfs = 0;
	SQLINTEGER SQLLen;
	SQLRETURN SQLResult;

	Clear(); // #ShadowKing

	//SQLAllocHandle(SQL_HANDLE_STMT, m_hConnection, &m_hStmt);

	OnQuery("%s", lpszStatement);	// SECURITY FIX (2026-12-03): the text is data, never the printf format (a % from a player crashed the server)

	SQLResult = SQLExecDirect(m_hStmt, (SQLTCHAR *)lpszStatement, SQL_NTS);


	if ( SQLResult != SQL_SUCCESS )
	{
		Diagnostic();
		return -1;
	}

	// SECURITY FIX (2026-12-02): only the first row is read, and every chunk is copied at the right offset
	// and never past nBufSize (the rest of the column is drained and dropped). Returns the bytes copied.
	if ( nBufSize <= 0 )
	{
		Clear();
		return -1;
	}
	while ( true )
	{
		SQLResult = SQLFetch(m_hStmt);

		if ( SQLResult == SQL_NO_DATA )
			break;

		lOfs = 0;

		while ( true )
		{

			SQLResult = SQLGetData(m_hStmt,
				1, SQL_C_BINARY , SQLBinary, sizeof(SQLBinary), &SQLLen);

			if ( SQLResult == SQL_NO_DATA )
				break;

			if ( SQLLen == -1 )
			{
				Clear();
				return 0;
			}

			if ( SQLResult == SQL_SUCCESS )
			{
				BufLen = SQLLen;
			}
			else if ( SQLResult == SQL_SUCCESS_WITH_INFO )
			{
				BufLen = sizeof(SQLBinary);
			}
			else
			{
				break;
			}
			if ( BufLen < 0 || BufLen > (SQLINTEGER)sizeof(SQLBinary) )
			{
				BufLen = sizeof(SQLBinary);
			}

			SQLINTEGER nCopy = BufLen;
			if ( lOfs + nCopy > nBufSize )
			{
				nCopy = nBufSize - lOfs;
			}
			if ( nCopy > 0 )
			{
				memcpy(lpszReturnBuffer + lOfs, SQLBinary, nCopy);
				lOfs += nCopy;
			}
		}
		break;
	}

	//SQLFreeHandle(SQL_HANDLE_STMT, m_hStmt);
	return lOfs;
}
//-----------------------------------------------------------------------------------------------------------

void CDataBase::SetAsBinary(LPTSTR lpszStatement, LPBYTE lpBinaryBuffer, SQLUINTEGER BinaryBufferSize)
{ /* add Clear(); before query */

	Clear(); // #ShadowKing

	SQLINTEGER cbValueSize = -0x64 - BinaryBufferSize;
	SQLPOINTER pToken;
	SQLRETURN Result;

	SQLBindParameter(m_hStmt, 1, SQL_PARAM_INPUT,
		SQL_C_BINARY , SQL_LONGVARBINARY, BinaryBufferSize, 0, (SQLPOINTER)1, 0, &cbValueSize);

	OnQuery("%s", lpszStatement);	// SECURITY FIX (2026-12-03): the text is data, never the printf format (a % from a player crashed the server)
	SQLExecDirect(m_hStmt, (SQLTCHAR *)lpszStatement, SQL_NTS);
	Result = SQLParamData(m_hStmt, &pToken);

	int lOfs=0;

	// SECURITY FIX (2026-12-02): it copied a fixed 10000 bytes from the caller's buffer (much smaller: read past
	// it) into a 10000-byte stack buffer and sent BinaryBufferSize bytes from there. Send the caller's buffer
	// directly, exactly BinaryBufferSize bytes.
	while ( Result == SQL_NEED_DATA )
	{
		Result = SQLPutData(m_hStmt, lpBinaryBuffer, BinaryBufferSize);
		Result = SQLParamData(m_hStmt, &pToken);
		lOfs += BinaryBufferSize;
	}

	SQLParamData(m_hStmt, &pToken);
	Clear();
}
//-----------------------------------------------------------------------------------------------------------
