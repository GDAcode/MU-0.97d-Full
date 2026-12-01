// GMMng.h: interface for the CGMMng class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_GMMNG_H__53E6F8F0_D7DE_48E7_A7AD_E75FB75257D4__INCLUDED_)
#define AFX_GMMNG_H__53E6F8F0_D7DE_48E7_A7AD_E75FB75257D4__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

// 0.96.40 (0x00485880): Add compares count with 39 (0x27), 40 slots
#define MAX_GMCOMMAND		40


#define GMCMD_DISCONNECT			100		// 강제 접속 종료
#define GMCMD_SETPOSITION			101		// 강제 위치 이동  
#define GMCMD_COPYCHAR				102		// 캐릭터 변신&복제
#define GMCMD_ACCOUNTBLOCK			103		// 계정 블럭
#define GMCMD_CHATBAN				104		// 채팅 금지
#define GMCMD_ACCOUNTBLOCKFREE		105		// 계정 블럭 해지
#define GMCMD_CHATBANFREE			106		// 채팅 금지 해지
#define GMCMD_ITEMCREATE			107		// 아이템 생성
#define GMCMD_GUILDSETPOSITION		108		// 길드 강제 위치 이동  
#define GMCMD_GUILDWARSTART			109		// 전투 시작을 알린다.
#define GMCMD_GUILDWARSTOP			110		// 전투 잠시 중단을 알린다.
#define GMCMD_GUILDWAREND			111		// 전투 종료를 알린다.
#define GMCMD_GUILDDISCONNECT		112		// 길드 종료를 알린다.

#define UMCMD_GUILDWAR				200		// 길드 전쟁
#define UMCMD_BILLCHECK				201		// 남은시간 확인
#define UMCMD_BATTLESOCCERWAR		202		// 전투축구 
#define UMCMD_TRADEOPTION			203		// 요청 on/off

// 0.96.40 (0x00485D40): new commands in the ManagementProc switch
#define GMCMD_USERSTAT				214		// player statistics by class (gObjSendUserStatistic)
#define GMCMD_USERTRACKING			215		// teleports the GM to the player
#define GMCMD_USERWATCHING			216		// turns watching of the player on/off (m_iWatchIndex)
#define GMCMD_FIRECRACK				217		// fireworks around the GM (/폭죽)

#define MAX_MANAGER					5

class CGMCommand
{

public :

	char szCmd[MAX_GMCOMMAND][20];
	int  nCmdCode[MAX_GMCOMMAND];
	int  count;

	CGMCommand() 
	{ 
		for( int n=0; n<MAX_GMCOMMAND; n++) nCmdCode[0] = -1; 
		count = 0;	
	}

	void Add(char * command_str, int command_code)
	{
		strcpy(szCmd[count], command_str);
		nCmdCode[count] = command_code;
		if( count < MAX_GMCOMMAND-1 ) count++;
	}

};

// 0.96.40: CGMCommand ocupa 0x3C4 bytes (szCmd 40x20, nCmdCode 40, count)
static_assert(sizeof(CGMCommand) == 0x3C4, "CGMCommand: 0x3C4 bytes");

class CGMMng
{
public:
	
	CGMCommand	cCommand;
	

	CGMMng();
	virtual ~CGMMng();
	void Init();
	int GetCmd(char* szCmd);
	int ManagementProc(LPOBJECTSTRUCT lpObj, char* szCmd, int aIndex);
	char* GetTokenString();
	int   GetTokenNumber();



	////////////////////////////////////////////////////////////////////////////
	char szManagerName[MAX_MANAGER][MAX_IDSTRING+1];
	int  ManagerIndex[MAX_MANAGER];
	int  m_iWatchIndex;		// 0.96.40 (+0x414): player watched by command 216 (-1 = none)

	void ManagerInit();
	int  ManagerAdd(char *name, int aIndex);
	void ManagerDel(char *name);
	void ManagerSendData(char *szMsg, int size);
	void DataSend(LPBYTE uBuff, int size);	// 0.96.40 (0x00485B10): pacote cru aos GMs
	void BattleInfoSend(char *Name1, BYTE score1, char *Name2, BYTE score2);
	////////////////////////////////////////////////////////////////////////////
};

// 0.96.40: layout do CGMMng (vptr, cCommand +4, szManagerName +0x3C8, ManagerIndex +0x400,
// m_iWatchIndex +0x414)
static_assert(sizeof(CGMMng) == 0x418, "CGMMng: 0x418 bytes");

extern CGMMng cManager;

#endif // !defined(AFX_GMMNG_H__53E6F8F0_D7DE_48E7_A7AD_E75FB75257D4__INCLUDED_)

