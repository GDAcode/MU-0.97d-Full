// SendHackLog.h: interface for the CSendHackLog class.
// 0.96.40: new file relative to 0.78.02 (0x0042E010 to 0x0042E2B0). S5.4 names.
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_SENDHACKLOG_H__F9D65B97_9DDF_4E11_A5FF_C3009BBC2CA2__INCLUDED_)
#define AFX_SENDHACKLOG_H__F9D65B97_9DDF_4E11_A5FF_C3009BBC2CA2__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "WzUdp.h"

// 0x01: registro de hack (0x50 bytes)
typedef struct
{
	PBMSG_HEAD	h;
	WORD		wServer;
	char		AccountID[MAX_IDSTRING+1];
	char		Name[MAX_IDSTRING+1];
	BYTE		btType;
	char		szPacketContext[50];
} PMSG_HACK_LOG, * LPPMSG_HACK_LOG;

// 0x02: registro de chat (0x91 bytes)
typedef struct
{
	PBMSG_HEAD	h;
	WORD		wServer;								// +0x04
	char		AccountID[MAX_IDSTRING+1];				// +0x06
	char		Name[MAX_IDSTRING+1];					// +0x11
	BYTE		btType;									// +0x1C: upper 4 bits, how many names; lower, the type
	char		szChatMsg[MAX_CHAT+1];					// +0x1D
	char		szTargetName[5][MAX_IDSTRING+1];		// +0x5A
} CHAT_LOG_DATA, * LPCHAT_LOG_DATA;

class CSendHackLog
{
	WzUdp			m_UdpSocCHackLog;

public:
	CSendHackLog();
	virtual ~CSendHackLog();

	void			SendSet(char* ip, int port);
	void			Send(int aIndex, BYTE type, char* Context);
	BOOL			SendData(LPBYTE SendData, DWORD nSendDataLen);
};

extern CSendHackLog	gSendHackLog;

#endif // !defined(AFX_SENDHACKLOG_H__F9D65B97_9DDF_4E11_A5FF_C3009BBC2CA2__INCLUDED_)
