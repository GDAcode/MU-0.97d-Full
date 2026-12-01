#ifndef SERVERMANAGER_H
#define SERVERMANAGER_H

#include "../../libs/IOCP/TIOCP.h"
#include "GProtocol.h"

#define SLOT_FREE		-1

struct tagSERVER_DATA
{
	void	Clear();
	char	m_szServerName[50];
	int		m_Index;
	int		m_ServerCode;
	int		m_Port;
	int		m_ConnectedCount;
	eServer_STATE	m_State;
};

class CServerManager : public IOCP
{
public:
	CServerManager(void);
	~CServerManager(void);
	void	Init();
	void	Disconnect(int aIndex){ ServerDel(aIndex); };
	void	OnError(const char * szMessage, ...);
	void	OnMessage(const char * szMessage, ...);
	void	OnRecv(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);
	void	OnSearch(int aIndex);
	void	OnConnect(int aIndex);
	void	OnDisconnect(int aIndex);
	bool	IsCodeExist(int ServerCode);
	bool	AddServer(int ServerIndex, int ServerCode, char * szServerName, int Port);
	void	DelServer(int ServerCode);
	int		GetPortByCode(int ServerCode);

	int		m_ServerConnectedCount;
	int		m_ServerLoggedCount;
};

extern CServerManager	g_ServerManager;
extern tagSERVER_DATA	m_ServObj[MAX_OBJECT];

#endif /* SERVERMANAGER_H */
