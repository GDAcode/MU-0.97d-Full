#include "GInclude.h"
#include "UDPServerManager.h"
#include "Main.h"
#include "TServerManager.h"
#include "TServersConfig.h"
#include "WzUdp.h"

UDPServerManager g_UDPServerManager;
WzUdp gUdpSocGR;

void GameServerProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen)
{
	switch (protoNum)
	{
	case 0x01:
		GameServerInfoRecv((PMSG_SERVERINFO*)aRecv);
		break;
	}
}

void GameServerInfoRecv(PMSG_SERVERINFO* lpMsg)
{
	g_UDPServerManager.setInfoByServerCode(lpMsg->ServerCode, lpMsg->Percent, lpMsg->UserCount);
}

int UDPServerManager::getPort()
{
	return this->_port;
}

void UDPServerManager::setPort(int port)
{
	this->_port = port;
	//	this->init();
}

void UDPServerManager::initialize()
{
	//		g_Log.LogAdd(g_Colors.Blue(), "[UDPServerManager][init] :: trying to initialize");
	//		for (int i = 0; i < sizeof(this->_serverInfo); i++)
	for (int i = 0; i < 10; i++)
	{
		this->_serverInfo[i].ServerCode = -1;
		this->_serverInfo[i].Percent = -1;
		this->_serverInfo[i].UserCount = 0;
	}
}

int UDPServerManager::initIndexForServerCode(short serverCode)
{
	int index = -1;

	for (int i = 0; i < (int)(sizeof(this->_serverInfo) / sizeof(this->_serverInfo[0])); i++)
	{
		if (this->_serverInfo[i].ServerCode == -1)
		{
			index = i;
			break;
		}
	}

	if (index != -1)
	{
		this->_serverInfo[index].ServerCode = serverCode;
	}
	else
	{
		g_Log.LogAdd(g_Colors.Red(), "[UDPServerManager][initIndexForServerCode] :: ServerCode(%d) the index could not be initialized", serverCode);
	}

	return index;
}

int UDPServerManager::getIndexByServerCode(short serverCode)
{
	for (int i = 0; i < (int)(sizeof(this->_serverInfo) / sizeof(this->_serverInfo[0])); i++)
	{
		if (this->_serverInfo[i].ServerCode == serverCode)
		{
			return i;
		}
	}
	return -1;
}

BYTE UDPServerManager::getPercentByServerCode(short serverCode)
{
	int i = g_UDPServerManager.getIndexByServerCode(serverCode);

	if (i != -1)
	{
		return this->_serverInfo[i].Percent;
	}
	else
	{
		g_Log.LogAdd(g_Colors.Red(), "[UDPServerManager][getPercentByServerCode] :: ServerCode(%d) index not found", serverCode);
		return -1;
	}
}

void UDPServerManager::setInfoByServerCode(short serverCode, BYTE percent, short userCount)
{
	int i = g_UDPServerManager.getIndexByServerCode(serverCode);

	if (i != -1)
	{
		this->_serverInfo[i].Percent = percent;
		this->_serverInfo[i].UserCount = userCount;
	}
	else
	{
		g_Log.LogAdd(g_Colors.Red(), "[UDPServerManager][setInfoByServerCode] :: ServerCode(%d) index not found", serverCode);
	}
}

UDPServerManager::UDPServerManager(int port)
{
	this->setPort(port);
}

UDPServerManager::UDPServerManager(void)
{
	//...
}

UDPServerManager::~UDPServerManager(void)
{
	//...
}

bool UDPServerManager::startServer()
{
	g_Log.LogAdd(g_Colors.Black(), "[UDPServerManager][startServer] :: Trying to Initialize UDP System");

	if (gUdpSocGR.CreateSocket() == FALSE){
		g_Log.LogAdd(g_Colors.Red(), "[UDPServerManager][startServer] :: UDP Socket create error");
		return false;
	}

	gUdpSocGR.RecvSet(this->getPort());
	gUdpSocGR.Run();

	gUdpSocGR.SetProtocolCore(GameServerProtocolCore);
	g_Log.LogAdd(g_Colors.Black(), "[UDPServerManager][startServer] :: Initialized UDP System at port %d", this->getPort());
	return true;
}
