#ifndef UDPSERVERMANAGER_H
#define UDPSERVERMANAGER_H

struct PMSG_SERVERINFO
{
	PBMSG_HEAD h;	// C1:01
	short ServerCode;	// 4
	BYTE Percent;	// 6
	short UserCount;	// 8
	short AccountCount;	// A
	short PCbangCount;	// C
	short MaxUserCount;	// E
};

struct SERVER_INFO
{
	short ServerCode;
	BYTE Percent;
	short UserCount;
};

void GameServerProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen);
void GameServerInfoRecv(PMSG_SERVERINFO* lpMsg);

class UDPServerManager
{

private:
	int _port = 55557;

public:
	SERVER_INFO _serverInfo[10];

	UDPServerManager(void);
	UDPServerManager(int port);
	~UDPServerManager(void);

	int getPort();
	void setPort(int port);
	void initialize();
	int initIndexForServerCode(short serverCode);
	int getIndexByServerCode(short serverCode);
	BYTE UDPServerManager::getPercentByServerCode(short serverCode);
	void UDPServerManager::setInfoByServerCode(short serverCode, BYTE percent, short userCount);

	bool startServer();

};

extern UDPServerManager	g_UDPServerManager;

#endif /* UDPSERVERMANAGER_H */
