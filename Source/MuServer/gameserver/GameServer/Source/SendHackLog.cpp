// SendHackLog.cpp: implementation of the CSendHackLog class.
// 0.96.40: sends records over UDP. In the binary only SendData has a caller (the chat record from
// PChatProc and CGChatWhisperRecv); SendSet and Send exist and nobody calls them, so the socket
// is never created and sending fails silently.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "..\\Include\\Prodef.H"
#include "..\\common\\winutil.h"
#include "GameMain.h"
#include "User.h"
#include "SendHackLog.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CSendHackLog	gSendHackLog;	// 0x04B9BDE8

CSendHackLog::CSendHackLog()
{
}

CSendHackLog::~CSendHackLog()
{
}

// 0x0042E160: no caller in 0.96.40
void CSendHackLog::SendSet(char* ip, int port)
{
	m_UdpSocCHackLog.CreateSocket();
	m_UdpSocCHackLog.SendSet(ip, port);
}

// 0x0042E1A0: no caller in 0.96.40
void CSendHackLog::Send(int aIndex, BYTE type, char* Context)
{
	PMSG_HACK_LOG	Msg;

	PHeadSetB((LPBYTE)&Msg, 0x01, sizeof( Msg ));
	Msg.wServer = gGameServerCode;

	memcpy(Msg.AccountID, gObj[aIndex].AccountID, MAX_IDSTRING);
	memcpy(Msg.Name, gObj[aIndex].Name, MAX_IDSTRING);
	Msg.AccountID[MAX_IDSTRING] = NULL;
	Msg.Name[MAX_IDSTRING] = NULL;

	Msg.btType = type;
	memcpy(Msg.szPacketContext, Context, 50);

	m_UdpSocCHackLog.SendData((LPBYTE)&Msg, sizeof( Msg ));
}

// 0x0042E270
BOOL CSendHackLog::SendData(LPBYTE SendData, DWORD nSendDataLen)
{
	return m_UdpSocCHackLog.SendData(SendData, nSendDataLen);
}
