#ifndef __USER_H__
#define __USER_H__

#include <winsock2.h>

#include "..\\Common\\zzzItem.h"
#include "Magicinf.h"
#include "HitC.h"
#include "wsGameServer.h"
#include "MapItem.h"
#include "giocp.h"
#include "GuildClass.h"



// 권한
// gObj->Authority
#define AUTHORITY_USER					0x00000001		// 일반 유저 
#define AUTHORITY_ADMIN					0x00000002		// 관리자 
#define AUTHORITY_SERVERADMIN			0x00000004		// 게임서버 관리자
#define AUTHORITY_GM					0x00000008		// 게임 마스터
#define AUTHORITY_SUBGM					0x00000010		// 서브 게임 마스터

// 권한 코드
// 명령어를 받았을때 명령을 입력한 자에 대한 권한이 있는지 체크하기 위해

#define AUTHORITY_CODE_NOTICE			0x00000001		// 공지 가능한가?
#define AUTHORITY_CODE_ACCOUNTBLOCK		0x00000002		// 계정 블럭 가능한가?
#define AUTHORITY_CODE_DISCONNECT		0x00000004		// 강제 접속 종료
#define AUTHORITY_CODE_SETPOSITION		0x00000008		// 위치 이동
#define AUTHORITY_CODE_COPYCHAR			0x00000010		// 캐릭터 변신&복제
#define AUTHORITY_CODE_CHATBAN			0x00000020		// 채팅 금지 시킨다

#define	AUTHORITY_CODE_FULLCONTROL		0xFFFFFFFF		// 모든 기능 가능


// 처벌코드
// gObj->Penalty
// 캐릭터에 이러한 처벌 코드가 있다면 그 해당 기능에 제약이 따른다.
#define PENALTY_ACCOUNTBLOCK			0x00000001		// 계정 블럭
#define PENALTY_CHATBAN					0x00000002		// 채팅 금지
#define PENALTY_ITEMDONTTOUCH			0x00000004		// 아이템에 손대지 못하게 한다.

#define OPTION_TRADE					0x00000001		// 거래 상태 1일때만 거래 할 수 있다.


// 캐릭터 상태..
// gObj[].m_State
#define OBJST_NONE				0x0000		// 
#define OBJST_CREATE			0x0001		// 캐릭터 생성
#define OBJST_PLAYING			0x0002		// 게임을 진행중이다.
#define OBJST_DYING				0x0004		// 죽어가고 있다.
#define OBJST_DIECMD			0x0008		// 죽여라!!
#define OBJST_DIED				0x0010		// 죽었다.
#define OBJST_DELCMD			0x0020		// 순간이동을 위해 리스트에서 삭제


// Client Service State ( 클라이언트의 서비스 상태를 나타낸다.)
#define CSS_LOGIN				1		// 인증이 아직 안되었으며..  오브젝트만 할당됨
#define CSS_LOGINOK				2		// 인증된 상태다
#define CSS_CHARACTERVIEW		2		// 캐릭터 리스트 상태에 있다.
#define CSS_GAMEPLAYING			3		// 게임 플레이 중 이다.

// 게임 종료 세트에서 사용
#define CL_EXIT					0		// 게임완전 종료
#define CL_BACK					1		// 이전으로 돌아가기
#define CL_SERVERLIST			2		// 서버 선택으로 가기

// 메시지 처리 정의
#define MSG_BEATTACK			2		// 공격당했다.
#define MSG_FILLENERGY			3		// 에너지를 채운다.
#define MSG_GUILDWAREND			4		// 길드전쟁 끝남을 알린다.
#define MSG_BSSTART				5		// 배틀사커 게임 시작
#define MSG_BSPAUSE				6		// 배틀사커 게임 잠시 멈춤
#define MSG_BSSTOP				7		// 배틀사커 게임 중단

#define MSG_BILLSEND			1000	// 과금 정보를 보낸다.


typedef struct tagActionState
{
	DWORD Rest:1;		// 쉬다.
	DWORD Attack:1;		// 공격하다.
	DWORD Move:1;		// 움직이다.
	DWORD Escape:1;		// 도망치다.
	DWORD Emotion:4;	// 감정, 0:보통, 1:흥분, 2:빡돌음, 4:완전돌았다..
	DWORD EmotionCount:8;// 감정 카운터로서 1Tick에 한번씩 감소한다. 0에 가까워지면 보통이된다.
} ACTION_STATUS, *LPACTION_STATUS;


typedef struct tagInterfaceState
{
	BYTE  use:2;		// 사용되어지는지..
	BYTE  state:2;		// 0: 요청, 1: 진행중
	BYTE  type:4;		// 1: 인벤토리, 2:파티, 3:상점
	
} INTERFACE_STATUS, *LPINTERFACE_STATUS;

typedef struct
{
	int		MsgCode;	// 메시지 코드
	int		SendUser;	// 메시지를 보낸 유저
	DWORD	MsgTime;	// 메시지 보낸시간
	int		SubCode;	// 0.96.40: the record is 0x10 bytes (gSMMsg at 0x04C13B68)
} MessageStateMachine;

//----------------------------------------------------------------------------
// 과금 클래스 
//----------------------------------------------------------------------------
class BILL_CLASS
{

private:

	char cCertifyType;
	BYTE PayCode;
	int  EndTime;
	char EndsDays[13];

public:

	BILL_CLASS()
	{
		Init();
	};
	
	void Init()
	{
		cCertifyType	= -1;
		PayCode			= 0;
		EndTime			= 0;
		EndsDays[0]		= '\0';
	};

	// 과금을 세팅한다.
	BOOL SetBill(BYTE certify_type, BYTE pay, DWORD end_time, char *ends_days)
	{
		BOOL bRet=FALSE;
		
		if( cCertifyType == -1 ) bRet = TRUE;
		cCertifyType	= certify_type;
		PayCode			= pay;
		EndTime			= end_time;
		strcpy(EndsDays, ends_days);
		return bRet;
	};
	
	// 시간이 종료되었나?
	BOOL IsEndTime()
	{
		if( cCertifyType == -1             )    return FALSE;
		if( cCertifyType == CERTIFYTYPE_IP )    return FALSE;
		if( PayCode      == BILLTYPE_JUNGYANG ) return FALSE;
		
		// 시간이 다되었다면.
		if( EndTime < 0 )						return TRUE;
		
		return FALSE;
	};

	BYTE  GetPayCode()  { return PayCode; };
	char* GetEndsDays() { return EndsDays; };
	int   GetEndTime()  { return EndTime; };
	int   GetCertify()  { return cCertifyType; };
} ;
//----------------------------------------------------------------------------


#define MAXMESSAGE		10	// 0.96.40: gObjCharZeroSet (0x0045AD90) limpa 10 por objeto

extern MessageStateMachine	gSMMsg[][MAXMESSAGE];	// 메시지
extern BILL_CLASS	m_ObjBill[];

// 0.96.40 OBJECTSTRUCT: 0xD0C bytes (gObjInit 0x0045A180: memset of 0xD0C per object).
// The offsets come from the binary: gObjInit, gObjCharZeroSet (0x0045AD90), gObjSetMonster (0x0045E6C0),
// gObjMakePreviewCharSet (0x0046FE30) and the sweep of gObj[n].field / lpObj->field accesses.
// Field order is S5.4's (the new names too); what the binary does not have was left out.
// A new field goes here with the binary's offset and the static_assert below (docs/plano/regras.md).
#define MAXSELFDEFENSE	5
#define MAX_DBQUEST		50

typedef struct OBJECTSTRUCT
{
	int	 m_Index;                                       // +0x000
	int  Connected;                                     // +0x004 1 conectado, 2 autenticado, 3 jogando
	char LoginMsgSnd;                                   // +0x008
	char LoginMsgCount;                                 // +0x009
	char CloseCount;                                    // +0x00A
	char CloseType;                                     // +0x00B
	PER_SOCKET_CONTEXT *PerSocketContext;               // +0x00C
	SOCKET m_socket;                                    // +0x010
	char Ip_addr[16];                                   // +0x014
	int  UserNumber;                                    // +0x024
	int  DBNumber;                                      // +0x028
	BYTE Magumsa;                                       // +0x02C
	DWORD AutoSaveTime;                                 // +0x030
	DWORD ConnectCheckTime;                             // +0x034
	DWORD CheckTick;                                    // +0x038
	BYTE  CheckSpeedHack;                               // +0x03C
	DWORD CheckTick2;                                   // +0x040
	BYTE  CheckTickCount;                               // +0x044
	int   iPingTime;                                    // +0x048
	BYTE  m_TimeCount;                                  // +0x04C
	DWORD m_dwPKTimer;                                  // +0x050
	short CheckSumTableNum;                             // +0x054
	DWORD CheckSumTime;                                 // +0x058

	BYTE Type;                                          // +0x05C
	BYTE Live;                                          // +0x05D
	char CharacterPos;                                  // +0x05E
	char AccountID[MAX_IDSTRING+1];                     // +0x05F
	char Name[MAX_IDSTRING+1];                          // +0x06A
	char LastJoominNumber[14];                          // +0x075

	BYTE	Class;                                      // +0x083
	BYTE    DbClass;                                    // +0x084
	BYTE    ChangeUP;                                   // +0x085 era o Skin do 0.78.02: bit da 2ª classe (CharSet[0])
	short   Level;                                      // +0x086
	int     LevelUpPoint;                               // +0x088
	int		Experience;                                 // +0x08C
	int		NextExp;                                    // +0x090
	int		Money;                                      // +0x094
	short	Strength;                                   // +0x098
	short	Dexterity;                                  // +0x09A
	short	Vitality;                                   // +0x09C
	short	Energy;                                     // +0x09E
	float	Life;                                       // +0x0A0
	float	MaxLife;                                    // +0x0A4
	float   FillLife;                                   // +0x0A8
	float   FillLifeMax;                                // +0x0AC
	float	Mana;                                       // +0x0B0
	float	MaxMana;                                    // +0x0B4
	int		BP;                                         // +0x0B8
	int		MaxBP;                                      // +0x0BC
	int		AddBP;                                      // +0x0C0
	float   VitalityToLife;                             // +0x0C4
	float   EnergyToMana;                               // +0x0C8
	char	m_PK_Count;                                 // +0x0CC
	char	m_PK_Level;                                 // +0x0CD
	int     m_PK_Time;                                  // +0x0D0

	short	X;                                          // +0x0D4
	short	Y;                                          // +0x0D6
	BYTE	Dir;                                        // +0x0D8
	BYTE	MapNumber;                                  // +0x0D9
	short	AddLife;                                    // +0x0DA
	short	AddMana;                                    // +0x0DC
	BYTE	DamageMinus;                                // +0x0DE
	BYTE	DamageReflect;                              // +0x0DF
	short	MonsterDieGetMoney;                         // +0x0E0
	BYTE	MonsterDieGetLife;                          // +0x0E2
	BYTE	MonsterDieGetMana;                          // +0x0E3
	BYTE	StartX;                                     // +0x0E4
	BYTE	StartY;                                     // +0x0E5
	short	m_OldX;                                     // +0x0E6
	short	m_OldY;                                     // +0x0E8
	short	TX;                                         // +0x0EA
	short	TY;                                         // +0x0EC
	short	MTX;                                        // +0x0EE
	short	MTY;                                        // +0x0F0

	int		PathCount;                                  // +0x0F4
	int		PathCur;                                    // +0x0F8
	char	PathStartEnd;                               // +0x0FC
	short	PathOri[MAX_ROADPATH];                      // +0x0FE
	short	PathX[MAX_ROADPATH];                        // +0x11C
	short	PathY[MAX_ROADPATH];                        // +0x13A
	char	PathDir[MAX_ROADPATH];                      // +0x158
	DWORD	PathTime;                                   // +0x168

	char	m_MoveGateNumber;                           // +0x16C
	DWORD	Authority;                                  // +0x170
	DWORD	AuthorityCode;                              // +0x174
	DWORD	Penalty;                                    // +0x178
	BYTE	m_cAccountItemBlock;                        // +0x17C
	ACTION_STATUS	m_ActState;                         // +0x180
	BYTE	m_ActionNumber;                             // +0x184
	DWORD	m_State;                                    // +0x188
	char    m_StateSub;                                 // +0x18C
	BYTE	m_Rest;                                     // +0x18D
	char    m_ViewState;                                // +0x18E
	BYTE	m_ViewSkillState;                           // +0x18F
	DWORD   m_LastMoveTime;                             // +0x190
	DWORD	m_LastAttackTime;                           // +0x194
	int		m_DetectSpeedHackTime;                      // +0x198
	DWORD	m_SumLastAttackTime;                        // +0x19C
	DWORD	m_DetectCount;                              // +0x1A0
	int		m_DetectedHackKickCount;                    // +0x1A4
	int		m_SpeedHackPenalty;                         // +0x1A8
	BYTE	m_AttackSpeedHackDetectedCount;             // +0x1AC
	DWORD	m_PacketCheckTime;                          // +0x1B0
	BYTE	m_ShopTime;                                 // +0x1B4
	DWORD	m_TotalAttackTime;                          // +0x1B8
	int		m_TotalAttackCount;                         // +0x1BC

	DWORD	TeleportTime;                               // +0x1C0
	char	Teleport;                                   // +0x1C4
	char	KillerType;                                 // +0x1C5
	char    DieRegen;                                   // +0x1C6
	char	RegenOk;                                    // +0x1C7
	BYTE	RegenMapNumber;                             // +0x1C8
	BYTE	RegenMapX;                                  // +0x1C9
	BYTE	RegenMapY;                                  // +0x1CA
	DWORD	RegenTime;                                  // +0x1CC
	DWORD   MaxRegenTime;                               // +0x1D0
	short	m_PosNum;                                   // +0x1D4

	DWORD	LifeRefillTimer;                            // +0x1D8
	DWORD	CurActionTime;                              // +0x1DC
	DWORD	NextActionTime;                             // +0x1E0
	DWORD	DelayActionTime;                            // +0x1E4
	char	DelayLevel;                                 // +0x1E8
	char 	m_PoisonBeattackCount;                      // +0x1E9
	char    m_ColdBeattackCount;                        // +0x1EA
	OBJECTSTRUCT *lpAttackObj;                          // +0x1EC
	short	m_SkillNumber;                              // +0x1F0
	DWORD	m_SkillTime;                                // +0x1F4
	char    m_ManaFillCount;                            // +0x1F8
	char    m_LifeFillCount;                            // +0x1F9

	int		SelfDefense[MAXSELFDEFENSE];                // +0x1FC
	DWORD   SelfDefenseTime[MAXSELFDEFENSE];            // +0x210
	DWORD   MySelfDefenseTime;                          // +0x224

	char	m_Drink;                                    // +0x228
	int 	m_SkillDefense;                             // +0x22C
	char	m_SkillDefenseTime;                         // +0x230
	int		m_SkillAttack;                              // +0x234
	char	m_SkillAttackTime;                          // +0x238
	int		m_SkillAttack2;                             // +0x23C
	char	m_SkillAttackTime2;                         // +0x240
	int		m_SkillAddLife;                             // +0x244
	int		m_SkillAddLifeTime;                         // +0x248
	int		m_SkillHarden;                              // +0x24C
	int		m_SkillHardenTime;                          // +0x250
	int		m_SkillMagumReduceDefense;                  // +0x254
	int		m_SkillMagumReduceDefenseTime;              // +0x258

	int     PartyNumber;                                // +0x25C
	int		PartyTargetUser;                            // +0x260
	int		GuildNumber;                                // +0x264
	LPGUILD_INFO lpGuild;                               // +0x268
	char	GuildName[MAX_IDSTRING+1];                  // +0x26C
	int		m_RecallMon;                                // +0x278
	int		m_Change;                                   // +0x27C
	short	TargetNumber;                               // +0x280
	short	TargetShopNumber;                           // +0x282
	short	ShopNumber;                                 // +0x284
	short	LastAttackerID;                             // +0x286

	int		m_AttackDamageMin;                          // +0x288
	int		m_AttackDamageMax;                          // +0x28C
	int		m_MagicDamageMin;                           // +0x290
	int		m_MagicDamageMax;                           // +0x294
	int		m_AttackDamageLeft;                         // +0x298
	int		m_AttackDamageRight;                        // +0x29C
	int		m_AttackDamageMaxLeft;                      // +0x2A0
	int		m_AttackDamageMinLeft;                      // +0x2A4
	int		m_AttackDamageMaxRight;                     // +0x2A8
	int		m_AttackDamageMinRight;                     // +0x2AC
	int		m_AttackRating;                             // +0x2B0
	int		m_AttackSpeed;                              // +0x2B4
	int		m_MagicSpeed;                               // +0x2B8
	int		m_Defense;                                  // +0x2BC
	int		m_MagicDefense;                             // +0x2C0
	int		m_SuccessfulBlocking;                       // +0x2C4
	short	m_MoveSpeed;                                // +0x2C8
	short   m_MoveRange;                                // +0x2CA
	short   m_AttackRange;                              // +0x2CC
	short   m_AttackType;                               // +0x2CE
	short   m_ViewRange;                                // +0x2D0
	short   m_Attribute;                                // +0x2D2
	short	m_ItemRate;                                 // +0x2D4
	short   m_MoneyRate;                                // +0x2D6
	int		m_CriticalDamage;                           // +0x2D8
	int		m_ExcelentDamage;                           // +0x2DC

	CMagicInf*	m_lpMagicBack;                          // +0x2E0
	CMagicInf*	Magic;                                  // +0x2E4
	char		MagicCount;                             // +0x2E8
	BYTE		UseMagicNumber;                         // +0x2E9
	DWORD		UseMagicTime;                           // +0x2EC
	char		UseMagicCount;                          // +0x2F0
	short		OSAttackSerial;                         // +0x2F2
	BYTE		SASCount;                               // +0x2F4
	DWORD		SkillAttackTime;                        // +0x2F8

	BYTE	CharSet[MAX_PREVIEWCHARSET+2];              // +0x2FC 11 bytes: gObjMakePreviewCharSet escreve [0]..[10]
	BYTE	m_Resistance[MAX_RESISTANCE];               // +0x307

	int FrustrumX[4];                                   // +0x30C
	int FrustrumY[4];                                   // +0x31C

	VIEWPORT_STRUCT			VpPlayer[MAXVIEWPORTOBJECT]; // +0x32C
	VIEWPORT_PLAYER_STRUCT	VpPlayer2[MAXVIEWPORTOBJECT]; // +0x6B0
	int  VPCount;                                       // +0xA34
	int  VPCount2;                                      // +0xA38

	HITDAMAGE_STRUCT		sHD[MAX_HITDAMAGE];         // +0xA3C
	short	sHDCount;                                   // +0xC1C

	INTERFACE_STATUS	m_IfState;                      // +0xC1E
	DWORD	m_InterfaceTime;                            // +0xC20

	CItem * pInventory;                                 // +0xC24
	BYTE  * pInventoryMap;                              // +0xC28
	char  * pInventoryCount;                            // +0xC2C
	char    pTransaction;                               // +0xC30
	CItem*  Inventory1;                                 // +0xC34
	BYTE*	InventoryMap1;                              // +0xC38
	char    InventoryCount1;                            // +0xC3C
	CItem*  Inventory2;                                 // +0xC40
	BYTE*	InventoryMap2;                              // +0xC44
	char    InventoryCount2;                            // +0xC48
	CItem*	Trade;                                      // +0xC4C
	BYTE *	TradeMap;                                   // +0xC50
	int 	TradeMoney;                                 // +0xC54
	BYTE	TradeOk;                                    // +0xC58
	CItem*  pWarehouse;                                 // +0xC5C
	BYTE *  pWarehouseMap;                              // +0xC60
	char    WarehouseCount;                             // +0xC64
	short	WarehousePW;                                // +0xC66
	BYTE	WarehouseLock;                              // +0xC68
	BYTE    WarehouseUnfailLock;                        // +0xC69
	int		WarehouseMoney;                             // +0xC6C
	BOOL	WarehouseSave;                              // +0xC70
	CItem*  pChaosBox;                                  // +0xC74
	BYTE *  pChaosBoxMap;                               // +0xC78
	int		ChaosMoney;                                 // +0xC7C
	int		ChaosSuccessRate;                           // +0xC80
	int		ChaosLock;                                  // +0xC84

	DWORD	m_Option;                                   // +0xC88

	int		m_nEventScore;                              // +0xC8C
	int		m_nEventExp;                                // +0xC90
	int		m_nEventMoney;                              // +0xC94
	BYTE	m_bDevilSquareIndex;                        // +0xC98
	BYTE	m_bDevilSquareAuth;                         // +0xC99
	char	m_cBloodCastleIndex;                        // +0xC9A
	char	m_cBloodCastleSubIndex;                     // +0xC9B
	int		m_iBloodCastleEXP;                          // +0xC9C
	BYTE	IsInBattleGround;                           // +0xCA0
	BYTE	HaveWeaponInHand;                           // +0xCA1
	short	EventChipCount;                             // +0xCA2
	int		MutoNumber;                                 // +0xCA4
	int		UseEventServer;                             // +0xCA8
	BYTE	LoadWareHouseInfo;                          // +0xCAC
	BYTE	m_Quest[MAX_DBQUEST];                       // +0xCAD
	BYTE	m_SendQuestInfo;                            // +0xCDF
	int		m_SkyBossMonSheildLinkIndex;                // +0xCE0
	int		m_SkyBossMonSheild;                         // +0xCE4
	int		m_SkyBossMonSheildTime;                     // +0xCE8
	int		m_MaxLifePower;                             // +0xCEC
	int		m_WizardSkillDefense;                       // +0xCF0
	int		m_WizardSkillDefenseTime;                   // +0xCF4
	int		m_PacketChecksumTime;                       // +0xCF8
	int		m_CheckLifeTime;                            // +0xCFC
	BYTE	m_MoveOtherServer;                          // +0xD00
	char	m_BossGoldDerconMapNumber;                  // +0xD01
	BYTE	m_InWebzen;                                 // +0xD02
	char	m_LastTeleportTime;                         // +0xD03
	BYTE	m_ClientHackLogCount;                       // +0xD04
	BYTE	m_ReqWarehouseOpen;                         // +0xD05
	int		m_NotAttackAreaCount;                       // +0xD08
} OBJECTSTRUCT, *LPOBJECTSTRUCT;

static_assert(sizeof(OBJECTSTRUCT) == 0xD0C, "OBJECTSTRUCT: 0xD0C bytes no 0.96.40");
static_assert(offsetof(OBJECTSTRUCT, m_Index) == 0x000, "OBJECTSTRUCT::m_Index");
static_assert(offsetof(OBJECTSTRUCT, Connected) == 0x004, "OBJECTSTRUCT::Connected");
static_assert(offsetof(OBJECTSTRUCT, LoginMsgSnd) == 0x008, "OBJECTSTRUCT::LoginMsgSnd");
static_assert(offsetof(OBJECTSTRUCT, LoginMsgCount) == 0x009, "OBJECTSTRUCT::LoginMsgCount");
static_assert(offsetof(OBJECTSTRUCT, CloseCount) == 0x00A, "OBJECTSTRUCT::CloseCount");
static_assert(offsetof(OBJECTSTRUCT, CloseType) == 0x00B, "OBJECTSTRUCT::CloseType");
static_assert(offsetof(OBJECTSTRUCT, PerSocketContext) == 0x00C, "OBJECTSTRUCT::PerSocketContext");
static_assert(offsetof(OBJECTSTRUCT, m_socket) == 0x010, "OBJECTSTRUCT::m_socket");
static_assert(offsetof(OBJECTSTRUCT, Ip_addr) == 0x014, "OBJECTSTRUCT::Ip_addr");
static_assert(offsetof(OBJECTSTRUCT, UserNumber) == 0x024, "OBJECTSTRUCT::UserNumber");
static_assert(offsetof(OBJECTSTRUCT, DBNumber) == 0x028, "OBJECTSTRUCT::DBNumber");
static_assert(offsetof(OBJECTSTRUCT, Magumsa) == 0x02C, "OBJECTSTRUCT::Magumsa");
static_assert(offsetof(OBJECTSTRUCT, AutoSaveTime) == 0x030, "OBJECTSTRUCT::AutoSaveTime");
static_assert(offsetof(OBJECTSTRUCT, ConnectCheckTime) == 0x034, "OBJECTSTRUCT::ConnectCheckTime");
static_assert(offsetof(OBJECTSTRUCT, CheckTick) == 0x038, "OBJECTSTRUCT::CheckTick");
static_assert(offsetof(OBJECTSTRUCT, CheckSpeedHack) == 0x03C, "OBJECTSTRUCT::CheckSpeedHack");
static_assert(offsetof(OBJECTSTRUCT, CheckTick2) == 0x040, "OBJECTSTRUCT::CheckTick2");
static_assert(offsetof(OBJECTSTRUCT, CheckTickCount) == 0x044, "OBJECTSTRUCT::CheckTickCount");
static_assert(offsetof(OBJECTSTRUCT, iPingTime) == 0x048, "OBJECTSTRUCT::iPingTime");
static_assert(offsetof(OBJECTSTRUCT, m_TimeCount) == 0x04C, "OBJECTSTRUCT::m_TimeCount");
static_assert(offsetof(OBJECTSTRUCT, m_dwPKTimer) == 0x050, "OBJECTSTRUCT::m_dwPKTimer");
static_assert(offsetof(OBJECTSTRUCT, CheckSumTableNum) == 0x054, "OBJECTSTRUCT::CheckSumTableNum");
static_assert(offsetof(OBJECTSTRUCT, CheckSumTime) == 0x058, "OBJECTSTRUCT::CheckSumTime");
static_assert(offsetof(OBJECTSTRUCT, Type) == 0x05C, "OBJECTSTRUCT::Type");
static_assert(offsetof(OBJECTSTRUCT, Live) == 0x05D, "OBJECTSTRUCT::Live");
static_assert(offsetof(OBJECTSTRUCT, CharacterPos) == 0x05E, "OBJECTSTRUCT::CharacterPos");
static_assert(offsetof(OBJECTSTRUCT, AccountID) == 0x05F, "OBJECTSTRUCT::AccountID");
static_assert(offsetof(OBJECTSTRUCT, Name) == 0x06A, "OBJECTSTRUCT::Name");
static_assert(offsetof(OBJECTSTRUCT, LastJoominNumber) == 0x075, "OBJECTSTRUCT::LastJoominNumber");
static_assert(offsetof(OBJECTSTRUCT, Class) == 0x083, "OBJECTSTRUCT::Class");
static_assert(offsetof(OBJECTSTRUCT, DbClass) == 0x084, "OBJECTSTRUCT::DbClass");
static_assert(offsetof(OBJECTSTRUCT, ChangeUP) == 0x085, "OBJECTSTRUCT::ChangeUP");
static_assert(offsetof(OBJECTSTRUCT, Level) == 0x086, "OBJECTSTRUCT::Level");
static_assert(offsetof(OBJECTSTRUCT, LevelUpPoint) == 0x088, "OBJECTSTRUCT::LevelUpPoint");
static_assert(offsetof(OBJECTSTRUCT, Experience) == 0x08C, "OBJECTSTRUCT::Experience");
static_assert(offsetof(OBJECTSTRUCT, NextExp) == 0x090, "OBJECTSTRUCT::NextExp");
static_assert(offsetof(OBJECTSTRUCT, Money) == 0x094, "OBJECTSTRUCT::Money");
static_assert(offsetof(OBJECTSTRUCT, Strength) == 0x098, "OBJECTSTRUCT::Strength");
static_assert(offsetof(OBJECTSTRUCT, Dexterity) == 0x09A, "OBJECTSTRUCT::Dexterity");
static_assert(offsetof(OBJECTSTRUCT, Vitality) == 0x09C, "OBJECTSTRUCT::Vitality");
static_assert(offsetof(OBJECTSTRUCT, Energy) == 0x09E, "OBJECTSTRUCT::Energy");
static_assert(offsetof(OBJECTSTRUCT, Life) == 0x0A0, "OBJECTSTRUCT::Life");
static_assert(offsetof(OBJECTSTRUCT, MaxLife) == 0x0A4, "OBJECTSTRUCT::MaxLife");
static_assert(offsetof(OBJECTSTRUCT, FillLife) == 0x0A8, "OBJECTSTRUCT::FillLife");
static_assert(offsetof(OBJECTSTRUCT, FillLifeMax) == 0x0AC, "OBJECTSTRUCT::FillLifeMax");
static_assert(offsetof(OBJECTSTRUCT, Mana) == 0x0B0, "OBJECTSTRUCT::Mana");
static_assert(offsetof(OBJECTSTRUCT, MaxMana) == 0x0B4, "OBJECTSTRUCT::MaxMana");
static_assert(offsetof(OBJECTSTRUCT, BP) == 0x0B8, "OBJECTSTRUCT::BP");
static_assert(offsetof(OBJECTSTRUCT, MaxBP) == 0x0BC, "OBJECTSTRUCT::MaxBP");
static_assert(offsetof(OBJECTSTRUCT, AddBP) == 0x0C0, "OBJECTSTRUCT::AddBP");
static_assert(offsetof(OBJECTSTRUCT, VitalityToLife) == 0x0C4, "OBJECTSTRUCT::VitalityToLife");
static_assert(offsetof(OBJECTSTRUCT, EnergyToMana) == 0x0C8, "OBJECTSTRUCT::EnergyToMana");
static_assert(offsetof(OBJECTSTRUCT, m_PK_Count) == 0x0CC, "OBJECTSTRUCT::m_PK_Count");
static_assert(offsetof(OBJECTSTRUCT, m_PK_Level) == 0x0CD, "OBJECTSTRUCT::m_PK_Level");
static_assert(offsetof(OBJECTSTRUCT, m_PK_Time) == 0x0D0, "OBJECTSTRUCT::m_PK_Time");
static_assert(offsetof(OBJECTSTRUCT, X) == 0x0D4, "OBJECTSTRUCT::X");
static_assert(offsetof(OBJECTSTRUCT, Y) == 0x0D6, "OBJECTSTRUCT::Y");
static_assert(offsetof(OBJECTSTRUCT, Dir) == 0x0D8, "OBJECTSTRUCT::Dir");
static_assert(offsetof(OBJECTSTRUCT, MapNumber) == 0x0D9, "OBJECTSTRUCT::MapNumber");
static_assert(offsetof(OBJECTSTRUCT, AddLife) == 0x0DA, "OBJECTSTRUCT::AddLife");
static_assert(offsetof(OBJECTSTRUCT, AddMana) == 0x0DC, "OBJECTSTRUCT::AddMana");
static_assert(offsetof(OBJECTSTRUCT, DamageMinus) == 0x0DE, "OBJECTSTRUCT::DamageMinus");
static_assert(offsetof(OBJECTSTRUCT, DamageReflect) == 0x0DF, "OBJECTSTRUCT::DamageReflect");
static_assert(offsetof(OBJECTSTRUCT, MonsterDieGetMoney) == 0x0E0, "OBJECTSTRUCT::MonsterDieGetMoney");
static_assert(offsetof(OBJECTSTRUCT, MonsterDieGetLife) == 0x0E2, "OBJECTSTRUCT::MonsterDieGetLife");
static_assert(offsetof(OBJECTSTRUCT, MonsterDieGetMana) == 0x0E3, "OBJECTSTRUCT::MonsterDieGetMana");
static_assert(offsetof(OBJECTSTRUCT, StartX) == 0x0E4, "OBJECTSTRUCT::StartX");
static_assert(offsetof(OBJECTSTRUCT, StartY) == 0x0E5, "OBJECTSTRUCT::StartY");
static_assert(offsetof(OBJECTSTRUCT, m_OldX) == 0x0E6, "OBJECTSTRUCT::m_OldX");
static_assert(offsetof(OBJECTSTRUCT, m_OldY) == 0x0E8, "OBJECTSTRUCT::m_OldY");
static_assert(offsetof(OBJECTSTRUCT, TX) == 0x0EA, "OBJECTSTRUCT::TX");
static_assert(offsetof(OBJECTSTRUCT, TY) == 0x0EC, "OBJECTSTRUCT::TY");
static_assert(offsetof(OBJECTSTRUCT, MTX) == 0x0EE, "OBJECTSTRUCT::MTX");
static_assert(offsetof(OBJECTSTRUCT, MTY) == 0x0F0, "OBJECTSTRUCT::MTY");
static_assert(offsetof(OBJECTSTRUCT, PathCount) == 0x0F4, "OBJECTSTRUCT::PathCount");
static_assert(offsetof(OBJECTSTRUCT, PathCur) == 0x0F8, "OBJECTSTRUCT::PathCur");
static_assert(offsetof(OBJECTSTRUCT, PathStartEnd) == 0x0FC, "OBJECTSTRUCT::PathStartEnd");
static_assert(offsetof(OBJECTSTRUCT, PathOri) == 0x0FE, "OBJECTSTRUCT::PathOri");
static_assert(offsetof(OBJECTSTRUCT, PathX) == 0x11C, "OBJECTSTRUCT::PathX");
static_assert(offsetof(OBJECTSTRUCT, PathY) == 0x13A, "OBJECTSTRUCT::PathY");
static_assert(offsetof(OBJECTSTRUCT, PathDir) == 0x158, "OBJECTSTRUCT::PathDir");
static_assert(offsetof(OBJECTSTRUCT, PathTime) == 0x168, "OBJECTSTRUCT::PathTime");
static_assert(offsetof(OBJECTSTRUCT, m_MoveGateNumber) == 0x16C, "OBJECTSTRUCT::m_MoveGateNumber");
static_assert(offsetof(OBJECTSTRUCT, Authority) == 0x170, "OBJECTSTRUCT::Authority");
static_assert(offsetof(OBJECTSTRUCT, AuthorityCode) == 0x174, "OBJECTSTRUCT::AuthorityCode");
static_assert(offsetof(OBJECTSTRUCT, Penalty) == 0x178, "OBJECTSTRUCT::Penalty");
static_assert(offsetof(OBJECTSTRUCT, m_cAccountItemBlock) == 0x17C, "OBJECTSTRUCT::m_cAccountItemBlock");
static_assert(offsetof(OBJECTSTRUCT, m_ActState) == 0x180, "OBJECTSTRUCT::m_ActState");
static_assert(offsetof(OBJECTSTRUCT, m_ActionNumber) == 0x184, "OBJECTSTRUCT::m_ActionNumber");
static_assert(offsetof(OBJECTSTRUCT, m_State) == 0x188, "OBJECTSTRUCT::m_State");
static_assert(offsetof(OBJECTSTRUCT, m_StateSub) == 0x18C, "OBJECTSTRUCT::m_StateSub");
static_assert(offsetof(OBJECTSTRUCT, m_Rest) == 0x18D, "OBJECTSTRUCT::m_Rest");
static_assert(offsetof(OBJECTSTRUCT, m_ViewState) == 0x18E, "OBJECTSTRUCT::m_ViewState");
static_assert(offsetof(OBJECTSTRUCT, m_ViewSkillState) == 0x18F, "OBJECTSTRUCT::m_ViewSkillState");
static_assert(offsetof(OBJECTSTRUCT, m_LastMoveTime) == 0x190, "OBJECTSTRUCT::m_LastMoveTime");
static_assert(offsetof(OBJECTSTRUCT, m_LastAttackTime) == 0x194, "OBJECTSTRUCT::m_LastAttackTime");
static_assert(offsetof(OBJECTSTRUCT, m_DetectSpeedHackTime) == 0x198, "OBJECTSTRUCT::m_DetectSpeedHackTime");
static_assert(offsetof(OBJECTSTRUCT, m_SumLastAttackTime) == 0x19C, "OBJECTSTRUCT::m_SumLastAttackTime");
static_assert(offsetof(OBJECTSTRUCT, m_DetectCount) == 0x1A0, "OBJECTSTRUCT::m_DetectCount");
static_assert(offsetof(OBJECTSTRUCT, m_DetectedHackKickCount) == 0x1A4, "OBJECTSTRUCT::m_DetectedHackKickCount");
static_assert(offsetof(OBJECTSTRUCT, m_SpeedHackPenalty) == 0x1A8, "OBJECTSTRUCT::m_SpeedHackPenalty");
static_assert(offsetof(OBJECTSTRUCT, m_AttackSpeedHackDetectedCount) == 0x1AC, "OBJECTSTRUCT::m_AttackSpeedHackDetectedCount");
static_assert(offsetof(OBJECTSTRUCT, m_PacketCheckTime) == 0x1B0, "OBJECTSTRUCT::m_PacketCheckTime");
static_assert(offsetof(OBJECTSTRUCT, m_ShopTime) == 0x1B4, "OBJECTSTRUCT::m_ShopTime");
static_assert(offsetof(OBJECTSTRUCT, m_TotalAttackTime) == 0x1B8, "OBJECTSTRUCT::m_TotalAttackTime");
static_assert(offsetof(OBJECTSTRUCT, m_TotalAttackCount) == 0x1BC, "OBJECTSTRUCT::m_TotalAttackCount");
static_assert(offsetof(OBJECTSTRUCT, TeleportTime) == 0x1C0, "OBJECTSTRUCT::TeleportTime");
static_assert(offsetof(OBJECTSTRUCT, Teleport) == 0x1C4, "OBJECTSTRUCT::Teleport");
static_assert(offsetof(OBJECTSTRUCT, KillerType) == 0x1C5, "OBJECTSTRUCT::KillerType");
static_assert(offsetof(OBJECTSTRUCT, DieRegen) == 0x1C6, "OBJECTSTRUCT::DieRegen");
static_assert(offsetof(OBJECTSTRUCT, RegenOk) == 0x1C7, "OBJECTSTRUCT::RegenOk");
static_assert(offsetof(OBJECTSTRUCT, RegenMapNumber) == 0x1C8, "OBJECTSTRUCT::RegenMapNumber");
static_assert(offsetof(OBJECTSTRUCT, RegenMapX) == 0x1C9, "OBJECTSTRUCT::RegenMapX");
static_assert(offsetof(OBJECTSTRUCT, RegenMapY) == 0x1CA, "OBJECTSTRUCT::RegenMapY");
static_assert(offsetof(OBJECTSTRUCT, RegenTime) == 0x1CC, "OBJECTSTRUCT::RegenTime");
static_assert(offsetof(OBJECTSTRUCT, MaxRegenTime) == 0x1D0, "OBJECTSTRUCT::MaxRegenTime");
static_assert(offsetof(OBJECTSTRUCT, m_PosNum) == 0x1D4, "OBJECTSTRUCT::m_PosNum");
static_assert(offsetof(OBJECTSTRUCT, LifeRefillTimer) == 0x1D8, "OBJECTSTRUCT::LifeRefillTimer");
static_assert(offsetof(OBJECTSTRUCT, CurActionTime) == 0x1DC, "OBJECTSTRUCT::CurActionTime");
static_assert(offsetof(OBJECTSTRUCT, NextActionTime) == 0x1E0, "OBJECTSTRUCT::NextActionTime");
static_assert(offsetof(OBJECTSTRUCT, DelayActionTime) == 0x1E4, "OBJECTSTRUCT::DelayActionTime");
static_assert(offsetof(OBJECTSTRUCT, DelayLevel) == 0x1E8, "OBJECTSTRUCT::DelayLevel");
static_assert(offsetof(OBJECTSTRUCT, m_PoisonBeattackCount) == 0x1E9, "OBJECTSTRUCT::m_PoisonBeattackCount");
static_assert(offsetof(OBJECTSTRUCT, m_ColdBeattackCount) == 0x1EA, "OBJECTSTRUCT::m_ColdBeattackCount");
static_assert(offsetof(OBJECTSTRUCT, lpAttackObj) == 0x1EC, "OBJECTSTRUCT::lpAttackObj");
static_assert(offsetof(OBJECTSTRUCT, m_SkillNumber) == 0x1F0, "OBJECTSTRUCT::m_SkillNumber");
static_assert(offsetof(OBJECTSTRUCT, m_SkillTime) == 0x1F4, "OBJECTSTRUCT::m_SkillTime");
static_assert(offsetof(OBJECTSTRUCT, m_ManaFillCount) == 0x1F8, "OBJECTSTRUCT::m_ManaFillCount");
static_assert(offsetof(OBJECTSTRUCT, m_LifeFillCount) == 0x1F9, "OBJECTSTRUCT::m_LifeFillCount");
static_assert(offsetof(OBJECTSTRUCT, SelfDefense) == 0x1FC, "OBJECTSTRUCT::SelfDefense");
static_assert(offsetof(OBJECTSTRUCT, SelfDefenseTime) == 0x210, "OBJECTSTRUCT::SelfDefenseTime");
static_assert(offsetof(OBJECTSTRUCT, MySelfDefenseTime) == 0x224, "OBJECTSTRUCT::MySelfDefenseTime");
static_assert(offsetof(OBJECTSTRUCT, m_Drink) == 0x228, "OBJECTSTRUCT::m_Drink");
static_assert(offsetof(OBJECTSTRUCT, m_SkillDefense) == 0x22C, "OBJECTSTRUCT::m_SkillDefense");
static_assert(offsetof(OBJECTSTRUCT, m_SkillDefenseTime) == 0x230, "OBJECTSTRUCT::m_SkillDefenseTime");
static_assert(offsetof(OBJECTSTRUCT, m_SkillAttack) == 0x234, "OBJECTSTRUCT::m_SkillAttack");
static_assert(offsetof(OBJECTSTRUCT, m_SkillAttackTime) == 0x238, "OBJECTSTRUCT::m_SkillAttackTime");
static_assert(offsetof(OBJECTSTRUCT, m_SkillAttack2) == 0x23C, "OBJECTSTRUCT::m_SkillAttack2");
static_assert(offsetof(OBJECTSTRUCT, m_SkillAttackTime2) == 0x240, "OBJECTSTRUCT::m_SkillAttackTime2");
static_assert(offsetof(OBJECTSTRUCT, m_SkillAddLife) == 0x244, "OBJECTSTRUCT::m_SkillAddLife");
static_assert(offsetof(OBJECTSTRUCT, m_SkillAddLifeTime) == 0x248, "OBJECTSTRUCT::m_SkillAddLifeTime");
static_assert(offsetof(OBJECTSTRUCT, m_SkillHarden) == 0x24C, "OBJECTSTRUCT::m_SkillHarden");
static_assert(offsetof(OBJECTSTRUCT, m_SkillHardenTime) == 0x250, "OBJECTSTRUCT::m_SkillHardenTime");
static_assert(offsetof(OBJECTSTRUCT, m_SkillMagumReduceDefense) == 0x254, "OBJECTSTRUCT::m_SkillMagumReduceDefense");
static_assert(offsetof(OBJECTSTRUCT, m_SkillMagumReduceDefenseTime) == 0x258, "OBJECTSTRUCT::m_SkillMagumReduceDefenseTime");
static_assert(offsetof(OBJECTSTRUCT, PartyNumber) == 0x25C, "OBJECTSTRUCT::PartyNumber");
static_assert(offsetof(OBJECTSTRUCT, PartyTargetUser) == 0x260, "OBJECTSTRUCT::PartyTargetUser");
static_assert(offsetof(OBJECTSTRUCT, GuildNumber) == 0x264, "OBJECTSTRUCT::GuildNumber");
static_assert(offsetof(OBJECTSTRUCT, lpGuild) == 0x268, "OBJECTSTRUCT::lpGuild");
static_assert(offsetof(OBJECTSTRUCT, GuildName) == 0x26C, "OBJECTSTRUCT::GuildName");
static_assert(offsetof(OBJECTSTRUCT, m_RecallMon) == 0x278, "OBJECTSTRUCT::m_RecallMon");
static_assert(offsetof(OBJECTSTRUCT, m_Change) == 0x27C, "OBJECTSTRUCT::m_Change");
static_assert(offsetof(OBJECTSTRUCT, TargetNumber) == 0x280, "OBJECTSTRUCT::TargetNumber");
static_assert(offsetof(OBJECTSTRUCT, TargetShopNumber) == 0x282, "OBJECTSTRUCT::TargetShopNumber");
static_assert(offsetof(OBJECTSTRUCT, ShopNumber) == 0x284, "OBJECTSTRUCT::ShopNumber");
static_assert(offsetof(OBJECTSTRUCT, LastAttackerID) == 0x286, "OBJECTSTRUCT::LastAttackerID");
static_assert(offsetof(OBJECTSTRUCT, m_AttackDamageMin) == 0x288, "OBJECTSTRUCT::m_AttackDamageMin");
static_assert(offsetof(OBJECTSTRUCT, m_AttackDamageMax) == 0x28C, "OBJECTSTRUCT::m_AttackDamageMax");
static_assert(offsetof(OBJECTSTRUCT, m_MagicDamageMin) == 0x290, "OBJECTSTRUCT::m_MagicDamageMin");
static_assert(offsetof(OBJECTSTRUCT, m_MagicDamageMax) == 0x294, "OBJECTSTRUCT::m_MagicDamageMax");
static_assert(offsetof(OBJECTSTRUCT, m_AttackDamageLeft) == 0x298, "OBJECTSTRUCT::m_AttackDamageLeft");
static_assert(offsetof(OBJECTSTRUCT, m_AttackDamageRight) == 0x29C, "OBJECTSTRUCT::m_AttackDamageRight");
static_assert(offsetof(OBJECTSTRUCT, m_AttackDamageMaxLeft) == 0x2A0, "OBJECTSTRUCT::m_AttackDamageMaxLeft");
static_assert(offsetof(OBJECTSTRUCT, m_AttackDamageMinLeft) == 0x2A4, "OBJECTSTRUCT::m_AttackDamageMinLeft");
static_assert(offsetof(OBJECTSTRUCT, m_AttackDamageMaxRight) == 0x2A8, "OBJECTSTRUCT::m_AttackDamageMaxRight");
static_assert(offsetof(OBJECTSTRUCT, m_AttackDamageMinRight) == 0x2AC, "OBJECTSTRUCT::m_AttackDamageMinRight");
static_assert(offsetof(OBJECTSTRUCT, m_AttackRating) == 0x2B0, "OBJECTSTRUCT::m_AttackRating");
static_assert(offsetof(OBJECTSTRUCT, m_AttackSpeed) == 0x2B4, "OBJECTSTRUCT::m_AttackSpeed");
static_assert(offsetof(OBJECTSTRUCT, m_MagicSpeed) == 0x2B8, "OBJECTSTRUCT::m_MagicSpeed");
static_assert(offsetof(OBJECTSTRUCT, m_Defense) == 0x2BC, "OBJECTSTRUCT::m_Defense");
static_assert(offsetof(OBJECTSTRUCT, m_MagicDefense) == 0x2C0, "OBJECTSTRUCT::m_MagicDefense");
static_assert(offsetof(OBJECTSTRUCT, m_SuccessfulBlocking) == 0x2C4, "OBJECTSTRUCT::m_SuccessfulBlocking");
static_assert(offsetof(OBJECTSTRUCT, m_MoveSpeed) == 0x2C8, "OBJECTSTRUCT::m_MoveSpeed");
static_assert(offsetof(OBJECTSTRUCT, m_MoveRange) == 0x2CA, "OBJECTSTRUCT::m_MoveRange");
static_assert(offsetof(OBJECTSTRUCT, m_AttackRange) == 0x2CC, "OBJECTSTRUCT::m_AttackRange");
static_assert(offsetof(OBJECTSTRUCT, m_AttackType) == 0x2CE, "OBJECTSTRUCT::m_AttackType");
static_assert(offsetof(OBJECTSTRUCT, m_ViewRange) == 0x2D0, "OBJECTSTRUCT::m_ViewRange");
static_assert(offsetof(OBJECTSTRUCT, m_Attribute) == 0x2D2, "OBJECTSTRUCT::m_Attribute");
static_assert(offsetof(OBJECTSTRUCT, m_ItemRate) == 0x2D4, "OBJECTSTRUCT::m_ItemRate");
static_assert(offsetof(OBJECTSTRUCT, m_MoneyRate) == 0x2D6, "OBJECTSTRUCT::m_MoneyRate");
static_assert(offsetof(OBJECTSTRUCT, m_CriticalDamage) == 0x2D8, "OBJECTSTRUCT::m_CriticalDamage");
static_assert(offsetof(OBJECTSTRUCT, m_ExcelentDamage) == 0x2DC, "OBJECTSTRUCT::m_ExcelentDamage");
static_assert(offsetof(OBJECTSTRUCT, m_lpMagicBack) == 0x2E0, "OBJECTSTRUCT::m_lpMagicBack");
static_assert(offsetof(OBJECTSTRUCT, Magic) == 0x2E4, "OBJECTSTRUCT::Magic");
static_assert(offsetof(OBJECTSTRUCT, MagicCount) == 0x2E8, "OBJECTSTRUCT::MagicCount");
static_assert(offsetof(OBJECTSTRUCT, UseMagicNumber) == 0x2E9, "OBJECTSTRUCT::UseMagicNumber");
static_assert(offsetof(OBJECTSTRUCT, UseMagicTime) == 0x2EC, "OBJECTSTRUCT::UseMagicTime");
static_assert(offsetof(OBJECTSTRUCT, UseMagicCount) == 0x2F0, "OBJECTSTRUCT::UseMagicCount");
static_assert(offsetof(OBJECTSTRUCT, OSAttackSerial) == 0x2F2, "OBJECTSTRUCT::OSAttackSerial");
static_assert(offsetof(OBJECTSTRUCT, SASCount) == 0x2F4, "OBJECTSTRUCT::SASCount");
static_assert(offsetof(OBJECTSTRUCT, SkillAttackTime) == 0x2F8, "OBJECTSTRUCT::SkillAttackTime");
static_assert(offsetof(OBJECTSTRUCT, CharSet) == 0x2FC, "OBJECTSTRUCT::CharSet");
static_assert(offsetof(OBJECTSTRUCT, m_Resistance) == 0x307, "OBJECTSTRUCT::m_Resistance");
static_assert(offsetof(OBJECTSTRUCT, FrustrumX) == 0x30C, "OBJECTSTRUCT::FrustrumX");
static_assert(offsetof(OBJECTSTRUCT, FrustrumY) == 0x31C, "OBJECTSTRUCT::FrustrumY");
static_assert(offsetof(OBJECTSTRUCT, VpPlayer) == 0x32C, "OBJECTSTRUCT::VpPlayer");
static_assert(offsetof(OBJECTSTRUCT, VpPlayer2) == 0x6B0, "OBJECTSTRUCT::VpPlayer2");
static_assert(offsetof(OBJECTSTRUCT, VPCount) == 0xA34, "OBJECTSTRUCT::VPCount");
static_assert(offsetof(OBJECTSTRUCT, VPCount2) == 0xA38, "OBJECTSTRUCT::VPCount2");
static_assert(offsetof(OBJECTSTRUCT, sHD) == 0xA3C, "OBJECTSTRUCT::sHD");
static_assert(offsetof(OBJECTSTRUCT, sHDCount) == 0xC1C, "OBJECTSTRUCT::sHDCount");
static_assert(offsetof(OBJECTSTRUCT, m_IfState) == 0xC1E, "OBJECTSTRUCT::m_IfState");
static_assert(offsetof(OBJECTSTRUCT, m_InterfaceTime) == 0xC20, "OBJECTSTRUCT::m_InterfaceTime");
static_assert(offsetof(OBJECTSTRUCT, pInventory) == 0xC24, "OBJECTSTRUCT::pInventory");
static_assert(offsetof(OBJECTSTRUCT, pInventoryMap) == 0xC28, "OBJECTSTRUCT::pInventoryMap");
static_assert(offsetof(OBJECTSTRUCT, pInventoryCount) == 0xC2C, "OBJECTSTRUCT::pInventoryCount");
static_assert(offsetof(OBJECTSTRUCT, pTransaction) == 0xC30, "OBJECTSTRUCT::pTransaction");
static_assert(offsetof(OBJECTSTRUCT, Inventory1) == 0xC34, "OBJECTSTRUCT::Inventory1");
static_assert(offsetof(OBJECTSTRUCT, InventoryMap1) == 0xC38, "OBJECTSTRUCT::InventoryMap1");
static_assert(offsetof(OBJECTSTRUCT, InventoryCount1) == 0xC3C, "OBJECTSTRUCT::InventoryCount1");
static_assert(offsetof(OBJECTSTRUCT, Inventory2) == 0xC40, "OBJECTSTRUCT::Inventory2");
static_assert(offsetof(OBJECTSTRUCT, InventoryMap2) == 0xC44, "OBJECTSTRUCT::InventoryMap2");
static_assert(offsetof(OBJECTSTRUCT, InventoryCount2) == 0xC48, "OBJECTSTRUCT::InventoryCount2");
static_assert(offsetof(OBJECTSTRUCT, Trade) == 0xC4C, "OBJECTSTRUCT::Trade");
static_assert(offsetof(OBJECTSTRUCT, TradeMap) == 0xC50, "OBJECTSTRUCT::TradeMap");
static_assert(offsetof(OBJECTSTRUCT, TradeMoney) == 0xC54, "OBJECTSTRUCT::TradeMoney");
static_assert(offsetof(OBJECTSTRUCT, TradeOk) == 0xC58, "OBJECTSTRUCT::TradeOk");
static_assert(offsetof(OBJECTSTRUCT, pWarehouse) == 0xC5C, "OBJECTSTRUCT::pWarehouse");
static_assert(offsetof(OBJECTSTRUCT, pWarehouseMap) == 0xC60, "OBJECTSTRUCT::pWarehouseMap");
static_assert(offsetof(OBJECTSTRUCT, WarehouseCount) == 0xC64, "OBJECTSTRUCT::WarehouseCount");
static_assert(offsetof(OBJECTSTRUCT, WarehousePW) == 0xC66, "OBJECTSTRUCT::WarehousePW");
static_assert(offsetof(OBJECTSTRUCT, WarehouseLock) == 0xC68, "OBJECTSTRUCT::WarehouseLock");
static_assert(offsetof(OBJECTSTRUCT, WarehouseUnfailLock) == 0xC69, "OBJECTSTRUCT::WarehouseUnfailLock");
static_assert(offsetof(OBJECTSTRUCT, WarehouseMoney) == 0xC6C, "OBJECTSTRUCT::WarehouseMoney");
static_assert(offsetof(OBJECTSTRUCT, WarehouseSave) == 0xC70, "OBJECTSTRUCT::WarehouseSave");
static_assert(offsetof(OBJECTSTRUCT, pChaosBox) == 0xC74, "OBJECTSTRUCT::pChaosBox");
static_assert(offsetof(OBJECTSTRUCT, pChaosBoxMap) == 0xC78, "OBJECTSTRUCT::pChaosBoxMap");
static_assert(offsetof(OBJECTSTRUCT, ChaosMoney) == 0xC7C, "OBJECTSTRUCT::ChaosMoney");
static_assert(offsetof(OBJECTSTRUCT, ChaosSuccessRate) == 0xC80, "OBJECTSTRUCT::ChaosSuccessRate");
static_assert(offsetof(OBJECTSTRUCT, ChaosLock) == 0xC84, "OBJECTSTRUCT::ChaosLock");
static_assert(offsetof(OBJECTSTRUCT, m_Option) == 0xC88, "OBJECTSTRUCT::m_Option");
static_assert(offsetof(OBJECTSTRUCT, m_nEventScore) == 0xC8C, "OBJECTSTRUCT::m_nEventScore");
static_assert(offsetof(OBJECTSTRUCT, m_nEventExp) == 0xC90, "OBJECTSTRUCT::m_nEventExp");
static_assert(offsetof(OBJECTSTRUCT, m_nEventMoney) == 0xC94, "OBJECTSTRUCT::m_nEventMoney");
static_assert(offsetof(OBJECTSTRUCT, m_bDevilSquareIndex) == 0xC98, "OBJECTSTRUCT::m_bDevilSquareIndex");
static_assert(offsetof(OBJECTSTRUCT, m_bDevilSquareAuth) == 0xC99, "OBJECTSTRUCT::m_bDevilSquareAuth");
static_assert(offsetof(OBJECTSTRUCT, m_cBloodCastleIndex) == 0xC9A, "OBJECTSTRUCT::m_cBloodCastleIndex");
static_assert(offsetof(OBJECTSTRUCT, m_cBloodCastleSubIndex) == 0xC9B, "OBJECTSTRUCT::m_cBloodCastleSubIndex");
static_assert(offsetof(OBJECTSTRUCT, m_iBloodCastleEXP) == 0xC9C, "OBJECTSTRUCT::m_iBloodCastleEXP");
static_assert(offsetof(OBJECTSTRUCT, IsInBattleGround) == 0xCA0, "OBJECTSTRUCT::IsInBattleGround");
static_assert(offsetof(OBJECTSTRUCT, HaveWeaponInHand) == 0xCA1, "OBJECTSTRUCT::HaveWeaponInHand");
static_assert(offsetof(OBJECTSTRUCT, EventChipCount) == 0xCA2, "OBJECTSTRUCT::EventChipCount");
static_assert(offsetof(OBJECTSTRUCT, MutoNumber) == 0xCA4, "OBJECTSTRUCT::MutoNumber");
static_assert(offsetof(OBJECTSTRUCT, UseEventServer) == 0xCA8, "OBJECTSTRUCT::UseEventServer");
static_assert(offsetof(OBJECTSTRUCT, LoadWareHouseInfo) == 0xCAC, "OBJECTSTRUCT::LoadWareHouseInfo");
static_assert(offsetof(OBJECTSTRUCT, m_Quest) == 0xCAD, "OBJECTSTRUCT::m_Quest");
static_assert(offsetof(OBJECTSTRUCT, m_SendQuestInfo) == 0xCDF, "OBJECTSTRUCT::m_SendQuestInfo");
static_assert(offsetof(OBJECTSTRUCT, m_SkyBossMonSheildLinkIndex) == 0xCE0, "OBJECTSTRUCT::m_SkyBossMonSheildLinkIndex");
static_assert(offsetof(OBJECTSTRUCT, m_SkyBossMonSheild) == 0xCE4, "OBJECTSTRUCT::m_SkyBossMonSheild");
static_assert(offsetof(OBJECTSTRUCT, m_SkyBossMonSheildTime) == 0xCE8, "OBJECTSTRUCT::m_SkyBossMonSheildTime");
static_assert(offsetof(OBJECTSTRUCT, m_MaxLifePower) == 0xCEC, "OBJECTSTRUCT::m_MaxLifePower");
static_assert(offsetof(OBJECTSTRUCT, m_WizardSkillDefense) == 0xCF0, "OBJECTSTRUCT::m_WizardSkillDefense");
static_assert(offsetof(OBJECTSTRUCT, m_WizardSkillDefenseTime) == 0xCF4, "OBJECTSTRUCT::m_WizardSkillDefenseTime");
static_assert(offsetof(OBJECTSTRUCT, m_PacketChecksumTime) == 0xCF8, "OBJECTSTRUCT::m_PacketChecksumTime");
static_assert(offsetof(OBJECTSTRUCT, m_CheckLifeTime) == 0xCFC, "OBJECTSTRUCT::m_CheckLifeTime");
static_assert(offsetof(OBJECTSTRUCT, m_MoveOtherServer) == 0xD00, "OBJECTSTRUCT::m_MoveOtherServer");
static_assert(offsetof(OBJECTSTRUCT, m_BossGoldDerconMapNumber) == 0xD01, "OBJECTSTRUCT::m_BossGoldDerconMapNumber");
static_assert(offsetof(OBJECTSTRUCT, m_InWebzen) == 0xD02, "OBJECTSTRUCT::m_InWebzen");
static_assert(offsetof(OBJECTSTRUCT, m_LastTeleportTime) == 0xD03, "OBJECTSTRUCT::m_LastTeleportTime");
static_assert(offsetof(OBJECTSTRUCT, m_ClientHackLogCount) == 0xD04, "OBJECTSTRUCT::m_ClientHackLogCount");
static_assert(offsetof(OBJECTSTRUCT, m_ReqWarehouseOpen) == 0xD05, "OBJECTSTRUCT::m_ReqWarehouseOpen");
static_assert(offsetof(OBJECTSTRUCT, m_NotAttackAreaCount) == 0xD08, "OBJECTSTRUCT::m_NotAttackAreaCount");



extern OBJECTSTRUCT		gObj[];
extern short RoadPathTable[];

extern int gServerMaxUser;

extern void  gObjInit();
extern void  gObjEnd();
extern short gObjMemFree(int index);
extern short gObjSometimeClose(int index);

extern void gObjDestroy(SOCKET aSocket, int client);
extern short gObjAddSearch(SOCKET aSocket,char *ip);
extern short gObjAdd(SOCKET aSocket,char *ip, int aIndex);
extern short gObjAdd();
extern short gObjAddCallMon();
extern short gObjDel(int socket);
extern int gObjGameClose(int aIndex);
extern int gObjGetSocket(SOCKET socket);
extern void gObjBillRequest(LPOBJECTSTRUCT lpObj);
extern void gObjUserKill(int aIndex);
extern void gObjViewportClose(LPOBJECTSTRUCT lpObj);
extern BOOL gObjJoominCheck(int aIndex, char *szInJN);
extern BOOL gObjTaiwanJoominCheck(int aIndex, char *szInJN);

extern char *gObjGetAccountId(int aIndex);
extern int   gObjGetIndex(char *szId);
extern void  gObjSendUserStatistic(int aIndex, int iMinLevel, int iMaxLevel);	// 0.96.40 (0x0047CAF0)
extern LPOBJECTSTRUCT gObjFind(char* szName);	// 0.96.40 (0x0047CCC0)
extern BOOL  gObjUserIdConnectCheck(char *szId, int index);
extern BOOL gObjIsConnectedGP(int aIndex);
extern BOOL gObjIsConnected(LPOBJECTSTRUCT lpObj);
extern BOOL gObjIsConnected(LPOBJECTSTRUCT lpObj, int dbnumber);
extern BOOL gObjIsConnected(int aIndex);
extern BOOL gObjIsAccontConnect(int aIndex, char *accountid);
extern BOOL gObjIsGamePlaing(LPOBJECTSTRUCT lpObj);
extern BOOL gObjCheckXYMapTile(LPOBJECTSTRUCT lpObj);

extern BOOL gObjSetAccountLogin(int aIndex, char* szId, int aUserNumber, int aDBNumber, char *JoominNumber);
extern BOOL  gObjSetCharacter(BYTE *lpdata, int aIndex);
extern BOOL  gObjSetMonster(int aIndex, int MonsterClass);
extern BOOL  gObjSetPosMonster(int aIndex, int PosTableNum);

extern void gObjViewportListCreate(short aIndex);
extern void gObjViewportListDestroy(short aIndex);
extern void gObjViewportListProtocol(short aIndex);
extern void gObjSetState();
extern void gObjSecondProc();

extern void gObjStateSetCreate(int aIndex);

extern void gObjViewportPaint(HWND hWnd, short aIndex);

extern void ObjectMapJoinPositionSend(short aIndex);

extern void gObjViewportListProtocol(short aIndex);


extern int  gObjGetUserNumber(int aIndex);
extern int  gObjGetNumber(int aIndex, int & UN, int & DBN);

extern void gObjLevelUp(LPOBJECTSTRUCT lpObj, int addexp);
extern int  gObjLevelUpPointAdd(BYTE type, LPOBJECTSTRUCT lpObj);

extern BYTE LevelSmallConvert(int aIndex, int inventoryindex);
extern BYTE LevelSmallConvert(int level);
extern BYTE gObjInventoryInsertItem(int aIndex, int item_num);
extern BYTE gObjInventoryInsertItem(int aIndex, CItem item);
extern BYTE gObjInventoryInsertItem(int aIndex, CMapItem * item);
extern BYTE gObjInventoryInsertItemTemp(LPOBJECTSTRUCT lpObj, CMapItem *Item);
extern BYTE gObjShopBuyInventoryInsertItem(int aIndex, CItem item);
extern BOOL gObjSearchItem(LPOBJECTSTRUCT lpObj, int item_type, int add_dur);
extern BOOL gObjSearchItemMinus(LPOBJECTSTRUCT lpObj, int pos, int m_dur);

extern BYTE gObjInventoryDeleteItem(int aIndex, int itempos);
extern void gObjInventoryItemSet(int aIndex, int itempos, BYTE set_byte);
extern int  gObjGetItemCountInInventory(int aIndex, int itemtype, int itemindex);	// 0x0047D050
extern int  gObjGetItemCountInInventory(int aIndex, int itemnum);	// 0x0047D110
extern void gObjDelteItemCountInInventory(int aIndex, int itemtype, int itemindex, int count);	// 0x0047D1C0
extern BOOL gUserFindDevilSquareKeyEyes(int aIndex);	// 0x0047C9F0
extern BOOL gObjFind10EventChip(int aIndex);	// 0x0047CD70 (T51)
extern BOOL gObjDelete10EventChip(int aIndex);	// 0x0047CE30 (T51)
extern void gObjInventoryItemBoxSet(int aIndex, int itempos, int xl, int yl, BYTE set_byte);
extern void gObjMakePreviewCharSet(int aIndex);
// 0.96.40 (T27)
extern void gObjSetBP(int aIndex);
extern void gObjCalcMaxLifePower(int aIndex);
extern void gObjGetStatPointState(int aIndex, short & AddPoint, short & MaxAddPoint);
extern void gObjMagicAddEnergyCheckOnOff(int flag);

extern void gObjAddMsgSend(LPOBJECTSTRUCT lpObj, int aMsgCode, int aIndex, int SubCode=0);
extern void gObjSecondDurDown(LPOBJECTSTRUCT lpObj);
extern void gObjAddMsgSendDelay(LPOBJECTSTRUCT lpObj, int aMsgCode, int aIndex, int delay, int SubCode=0);

extern void InitFrustrum();
extern void CreateFrustrum(int x,int y, int aIndex);

extern void gObjAllDel();

extern BOOL gObjAttack(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, CMagicInf *lpMagic, int magicsend, BYTE MSBFlag, int AttackDamage=0);
// 0.96.40 (T40)
extern void gObjLifeCheck(LPOBJECTSTRUCT lpTargetObj, LPOBJECTSTRUCT lpObj, int AttackDamage, int DamageSendType, int MSBFlag, BYTE MSBDamage);
extern int  gObjCheckAttackArea(int aIndex, int TarObjIndex);
extern BOOL retCalcSkillResistance(LPOBJECTSTRUCT lpTargetObj, BOOL isDouble);
extern BOOL gObjDenorantSprite(LPOBJECTSTRUCT lpObj);
extern void gObjWeaponDurDown(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int type);
extern void gObjArmorRandomDurDown(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpAttackObj);

extern void gObjMsgProc(LPOBJECTSTRUCT lpObj);
extern BOOL gObjBackSpring(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj);
extern BYTE GetPathPacketDirPos(int px, int py);
extern int  gObjCalDistance(LPOBJECTSTRUCT lpObj1, LPOBJECTSTRUCT lpObj2);

// SECURITY FIX (2026-12-02): zen is an int with no upper limit, so adding to it (selling, trade, picking
// up, events) could wrap to a negative value. Every addition goes through this cap.
#define MAX_ZEN		2000000000
inline int gObjMoneyAddCapped(int money, __int64 add)
{
	__int64 r = (__int64)money + add;
	if( r > MAX_ZEN ) r = MAX_ZEN;
	if( r < 0 ) r = 0;
	return (int)r;
}


extern void gObjTeleportMagicUse(int aIndex, BYTE x, BYTE y);
extern int  gObjMagicManaUse(LPOBJECTSTRUCT lpObj, CMagicInf *lpMagic);
extern BOOL gObjCheckTeleportArea(int aIndex, BYTE x, BYTE y);			// 0.96.40 (0x0047C3F0)
extern int  gObjMagicBPUse(LPOBJECTSTRUCT lpObj, CMagicInf *lpMagic);	// 0.96.40 (0x00478BD0)
extern BOOL gObjPosMagicAttack(LPOBJECTSTRUCT lpObj, CMagicInf *lpMagic, BYTE x, BYTE y);
extern BOOL gObjMoveGate(int aIndex, int gatenumber);	// 0.96.40 (0x00477760): returns whether it moved
extern void gObjSetPosition(int aIndex, int x, int y);
extern void gObjMoveDataLoadingOK(int aIndex);
extern void gObjTeleport(int aIndex, int map, int x, int y);

extern int gObjMagicAdd(LPOBJECTSTRUCT lpObj, BYTE Type, BYTE Index, BYTE Level, BYTE & SkillNumber);
extern int gObjMagicAdd(LPOBJECTSTRUCT lpObj, BYTE aSkill, BYTE Level);
extern CMagicInf *gObjGetMagic(LPOBJECTSTRUCT lpObj, int mIndex);
extern CMagicInf *gObjGetMagicSearch(LPOBJECTSTRUCT lpObj, BYTE skillnumber);


extern void MonsterAndMsgProc();
extern void MoveMonsterProc();


extern void gObjTradeCancel(int aIndex);
extern void gObjTradeOkButton(int aIndex);

extern BYTE gObjInventoryMoveItem(int aIndex, BYTE source, BYTE target, int & durSsend, int & durTsend, BYTE sFlag, BYTE tFlag, LPBYTE siteminfo );
extern void gObjInventory2MoveItem(int aIndex, BYTE source, BYTE target);
extern BYTE gObjTradeInventoryMove(LPOBJECTSTRUCT lpObj, BYTE source, BYTE target);
extern BYTE gObjTradeTradeMove(LPOBJECTSTRUCT lpObj, BYTE source, BYTE target);
extern BYTE gObjInventoryTradeMove(LPOBJECTSTRUCT lpObj, BYTE source, BYTE target);

extern int gObjInventoryTrans(int aIndex);
extern int gObjInventoryCommit(int aIndex);

extern BOOL gObjItemLevelUp(LPOBJECTSTRUCT lpObj, int source, int target);
extern BOOL gObjItemRandomLevelUp(LPOBJECTSTRUCT lpObj, int source, int target);


extern void gObjUseDrink(LPOBJECTSTRUCT lpObj, int level);	// 0x00474A70
extern BOOL gObjItemRandomOption3Up(LPOBJECTSTRUCT lpObj, int source, int target);
extern BOOL gObjCheckStatPointUp(int aIndex);	// 0x0047D4F0
extern void gObjUsePlusStatFruit(int aIndex, int pos);	// 0x0047D810
extern void gObjAbilityReSet(LPOBJECTSTRUCT lpObj);

extern DWORD gGetItemNumber();
extern void gPlusItemNumber();


extern void gObjAllDisconnect();
extern void gObjAllLogOut();
extern void gObjCloseSet(int aIndex, int Flag);

extern BOOL gObjCheckViewport(int aIndex, int x, int y);
extern BOOL gObjCheckTileArea(int aIndex, int x, int y, int dis);	// 0x00461880
extern BOOL gObjPositionCheck(LPOBJECTSTRUCT lpObj);
// SECURITY FIX (2026-12-02): is the character, by its validated position, inside the rectangle (ProtocolMove.cpp)?
extern BOOL gObjMoveIsInRect(int aIndex, int sx, int sy, int ex, int ey);
// FIX (2026-12-02): clears the movement record when the character enters the game (ProtocolMove.cpp).
extern void gObjMoveRecReset(int aIndex);

//------------------------------------------------------------------------------------
// 길드..
extern int  gObjGuildMasterCapacityTest(LPOBJECTSTRUCT lpObj);
extern void gObjGuildWarEndSend(LPOBJECTSTRUCT lpObj, BYTE Result1, BYTE Result2);
extern void gObjGuildWarEndSend(LPGUILD_INFO lpGuild1, LPGUILD_INFO lpGuild2, BYTE Result1, BYTE Result2);
extern int  gObjGuildWarProc(LPGUILD_INFO lpGuild1, LPGUILD_INFO lpGuild2, int score);
extern void gObjGuildWarEnd(LPGUILD_INFO lpGuild, LPGUILD_INFO lpTargetGuild);
//------------------------------------------------------------------------------------

extern BOOL gObjGetPkTime(LPOBJECTSTRUCT lpObj, int & hour, int & min);
extern BOOL gObjInventorySearchSerialNumber(LPOBJECTSTRUCT lpObj, DWORD serial);
extern void ItemIsBufExOption(LPBYTE buf, CItem * lpItem);
extern void gObjSetInventory1Pointer(LPOBJECTSTRUCT lpObj);
extern void gObjGiveItemWarehouseSearch(LPOBJECTSTRUCT lpObj, int maxlevel);	// 0.96.40 (0x00463A90)
extern BYTE gObjWarehouseInsertItem(LPOBJECTSTRUCT lpObj, int type, int index, int level, int pos);	// 0.96.40 (0x004639F0)

extern void gObjMagicTextSave(LPOBJECTSTRUCT lpObj);
extern void gObjItemTextSave(LPOBJECTSTRUCT lpObj);
extern void gObjWarehouseTextSave(LPOBJECTSTRUCT lpObj);

extern BYTE gObjWarehouseInsertItemPos(int aIndex, CItem item, int pos, int source);
extern void gObjWarehouseItemSet(int aIndex, int itempos, BYTE set_byte);

extern BOOL gObjMonsterCall(int aIndex, int MonsterType, int x, int y);
extern BOOL gObjChangeUse(LPOBJECTSTRUCT lpObj);
extern void gObjMonsterCallKill(int aIndex);
extern BOOL gObjBackSpring2(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int count);


// 옵션 설정 부분
extern void gObjSetTradeOption(int aIndex, int option);
extern void gObjClearViewport(LPOBJECTSTRUCT lpObj);
extern void gObjViewportListProtocolDestroy(LPOBJECTSTRUCT lpObj);
extern void gObjViewportListProtocolCreate(LPOBJECTSTRUCT lpObj);

extern int GetMapMoveLevel(LPOBJECTSTRUCT lpObj, int mapnumber, int max_over);

extern BYTE gObjChaosBoxInsertItemPos(int aIndex, CItem item, int pos, int source);
extern void gObjChaosItemSet(int aIndex, int itempos, BYTE set_byte);

extern BOOL gObjCanItemTouch(LPOBJECTSTRUCT lpObj);
extern BOOL gObjCanItemTouch(LPOBJECTSTRUCT lpObj, int type);
extern void gObjDelayLifeCheck(int aIndex);


// T04: user.cpp functions that came to be used by another file.
extern void gObjCharTradeClear(LPOBJECTSTRUCT lpObj);
extern BOOL ExtentCheck(int x, int y, int w, int h);
extern void gObjSetInventory2Pointer(LPOBJECTSTRUCT lpObj);
extern void gObjCalCharacter(int aIndex);
extern void gObjExtItemApply(LPOBJECTSTRUCT lpObj);	// 0.96.40 (0x00453C40)
extern void gObjInterfaceTimeCheck(LPOBJECTSTRUCT lpObj);
extern void gObjPkDownTimeCheck(LPOBJECTSTRUCT lpObj, int TargetLevel);
extern void gObjCheckSelfDefense(LPOBJECTSTRUCT lpObj, int aTargetIndex);
extern void gObjMonsterExpDivision(LPOBJECTSTRUCT lpMonObj, LPOBJECTSTRUCT lpObj, int AttackDamage, int MSBFlag);
extern int gObjMonsterExpSingle(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int dmg, int tot_dmg);
extern void gObjExpParty(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int AttackDamage, int MSBFlag);
extern int gObjInventoryRollback(int aIndex);


#endif
