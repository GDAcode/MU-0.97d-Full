#include "TIOCP.h"
#include <new>

// SECURITY FIX (2026-12-02): every port of a process (DataServer 55960/55962, ExDB, Ranking, Event) used the
// same single ODBC connection/statement (g_DbManager) from different worker threads at the same time, so with
// two GameServers (or a GameServer plus ExDB traffic) queries and results got mixed. Packet handling is now
// serialized process-wide. Handlers only send through their own manager, so this lock is always taken
// after the manager lock and never the other way round (no deadlock).
class CProcessRecvLock
{
public:
	CProcessRecvLock()	{ InitializeCriticalSection(&m_cs); }
	~CProcessRecvLock()	{ DeleteCriticalSection(&m_cs); }
	void Lock()			{ EnterCriticalSection(&m_cs); }
	void Unlock()		{ LeaveCriticalSection(&m_cs); }
private:
	CRITICAL_SECTION m_cs;
};
static CProcessRecvLock g_ProcessRecvLock;

// SECURITY FIX (2026-12-02): no handler checks the packet size; each one casts the bytes to its struct and
// reads every field. A short packet made it read past the packet into whatever was left in the receive buffer
// (older packets, other data). Each packet is now copied into this buffer and followed by zeros, so anything a
// handler reads beyond the real packet is 0. Only used under g_ProcessRecvLock.
#define PACKET_COPY_PAD		16384
static UCHAR g_PacketCopy[65536 + PACKET_COPY_PAD];

//-------------------------------------------------------------------------------------------------------------------------------------------
// # Made by Leo123[BoR]

//-------------------------------------------------------------------------------------------------------------------------------------------

IOCP::IOCP()
{
	SetDefaultSettings();
}
//-------------------------------------------------------------------------------------------------------------------------------------------

IOCP::~IOCP()
{
	// ----
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void IOCP::SetDefaultSettings()
{
	m_GSync.Lock();
	// ----
	memset(m_Name, 0, sizeof(m_Name));
	// ----
	m_Name[0]		= 'I';
	m_Name[1]		= 'O';
	m_Name[2]		= 'C';
	m_Name[3]		= 'P';
	// ----
	m_nPort			= 44405;
	memset(m_szBindIp, 0, sizeof(m_szBindIp));
	strcpy(m_szBindIp, "0.0.0.0");
	m_hCmport		= 0;
	m_nThreadCount	= 0;
	m_AddedCount	= 0;
	m_Listen		= INVALID_SOCKET;
	m_IsOneIpPerCon	= false;
	m_MaxConPerIp	= 0;	// SECURITY FIX (2026-12-03) (audit N5): no limit unless the server sets one
	// ----
	for(int i = 0 ; i != MAX_OBJECT ; i++)
    {
		m_Server[i].m_Index             = SOCKET_ERROR;
		m_Server[i].m_Socket            = INVALID_SOCKET;
		m_Server[i].m_State             = SS_CLOSED;
		m_Server[i].PerSocketContext	= NULL;	// SECURITY FIX (2026-12-02): allocated on first use (ListenWorker)
    }
	// ----
	m_GSync.Unlock();
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool IOCP::WSAStart()
{
	bool bReturn					= true;
	// ----
	WSAData	wsData					= {0};
	// ----
	if(WSAStartup(MAKEWORD(2,2), & wsData) != 0)
	{
		bReturn						= false;
		// ----
		OnError("[%s][WSAStart] :: WSAStartup() Can't startup wsa library", m_Name);
	}
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool IOCP::CreateIOCompletionPort()
{
	bool bReturn    = true;
	// ----
	m_hCmport		= CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, NULL, 0);
	// ----
	if(m_hCmport == NULL)
	{
		bReturn     = false;
		// ----
		OnError("[%s][CreateIOCompletionPort] :: CreateIoCompletionPort() failed : %d", m_Name, GetLastError(), m_Name);
	}
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool IOCP::UpdateIOCompletionPort(SOCKET sd, int ClientIndex)
{
	bool bReturn = true;
	// ----
	if(CreateIoCompletionPort((HANDLE) sd, m_hCmport, ClientIndex, 0) == NULL)
	{
		OnError("[%s][UpdateIOCompletionPort] :: CreateIoCompletionPort: %d", m_Name, GetLastError());
		// ----
		m_Server[ClientIndex].PerSocketContext->dwIOCount = 0;
		// ----
		bReturn = false;
	}
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool IOCP::CreateIOCPListenWorker(UINT NumberOfThreads)
{
	bool bReturn = false;
	// ----
	for(int i = 0 ; i != NumberOfThreads; i++)
	{
		if(CreateThread(NULL, 0, (LPTHREAD)ListenWorker, this, 0, NULL) == NULL)
		{
			OnError("[%s][CreateIOCPListenWorker] :: CreateThread() failed with error %d;d", m_Name,  GetLastError());
			// ----
			bReturn = false;
		}
		else
		{
			OnMessage("[%s][CreateIOCPListenWorker] :: START THREAD [%d]", m_Name, i);
			// ---
			bReturn = true;
		}
	}

	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool IOCP::CreateIOCPThreads(UINT NumberOfThreads)
{
    bool bReturn    = true;
    // ----
    for(int i = 0 ; i != NumberOfThreads ; i++)
    {
        m_hThread[i] = CreateThread(NULL, 0, RecvWorker, (LPVOID)this, 0, NULL);
        // ----
        if(m_hThread[i] == NULL)
        {
			OnError("[%s][CreateIOCPThreads] :: CreateThread() failed with error %d", m_Name, GetLastError());
            // ----
            bReturn = false;

        }
        // ----
		OnMessage("[%s][CreateIOCPThreads] :: START THREAD [%d]", m_Name, i);
		// ----
		m_nThreadCount++;
	}
	// ----
    return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool IOCP::CreateIOCPSocket()
{
	bool		bReturn		= false;
	sockaddr_in	ServerAddr	= {0};
	// ----
	m_Listen = WSASocket(AF_INET, SOCK_STREAM, IPPROTO_IP, NULL, 0, WSA_FLAG_OVERLAPPED);
	// ----
	if(m_Listen != SOCKET_ERROR)
	{
		ServerAddr.sin_family				= AF_INET;
		ServerAddr.sin_addr.s_addr			= inet_addr(m_szBindIp);	// SECURITY FIX (2026-12-02): was "0.0.0.0" for every server
		ServerAddr.sin_port					= htons(m_nPort);
		// ----
		if(bind(m_Listen , (sockaddr*)&ServerAddr, 16) == SOCKET_ERROR)
		{
			OnError("[%s][CreateIOCPSocket] :: bind() Can't bind socket. port %d error %d", m_Name, m_nPort, WSAGetLastError());
		}
		else
		{
			if(listen(m_Listen, 5) == SOCKET_ERROR)
			{
				OnError("[%s][CreateIOCPSocket] :: listen() Can't listen socket. port %d error %d", m_Name, m_nPort, WSAGetLastError());
			}
			else
			{
				OnMessage("[%s][CreateIOCPSocket] :: CreateListenSocket() Socket listen created %s port %d", m_Name, m_szBindIp, m_nPort);
				// ----
				bReturn = true;
			}
		}
	}
	else
	{
		OnError("[%s][CreateIOCPSocket] :: WSASocket() failed with error %d", m_Name, WSAGetLastError());
	}
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool IOCP::Initialize(UINT NumberOfThreads)
{
	bool bReturn = true;
	// ----
	m_GSync.Lock();
	// ----
	if(WSAStart() == false)
	{
		OnError("[%s][Initialize] :: WSAStart() fail", m_Name);
		// ----
		bReturn = false;
	}
	// ----
	if(CreateIOCompletionPort() == false)
	{
		OnError("[%s][Initialize] :: CreateIOCompletionPort() fail", m_Name);
		// ----
		bReturn = false;
	}
	// ----
	if(CreateIOCPSocket() == false)
	{
		OnError("[%s][Initialize] :: CreateIOCPSocket() fail", m_Name);
		// ----
		// SECURITY FIX (2026-12-02): when the port could not be opened (e.g. already in use by another
		// instance), the accept threads were started anyway on an invalid socket and spun forever, writing
		// "WSAAccept() failed with error 10022" to the log hundreds of thousands of times per minute.
		// Stop here instead.
		m_GSync.Unlock();
		// ----
		return false;
	}
	// ----
	if(CreateIOCPListenWorker(NumberOfThreads) == false)
	{
		OnError("[%s][Initialize] :: CreateIOCPListenWorker() fail", m_Name);
		// ----
		bReturn = false;
	}
	// ----
	if(CreateIOCPThreads(NumberOfThreads) == false)
	{
		OnError("[%s][Initialize] :: CreateIOCPThreads() fail", m_Name);
		// ----
		bReturn = false;
	}
	// ----
	m_GSync.Unlock();
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool IOCP::RecvDataParse(_PER_IO_CONTEXT * lpIOContext, int uIndex)
{
	bool bReturn				= true;
	// ----
	UCHAR* recvbuf				= lpIOContext->Buffer;
	int lOfs					= 0;
	int size					= 0;
	BYTE headcode				= 0x00;
	BYTE xcode					= 0x00;
	// ----
	if(lpIOContext->nSentBytes < 3) 
	{
		bReturn = false;
	}
	// ----
	while(true && bReturn)
	{
		if((recvbuf[lOfs+0] == 0xC1) || (recvbuf[lOfs+0] == 0xC3))
		{
			size		= recvbuf[lOfs+1];
			headcode	= recvbuf[lOfs+2];
			xcode		= recvbuf[lOfs+0];
		}
		else if((recvbuf[lOfs+0] == 0xC2) || (recvbuf[lOfs+0] == 0xC4))
		{
			size		= recvbuf[lOfs+1] * 256;
			size		|=recvbuf[lOfs+2];
			headcode	= recvbuf[lOfs+3];
			xcode		= recvbuf[lOfs+0];
		}
		else
		{
			OnError("[%s][RecvDataParse] :: (ParseHeaderPacket) fail size %d headcode %x xcode %x", m_Name, size, headcode, xcode);
			// ----
			bReturn = false;
			// ----
			break;
		}
		// SECURITY FIX (2026-12-02): a packet must at least hold its own header (C1/C3: 3 bytes, C2/C4: 4 bytes).
		if(size < (((xcode == 0xC2) || (xcode == 0xC4)) ? 4 : 3))
		{
			size = 0;
		}
		if(size <= 0)
		{
			OnError("[%s][RecvDataParse] :: (RecvDataParse)  size %d", m_Name, size);
			// ----
			bReturn = false;
			// ----
			break;
		}
		// ----
		if(size <= lpIOContext->nSentBytes)
		{
			g_ProcessRecvLock.Lock();
			memcpy(g_PacketCopy, &recvbuf[lOfs], size);
			memset(&g_PacketCopy[size], 0, PACKET_COPY_PAD);
			OnRecv(uIndex, headcode, g_PacketCopy, size);
			g_ProcessRecvLock.Unlock();
			// ----
			lOfs					+= size;
			lpIOContext->nSentBytes	-= size;
			// ----
			if(lpIOContext->nSentBytes <= 0)
			{
				break;
			}
		}
		else if(lOfs > 0)
		{
			if(lpIOContext->nSentBytes < 1)
			{
				OnError("[%s][RecvDataParse] :: (RecvDataParse) recvbuflen 1 %s %d", m_Name, __FILE__, __LINE__);
				// ----
				break;
			}
			// ----
			if(lpIOContext->nSentBytes < MAX_IO_BUFFER_SIZE) 
			{
				memcpy(recvbuf, &recvbuf[lOfs], lpIOContext->nSentBytes);
				// ----
				OnError("[%s][RecvDataParse] :: (RecvDataParse) Message copy %d", m_Name, lpIOContext->nSentBytes);
			}
			// ----
			break;
		}
		else
		{
			break;
		}
	}
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool IOCP::DataSend(int aIndex, UCHAR * lpMsg, DWORD dwSize)
{
	ULONG SendBytes	= NULL;
	// ----
	// SECURITY FIX (2026-12-02): bounds check before indexing m_Server, and >= instead of >.
	if((aIndex < 0) || (aIndex >= MAX_OBJECT))
	{
		OnError("[%s][DataSend] :: (DataSend) Index(%d) %x %x %x ", m_Name, dwSize, lpMsg[0], lpMsg[1], lpMsg[2]);
		// ----
		return false;
	}
	// ----
	_OBJECT * lpObj	= & m_Server[aIndex];
	// ----
	LPPERSOCKET		= lpObj->PerSocketContext;
	// ----
	if(lpPerSocketContext == NULL)
	{
		return false;
	}
	// ----
	if(lpObj->m_State < SS_CONNECTED)
	{
		// ----
		return false;
	}
	// ----
	if(dwSize > sizeof(lpPerSocketContext->IOContext[0].Buffer))
	{
		OnError("[%s][DataSend] :: Error Max msg(%d) %s %d", m_Name, dwSize, __FILE__, __LINE__);
		// ----
		CloseClient(aIndex);
		// ----
		return false;
	}
	// ----
	_PER_IO_CONTEXT  * lpIoCtxt = &lpPerSocketContext->IOContext[1];
	// ----
	if(lpIoCtxt->nWaitIO > 0)
	{
		if((lpIoCtxt->nSecondOfs + dwSize) > MAX_IO_BUFFER_SIZE-1)
		{
			OnError("[%s][DataSend] :: (Index->%d) MAX BUFFER OVER %d %d %d", m_Name, aIndex, lpIoCtxt->nTotalBytes, lpIoCtxt->nSecondOfs, dwSize);
			// ----
			lpIoCtxt->nWaitIO = 0;
			// ----
			CloseClient(aIndex);
			// ----
			return true;
		}
		// ----
		memcpy(&lpIoCtxt->BufferSecond[lpIoCtxt->nSecondOfs], lpMsg, dwSize);
		// ----
		lpIoCtxt->nSecondOfs += dwSize;
		// ----
		return true;
	}
	// ----
	lpIoCtxt->nTotalBytes = 0;
	// ----
	if(lpIoCtxt->nSecondOfs > 0)
	{
		memcpy(lpIoCtxt->Buffer, lpIoCtxt->BufferSecond, lpIoCtxt->nSecondOfs);
		// ----
		lpIoCtxt->nTotalBytes	= lpIoCtxt->nSecondOfs;
		lpIoCtxt->nSecondOfs	= 0;
	}
	// ----
	if((lpIoCtxt->nTotalBytes + dwSize) > (MAX_IO_BUFFER_SIZE-1))
	{
		OnError("[%s][DataSend] :: (Index->%d) MAX BUFFER OVER %d %d", m_Name, aIndex, lpIoCtxt->nTotalBytes, dwSize);
		// ----
		lpIoCtxt->nWaitIO = 0;
		// ----
		CloseClient(aIndex);
		// ----
		return false;
	}
	memcpy( &lpIoCtxt->Buffer[lpIoCtxt->nTotalBytes], lpMsg, dwSize);
	// ----
	lpIoCtxt->nTotalBytes	+= dwSize;
	lpIoCtxt->wsabuf.buf	= (char*)&lpIoCtxt->Buffer;
	lpIoCtxt->wsabuf.len	= lpIoCtxt->nTotalBytes;
	lpIoCtxt->nSentBytes	= 0;
	lpIoCtxt->IOOperation	= OP_RECV;
	// ----
	if(WSASend(lpObj->m_Socket, & lpIoCtxt->wsabuf , 1, & SendBytes, 0, & lpIoCtxt->Overlapped, NULL) == SOCKET_ERROR)
	{
		if(WSAGetLastError() != WSA_IO_PENDING)	
		{
			lpIoCtxt->nWaitIO = 0;
			// ----
			if(lpIoCtxt->wsabuf.buf[0] == 0xC1)
			{
				OnError("[%s][DataSend] :: (%d)WSASend(%d) failed with error [%x][%x] %d %s ", m_Name, __LINE__, aIndex, (BYTE)lpIoCtxt->wsabuf.buf[0],
					(BYTE)lpIoCtxt->wsabuf.buf[2], WSAGetLastError(), lpObj->m_ServerIp);
			}
			else if(lpIoCtxt->wsabuf.buf[0] == 0xC2)
			{
				OnError("[%s][DataSend] :: (%d)WSASend(%d) failed with error [%x][%x] %d %s ", m_Name, __LINE__, aIndex, (BYTE)lpIoCtxt->wsabuf.buf[0],
					(BYTE)lpIoCtxt->wsabuf.buf[3], WSAGetLastError(), lpObj->m_ServerIp);;
			}
			// ----
			CloseClient(aIndex);
			// ----
			return false;
		}
	}
	// SECURITY FIX (2026-12-03) (audit N29): a pending send (WSA_IO_PENDING) also posts a completion, but only an
	// immediate success was counted, so dwIOCount went negative and could not tell whether the slot still had I/O
	// in flight. Count both cases (a failed send returned above).
	InterlockedIncrement((LONG*)&lpPerSocketContext->dwIOCount);
	// ----	
	lpIoCtxt->nWaitIO = 1;
	// ----
	return true;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool IOCP::IoSendSecond(_PER_SOCKET_CONTEXT * lpPerSocketContext)
{
	_OBJECT * lpObj				= & m_Server[lpPerSocketContext->nIndex];
	ULONG SendBytes				= NULL;
	_PER_IO_CONTEXT * lpIoCtxt	= &lpPerSocketContext->IOContext[1];
	// ----
	if(lpIoCtxt->nWaitIO > 0)
	{
		return false;
	}
	// ----
	lpIoCtxt->nTotalBytes = 0;
	// ----
	if(lpIoCtxt->nSecondOfs > 0)
	{
		// ----
		memcpy(lpIoCtxt->Buffer, lpIoCtxt->BufferSecond, lpIoCtxt->nSecondOfs);
		// ----
		lpIoCtxt->nTotalBytes	= lpIoCtxt->nSecondOfs;
		lpIoCtxt->nSecondOfs	= 0;
	}
	else
	{
		return false;
	}
	// ----
	lpIoCtxt->wsabuf.buf	= (char*)&lpIoCtxt->Buffer;
	lpIoCtxt->wsabuf.len	= lpIoCtxt->nTotalBytes;
	lpIoCtxt->nSentBytes	= 0;
	lpIoCtxt->IOOperation	= OP_RECV;
	// ----
	if(WSASend(lpObj->m_Socket, &lpIoCtxt->wsabuf, 1, &SendBytes, 0, &lpIoCtxt->Overlapped, NULL) == SOCKET_ERROR)
	{
		if(WSAGetLastError() != WSA_IO_PENDING)
		{
			// The format had 3 fields for 4 arguments: the %s received WSAGetLastError()
			// and read address 10038 (WSAENOTSOCK) - that was the ConnectServer crash when the
			// connection had already been closed (VPS dump of 30/09/2026).
			OnError("[%s][IoSendSecond] :: WSASend(%d) failed with error %d %s ", m_Name, __LINE__, WSAGetLastError(), lpObj->m_ServerIp);
			// ----
			CloseClient(lpObj->m_Index);
			// ----
			return false;
		}
	}
	// SECURITY FIX (2026-12-03) (audit N29): count pending sends too (see DataSend).
	InterlockedIncrement((LONG*)&lpPerSocketContext->dwIOCount);
	// ----
	lpIoCtxt->nWaitIO = 1;
	// ----
	return true;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool IOCP::IoMoreSend(_PER_SOCKET_CONTEXT * lpPerSocketContext)
{
	_OBJECT * lpObj				= & m_Server[lpPerSocketContext->nIndex];
	ULONG SendBytes				= NULL;
	_PER_IO_CONTEXT * lpIoCtxt	= &lpPerSocketContext->IOContext[1];
	// ----
	if (lpIoCtxt->nWaitIO > 0)
	{
		return false;
	}
	// ----
	if((lpIoCtxt->nTotalBytes - lpIoCtxt->nSentBytes) < 0)
	{
		return false;
	}
	// ----
	lpIoCtxt->wsabuf.buf	= (char*)&lpIoCtxt->Buffer[lpIoCtxt->nSentBytes];
	lpIoCtxt->wsabuf.len	= lpIoCtxt->nTotalBytes - lpIoCtxt->nSentBytes;
	lpIoCtxt->IOOperation	= OP_RECV;
	// ----
	if (WSASend(lpObj->m_Socket, &lpIoCtxt->wsabuf, 1, &SendBytes, 0, &lpIoCtxt->Overlapped, NULL) == SOCKET_ERROR)
	{
		if (WSAGetLastError() != WSA_IO_PENDING)
		{
			OnError("[%s][IoMoreSend] :: WSASend(%d) failed with error %d %s ", m_Name, __LINE__, WSAGetLastError(), lpObj->m_ServerIp);
			// ----
			CloseClient(lpObj->m_Index);
			// ----
			return false;
		}
	}
	// SECURITY FIX (2026-12-03) (audit N29): count pending sends too (see DataSend).
	InterlockedIncrement((LONG*)&lpPerSocketContext->dwIOCount);
	// ----
	lpIoCtxt->nWaitIO = 1;
	// ----
	return true;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void IOCP::CloseClient(_PER_SOCKET_CONTEXT * lpPerSocketContext, int result)
{
	int index = lpPerSocketContext->nIndex ;
	// ----
	if (index >= 0 && index < MAX_OBJECT)
	{
		// Slot already freed: this is the second completion with error for the same connection (the WSARecv and
		// a pending WSASend). Without this guard ServerDel ran again and
		// m_AddedCount (UINT) went below zero - the ListenWorker stayed forever
		// at "m_AddedCount >= MAX_OBJECT" and accepted no one else.
		if (m_Server[index].m_State == SS_CLOSED)
		{
			return;
		}
		// ----
		if (m_Server[index].m_Socket != INVALID_SOCKET)
		{
			if (closesocket(m_Server[index].m_Socket) == -1)
			{
				if (WSAGetLastError() != WSAENOTSOCK)
				{
					return;
				}
			}
			m_Server[index].m_Socket = INVALID_SOCKET;
		}
		ServerDel(index);
	}
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void IOCP::CloseClient(int index)
{
	if (index < 0 || index >= MAX_OBJECT)
	{
		OnError("[%s][CloseClient] :: CloseClient index error", m_Name);
		// ----
		return;
	}
	// ----
	if (m_Server[index].m_State == SS_CLOSED)
	{
		OnError("[%s][CloseClient] :: CloseClient connect error", m_Name);
		// ----
		return;
	}
	// ----
	if (m_Server[index].m_Socket != INVALID_SOCKET)
	{
		closesocket(m_Server[index].m_Socket);
		// ----
		m_Server[index].m_Socket = INVALID_SOCKET;
	}
	else
	{
		OnError("[%s][CloseClient] :: CloseClient INVALID_SOCKET", m_Name);
	}
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void IOCP::ResponErrorCloseClient(int index)
{
	if((index < 0) || (index >= MAX_OBJECT))
	{
		OnError("[%s][ResponErrorCloseClient] :: CloseClient index error", m_Name);
		// ----
		return;
	}
	// ----
	if (m_Server[index].m_State == SS_CLOSED)
	{
		OnError("[%s][ResponErrorCloseClient] :: CloseClient connect error", m_Name);
		// ----
		return;
	}
	// ----
	closesocket(m_Server[index].m_Socket);
	// ----
	m_Server[index].m_Socket = INVALID_SOCKET;
	// ----
	if (m_Server[index].m_Socket == INVALID_SOCKET)
	{
		OnError("[%s][ResponErrorCloseClient] :: CloseClient INVALID_SOCKET", m_Name);
	}
	// ----
	ServerDel(index);
}
//-------------------------------------------------------------------------------------------------------------------------------------------

int IOCP::ServerAddSearch()
{
	int iReturn             = -1;
	// ----
	if(m_Server == NULL)
	{
			return iReturn;
	}
	// ----
	for(int i = 0 ; i < MAX_OBJECT; i++)
	{
		if(m_Server[i].m_Index == -1 )
		{
			// SECURITY FIX (2026-12-03) (audit N29): a slot is freed on the first error completion while the other
			// operation (send or receive) of the old socket may still be pending. Reusing it at that moment reset the
			// buffers under that operation, and its late completion (dwIoSize 0) then closed the NEW connection.
			// Skip slots that still have I/O in flight; they become free when the last completion arrives.
			if(m_Server[i].PerSocketContext != NULL && m_Server[i].PerSocketContext->dwIOCount > 0)
			{
				continue;
			}
			// ----
			iReturn = i;
			// ----
			break;
		}
	}
	// ----
	OnSearch(iReturn);
	// ----
	return iReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

int IOCP::ServerAdd(int ServerIndex, SOCKET Socket, char * Ip)
{
	OnMessage("[%s][ServerAdd] :: Index %d, Socket : %d, IP : %s" , m_Name, ServerIndex, Socket, Ip);
	// ----
	memcpy(m_Server[ServerIndex].m_ServerIp, Ip, 16);
	// ----
	m_Server[ServerIndex].m_Index           = ServerIndex;
	m_Server[ServerIndex].m_State           = SS_CONNECTED;
	m_Server[ServerIndex].m_Socket          = Socket;
	// ----
	OnConnect(ServerIndex);
	// ----
	m_AddedCount++;
	// ----
	return ServerIndex;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void IOCP::ServerDel(int aIndex)
{
	OnMessage("[%s][ServerDel] :: Index %d" , m_Name, aIndex);
	// ----
	m_Server[aIndex].m_Index   = -1;
	m_Server[aIndex].m_Socket  = INVALID_SOCKET;
	m_Server[aIndex].m_State   = SS_CLOSED;
	// ----
	memset(m_Server[aIndex].m_ServerIp, 0, sizeof(m_Server[aIndex].m_ServerIp));
	// ----
	m_AddedCount--;
	// ----
	OnDisconnect(aIndex);
}
//-------------------------------------------------------------------------------------------------------------------------------------------

int IOCP::ServerSerachByIP(char * Ip)
{
	int iReturn = SOCKET_ERROR;
	// ----
	OnMessage("[%s][GetIndexBySocket] :: IP %s" , m_Name, Ip);
	// ----
	for(int i = 0 ; i != MAX_OBJECT ; i++)
	{
		_OBJECT * lpObj = & m_Server[i];
		// ----
		if(lpObj->m_State == SS_CLOSED)	// SECURITY FIX (2026-12-02): was "=" (assignment)
		{
			continue;
		}
		else if(strcmpi(Ip, lpObj->m_ServerIp) == 0)
		{
			iReturn = i;
			// ----
			break;
		}
	}
	// ----
	return iReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

// SECURITY FIX (2026-12-03) (audit N5): number of open connections from one IP (no log: called on every accept).
int IOCP::ServerCountByIP(char * Ip)
{
	int iCount = 0;
	// ----
	for(int i = 0 ; i != MAX_OBJECT ; i++)
	{
		if(m_Server[i].m_State == SS_CLOSED)
		{
			continue;
		}
		// ----
		if(strcmp(Ip, m_Server[i].m_ServerIp) == 0)
		{
			iCount++;
		}
	}
	// ----
	return iCount;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

DWORD IOCP::ListenWorker(LPVOID Param)
{
	IOCP *	lpThis		= (IOCP *)Param;
	// ----
	int	ClientIndex		= SOCKET_ERROR;
	SOCKET AcceptSocket	= INVALID_SOCKET;
	// ----
	sockaddr_in cAddr	= {0};
	in_addr	cInAddr		= {0};
	int	cAddrlen		= 16;
	// ----
	int	RecvBytes		= 0;
	ULONG Flags			= 0;		
	// ----
	__try
	{
		while(true)
		{
			if(lpThis->m_AddedCount >= MAX_OBJECT)
			{
				Sleep(1);
				// ----
				continue;
			}
			// ----
			AcceptSocket = WSAAccept(lpThis->m_Listen, (sockaddr*)&cAddr, &cAddrlen, NULL, 0);
			// ----
			if(AcceptSocket == SOCKET_ERROR)
			{
				int iAcceptError = WSAGetLastError();
				// ----
				lpThis->OnError("[%s] :: WSAAccept() failed with error %d", lpThis->m_Name, iAcceptError);
				// ----
				// SECURITY FIX (2026-12-02): an invalid or closed listen socket made this loop spin and flood the
				// log. Leave the thread in that case, and never retry faster than every 10 ms otherwise.
				if(iAcceptError == WSAEINVAL || iAcceptError == WSAENOTSOCK)
				{
					break;
				}
				Sleep(10);
				// ----
				continue;
			}
			// ----
			memcpy(&cInAddr, &cAddr.sin_addr  , sizeof(cInAddr));
			// ----
			// SECURITY FIX (2026-12-03) (audit N29): the slot table was changed here without the lock the receive
			// threads hold (m_GSync), so a completion could see a half-initialized slot, and OnConnected sent data
			// at the same time as the receive path. Everything from the slot search to OnConnected is now locked;
			// every "continue" below unlocks first.
			char szAcceptIp[16] = {0};
			strncpy(szAcceptIp, inet_ntoa(cInAddr), sizeof(szAcceptIp) - 1);
			// ----
			lpThis->m_GSync.Lock();
			// ----
			if(lpThis->m_IsOneIpPerCon == true)
			{
				if(lpThis->ServerSerachByIP(szAcceptIp) != SOCKET_ERROR)
				{
					lpThis->OnError("[%s][IOCP][ListenWorker] :: (ONE_IP_PER_CONNECTION) not allow connection from already connected ip", lpThis->m_Name);
					// ----
					lpThis->m_GSync.Unlock();
					// SECURITY FIX (2026-12-03) (audit N5): the refused socket was never closed (handle leak).
					closesocket(AcceptSocket);
					// ----
					Sleep(500);
					// ----
					continue;
				}
			}
			// ----
			// SECURITY FIX (2026-12-03) (audit N5): one IP could take every slot (MAX_OBJECT) and lock all players out.
			// Only servers that set a cap (the ConnectServer) are affected. The refused socket is closed at once,
			// without sleeping (a Sleep here would let one IP stall the accept loop for everyone).
			if(lpThis->m_MaxConPerIp > 0 && lpThis->ServerCountByIP(szAcceptIp) >= (int)lpThis->m_MaxConPerIp)
			{
				static DWORD s_dwLastPerIpLog = 0;
				// ----
				if((GetTickCount() - s_dwLastPerIpLog) >= 1000)
				{
					s_dwLastPerIpLog = GetTickCount();
					// ----
					lpThis->OnError("[%s][IOCP][ListenWorker] :: (MAX_CONNECTION_PER_IP %d) connection refused from %s", lpThis->m_Name,
						lpThis->m_MaxConPerIp, szAcceptIp);
				}
				// ----
				lpThis->m_GSync.Unlock();
				// ----
				closesocket(AcceptSocket);
				// ----
				continue;
			}
			// ----
			ClientIndex = lpThis->ServerAddSearch();
			// ----
			if(ClientIndex == SOCKET_ERROR)
			{
				lpThis->OnError("[%s] :: ClientIndex : SOCKET_ERROR(-1) ; MAX ACTIVE", lpThis->m_Name);
				// ----
				lpThis->m_GSync.Unlock();
				// ----
				closesocket(AcceptSocket);
				// ----
				continue;
			}
			// ----
			// SECURITY FIX (2026-12-02): the per-socket buffers are allocated the first time a slot is used and
			// kept for later connections on the same slot (completions may still reference them).
			if(lpThis->m_Server[ClientIndex].PerSocketContext == NULL)
			{
				lpThis->m_Server[ClientIndex].PerSocketContext = new (std::nothrow) _PER_SOCKET_CONTEXT;
				// ----
				if(lpThis->m_Server[ClientIndex].PerSocketContext == NULL)
				{
					lpThis->OnError("[%s] :: out of memory for slot %d", lpThis->m_Name, ClientIndex);
					// ----
					lpThis->m_GSync.Unlock();	// SECURITY FIX (2026-12-03) (audit N29)
					closesocket(AcceptSocket);
					// ----
					continue;
				}
				// ----
				lpThis->m_Server[ClientIndex].PerSocketContext->dwIOCount = 0;
			}
			// ----
			if(lpThis->UpdateIOCompletionPort(AcceptSocket, ClientIndex) == false)
			{
				lpThis->OnError("[%s] :: CreateIoCompletionPort failed with error %d. Socket %d Index %d", lpThis->m_Name,
					GetLastError(), AcceptSocket, ClientIndex);
				// ----
				lpThis->m_GSync.Unlock();	// SECURITY FIX (2026-12-03) (audit N29)
				closesocket(AcceptSocket);
				// ----
				continue;
			}
			// ----
			if(lpThis->ServerAdd(ClientIndex, AcceptSocket , inet_ntoa(cInAddr)) == SOCKET_ERROR)
			{
				lpThis->OnError("[%s] :: CreateIoCompletionPort failed with error %d. Socket %d Index %d", lpThis->m_Name,
					GetLastError(), AcceptSocket, ClientIndex);
				// ----
				lpThis->m_GSync.Unlock();	// SECURITY FIX (2026-12-03) (audit N29)
				closesocket(AcceptSocket);
				// ----
				continue;
			}
			// ----
			_PER_IO_CONTEXT * IOContext0 = & lpThis->m_Server[ClientIndex].PerSocketContext->IOContext[0];
			_PER_IO_CONTEXT * IOContext1 = & lpThis->m_Server[ClientIndex].PerSocketContext->IOContext[1];
			// ----
			memset(& IOContext0->Overlapped, 0, sizeof(WSAOVERLAPPED));
			memset(& IOContext1->Overlapped, 0, sizeof(WSAOVERLAPPED));
			// ----
			IOContext0->wsabuf.buf		= (char*)&IOContext0->Buffer;
			IOContext0->wsabuf.len		= MAX_IO_BUFFER_SIZE;
			IOContext0->nTotalBytes		= 0;
			IOContext0->nSentBytes		= 0;
			IOContext0->nWaitIO			= 0;
			IOContext0->nSecondOfs		= 0;
			IOContext0->IOOperation		= 0;
			// ----
			IOContext1->wsabuf.buf		= (char*)IOContext0->Buffer;
			IOContext1->wsabuf.len		= MAX_IO_BUFFER_SIZE;
			IOContext1->nTotalBytes		= 0;
			IOContext1->nSentBytes		= 0;
			IOContext1->nWaitIO			= 0;
			IOContext1->nSecondOfs		= 0;
			IOContext1->IOOperation		= 1;
			// ----
			lpThis->m_Server[ClientIndex].PerSocketContext->m_socket	= AcceptSocket;
			lpThis->m_Server[ClientIndex].PerSocketContext->nIndex		= ClientIndex;
			// ----
			if(WSARecv(AcceptSocket, & IOContext0->wsabuf , 1, (ULONG*)& RecvBytes,& Flags,
				& IOContext0->Overlapped, NULL) == SOCKET_ERROR)
			{
				if(WSAGetLastError() != WSA_IO_PENDING)
				{
					lpThis->OnError("[%s] :: WSARecv() failed with error %d", lpThis->m_Name, WSAGetLastError());
					// ----
					lpThis->m_Server[ClientIndex].PerSocketContext->IOContext[0].nWaitIO = 4;
					// ----
					lpThis->CloseClient(lpThis->m_Server[ClientIndex].PerSocketContext, 0);
					// ----
					lpThis->m_GSync.Unlock();	// SECURITY FIX (2026-12-03) (audit N29)
					// ----
					continue;
				}
			}
			// ----
			lpThis->m_Server[ClientIndex].PerSocketContext->IOContext[0].nWaitIO  = 1;
			InterlockedIncrement((LONG*)&lpThis->m_Server[ClientIndex].PerSocketContext->dwIOCount);	// SECURITY FIX (2026-12-03) (audit N29)
			// ----
			lpThis->OnConnected(ClientIndex);
			// ----
			lpThis->m_GSync.Unlock();	// SECURITY FIX (2026-12-03) (audit N29)
		}
	}
	__finally
	{
		lpThis->OnError("__finally");
		/*
		if(m_CompletionPort[ServerCount] != NULL)
		{
			for ( DWORD i = 0 ; i < m_dwThreadCount[ServerCount] ; i++ )
			{
				PostQueuedCompletionStatus( m_CompletionPort[ServerCount] , 0, 0, 0);
			}
		}
		// ----
		if( m_CompletionPort[ServerCount] != NULL)
		{
			CloseHandle(m_CompletionPort[ServerCount]);
			m_CompletionPort[ServerCount] = NULL;
		}
		// ----
		if( m_Listen[ServerCount] != INVALID_SOCKET)
		{
			closesocket(m_Listen[ServerCount]);
			m_Listen[ServerCount] = INVALID_SOCKET;
		}
		*/
	}
	// ----
	return 1;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

DWORD IOCP::RecvWorker(LPVOID Param)
{
	IOCP *	lpThis							= (IOCP *)Param;
	bool bSuccess							= false;
	DWORD ClientIndex						= SOCKET_ERROR;
	DWORD dwIoSize							= 0;
	DWORD dwWSARet							= 0;
	// ----
	LPOVERLAPPED lpOverlapped				= {0};
	_PER_SOCKET_CONTEXT *lpPerSocketContext = {0};
	_PER_IO_CONTEXT * lpIOContext			= {0};
	// ----
	ULONG RecvBytes							= 0;
	ULONG Flags								= 0;
	// ----
	while(true)
	{
		bSuccess = GetQueuedCompletionStatus( lpThis->m_hCmport, & dwIoSize, & ClientIndex, & lpOverlapped, -1); // WAIT_FOREVER
		// ----
		lpThis->m_GSync.Lock();
		// ----
		if(bSuccess == 0)
		{
			if(lpOverlapped != 0)
			{
				DWORD aError = GetLastError();
				// ----
				if((aError		!= ERROR_SEM_TIMEOUT) 
					&& (aError	!= ERROR_NETNAME_DELETED) 
					&& (aError	!= ERROR_CONNECTION_ABORTED)
					&& (aError	!= ERROR_OPERATION_ABORTED))
				{
					lpThis->OnError("[%s] :: Error Thread : GetQueueCompletionStatus( %d )", lpThis->m_Name, GetLastError());
					lpThis->m_GSync.Unlock();
					// ----
					return 0;
				}
			}
		}
		// ----
		lpPerSocketContext = lpThis->m_Server[ClientIndex].PerSocketContext;
		// ----
		InterlockedDecrement((LONG*)&lpPerSocketContext->dwIOCount);	// SECURITY FIX (2026-12-03) (audit N29)
		// ----
		if(dwIoSize == 0)
		{
			lpThis->OnError("[%s] :: Connection Closed, dwIoSize == 0 (Index:%d)", lpThis->m_Name, lpPerSocketContext->nIndex);
			lpThis->CloseClient(lpPerSocketContext, 0);
			lpThis->m_GSync.Unlock();
			// ----
			continue;
		}
		lpIOContext = (_PER_IO_CONTEXT *)lpOverlapped;
		// ----
		if(lpIOContext == 0 )
		{
			lpThis->m_GSync.Unlock();
			// ----
			continue;
		}
		// ----
		if(lpIOContext->IOOperation == OP_RECV)
		{
			lpIOContext->nSentBytes += dwIoSize;
			// ----
			if(lpIOContext->nSentBytes >= lpIOContext->nTotalBytes)
			{
				lpIOContext->nWaitIO = 0;
				// ----
				if( lpIOContext->nSecondOfs > 0)
				{
					lpThis->IoSendSecond(lpPerSocketContext);
				}
			}
			else
			{
				lpThis->IoMoreSend(lpPerSocketContext);
			}
		}
		else if(lpIOContext->IOOperation == OP_SEND)
		{
			RecvBytes = 0;
			lpIOContext->nSentBytes += dwIoSize;
			// ----
			if(lpThis->RecvDataParse(lpIOContext, lpPerSocketContext->nIndex ) == false)
			{
				lpThis->OnError("[%s] :: Socket Header error %d, %d", lpThis->m_Name, WSAGetLastError(), lpPerSocketContext->nIndex);
				// SECURITY FIX (2026-12-02): a malformed packet left the connection with no pending receive and
				// never closed it, so the slot stayed taken forever (20 bad packets locked the server). Close it:
				// nothing is pending on this socket any more, so the slot is freed here.
				lpThis->CloseClient(lpPerSocketContext, 0);
				lpThis->m_GSync.Unlock();
				// ----
				continue;
			};
			// ----
			lpIOContext->nWaitIO = 0;
			Flags = 0;
			// ----
			memset(&lpIOContext->Overlapped, 0, sizeof (WSAOVERLAPPED));
			// ----
			lpIOContext->wsabuf.len = MAX_IO_BUFFER_SIZE - lpIOContext->nSentBytes;
			lpIOContext->wsabuf.buf = (char*)&lpIOContext->Buffer[lpIOContext->nSentBytes];
			lpIOContext->IOOperation = OP_SEND;
			// ----
			dwWSARet = WSARecv(lpPerSocketContext->m_socket, &lpIOContext->wsabuf, 1, &RecvBytes, &Flags,
						&lpIOContext->Overlapped, NULL);
			// ----
			if(dwWSARet == SOCKET_ERROR)
			{
				if( WSAGetLastError() != WSA_IO_PENDING)
				{
					lpThis->OnError("[%s] :: WSARecv() failed with error %d", lpThis->m_Name, WSAGetLastError());
					// ----
					lpThis->CloseClient(lpPerSocketContext, 0);
					lpThis->m_GSync.Unlock();
					// ----
					continue;
				}
			}
			// ----
			InterlockedIncrement((LONG*)&lpPerSocketContext->dwIOCount);	// SECURITY FIX (2026-12-03) (audit N29)
			lpIOContext->nWaitIO = 1;
		}
		// ----
		lpThis->m_GSync.Unlock();
	}
	return 1;
}
//-------------------------------------------------------------------------------------------------------------------------------------------