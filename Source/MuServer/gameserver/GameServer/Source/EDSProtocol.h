// EDSProtocol.h: protocol with the ExDB (guild server).
//
// 0.96.40 (T25): dispatch and login. The guild functions it calls remain in DSProtocol.cpp
// (T45).
//////////////////////////////////////////////////////////////////////

#ifndef __EDSPROTOCOL_H__
#define __EDSPROTOCOL_H__

extern void ExDataServerProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen);
extern void ExDataServerLogin();
extern void DGGuildMemberInfoRequest(int aIndex);

#endif
