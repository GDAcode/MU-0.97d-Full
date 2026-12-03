#include "stdafx.h"
#include <stdio.h>
#include "..\\Include\\Prodef.h"
#include <winsock2.h>

#include "IpCache.h"
#include "User.h"
#include "Protocol.h"
#include "Gameserver.h"

#include "WzQueue.h"
#include "giocp.h"
#include "SimpleModulus.h"
#include "Spe.h"
#include "NSerialCheck.h"


enum {
	RECV_IO,
	SEND_IO
} SOCKET_FLAG;


CRITICAL_SECTION criti;

DWORD           g_dwThreadCount = 0;        //worker thread count 
HANDLE          g_ThreadHandles[MAX_WORKER_THREAD]; 
SOCKET			g_Listen = INVALID_SOCKET;
int				g_ServerPort;
HANDLE			g_CompletionPort=NULL;
HANDLE			g_IocpThreadHandle;
LPBYTE			ExSendBuf;

extern NSerialCheck	gNSerialCheck[];

int		IoSend(int aIndex, LPBYTE lpMsg, DWORD dwSize);
BOOL	RecvDataParse(LPPER_IO_CONTEXT	lpIOContext, int uIndex);
void	CloseClient ( LPPER_SOCKET_CONTEXT lpPerSocketContext, BOOL bGraceful ) ;
int		IoSendSecond(LPPER_SOCKET_CONTEXT lpPerSocketContext);
int		IoMoreSend(LPPER_SOCKET_CONTEXT lpPerSocketContext);

DWORD	WINAPI IocpServerWorker(LPVOID p);
DWORD   WINAPI ServerWorkerThread(LPVOID CompletionPortID);

void GiocpInit()
{
	ExSendBuf = new BYTE [1024];
}

void GiocpDelete()
{
	delete ExSendBuf;
}

int CreateGIocp(int server_port)
{
	DWORD	ThreadID;
	
	g_ServerPort = server_port;
	if ((g_IocpThreadHandle = CreateThread(NULL, 0, IocpServerWorker, (LPVOID)NULL,
			0, &ThreadID)) == NULL)
	{
		LogAdd("CreateThread() failed with error %d", GetLastError());
		return FALSE;
	}
	return TRUE;
}

void DestroyGIocp()
{
	for(DWORD dwCPU = 0; dwCPU < g_dwThreadCount; dwCPU++)
	{
		TerminateThread(g_ThreadHandles[dwCPU], 0);
	}
	TerminateThread(g_IocpThreadHandle, 0);

	if( g_CompletionPort )
	{
		CloseHandle(g_CompletionPort);
		g_CompletionPort = NULL;
	}
}

BOOL CreateListenSocket(void) 
{	
	SOCKADDR_IN InternetAddr;
	int			nRet;

	g_Listen = WSASocket(AF_INET, SOCK_STREAM, 0, NULL, 0, WSA_FLAG_OVERLAPPED);
	if (g_Listen == INVALID_SOCKET)
	{
		LogAdd("WSASocket() failed with error %d", WSAGetLastError());
		return FALSE;
	} 
	
	InternetAddr.sin_family			= AF_INET;
	InternetAddr.sin_addr.s_addr	= htonl(INADDR_ANY);
	InternetAddr.sin_port			= htons(g_ServerPort);
	
	nRet = bind(g_Listen, (PSOCKADDR) &InternetAddr, sizeof(InternetAddr));
	if( nRet == SOCKET_ERROR )
	{
		MsgBox(lMsg.Get(567));
		SendMessage(ghWnd, WM_CLOSE, 0,0);
		return FALSE;
	}

	nRet = listen(g_Listen, 5);

	if (nRet == SOCKET_ERROR)
	{
		LogAdd("listen() failed with error %d", WSAGetLastError());
		return FALSE;
	} 
	return TRUE;
}


DWORD WINAPI IocpServerWorker(LPVOID p)
{
	SYSTEM_INFO SystemInfo;
	DWORD		ThreadID;
	SOCKET		Accept;
	int			nRet;
	int			ClientIndex;
	SOCKADDR_IN cAddr;
	IN_ADDR		cInAddr;
	int			cAddrlen = sizeof( cAddr );

	LPPER_SOCKET_CONTEXT lpPerSocketContext = NULL; 

	DWORD RecvBytes;
	DWORD Flags=0;
		
	InitializeCriticalSection(&criti);

	GetSystemInfo(&SystemInfo);
	g_dwThreadCount = SystemInfo.dwNumberOfProcessors * 2;
	// Deviation from the binary, on purpose: 0.96.40 (0x0043E700) does not limit the count, and with more than
	// 8 logical processors the handles overflow g_ThreadHandles[16] onto the criti
	// (0x04BDBF20 + 0x40 = 0x04BDBF60); the original GS crashes on the first worker that wakes up.
	if( g_dwThreadCount > MAX_WORKER_THREAD ) g_dwThreadCount = MAX_WORKER_THREAD;
	
    __try  
    { 
		g_CompletionPort = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
		if ( g_CompletionPort == NULL)
		{
			LogAdd("CreateIoCompletionPort failed with error: %d", GetLastError());
			__leave;
		}
		
		for(DWORD dwCPU = 0; dwCPU < g_dwThreadCount; dwCPU++)
		{
			HANDLE ThreadHandle;
			// Create a server worker thread and pass the completion port to the thread.
			
			ThreadHandle = CreateThread(NULL, 0, ServerWorkerThread, g_CompletionPort, 0, &ThreadID);
			if ( ThreadHandle == NULL)
			{
				LogAdd("CreateThread() failed with error %d", GetLastError());
				__leave;
			}
			g_ThreadHandles[dwCPU] = ThreadHandle;
			CloseHandle(ThreadHandle);

		}

		if (!CreateListenSocket() )
			__leave;

		while(TRUE)		
		{
			Accept = WSAAccept(g_Listen, (LPSOCKADDR)&cAddr, &cAddrlen, NULL, 0);
			if (Accept==SOCKET_ERROR)
			{
				EnterCriticalSection(&criti);
				LogAdd("WSAAccept() failed with error %d", WSAGetLastError());
				LeaveCriticalSection(&criti);
				continue;	// 0.96.40 (0x0043E824): no longer kills the thread
			}
			EnterCriticalSection(&criti);

			memcpy( &cInAddr, &cAddr.sin_addr.s_addr, 4 );
		
			/*
#if (LOCALCONNECT==0)
			
			if( IpCache.AddIp(inet_ntoa(cInAddr)) == FALSE )
			{
				closesocket(Accept);
				LogAdd("Reconnection continue.. %s", inet_ntoa(cInAddr));
				LeaveCriticalSection(&criti);
				continue;
			}
			
#endif*/
			

			// 0.96.40 (0x0043E852..0x0043E930): finds the slot, binds the socket to the IOCP and only then
			// takes the object.
			ClientIndex = gObjAddSearch(Accept, inet_ntoa(cInAddr));

			if( ClientIndex == -1 )
			{
				LogAddL("error-L2 : ClientIndex = -1");
				closesocket(Accept);
				LeaveCriticalSection(&criti);
				continue;
			}

			if( UpdateCompletionPort(Accept, ClientIndex, TRUE) == FALSE )
			{
				LogAddL("error-L1 : %d %d CreateIoCompletionPort failed with error %d", Accept, ClientIndex, GetLastError());
				closesocket(Accept);
				LeaveCriticalSection(&criti);
				continue;
			}

			if( gObjAdd(Accept, inet_ntoa(cInAddr), ClientIndex) == -1 )
			{
				LogAddL("error-L1 : %d %d gObjAdd() failed with error %d", Accept, ClientIndex, GetLastError());
				LeaveCriticalSection(&criti);
				closesocket(Accept);
				continue;
			}

			memset(&gObj[ClientIndex].PerSocketContext->IOContext[0].Overlapped, 0, sizeof(OVERLAPPED));
			memset(&gObj[ClientIndex].PerSocketContext->IOContext[1].Overlapped, 0, sizeof(OVERLAPPED));
			gObj[ClientIndex].PerSocketContext->IOContext[0].wsabuf.buf = gObj[ClientIndex].PerSocketContext->IOContext[0].Buffer;
			gObj[ClientIndex].PerSocketContext->IOContext[0].wsabuf.len = MAX_BUFF_SIZE;
			gObj[ClientIndex].PerSocketContext->IOContext[0].nTotalBytes = 0;
			gObj[ClientIndex].PerSocketContext->IOContext[0].nSentBytes = 0;
			gObj[ClientIndex].PerSocketContext->IOContext[0].nWaitIO    = 0;
			gObj[ClientIndex].PerSocketContext->IOContext[0].nSecondOfs = 0;
			gObj[ClientIndex].PerSocketContext->IOContext[0].IOOperation = RECV_IO;
			
			gObj[ClientIndex].PerSocketContext->IOContext[1].wsabuf.buf = gObj[ClientIndex].PerSocketContext->IOContext[0].Buffer;
			gObj[ClientIndex].PerSocketContext->IOContext[1].wsabuf.len = MAX_BUFF_SIZE;
			gObj[ClientIndex].PerSocketContext->IOContext[1].nTotalBytes= 0;
			gObj[ClientIndex].PerSocketContext->IOContext[1].nSentBytes = 0;
			gObj[ClientIndex].PerSocketContext->IOContext[1].nWaitIO    = 0;
			gObj[ClientIndex].PerSocketContext->IOContext[1].nSecondOfs = 0;
			gObj[ClientIndex].PerSocketContext->IOContext[1].IOOperation = SEND_IO;
			gObj[ClientIndex].PerSocketContext->m_socket = Accept;
			gObj[ClientIndex].PerSocketContext->nIndex   = ClientIndex;

			nRet = WSARecv(Accept, &(gObj[ClientIndex].PerSocketContext->IOContext[0].wsabuf), 1, &RecvBytes, &Flags,
				&(gObj[ClientIndex].PerSocketContext->IOContext[0].Overlapped), NULL);
			
			if( nRet == SOCKET_ERROR && WSAGetLastError() != ERROR_IO_PENDING )
			{
				LogAddL("error-L1 : WSARecv() failed with error %d", WSAGetLastError());
				gObj[ClientIndex].PerSocketContext->IOContext[0].nWaitIO = 4;
				CloseClient(gObj[ClientIndex].PerSocketContext, FALSE);
				LeaveCriticalSection(&criti);
				continue;
			}
			else
			{
				gObj[ClientIndex].PerSocketContext->IOContext[0].nWaitIO = 1;
				gObj[ClientIndex].PerSocketContext->dwIOCount++;
			}
			LeaveCriticalSection(&criti);
			SCPJoinResultSend( ClientIndex, 0x01);
		}	// while
	}	// __try
	__finally  
	{
		if( g_CompletionPort )
		{
			for (DWORD i = 0; i < g_dwThreadCount; i++) 
					PostQueuedCompletionStatus(g_CompletionPort, 0, 0, NULL); 
		}
		if( g_CompletionPort )
		{
			CloseHandle(g_CompletionPort);
			g_CompletionPort = NULL;
		}
		if (g_Listen != INVALID_SOCKET)  
		{ 
            closesocket(g_Listen);  
            g_Listen = INVALID_SOCKET; 
		} 
	}
	return TRUE;
}


DWORD WINAPI ServerWorkerThread(LPVOID CompletionPortID)
{
	HANDLE	CompletionPort = (HANDLE) CompletionPortID;
	DWORD	dwIoSize;
	DWORD	RecvBytes;
	DWORD	Flags;
	DWORD	dwSendNumBytes = 0;
	BOOL	bSuccess = FALSE; 
	int		nRet;
	int     ClientIndex;

	LPPER_SOCKET_CONTEXT	lpPerSocketContext = NULL;
	LPOVERLAPPED			lpOverlapped = NULL; 
	LPPER_IO_CONTEXT		lpIOContext = NULL;

	while(TRUE)
	{
		bSuccess = GetQueuedCompletionStatus(
			CompletionPort,
			&dwIoSize,
			(LPDWORD)&ClientIndex,
			&lpOverlapped,
			INFINITE
		);

		if( !bSuccess )
		{
			if( lpOverlapped != NULL ) 
			{
				// 0.96.40 (0x0043EEB6): besides 64, the binary lets 1236 and 995 through, like
				// S5.4. 121 and 183 come from a patch in the exe itself (jump at 0x0043EEC5 to
				// 0x0043F161, outside the function).
				DWORD errorcode = GetLastError();
				if( ERROR_NETNAME_DELETED != errorcode &&
					ERROR_SEM_TIMEOUT != errorcode &&
					ERROR_ALREADY_EXISTS != errorcode &&
					ERROR_CONNECTION_ABORTED != errorcode &&
					ERROR_OPERATION_ABORTED != errorcode )
				{
					EnterCriticalSection(&criti);
					LogAdd( "Error Thread : GetQueueCompletionStatus( %d )", GetLastError() );
					LeaveCriticalSection(&criti);
					return FALSE;
				}
			}
		}
		EnterCriticalSection(&criti);
		lpPerSocketContext = gObj[ClientIndex].PerSocketContext;
		
		lpPerSocketContext->dwIOCount--;
		if( dwIoSize == 0 )
		{
			CloseClient(lpPerSocketContext, FALSE);
			LeaveCriticalSection(&criti);
			continue;
		}

		lpIOContext = (LPPER_IO_CONTEXT)lpOverlapped;

		if( lpIOContext == NULL ) continue;
		if( lpIOContext->IOOperation == SEND_IO )
		{
			lpIOContext->nSentBytes += dwIoSize;

			if( lpIOContext->nSentBytes >= lpIOContext->nTotalBytes )
			{
				lpIOContext->nWaitIO = 0;
				if( lpIOContext->nSecondOfs > 0 )
				{
					IoSendSecond(lpPerSocketContext);
				}
			}
			else
			{
				IoMoreSend(lpPerSocketContext);
			}
		}
		else if( lpIOContext->IOOperation == RECV_IO )
		{
			RecvBytes = 0;

			lpIOContext->nSentBytes += dwIoSize;
			
			if( RecvDataParse(lpIOContext, lpPerSocketContext->nIndex) == FALSE )
			{
				LogAdd("error-L1 : Socket Header error %d, %d", WSAGetLastError(), lpPerSocketContext->nIndex);
				CloseClient( lpPerSocketContext, FALSE);
				LeaveCriticalSection(&criti);
				continue;
			}
			else
			{
				lpIOContext->nWaitIO = 0;
				Flags = 0;
				ZeroMemory(&(lpIOContext->Overlapped), sizeof(OVERLAPPED));
				
				lpIOContext->wsabuf.len		= MAX_BUFF_SIZE-lpIOContext->nSentBytes;
				lpIOContext->wsabuf.buf		= lpIOContext->Buffer+lpIOContext->nSentBytes;
				lpIOContext->IOOperation	= RECV_IO;
				
				nRet = WSARecv(lpPerSocketContext->m_socket, &(lpIOContext->wsabuf), 1, &RecvBytes, &Flags,
					&(lpIOContext->Overlapped), NULL);
				if( nRet == SOCKET_ERROR && (WSAGetLastError() != ERROR_IO_PENDING) )
				{
					LogAdd("WSARecv() failed with error %d", WSAGetLastError());
					//lpIOContext->nWaitIO = 2;
					CloseClient( lpPerSocketContext, FALSE);
					LeaveCriticalSection(&criti);
					continue;
				}
				else
				{	
					lpPerSocketContext->dwIOCount++;
					lpIOContext->nWaitIO = 1;
				}
			}
		}
		LeaveCriticalSection(&criti);
	}
	return TRUE;
}

extern CSimpleModulus g_SimpleModulusCS;
extern CSimpleModulus g_SimpleModulusSC;


// 0.96.40 (0x0043F230). Every client packet goes through CStreamPacketEngine, which undoes the XOR;
// C3/C4 are decrypted first (SimpleModulus) and carry the serial in place of the size.
BOOL RecvDataParse(LPPER_IO_CONTEXT	lpIOContext, int uIndex)
{
	if( lpIOContext->nSentBytes < 3 ) return TRUE;

	LPBYTE	recvbuf;
	int		lOfs=0;
	int		size=0;
	BYTE	headcode;
	BYTE	xcode=0;
	BYTE byDec[MAX_BUFF_SIZE+1024];

	recvbuf = (LPBYTE)lpIOContext->Buffer;

	while(1)
	{
		if( recvbuf[lOfs] == 0xC1 || recvbuf[lOfs] == 0xC3 )
		{
			LPPBMSG_HEAD lphead = (LPPBMSG_HEAD)(recvbuf+lOfs);
			size				= lphead->size;
			headcode			= lphead->headcode;
			xcode				= recvbuf[lOfs];
		}
		else if( recvbuf[lOfs] == 0xC2 || recvbuf[lOfs] == 0xC4 ) //
		{
			LPPWMSG_HEAD lphead	= (LPPWMSG_HEAD)(recvbuf+lOfs);
			size				= ((WORD)(lphead->sizeH)<<8);
			size			   |= (WORD)(lphead->sizeL);
			headcode			= lphead->headcode;
			xcode				= recvbuf[lOfs];
		}
		else  // 헤더가 맞지 않다면..
		{
			LogAdd("error-L1 : Header error (%s %d)lOfs:%d, size:%d", __FILE__, __LINE__, lOfs, lpIOContext->nSentBytes);
			lpIOContext->nSentBytes = 0;
			return FALSE;
		}
		if( size <= 0 )
		{
			LogAdd("error-L1 : size %d", size);
			return FALSE;
		}
		if( size <= lpIOContext->nSentBytes )	// 데이터가 크기만큼 존재하면..
		{
			if( xcode == 0xC3 )
			{
				int iSize = g_SimpleModulusCS.Decrypt( byDec+2, (recvbuf+lOfs+2), size-2);
				if ( iSize < 0)					// 깨지거나 조작된 패킷
				{
				}
				else
				{
					LPPBMSG_HEAD lphead = (LPPBMSG_HEAD)(byDec+1);
					headcode		= lphead->headcode;
					BYTE bSerial	= byDec[2];

					byDec[1] = 0xC1;
					byDec[2] = (BYTE)iSize+2;

					CStreamPacketEngine_Server spe;
					spe.Clear();
					if( !spe.AddData(byDec+1, iSize+2) )
					{
						LogAddC(LOGC_RED,"error-L1 : CStreamPacketEngine Adding Error : "
										 "ip = %s account:%s name:%s HEAD:%x (%s,%d) State:%d",
								gObj[uIndex].Ip_addr,
								gObj[uIndex].AccountID,
								gObj[uIndex].Name,
								headcode,
								__FILE__, __LINE__,
								gObj[uIndex].Connected);
						return FALSE;
					}
					if( spe.ExtractPacket(byDec) )
					{
						LogAddC(LOGC_RED,"error-L1 : CStreamPacketEngine ExtractPacket Error : "
										 "ip = %s account:%s name:%s HEAD:%x (%s,%d) State:%d",
								gObj[uIndex].Ip_addr,
								gObj[uIndex].AccountID,
								gObj[uIndex].Name,
								headcode,
								__FILE__, __LINE__,
								gObj[uIndex].Connected);
						return FALSE;
					}

					ProtocolCore(headcode, byDec, iSize, uIndex, 1, bSerial);
				}
			}
			else if( xcode == 0xC4 )
			{
				int iSize = g_SimpleModulusCS.Decrypt( byDec+3, (recvbuf+lOfs+3), size-3);
				if ( iSize < 0)
				{
				}
				else
				{
					// 0.96.40 (0x0043F65B..0x0043F85F): this is the version S5.4 keeps commented out. The
					// C2 header is built in byDec[0] with the size in low/high order, which
					// ExtractPacket reads as high/low; with fewer than 256 bytes it returns 2
					// (incomplete packet) and the connection drops. Kept as in the binary.
					LPPBMSG_HEAD lphead = (LPPBMSG_HEAD)(byDec+1);

					byDec[0] = 0xC2;
					WORD wSize = ( WORD)iSize+3;
					byDec[1] = LOBYTE( wSize);
					byDec[2] = HIBYTE( wSize);

					CStreamPacketEngine_Server spe;
					spe.Clear();
					if( !spe.AddData(byDec, iSize+3) )
					{
						LogAddC(LOGC_RED,"error-L1 : CStreamPacketEngine Adding Error : "
										 "ip = %s account:%s name:%s HEAD:%x (%s,%d) State:%d",
								gObj[uIndex].Ip_addr,
								gObj[uIndex].AccountID,
								gObj[uIndex].Name,
								headcode,
								__FILE__, __LINE__,
								gObj[uIndex].Connected);
						return FALSE;
					}
					if( spe.ExtractPacket(byDec) )
					{
						LogAddC(LOGC_RED,"error-L1 : CStreamPacketEngine ExtractPacket Error : "
										 "ip = %s account:%s name:%s HEAD:%x (%s,%d) State:%d",
								gObj[uIndex].Ip_addr,
								gObj[uIndex].AccountID,
								gObj[uIndex].Name,
								headcode,
								__FILE__, __LINE__,
								gObj[uIndex].Connected);
						return FALSE;
					}
					headcode		= lphead->headcode;

					ProtocolCore(headcode, byDec+1, iSize, uIndex, 1, byDec[3]);
				}
			}
			else
			{
				CStreamPacketEngine_Server spe;
				spe.Clear();
				if( !spe.AddData(recvbuf+lOfs, size) )
				{
					LogAddC(LOGC_RED,"error-L1 : CStreamPacketEngine Adding Error : "
									 "ip = %s account:%s name:%s HEAD:%x (%s,%d) State:%d",
							gObj[uIndex].Ip_addr,
							gObj[uIndex].AccountID,
							gObj[uIndex].Name,
							headcode,
							__FILE__, __LINE__,
							gObj[uIndex].Connected);
					return FALSE;
				}
				if( spe.ExtractPacket(byDec) )
				{
					LogAddC(LOGC_RED,"error-L1 : CStreamPacketEngine ExtractPacket Error : "
									 "ip = %s account:%s name:%s HEAD:%x (%s,%d) State:%d",
							gObj[uIndex].Ip_addr,
							gObj[uIndex].AccountID,
							gObj[uIndex].Name,
							headcode,
							__FILE__, __LINE__,
							gObj[uIndex].Connected);
					return FALSE;
				}

				ProtocolCore(headcode, byDec, size, uIndex);
			}
			lOfs += size;
			lpIOContext->nSentBytes -= size;
			// SECURITY FIX N9 (2026-12-03): the socket was closed while handling this packet
			// (e.g. bad serial); stop parsing the rest of the buffer.
			if( gObj[uIndex].m_socket == INVALID_SOCKET )
			{
				lpIOContext->nSentBytes = 0;
				break;
			}
			if( lpIOContext->nSentBytes <= 0 ) break;
		}
		else
		{	// recv 데이터가 아직 완성되지 않았다면..
			if( lOfs > 0 )  // 하나이상 데이터를 보낸 후라면..
			{
				if( lpIOContext->nSentBytes < 1 )
				{
					LogAdd("error-L1 : recvbuflen 1 %s %d", __FILE__, __LINE__);
					break;
				}
				else
				{
					if( lpIOContext->nSentBytes < MAX_BUFF_SIZE )
					{
						memcpy(recvbuf, (recvbuf+lOfs), lpIOContext->nSentBytes); // 남은만큼 복사한다.
						LogAdd("Message copy %d",lpIOContext->nSentBytes);
					}
					break;
				}
			}
			break;
		}
	}
	return TRUE;
}


// 0.96.40 (0x00440240)
int DataSend(int aIndex, LPBYTE lpMsg, DWORD dwSize)
{
	EnterCriticalSection(&criti);

	if( aIndex < 0 || aIndex > MAX_OBJECT-1 )
	{
		LogAdd("error-L2 : Index(%d) %x %x %x ", dwSize, lpMsg[0],lpMsg[1],lpMsg[2]);
		LeaveCriticalSection(&criti);
		return FALSE;
	}

	DWORD SendBytes;
	LPPER_SOCKET_CONTEXT lpPerSocketContext;
	LPBYTE SendBuf;

	if( lpMsg[0] == 0xC3 || lpMsg[0] == 0xC4 )
	{
		int iSize;
		BYTE btemp;

		// 0.96.40: the send serial takes the place of the size and is encrypted along with it.
		if( lpMsg[0] == 0xC3 )
		{
			btemp			= lpMsg[1];
			lpMsg[1]		= gNSerialCheck[aIndex].GetSendSerial();
			iSize			= g_SimpleModulusSC.Encrypt( ExSendBuf+2, lpMsg+1, dwSize-1);
			ExSendBuf[0]	= 0xC3;
			ExSendBuf[1]	= iSize+2;
			SendBuf			= ExSendBuf;
			dwSize			= iSize+2;
			lpMsg[1]		= btemp;
		}
		else
		{
			btemp			= lpMsg[2];
			lpMsg[2]		= gNSerialCheck[aIndex].GetSendSerial();
			iSize			= g_SimpleModulusSC.Encrypt( ExSendBuf+3, lpMsg+2, dwSize-2);
			ExSendBuf[0]	= 0xC4;
			ExSendBuf[1]	= HIBYTE(iSize+3);
			ExSendBuf[2]	= LOBYTE(iSize+3);
			SendBuf			= ExSendBuf;
			dwSize			= iSize+3;
			lpMsg[2]		= btemp;
		}
	}
	else SendBuf = lpMsg;

	if( gObj[aIndex].Connected < 1 )
	{
		LeaveCriticalSection(&criti);
		return FALSE;
	}
		
	lpPerSocketContext = gObj[aIndex].PerSocketContext;
	
	if( dwSize > MAX_BUFF_SIZE )
	{
		LogAdd("Error : Max msg(%d) %s %d", dwSize, __FILE__, __LINE__);
		CloseClient( aIndex );
		LeaveCriticalSection(&criti);
		return FALSE;
	}

	LPPER_IO_CONTEXT	lpIoCtxt = (LPPER_IO_CONTEXT)&lpPerSocketContext->IOContext[1];

	if( lpIoCtxt->nWaitIO > 0 )	// 쓰기 작업이 아직 완료되지 않았다면.. 세컨트로 복사
	{	
		if( (lpIoCtxt->nSecondOfs+dwSize) > MAX_BUFF_SIZE-1)	// 크기를 넘었다.
		{
			LogAdd("(%d)error-L2 MAX BUFFER OVER %d %d [%s][%s]", aIndex, lpIoCtxt->nTotalBytes, dwSize, gObj[aIndex].AccountID, gObj[aIndex].Name);
			lpIoCtxt->nWaitIO = 0;
			CloseClient( aIndex );
			LeaveCriticalSection(&criti);
			return TRUE;
		}
		else
		{
			// 세컨드를 일단 복사..
			memcpy(lpIoCtxt->BufferSecond+lpIoCtxt->nSecondOfs, SendBuf, dwSize);
			lpIoCtxt->nSecondOfs+=dwSize;
			//LogAdd("세컨드 복사.. %d+=%d (%s)", lpIoCtxt->nSecondOfs, dwSize, gObj[aIndex].AccountID);
			LeaveCriticalSection(&criti);
			return TRUE;
		}
	}
	else
	{
		lpIoCtxt->nTotalBytes = 0;
		if( lpIoCtxt->nSecondOfs > 0 )
		{
			memcpy(lpIoCtxt->Buffer, lpIoCtxt->BufferSecond, lpIoCtxt->nSecondOfs);
			lpIoCtxt->nTotalBytes = lpIoCtxt->nSecondOfs;
			//LogAdd("프론트로 복사.. %d", lpIoCtxt->nTotalBytes);
			lpIoCtxt->nSecondOfs = 0;
		}
		if( (lpIoCtxt->nTotalBytes+dwSize) > MAX_BUFF_SIZE-1)	// 크기를 넘었다.
		{
			LogAdd("(%d)error-L2 MAX BUFFER OVER %d %d [%s][%s]", aIndex, lpIoCtxt->nTotalBytes, dwSize, gObj[aIndex].AccountID, gObj[aIndex].Name);
			lpIoCtxt->nWaitIO = 0;
			CloseClient( aIndex );
			LeaveCriticalSection(&criti);
			return FALSE;
		}
		else
		{
			memcpy(lpIoCtxt->Buffer+lpIoCtxt->nTotalBytes, SendBuf, dwSize);
			lpIoCtxt->nTotalBytes += dwSize;
			//LogAdd("error-L4 : 메시지 복사.. %d", lpIoCtxt->nTotalBytes);
		}
	}
	// 쓰기작업이 완료되었다면..

	lpIoCtxt->wsabuf.buf	= (char*)lpIoCtxt->Buffer;
	lpIoCtxt->wsabuf.len	= lpIoCtxt->nTotalBytes;
	lpIoCtxt->nSentBytes	= 0;
	lpIoCtxt->IOOperation	= SEND_IO;

	if (WSASend(gObj[aIndex].m_socket, &(lpIoCtxt->wsabuf), 1, &SendBytes, 0,
		&(lpIoCtxt->Overlapped), NULL) == SOCKET_ERROR)
	{
		if (WSAGetLastError() != ERROR_IO_PENDING)
		{
			lpIoCtxt->nWaitIO = 0;

			if( lpIoCtxt->wsabuf.buf[0] == 0xC1 )
			{
				LogAdd("(%d)WSASend(%d) failed with error [%x][%x] %d %s ", __LINE__, aIndex, (BYTE)lpIoCtxt->wsabuf.buf[0], (BYTE)lpIoCtxt->wsabuf.buf[2], WSAGetLastError(), gObj[aIndex].Ip_addr);
			}
			else if( lpIoCtxt->wsabuf.buf[0] == 0xC2 )
			{
				LogAdd("(%d)WSASend(%d) failed with error [%x][%x] %d %s ", __LINE__, aIndex, (BYTE)lpIoCtxt->wsabuf.buf[0], (BYTE)lpIoCtxt->wsabuf.buf[3], WSAGetLastError(), gObj[aIndex].Ip_addr);
			}
			CloseClient( aIndex );
			LeaveCriticalSection(&criti);
			return FALSE;
		}
	}
	else 
	{
		lpPerSocketContext->dwIOCount++;
	}
	lpIoCtxt->nWaitIO = 1;
	LeaveCriticalSection(&criti);
	return TRUE;
}

int IoSendSecond(LPPER_SOCKET_CONTEXT lpPerSocketContext)
{	
	EnterCriticalSection(&criti);
	DWORD SendBytes;
	int aIndex = lpPerSocketContext->nIndex;
	
	LPPER_IO_CONTEXT	lpIoCtxt = (LPPER_IO_CONTEXT)&lpPerSocketContext->IOContext[1];

	//LogAdd("Send IO Second");
	if( lpIoCtxt->nWaitIO > 0 )	
	{
		LeaveCriticalSection(&criti);
		return FALSE;
	}
	
	lpIoCtxt->nTotalBytes = 0;
	if( lpIoCtxt->nSecondOfs > 0 )
	{
		memcpy(lpIoCtxt->Buffer, lpIoCtxt->BufferSecond, lpIoCtxt->nSecondOfs);
		lpIoCtxt->nTotalBytes = lpIoCtxt->nSecondOfs;
		//LogAdd("세컨드 프론트로 복사.. %d", lpIoCtxt->nTotalBytes);
		lpIoCtxt->nSecondOfs = 0;
	}
	else 
	{
		LeaveCriticalSection(&criti);
		return FALSE;
	}
	// 쓰기작업이 완료되었다면..

	lpIoCtxt->wsabuf.buf	= (char*)lpIoCtxt->Buffer;
	lpIoCtxt->wsabuf.len	= lpIoCtxt->nTotalBytes;
	lpIoCtxt->nSentBytes	= 0;
	lpIoCtxt->IOOperation	= SEND_IO;

	if (WSASend(gObj[aIndex].m_socket, &(lpIoCtxt->wsabuf), 1, &SendBytes, 0,
		&(lpIoCtxt->Overlapped), NULL) == SOCKET_ERROR)
	{
		if (WSAGetLastError() != ERROR_IO_PENDING)
		{
			LogAdd("WSASend(%d) failed with error %d %s ", __LINE__, WSAGetLastError(), gObj[aIndex].Ip_addr);
			//lpIoCtxt->nWaitIO = 3;
			CloseClient( aIndex );
			LeaveCriticalSection(&criti);
			return FALSE;
		}
	}
	else 
	{
		lpPerSocketContext->dwIOCount++;
	}
	lpIoCtxt->nWaitIO = 1;
	LeaveCriticalSection(&criti);
	return TRUE;
}

int IoMoreSend(LPPER_SOCKET_CONTEXT lpPerSocketContext)
{	
	EnterCriticalSection(&criti);
	DWORD SendBytes;
	int aIndex = lpPerSocketContext->nIndex;

	LPPER_IO_CONTEXT	lpIoCtxt = (LPPER_IO_CONTEXT)&lpPerSocketContext->IOContext[1];
	
	//LogAdd("Send IO More");

	if( (lpIoCtxt->nTotalBytes-lpIoCtxt->nSentBytes) < 0 ) 
	{
		LeaveCriticalSection(&criti);
		return FALSE;
	}
	
	// 보낸 다음부터 
	lpIoCtxt->wsabuf.buf	= (char*)lpIoCtxt->Buffer+lpIoCtxt->nSentBytes;
	lpIoCtxt->wsabuf.len	= lpIoCtxt->nTotalBytes-lpIoCtxt->nSentBytes;
	lpIoCtxt->IOOperation	= SEND_IO;

	if (WSASend(gObj[aIndex].m_socket, &(lpIoCtxt->wsabuf), 1, &SendBytes, 0,
		&(lpIoCtxt->Overlapped), NULL) == SOCKET_ERROR)
	{
		if (WSAGetLastError() != ERROR_IO_PENDING)
		{
			LogAdd("WSASend(%d) failed with error %d %s ", __LINE__, WSAGetLastError(), gObj[aIndex].Ip_addr);
			CloseClient( aIndex );
			LeaveCriticalSection(&criti);
			return FALSE;
		}
	}
	else 
	{
		lpPerSocketContext->dwIOCount++;
	}
	lpIoCtxt->nWaitIO = 1;
	LeaveCriticalSection(&criti);
	return TRUE;
}


// 0x00440D50
BOOL UpdateCompletionPort( SOCKET sd, int ClientIndex, BOOL bAddToList )
{
    LPPER_SOCKET_CONTEXT lpPerSocketContext = NULL;

	HANDLE cp;
    cp = CreateIoCompletionPort((HANDLE)sd, g_CompletionPort, (DWORD)ClientIndex, 0);

	if (cp == NULL)
	{
        LogAdd("CreateIoCompletionPort: %d", GetLastError());
        return FALSE;
	}
	gObj[ClientIndex].PerSocketContext->dwIOCount = 0;
    return TRUE;
}

// 0x00440DE0: player objects only; the socket becomes INVALID_SOCKET after closing.
void CloseClient ( LPPER_SOCKET_CONTEXT lpPerSocketContext, BOOL bGraceful )
{
	int index=-1;

	index = lpPerSocketContext->nIndex;

	if( index >= ALLOC_USEROBJECTSTART && index < MAX_OBJECT )
	{
		if( INVALID_SOCKET != gObj[index].m_socket )
		{
			if( closesocket(gObj[index].m_socket) == SOCKET_ERROR )
			{
				if(WSAGetLastError() != WSAENOTSOCK)
				{
					return;
				}
			}
			gObj[index].m_socket = INVALID_SOCKET;
		}
		gObjDel(index);
	}
	return;
}

// 0x00440E90
void CloseClient ( int index )
{
	if( index < 0 || index > MAX_OBJECT-1 )
	{
		LogAdd("error-L1 : CloseClient index error");
		return;
	}
	if( gObj[index].Connected == 0 )
	{
		LogAdd("error-L1 : CloseClient connect error");
		return;
	}

	EnterCriticalSection(&criti);
	if( gObj[index].m_socket != INVALID_SOCKET )
	{
		closesocket(gObj[index].m_socket);
		gObj[index].m_socket = INVALID_SOCKET;
	}
	else
	{
		LogAdd("error-L1 : CloseClient INVALID_SOCKET");
	}
	LeaveCriticalSection(&criti);
    return;
}

// 0.96.40 (0x00440F80): the caller is gObjSecondProc (0x00473C6C and 0x00473CC2), when the client
// does not respond. Closes the socket and frees the object right away.
void ResponErrorCloseClient ( int index )
{
	if( index < 0 || index > MAX_OBJECT-1 )
	{
		LogAdd("error-L1 : CloseClient index error");
		return;
	}
	if( gObj[index].Connected == 0 )
	{
		LogAdd("error-L1 : CloseClient connect error");
		return;
	}

	EnterCriticalSection(&criti);
	closesocket(gObj[index].m_socket);
	gObj[index].m_socket = INVALID_SOCKET;
	if( gObj[index].m_socket == INVALID_SOCKET )
	{
		LogAdd("error-L1 : CloseClient INVALID_SOCKET");
	}
	gObjDel(index);
	LeaveCriticalSection(&criti);
    return;
}
