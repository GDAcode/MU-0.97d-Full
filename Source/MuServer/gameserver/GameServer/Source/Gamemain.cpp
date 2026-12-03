
//----------------------------------------------------------------------------
// GAME SERVER - GAMEMAIN.CPP
// 게임서버의 메인 모듈
//----------------------------------------------------------------------------
#include "stdafx.h"
#include <time.h>
#include <stdio.h> 
#include "..\\Include\\Prodef.h"
#include "..\\Include\\SProdef.h"
#include "..\\Common\\winutil.h"
#include "..\\Common\\zzzItem.h"
#include "..\\Common\\Classdef.h"
#include "wsGameServer.h"
#include "wsJoinServerCli.h"
#include "User.h"
#include "Sprotocol.h"
#include "DSprotocol.h"
#include "Protocol.h"
#include "MapClass.h"
#include "Shop.h"
#include "MonsterAttr.h"
#include "MonsterItemMng.h"
#include "MonsterSetBase.h"
#include "WhisperCash.h"
#include "MagicDamage.h"
#include "Gate.h"
#include "DevilSquare.h"
#include "BloodCastle.h"
#include "GameServer.h"
#include "PartyClass.h"
#include "AcceptIp.h"
#include "Dbsave.h"
#include "WzUdp.h"
#include "GuildClass.h"
#include "DragonEvent.h"
#include "Gamemain.h"
#include "ItemBag.h"
#include "DirPath.h"
#include "GMMng.h"
#include "BattleGround.h"
#include "BattleSoccer.h"
#include "ConMember.h"
#include "QuestInfo.h"
#include "EDSProtocol.h"
#include "ChaosBox.h"
#include "AttackEvent.h"
#include "EledoradoEvent.h"
#include "SimpleModulus.h"
#include "NSerialCheck.h"
#include "CLoginCount.h"
#include "MultiCheckSum.h"
#include "PacketCheckSum.h"


char szGameServerVersion[10]="0.96.40";	// 0.96.40 (0x005135E0): goes in the window title

//----------------------------------------------------------------------------
int GameServerPort;
int JoinServerPort;
int DataServerPort;

int JoinServerConnected=0;
int DataServerConnected=0;
int GameServerCreated=0;

CwsGameServer	wsGServer;
wsJoinServerCli wsJServerCli;
wsJoinServerCli wsDataCli;
// 0.96.40 (T25): the three new connections. S5.4 names.
wsJoinServerCli wsRServerCli;			// Ranking Server, port 44455
wsJoinServerCli wsEvenChipServerCli;	// Event Server, port 44456
wsJoinServerCli wsExDbCli;				// ExDB, port 55906


CDirPath		gDirPath;
MapClass		MapC[MAX_MAP];
CMonsterAttr	gMAttr;
CMonsterSetBase	gMSetBase;
classdef		DCInfo;
CWhisperCash	WhisperCash;
PartyClass		gParty;
CDbSave			gDbSave;
WzUdp			gUdpSoc;

WzUdp			gUdpSocCE;		// Chaos Event 
WzUdp			gUdpSocCER;		// Chaos Event Recv

CGuildClass		Guild;
CDragonEvent*	DragonEvent;
CAttackEvent*   AttackEvent;
// 0.96.40: the 13 bags (12 files) are (re)created by ReadEventItemBags (0x0048E9A0). S5.4 names;
// address of the pointer in the binary alongside.
CItemBag	*   LuckboxItemBag = NULL;		// 0x062FE650 eventitembag.txt
CItemBag	*   Mon55 = NULL;				// 0x062FE64C eventitembag2.txt
CItemBag	*   Mon53 = NULL;				// 0x062FE648 eventitembag3.txt
CItemBag	*   StarOfXMasItemBag = NULL;	// 0x0704E18C eventitembag4.txt
CItemBag	*   FireCrackerItemBag = NULL;	// 0x0704E190 eventitembag5.txt
CItemBag	*   HeartOfLoveItemBag = NULL;	// 0x0704E194 eventitembag5.txt (the 5 again)
CItemBag	*   GoldMedalItemBag = NULL;	// 0x0704E198 eventitembag6.txt
CItemBag	*   SilverMedalItemBag = NULL;	// 0x0704E19C eventitembag7.txt
// 0x0704E1A0: no reference at all in the binary (in S5.4 EventChipItemBag is here).
CItemBag	*   GoldGoblenItemBag = NULL;	// 0x0704E1A4 eventitembag8.txt
CItemBag	*   TitanItemBag = NULL;		// 0x0704E1A8 eventitembag9.txt
CItemBag	*   GoldDerconItemBag = NULL;	// 0x0704E1AC eventitembag10.txt
CItemBag	*   DevilLizardKingItemBag = NULL;	// 0x0704E1B0 eventitembag11.txt
CItemBag	*   KanturItemBag = NULL;		// 0x0704E1B4 eventitembag12.txt
CMsg			lMsg;	// 공용 메시지

NSerialCheck	gNSerialCheck[MAX_OBJECT]; 


#define MAX_BATTLESOCCERGROUND		1	// 0.96.40 (0x0048AACB, 0x0048B19B, 0x0048B2DB): a single field; 0.78.02 had 10
CBattleSoccer*  gBSGround[MAX_BATTLESOCCERGROUND];

DWORD			gLevelExperience[MAX_LEVEL];					// 레벨당 경험치
char			szClientVersion[5] = {'0','0','0','0','0'};				// 게임서버에 접속 가능한 클라이언트 버젼
char			szGameServerExeSerial[20];						// 게임서버에 접속 가능한 시리얼 번호
char			szServerName[51];								// 현재 서버의 이름
char			szItemTextFileName[256];							// 아이템 정보 텍스트 파일 이름
char			szSkillTextFileName[256];						// 스킬 정보 텍스트 파일 이름
char			szCommonlocIniFileName[256];					// 국가별 ini 파일 정보 파일 이름
BOOL			SpeedHackPlayerBlock=0;							// 스피드핵 사용자를 블럭시킬것인지
BOOL			bCanTrade =	TRUE;								// 거래를 가능하게 할건지..
BOOL			bCanWarehouseLock = TRUE;						// 0.96.40 (0x005135FC): warehouse lock; it is 1 and the binary never writes it
BOOL			bCanChaosBox = TRUE;							// 카오스 박스 사용 가능하게 할건지..
BOOL			bCanConnectMember = FALSE;						// 접속 가능한 멤버를 구성할 것인지..

// 0.96.40: the 17 values from 0x00513600.
int				MapMinUserLevel[MAX_MAP]={0, 20, 15, 10, 80, 0, 0, 60, 130, 0, 160, 10, 36, 80, 130, 170, 210};	// 맵에 진입할수 있는 최소 유저 레벨

DWORD dwgCheckSum[1024];
char connectserverip[20];
int  connectserverport;
WORD gGameServerCode;	// 0x062D1AFC: WORD no 0.96.40
int	 gPkTime;
int  gEvent1=0;
int  gMonsterHp=0;
int  gMerryXMasNpcEvent=0;
int  gHappyNewYearNpcEvent=0;
int	 gLootingTime=3;
int  gPkItemDrop=1;
int  gItemDropPer=10;
int	 gEvent1ItemDropTodayCount=0;
int	 gEvent1ItemDropTodayMax=1;
int  gEvent1ItemDropTodayPercent=10000000;
int  gLanguage=0;
int  gCharacterDeleteMinLevel=40;
BOOL gCreateCharacter=1;
BOOL gGuildCreate=1;
BOOL gGuildDestroy=1;
int	 gGuildCreateLevel=100;
DWORD gItemNumberCount;
BOOL gItemSerialCheck=1;
float gAddExperience=1;
BOOL gChaosEvent=0;
char gChaosEventServerIp[20] = "";
char gStalkProtocolId[MAX_IDSTRING+1]="";
BOOL gStalkProtocol;
DWORD  gAttackEventRegenTime;
BOOL gNonPK=0;
int  gYear;




// 0.96.40: globals of the new GsReadCommonServerInfo keys (0x0048C2E0). Name and type from S5.4;
// the address and initial value are the binary's.
char			szKorItemTextFileName[256];	// 0x062D3018
char			szKorSkillTextFileName[256];	// 0x062D2F18
char			szQuestTextFileName[256];	// 0x062D2C18
BOOL	gXMasEvent = 0;	// 0x0704E24C
int	g_XMasEvent_StarOfXMasDropRate = 5000;	// 0x00513678
int	g_XMasEvent_ItemDropRateForStarOfXMas = 2;	// 0x0051367C
BOOL	gFireCrackerEvent = 0;	// 0x0704E250
int	gFireCrackerDropRate = 5000;	// 0x00513680
int	g_ItemDropRateForgFireCracker = 2;	// 0x00513684
int	gOnlyFireCrackerEffectUse = 0;	// 0x062D1AE4
BOOL	gHeartOfLoveEvent = 0;	// 0x0704E254
int	gHeartOfLoveDropRate = 5000;	// 0x00513688
int	g_ItemDropRateForgHeartOfLove = 2;	// 0x0051368C
BOOL	gDevilSquareEvent = 0;	// 0x0704E260
int	gEyesOfDevilSquareDropRate = 2;	// 0x005136AC
int	gKeyOfDevilSquareDropRate = 3;	// 0x005136B0
int	gZenDurationTime = 30;	// 0x00513700
BOOL	gMedalEvent = 0;	// 0x0704E258
int	gGoldMedalDropRate = 2;	// 0x00513690
int	gSilverMedalDropRate = 2;	// 0x00513694
int	g_ItemDropRateForGoldMedal = 2;	// 0x00513698
int	g_ItemDropRateForSilverMedal = 2;	// 0x0051369C
BOOL	gEventChipEvent = 0;	// 0x0704E25C
int	gBoxOfGoldDropRate = 2;	// 0x005136A0
int	g_ItemDropRateForBoxOfGold = 2;	// 0x005136A4
int	g_EventChipDropRateForBoxOfGold = 50;	// 0x005136A8
DWORD	gAttackSpeedTimeLimit = 500;	// 0x005136D8
int	bIsIgnorePacketSpeedHackDetect = 0;	// 0x0704E26C
DWORD	gHackCheckCount = 5;	// 0x005136DC
int	gMinimumAttackSpeedTime = 200;	// 0x005136E4
int	gDetectedHackKickCount = 10;	// 0x005136E8
int	gIsKickDetecHackCountLimit = 0;	// 0x0704E270
int	gNotAttackAreaKickCount = 0;	// 0x062D1AE0
int	gIsKickNotAttackAreaCountLimit = 0;	// 0x062D1ADC
BOOL	gIsEledoradoEvent = 0;	// 0x0704E274
DWORD	gEledoradoGoldGoblenRegenTime = 60;	// 0x005136EC
DWORD	gEledoradoTitanRegenTime = 60;	// 0x005136F0
DWORD	gEledoradoGoldDerconRegenTime = 240;	// 0x005136F4
DWORD	gEledoradoDevilLizardKingRegenTime = 120;	// 0x005136F8
DWORD	gEledoradoDevilTantarosRegenTime = 120;	// 0x005136FC
int	gEledoradoGoldGoblenItemDropRate = 0;	// 0x062D1A48
int	gEledoradoTitanItemDropRate = 0;	// 0x062D1A44
int	gEledoradoGoldDerconItemDropRate = 0;	// 0x062D1A40
int	gEledoradoDevilLizardKingItemDropRate = 0;	// 0x062D1A3C
int	gEledoradoDevilTantarosItemDropRate = 0;	// 0x062D1A38
int	gEledoradoGoldGoblenExItemDropRate = 0;	// 0x062D1A34
int	gEledoradoTitanExItemDropRate = 0;	// 0x062D1A30
int	gEledoradoGoldDerconExItemDropRate = 0;	// 0x062D1A2C
int	gEledoradoDevilLizardKingExItemDropRate = 0;	// 0x062D1A28
int	gEledoradoDevilTantarosExItemDropRate = 0;	// 0x062D1A24
BOOL	gWriteChatLog = 0;	// 0x0704E278
BOOL	gDisconnectHackUser = 0;	// 0x0704E27C
BOOL	gUseNPGGChecksum = 0;	// 0x062D1A20
float	gDecTimePerAttackSpeed = 5.33f;	// 0x005136E0
int	gSpeedHackPenalty = 0;	// 0x0704E1C4
int	gDQChaosSuccessRateLevel1 = 40;	// 0x005136B4
int	gDQChaosSuccessRateLevel2 = 40;	// 0x005136B8
int	gDQChaosSuccessRateLevel3 = 30;	// 0x005136BC
int	gDQChaosSuccessRateLevel4 = 30;	// 0x005136C0
BOOL	g_bBloodCastle = 1;	// 0x005136C4
BOOL	g_bStoneItemDrop = 0;	// 0x0704E268 (lido no CBloodCastle::LoadItemDropRate)
int	g_iBloodCastle_StartHour = 1;	// 0x005136C8
int	g_iAngelKingsPaperDropRate = 10;	// 0x005136D0
int	g_iBloodBoneDropRate = 20;	// 0x005136D4
int	g_iStoneDropRate = 50;	// 0x005136CC
BOOL	gWriteSkillLog = 0;	// 0x0704E264
int	DevilSquareEventConnect = 0;	// 0x0704E17C
BOOL	IsDevilSquareEventConnected = 0;	// 0x0704E180
BOOL	IsEventChipServerConnected = 0;		// 0x0704E188
char	gDevilSquareEventServerIp[20] = "";	// 0x0704E200
int	EventChipServerConnect = 0;	// 0x0704E184
char	gEventChipServerIp[20] = "";	// 0x0704E228
int	gApplyHeroSystem = 0;	// 0x0704E1C0
int	gEnableBattleSoccer = 1;	// 0x00513644
int	gEnableEventNPCTalk = 0;	// 0x0704E1C8
int	gEnableServerDivision = 0;	// 0x0704E1CC

CSimpleModulus g_SimpleModulusCS;
CSimpleModulus g_SimpleModulusSC;


extern int		gCurPaintPlayer;
extern int		gObjTotalUser;
extern int		gObjMonCount;

void GameMonsterAllAdd();
void ReadCommonServerInfo();
void ReadServerInfo();
void ReadEventItemBags();
void CheckSumFileLoad(char *name);


void gSetDate()
{
	struct tm *today;
	time_t ltime;
	
	time( &ltime );
	today = localtime( &ltime );
	
	today->tm_year += 1900;
	gYear = today->tm_year;
}

BOOL gJoomin15Check(char * szJN)
{
	int  tyear=1900;
	char szTyear[3]="";
	
	if( szJN[6] == '3' || szJN[6] == '4' )
		tyear = 2000;
	
	memcpy(szTyear, szJN, 2);
	tyear += atoi(szTyear);
	
	if( (gYear-15) < tyear )
	{
		return FALSE;
	}
	return TRUE;
}

//----------------------------------------------------------------------------
// 게임서버에 사용되는 각종 구조체 및 데이터를 초기화 한다.
void GameMainInit(HWND hWnd)
{	
	int n;

	srand( (unsigned)time( NULL ) );

	ReadServerInfo();
	LogInit(LOG_PRINT);		// Log 기록용 함수 초기화
	gSetDate();


	gDirPath.SetFirstPath("c:\\Muproject\\data\\");
#if (LOCALCONNECT == 0 ) 
	gDirPath.SetFirstPath("M:\\");
#endif

#if (TESTSERVER == 1 )
	gDirPath.SetFirstPath("c:\\Muproject\\data\\");
#endif

	gDirPath.SetFirstPath("M:\\");
	
	ReadCommonServerInfo();

	// 0.96.40 (0x0048A03B): with server division on, warns at startup
	if( gEnableServerDivision ) MessageBox(NULL, "서버분할이 가능한 서버입니다.", "Warning", MB_OK);

	if( gUdpSoc.CreateSocket() == FALSE ){ MsgBox("UDP Socket create error"); return; }
	if( gUdpSocCER.CreateSocket() == FALSE ){ MsgBox("UDP Socket create error"); return; }
	gUdpSocCER.RecvSet(60006);
	gUdpSocCER.Run();
	
	if( gUdpSocCE.CreateSocket() == FALSE ){ MsgBox("UDP Socket create error"); return; }

	gUdpSocCER.SetProtocolCore(ChaosEventProtocolCore);
	gUdpSocCE.SetProtocolCore(ChaosEventProtocolCore);
	
	if( !SPEEDHACK_CHECK ) MsgBox(lMsg.Get(210));

	#if (LOCALCONNECT == 1 )  
		MsgBox(lMsg.Get(418));
	#endif
	if( DATANOSAVE == 1 )
	{
		MsgBox("주의!! 캐릭터 데이터를 저장하지 않습니다.");
	}

	gObjInit();

	// 배틀 사커 정보 세팅
	for( n=0; n<MAX_BATTLESOCCERGROUND; n++)
	{
		gBSGround[n] = new CBattleSoccer;		
		gBSGround[n]->m_BlueTeam = NULL;
		gBSGround[n]->m_RedTeam = NULL;
	}
	gBSGround[0]->SetBattleType(BT_SOCCER);
	gBSGround[0]->SetGroundRect(6, 54, 141, 70, 180);
	gBSGround[0]->SetGoalLeftRect(60, 139, 64, 140);
	gBSGround[0]->SetGoalRightRect(60, 181, 64, 182);	


	
	gMSetBase.LoadSetBase(gDirPath.GetNewPath("MonsterSetBase.txt"));
	gMAttr.LoadAttr(gDirPath.GetNewPath("Monster.txt"));
	g_MonsterItemMng.Init();	// 0.96.40 (0x0040BF50): drop lists by monster level
	gGateC.Load(gDirPath.GetNewPath("gate.txt"));
	
	gLevelExperience[0] = 0;	
	int LevelOver_N=1;
	for( n=1; n<MAX_LEVEL; n++)
	{
		gLevelExperience[n] = (9+n)*n*n*10;
		if( n > 255 )
		{
			gLevelExperience[n] += (9+LevelOver_N)*LevelOver_N*LevelOver_N*1000;
			LevelOver_N++;
		}		
		//LogAdd("%3d   %u      %u", n, gLevelExperience[n], gLevelExperience[n]-gLevelExperience[n-1]);
	}

	char MapAttrName[MAX_MAP][15] = {
		"terrain1.att",		// 로랜시아
		"terrain2.att",		// 던전 
		"terrain3.att",		// 데비아스
		"terrain4.att",		// 노리아
		"terrain5.att",		// 로스트 타워
		"terrain6.att",		//
		"terrain7.att",		//
		"terrain8.att",		//
		// 0.96.40 (GameMainInit, 0x0048A309): 17 names; the six Blood Castle bridges (11 to 16)
		// all use terrain12.att.
		"terrain9.att",
		"terrain10.att",
		"terrain11.att",
		"terrain12.att",
		"terrain12.att",
		"terrain12.att",
		"terrain12.att",
		"terrain12.att",
		"terrain12.att",
	};
	
	for( n=0; n<MAX_MAP; n++)
	{
		MapC[n].ItemInit();
		MapC[n].LoadMapAttr(gDirPath.GetNewPath(MapAttrName[n]), n);
	}

	DCInfo.Init();	
	ShopDataLoad();	
	wsGServer.CreateSocket(hWnd);
	wsJServerCli.CreateSocket(hWnd);
	wsDataCli.CreateSocket(hWnd);
	// 0.96.40 (GameMainInit, 0x0048A6C9..0x0048A706): five CreateSocket in a row; the two extra
	// are the Ranking Server's and the Event Server's. The ExDB one is created in cDBSMng.Connect.
	wsRServerCli.CreateSocket(hWnd);
	wsEvenChipServerCli.CreateSocket(hWnd);
	GameServerInfoSend();
	GameMonsterAllAdd();
	acceptIP.Load(gDirPath.GetNewPath("Iplist.dat"));
	ConMember.Load(gDirPath.GetNewPath("ConnectMember.txt"));

	DragonEvent = new CDragonEvent;
	if( DragonEvent == NULL )
	{
		MsgBox("CDragonEvent %s", lMsg.Get(110));
		return;
	}

	AttackEvent = new CAttackEvent;
	if( AttackEvent == NULL )
	{
		MsgBox("AttackEvent %s", lMsg.Get(110));
		return;
	}

	GCTeleportSend(&gObj[0], 1, 1, 1, 2, 3);
}

// 비어있는 경기장을 리턴한다.
int gCheckBlankBattleGround()	// 0x0048AAB0
{
	for( int n=0; n<MAX_BATTLESOCCERGROUND; n++)
	{
		if( gBSGround[n]->GetUsed() == FALSE )
		{
			return n;
		}
	}
	// 0.96.40 (0x0048AAEB): with no free slot returns 0xFF, not -1.
	return 0xFF;
}

// 사용중인 경기장의 사용자들에게 현재 시간을 알린다.
int gCheckBattleGroundTimer()	// 0x0048AB10
{
	int time=0;
	int  i;

	// 0.96.40 (0x0048AB20): returns 0 right at the start; the body below is dead code.
	return 0;

	for( int n=0; n<MAX_BATTLESOCCERGROUND; n++)
	{	
		if( gBSGround[n]->GetUsed() == TRUE )
		{
			time = gBSGround[n]->GetTimer();
			//wsprintf(szTemp, "현재 시간 %d",time);

			if( gBSGround[n]->m_BlueTeam == NULL ) return 0;
			if( gBSGround[n]->m_RedTeam == NULL ) return 0;

			if( gBSGround[n]->m_BlueTeam )
			{
				for( i=0; i<MAX_GUILD; i++)
				{
					int index = gBSGround[n]->m_BlueTeam->Index[i];					
					if( index != -1 )
					{
						//GCServerMsgStringSend(szTemp, index, 1);
						GCTimeViewSend(index, time);
					}
				}
			}
			if( gBSGround[n]->m_RedTeam )
			{
				for( i=0; i<MAX_GUILD; i++)
				{
					int index = gBSGround[n]->m_RedTeam->Index[i];					
					if( index != -1 )
					{
						//GCServerMsgStringSend(szTemp, index, 1);
						GCTimeViewSend(index, time);
					}
				}
			}
		}
	}	
	return time;
}


void gBattleGroundEnable(int n, int enable)	// 0x0048ACC0
{
	if( enable == 1 )
	{
		gBSGround[n]->Enable(enable);
		gBSGround[n]->SetTimer(1000*60*10);	// 10분 세팅
	}
	else
	{
		// 0.96.40 (0x0048ACC0): no log.
		gBSGround[n]->Enable(0);
		gBSGround[n]->SetTeamMaster(0, "none");
		gBSGround[n]->SetTeamMaster(1, "none");
		gBSGround[n]->m_RedTeam = NULL;
		gBSGround[n]->m_BlueTeam = NULL;
	}
}


void gSetBattleTeamMaster(int ground, int team, char * szname, LPGUILD_INFO lpGuild)	// 0x0048AD90
{
	gBSGround[ground]->SetTeamMaster(team, szname);
	gBSGround[ground]->SetTeamName(team, lpGuild->Name);
	if( team == 0 ) gBSGround[ground]->m_RedTeam = lpGuild;
	else gBSGround[ground]->m_BlueTeam = lpGuild;

}

void gBattleGetTeamPosition(int ground, int team, SHORT & X, SHORT & Y)	// 0x0048AE20
{
	int w, h;
	
	w = gBSGround[ground]->m_rect.right-gBSGround[ground]->m_rect.left;
	h = gBSGround[ground]->m_rect.bottom-gBSGround[ground]->m_rect.top;

	if( w < 1 ) w = 1;
	if( h < 1 ) h = 1;

	X = gBSGround[ground]->m_rect.left+(rand()%w);
	Y = gBSGround[ground]->m_rect.top+(rand()%h);
}

char *GetBattleTeamName(int ground, int team)	// 0x0048AEF0
{
	return gBSGround[ground]->GetTeamName(team);

}

void SetBattleTeamScore(int ground, int team, int score)	// 0x0048AF20
{
	gBSGround[ground]->SetScore(team, score);
}

int GetBattleTeamScore(int ground, int team)	// 0x0048AF50
{
	return gBSGround[ground]->GetScore(team);
}

void BattleSoccerGoalStart(int ground)	// 0x0048AF80
{
	gBSGround[ground]->SetGoalMove(1);
}

void BattleSoccerGoalEnd(int ground)	// 0x0048AFB0
{
	gBSGround[ground]->SetGoalMove(0);
}


int GetBattleSoccerGoalMove(int ground)	// 0x0048AFE0
{
	return gBSGround[ground]->GetGoalMove();
}
// 전투축구 점수 업데이트
// team은 골대를 가진 팀 번호 (골대)
BOOL gBattleSoccerScoreUpdate(int ground, int team)	// 0x0048B010
{
	int score=20;
	int totalscore=1;
	LPGUILD_INFO lpGuild;
	LPGUILD_INFO lpTargetGuild;
	BYTE bGoalTeam;

	if( team == 0 ) {
		lpGuild = gBSGround[ground]->m_BlueTeam;
		lpTargetGuild = gBSGround[ground]->m_RedTeam;
		bGoalTeam = 1;
	}
	else {
		lpGuild = gBSGround[ground]->m_RedTeam;
		lpTargetGuild = gBSGround[ground]->m_BlueTeam;
		bGoalTeam = 0;
	}

	if( lpGuild == NULL )
	{
		return FALSE;
	}

	if( gObjGuildWarProc(lpGuild, lpTargetGuild, score) == 1 )
	{
		if( lpGuild->WarType == BTT_SOCCER )
		{
			gObjGuildWarEndSend(lpGuild, lpTargetGuild, 0x01, 0x00);
			gBattleGroundEnable(lpGuild->BattleGroundIndex, 0);
			gObjGuildWarEnd(lpGuild, lpTargetGuild);
			cManager.BattleInfoSend(GetBattleTeamName(0, 0), 255, GetBattleTeamName(0, 1), 255);			
			/*lpGuild->WarDeclareState = 0;
			lpGuild->WarState		 = 0;
			LogAdd("길드 전투 종료 메시지 : %s", lpGuild->Name);
			
			if( lpTargetGuild != NULL )
			{
				lpTargetGuild->WarDeclareState	= 0;
				lpTargetGuild->WarState			= 0;
				LogAdd("길드 전투 종료 메시지 : %s", lpTargetGuild->Name);
				LPGUILD_INFO	lpTguild;
				
				lpTguild = lpGuild->lpTargetGuildNode;
				lpGuild->lpTargetGuildNode = NULL;
				lpTguild->lpTargetGuildNode = NULL;
			}
			else 
			{
				lpGuild->lpTargetGuildNode = NULL;
			}
			*/
		}
	}

	/*
	lpGuild->PlayScore += score;

	char szTemp[256];

	wsprintf(szTemp,"골~~~인!! %s 팀이 %d점을 획득하였습니다", lpGuild->Name, score);
	
	//GCServerMsgStringSend(szTemp, aIndex, BYTE type);
	//GCServerMsgStringSend("", , BYTE type);
	
	if( lpGuild->PlayScore >= 100  ) // 게임 종료
	{		
		LPOBJECTSTRUCT	lpObj = (LPOBJECTSTRUCT)&gObj[lpGuild->Index[0]];
		
		gObjGuildWarEndSend(lpObj, 0x01, 0x00);
		//DGGuildScoreUpdate(lpObj->lpGuild->Name, lpObj->lpGuild->TotalScore);
		//DGGuildScoreUpdate(lpTargetObj->lpGuild->Name, lpTargetObj->lpGuild->TotalScore);
	}
	else
	{
		for( n=0; n<MAX_GUILD; n++)
		{
			if( lpGuild->Use[n] )
			{
				if( lpGuild->Index[n] >=0 )
				{
					GCGuildWarScore(lpGuild->Index[n]);
					GCServerMsgStringSend(szTemp, lpGuild->Index[n], 1);
				}
			}
		}
		for( n=0; n<MAX_GUILD; n++)
		{
			if( lpGuild->lpTargetGuildNode!= NULL )
			{
				if( lpGuild->lpTargetGuildNode->Use[n] )
				{
					if( lpGuild->lpTargetGuildNode->Index[n] >=0 )
					{
						GCGuildWarScore(lpGuild->lpTargetGuildNode->Index[n]);
						//GCGoalSend(lpGuild->lpTargetGuildNode->Index[n], bGoalTeam);
						GCServerMsgStringSend(szTemp, lpGuild->lpTargetGuildNode->Index[n], 1);
					}
				}
			}
		}
	}
	wsprintf(szTemp, "%s ( %d ) VS %s ( %d )",lpGuild->Name, lpGuild->PlayScore, lpGuild->lpTargetGuildNode->Name, lpGuild->lpTargetGuildNode->PlayScore);
	cManager.ManagerSendData(szTemp, 1);
	*/
	return TRUE;
}

// 골을 체크한다.
int gCheckGoal(int x, int y, int & ground)	// 0x0048B180
{
	for( int n=0; n<MAX_BATTLESOCCERGROUND; n++)
	{
		if( gBSGround[n]->m_Set == TRUE )
		{
			if( x >= gBSGround[n]->m_GoalLeft.left && x <= gBSGround[n]->m_GoalLeft.right &&
				y >= gBSGround[n]->m_GoalLeft.top  && y <= gBSGround[n]->m_GoalLeft.bottom )
			{
				ground = n;
				return 0;
			}
			if( x >= gBSGround[n]->m_GoalRight.left && x <= gBSGround[n]->m_GoalRight.right &&
				y >= gBSGround[n]->m_GoalRight.top  && y <= gBSGround[n]->m_GoalRight.bottom )
			{
				ground = n;
				return 1;
			}
		}
	}
	return -1;
}

// 해당 오브젝트가 경기장에 있는지 체크해준다.
// 
int gCheckBattleGround(LPOBJECTSTRUCT lpObj)	// 0x0048B2C0
{

	for( int n=0; n<MAX_BATTLESOCCERGROUND; n++)
	{
		if( gBSGround[n]->m_Set == TRUE )
		{
			if( lpObj->X >= gBSGround[n]->m_rect.left && lpObj->X <= gBSGround[n]->m_rect.right &&
				lpObj->Y >= gBSGround[n]->m_rect.top  && lpObj->Y <= gBSGround[n]->m_rect.bottom )
			{
				return n;
			}
			if( lpObj->X >= gBSGround[n]->m_GoalLeft.left && lpObj->X <= gBSGround[n]->m_GoalLeft.right &&
				lpObj->Y >= gBSGround[n]->m_GoalLeft.top  && lpObj->Y <= gBSGround[n]->m_GoalLeft.bottom )
			{
				return n;
			}
			if( lpObj->X >= gBSGround[n]->m_GoalRight.left && lpObj->X <= gBSGround[n]->m_GoalRight.right &&
				lpObj->Y >= gBSGround[n]->m_GoalRight.top  && lpObj->Y <= gBSGround[n]->m_GoalRight.bottom )
			{
				return n;
			}
		}
	}
	return -1;
}

void GraphPaint(HWND hWnd)
{
	HDC hdc = GetDC(hWnd);
	RECT rect;
	int  val[10];
	HBRUSH colBrush[4];

	colBrush[0] = (HBRUSH)CreateSolidBrush(RGB(100,100,100));
	colBrush[1] = (HBRUSH)CreateSolidBrush(RGB(200,100,100));
	colBrush[2] = (HBRUSH)CreateSolidBrush(RGB(200,200,200));
	colBrush[3] = (HBRUSH)CreateSolidBrush(RGB(200,200,100));
 
	// Class,Str,Dex,Vit,Energy,Life,Mana,LevelLife,LevelMana,VitalityToLife,EnergyToMana 
	for( int n=0; n<4; n++)
	{
		val[0] = DCInfo.DefClass[n].Strength;
		val[1] = DCInfo.DefClass[n].Dexterity;
		val[2] = DCInfo.DefClass[n].Vitality;
		val[3] = DCInfo.DefClass[n].Energy;
		val[4] = (int)(DCInfo.DefClass[n].Life);
		val[5] = (int)(DCInfo.DefClass[n].Mana);
		val[6] = (int)(DCInfo.DefClass[n].LevelLife*10);
		val[7] = (int)(DCInfo.DefClass[n].LevelMana*10);
		val[8] = (int)(DCInfo.DefClass[n].VitalityToLife*10);
		val[9] = (int)(DCInfo.DefClass[n].EnergyToMana*10);

		for( int i=0; i<10; i++)
		{
			rect.left = 0+(i*45)+(n*10);
			rect.right = 10+(i*45)+(n*10);
			rect.top  = 0;
			rect.bottom = val[i];
			FillRect(hdc, &rect, (HBRUSH)colBrush[n]);
		}
	}
	ReleaseDC(hWnd, hdc);

	DeleteObject(colBrush[0]);
	DeleteObject(colBrush[1]);
	DeleteObject(colBrush[2]);
	DeleteObject(colBrush[3]);
	DeleteObject(colBrush[4]);

}

// 모든 몬스터를 세팅한다.
void GameMonsterAllAdd()
{
	int result;

	gCurPaintPlayer = 0;
	for( int n=0; n<gMSetBase.m_Count; n++)
	{
		// 0.96.40 (0x0048B820): the Devil Square (map 9) and Blood Castle (11 to 16) monsters are
		// placed by the event itself; from Blood Castle only the Archangel (232) goes in here.
		if( gMSetBase.m_Mp[n].m_MapNumber == 9 )
			continue;

		if( gMSetBase.m_Mp[n].m_MapNumber >= 11 && gMSetBase.m_Mp[n].m_MapNumber < 17 )
		{
			if( gMSetBase.m_Mp[n].m_Type != 232 )
				continue;
		}

		result = gObjAdd();

		if( result >= 0 )
		{
			gObjSetPosMonster(result, n);
			gObjSetMonster(result, gMSetBase.m_Mp[n].m_Type);
			gCurPaintPlayer++;

			if( gObj[result].MapNumber >= 11 && gObj[result].MapNumber < 17 && gObj[result].Class == 232 )
			{
				gObj[result].m_cBloodCastleIndex = gObj[result].MapNumber - 11;
			}
		}
	}

	// 0.96.40: here the binary calls g_DevilSquare.Init() (0x0042E690),
	// g_BloodCastle.LoadItemDropRate() (0x00492730) and g_BloodCastle.Init(g_bBloodCastle)
	// (0x00491C60, T47).
	g_DevilSquare.Init();
	g_BloodCastle.LoadItemDropRate();
	if( g_bBloodCastle )
		g_BloodCastle.Init(true);
	else
		g_BloodCastle.Init(false);
}

// 모든 몬스터를 세팅한다.
void GameMonsterAllCloseAndReLoad()
{
	// 0.96.40 (0x0048BA40): only the monster range (0x1068); summons stay.
	for( int n=0; n<MAX_MONSTER; n++)
	{
		if( gObj[n].Type == OBJTYPE_MONSTER || gObj[n].Type == OBJTYPE_NPC )
		{
			gObjDel(n);
		}
	}

	gMAttr.LoadAttr(gDirPath.GetNewPath("Monster.txt"));
	g_MonsterItemMng.Init();	// 0.96.40 (0x0040BF50): drop lists by monster level
	gMSetBase.LoadSetBase(gDirPath.GetNewPath("MonsterSetBase.txt"));
	
	gObjMonCount	= 0; 
	GameMonsterAllAdd();
}


//----------------------------------------------------------------------------
// 게임서버에 사용된 정보들을 종료시킨다.
// 0.96.40 (0x0048BB20): LogClose last (0.78.02 called it first), so the log keeps
// working during shutdown.
void GameMainFree()
{
	gDbSave.End();
	GDGameServerInfoSave();
	gObjEnd();

	for( int n=0; n<MAX_BATTLESOCCERGROUND; n++)
	{
		delete gBSGround[n];
	}
	LogClose();
}

//----------------------------------------------------------------------------
// 인증서버에 접속한다.
BOOL GMJoinServerConnect(char* ConnectServer, DWORD wMsg)
{
	BOOL  result;
	
	wsJServerCli.SetProtocolCore( SProtocolCore );
	result = wsJServerCli.Connect(ConnectServer, JoinServerPort, wMsg);
	if( result == FALSE ) return FALSE;
	
	GJServerLogin(); // 게임서버에 로그인 정보를 보낸다.
	LogAdd(lMsg.Get(401), ConnectServer);
	return TRUE;
}

//----------------------------------------------------------------------------
// 데이터서버에 접속한다.
BOOL GMDataServerConnect(char *ConnectServer, DWORD wMsg)
{
	BOOL result;

	wsDataCli.SetProtocolCore(DataServerProtocolCore);
	result = wsDataCli.Connect(ConnectServer, DataServerPort, wMsg);
	if( result == FALSE ) 
	{
		LogAdd(lMsg.Get(403), ConnectServer, DataServerPort);
		return FALSE;
	}
	
	DataServerLogin(0);

	LogAdd(lMsg.Get(402), ConnectServer, DataServerPort);
	return TRUE;
}

//----------------------------------------------------------------------------
// 0.96.40 (0x0048BC50): Ranking Server (Devil Square and Blood Castle). Does not send login.
BOOL GMRankingServerConnect(char* RankingServer, DWORD wMsg)
{
	BOOL  result;

	wsRServerCli.SetProtocolCore( DevilSquareEventProtocolCore );
	result = wsRServerCli.Connect(RankingServer, 44455, wMsg);
	if( result == FALSE ) return FALSE;

	LogAdd("RankingServer Connect IP [ %s ]", RankingServer);
	return TRUE;
}

// 0.96.40 (0x0048BCC0): Event Server (EventChip, Rena, Stone). Does not send login.
BOOL GMEventChipServerConnect(char* ServerIP, DWORD wMsg)
{
	BOOL  result;

	wsEvenChipServerCli.SetProtocolCore( EventChipEventProtocolCore );
	result = wsEvenChipServerCli.Connect(ServerIP, 44456, wMsg);
	if( result == FALSE ) return FALSE;

	LogAdd("EventChip Connect IP [ %s ]", ServerIP);
	return TRUE;
}

// 0.96.40 (0x0048BE00): ExDB, on fixed port 55906.
BOOL ExDataServerConnect(char *ConnectServer, DWORD wMsg)
{
	BOOL result;

	wsExDbCli.SetProtocolCore(ExDataServerProtocolCore);
	result = wsExDbCli.Connect(ConnectServer, 55906, wMsg);
	if( result == FALSE )
	{
		LogAdd(lMsg.Get(403), ConnectServer, 55906);
		return FALSE;
	}
	ExDataServerLogin();
	return TRUE;
}

//----------------------------------------------------------------------------
// 인증을 마쳤을때, 이 함수를 이용해 서버 소켓을 생성한다.
BOOL GameMainServerCreate(DWORD sMsg, DWORD cMsg)
{	
	gDbSave.Begin();
	LogAdd(lMsg.Get(404),GameServerPort);
	return TRUE;
}

//----------------------------------------------------------------------------
// 게임서버 메시지 (사용자 접속을 처리한다)
// 0.96.40 (0x0048BEE0): empty. Only reads LOWORD(lParam) into a local and returns; the 0.78.02
// accept via winsock message is gone (accept is done by IOCP).
void GMServerMsgProc(WPARAM wParam, LPARAM lParam)
{
	int event = LOWORD(lParam);
}

//----------------------------------------------------------------------------
// 게임서버에서 클라이언트와의 메시지 처리
void GMClientMsgProc(WPARAM wParam, LPARAM lParam)
{	
	WPARAM wp=wParam;
	LPARAM lp=lParam;

	switch( WSAGETSELECTEVENT( lParam ) )
	{
	case FD_READ :
		wsGServer.DataRecv(wParam);
		break;
	case FD_WRITE :
		wsGServer.FDWRITE_MsgDataSend((SOCKET)wParam);
		break;
	case FD_CLOSE :
		{
			//int index = wsGServer.GetSocketIndex((SOCKET)wParam);
			int index = gObjGetSocket( wParam );
			if( index >= 0 ) 
			{
				//wsGServer.Close(gObj[index].m_socket);
				//gObjDel((short)index);
				//CloseClient ( index );
			}
		}
		break;
	}
}

//----------------------------------------------------------------------------
// 인증서버와의 통신 메시지 처리
void GMJoinClientMsgProc(WPARAM wParam, LPARAM lParam)
{
	switch( WSAGETSELECTEVENT( lParam ) )
	{
	case FD_READ :
		wsJServerCli.DataRecv();
		break;
	case FD_WRITE :
		wsJServerCli.FDWRITE_MsgDataSend();
		break;
	case FD_CLOSE :
		LogAddC(LOGC_RED, lMsg.Get(405));
		SendMessage(ghWnd, WM_CLOSE, 0,0);		
		break;
	}
}

// 0.96.40 (0x0048C040)
void GMRankingClientMsgProc(WPARAM wParam, LPARAM lParam)
{
	switch( WSAGETSELECTEVENT( lParam ) )
	{
	case FD_READ :
		wsRServerCli.DataRecv();
		break;
	case FD_WRITE :
		wsRServerCli.FDWRITE_MsgDataSend();
		break;
	case FD_CLOSE :
		IsDevilSquareEventConnected = FALSE;
		break;
	}
}

// 0.96.40 (0x0048C0B0)
void GMEventChipClientMsgProc(WPARAM wParam, LPARAM lParam)
{
	switch( WSAGETSELECTEVENT( lParam ) )
	{
	case FD_READ :
		wsEvenChipServerCli.DataRecv();
		break;
	case FD_WRITE :
		wsEvenChipServerCli.FDWRITE_MsgDataSend();
		break;
	case FD_CLOSE :
		IsEventChipServerConnected = FALSE;
		break;
	}
}

// 0.96.40 (0x0048C120): if ExDB drops, it only closes the socket; the 10 s timer (cDBSMng.Connect) reconnects.
void ExDataClientMsgProc(WPARAM wParam, LPARAM lParam)
{
	switch( WSAGETSELECTEVENT( lParam ) )
	{
	case FD_READ :
		wsExDbCli.DataRecv();
		break;
	case FD_WRITE :
		wsExDbCli.FDWRITE_MsgDataSend();
		break;
	case FD_CLOSE :
		LogAddC(LOGC_RED, lMsg.Get(406));
		wsExDbCli.Close();
		break;
	}
}

//----------------------------------------------------------------------------
// 데이터 서버와의 통신 메시지 처리
void GMDataClientMsgProc(WPARAM wParam, LPARAM lParam)
{
	switch( WSAGETSELECTEVENT( lParam ) )
	{
	case FD_READ :
		wsDataCli.DataRecv();
		break;
	case FD_WRITE :
		wsDataCli.FDWRITE_MsgDataSend();
		break;
	case FD_CLOSE :
		LogAddC(LOGC_RED,lMsg.Get(406));
		//SendMessage(ghWnd, WM_CLOSE, 0,0);
		break;
	}
}
       
// 게임 서버 정보를 얻는다.
void ReadServerInfo()
{
	if( IsFile("..\\data\\Serverinfo.dat") == FALSE )
	{
		MsgBox("ServerInfo.dat file not found");
	}
	GetPrivateProfileString("GameServerInfo", "ServerName", "", szServerName, 50, "..\\data\\Serverinfo.dat");
	gGameServerCode = GetPrivateProfileInt("GameServerInfo", "ServerCode", 0, "..\\data\\Serverinfo.dat");
	bCanConnectMember = GetPrivateProfileInt("GameServerInfo", "ConnectMemberLoad", 0, "..\\data\\Serverinfo.dat");
}


// 공용 서버 정보를 얻는다.
// 0.96.40: GsReadCommonServerInfo at 0x0048C2E0, in the binary's order. The keys, defaults and
// read sizes are its own; the names of the new globals are the S5.4 ones.
// 0.96.40 (0x0048E9A0): recreates the 13 bags, at startup and on Option Reload. The sixth reads
// eventitembag5.txt again. If memory runs out, it warns and drops the following ones.
void ReadEventItemBags()
{
	static const struct
	{
		CItemBag **	Bag;
		char *		Name;
	} Bags[] =
	{
		{ &LuckboxItemBag,			"eventitembag.txt" },
		{ &Mon55,					"eventitembag2.txt" },
		{ &Mon53,					"eventitembag3.txt" },
		{ &StarOfXMasItemBag,		"eventitembag4.txt" },
		{ &FireCrackerItemBag,		"eventitembag5.txt" },
		{ &HeartOfLoveItemBag,		"eventitembag5.txt" },
		{ &GoldMedalItemBag,		"eventitembag6.txt" },
		{ &SilverMedalItemBag,		"eventitembag7.txt" },
		{ &GoldGoblenItemBag,		"eventitembag8.txt" },
		{ &TitanItemBag,			"eventitembag9.txt" },
		{ &GoldDerconItemBag,		"eventitembag10.txt" },
		{ &DevilLizardKingItemBag,	"eventitembag11.txt" },
		{ &KanturItemBag,			"eventitembag12.txt" },
	};

	for( int n=0; n<sizeof(Bags)/sizeof(Bags[0]); n++)
	{
		if( *Bags[n].Bag != NULL ) delete *Bags[n].Bag;

		*Bags[n].Bag = new CItemBag;
		if( *Bags[n].Bag == NULL )
		{
			MsgBox("CItemBag %s", lMsg.Get(110));
			return;
		}
		(*Bags[n].Bag)->Init(Bags[n].Name);
	}
}

void ReadCommonServerInfo()
{
	char	szTemp[256];
	char    szLng[10]="Kor";
	char    szCheckSum[256];
	char    szlMsgName[256];
	char *	cvstr;

	ReadServerInfo();

	gGateC.Load(gDirPath.GetNewPath("gate.txt"));

	if( IsFile(gDirPath.GetNewPath("commonserver.cfg")) == FALSE )
	{
		MsgBox("[commonserver.cfg] file not found");
	}

	GetPrivateProfileString("GameServerInfo", "Language", "0", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gLanguage	= atoi(szTemp);
	// NOT in 0.96.40: outside 0..5 no case of the switch below runs and the file names stay empty.
	if( gLanguage < 0 || gLanguage > 5 )
	{
		LogAdd("[Language] %d is not 0..5, using 0 (kor)", gLanguage);
		gLanguage = 0;
	}

	gStalkProtocol = GetPrivateProfileInt("GameServerInfo", "StalkProtocol", 0, gDirPath.GetNewPath("commonserver.cfg"));
	GetPrivateProfileString("GameServerInfo", "StalkProtocolId", "0", gStalkProtocolId, MAX_IDSTRING, gDirPath.GetNewPath("commonserver.cfg"));
	if( gStalkProtocol )
	{
		LogAdd("Stalk Protocol ID = '%s' ", gStalkProtocolId);
	}

	if( g_SimpleModulusCS.LoadDecryptionKey(gDirPath.GetNewPath("Dec1.dat")) == FALSE )
	{
		MsgBox("Dec1.dat file not found");
	}
	if( g_SimpleModulusSC.LoadEncryptionKey(gDirPath.GetNewPath("Enc2.dat")) == FALSE )
	{
		MsgBox("Enc2.dat file not found");
	}

	// The Korean item and skill are always read; the language ones only replace the names.
	strcpy(szKorItemTextFileName, gDirPath.GetNewPath("lang\\kor\\item(kor).txt"));
	strcpy(szKorSkillTextFileName, gDirPath.GetNewPath("lang\\kor\\skill(kor).txt"));

	switch( gLanguage )
	{
	case 0 :
		strcpy(szlMsgName, gDirPath.GetNewPath("message_kor.wtf"));
		strcpy(szItemTextFileName, gDirPath.GetNewPath("lang\\kor\\item(kor).txt"));
		strcpy(szSkillTextFileName, gDirPath.GetNewPath("lang\\kor\\skill(kor).txt"));
		strcpy(szCheckSum, gDirPath.GetNewPath("lang\\kor\\CheckSum.dat"));
		g_MultiChecksum.SetFilePath(gDirPath.GetNewPath("lang\\kor"));	// 0.96.40 (0x0049C620)
		strcpy(szCommonlocIniFileName, gDirPath.GetNewPath("lang\\kor\\commonloc.cfg"));
		strcpy(szQuestTextFileName, gDirPath.GetNewPath("lang\\kor\\Quest(Kor).txt"));
		gNonPK = GetPrivateProfileInt("GameServerInfo", "NonPK", 0, "..\\data\\Serverinfo.dat");
		if( gNonPK ) LogAdd("NON-PK Server");
		break;
	case 1 :
		strcpy(szlMsgName, gDirPath.GetNewPath("message_eng.wtf"));
		strcpy(szItemTextFileName, gDirPath.GetNewPath("lang\\eng\\item(eng).txt"));
		strcpy(szSkillTextFileName, gDirPath.GetNewPath("lang\\eng\\skill(eng).txt"));
		strcpy(szCheckSum, gDirPath.GetNewPath("lang\\eng\\CheckSum.dat"));
		g_MultiChecksum.SetFilePath(gDirPath.GetNewPath("lang\\eng"));
		strcpy(szCommonlocIniFileName, gDirPath.GetNewPath("lang\\eng\\commonloc.cfg"));
		strcpy(szQuestTextFileName, gDirPath.GetNewPath("lang\\eng\\Quest(eng).txt"));
		strcpy(szLng, "Eng");
		break;
	case 2 :
		strcpy(szlMsgName, gDirPath.GetNewPath("message_jpn.wtf"));
		strcpy(szItemTextFileName, gDirPath.GetNewPath("lang\\jpn\\item(jpn).txt"));
		strcpy(szSkillTextFileName, gDirPath.GetNewPath("lang\\jpn\\skill(jpn).txt"));
		strcpy(szCheckSum, gDirPath.GetNewPath("lang\\jpn\\CheckSum.dat"));
		g_MultiChecksum.SetFilePath(gDirPath.GetNewPath("lang\\jpn"));
		strcpy(szCommonlocIniFileName, gDirPath.GetNewPath("lang\\jpn\\commonloc.cfg"));
		strcpy(szQuestTextFileName, gDirPath.GetNewPath("lang\\jpn\\Quest(jpn).txt"));
		strcpy(szLng, "Jpn");
		gNonPK = GetPrivateProfileInt("GameServerInfo", "NonPK", 0, "..\\data\\Serverinfo.dat");
		if( gNonPK ) LogAdd("NON-PK Server");
		break;
	case 3 :
		strcpy(szlMsgName, gDirPath.GetNewPath("message_chs.wtf"));
		strcpy(szItemTextFileName, gDirPath.GetNewPath("lang\\chs\\item(chs).txt"));
		strcpy(szSkillTextFileName, gDirPath.GetNewPath("lang\\chs\\skill(chs).txt"));
		strcpy(szCheckSum, gDirPath.GetNewPath("lang\\chs\\CheckSum.dat"));
		g_MultiChecksum.SetFilePath(gDirPath.GetNewPath("lang\\chs"));
		strcpy(szCommonlocIniFileName, gDirPath.GetNewPath("lang\\chs\\commonloc.cfg"));
		strcpy(szQuestTextFileName, gDirPath.GetNewPath("lang\\chs\\Quest(chs).txt"));
		strcpy(szLng, "Chs");
		break;
	case 4 :
		strcpy(szlMsgName, gDirPath.GetNewPath("message_tai.wtf"));
		strcpy(szItemTextFileName, gDirPath.GetNewPath("lang\\tai\\item(tai).txt"));
		strcpy(szSkillTextFileName, gDirPath.GetNewPath("lang\\tai\\skill(tai).txt"));
		strcpy(szCheckSum, gDirPath.GetNewPath("lang\\tai\\CheckSum.dat"));
		g_MultiChecksum.SetFilePath(gDirPath.GetNewPath("lang\\tai"));
		strcpy(szCommonlocIniFileName, gDirPath.GetNewPath("lang\\tai\\commonloc.cfg"));
		strcpy(szQuestTextFileName, gDirPath.GetNewPath("lang\\tai\\Quest(tai).txt"));
		strcpy(szLng, "Tai");
		gNonPK = GetPrivateProfileInt("GameServerInfo", "NonPK", 0, "..\\data\\Serverinfo.dat");
		if( gNonPK ) LogAdd("NON-PK Server");
		break;
	case 5 :
		strcpy(szlMsgName, gDirPath.GetNewPath("message_tha.wtf"));
		strcpy(szItemTextFileName, gDirPath.GetNewPath("lang\\tha\\item(tha).txt"));
		strcpy(szSkillTextFileName, gDirPath.GetNewPath("lang\\tha\\skill(tha).txt"));
		strcpy(szCheckSum, gDirPath.GetNewPath("lang\\tha\\CheckSum.dat"));
		g_MultiChecksum.SetFilePath(gDirPath.GetNewPath("lang\\tha"));
		strcpy(szCommonlocIniFileName, gDirPath.GetNewPath("lang\\tha\\commonloc.cfg"));
		strcpy(szQuestTextFileName, gDirPath.GetNewPath("lang\\tha\\Quest(tha).txt"));
		strcpy(szLng, "Tha");
		gNonPK = GetPrivateProfileInt("GameServerInfo", "NonPK", 0, "..\\data\\Serverinfo.dat");
		if( gNonPK ) LogAdd("NON-PK Server");
		break;
	}

	// NOT in 0.96.40: only Data\lang\kor (and message_kor.wtf) came with the package. With Language = 1..5
	// the original opens files that do not exist - commonloc.cfg missing even crashes in the strtok of the
	// client version below. Each missing file of the chosen language falls back to the Korean one (logged);
	// gLanguage stays, so the language-specific rules still apply. A real lang\eng (etc.) folder, when it
	// exists, is used as before.
	if( gLanguage != 0 )
	{
		struct { char* path; const char* kor; } fallback[] = {
			{ szlMsgName,				"message_kor.wtf" },
			{ szItemTextFileName,		"lang\\kor\\item(kor).txt" },
			{ szSkillTextFileName,		"lang\\kor\\skill(kor).txt" },
			{ szCheckSum,				"lang\\kor\\CheckSum.dat" },
			{ szCommonlocIniFileName,	"lang\\kor\\commonloc.cfg" },
			{ szQuestTextFileName,		"lang\\kor\\Quest(Kor).txt" },
		};

		for( int n = 0; n < (int)(sizeof(fallback) / sizeof(fallback[0])); n++ )
		{
			if( IsFile(fallback[n].path) == FALSE )
			{
				LogAdd("[Language %d] %s not found, using %s", gLanguage, fallback[n].path, fallback[n].kor);
				strcpy(fallback[n].path, gDirPath.GetNewPath((char*)fallback[n].kor));

				if( fallback[n].path == szCheckSum )
					g_MultiChecksum.SetFilePath(gDirPath.GetNewPath("lang\\kor"));
			}
		}
	}

	CheckSumFileLoad(szCheckSum);
	g_MultiChecksum.LoadFile();	// 0.96.40 (0x0048CAD5): CheckSum.dat and CheckSum1..9.dat from the language folder

	lMsg.LoadWTF(szlMsgName);

	if( OpenItemScript(szKorItemTextFileName) == FALSE )
		MsgBox(lMsg.Get(419));
	if( gLanguage != 0 )
	{
		if( OpenItemNameScript(szItemTextFileName) == FALSE )
			MsgBox(lMsg.Get(419));
	}

	MagicDamageC.LogSkillList(szKorSkillTextFileName);
	if( gLanguage != 0 )
		MagicDamageC.LogSkillNameList(szSkillTextFileName);

	ConMember.Load(gDirPath.GetNewPath("ConnectMember.txt"));
	g_DevilSquare.Load(gDirPath.GetNewPath("DevilSquare.dat"));
	g_BloodCastle.Load(gDirPath.GetNewPath("BloodCastle.dat"));
	g_QuestInfo.LoadQuestInfo(szQuestTextFileName);

	GetPrivateProfileString("GameServerInfo", "ClientExeVersion", "", szTemp, 8, szCommonlocIniFileName);

	cvstr				= strtok(szTemp, ".");
	szClientVersion[0]	= *cvstr;

	cvstr				= strtok(NULL, ".");
	szClientVersion[1]	= *(cvstr);
	szClientVersion[2]	= *(cvstr+1);

	cvstr				= strtok(NULL, ".");
	szClientVersion[3]	= *(cvstr);
	szClientVersion[4]	= *(cvstr+1);

	memset(szGameServerExeSerial, 0, 20);
	GetPrivateProfileString("GameServerInfo", "ClientExeSerial", "1", szGameServerExeSerial, 20, szCommonlocIniFileName);

	GetPrivateProfileString("GameServerInfo", "CreateCharacter", "1", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gCreateCharacter = atoi(szTemp);

	GetPrivateProfileString("GameServerInfo", "CharacterDeleteMinLevel", "40", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gCharacterDeleteMinLevel = atoi(szTemp);

	GetPrivateProfileString("GameServerInfo", "GuildCreate", "1", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gGuildCreate = atoi(szTemp);
	LogAdd(lMsg.Get(569), gGuildCreate);

	GetPrivateProfileString("GameServerInfo", "GuildDestroy", "1", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gGuildDestroy = atoi(szTemp);
	LogAdd(lMsg.Get(570), gGuildDestroy);

	GetPrivateProfileString("GameServerInfo", "GuildCreateLevel", "100", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gGuildCreateLevel = atoi(szTemp);
	LogAdd(lMsg.Get(571), gGuildCreateLevel);

	GetPrivateProfileString("GameServerInfo", "SpeedHackPlayerBlock", "0", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	SpeedHackPlayerBlock	= atoi(szTemp);

	GetPrivateProfileString("GameServerInfo", "ItemSerialCheck", "1", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gItemSerialCheck = atoi(szTemp);

	GetPrivateProfileString("GameServerInfo", "AddExperience", "1", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gAddExperience = (float)atof(szTemp);

	GetPrivateProfileString("GameServerInfo", "Trade", "1", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	bCanTrade				= atoi(szTemp);
	if( bCanTrade )
		LogAddTD(lMsg.Get(407));
	else LogAddTD(lMsg.Get(408));

	bCanChaosBox = GetPrivateProfileInt("GameServerInfo", "ChaosBox", 0, gDirPath.GetNewPath("commonserver.cfg"));
	gChaosEvent  = GetPrivateProfileInt("GameServerInfo", "ChaosEvent", 0, gDirPath.GetNewPath("commonserver.cfg"));
	GetPrivateProfileString("GameServerInfo", "ChaosEventServer", "210.181.89.241", gChaosEventServerIp, 20, gDirPath.GetNewPath("commonserver.cfg"));
	gAttackEventRegenTime = GetPrivateProfileInt("GameServerInfo", "AttackEventRegenTime", 10, gDirPath.GetNewPath("commonserver.cfg"));

	LogAdd("[Option] ChaosBox = %d", bCanChaosBox);
	LogAdd("[Option] ChaosEvent = %d", gChaosEvent);
	LogAdd("[Option] ChaosEventServer = %s", gChaosEventServerIp);
	LogAdd("[Option] AttackEventRegenTime = %d", gAttackEventRegenTime);

	GetPrivateProfileString("GameServerInfo", "PKTIME", "1", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gPkTime					= atoi(szTemp);
	if( gPkTime )
		LogAddTD(lMsg.Get(409), gPkTime);

	GetPrivateProfileString("GameServerInfo", "MonsterHp", "0", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gMonsterHp				= atoi(szTemp);
	if( gMonsterHp )
		LogAddTD(lMsg.Get(410), gMonsterHp);

	GetPrivateProfileString("GameServerInfo", "EVENT1", "0", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gEvent1					= atoi(szTemp);

	GetPrivateProfileString("GameServerInfo", "Event1ItemDropTodayMax", "1", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gEvent1ItemDropTodayCount	= 0;
	gEvent1ItemDropTodayMax		= atoi(szTemp);

	GetPrivateProfileString("GameServerInfo", "Event1ItemDropTodayPercent", "10000000", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gEvent1ItemDropTodayPercent = atoi(szTemp);

	GetPrivateProfileString("GameServerInfo", "MerryXMasTalkNpc", "0", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gMerryXMasNpcEvent      = atoi(szTemp);
	if( gMerryXMasNpcEvent )
		LogAddTD(lMsg.Get(572));

	GetPrivateProfileString("GameServerInfo", "HappyNewYearTalkNpc", "0", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gHappyNewYearNpcEvent	= atoi(szTemp);
	if( gHappyNewYearNpcEvent )
		LogAddTD(lMsg.Get(573));

	GetPrivateProfileString("GameServerInfo", "LootingTime", "3", szTemp, 5, szCommonlocIniFileName);
	gLootingTime = atoi(szTemp);
	if( gLootingTime )
		LogAddTD("[Option] Auto Looting Time Set : %d", gLootingTime);

	GetPrivateProfileString("GameServerInfo", "PKItemDrop", "1", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gPkItemDrop  = atoi(szTemp);
	if( gPkItemDrop )
		LogAddTD(lMsg.Get(411));
	else LogAddTD(lMsg.Get(412));

	GetPrivateProfileString("GameServerInfo", "ItemDropPer", "10", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gItemDropPer = atoi(szTemp);
	LogAddTD(lMsg.Get(413), gItemDropPer);

	gXMasEvent								= GetPrivateProfileInt("GameServerInfo", "XMasEvent", 0, gDirPath.GetNewPath("commonserver.cfg"));
	g_XMasEvent_StarOfXMasDropRate			= GetPrivateProfileInt("GameServerInfo", "XMasEvent_StarOfXMasDropRate", 5000, gDirPath.GetNewPath("commonserver.cfg"));
	g_XMasEvent_ItemDropRateForStarOfXMas	= GetPrivateProfileInt("GameServerInfo", "XMasEvent_ItemDropRateForStarOfXMas", 2, gDirPath.GetNewPath("commonserver.cfg"));

	gFireCrackerEvent				= GetPrivateProfileInt("GameServerInfo", "FireCrackerEvent", 0, gDirPath.GetNewPath("commonserver.cfg"));
	gFireCrackerDropRate			= GetPrivateProfileInt("GameServerInfo", "FireCrackerDropRate", 5000, gDirPath.GetNewPath("commonserver.cfg"));
	g_ItemDropRateForgFireCracker	= GetPrivateProfileInt("GameServerInfo", "ItemDropRateForFireCracker", 2, gDirPath.GetNewPath("commonserver.cfg"));
	gOnlyFireCrackerEffectUse		= GetPrivateProfileInt("GameServerInfo", "OnlyFireCrackerEffectUse", 0, gDirPath.GetNewPath("commonserver.cfg"));

	gHeartOfLoveEvent				= GetPrivateProfileInt("GameServerInfo", "HeartOfLoveEvent", 0, gDirPath.GetNewPath("commonserver.cfg"));
	gHeartOfLoveDropRate			= GetPrivateProfileInt("GameServerInfo", "HeartOfLoveDropRate", 5000, gDirPath.GetNewPath("commonserver.cfg"));
	g_ItemDropRateForgHeartOfLove	= GetPrivateProfileInt("GameServerInfo", "ItemDropRateForHeartOfLove", 2, gDirPath.GetNewPath("commonserver.cfg"));

	gDevilSquareEvent			= GetPrivateProfileInt("GameServerInfo", "DevilSquareEvent", 0, gDirPath.GetNewPath("commonserver.cfg"));
	gEyesOfDevilSquareDropRate	= GetPrivateProfileInt("GameServerInfo", "EyesOfDevilSquareDropRate", 2, gDirPath.GetNewPath("commonserver.cfg"));
	gKeyOfDevilSquareDropRate	= GetPrivateProfileInt("GameServerInfo", "KeyOfDevilSquareDropRate", 2, gDirPath.GetNewPath("commonserver.cfg"));

	gZenDurationTime			= GetPrivateProfileInt("GameServerInfo", "ZenDurationTime", 30, gDirPath.GetNewPath("commonserver.cfg"));

	gMedalEvent						= GetPrivateProfileInt("GameServerInfo", "MedalEvent", 0, gDirPath.GetNewPath("commonserver.cfg"));
	gGoldMedalDropRate				= GetPrivateProfileInt("GameServerInfo", "GoldMedalDropRate", 2, gDirPath.GetNewPath("commonserver.cfg"));
	gSilverMedalDropRate			= GetPrivateProfileInt("GameServerInfo", "SilverMedalDropRate", 2, gDirPath.GetNewPath("commonserver.cfg"));
	g_ItemDropRateForGoldMedal		= GetPrivateProfileInt("GameServerInfo", "ItemDropRateForGoldMedal", 2, gDirPath.GetNewPath("commonserver.cfg"));
	g_ItemDropRateForSilverMedal	= GetPrivateProfileInt("GameServerInfo", "ItemDropRateForSilverMedal", 2, gDirPath.GetNewPath("commonserver.cfg"));

	gEventChipEvent					= GetPrivateProfileInt("GameServerInfo", "EventChipEvent", 0, gDirPath.GetNewPath("commonserver.cfg"));
	gBoxOfGoldDropRate				= GetPrivateProfileInt("GameServerInfo", "BoxOfGoldDropRate", 2, gDirPath.GetNewPath("commonserver.cfg"));
	g_ItemDropRateForBoxOfGold		= GetPrivateProfileInt("GameServerInfo", "ItemDropRateForBoxOfGold", 2, gDirPath.GetNewPath("commonserver.cfg"));
	g_EventChipDropRateForBoxOfGold	= GetPrivateProfileInt("GameServerInfo", "EventChipDropRateForBoxOfGold", 2, gDirPath.GetNewPath("commonserver.cfg"));

	// 0.96.40 (0x0048D7C6): with the event off in the cfg, the square closes immediately
	if( !gDevilSquareEvent ) g_DevilSquare.SetClose();

	gAttackSpeedTimeLimit			= GetPrivateProfileInt("GameServerInfo", "AttackSpeedTimeLimit", 800, gDirPath.GetNewPath("commonserver.cfg"));
	bIsIgnorePacketSpeedHackDetect	= GetPrivateProfileInt("GameServerInfo", "IsIgnorePacketHackDetect", 0, gDirPath.GetNewPath("commonserver.cfg"));
	gHackCheckCount					= GetPrivateProfileInt("GameServerInfo", "HackCheckCount", 5, gDirPath.GetNewPath("commonserver.cfg"));
	gMinimumAttackSpeedTime			= GetPrivateProfileInt("GameServerInfo", "MinimumAttackSpeedTime", 200, gDirPath.GetNewPath("commonserver.cfg"));
	gDetectedHackKickCount			= GetPrivateProfileInt("GameServerInfo", "DetectedHackKickCount", 10, gDirPath.GetNewPath("commonserver.cfg"));
	gIsKickDetecHackCountLimit		= GetPrivateProfileInt("GameServerInfo", "IsKickDetecHackCountLimit", 0, gDirPath.GetNewPath("commonserver.cfg"));
	gNotAttackAreaKickCount			= GetPrivateProfileInt("GameServerInfo", "NotAttackAreaKickCount", 0, gDirPath.GetNewPath("commonserver.cfg"));
	gIsKickNotAttackAreaCountLimit	= GetPrivateProfileInt("GameServerInfo", "IsKickNotAttackAreaCountLimit", 0, gDirPath.GetNewPath("commonserver.cfg"));

	gIsEledoradoEvent						= GetPrivateProfileInt("GameServerInfo", "IsEledoradoEvent", 0, gDirPath.GetNewPath("commonserver.cfg"));
	gEledoradoGoldGoblenRegenTime			= GetPrivateProfileInt("GameServerInfo", "EledoradoGoldGoblenRegenTime", 180, gDirPath.GetNewPath("commonserver.cfg"));
	gEledoradoTitanRegenTime				= GetPrivateProfileInt("GameServerInfo", "EledoradoTitanRegenTime", 180, gDirPath.GetNewPath("commonserver.cfg"));
	gEledoradoGoldDerconRegenTime			= GetPrivateProfileInt("GameServerInfo", "EledoradoGoldDerconRegenTime", 720, gDirPath.GetNewPath("commonserver.cfg"));
	gEledoradoDevilLizardKingRegenTime		= GetPrivateProfileInt("GameServerInfo", "EledoradoDevilLizardKingRegenTime", 360, gDirPath.GetNewPath("commonserver.cfg"));
	gEledoradoDevilTantarosRegenTime		= GetPrivateProfileInt("GameServerInfo", "EledoradoDevilTantarosRegenTime", 360, gDirPath.GetNewPath("commonserver.cfg"));
	gEledoradoGoldGoblenItemDropRate		= GetPrivateProfileInt("GameServerInfo", "EledoradoGoldGoblenItemDropRate", 10, gDirPath.GetNewPath("commonserver.cfg"));
	gEledoradoTitanItemDropRate				= GetPrivateProfileInt("GameServerInfo", "EledoradoTitanItemDropRate", 10, gDirPath.GetNewPath("commonserver.cfg"));
	gEledoradoGoldDerconItemDropRate		= GetPrivateProfileInt("GameServerInfo", "EledoradoGoldDerconItemDropRate", 10, gDirPath.GetNewPath("commonserver.cfg"));
	gEledoradoDevilLizardKingItemDropRate	= GetPrivateProfileInt("GameServerInfo", "EledoradoDevilLizardKingItemDropRate", 10, gDirPath.GetNewPath("commonserver.cfg"));
	gEledoradoDevilTantarosItemDropRate		= GetPrivateProfileInt("GameServerInfo", "EledoradoDevilTantarosItemDropRate", 10, gDirPath.GetNewPath("commonserver.cfg"));
	gEledoradoGoldGoblenExItemDropRate		= GetPrivateProfileInt("GameServerInfo", "EledoradoGoldGoblenExItemDropRate", 10, gDirPath.GetNewPath("commonserver.cfg"));
	gEledoradoTitanExItemDropRate			= GetPrivateProfileInt("GameServerInfo", "EledoradoTitanExItemDropRate", 10, gDirPath.GetNewPath("commonserver.cfg"));
	gEledoradoGoldDerconExItemDropRate		= GetPrivateProfileInt("GameServerInfo", "EledoradoGoldDerconExItemDropRate", 10, gDirPath.GetNewPath("commonserver.cfg"));
	gEledoradoDevilLizardKingExItemDropRate	= GetPrivateProfileInt("GameServerInfo", "EledoradoDevilLizardKingExItemDropRate", 10, gDirPath.GetNewPath("commonserver.cfg"));
	gEledoradoDevilTantarosExItemDropRate	= GetPrivateProfileInt("GameServerInfo", "EledoradoDevilTantarosExItemDropRate", 10, gDirPath.GetNewPath("commonserver.cfg"));

	gWriteChatLog		= GetPrivateProfileInt("GameServerInfo", "WriteChatLog", 0, gDirPath.GetNewPath("commonserver.cfg"));
	gDisconnectHackUser	= GetPrivateProfileInt("GameServerInfo", "DisconnectHackUser", 0, gDirPath.GetNewPath("commonserver.cfg"));
	gUseNPGGChecksum	= GetPrivateProfileInt("GameServerInfo", "UseNPGGChecksum", 0, gDirPath.GetNewPath("commonserver.cfg"));

	GetPrivateProfileString("GameServerInfo", "DecTimePerAttackSpeed", "5.33", szTemp, 5, gDirPath.GetNewPath("commonserver.cfg"));
	gDecTimePerAttackSpeed = (float)atof(szTemp);

	gSpeedHackPenalty	= GetPrivateProfileInt("GameServerInfo", "SpeedHackPenalty", 0, gDirPath.GetNewPath("commonserver.cfg"));

	gDQChaosSuccessRateLevel1	= GetPrivateProfileInt("GameServerInfo", "DQChaosSuccessRateLevel1", 80, gDirPath.GetNewPath("commonserver.cfg"));
	gDQChaosSuccessRateLevel2	= GetPrivateProfileInt("GameServerInfo", "DQChaosSuccessRateLevel2", 75, gDirPath.GetNewPath("commonserver.cfg"));
	gDQChaosSuccessRateLevel3	= GetPrivateProfileInt("GameServerInfo", "DQChaosSuccessRateLevel3", 70, gDirPath.GetNewPath("commonserver.cfg"));
	gDQChaosSuccessRateLevel4	= GetPrivateProfileInt("GameServerInfo", "DQChaosSuccessRateLevel4", 60, gDirPath.GetNewPath("commonserver.cfg"));

	g_bBloodCastle				= GetPrivateProfileInt("GameServerInfo", "BloodCastleEvent", 0, gDirPath.GetNewPath("commonserver.cfg"));
	g_iBloodCastle_StartHour	= GetPrivateProfileInt("GameServerInfo", "BloodCastleStartHour", 1, gDirPath.GetNewPath("commonserver.cfg"));
	g_iAngelKingsPaperDropRate	= GetPrivateProfileInt("GameServerInfo", "AngelKingsPaperDropRate", 0, gDirPath.GetNewPath("commonserver.cfg"));
	g_iBloodBoneDropRate		= GetPrivateProfileInt("GameServerInfo", "BloodBoneDropRate", 0, gDirPath.GetNewPath("commonserver.cfg"));
	g_iStoneDropRate			= GetPrivateProfileInt("GameServerInfo", "StoneDropRate", 0, gDirPath.GetNewPath("commonserver.cfg"));

	gWriteSkillLog		= GetPrivateProfileInt("GameServerInfo", "WriteSkillLog", 0, gDirPath.GetNewPath("commonserver.cfg"));

	GetPrivateProfileString("ConnectServerInfo", "IP", "", connectserverip, 20, szCommonlocIniFileName);
	GetPrivateProfileString("ConnectServerInfo", "PORT", "", szTemp, 10, szCommonlocIniFileName);
	connectserverport = atoi(szTemp);
	LogAddTD(lMsg.Get(414), connectserverip, connectserverport);

	gUdpSoc.SendSet(connectserverip, connectserverport);
	gUdpSocCE.SendSet(gChaosEventServerIp, 60005);

	DevilSquareEventConnect	= GetPrivateProfileInt("GameServerInfo", "DevilSquareEventConnect", 1, gDirPath.GetNewPath("commonserver.cfg"));
	GetPrivateProfileString("GameServerInfo", "DevilSquareEventServer", "210.181.89.241", gDevilSquareEventServerIp, 20, gDirPath.GetNewPath("commonserver.cfg"));

	EventChipServerConnect	= GetPrivateProfileInt("GameServerInfo", "EventChipServerConnect", 0, gDirPath.GetNewPath("commonserver.cfg"));
	GetPrivateProfileString("GameServerInfo", "EventChipServerIp", "192.168.10.150", gEventChipServerIp, 20, gDirPath.GetNewPath("commonserver.cfg"));

	gApplyHeroSystem		= GetPrivateProfileInt("GameServerInfo", "ApplyHeroSystem", 0, gDirPath.GetNewPath("commonserver.cfg"));
	gEnableBattleSoccer		= GetPrivateProfileInt("GameServerInfo", "EnableBattleSoccer", 1, gDirPath.GetNewPath("commonserver.cfg"));
	gEnableEventNPCTalk		= GetPrivateProfileInt("GameServerInfo", "EnableEventNPCTalk", 0, gDirPath.GetNewPath("commonserver.cfg"));
	gEnableServerDivision	= GetPrivateProfileInt("GameServerInfo", "EnableServerDivision", 0, gDirPath.GetNewPath("commonserver.cfg"));

	cManager.Init();

	// The binary builds the title with message 416 (ServiceServer) and does not show box 417:
	// it was compiled with TESTSERVER 0, as here since 12/11/2026.
#if (TESTSERVER == 1)
	wsprintf(szTemp, lMsg.Get(415), szGameServerVersion, szServerName, szClientVersion[0], szClientVersion[1], szClientVersion[2], szClientVersion[3], szClientVersion[4], szGameServerExeSerial, szLng);
	MsgBox(lMsg.Get(417));
#else
	wsprintf(szTemp, lMsg.Get(416), szGameServerVersion, szServerName, szClientVersion[0], szClientVersion[1], szClientVersion[2], szClientVersion[3], szClientVersion[4], szGameServerExeSerial, szLng);
#endif

	LogAdd("User Object Size = %d", sizeof( OBJECTSTRUCT ) );
	SetWindowText(ghWnd, szTemp);

	ReadEventItemBags();

	gEledoradoEvent.SetEventState(gIsEledoradoEvent);	// 0.96.40 (0x0048E088)
	gEledoradoEvent.Init();								// 0.96.40 (0x0048E092)

	gPacketCheckSum.Init();								// 0.96.40 (0x0048E09C, ecx = 0x04B08CD8)
}

extern int gDisconnect;
// 0.96.40 (0x0704E280, starts at 0): the GS only announces itself to the ConnectServer after the
// guild list arrives from ExDB (DGGuildListState turns it on and off).
int GSInfoSendFlag=0;

// 0x0048E800
void GameServerInfoSendStop()
{
	GSInfoSendFlag = 0;
}

// 0x0048E820
void GameServerInfoSendStart()
{
	GSInfoSendFlag = 1;
}

// 0.96.40 (0x0048E840)
void GameServerInfoSend()
{
	static_assert(sizeof(PMSG_SERVERINFO) == 0x10, "PMSG_SERVERINFO: 0x10 bytes no 0.96.40");

	if( gDisconnect == 1 ) return;
	if( GSInfoSendFlag == 0 ) return;

	PMSG_SERVERINFO pMsg;

	pMsg.h.c			= PMHC_BYTE;
	pMsg.h.headcode		= 0x01;
	pMsg.h.size			= sizeof( pMsg );

	if( gObjTotalUser == 0 ) pMsg.Percent = 0;
	else pMsg.Percent =	gObjTotalUser*100/gServerMaxUser;
	
	pMsg.ServerCode		= gGameServerCode;
	pMsg.UserCount		= gObjTotalUser;
	// 0.96.40 (0x0048E8A7): os dois contadores de login
	pMsg.AccountCount	= gLCount[0].Get();
	pMsg.PCbangCount	= gLCount[1].Get();
	pMsg.MaxUserCount	= gServerMaxUser;

	gUdpSoc.SendData((LPBYTE)&pMsg, pMsg.h.size);
}

void CheckSumFileLoad(char *name)
{
	FILE * fp;

	fp = fopen(name, "rb");
	if( fp == NULL )
	{
		MsgBox("%s file not found", name);
		return;
	}
	fread( dwgCheckSum, 1024 * sizeof ( DWORD), 1, fp);
	fclose(fp);
}

// 0.96.40 (0x0048B4B0; S5.4 name): how much it costs to take an item out of the vault. With the vault lock in use
// it adds the level twice.
int GetWarehouseUsedHowMuch(int UserLevel, int IsLock)
{
	int  rZen=0;

	rZen = UserLevel*UserLevel*0.1*0.4;

	if( bCanWarehouseLock == TRUE )
	{
		if( IsLock )
		{
			rZen += UserLevel*2;
		}
	}

	if( rZen < 1 ) rZen = 1;

	if( rZen >= 1000 )
	{
		rZen = rZen/100*100;
	}
	else if( rZen >= 100 )
	{
		rZen = rZen/10*10;
	}

	if( rZen == 0 )
		rZen = 1;

	return rZen;
}
