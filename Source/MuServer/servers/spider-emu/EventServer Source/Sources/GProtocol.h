//-------------------------------------------------------------------------------------------------------------------------------------------
#ifndef GEX_PROTOCOLH
#define GEX_PROTOCOLH
//-------------------------------------------------------------------------------------------------------------------------------------------

#include "..\..\Protocol\ESProtocol.h"
//-------------------------------------------------------------------------------------------------------------------------------------------

void ESProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);
void InitEventDB();
// ----
void EGAnsEventChipInfo(int aIndex, PMSG_REQ_VIEW_EC_MN * lpMsg);
void EGAnsRegEventChipInfo(int aIndex, PMSG_REQ_REGISTER_EVENTCHIP * lpMsg);
void EGAnsResetEventChip(int aIndex, PMSG_REQ_RESET_EVENTCHIP * lpMsg);
void EGAnsEventStoneInfo(int aIndex, PMSG_REQ_VIEW_EC_MN * lpMsg);
void EGAnsRegEventStoneInfo(int aIndex, PMSG_REQ_REGISTER_STONES * lpMsg);
void EGAnsResetStoneInfo(int aIndex, PMSG_REQ_RESET_EVENTCHIP * lpMsg);
void EGAns2AnivRegSerial(int aIndex, PMSG_REQ_2ANIV_SERIAL * lpMsg);
void EGAnsDeleteStones(int aIndex, PMSG_REQ_DELETE_STONES * lpMsg);
void EGAnsRegRingGift(int aIndex, PMSG_REQ_REG_RINGGIFT * lpMsg);
void EGAnsRegCCOfflineGift(int aIndex, PMSG_REQ_REG_CC_OFFLINE_GIFT * lpMsg);
void EGAnsRegDLOfflineGift(int aIndex, PMSG_REQ_REG_DL_OFFLINE_GIFT * lpMsg);
void EGAnsRegHTOfflineGift(int aIndex, PMSG_REQ_REG_HT_OFFLINE_GIFT * lpMsg);

//-------------------------------------------------------------------------------------------------------------------------------------------
#endif /* GEX_PROTOCOLH */
//-------------------------------------------------------------------------------------------------------------------------------------------