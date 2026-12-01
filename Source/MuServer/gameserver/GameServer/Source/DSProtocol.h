#ifndef __DSPROTOCOL_H__
#define __DSPROTOCOL_H__


extern void DataServerProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen);

extern void DataServerLogin(int server);
extern void DataServerGetCharListRequest(short aIndex);
extern void GDGameServerInfoSave();
extern void GJSetCharacterInfo(LPOBJECTSTRUCT lpObj, int aIndex);
extern void GDUserItemSave(LPOBJECTSTRUCT lpObj);
extern void JGCharacterCreateFailSend(int aIndex, char *id);
extern void GDCharClose(char *GuildName, char *Name);


extern void GDGuildCreateSend(int aIndex, char* Name, char * Master, LPBYTE Mark);
extern void GDGuildDestroySend(int aIndex, char* Name, char* Master);
extern void GDGuildMemberAdd(int aIndex, char *Name, char* MemberId);
extern void GDGuildMemberDel(int aIndex, char *Name, char * MemberId);
extern void GDGuildUpdate(char *Name, char *Master, LPBYTE Mark, int score, BYTE count);
extern void DGGuildScoreUpdate(char *guildname, int score);
extern void GDGuildNoticeSave(char *guild_name, char *guild_notice);


extern void ItemSerialCreateSend(int aIndex, BYTE MapNumber, BYTE x, BYTE y, int type, BYTE level, BYTE dur, BYTE Op1, BYTE Op2, BYTE Op3, int lootindex=-1, BYTE NewOption=0);
extern void ItemMovePathSave(char* ActID, char* Name, BYTE level, BYTE mapnumber, 
						BYTE x, BYTE y, char* Item, BYTE op1, BYTE op2, BYTE op3, 
						DWORD serial);


// 창고
extern void GDGetWarehouseList(int aIndex, char *AccountID);
extern void GDSetWarehouseList(int aIndex);
extern void DGOptionDataSend(int aIndex, char * szName, LPBYTE KeyBuffer, BYTE GO, BYTE Qk, BYTE Wk, BYTE Ek, BYTE ChatWnd);
extern void GDSetWarehouseMoney(int aIndex);

// T19: 0.96.40 dispatch scaffolding (DataServerProtocolCore 0x0040E7A0). Stubs per area.
extern void DGGuildListRequest();				// timer 1008  0x0042CF60  T45  ProtocolGuild.cpp
extern void DGGuildListState(LPBYTE aRecv);		// 0x41        0x0042D100  T45  ProtocolGuild.cpp
extern void DGOptionDataRecv(LPBYTE aRecv);		// 0x60        0x00412BD0  T27  ProtocolAccount.cpp
// T25: Event Server dispatch (EventChipEventProtocolCore 0x004367D0). T51 stubs in
// ProtocolEventChip.cpp; in the binary they are in Event.cpp.
extern void EventChipEventProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen);
extern void EGRecvEventChipInfo(LPBYTE aRecv);	// 0x01        0x004390E0  T51
extern void EGResultRegEventChip(LPBYTE aRecv);	// 0x02        0x004392A0  T51
extern void EGRecvRegMutoNum(LPBYTE aRecv);		// 0x03        0x004393E0  T51
extern void EGRecvChangeRena(LPBYTE aRecv);		// 0x04        0x00439580  T51
extern void EGRecvStoneInfo(LPBYTE aRecv);		// 0x05        0x004396D0  T51
extern void EGRecvRegStone(LPBYTE aRecv);		// 0x06        0x004397F0  T51
extern void EGRecvDeleteStone(LPBYTE aRecv);	// 0x07        0x00439920  T51
// T51: sending to the Event Server and the NPC that requested it (ProtocolEventChip.cpp; in the binary, Event.cpp).
extern void DataSendEventChip(char* pMsg, int size);	// 0x004368B0  T51
extern LPOBJECTSTRUCT pEventObj;				// 0x04B9DC1C  T51: NPC que fala o resultado (NpcEventChipNPC)

#include "..\\Include\\Prodef.h"

// GS -> Event Server [0x05] account Stones (NpcEventChipNPC 0x00488750). Name and layout from S5.4.
typedef struct
{
	PBMSG_HEAD	h;
	int			iINDEX;			// +0x04
	char		szUID[11];		// +0x08
}PMSG_REQ_VIEW_EC_MN, *LPPMSG_REQ_VIEW_EC_MN;

static_assert(sizeof(PMSG_REQ_VIEW_EC_MN) == 0x14, "PMSG_REQ_VIEW_EC_MN: 20 bytes (0x00488750)");
extern void DGMoveOtherServer(LPBYTE aRecv);	// 0xCF        0x00412CA0  T53  ProtocolEtc.cpp

#endif
