// DBSockMng.h: interface for the DBSockMng class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_DBSOCKMNG_H__761A317E_DBD5_4A5B_8203_69588E3991A1__INCLUDED_)
#define AFX_DBSOCKMNG_H__761A317E_DBD5_4A5B_8203_69588E3991A1__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

class DBSockMng  
{
public:
	DBSockMng();
	virtual ~DBSockMng();

	wsJoinServerCli wsCDBS[2];

	int  m_ActiveServer;		// 현재 활성화된 서버는?

	void Connect();
	void ActiveChange();
	int  Send(char *buf, int len);
	int  Send(int server, char *buf, int len);
	int  MsgProc(int line, WPARAM wParam, LPARAM lParam);
};

extern DBSockMng	cDBSMng;

#endif // !defined(AFX_DBSOCKMNG_H__761A317E_DBD5_4A5B_8203_69588E3991A1__INCLUDED_)
