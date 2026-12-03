//-----------------------------------------------------------------------------------------------------------
#ifndef CDataBase_H
#define CDataBase_H
//-----------------------------------------------------------------------------------------------------------

#include <windows.h>
#include <cstdio>
#include <sql.h>
#include <sqlext.h>
#include <string>
//-----------------------------------------------------------------------------------------------------------

#define MAX_DB_TEXT_LEN	500
// SECURITY FIX (2026-12-02): size of the formatted query buffer (was MAX_DB_TEXT_LEN, written by vsprintf
// with no bound). ExecFormat now refuses a query that does not fit instead of overflowing.
#define MAX_DB_QUERY_LEN	2048

// SECURITY FIX (2026-12-02): returns s with every ' doubled, for queries built with sprintf / wsprintf before
// GetAsBinary / SetAsBinary ("... WHERE Name='%s'", SqlQ(szName)). Reads at most nMaxIn characters of s (names
// arrive as fixed char[10] that may lack the terminator). The result lives in a per-thread ring of buffers,
// valid until 8 more calls on the same thread.
const char * SqlQ(const char * s, size_t nMaxIn = 64);
//-----------------------------------------------------------------------------------------------------------

enum STAFF
{
	MAXCOL			= 100,
	BLOBBATCH		= 10000,
	CQUERYNULL		= -100,
	CQUERYEOF		= -101,
	CQUERYNOCOL		= -102,
	CQUERYERROR		= -103
};
//-----------------------------------------------------------------------------------------------------------

class CDataBase
{
private:
	SQLINTEGER 	m_AfftedRowCount;
	SQLRETURN	m_Return;
	// ----
	SQLHENV 	m_hEnv;
	SQLHDBC 	m_hDbc;
	SQLHSTMT	m_hStmt;	
	SQLSMALLINT m_nCol;
	// ----
	char		m_Col[MAXCOL][255];
	SQLCHAR		m_ColName[MAXCOL][50];
	SQLINTEGER	m_lCol[MAXCOL];
	// ----
	std::string	m_strHost;
	std::string	m_strUser;
	std::string	m_strPassword;
	std::string	m_strDataBase;
	std::string	m_strDnsName;
	// ----
	char		m_szTemp[MAX_DB_QUERY_LEN];
	SQLCHAR		m_szMsg[MAX_DB_TEXT_LEN];
	SQLCHAR		m_SqlState[MAX_DB_TEXT_LEN];
	// ----
	int			m_SQLErrorCount;
	SQLSMALLINT	m_MsgOutLen;
	SQLINTEGER	m_NativeError;
	// ----
	va_list		m_pArgs;
	// ----
public:
	CDataBase(void);
	~CDataBase(void);
	// ----
	bool		Connect(const char * szHost, const char * szDataBase, const char * szUser, const char * szPassword);
	bool		Connect(const char * szDnsName);
	bool		Reconnect();
	bool		Exec(const char * szQuery);
	bool		ExecFormat(const char * szQuery, ...);
	int			FindCol(const char * szName);
	int			GetInt(int nCol);
	int			GetInt(const char *sCol);
	__int64		GetInt64(int nCol);
	__int64		GetInt64(const char *sCol);
	float		GetFloat(int nCol);
	float		GetFloat(const char *sCol);
	void		GetStr(int nCol, char *buf);
	void		GetStr(const char *sCol, char *buf);
	int			GetIntExec(char * szQuery);
	float		GetFloatExec(char * szQuery);
	bool		GetStrExec(char * szQuery, char * buf);
	// SECURITY FIX (2026-12-02): GetAsBinary did not know the size of the destination and copied whatever the
	// column held (up to 10000 bytes per chunk, with wrong offsets for more than one chunk). The size is now
	// required: callers pass an array and the template supplies its size (a pointer does not compile).
	int			GetAsBinaryN(LPSTR lpszStatement, LPBYTE OUT lpszReturnBuffer, int nBufSize);
	template <size_t N>
	int			GetAsBinary(LPSTR lpszStatement, BYTE (&lpszReturnBuffer)[N]) { return GetAsBinaryN(lpszStatement, lpszReturnBuffer, (int)N); }
	void		SetAsBinary(LPTSTR lpszStatement, LPBYTE lpBinaryBuffer, SQLUINTEGER BinaryBufferSize);
	// ----
	SQLRETURN	inline Fetch(){ return SQLFetch(m_hStmt); };
	void		inline Clear(){ SQLCloseCursor(m_hStmt); SQLFreeStmt(m_hStmt, SQL_UNBIND); };
	
	SQLRETURN	inline FetchNext(){ return SQLFetchScroll(m_hStmt, SQL_FETCH_NEXT, 0); };

	// ----
	virtual	void OnError(const char * szMessage, ...){};
	virtual	void OnQuery(const char * szMessage, ...){};
	virtual void OnMessage(const char * szMessage, ...){};
	// ----
	void Diagnostic()
	{
		if(SQLGetDiagRec(SQL_HANDLE_STMT, m_hStmt, m_SQLErrorCount, m_SqlState, & m_NativeError, 
			m_szMsg, sizeof(m_szMsg), & m_MsgOutLen) != SQL_NO_DATA)
		{
			m_SQLErrorCount++;
			// ----
			memcpy(m_szTemp, m_szMsg , m_MsgOutLen);
			m_szTemp[(m_MsgOutLen >= 0 && m_MsgOutLen < MAX_DB_TEXT_LEN) ? m_MsgOutLen : (MAX_DB_TEXT_LEN - 1)] = 0;	// SECURITY FIX (2026-12-02)
			// ----
			OnError("%s", m_szTemp);	// SECURITY FIX (2026-12-03): the text is data, never the printf format (a % from a player crashed the server)
		}
		else m_SQLErrorCount = 1;
		// ----
		if( strcmp((LPCTSTR)m_SqlState, "08S01") == 0 )
		{
			Reconnect();
		}
	};
	// ----
	void DiagnosticConn()
	{
		if(SQLGetDiagRec(SQL_HANDLE_DBC, m_hDbc, m_SQLErrorCount, m_SqlState, & m_NativeError, 
			m_szMsg, sizeof(m_szMsg), & m_MsgOutLen) != SQL_NO_DATA)
		{
			m_SQLErrorCount++;
			// ----
			memcpy(m_szTemp, m_szMsg , m_MsgOutLen);
			m_szTemp[(m_MsgOutLen >= 0 && m_MsgOutLen < MAX_DB_TEXT_LEN) ? m_MsgOutLen : (MAX_DB_TEXT_LEN - 1)] = 0;	// SECURITY FIX (2026-12-02)
			// ----
			OnError("%s", m_szTemp);	// SECURITY FIX (2026-12-03): the text is data, never the printf format (a % from a player crashed the server)
		}
		else m_SQLErrorCount = 1;
		// ----
		if( strcmp((LPCTSTR)m_SqlState, "08S01") == 0 )
		{
			Reconnect();
		}
	};
};
//-----------------------------------------------------------------------------------------------------------
#endif /* CDataBase_H */
//-----------------------------------------------------------------------------------------------------------