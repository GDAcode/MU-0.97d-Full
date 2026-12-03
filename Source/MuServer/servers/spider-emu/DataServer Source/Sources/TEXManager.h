// ExDB inside the DataServer (#138). Copy of "ExDB Source/Sources/TServerManager.h" with the colliding names
// renamed (CServerManager -> CEXManager, g_ServerManager -> g_EXManager, g_DbManager ->
// g_EXDbManager, tagSERVER_DATA/tagUSER_DATA, m_ServObj/m_UserObj, MAX_USER, SLOT_FREE).
//-------------------------------------------------------------------------------------------------------------------------------------------
#ifndef TEXMANAGER_H
#define TEXMANAGER_H
//-------------------------------------------------------------------------------------------------------------------------------------------

#include "../../libs/IOCP/TIOCP.h"
//-------------------------------------------------------------------------------------------------------------------------------------------

#define EX_MAX_USER		(MAX_OBJECT * 1000)
#define EX_SLOT_FREE		-1
//-------------------------------------------------------------------------------------------------------------------------------------------

#include "ExGProtocol.h"
//-------------------------------------------------------------------------------------------------------------------------------------------

struct tagEX_SERVER_DATA
{
	void	Clear();
	char	m_szServerName[50];
	int		m_Index;
	int		m_ServerCode;
	int		m_Port;
	int		m_ConnectedCount;
	int		m_MaxUser;
	eServer_STATE	m_State;
};
//-------------------------------------------------------------------------------------------------------------------------------------------

struct tagEX_USER_DATA
{
	void	Clear();
	char	m_szAccountID[10];
	int		m_ServerIndex;
	int		m_ServerCode;
	bool	m_bRequestMapSvrMove;
	int		m_nMoveMapTime;
	int		iUserNumber;
	short	nNumber;
	DWORD	BillCheckTimer;
	DWORD	BillCheckSendTimer;
	int		iJoinAuthCode1;
	int		iJoinAuthCode2;
	int		iJoinAuthCode3;
	int		iJoinAuthCode4;
	WORD	wPrevMapSvrCode;
	WORD	wMapNumber;
	BYTE	btX;
	BYTE	btY;
};
//-------------------------------------------------------------------------------------------------------------------------------------------

class CEXManager : public IOCP
{
public:
	CEXManager(void);
	~CEXManager(void);
	// ----
	void	Init();
	// SECURITY FIX (2026-12-03) (audit N30): was ServerDel, which freed the slot but left the socket open
	// (same fix as the ConnectServer on 2026-12-02). The slot is freed when the close completes.
	void	Disconnect		(int aIndex){CloseClient(aIndex);};
	// ----
	void	OnError			(const char * szMessage, ...);
	void	OnMessage		(const char * szMessage, ...);
	void	OnRecv			(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);
	void	OnSearch		(int aIndex);
	void	OnConnect		(int aIndex);
	void	OnDisconnect	(int aIndex);
	// ----
	bool	IsCodeExist		(int ServerCode);
	bool	AddServer		(int ServerIndex,int ServerCode, char * szServerName, int Port);
	void	DelServer		(int ServerCode);
	int		GetPortByCode	(int ServerCode);
	// ----
	bool	AddUser			(int ServerIndex, char * szAccountID, char * szIP, short nNumber);
	// void	DelUser			(const char * szAccountID);
	// bool	CheckUser		(const char * szAccountID); 
	bool	UserExist		(const char * szAccountID);
	int		GetUserIndexByID(const char * szAccountID);
	// void	DelUserByIndex	(int nIndex);
	// ----
	// void	StuckAccountScan();
	// ----
	int		m_ServerConnectedCount;
	int		m_ServerLoggedCount;
	int		m_UserConnectedCount;
};
//-------------------------------------------------------------------------------------------------------------------------------------------

extern CEXManager	g_EXManager;
extern tagEX_SERVER_DATA	m_ExServObj[MAX_OBJECT];
extern tagEX_USER_DATA		m_ExUserObj[EX_MAX_USER];
//-------------------------------------------------------------------------------------------------------------------------------------------
#endif /* TEXMANAGER_H */
//-------------------------------------------------------------------------------------------------------------------------------------------
