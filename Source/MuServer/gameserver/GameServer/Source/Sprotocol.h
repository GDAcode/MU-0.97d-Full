#ifndef __SPROTOCOL_H__
#define __SPROTOCOL_H__


#include "User.h"

extern void GJServerLogin();
extern void SProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen);

extern void JGPAccountRequest(LPBYTE lpData, short aIndex);
extern void GJPGetCharListRequest(short aIndex);
extern void GJPUserClose(char * szAccountID);
extern void GJSetCharacterInfo(LPOBJECTSTRUCT lpObj, int aIndex);
extern void GCItemListSend(int aIndex);
extern void GJPAccountBlock(short number, char * Id, int DBNumber, int UserNumber, BYTE BlockCode );
extern void LoveHeartEventSend(int aIndex, char * AcountId, char* Name );
extern void LoveHeartCreateSend();

#endif
