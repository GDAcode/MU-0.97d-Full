//----------------------------------------------------------------------------
// GAME SERVER - SPROTOCOL.CPP
// 서버와의 정보를 주고받는 프로토콜 처리 모듈
//----------------------------------------------------------------------------
#include "stdafx.h"
#include "..\\Include\\Prodef.h"
#include "..\\Include\\SProdef.h"
#include "User.h"
#include "Protocol.h"
#include "GameServer.h"
#include "wsGameServer.h"
#include "wsJoinServerCli.h"
#include "GameMain.h"
#include "BloodCastle.h"
#include "GuildClass.h"
#include "DBSockMng.h"
#include "ChaosBox.h"
#include "SimpleModulus.h"
#include "giocp.h"
#include "DbSave.h"
#include "DSProtocol.h"
#include "EDSProtocol.h"
#include "QuestInfo.h"
#include "resource.h"
#include <commctrl.h>
//----------------------------------------------------------------------------
// E X T E R N
extern CwsGameServer	wsGServer;
extern wsJoinServerCli  wsJServerCli;
extern wsJoinServerCli  wsDataCli;
extern wsJoinServerCli  wsExDbCli;	// 0.96.40: ExDB (0x06B9E0C0), where the guild protocol goes

// 0.96.40: pServer in the ExDB guild packets is short, aligned (read with MOVSX word ptr)
static_assert(offsetof(SDHP_GUILDMEMBERADD_RESULT, pServer) == 0x1C, "SDHP_GUILDMEMBERADD_RESULT::pServer (0x0042BF10)");
static_assert(offsetof(SDHP_GUILDMEMBER_INFO, pServer) == 0x18, "SDHP_GUILDMEMBER_INFO::pServer (0x0042C6B1)");
static_assert(offsetof(SDHP_GUILDALL, pServer) == 0x0C, "SDHP_GUILDALL::pServer (0x0042CC2A)");
static_assert(sizeof(SDHP_GUILDALL) == 0x0E, "SDHP_GUILDALL: 14 bytes por membro (0x0042CC4F)");
static_assert(offsetof(SDHP_GUILDALL_COUNT, Count) == 0x0D, "SDHP_GUILDALL_COUNT::Count (0x0042CC04)");

extern CDbSave			gDbSave;

extern CGuildClass		Guild;

extern int ConvertEquipment[];
extern CSimpleModulus g_SimpleModulusCS;
extern CSimpleModulus g_SimpleModulusSC;

//----------------------------------------------------------------------------
// F U N C T I O N 
//----------------------------------------------------------------------------
void GCItemListSend(int aIndex);
void JGPGetCharList(BYTE *lpRecv);
void JGCharacterCreateRequest(LPSDHP_CREATECHARRESULT lpMsg);
void JGCharDelRequest(LPSDHP_CHARDELETERESULT lpMsg);
void JGGetCharacterInfo(LPSDHP_DBCHAR_INFORESULT lpMsg);
void DataServerLoginResult(LPSDHP_RESULT lpMsg);
void GDCharCloseRecv(LPSDHP_USERCLOSE lpMsg);


void TestDSSend();


void GDGuildMemberDelResult(LPSDHP_GUILDMEMBERDEL_RESULT lpMsg);
void GDGuildMemberAddResult(LPSDHP_GUILDMEMBERADD_RESULT lpMsg);
void GDGuildDestroyRecv(LPSDHP_DEFAULT_RESULT lpMsg);
void GDGuildCreateRecv(LPSDHP_GUILDCREATE_RESULT lpMsg);
void DGGuildMemberInfo(LPSDHP_GUILDMEMBER_INFO lpMsg);
void GDGuildDestroyRecv(LPSDHP_GUILDDESTROY_RESULT lpMsg);
void DGGuildList(LPSDHP_GUILDCREATED lpMsg);
void DGGuildMasterListRecv(LPBYTE lpData);
void GDGuildScoreUpdateRecv(LPSDHP_GUILDSCOREUPDATE lpMsg);
void DGGuildNoticeRecv(LPSDHP_GUILDNOTICE lpMsg);
void ItemSerialCreateRecv(LPSDHP_ITEMCREATERECV lpMsg);
void GDSetWarehouseList(int aIndex);
void DGGetWarehouseList(LPSDHP_GETWAREHOUSEDB_SAVE lpMsg);
void GDGetWarehouseNoItem(LPSDHP_GETWAREHOUSEDB_RESULT lpMsg);

//----------------------------------------------------------------------------
void DataServerProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen)
{
	switch( protoNum )
	{
	case 0x00 :
		DataServerLoginResult((LPSDHP_RESULT)aRecv);
		break;
	case 0x01 : // 캐릭터 리스트 요청 결과
		JGPGetCharList(aRecv);
		break;
	// 0.96.40: o 0x02 (GDCharCloseRecv) saiu do despacho (0x0040E7A0).
	case 0x04 :	// 캐릭터 만들기 요청 결과
		JGCharacterCreateRequest((LPSDHP_CREATECHARRESULT)aRecv);
		break;
	case 0x05 : // 캐릭터 삭제 결과
		JGCharDelRequest((LPSDHP_CHARDELETERESULT)aRecv);
		break;
	case 0x06 :	// 캐릭터 정보를 달라고 한 요청 결과
		JGGetCharacterInfo((LPSDHP_DBCHAR_INFORESULT)aRecv);
		break;
	case 0x08 :	// 창고 아이템 리스트를 얻는다.
		DGGetWarehouseList((LPSDHP_GETWAREHOUSEDB_SAVE)aRecv);
		break;
	case 0x10 :	
		GDGetWarehouseNoItem((LPSDHP_GETWAREHOUSEDB_RESULT)aRecv);
		break;
	case 0x30 :
		GDGuildCreateRecv((LPSDHP_GUILDCREATE_RESULT)aRecv);
		break;
	case 0x31 :
		GDGuildDestroyRecv((LPSDHP_GUILDDESTROY_RESULT)aRecv);
		break;
	case 0x32 :
		GDGuildMemberAddResult((LPSDHP_GUILDMEMBERADD_RESULT)aRecv);
		break;
	case 0x33 :
		GDGuildMemberDelResult((LPSDHP_GUILDMEMBERDEL_RESULT)aRecv);
		break;
	case 0x35 :	// 게임에 접속한 캐릭터의 길드 정보를 받음
		DGGuildMemberInfo((LPSDHP_GUILDMEMBER_INFO)aRecv);
		break;
	case 0x36 :
		DGGuildMasterListRecv(aRecv);
		break;
	case 0x37 :	// 길드 스코어가 업데이트 되었다.
		GDGuildScoreUpdateRecv((LPSDHP_GUILDSCOREUPDATE)aRecv);
		break;
	case 0x38 :
		DGGuildNoticeRecv((LPSDHP_GUILDNOTICE)aRecv);
		break;
	case 0x40 :
		DGGuildList((LPSDHP_GUILDCREATED)aRecv);
		break;
	case 0x41 :	// 0.96.40: guild list progress (T45)
		DGGuildListState(aRecv);
		break;
	case 0x52 :
		ItemSerialCreateRecv((LPSDHP_ITEMCREATERECV)aRecv);
		break;
	case 0x60 :	// 0.96.40: teclas de skill (T27)
		DGOptionDataRecv(aRecv);
		break;
	case 0xCF :	// 0.96.40: server transfer result (T53)
		DGMoveOtherServer(aRecv);
		break;
	case 0xFF :
		{
		LPPMSG_TEST	pMsg = (LPPMSG_TEST)aRecv;
		LogAddC(LOGC_RED,"error-L2DataServer RECV : %d (%d)", aLen, pMsg->count);
		//TestDSSend();
		}
		break;

	}	
}

int	count=0;

void TestDSSend()
{
	PMSG_TEST	pMsg;
	int			size;
	
	size = sizeof( PMSG_TEST );
	pMsg.h.c			= 0xC2;
	pMsg.h.headcode		= 0xFF;
	pMsg.h.sizeH			= HIBYTE(size);
	pMsg.h.sizeL			= LOBYTE(size);
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);	
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);	LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	wsprintf(pMsg.testbuf,"%d", count);LogAdd("%s",pMsg.testbuf);
	cDBSMng.Send((char*)&pMsg, size); count++;
	/*
	cDBSMng.Send((char*)&pMsg, size);
	cDBSMng.Send((char*)&pMsg, size);
	cDBSMng.Send((char*)&pMsg, size);
	cDBSMng.Send((char*)&pMsg, size);
	cDBSMng.Send((char*)&pMsg, size);
	cDBSMng.Send((char*)&pMsg, size);
	*/
	//cDBSMng.Send((char*)&pMsg, size);
	//cDBSMng.Send((char*)&pMsg, size);
	//cDBSMng.Send((char*)&pMsg, size);

	LogAdd("Test Data Send");
}

//----------------------------------------------------------------------------
// [0x00] 인증서버에 접속할때 이 프로그램의 정보를 보낸다.
//----------------------------------------------------------------------------
void DataServerLogin(int server)
{
	SDHP_SERVERINFO	   pInfo;

	pInfo.h.c		 = PMHC_BYTE;
	pInfo.h.size	 = sizeof(pInfo);
	pInfo.h.headcode = 0x00;
	pInfo.Port		 = GameServerPort;
	pInfo.Type		 = ST_GAMESERVER;
	pInfo.ServerCode = gGameServerCode;
	strcpy( pInfo.ServerName, szServerName);

	cDBSMng.Send(server, (char*)&pInfo, pInfo.h.size);
}


//----------------------------------------------------------------------------
// [0x02] 유저 게임 종료.. 길드 삭제
//----------------------------------------------------------------------------
void GDCharClose(char *GuildName, char *Name)
{
	SDHP_USERCLOSE	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.size		= sizeof(pMsg);
	pMsg.h.headcode = 0x02;
	
	memcpy( pMsg.CharName, Name, MAX_IDSTRING);
	memcpy( pMsg.GuildName, GuildName, MAX_GUILDNAMESTRING);	
	
	// 0.96.40 (0x0042B667): the guild protocol goes to ExDB (wsExDbCli, 0x06B9E0C0)
	wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// [0x02] 유저가 게임을 종료했다. 길드 삭제 해야 한다.
//----------------------------------------------------------------------------
void GDCharCloseRecv(LPSDHP_USERCLOSE lpMsg)
{
	char szName[MAX_IDSTRING+1];
	char szGuildName[MAX_GUILDNAMESTRING+1];

	memset(szName, 0, MAX_IDSTRING+1);
	memset(szGuildName, 0, MAX_GUILDNAMESTRING+1);

	memcpy(szName, lpMsg->CharName, MAX_IDSTRING);
	memcpy(szGuildName, lpMsg->GuildName, MAX_GUILDNAMESTRING);

	//cDBSMng.Send((char*)&pMsg, pMsg.h.size);
	Guild.CloseMember(szGuildName, szName);
}

//----------------------------------------------------------------------------
// [0x00] 데이터 서버에 접속후 결과
//----------------------------------------------------------------------------
void DataServerLoginResult(LPSDHP_RESULT lpMsg)
{
	if( lpMsg->Result == FALSE )
	{
		MsgBox(lMsg.Get(466));
	}
	else
	{
		//gItemNumberCount = lpMsg->ItemCount;
		//LogAdd("아이템 번호 설정 : %d", gItemNumberCount);
		DataServerConnected = 1;
		gServerReady++;
		SendMessage(ghWnd, WM_ASS_CREATEGAMESERVER, 0, 0);
	}
}

//----------------------------------------------------------------------------
// 0.96.40: layout measured in the binary (JGGetCharacterInfo 0x00410BA0, gObjSetCharacter 0x0045C370,
// GJSetCharacterInfo 0x00411200)
static_assert(sizeof(PMSG_CHARMAPJOINRESULT) == 0x44, "PMSG_CHARMAPJOINRESULT");
static_assert(offsetof(PMSG_CHARMAPJOINRESULT, Life32) == 0x34, "PMSG_CHARMAPJOINRESULT::Life32");
static_assert(offsetof(PMSG_CHARMAPJOINRESULT, Money) == 0x28, "PMSG_CHARMAPJOINRESULT::Money");
static_assert(offsetof(SDHP_DBCHAR_INFORESULT, Class) == 0x1D, "SDHP_DBCHAR_INFORESULT::Class");
static_assert(offsetof(SDHP_DBCHAR_INFORESULT, dbMagicList) == 0x338, "SDHP_DBCHAR_INFORESULT::dbMagicList");
static_assert(offsetof(SDHP_DBCHAR_INFORESULT, MapNumber) == 0x374, "SDHP_DBCHAR_INFORESULT::MapNumber");
static_assert(offsetof(SDHP_DBCHAR_INFORESULT, CtlCode) == 0x384, "SDHP_DBCHAR_INFORESULT::CtlCode");
static_assert(offsetof(SDHP_DBCHAR_INFORESULT, dbQuest) == 0x387, "SDHP_DBCHAR_INFORESULT::dbQuest");
static_assert(sizeof(SDHP_DBCHAR_INFOSAVE) == 0x3BC, "SDHP_DBCHAR_INFOSAVE");
static_assert(offsetof(SDHP_DBCHAR_INFOSAVE, Life32) == 0x3AC, "SDHP_DBCHAR_INFOSAVE::Life32");
static_assert(offsetof(SDHP_DBCHAR_INFORESULT, Life32) == 0x3BC, "SDHP_DBCHAR_INFORESULT::Life32");
static_assert(offsetof(SDHP_DBCHAR_INFOSAVE, dbQuest) == 0x378, "SDHP_DBCHAR_INFOSAVE::dbQuest");
static_assert(sizeof(SDHP_SKILLKEYDATA) == 0x1C, "SDHP_SKILLKEYDATA");
static_assert(offsetof(SDHP_SKILLKEYDATA_SEND, GameOption) == 0x1C, "SDHP_SKILLKEYDATA_SEND::GameOption");
static_assert(sizeof(PMSG_SKILLKEY) == 0x13, "PMSG_SKILLKEY");

// 0.96.40: layout measured in the binary (JGPGetCharList 0x0040F6C0)
static_assert(sizeof(SDHP_CHARLISTCOUNT) == 0x18, "SDHP_CHARLISTCOUNT");
static_assert(sizeof(SDHP_CHARLIST) == 0x36, "SDHP_CHARLIST");
static_assert(offsetof(SDHP_CHARLIST, DbVersion) == 0x34, "SDHP_CHARLIST::DbVersion");
static_assert(sizeof(PMSG_CHARLIST) == 0x1A, "PMSG_CHARLIST");
static_assert(sizeof(PMSG_CHARCREATERESULT) == 0x28, "PMSG_CHARCREATERESULT");
static_assert(offsetof(SDHP_CREATECHARRESULT, Equipment) == 0x1C, "SDHP_CREATECHARRESULT::Equipment");

//----------------------------------------------------------------------------
// [0x01] 캐릭터 리스트를 게임서버로 부터 얻는다.
//----------------------------------------------------------------------------
void JGPGetCharList(BYTE *lpRecv)
{
	LPSDHP_CHARLISTCOUNT	lpCount = (LPSDHP_CHARLISTCOUNT)lpRecv;
	LPSDHP_CHARLIST			lpCL;
	
	char szId[MAX_IDSTRING+1];
	BYTE sendbuf[256];
	int  lOfs=0;
	int  lsOfs=sizeof(SDHP_CHARLISTCOUNT);
	int  aIndex = lpCount->Number;
	BYTE index;
	
	PMSG_CHARLISTCOUNT	pCLCount;
	PMSG_CHARLIST		pCList;

	pCLCount.h.c        = PMHC_BYTE;
	pCLCount.h.headcode = 0xF3;
	pCLCount.subcode    = 0x00;
	pCLCount.Count      = lpCount->Count;

	szId[MAX_IDSTRING] = '\0';
	memcpy(szId, lpCount->AccountId, MAX_IDSTRING);
	if( gObjIsAccontConnect(aIndex, szId) == FALSE )
	{
		LogAddC(LOGC_RED, lMsg.Get(421),gObj[aIndex].AccountID, szId);
		CloseClient ( aIndex );
		return;
	}

	gObj[aIndex].Magumsa = lpCount->Magumsa;

	memset( sendbuf, 0, 256);
	lOfs += sizeof(pCLCount);
	if( pCLCount.Count > 0 )
	{
		for( int n=0; n<pCLCount.Count; n++)
		{
			lpCL = (LPSDHP_CHARLIST)(lpRecv+lsOfs);
			pCList.Index = lpCL->Index;
			pCList.Level = lpCL->Level;
			pCList.CtlCode = lpCL->CtlCode;
			if( gObj[aIndex].m_cAccountItemBlock )
			{
				pCList.CtlCode |= 0x10;
			}
			memcpy(pCList.Name, lpCL->Name, MAX_IDSTRING);
			pCList.CharSet[0] = (((lpCL->Class>>4)&0x07)<<5) | ((lpCL->Class&0x01)<<4);
			pCList.CharSet[9] = 0;

			int levelindex;

			if( lpCL->DbVersion == 0 )
			{	// old format: 2 bytes per piece, type with 16 per group
				pCList.CharSet[1] = (BYTE)(((lpCL->dbInventory[0]>>4)<<5) + (lpCL->dbInventory[0]&0x0F));
				pCList.CharSet[2] = (BYTE)(((lpCL->dbInventory[2]>>4)<<5) + (lpCL->dbInventory[2]&0x0F));

				if( lpCL->dbInventory[4] == 0xFF )
					index = 0xF0;
				else index = lpCL->dbInventory[4]<<4;
				if( lpCL->dbInventory[6] == 0xFF )
					index |= 0x0F;
				else index |= (lpCL->dbInventory[6]&0x0F);
				pCList.CharSet[3] = index;

				if( lpCL->dbInventory[8] == 0xFF )
					index = 0xF0;
				else index = lpCL->dbInventory[8]<<4;
				if( lpCL->dbInventory[10] == 0xFF )
					index |= 0x0F;
				else index |= (lpCL->dbInventory[10]&0x0F);
				pCList.CharSet[4] = index;

				if( lpCL->dbInventory[12] == 0xFF )
					index = 0xF0;
				else index = lpCL->dbInventory[12]<<4;
#if CHARSET_ASA_SPIDERMU
				// Wing in the format of the distribution's main.exe 0.97d (define.h), also in the old format
				// (newly created character): v = wing index (type & 0x0F), 8 = no wing
				int vOld = (lpCL->dbInventory[14] == 0xFF) ? 8 : (lpCL->dbInventory[14]&0x0F);
				index |= ((vOld >> 3) & 0x03) << 2;	// CharSet[5], bits 2-3
#else
				if( lpCL->dbInventory[14] == 0xFF )
					index |= 0x0C;
				else index |= (lpCL->dbInventory[14]&0x03)<<2;
#endif
				if( lpCL->dbInventory[16] == 0xFF )
					index |= 0x03;
				else index |= (lpCL->dbInventory[16]&0x03);
				pCList.CharSet[5] = index;

				if( lpCL->dbInventory[4]  == 0xFF ) pCList.CharSet[9]  = 0x80;
				if( lpCL->dbInventory[6]  == 0xFF ) pCList.CharSet[9] |= 0x40;
				if( lpCL->dbInventory[8]  == 0xFF ) pCList.CharSet[9] |= 0x20;
				if( lpCL->dbInventory[10] == 0xFF ) pCList.CharSet[9] |= 0x10;
				if( lpCL->dbInventory[12] == 0xFF ) pCList.CharSet[9] |= 0x08;
#if CHARSET_ASA_SPIDERMU
				pCList.CharSet[9] |= vOld & 0x07;		// CharSet[9], bits 0-2
#endif

				levelindex  = ( (int)LevelSmallConvert((lpCL->dbInventory[1]>>3)&0xF));
				levelindex |= ( (int)LevelSmallConvert((lpCL->dbInventory[3]>>3)&0xF)<<3);
				levelindex |= ( (int)LevelSmallConvert((lpCL->dbInventory[5]>>3)&0xF)<<6);
				levelindex |= ( (int)LevelSmallConvert((lpCL->dbInventory[7]>>3)&0xF)<<9);
				levelindex |= ( (int)LevelSmallConvert((lpCL->dbInventory[9]>>3)&0xF)<<12);
				levelindex |= ( (int)LevelSmallConvert((lpCL->dbInventory[11]>>3)&0xF)<<15);
				levelindex |= ( (int)LevelSmallConvert((lpCL->dbInventory[13]>>3)&0xF)<<18);

				pCList.CharSet[6] = (BYTE)((levelindex>>16)&255);
				pCList.CharSet[7] = (BYTE)((levelindex>> 8)&255);
				pCList.CharSet[8] = (BYTE)((levelindex    )&255);
				pCList.CharSet[10] = 0;
			}
			else
			{	// 3 bytes per piece: [0] type, [1] level and options, [2] byte 7 of the item (bit 0x80 with type 0xFF = empty)
				LPBYTE dbI = lpCL->dbInventory;
				WORD helmet, armor;
				BYTE pants, gloves, boots, wing, helper;

				pCList.CharSet[1] = dbI[0];
				pCList.CharSet[2] = dbI[3];

				if( dbI[6]  == 0xFF && (dbI[8] &0x80) == 0x80 ) helmet = 0xFFFF;
				else helmet = dbI[6]&0x1F;
				if( dbI[9]  == 0xFF && (dbI[11]&0x80) == 0x80 ) armor = 0xFFFF;
				else armor = dbI[9]&0x1F;
				if( dbI[12] == 0xFF && (dbI[14]&0x80) == 0x80 ) pants = 0x1F;
				else pants = dbI[12]&0x1F;
				if( dbI[15] == 0xFF && (dbI[17]&0x80) == 0x80 ) gloves = 0x1F;
				else gloves = dbI[15]&0x1F;
				if( dbI[18] == 0xFF && (dbI[20]&0x80) == 0x80 ) boots = 0x1F;
				else boots = dbI[18]&0x1F;
				if( dbI[21] == 0xFF && (dbI[23]&0x80) == 0x80 ) wing = 0x1F;
				else wing = dbI[21]&0x1F;
				if( dbI[24] == 0xFF && (dbI[26]&0x80) == 0x80 ) helper = 0x1F;
				else helper = dbI[24]&0x1F;

				pCList.CharSet[3] = (BYTE)(((helmet&0x0F)<<4) + (armor&0x0F));
				pCList.CharSet[4] = (BYTE)((pants<<4) + (gloves&0x0F));

				index = boots<<4;
#if CHARSET_ASA_SPIDERMU
				// Wing in the format of the distribution's main.exe 0.97d (define.h): v = wing, 8 = no wing
				int v = (wing == 0x1F) ? 8 : wing;
				index |= ((v >> 3) & 0x03) << 2;	// CharSet[5], bits 2-3
#else
				if( wing == 0x1F )
					index |= 0x0C;
				else index |= (wing&0x03)<<2;
#endif
				if( helper == 0x1F )
					index |= 0x03;
				else index |= (helper&0x03);
				pCList.CharSet[5] = index;

				levelindex = 0;
				if( pCList.CharSet[1] != 0xFF )
					levelindex  = ( (int)LevelSmallConvert((dbI[1]>>3)&0xF));
				if( pCList.CharSet[2] != 0xFF )
					levelindex |= ( (int)LevelSmallConvert((dbI[4]>>3)&0xF)<<3);
				if( helmet < 0x1F )
					levelindex |= ( (int)LevelSmallConvert((dbI[7]>>3)&0xF)<<6);
				if( armor < 0x1F )
					levelindex |= ( (int)LevelSmallConvert((dbI[10]>>3)&0xF)<<9);
				if( pants < 0x1F )
					levelindex |= ( (int)LevelSmallConvert((dbI[13]>>3)&0xF)<<12);
				if( gloves < 0x1F )
					levelindex |= ( (int)LevelSmallConvert((dbI[16]>>3)&0xF)<<15);
				if( boots < 0x1F )
					levelindex |= ( (int)LevelSmallConvert((dbI[19]>>3)&0xF)<<18);

				pCList.CharSet[6] = (BYTE)((levelindex>>16)&255);
				pCList.CharSet[7] = (BYTE)((levelindex>> 8)&255);
				pCList.CharSet[8] = (BYTE)((levelindex    )&255);

				// 5th bit of the type of each piece (32 per group)
				if( helmet > 0x0F ) pCList.CharSet[9]  = 0x80;
				if( armor  > 0x0F ) pCList.CharSet[9] |= 0x40;
				if( pants  > 0x0F ) pCList.CharSet[9] |= 0x20;
				if( gloves > 0x0F ) pCList.CharSet[9] |= 0x10;
				if( boots  > 0x0F ) pCList.CharSet[9] |= 0x08;

#if CHARSET_ASA_SPIDERMU
				pCList.CharSet[9] |= v & 0x07;		// CharSet[9], bits 0-2
#else
				// 2nd generation wings (indices 3 to 6)
				if( wing > 2 && wing < 7 )
				{
					pCList.CharSet[5] |= 0x0C;
					pCList.CharSet[9] |= (wing-2)&0x07;
				}
#endif

				pCList.CharSet[10] = 0;
				if( (helper&0x03) != 0 && helper != 0x1F )
				{
					pCList.CharSet[10] = 1;
				}
#if CHARLIST_EXCELLENT
				// Excellent pieces (define.h): the bits of gObjMakePreviewCharSet, which the binary does not
				// send in the list. dbI[n*3+2] is byte 7 of the item, with the excellent options in 0x3F.
				if( helmet < 0x1F && (dbI[8] &0x3F) ) pCList.CharSet[10] |= 0x80;
				if( armor  < 0x1F && (dbI[11]&0x3F) ) pCList.CharSet[10] |= 0x40;
				if( pants  < 0x1F && (dbI[14]&0x3F) ) pCList.CharSet[10] |= 0x20;
				if( gloves < 0x1F && (dbI[17]&0x3F) ) pCList.CharSet[10] |= 0x10;
				if( boots  < 0x1F && (dbI[20]&0x3F) ) pCList.CharSet[10] |= 0x08;
				if( pCList.CharSet[1] != 0xFF && (dbI[2]&0x3F) ) pCList.CharSet[10] |= 0x04;
				if( pCList.CharSet[2] != 0xFF && (dbI[5]&0x3F) ) pCList.CharSet[10] |= 0x02;
#endif
			}

			memcpy(sendbuf+lOfs, (char*)&pCList, sizeof(PMSG_CHARLIST));
			lsOfs += sizeof(SDHP_CHARLIST);
			lOfs  += sizeof(PMSG_CHARLIST);
		}
	}
	pCLCount.h.size = lOfs;
	memcpy(sendbuf, (char*)&pCLCount, sizeof(PMSG_CHARLISTCOUNT));
	DataSend(aIndex, sendbuf, lOfs);
	// 0.96.40 (0x0040F6C0): ends at the send; the 0.78.02 "event server" notice was removed.
}


//----------------------------------------------------------------------------
// [0xF3][0x00] 유저가 캐릭터 리스트를 달라고 요청하면
// [0x02] 데이터 서버에 계정으로 캐릭터 리스트를 요청한다.
//----------------------------------------------------------------------------
void DataServerGetCharListRequest(short aIndex)
{
	SDHP_GETCHARLIST	pMsg;
	char TempId[MAX_IDSTRING+1];
	char *AccountId;
	
	memset(TempId, 0, MAX_IDSTRING+1);
	
	AccountId = gObjGetAccountId(aIndex);
	if( AccountId == NULL )
	{
		LogAdd( lMsg.Get(422), __FILE__, __LINE__);
		CloseClient ( aIndex );
		return;
	}
	if( strlen(AccountId) < 1 ) 
	{
		LogAdd(lMsg.Get(423), __FILE__, __LINE__);
		CloseClient ( aIndex );
		return;
	}
	strcpy(TempId, AccountId);

	pMsg.h.c        = PMHC_BYTE;
	pMsg.h.size     = sizeof( pMsg );
	pMsg.h.headcode = 0x01;
	pMsg.Number     = aIndex;
	memcpy(pMsg.Id, TempId, MAX_IDSTRING);

	cDBSMng.Send((char*)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// [0x04] 캐릭터 생성 결과를 받는다.
//----------------------------------------------------------------------------
void JGCharacterCreateRequest(LPSDHP_CREATECHARRESULT lpMsg)
{	
	PMSG_CHARCREATERESULT	pResult;
	
	char szAccountId[MAX_IDSTRING+1];
	
	int	 aIndex = lpMsg->Number;	
	
	szAccountId[MAX_IDSTRING] = '\0';
	
	memcpy(szAccountId, lpMsg->AccountId, MAX_IDSTRING);
	if( gObjIsAccontConnect(aIndex, szAccountId) == FALSE )
	{
		LogAddC(LOGC_RED, lMsg.Get(424),szAccountId);
		CloseClient ( aIndex );
		return;
	}

	pResult.h.c        = PMHC_BYTE;
	pResult.h.size     = sizeof( pResult );
	pResult.h.headcode = 0xF3;
	pResult.subcode    = 0x01;
	pResult.Result     = lpMsg->Result;
	pResult.pos        = lpMsg->Pos;
	memcpy(pResult.Name, lpMsg->Name, MAX_IDSTRING);
	
	if( pResult.Result == 0x01 ) // 성공이면 장비 착용
	{
		memcpy(pResult.Equipment, lpMsg->Equipment, 24);
	}

	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
}

void JGCharacterCreateFailSend(int aIndex, char *id)
{	
	PMSG_CHARCREATERESULT	pResult;
	
	pResult.h.c        = PMHC_BYTE;
	pResult.h.size     = sizeof( pResult );
	pResult.h.headcode = 0xF3;
	pResult.subcode    = 0x01;
	pResult.Result     = 0x00;
	pResult.pos        = 0x00;
	memcpy(pResult.Name, id, MAX_IDSTRING);

	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
}

//----------------------------------------------------------------------------
// [0x05] 캐릭터 삭제 결과를 받는다.
//----------------------------------------------------------------------------
void JGCharDelRequest(LPSDHP_CHARDELETERESULT lpMsg)
{
	PMSG_RESULT pResult;

	char szAccountId[MAX_IDSTRING+1];
	int	 aIndex = lpMsg->Number;	
	
	szAccountId[MAX_IDSTRING] = '\0';
	
	memcpy(szAccountId, lpMsg->AccountID, MAX_IDSTRING);
	if( gObjIsAccontConnect(aIndex, szAccountId) == FALSE )
	{
		LogAddC(LOGC_RED, lMsg.Get(425), szAccountId);
		CloseClient ( aIndex );
		return;
	}

	pResult.h.c        = PMHC_BYTE;
	pResult.h.size     = sizeof( pResult );
	pResult.h.headcode = 0xF3;
	pResult.subcode    = 0x02;
	pResult.result	   = lpMsg->Result;

	DataSend(lpMsg->Number, (LPBYTE)&pResult, pResult.h.size);
}

//----------------------------------------------------------------------------
// [0x06] 한 캐릭터의 모든 정보를 얻는다.
//----------------------------------------------------------------------------
void JGGetCharacterInfo(LPSDHP_DBCHAR_INFORESULT lpMsg)
{
	PMSG_CHARMAPJOINRESULT	pjMsg;
		
	char szAccountId[MAX_IDSTRING+1];
	char szName[MAX_IDSTRING+1];

	int	 aIndex = lpMsg->Number;	
	
	szAccountId[MAX_IDSTRING] = '\0';
	memcpy(szAccountId, lpMsg->AccountID, MAX_IDSTRING);
	if( gObjIsAccontConnect(aIndex, szAccountId) == FALSE )
	{
		LogAddC(LOGC_RED, lMsg.Get(426), szAccountId);
		CloseClient ( aIndex );
		return;
	}
	szName[MAX_IDSTRING] = '\0';
	memcpy(szName, lpMsg->Name, MAX_IDSTRING);
	if( lpMsg->result == 0x00 )
	{
		LogAddC(LOGC_RED, lMsg.Get(427), szName, gObj[aIndex].AccountID);
		CloseClient ( aIndex );
		return;
	}
	// 0.96.40 (0x00410BA0): blocked character does not enter
	if( (lpMsg->CtlCode&0x01) == 0x01 )
	{
		LogAddC(LOGC_RED, "error-L1 : Load Block Character infomation", szName, gObj[aIndex].AccountID);
		CloseClient ( aIndex );
		return;
	}
	// 세팅한다.
	if( gObjSetCharacter((LPBYTE)lpMsg, aIndex) == FALSE) 
	{
		LogAddC(LOGC_RED, lMsg.Get(428), szName);
		CloseClient ( aIndex );
		return;
	}

	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];
	if( gObj[aIndex].m_Index != aIndex )
	{
		LogAddC(LOGC_RED, lMsg.Get(429), __FILE__, __LINE__);
		CloseClient ( aIndex );
		return;
	}
	pjMsg.h.c			= PMHCE_BYTE;
	pjMsg.h.headcode	= 0xF3;
	pjMsg.h.size		= sizeof(pjMsg);
	pjMsg.subcode		= 0x03;
	pjMsg.MapX			= (BYTE)lpObj->X;
	pjMsg.MapY			= (BYTE)lpObj->Y;
	pjMsg.MapNumber		= lpObj->MapNumber;
	pjMsg.Dir			= lpObj->Dir;
	pjMsg.Exp			= lpObj->Experience;
	pjMsg.NextExp		= lpObj->NextExp;
	pjMsg.LevelUpPoint	= lpObj->LevelUpPoint;
	pjMsg.Str			= lpObj->Strength;
	pjMsg.Dex			= lpObj->Dexterity;
	pjMsg.Vit			= lpObj->Vitality;	
	pjMsg.Energy		= lpObj->Energy;
	pjMsg.Money			= lpObj->Money;
	pjMsg.PkLevel		= lpObj->m_PK_Level;
	pjMsg.Life			= (WORD)(lpObj->Life);
	pjMsg.MaxLife		= (WORD)(lpObj->MaxLife+lpObj->AddLife);
	pjMsg.Mana			= (WORD)(lpObj->Mana);
	pjMsg.MaxMana		= (WORD)(lpObj->MaxMana+lpObj->AddMana);	// 0.96.40: with the AddMana
	pjMsg.CtlCode		= lpMsg->CtlCode;
	pjMsg.BP			= (WORD)lpObj->BP;		// 0.96.40
	pjMsg.MaxBP			= (WORD)lpObj->MaxBP;
	pjMsg.Life32		= (int)lpObj->Life;
	pjMsg.MaxLife32		= (int)(lpObj->MaxLife+lpObj->AddLife);
	pjMsg.Mana32		= (int)lpObj->Mana;
	pjMsg.MaxMana32		= (int)(lpObj->MaxMana+lpObj->AddMana);

	short AddPoint = 0, MaxAddPoint = 0;
	gObjGetStatPointState(lpObj->m_Index, AddPoint, MaxAddPoint);
	pjMsg.AddPoint		= AddPoint;
	pjMsg.MaxAddPoint	= MaxAddPoint;

	DataSend(aIndex, (LPBYTE)&pjMsg, pjMsg.h.size);
	GCItemListSend(aIndex);
	GCMagicListMultiSend( lpObj );
	DGGuildMemberInfoRequest(aIndex);	// 0.96.40
}

/*
void GCItemListSend(int aIndex)
{
	PMSG_INVENTORYLISTCOUNT	pMsgILC;
	PMSG_INVENTORYLIST		pMsgIL;
	BYTE					sendBuf[500];
	int						sOfs       = sizeof(pMsgILC);
	int						pMsgILSize = sizeof(pMsgIL);
	
	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];

	int itemcount=0;
	for( int n=0; n<MAX_INVENTORY; n++)
	{
		if( lpObj->pInventory[n].IsItem() == TRUE )
		{
			pMsgIL.Pos = n;
			ItemByteConvert( pMsgIL.ItemInfo, lpObj->pInventory[n] );
			memcpy(sendBuf+sOfs, (char*)&pMsgIL, pMsgILSize);
			itemcount++;
			sOfs += pMsgILSize;
		}
	}
	
	pMsgILC.h.c        = PMHC_WORD;
	pMsgILC.h.headcode = 0xF3;
	pMsgILC.subcode    = 0x10;
	pMsgILC.h.sizeH    = HIBYTE( sOfs );
	pMsgILC.h.sizeL    = LOBYTE( sOfs );
	pMsgILC.Count      = itemcount;
	memcpy( sendBuf, (char*)&pMsgILC, sizeof(pMsgILC));
	DataSend(aIndex, (LPBYTE)sendBuf, sOfs);
}
*/

void GCItemListSend(int aIndex)
{
	PMSG_INVENTORYLISTCOUNT	pMsgILC;
	PMSG_INVENTORYLIST		pMsgIL;
	BYTE					sendBuf[500];
	int						sOfs       = sizeof(pMsgILC);
	int						pMsgILSize = sizeof(pMsgIL);
	
	LPOBJECTSTRUCT	lpObj = &gObj[aIndex];

	int itemcount=0;
	for( int n=0; n<MAX_INVENTORY; n++)
	{
		if( lpObj->pInventory[n].IsItem() == TRUE )
		{
			pMsgIL.Pos = n;
			ItemByteConvert( pMsgIL.ItemInfo, lpObj->pInventory[n] );
			memcpy(sendBuf+sOfs, (char*)&pMsgIL, pMsgILSize);
			itemcount++;
			sOfs += pMsgILSize;
		}
	}
	
	pMsgILC.h.c        = 0xC4;
	pMsgILC.h.headcode = 0xF3;
	pMsgILC.subcode    = 0x10;
	pMsgILC.h.sizeH    = HIBYTE( sOfs );
	pMsgILC.h.sizeL    = LOBYTE( sOfs );
	pMsgILC.Count      = itemcount;
	memcpy( sendBuf, (char*)&pMsgILC, sizeof(pMsgILC));
	
	DataSend(aIndex, (LPBYTE)sendBuf, sOfs);
}


//----------------------------------------------------------------------------
// [0x07] 인증서버에 캐릭터 정보를 저장하라고 보냄
// 주의 할 것은 유저 정보를 사용하기 때문에 쓰레드를 정지하고 사용해야 한다.
//--------------------------------5--------------------------------------------
void GJSetCharacterInfo(LPOBJECTSTRUCT lpObj, int aIndex)
{
	SDHP_DBCHAR_INFOSAVE	pCSave;
	
#if (DATANOSAVE == 1)
	return;
#endif

	// 0.96.40 (0x00411200): with the warehouse open, saves the warehouse first
	if( lpObj->m_IfState.use && lpObj->m_IfState.type == 6 && lpObj->m_IfState.state == 1 )
	{
		GDSetWarehouseList(aIndex);
	}

	pCSave.h.c			= PMHC_WORD;
	pCSave.h.headcode	= 0x07;
	pCSave.h.sizeH      = HIBYTE(sizeof( pCSave ));
	pCSave.h.sizeL      = LOBYTE(sizeof( pCSave ));
	
	pCSave.Name[MAX_IDSTRING] = '\0';
	memcpy(pCSave.Name,	lpObj->Name, MAX_IDSTRING);

	pCSave.Class		= (BYTE)lpObj->DbClass;
	pCSave.Level		= lpObj->Level;
	pCSave.LevelUpPoint = lpObj->LevelUpPoint;
	pCSave.Exp			= lpObj->Experience;
	pCSave.NextExp		= lpObj->NextExp;
	pCSave.Money		= lpObj->Money;
	pCSave.Str			= lpObj->Strength;
	pCSave.Dex			= lpObj->Dexterity;
	pCSave.Vit			= lpObj->Vitality;
	pCSave.Energy		= lpObj->Energy;
	pCSave.Life			= (WORD)(lpObj->Life*10);
	pCSave.MaxLife		= (WORD)(lpObj->MaxLife*10);
	pCSave.Mana			= (WORD)(lpObj->Mana*10);
	pCSave.MaxMana		= (WORD)(lpObj->MaxMana*10);
	pCSave.CharInfoSave	= 0;
	pCSave.Life32		= (int)(lpObj->Life*10);
	pCSave.MaxLife32	= (int)(lpObj->MaxLife*10);
	pCSave.Mana32		= (int)(lpObj->Mana*10);
	pCSave.MaxMana32	= (int)(lpObj->MaxMana*10);

	//ItemByteConvert7(pCSave.dbInventory, lpObj->pInventory, MAX_INVENTORY);
	ItemByteConvert10(pCSave.dbInventory, lpObj->pInventory, MAX_INVENTORY);
	MagicByteConvert(pCSave.dbMagicList, lpObj->Magic, MAX_MAGIC);

	pCSave.MapNumber	= lpObj->MapNumber;
	pCSave.MapX			= (BYTE)lpObj->X;
	pCSave.MapY			= (BYTE)lpObj->Y;
	pCSave.Dir			= lpObj->Dir;
	pCSave.PkCount		= lpObj->m_PK_Count;
	pCSave.PkLevel		= lpObj->m_PK_Level;
	pCSave.PkTime		= lpObj->m_PK_Time;
	memcpy(pCSave.dbQuest, lpObj->m_Quest, MAX_DBQUEST);	// 0.96.40


	if( cDBSMng.Send((char*)&pCSave, sizeof(pCSave)) == FALSE )
	{
		LogAddC(LOGC_RED, lMsg.Get(430), lpObj->Name);
		return;
	}
	gObjItemTextSave(lpObj);
	g_QuestInfo.QuestInfoSave(lpObj);	// 0.96.40 (0x0041149C)
}

// [0x08] 창고의 리스트를 달라고한다.
void GDGetWarehouseList(int aIndex, char *AccountID)
{

	if( strlen(AccountID) < 1 ) return;

	SDHP_GETWAREHOUSEDB		pMsg;
	
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x08;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.aIndex		= (short)aIndex;

	memcpy(pMsg.AccountID, AccountID, MAX_IDSTRING);
	cDBSMng.Send((char*)&pMsg, pMsg.h.size);
}

// [0x08] 창고 리스트를 받는다.
void DGGetWarehouseList(LPSDHP_GETWAREHOUSEDB_SAVE lpMsg)
{
	char	szId[MAX_IDSTRING+1];
	int		aIndex=0;
	PMSG_TALKRESULT		pResult;
	
	szId[MAX_IDSTRING] = '\0';
	memcpy(szId, lpMsg->AccountID, MAX_IDSTRING);
	aIndex = (int)lpMsg->aIndex;

	if( gObjIsAccontConnect(aIndex, szId) == FALSE )
	{
		LogAddC(LOGC_RED, lMsg.Get(431), szId, aIndex);
		return;
	}
	LPOBJECTSTRUCT	lpObj;

	lpObj = &gObj[aIndex];

	// 0.96.40 (0x004115E0). Loading is the inventory one (DbItemSetInByte), with the differences
	// marked below.
	int		itype;		// as it goes to CItem::Convert; -1 = do not load
	int		_type;		// always group*32+index, for the checks
	BYTE	OptionData;
	CItem	item;

	memset(gObj[aIndex].pWarehouseMap, 0xFF, MAX_WAREHOUSEITEMS);
	gObj[aIndex].WarehouseMoney = lpMsg->Money;
	gObj[aIndex].WarehousePW    = lpMsg->pw;

	int dbsize = MAX_ITEMDBBYTE_V00;
	if( lpMsg->DbVersion == 0x01 ) dbsize = MAX_ITEMDBBYTE;

	for( int n=0; n<MAX_WAREHOUSEITEMS; n++)
	{
		LPBYTE lpDb = &lpMsg->dbItems[n*dbsize];

		itype = lpDb[0];

		if( dbsize == MAX_ITEMDBBYTE )
		{
			if( (lpDb[7]>>7) != 0 ) itype += 256;
			_type = itype;
		}
		else
		{
			_type = (itype/16)*MAX_ITEM_INDEX+(itype%16);
		}

		gObj[aIndex].pWarehouse[n].Clear();

		// Here empty is just 0xFF in the type, without looking at byte 7
		if( lpDb[0] == 0xFF ) itype = -1;

		if( IsItem(_type) == FALSE ) itype = -1;

		if( _type == MAKE_ITEMNUM(14,17) || _type == MAKE_ITEMNUM(14,18) )
		{
			// 0x0041180D: the binary clears the wrong variable (the type of the checks, not the one of the
			// Convert), so the Eye and the Key without durability stay in the vault.
			if( lpDb[2] == 0 ) _type = -1;
		}
		if( _type == MAKE_ITEMNUM(14,19) )
		{
			if( lpDb[2] == 0xFF ) itype = -1;
		}

		if( itype != -1 )
		{
			item.m_Level = ((lpDb[1]>>3)&0xF);

			if( _type != MAKE_ITEMNUM(14,11) )
			{
				if( item.m_Level > 15 ) item.m_Level = 0;
			}

			OptionData = lpDb[1];
			item.m_Option1 = OptionData>>7;
			item.m_Option2 = (OptionData>>2)&0x1;
			item.m_Option3 = OptionData&0x3;

			if( dbsize == MAX_ITEMDBBYTE )
			{
				item.m_Option3 |= (lpDb[7]&0x40)>>4;
			}

			item.m_Durability = lpDb[2];

			if( lpMsg->DbVersion == 0x00 )
			{
				item.Convert(itype, item.m_Option1, item.m_Option2, item.m_Option3, 0, 0);
			}
			else
			{
				item.Convert(itype, item.m_Option1, item.m_Option2, item.m_Option3, lpDb[7]&0x3F, 1);
			}

			if( _type >= ITEM_POTION && _type <= ITEM_POTION+8 )
			{
				if( item.m_Durability == 0 ) item.m_Durability = 1;
				if( item.m_Durability > 3 )  item.m_Durability = 3;	// only the vault has this cap
			}
			else if( _type != MAKE_ITEMNUM(13,10) )
			{
				if( item.m_Durability > item.m_BaseDurability ) item.m_Durability = item.m_BaseDurability;
			}

			lpObj->pWarehouse[n].m_Option1 = item.m_Option1;
			lpObj->pWarehouse[n].m_Option2 = item.m_Option2;
			lpObj->pWarehouse[n].m_Option3 = item.m_Option3;
			WORD hiWord, loWord;

			hiWord = MAKEWORD(lpDb[4], lpDb[3]);
			loWord = MAKEWORD(lpDb[6], lpDb[5]);
			item.m_Number		= MAKELONG(loWord, hiWord);

			gObjWarehouseInsertItemPos(lpObj->m_Index, item, n, -1);
			gObjWarehouseItemSet(lpObj->m_Index, n, 0x01);
		}
	}
	pResult.h.c        = PMHCE_BYTE;
	pResult.h.headcode = 0x30;
	pResult.h.size     = sizeof( pResult );
	pResult.result     = 0x02;
	DataSend(lpObj->m_Index, (LPBYTE)&pResult, pResult.h.size);

	// 창고의 아이템을 보낸다.
	GCUserWarehouseSend(&gObj[aIndex]);

	// 0.96.40: warehouse lock state
	if( bCanWarehouseLock == TRUE )
	{
		if( gObj[aIndex].WarehousePW > 0 )
		{
			if( gObj[aIndex].WarehouseLock == 0 )	GCWarehouseStateSend(aIndex, 0x0C);
			else									GCWarehouseStateSend(aIndex, 0x01);
		}
		else GCWarehouseStateSend(aIndex, 0x00);
	}
	lpObj->LoadWareHouseInfo  = 1;
	lpObj->m_ReqWarehouseOpen = 0;
}

// 0x10 창고에 아이템이 없다.
void GDGetWarehouseNoItem(LPSDHP_GETWAREHOUSEDB_RESULT lpMsg)
{
	char szId[MAX_IDSTRING+1];
	int  aIndex=lpMsg->aIndex;

	PMSG_TALKRESULT		pResult;

	szId[MAX_IDSTRING] = '\0';
	memcpy(szId, lpMsg->AccountID, MAX_IDSTRING);
	if( gObjIsAccontConnect(aIndex, szId) == FALSE )
	{
		LogAddC(LOGC_RED, lMsg.Get(431), szId, aIndex);
		return;
	}
	LPOBJECTSTRUCT	lpObj;

	lpObj = &gObj[aIndex];
	if( lpObj->m_IfState.type == I_WAREHOUSE )
	{
		if( lpObj->m_IfState.state == 0 )
		{
			lpObj->m_IfState.state	= 1;
			lpObj->WarehouseSave	= TRUE;

			pResult.h.c        = PMHCE_BYTE;
			pResult.h.headcode = 0x30;
			pResult.h.size     = sizeof( pResult );
			pResult.result     = 0x02;
			DataSend(lpObj->m_Index, (LPBYTE)&pResult, pResult.h.size);
			LogAddC(LOGC_RED, lMsg.Get(432), lpObj->Name);
		}
	}
	// 0.96.40 (0x00411DB0)
	lpObj->LoadWareHouseInfo  = 1;
	lpObj->m_ReqWarehouseOpen = 0;
}

void GDSetWarehouseList(int aIndex)
{
	SDHP_GETWAREHOUSEDB_SAVE	pMsg;

#if (DATANOSAVE == 1)
	return;
#endif
	// 0.96.40 (0x00411F40): does not save a vault that was not loaded
	if( gObj[aIndex].LoadWareHouseInfo == 0 )
	{
		LogAdd("[%s][%s] WareHouse Save Fail : Not Open", gObj[aIndex].AccountID, gObj[aIndex].Name);
		return;
	}
	memcpy(pMsg.AccountID, gObj[aIndex].AccountID, MAX_IDSTRING);
	pMsg.aIndex		= aIndex;
	pMsg.h.c		= PMHC_WORD;
	pMsg.h.headcode = 0x09;
	pMsg.h.sizeH    = HIBYTE( sizeof( pMsg ) );
	pMsg.h.sizeL    = LOBYTE( sizeof( pMsg ) );
	pMsg.Money      = gObj[aIndex].WarehouseMoney;
	
	pMsg.pw         = gObj[aIndex].WarehousePW;		// 0.96.40; DbVersion is not filled
	ItemByteConvert10(pMsg.dbItems, gObj[aIndex].pWarehouse, MAX_WAREHOUSEITEMS);
	
	//wsDataCli.DataSend((char*)&pMsg, sizeof( pMsg ));
	cDBSMng.Send((char*)&pMsg, sizeof( pMsg ));

	gObjWarehouseTextSave(&gObj[aIndex]);
}

// 0x11 아이템을 DB에 저장시킨다.
void GDUserItemSave(LPOBJECTSTRUCT lpObj)
{
#if (DATANOSAVE == 1)
	return;
#endif

	SDHP_DBCHAR_ITEMSAVE	pMsg;

	pMsg.h.c		= PMHC_WORD;
	pMsg.h.headcode = 0x11;
	pMsg.h.sizeH    = HIBYTE( sizeof( pMsg ) );
	pMsg.h.sizeL    = LOBYTE( sizeof( pMsg ) );
	memcpy(pMsg.Name, lpObj->Name, MAX_IDSTRING);
	//ItemByteConvert7(pMsg.dbInventory, lpObj->pInventory, MAX_INVENTORY);
	ItemByteConvert10(pMsg.dbInventory, lpObj->pInventory, MAX_INVENTORY);
	//wsDataCli.DataSend((char*)&pMsg, sizeof( pMsg ));
	cDBSMng.Send((char*)&pMsg, sizeof( pMsg ));
}

// 0x12 창고의 돈을 저장시킨다.
void GDSetWarehouseMoney(int aIndex)
{
#if (DATANOSAVE == 1)
	return;
#endif

	SDHP_WAREHOUSEMONEY_SAVE	pMsg;
	
	memcpy(pMsg.AccountID, gObj[aIndex].AccountID, MAX_IDSTRING);
	pMsg.aIndex		= aIndex;
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x12;
	pMsg.h.size     = sizeof( pMsg );
	pMsg.Money      = gObj[aIndex].WarehouseMoney;
	
	cDBSMng.Send((char*)&pMsg, sizeof( pMsg ));
}


//----------------------------------------------------------------------------
// [0x20] 게임서버의 정보를 보낸다.
void GDGameServerInfoSave()
{
	/*SDHP_GAMESERVERINFO	pMsg;
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x20;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.ItemCount	= gItemNumberCount;
	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
	LogAdd("아이템 번호 저장 : %d", gItemNumberCount);
	*/
}

//----------------------------------------------------------------------------
// [0x30] 길드를 생성요청
//----------------------------------------------------------------------------
void GDGuildCreateSend(int aIndex, char* Name, char * Master, LPBYTE Mark)	// 0x0042B570
{
	SDHP_GUILDCREATE pMsg;

	pMsg.h.c			= PMHC_BYTE;
	pMsg.h.headcode		= 0x30;
	pMsg.h.size			= sizeof(pMsg);

	memcpy(pMsg.Mark, Mark, 32);
	
	pMsg.Master[MAX_IDSTRING] = '\0';
	pMsg.GuildName[MAX_GUILDNAMESTRING] = '\0';
	memcpy(pMsg.Master, Master, MAX_IDSTRING);
	memcpy(pMsg.GuildName, Name, MAX_GUILDNAMESTRING);

	pMsg.NumberH = HIBYTE(aIndex);
	pMsg.NumberL = LOBYTE(aIndex);

	// 0.96.40 (0x0042B570): the guild protocol goes to the ExDB (wsExDbCli, 0x06B9E0C0)
	wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// [0x30] 길드를 생성 요청 결과
// 길드 생성 요청에 대한 결과를 데이터 서버에서 받아서 사용자에게 다시 알려준다. 
//----------------------------------------------------------------------------
void GDGuildCreateRecv(LPSDHP_GUILDCREATE_RESULT lpMsg)	// 0x0042B720
{
	int aIndex=-1;
	PMSG_GUILDCREATED_RESULT	pMsg;
	LPGUILD_INFO lpNode;

	char szMaster[MAX_IDSTRING+1];
	char szGuildName[MAX_GUILDNAMESTRING+1];

	szMaster[MAX_IDSTRING] = '\0';
	szGuildName[MAX_GUILDNAMESTRING]='\0';

	memcpy(szMaster, lpMsg->Master, MAX_IDSTRING);
	memcpy(szGuildName, lpMsg->GuildName, MAX_GUILDNAMESTRING);

	// 0.96.40 (0x0042B762-0x0042B819): with Result 0, notifies the requester (0x56, result 0) without
	// checking Flag, connection or name, closes the guild creation window and returns.
	if( lpMsg->Result == 0x00 )
	{
		aIndex = MAKEWORD(lpMsg->NumberL, lpMsg->NumberH);
		pMsg.h.c		= PMHC_BYTE;
		pMsg.h.headcode	= 0x56;
		pMsg.h.size		= sizeof( pMsg );
		pMsg.Result		= 0x00;

		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

		if( gObj[aIndex].m_IfState.use && gObj[aIndex].m_IfState.type == I_GUILDCREATE )
		{
			gObj[aIndex].m_IfState.use = 0;
		}
		return;
	}

	if( lpMsg->Flag == 0x01 )	// 우리 서버의 사용자야?
	{
		aIndex = MAKEWORD(lpMsg->NumberL, lpMsg->NumberH);
		if( gObjIsConnected(aIndex) == TRUE ) 
		{
			if( szMaster[0] == gObj[aIndex].Name[0] )
			{
				if( strcmp(szMaster, gObj[aIndex].Name ) == 0 ) 
				{
					pMsg.h.c		= PMHC_BYTE;
					pMsg.h.headcode	= 0x56;
					pMsg.h.size		= sizeof( pMsg );
					pMsg.Result		= lpMsg->Result;
					
					DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
				}
			}
		}
	}
	if( lpMsg->Result == 0x01 )
	{	
		lpNode = Guild.AddGuild(lpMsg->GuildNumber, szGuildName, lpMsg->Mark, szMaster, 0);

		if( aIndex >= 0 && lpNode )
		{
			gObj[aIndex].lpGuild     = lpNode;
			gObj[aIndex].GuildNumber = 1;
			LogAdd(lMsg.Get(433),lpNode->WarState, lpNode->WarDeclareState, szGuildName);
			GCGuildViewportNowPaint(aIndex, szGuildName, lpMsg->Mark);
		}
	}
	//LogAdd("길드 리스트 받음 : GuildNumber:%d GuildName:%s Master:%s", lpMsg->GuildNumber, szGuildName, szMaster);
}

//----------------------------------------------------------------------------
// [0x31] 길드 삭제
//----------------------------------------------------------------------------
void GDGuildDestroySend(int aIndex, char* Name, char* Master)	// 0x0042BA20
{
	SDHP_GUILDDESTROY	pMsg;

	pMsg.h.c			= PMHC_BYTE;
	pMsg.h.headcode		= 0x31;
	pMsg.h.size			= sizeof(pMsg);
	pMsg.NumberH		= HIBYTE(aIndex);
	pMsg.NumberL		= LOBYTE(aIndex);

	memcpy(pMsg.Master,    Master, MAX_IDSTRING);
	memcpy(pMsg.GuildName, Name  , MAX_GUILDNAMESTRING);

	// 0.96.40 (0x0042BA20): the guild protocol goes to ExDB (wsExDbCli, 0x06B9E0C0)
	wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// [0x31] 길드 삭제요청 결과
//----------------------------------------------------------------------------
void GDGuildDestroyRecv(LPSDHP_GUILDDESTROY_RESULT lpMsg)	// 0x0042BAB0
{
	int aIndex = -1;
	char szMaster[MAX_IDSTRING+1];
	char szGuildName[MAX_GUILDNAMESTRING+1];

	szMaster[MAX_IDSTRING] = '\0';
	szGuildName[MAX_GUILDNAMESTRING]='\0';

	memcpy(szMaster, lpMsg->Master, MAX_IDSTRING);
	memcpy(szGuildName, lpMsg->GuildName, MAX_GUILDNAMESTRING);

	if( lpMsg->Flag == 0x01 )	// 우리 서버의 사용자야?
	{
		aIndex = MAKEWORD(lpMsg->NumberL, lpMsg->NumberH);
		if( gObjIsConnected(aIndex) == TRUE ) 
		{
			if( szMaster[0] == gObj[aIndex].Name[0] )
			{
				if( strcmp(szMaster, gObj[aIndex].Name ) == 0 ) 
				{
					GCResultSend(aIndex, 0x53, lpMsg->Result);
					GCGuildViewportDelNow(aIndex);
					//gObjGuildWarEndSend(&gObj[aIndex], 0x05, 0x04);
				}
			}
		}
	}
	if( lpMsg->Result == 0x01 || lpMsg->Result == 0x04)
	{
		for( int n=0; n<MAX_OBJECT; n++)
		{
			if( gObj[n].Connected > 2 )
			{
				if( gObj[n].GuildNumber > 0 )
				{					
					if( gObj[n].lpGuild->Name[0] == szGuildName[0] &&
						gObj[n].lpGuild->Name[1] == szGuildName[1])
					{
						if( strcmp(gObj[n].lpGuild->Name, szGuildName ) == 0 )
						{
							gObj[n].lpGuild     = NULL;
							gObj[n].GuildNumber = 0;
							GCResultSend(n, 0x53, 0x01);
							GCGuildViewportDelNow(n);
							LogAddTD(lMsg.Get(434), gObj[n].Name);	// 0.96.40 (0x0042BCB7): LogAddTD
						}
					}
				}
			}
		}
		Guild.DeleteGuild(szGuildName, szMaster);
		LogAddTD(lMsg.Get(435), szGuildName, szMaster);	// 0.96.40 (0x0042BCF0): LogAddTD
	}
}

//----------------------------------------------------------------------------
// [0x32] 길드 멤버 추가
//----------------------------------------------------------------------------
void GDGuildMemberAdd(int aIndex, char *Name, char* MemberId)	// 0x0042BDA0
{
	SDHP_GUILDMEMBERADD	pMsg;

	pMsg.h.c			= PMHC_BYTE;
	pMsg.h.headcode		= 0x32;
	pMsg.h.size			= sizeof(pMsg);

	pMsg.NumberH		= HIBYTE( aIndex );
	pMsg.NumberL		= LOBYTE( aIndex );

	pMsg.MemberID[MAX_GUILDNAMESTRING] = '\0';
	pMsg.GuildName[MAX_IDSTRING] = '\0';

	memcpy(pMsg.MemberID, MemberId, MAX_IDSTRING);
	memcpy(pMsg.GuildName,    Name, MAX_GUILDNAMESTRING);

	// 0.96.40 (0x0042BDA0): the guild protocol goes to ExDB (wsExDbCli, 0x06B9E0C0)
	wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size);
	//wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// [0x32] 길드 멤버 추가 요청 결과
//----------------------------------------------------------------------------
void GDGuildMemberAddResult(LPSDHP_GUILDMEMBERADD_RESULT lpMsg)	// 0x0042BE40
{
	LPGUILD_INFO	lpNode;
	int				aIndex = -1;
	int				HereUserIndex=-1;
	
	char szMember[MAX_IDSTRING+1];
	char szGuildName[MAX_GUILDNAMESTRING+1];

	szMember[MAX_IDSTRING] = '\0';
	szGuildName[MAX_GUILDNAMESTRING]='\0';

	memcpy(szMember, lpMsg->MemberID, MAX_IDSTRING);
	memcpy(szGuildName, lpMsg->GuildName, MAX_GUILDNAMESTRING);

	if( lpMsg->Flag == 0x01 )	// 우리 서버의 사용자야?
	{
		aIndex = MAKEWORD(lpMsg->NumberL, lpMsg->NumberH);
		if( gObjIsConnected(aIndex) == TRUE ) 
		{
			if( strcmp(szMember, gObj[aIndex].Name ) == 0 ) 
			{
				GCResultSend(aIndex, 0x51, lpMsg->Result);
				HereUserIndex = aIndex;				
			}
		}
	}
	if( lpMsg->Result == 0x01 )
	{		
		lpNode = Guild.AddMember(szGuildName, szMember, HereUserIndex, -1, lpMsg->pServer);
		
		if( aIndex >= 0 && lpNode )
		{
			gObj[aIndex].lpGuild     = lpNode;
			gObj[aIndex].GuildNumber = 1;
			GCGuildViewportNowPaint(aIndex, szGuildName, gObj[aIndex].lpGuild->Mark);
		}
	}
}

//----------------------------------------------------------------------------
// [0x33] 길드멤버 삭제 
//----------------------------------------------------------------------------
void GDGuildMemberDel(int aIndex, char *Name, char * MemberId)	// 0x0042BFE0
{
	SDHP_GUILDMEMBERDEL	pMsg;

	pMsg.h.c			= PMHC_BYTE;
	pMsg.h.headcode		= 0x33;
	pMsg.h.size			= sizeof(pMsg);
	pMsg.NumberH		= HIBYTE( aIndex );
	pMsg.NumberL		= LOBYTE( aIndex );

	memcpy(pMsg.MemberID, MemberId, MAX_IDSTRING);
	memcpy(pMsg.GuildName,Name, MAX_GUILDNAMESTRING);

	//wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
	// 0.96.40 (0x0042BFE0): the guild protocol goes to the ExDB (wsExDbCli, 0x06B9E0C0)
	wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// [0x33] 길드멤버 삭제 요청 결과
//----------------------------------------------------------------------------
void GDGuildMemberDelResult(LPSDHP_GUILDMEMBERDEL_RESULT lpMsg)	// 0x0042C070
{
	int aIndex = -1;
	char szMember[MAX_IDSTRING+1];
	char szGuildName[MAX_GUILDNAMESTRING+1];

	szMember[MAX_IDSTRING] = '\0';
	szGuildName[MAX_GUILDNAMESTRING]='\0';

	memcpy(szMember, lpMsg->MemberID, MAX_IDSTRING);
	memcpy(szGuildName, lpMsg->GuildName, MAX_GUILDNAMESTRING);
	
	if( lpMsg->Flag == 0x01 )	// 우리 서버의 사용자야?
	{
		aIndex = MAKEWORD(lpMsg->NumberL, lpMsg->NumberH);
		if( gObjIsConnected(aIndex) == TRUE ) 
		{
			if( strcmp(szMember, gObj[aIndex].Name ) == 0 ) 
			{
				GCResultSend(aIndex, 0x53, lpMsg->Result);
				LogAddTD(lMsg.Get(436), gObj[aIndex].Name);	// 0.96.40 (0x0042C148): LogAddTD
			}
			// 0.96.40 (0x0042C153): connected, but the name is someone else's (the master who kicked): result 0x04.
			else
			{
				GCResultSend(aIndex, 0x53, 0x04);
			}
		}
		else {
			LogAddTD(lMsg.Get(437), gObj[aIndex].Name);	// 0.96.40 (0x0042C185): LogAddTD
		}
	}
	if( lpMsg->Result == 0x01 )
	{	
		int n=0;
		
		while(1)
		{
			if( gObj[n].Connected > 2 )
			{
				if( gObj[n].GuildNumber > 0 )
				{					
					if( gObj[n].Name[0] == szMember[0] &&
						gObj[n].Name[1] == szMember[1])
					{
						if( strcmp(gObj[n].Name, szMember) == 0 )
						{
							GCGuildViewportDelNow(n);
							gObj[n].lpGuild     = NULL;
							gObj[n].GuildNumber = 0;
							LogAddTD(lMsg.Get(438),aIndex, gObj[n].Name);	// 0.96.40 (0x0042C28E): LogAddTD
							break;
						}
					}
				}
			}
			if( n < MAX_OBJECT-1 ) n++;
			else break;
		}
		Guild.DelMember(szGuildName, szMember);
	}
	else
	{
		LogAdd(lMsg.Get(439), szGuildName, lpMsg->Result);
	}
}

//----------------------------------------------------------------------------
// [0x34] 길드 정보 변경 
//----------------------------------------------------------------------------
void GDGuildUpdate(char *Name, char *Master, LPBYTE Mark, int score, BYTE count)
{
	SDHP_GUILDUPDATE	pMsg;

	pMsg.h.c			= PMHC_BYTE;
	pMsg.h.headcode		= 0x34;
	pMsg.h.size			= sizeof(pMsg);

	memcpy(pMsg.GuildName,  Name, MAX_GUILDNAMESTRING);
	memcpy(pMsg.Mark,		Mark, 32);
	memcpy(pMsg.Master,   Master, MAX_IDSTRING);
	
	pMsg.Score = score;
	pMsg.Count = count;
	
	cDBSMng.Send((char*)&pMsg, pMsg.h.size);
}

void DGGuildUpdateRecv(LPSDHP_GUILDUPDATE lpMsg)
{
	
}

// 0x35 캐릭터 접속시에 데이터 서버로 부터 길드에 가입되어 있으면 길드명을 받아온다.
void DGGuildMemberInfo(LPSDHP_GUILDMEMBER_INFO lpMsg)	// 0x0042C530
{
	BYTE GuildUserBuf[256];
	BYTE GuildInfoBuf[256];
	PMSG_GUILDVIEWPORT_USER pGVUMsg;
	PMSG_GUILDVIEWPORT	pMsg;
	char szGuildName[MAX_GUILDNAMESTRING+1];
	char szName[MAX_IDSTRING+1];
	
	szGuildName[MAX_GUILDNAMESTRING] = '\0';
	szName[MAX_IDSTRING] = '\0';
	
	memcpy( szGuildName, lpMsg->GuildName, MAX_GUILDNAMESTRING);
	memcpy( szName     , lpMsg->MemberID, MAX_IDSTRING);

	int GuildInfoOfs = sizeof( PMSG_GUILDVIEWPORT_COUNT );
	int GuildUserOfs = sizeof( PMSG_GUILDVIEWPORT_USERCOUNT );

	// 0.96.40 (0x0042C58E): searches only among players (4800 to 5599); the base started at 0.
	for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
	{
		if( gObj[n].Connected > 2 )
		{
			if( gObj[n].Name[0] == lpMsg->MemberID[0] )
			{
				if( strcmp(lpMsg->MemberID, gObj[n].Name ) == 0 )
				{					
					strcpy(gObj[n].GuildName, szGuildName);
					gObj[n].lpGuild = Guild.SearchGuild(gObj[n].GuildName);

					if( gObj[n].lpGuild != NULL ) 
					{
						gObj[n].GuildNumber = gObj[n].lpGuild->Number;
						Guild.ConnectUser(gObj[n].lpGuild, lpMsg->GuildName, gObj[n].Name, n, lpMsg->pServer);
						
						if( strlen(gObj[n].lpGuild->Notice) > 0 )// 길드의 공지가 있다면..
						{
							GCServerMsgStringSend(gObj[n].lpGuild->Notice, n, 2);
						}
						
						// 0.96.40 (0x0042C772): text 440 goes out via LogAddTD (pointer 0x04BEAD94); the base used LogAdd.
						LogAddTD(lMsg.Get(440), gObj[n].AccountID, szName, szGuildName);

						pMsg.NumberH = HIBYTE(gObj[n].GuildNumber);
						pMsg.NumberL = LOBYTE(gObj[n].GuildNumber);
						strcpy(pMsg.GuildName, lpMsg->GuildName);
						memcpy(pMsg.Mark, gObj[n].lpGuild->Mark, 32);
						memcpy(GuildInfoBuf+GuildInfoOfs, &pMsg, sizeof(pMsg));
						GuildInfoOfs += sizeof( pMsg );
						
						pGVUMsg.NumberH = HIBYTE(n);
						pGVUMsg.NumberL = LOBYTE(n);
						pGVUMsg.GNumberH = HIBYTE(gObj[n].GuildNumber);
						pGVUMsg.GNumberL = LOBYTE(gObj[n].GuildNumber);
						memcpy(GuildUserBuf+GuildUserOfs, &pGVUMsg, sizeof(pGVUMsg));
						GuildUserOfs += sizeof(pGVUMsg);

						PMSG_GUILDVIEWPORT_COUNT pGVCount;
						
						pGVCount.h.c		= PMHC_WORD;
						pGVCount.h.headcode = 0x5A;
						pGVCount.h.sizeH	= HIBYTE( GuildInfoOfs );
						pGVCount.h.sizeL	= LOBYTE( GuildInfoOfs );
						pGVCount.Count		= 1;
						memcpy(GuildInfoBuf, &pGVCount, sizeof(pGVCount));
						DataSend(n, (LPBYTE)GuildInfoBuf, GuildInfoOfs);

						PMSG_GUILDVIEWPORT_USERCOUNT pGUCount;
						pGUCount.h.c		= PMHC_WORD;
						pGUCount.h.headcode = 0x5B;
						pGUCount.h.sizeH	= HIBYTE( GuildUserOfs );
						pGUCount.h.sizeL	= LOBYTE( GuildUserOfs );
						pGUCount.Count		= 1;
						memcpy(GuildUserBuf, &pGUCount, sizeof(pGUCount));
						DataSend(n, (LPBYTE)GuildUserBuf, GuildUserOfs);
						
						// 전쟁 중 이었다면..
						if( gObj[n].lpGuild->WarState )
						{	
							GCGuildWarScore(n);
							GCGuildWarDeclare(n, gObj[n].lpGuild->TargetGuildName);
						}
					}
					else
					{
						LogAdd(lMsg.Get(441));
					}
					return;
				}
			}
		}
	}
	Guild.SetServer(szGuildName, szName, lpMsg->pServer);
}

// 0x36 길드 마스터 접속시 데이터 서버로 부터 새로 갱신한다.
void DGGuildMasterListRecv(LPBYTE lpData)	// 0x0042CB80
{
	LPSDHP_GUILDALL_COUNT	lpCount;
	LPSDHP_GUILDALL			lpList;
	int						lOfs=sizeof(SDHP_GUILDALL_COUNT);

	char szGuildName[MAX_GUILDNAMESTRING+1];
	char szMasterName[MAX_IDSTRING+1];

	memset(szMasterName, 0, MAX_IDSTRING+1);
	memset(szGuildName, 0, MAX_GUILDNAMESTRING+1);

	lpCount = (LPSDHP_GUILDALL_COUNT)lpData;

	memcpy(szGuildName, lpCount->GuildName, MAX_GUILDNAMESTRING);

	if( strlen(szGuildName) < 1 ) return;
	if( lpCount->Count < 1 ) return;

	for( int n=0; n<lpCount->Count; n++)
	{
		lpList = (LPSDHP_GUILDALL)(lpData+lOfs);
		memcpy( szMasterName, lpList->MemberID, MAX_IDSTRING);
		Guild.AddMember(szGuildName, szMasterName, -1, (int)lpCount->Count, lpList->pServer);
		//LogAdd("마스터 접속 리스트 갱신 : %s",lpList->MemberID);
		lOfs+= sizeof( SDHP_GUILDALL );
	}
}

// 0x37 길드 스코어를 업데이트 시킨다.
void DGGuildScoreUpdate(char *guildname, int score)
{
	SDHP_GUILDSCOREUPDATE	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode = 0x37;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.Score		= score;
	strcpy(pMsg.GuildName, guildname);
	
	// 0.96.40 (0x0042CCA0): the guild protocol goes to the ExDB (wsExDbCli, 0x06B9E0C0)
	wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size);
	LogAdd(lMsg.Get(442), guildname, score);
}

// 0x37 : 길드 스코어 정보를 업데이트 한다.
void GDGuildScoreUpdateRecv(LPSDHP_GUILDSCOREUPDATE lpMsg)
{
	LPGUILD_INFO lpNode;
	lpNode = Guild.SearchGuild(lpMsg->GuildName);

	if( lpNode == NULL ) return;

	lpNode->TotalScore = lpMsg->Score;
	LogAddTD(lMsg.Get(443), lpMsg->GuildName, lpMsg->Score);	// 0.96.40 (0x0042CD83): LogAddTD
}

// [0x38] 길드 공지 저장
void GDGuildNoticeSave(char *guild_name, char *guild_notice)
{
	SDHP_GUILDNOTICE	pMsg;
	int len;

	len = strlen( guild_notice );
	if( len < 1 ) return;
	if( len > MAX_CHAT-2 ) return;
	
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x38;
	pMsg.h.size		= sizeof( pMsg );
	strcpy(pMsg.GuildName, guild_name);
	strcpy(pMsg.szGuildNotice, guild_notice);
	// 0.96.40 (0x0042CDB0): the guild protocol goes to ExDB (wsExDbCli, 0x06B9E0C0)
	wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// [0x38] 길드 공지 업데이트 받음
void DGGuildNoticeRecv(LPSDHP_GUILDNOTICE lpMsg)
{
	LPGUILD_INFO lpNode;
	lpNode = Guild.SearchGuild(lpMsg->GuildName);

	if( lpNode == NULL ) return;

	strcpy(lpNode->Notice, lpMsg->szGuildNotice);
	LogAddTD(lMsg.Get(444), lpMsg->GuildName, lpMsg->szGuildNotice);

	for( int n=0; n<MAX_GUILD; n++)
	{
		if( (lpNode->Use[n] > 0) && (lpNode->Index[n] >= 0) )
		{
			GCServerMsgStringSend(lpMsg->szGuildNotice, lpNode->Index[n], 2);
		}
	}
}

// 0x40 데이터 서버로 부터 길드 리스트를 받아 추가한다.
// 0.96.40: guild list progress window (defined in ProtocolGuild.cpp, DGGuildListState)
extern HWND	ghGuildListDlg;
extern HWND	ghGuildListPrs;
extern int	gGuildListCount;
extern int	gGuildListTotal;

void DGGuildList(LPSDHP_GUILDCREATED lpMsg)
{
	Guild.AddGuild(lpMsg->Number, lpMsg->GuildName, lpMsg->Mark, lpMsg->Master, lpMsg->score);
	// 0.96.40 (0x0042CFB0): with the window open, advances the bar and shows the received guild
	if( ghGuildListDlg )
	{
		char szTemp[256];

		SendMessage(ghGuildListPrs, PBM_SETPOS, gGuildListCount, 0);
		gGuildListCount++;
		wsprintf(szTemp, "%8s [%d / %d]", lpMsg->GuildName, gGuildListCount, gGuildListTotal);
		SetDlgItemText(ghGuildListDlg, IDC_GUILDLIST_TEXT, szTemp);
	}
	//LogAdd("길드 리스트 받음 : %d %s %s", lpMsg->Number, lpMsg->GuildName, lpMsg->Master);
}

// 0x52 상위 아이템을 생성하며 아이템 번호를 할당받는다.
// 0.96.40 (0x004121E0): 2-byte type (32 per group), NewOption (excellent) and the durability
// computed here when it comes as 0. 0x18-byte packet.
void ItemSerialCreateSend(int aIndex, BYTE MapNumber, BYTE x, BYTE y, int type, BYTE level, BYTE dur, BYTE Op1, BYTE Op2, BYTE Op3, int LootIndex, BYTE NewOption)
{
	SDHP_ITEMCREATE	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x52;
	pMsg.h.size		= sizeof( pMsg );
	pMsg.MapNumber	= MapNumber;
	pMsg.x			= x;
	pMsg.y			= y;
	pMsg.Type		= type;
	pMsg.Level		= level;
	pMsg.Dur		= dur;
	if( dur == 0 )
	{
		pMsg.Dur	= (BYTE)ItemGetDurability(type, level, NewOption);
	}
	pMsg.Op1		= Op1;
	pMsg.Op2		= Op2;
	pMsg.Op3		= Op3;
	pMsg.NewOption	= NewOption;
	pMsg.aIndex		= aIndex;
	pMsg.lootindex	= LootIndex;
	
	cDBSMng.Send((char*)&pMsg, pMsg.h.size);
}

extern ITEM_ATTRIBUTE   ItemAttribute[MAX_ITEM];

// 0x52 시리얼이 할당된 아이템 생성을 받는다.
void ItemSerialCreateRecv(LPSDHP_ITEMCREATERECV lpMsg)
{
	LPOBJECTSTRUCT			lpObj;
	
	int mapnumber	= lpMsg->MapNumber;
	int	aIndex		= lpMsg->aIndex;
	int lootindex   = lpMsg->lootindex;
	
	// 0.96.40 (0x004122C0): besides the 17 maps and 255 (Chaos Box), the "special" maps above 0xF0
	// pass too, which Blood Castle uses to mark the item it requested.
	if( mapnumber != 255 )
	{
		if( !( mapnumber < MAX_MAP || mapnumber > 0xF0 ) )
		{
			return;
		}
	}
	
	if( lpMsg->MapNumber == 255 )	// 카오스 박스 였는지..
	{
		PMSG_CHAOSMIXRESULT		pMsg;

		if( gObjIsConnectedGP(aIndex) == FALSE ) 
		{
			LogAddC(LOGC_RED, "error-L3 [%s][%d]", __FILE__,__LINE__);
			return;
		}
		lpObj = (LPOBJECTSTRUCT)&gObj[aIndex];
		if( lpObj->m_IfState.type != I_CHAOSBOX )
		{
			LogAdd("error-L2: ChaosBox not used.");
			lpObj->ChaosLock = FALSE;	// SECURITY FIX (2026-12-03): the mix is over even with the box closed (audit N4)
			return;
		}
		pMsg.h.c		= PMHC_BYTE;
		pMsg.h.headcode	= 0x86;
		pMsg.h.size		= sizeof( pMsg );
		pMsg.Result		= 0x01;
		
		CItem NewItem;								
		
		NewItem.m_Level      = lpMsg->Level;
		NewItem.m_Durability = (float)ItemGetDurability(lpMsg->Type, lpMsg->Level, lpMsg->NewOption);	// 0.96.40
		NewItem.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption);
		
		ItemByteConvert(pMsg.ItemInfo, NewItem);
		NewItem.m_Number = lpMsg->m_Number;
		
		ChaosBoxInit(lpObj);
		gObjChaosBoxInsertItemPos(aIndex, NewItem, 0, -1);
		gObjChaosItemSet(aIndex, 0, 1);
		
		// 0.96.40: with time and with the excellent option bits (string at 0x005094A8)
		BYTE ExOption[8];
		ItemIsBufExOption(ExOption, &NewItem);
		LogAddTD("[%s][%s] CBMix Item Create Item:%s %d %d %d %d Ex:[%d,%d,%d,%d,%d,%d,%d]", lpObj->AccountID, lpObj->Name, NewItem.GetName(),
			NewItem.m_Level, NewItem.m_Option1, NewItem.m_Option2, NewItem.m_Option3,
			ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6]);

		DataSend( aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;	// 0.96.40 (0x0041256A): the mix ends here
	}
	else
	{

		// 0.96.40: 241 to 246 is the Jewel of Chaos of the Blood Castle prize (map + 230); 248 to 253
		// is the quest weapon (map + 237). The item really drops on the map.
		int iRetMapNumber = lpMsg->MapNumber;
		if( lpMsg->MapNumber >= BC_MAPNUMBER_CHAOSGEM1 && lpMsg->MapNumber <= BC_MAPNUMBER_CHAOSGEM6 )
			mapnumber -= BC_MAPNUMBER_BASE_CHAOSGEM;
		if( lpMsg->MapNumber >= BC_MAPNUMBER_ULTIMATEWEAPON1 && lpMsg->MapNumber <= BC_MAPNUMBER_ULTIMATEWEAPON6 )
			mapnumber -= BC_MAPNUMBER_BASE_ULTIMATEWEAPON;

		int iItemCount = MapC[mapnumber].MonsterItemDrop(
			lpMsg->Type, 
			lpMsg->Level, 
			lpMsg->Dur, 
			lpMsg->x, 
			lpMsg->y, 
			lpMsg->Op1, 
			lpMsg->Op2, 
			lpMsg->Op3, 
			lpMsg->NewOption, 
			lootindex, 
			lpMsg->m_Number);

		if( iItemCount != -1 )
		{
			if( iRetMapNumber >= BC_MAPNUMBER_CHAOSGEM1 && iRetMapNumber <= BC_MAPNUMBER_CHAOSGEM6 )
			{	// 5 minutes on the ground; 20 seconds for the owner only
				MapC[mapnumber].m_cItem[iItemCount].m_Time     = GetTickCount()+BC_REWARD_CHAOSEGEM_LOOT_TIME;
				MapC[mapnumber].m_cItem[iItemCount].m_LootTime = GetTickCount()+20000;
			}
			if( iRetMapNumber >= BC_MAPNUMBER_ULTIMATEWEAPON1 && iRetMapNumber <= BC_MAPNUMBER_ULTIMATEWEAPON6 )
			{	// 15 minutes on the ground; 10 seconds for the owner only; the bridge keeps the serial number
				MapC[mapnumber].m_cItem[iItemCount].m_Time     = GetTickCount()+15*60*1000;
				MapC[mapnumber].m_cItem[iItemCount].m_LootTime = GetTickCount()+BC_ANGEL_WEAPON_LOOT_TIME;
				g_BloodCastle.m_BridgeData[iRetMapNumber-BC_MAPNUMBER_ULTIMATEWEAPON1].m_nBC_QUESTITEM_SERIAL = lpMsg->m_Number;
			}
		}

		// 0.96.40 (0x004122C0): the log carries the map, the position, the item and the six excellent option bits
		BYTE NewOption[8];
		for( int i=0; i<8; i++ ) NewOption[i] = 0;
		if( lpMsg->NewOption&0x20 ) NewOption[0] = 1;
		if( lpMsg->NewOption&0x10 ) NewOption[1] = 1;
		if( lpMsg->NewOption&0x08 ) NewOption[2] = 1;
		if( lpMsg->NewOption&0x04 ) NewOption[3] = 1;
		if( lpMsg->NewOption&0x02 ) NewOption[4] = 1;
		if( lpMsg->NewOption&0x01 ) NewOption[5] = 1;

		LogAdd("Monster Item Drop [%d][%d][%d] : serial:%d [%s][%d][%d][%d][%d] Ex:[%d,%d,%d,%d,%d,%d,%d]",
			mapnumber, lpMsg->x, lpMsg->y, lpMsg->m_Number, ItemAttribute[lpMsg->Type].Name,
			lpMsg->Level, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3,
			NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6]);

	}
}

void ItemMovePathSave(char* ActID, char* Name, BYTE level, BYTE mapnumber, 
						BYTE x, BYTE y, char* Item, BYTE op1, BYTE op2, BYTE op3, 
						DWORD serial)
{
	SDHP_ITEMMOVESAVE	pMsg;

	pMsg.h.c = PMHC_BYTE;
	pMsg.h.headcode	= 0x53;
	pMsg.h.size = sizeof( pMsg );
	
	pMsg.ItemLevel  = level;
	pMsg.Serial		= serial;
	pMsg.ItemOp1 = op1;
	pMsg.ItemOp2 = op2;
	pMsg.ItemOp3 = op3;
	pMsg.X		 = x;
	pMsg.Y		 = y;
	memcpy(pMsg.Account, ActID, MAX_IDSTRING);
	strcpy(pMsg.ItemName, Item);
	memcpy(pMsg.Name, Name, MAX_IDSTRING);
	strcpy(pMsg.ServerName, szServerName);

	//wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
	cDBSMng.Send((char*)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// 0.96.40 (0x00412B30): [0x60] saves the skill keys and the game options
//----------------------------------------------------------------------------
void DGOptionDataSend(int aIndex, char * szName, LPBYTE KeyBuffer, BYTE GO, BYTE Qk, BYTE Wk, BYTE Ek, BYTE ChatWnd)
{
	SDHP_SKILLKEYDATA	pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.size		= sizeof(pMsg);
	pMsg.h.headcode	= 0x60;
	memcpy(pMsg.Name, szName, MAX_IDSTRING);
	memcpy(pMsg.SkillKeyBuffer, KeyBuffer, 10);
	pMsg.GameOption	= GO;
	pMsg.QkeyDefine	= Qk;
	pMsg.WkeyDefine	= Wk;
	pMsg.EkeyDefine	= Ek;
	pMsg.ChatWindow	= ChatWnd;

	cDBSMng.Send((char*)&pMsg, pMsg.h.size);
}
