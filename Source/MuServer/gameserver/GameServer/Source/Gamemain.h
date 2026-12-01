#ifndef __GAMEMAIN_H__
#define __GAMEMAIN_H__

#include "MapClass.h"
#include "Shop.h"


extern int JoinServerPort;
extern int GameServerPort;
extern int DataServerPort;
extern int JoinServerConnected;
extern int DataServerConnected;

extern WORD gGameServerCode;
extern BOOL SpeedHackPlayerBlock;
// 거래를 가능하게 할건지..
extern BOOL bCanTrade;		
extern BOOL bCanWarehouseLock;
extern int  GetWarehouseUsedHowMuch(int UserLevel, int IsLock);	// 0x0048B4B0
extern BOOL bCanChaosBox;							// 카오스 박스 사용 가능하게 할건지..
extern BOOL gChaosEvent;
extern BOOL bCanConnectMember;						// 접속 가능한 멤버를 구성할 것인지..
extern int	gPkTime;
extern int  gEvent1;
extern int  gMerryXMasNpcEvent;
extern int  gHappyNewYearNpcEvent;
extern int	gEvent1ItemDropTodayCount;
extern int	gEvent1ItemDropTodayMax;
extern int  gEvent1ItemDropTodayPercent;

extern DWORD		dwgCheckSum[];
extern MapClass		MapC[];
extern CShop		ShopC[];
extern DWORD		gLevelExperience[];
extern DWORD		gItemNumberCount;
extern char			szClientVersion[];
extern char			szServerName[];
extern char			szGameServerExeSerial[];
extern int			MapMinUserLevel[];
extern int			gLootingTime;
extern int			gPkItemDrop;
extern int			gItemDropPer;
extern int			gCharacterDeleteMinLevel;
extern BOOL			gCreateCharacter;
extern BOOL			gGuildCreate;
extern BOOL			gGuildDestroy;
extern int			gGuildCreateLevel;
extern BOOL			gItemSerialCheck;
extern float		gAddExperience;
extern DWORD		gAttackEventRegenTime;
extern int			gLanguage;
extern BOOL			gNonPK;
extern int			gYear;

// 0.96.40: new commonserver.cfg keys (GsReadCommonServerInfo 0x0048C2E0)
extern char		szKorItemTextFileName[];
extern char		szKorSkillTextFileName[];
extern char		szQuestTextFileName[];
extern char		szCommonlocIniFileName[];
extern BOOL	gXMasEvent;
extern int	g_XMasEvent_StarOfXMasDropRate;
extern int	g_XMasEvent_ItemDropRateForStarOfXMas;
extern BOOL	gFireCrackerEvent;
extern int	gFireCrackerDropRate;
extern int	g_ItemDropRateForgFireCracker;
extern int	gOnlyFireCrackerEffectUse;
extern BOOL	gHeartOfLoveEvent;
extern int	gHeartOfLoveDropRate;
extern int	g_ItemDropRateForgHeartOfLove;
extern BOOL	gDevilSquareEvent;
extern int	gEyesOfDevilSquareDropRate;
extern int	gKeyOfDevilSquareDropRate;
extern int	gZenDurationTime;
extern BOOL	gMedalEvent;
extern int	gGoldMedalDropRate;
extern int	gSilverMedalDropRate;
extern int	g_ItemDropRateForGoldMedal;
extern int	g_ItemDropRateForSilverMedal;
extern BOOL	gEventChipEvent;
extern int	gBoxOfGoldDropRate;
extern int	g_ItemDropRateForBoxOfGold;
extern int	g_EventChipDropRateForBoxOfGold;
extern DWORD	gAttackSpeedTimeLimit;
extern int	bIsIgnorePacketSpeedHackDetect;
extern DWORD	gHackCheckCount;
extern int	gMinimumAttackSpeedTime;
extern int	gDetectedHackKickCount;
extern int	gIsKickDetecHackCountLimit;
extern int	gNotAttackAreaKickCount;
extern int	gIsKickNotAttackAreaCountLimit;
extern BOOL	gIsEledoradoEvent;
extern DWORD	gEledoradoGoldGoblenRegenTime;
extern DWORD	gEledoradoTitanRegenTime;
extern DWORD	gEledoradoGoldDerconRegenTime;
extern DWORD	gEledoradoDevilLizardKingRegenTime;
extern DWORD	gEledoradoDevilTantarosRegenTime;
extern int	gEledoradoGoldGoblenItemDropRate;
extern int	gEledoradoTitanItemDropRate;
extern int	gEledoradoGoldDerconItemDropRate;
extern int	gEledoradoDevilLizardKingItemDropRate;
extern int	gEledoradoDevilTantarosItemDropRate;
extern int	gEledoradoGoldGoblenExItemDropRate;
extern int	gEledoradoTitanExItemDropRate;
extern int	gEledoradoGoldDerconExItemDropRate;
extern int	gEledoradoDevilLizardKingExItemDropRate;
extern int	gEledoradoDevilTantarosExItemDropRate;
extern BOOL	gWriteChatLog;
extern BOOL	gDisconnectHackUser;
extern BOOL	gUseNPGGChecksum;
extern float	gDecTimePerAttackSpeed;
extern int	gSpeedHackPenalty;
extern int	gDQChaosSuccessRateLevel1;
extern int	gDQChaosSuccessRateLevel2;
extern int	gDQChaosSuccessRateLevel3;
extern int	gDQChaosSuccessRateLevel4;
extern BOOL	g_bBloodCastle;
extern BOOL	g_bStoneItemDrop;
extern int	g_iBloodCastle_StartHour;
extern int	g_iAngelKingsPaperDropRate;
extern int	g_iBloodBoneDropRate;
extern int	g_iStoneDropRate;
extern BOOL	gWriteSkillLog;
extern int	DevilSquareEventConnect;
extern BOOL	IsDevilSquareEventConnected;
extern void GameServerInfoSendStop();
extern void GameServerInfoSendStart();
extern BOOL	IsEventChipServerConnected;
extern BOOL GMRankingServerConnect(char* RankingServer, DWORD wMsg);
extern BOOL GMEventChipServerConnect(char* ServerIP, DWORD wMsg);
extern BOOL ExDataServerConnect(char *ConnectServer, DWORD wMsg);
extern void GMRankingClientMsgProc(WPARAM wParam, LPARAM lParam);
extern void GMEventChipClientMsgProc(WPARAM wParam, LPARAM lParam);
extern void ExDataClientMsgProc(WPARAM wParam, LPARAM lParam);
extern char	gDevilSquareEventServerIp[];
extern int	EventChipServerConnect;
extern char	gEventChipServerIp[];
extern int	gApplyHeroSystem;
extern int	gEnableBattleSoccer;
extern int	gEnableEventNPCTalk;
extern int	gEnableServerDivision;


extern void GameMainInit(HWND hWnd);
extern void GameMainFree();
extern BOOL GameMainServerCreate(DWORD sMsg, DWORD cMsg);
extern BOOL GMJoinServerConnect(char* ConnectServer, DWORD wMsg);
extern void GMServerMsgProc(WPARAM wParam, LPARAM lParam);
extern void GMClientMsgProc(WPARAM wParam, LPARAM lParam);
extern void GMDataClientMsgProc(WPARAM wParam, LPARAM lParam);
extern void GMJoinClientMsgProc(WPARAM wParam, LPARAM lParam);
extern void GameMonsterAllCloseAndReLoad();
extern BOOL GMDataServerConnect(char *ConnectServer, DWORD wMsg);
extern void GameServerInfoSend();
extern void ReadCommonServerInfo();
extern BOOL gJoomin15Check(char * szJN);

extern int  gCheckBlankBattleGround();
extern void gBattleGroundEnable(int n, int enable);
extern int  gCheckBattleGroundTimer();
extern void gBattleGetTeamPosition(int ground, int team, SHORT & X, SHORT & Y);
extern char *GetBattleTeamName(int ground, int team);
extern void SetBattleTeamScore(int ground, int team, int score);
extern int  GetBattleTeamScore(int ground, int team);
extern void BattleSoccerGoalStart(int ground);
extern int  GetBattleSoccerGoalMove(int ground);
extern void BattleSoccerGoalEnd(int ground);

#endif
