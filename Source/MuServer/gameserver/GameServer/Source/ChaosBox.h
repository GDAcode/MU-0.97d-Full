#ifndef __CHAOSBOX_H__
#define __CHAOSBOX_H__


extern BOOL ChaosBoxInit(LPOBJECTSTRUCT lpObj);
extern void LogChaosItem(LPOBJECTSTRUCT lpObj, char* sLogType);
extern int  ChaosBoxMix(LPOBJECTSTRUCT lpObj, BOOL & Result2);
extern BOOL ChaosBoxItemDown(LPOBJECTSTRUCT lpObj);
// 0.96.40: the new mixes (names from S5.4, MixSystem.cpp)
extern BOOL CheckDevilSquareItem(LPOBJECTSTRUCT lpObj, int & eventitemcount, int & itemlevel);	// 0x004482E0
extern BOOL DevilSquareEventChaosMix(LPOBJECTSTRUCT lpObj, BOOL bCheckType, int iItemLevel);		// 0x004487B0
extern BOOL PlusItemLevelChaosMix(LPOBJECTSTRUCT lpObj);	// 0x00448F60
extern BOOL PegasiaChaosMix(LPOBJECTSTRUCT lpObj);			// 0x00449750
extern BOOL CircleChaosMix(LPOBJECTSTRUCT lpObj);			// 0x00449B80
extern BOOL WingChaosMix(LPOBJECTSTRUCT lpObj);				// 0x00449F90
extern void ChaosEventProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen);
extern void CBUPS_ItemRequest(int aIndex, char *AccountId, char *Name);

#endif 