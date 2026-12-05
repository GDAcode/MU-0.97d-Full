#ifndef __PROTOCOL_H__
#define __PROTOCOL_H__



#include "..\\Include\\GMProtocol.h"

#define PMHC_MAPJOIN				0xF3	// 사용자가 맵에 접속할때 게임의 시작 정보를 보낸다.
#define PMHC_VIEWPORTCREATE			0x12	// 뷰포트 안에 들어왔다
#define PMHC_VIEWPORTMONSTERCREATE	0x13	// 뷰포트 안에 몬스터가 들어왔다.
#define PMHC_VIEWPORTDESTROY		0x14	// 뷰포트에서 사라졌다.

typedef struct
{
	PBMSG_HEAD	h;	
} PMSG_DEFAULT, * LPPMSG_DEFAULT;

typedef struct
{
	PBMSG_HEAD	h;	
	BYTE		subcode;
} PMSG_DEFAULT2, * LPPMSG_DEFAULT2;

typedef struct
{
	PBMSG_HEAD	h;	
	BYTE		subcode;
	BYTE		result;
} PMSG_RESULT, * LPPMSG_RESULT;

typedef struct
{
	PBMSG_HEAD	h;	
	BYTE		result;
} PMSG_DEFRESULT, * LPPMSG_DEFRESULT;


typedef struct
{
	PWMSG_HEAD	h;
	char		testbuf[1996];
	int			count;
} PMSG_TEST, * LPPMSG_TEST;

//----------------------------------------------------------------------------
// [0x03] EXE 파일 체크를 위해 암호화 하는데.. 1차로 키를 넘겨준다
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	WORD		m_wKey;	// 0 - 1023 까지의 값을 암호화한것
} PMSG_CHECK_MAINEXE;


//----------------------------------------------------------------------------
// 1차로 보낸 Key와 함께 클라이언트 EXE 파일 체크섬을 보내온다
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	DWORD		m_dwKey;	// 0 - 1023 까지의 값을 암호화한것
} PMSG_CHECK_MAINEXE_RESULT, *LPPMSG_CHECK_MAINEXE_RESULT;


//----------------------------------------------------------------------------
// 접속 서버에 보내는 게임 서버 정보
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;

	// 0.96.40 (GameServerInfoSend 0x0048E840): 0x10 bytes; ServerCode becomes short and three fields are added.
	short	ServerCode;		// +0x04
	BYTE	Percent;		// +0x06
	short	UserCount;		// +0x08
	short	AccountCount;	// +0x0A
	short	PCbangCount;	// +0x0C
	short	MaxUserCount;	// +0x0E
} PMSG_SERVERINFO, *LPPMSG_SERVERINFO;


//----------------------------------------------------------------------------
// [0x0C] 서버로 부터 받는 메시지 번호
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		MsgNumber;
} PMSG_SERVERMSG, *LPPMSG_SERVERMSG;

//----------------------------------------------------------------------------
// [0x0D] 공지사항 
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		type;
	char		Notice[256];
} PMSG_NOTICE, *LPPMSG_NOTICE;


//----------------------------------------------------------------------------
// [0x0E] 사용자 접속 체크 알림
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	DWORD	    Time;
	WORD		AttackSpeed;	// 0.96.40 (0x00415275): +8, no lugar do BootsLevel
	WORD		MagicSpeed;		// +10
} PMSG_CLIENTTIME, *LPPMSG_CLIENTTIME;





//----------------------------------------------------------------------------
// [0xF1][0x02] 클라이언트의 접속 종료 요청
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		SubCode;
	BYTE		Flag;
} PMSG_CLIENTCLOSE, *LPPMSG_CLIENTCLOSE;


//----------------------------------------------------------------------------
// [0xF1][0x03] 클라이언트가 서버에 해당 코드를 보낸다
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		SubCode;
	BYTE		Flag;
	BYTE		subFlag;	// 0.96.40: +5 (CGClientMsg 0x004172E0)
} PMSG_CLIENTMSG, *LPPMSG_CLIENTMSG;

/*
//----------------------------------------------------------------------------
// [0xF1][0x02] 클라이언트가 계정 생성 요청
//----------------------------------------------------------------------------
typedef struct 
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	char		Id[MAX_IDSTRING];
	char		Pass[MAX_IDSTRING];
	char		Name[MAX_IDSTRING];
	char		JoominN[MAX_JOOMINNUMBERSTR];
	char		Question[MAX_QUESTIONSTR];
	char		Answer[MAX_ANSWERSTR];
	char		PhoneN[MAX_PHONENUMBERSTR];
	char		Email[MAX_EMAILSTR];
} PMSG_ACCOUNTREQUEST, *LPPMSG_ACCOUNTREQUEST;
*/

//----------------------------------------------------------------------------
// [0xF1][0x03] 비번 질문 요청
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	char		Id[MAX_IDSTRING];
} PMSG_PASSQUESTION_QUERY, *LPPMSG_PASSQUESTION_QUERY;

//----------------------------------------------------------------------------
// [0xF1][0x03] 비번 질문 답변
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	BYTE		Result;
	char		Question[MAX_QUESTIONSTR];
} PMSG_PASSQUESTION_QUERY_RESULT, *LPPMSG_PASSQUESTION_QUERY_RESULT;

//----------------------------------------------------------------------------
// [0xF1][0x04] 비밀번호 문의 요청에 대한 답을 클라이언트가 서버로 보낸다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	char		Id[MAX_IDSTRING];
	char		JoominN[MAX_JOOMINNUMBERSTR];
	char		Answer[MAX_ANSWERSTR];
} PMSG_PASSQUERY, *LPPMSG_PASSQUERY;



//----------------------------------------------------------------------------
// [0xF1][0x04] 비밀번호 문의 요청에 대한 결과.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	BYTE		Result;
	char		Pass[MAX_IDSTRING];
} PMSG_PASSQUERY_RESULT, *LPPMSG_PASSQUERY_RESULT;


//----------------------------------------------------------------------------
// [0xF1][0x05] 비밀번호 변경 신청이 왔다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	char		Id[MAX_IDSTRING];
	char		PassOld[MAX_IDSTRING];
	char		PassNew[MAX_IDSTRING];
	char		JoominN[MAX_JOOMINNUMBERSTR];
} PMSG_PASSCHANGE, *LPPMSG_PASSCHANGE;


//----------------------------------------------------------------------------
// [0xF1][0x05] 비밀번호 변경 신청이 왔다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	BYTE		Result;
} PMSG_PASSCHANGE_RESULT, *LPPMSG_PASSCHANGE_RESULT;

//----------------------------------------------------------------------------
// [0xF3][0x00] 캐릭터 리스트 카운트
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE subcode;
	BYTE Count;
} PMSG_CHARLISTCOUNT, *LPPMSG_CHARLISTCOUNT;

//----------------------------------------------------------------------------
// [0xF3][0x00] 캐릭터 정보(위 프로토콜 카운터 만큼 반복됨)
//----------------------------------------------------------------------------
typedef struct
{
	BYTE Index;
	char Name[MAX_IDSTRING];
	WORD Level;
	//BYTE Class;
	//BYTE Inventory[24];
	BYTE CtlCode;			
	BYTE CharSet[MAX_PREVIEWCHARSET+2];	// 0.96.40: 11 bytes, registro de 0x1A (JGPGetCharList 0x0040F6C0)
} PMSG_CHARLIST, * LPPMSG_CHARLIST;

//----------------------------------------------------------------------------
// [0xF3][0x01] 클라이언트가 캐릭터 만들기 요청
//----------------------------------------------------------------------------
typedef struct 
{
	PBMSG_HEAD h;
	BYTE	subcode;
	char    Name[MAX_IDSTRING];	
	BYTE    ClassSkin;			// 종족/스킨모양	
} PMSG_CHARCREATE, *LPPMSG_CHARCREATE;

//----------------------------------------------------------------------------
// [0xF3][0x01] 캐릭터 만들기 결과 
//----------------------------------------------------------------------------
typedef struct 
{
	PBMSG_HEAD h;
	BYTE	subcode;
	BYTE    Result;
	BYTE	Name[MAX_IDSTRING];
	BYTE	pos;
	BYTE    Equipment[24];	// 캐릭터가 입고있는 것들
} PMSG_CHARCREATERESULT, *LPPMSG_CHARCREATERESULT;

//----------------------------------------------------------------------------
// [0xF3][0x02] 캐릭터 삭제 요청
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	char		Name[MAX_IDSTRING];
	char		LastJoominNumber[10];
	//char		LastJoominNumber[8];
} PMSG_CHARDELETE, *LPPMSG_CHARDELETE;

//----------------------------------------------------------------------------
// [0xF3][0x03] 선택한 캐릭터로 맵 진입 요청
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	char		Name[MAX_IDSTRING];
} PMSG_CHARMAPJOIN, *LPPMSG_CHARMAPJOIN;

//----------------------------------------------------------------------------
// [0xF3][0x03] 선택한 캐릭터로 맵 진입 요청 결과
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD  h;	
	BYTE		subcode;

	BYTE		MapX;
	BYTE		MapY;
	BYTE		MapNumber;
	
	BYTE		Dir;
	int			Exp;
	int			NextExp;
	WORD		LevelUpPoint;
	WORD		Str;
	WORD		Dex;
	WORD		Vit;
	WORD		Energy;
	WORD		Life;
	WORD		MaxLife;
	WORD		Mana;
	WORD		MaxMana;
	WORD		BP;				// 0.96.40: +0x22, pacote de 0x34 (JGGetCharacterInfo 0x00410BA0)
	WORD		MaxBP;
	int			Money;
	BYTE		PkLevel;
	BYTE		CtlCode;
	short		AddPoint;		// 0.96.40: fruit points used and the maximum
	short		MaxAddPoint;
	// FIX HP 32 bits (2026-12-03): HP above 65535 (high Vitality) overflowed the WORDs above; the client
	// reads these two fields (+0x34 / +0x38) as the real value.
	int			Life32;
	int			MaxLife32;
	int			Mana32;			// FIX MP 32 bits (2026-12-03): +0x3C / +0x40, real Mana / MaxMana
	int			MaxMana32;
} PMSG_CHARMAPJOINRESULT, *LPPMSG_CHARMAPJOINRESULT;

//----------------------------------------------------------------------------
// [0xF3][0x04] 죽었다가 다시 리젠될때 메시지
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD  h;	
	BYTE		subcode;

	BYTE		MapX;
	BYTE		MapY;
	BYTE		MapNumber;
	
	BYTE		Dir;
	WORD		Life;
	WORD		Mana;
	WORD		BP;			// 0.96.40 (0x00473248): the packet is 0x18 bytes
	int			Exp;
	int			Money;
	int			Life32;		// FIX HP 32 bits (2026-12-03): +0x18, real Life
	int			Mana32;		// FIX MP 32 bits (2026-12-03): +0x1C, real Mana
} PMSG_CHARREGEN, *LPPMSG_CHARREGEN;


//----------------------------------------------------------------------------
// [0xF3][0x05] 유저가 레벨업을 했다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE subcode;

	WORD		Level;
	WORD        LevelUpPoint;
	WORD		MaxLife;
	WORD		MaxMana;
	WORD		MaxBP;			// 0.96.40 (0x00417AB0): 18 bytes, with AG and fruit points
	short		AddPoint;
	short		MaxAddPoint;
	WORD		Pad12;
	int			MaxLife32;		// FIX HP 32 bits (2026-12-03): +0x14, real MaxLife
	int			MaxMana32;		// FIX MP 32 bits (2026-12-03): +0x18, real MaxMana
} PMSG_LEVELUP, *LPPMSG_LEVELUP;
static_assert(sizeof(PMSG_LEVELUP) == 0x1C, "PMSG_LEVELUP");


//----------------------------------------------------------------------------
// [0xF3][0x06] 유저가 레벨업 포인트를 하나 증가시켰다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE subcode;

	BYTE		Type;	// 0 : 힘 1:민첩성 2:체력 3:에너지
} PMSG_LVPOINTADD, *LPPMSG_LVPOINTADD;

//----------------------------------------------------------------------------
// [0xF3][0x06] 유저가 레벨업 포인트를 하나 증가 한다고 알리면 결과를 알린다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE subcode;

	BYTE	ResultType;	// 4Bit:Result,  4Bit:Type
	WORD		MaxLifeAndMana;	// type에 체력이나 에너지가 증가되었다면 변동 값을 알려준다.
	WORD		MaxBP;			// 0.96.40 (CGLevelUpPointAdd): 10 bytes, with max AG
	WORD		Pad0A;
	int			MaxLifeAndMana32;	// FIX HP 32 bits (2026-12-03): +0x0C, real value
} PMSG_LVPOINTADDRESULT, *LPPMSG_LVPOINTADDRESULT;
static_assert(sizeof(PMSG_LVPOINTADDRESULT) == 0x10, "PMSG_LVPOINTADDRESULT");

//----------------------------------------------------------------------------
// [0xF3][0x07] Damage 감소 
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE subcode;
	BYTE DamageH;
	BYTE DamageL;
} PMSG_DAMAGE, *LPPMSG_DAMAGE;

//----------------------------------------------------------------------------
// [0xF3][0x08] PKLevel 전송
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE subcode;
	BYTE NumberH;
	BYTE NumberL;
	BYTE PkLevel;
} PMSG_PKLEVEL, *LPPMSG_PKLEVEL;


//----------------------------------------------------------------------------
// [0xF3][0x10] 캐릭터의 인벤토리에 저장되어있는 아이템들..
//----------------------------------------------------------------------------
typedef struct
{
	PWMSG_HEAD	h;
	BYTE subcode;
	BYTE Count;
} PMSG_INVENTORYLISTCOUNT, *LPPMSG_INVENTORYLISTCOUNT;

typedef struct
{
	BYTE Pos;
	BYTE ItemInfo[4];
} PMSG_INVENTORYLIST, *LPPMSG_INVENTORYLIST;


//----------------------------------------------------------------------------
// [0xF3][0x11] 마법 리스트
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	BYTE		Count;
} PMSG_MAGICLISTCOUNT, *LPPMSG_MAGICLISTCOUNT;

typedef struct
{
	char		Pos;
	BYTE		MagicInfo[2];
} PMSG_MAGICLIST, *LPPMSG_MAGICLIST;

//----------------------------------------------------------------------------
// [0xF3][0x13] 캐릭터 장비 리스트
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	BYTE		NumberH;
	BYTE		NumberL;
	BYTE		Equipment[10];	// 0.96.40 (GCEquipmentSend 0x00418200): 10 bytes do CharSet
} PMSG_EQUIPMENTLIST, *LPPMSG_EQUIPMENTLIST;
static_assert(sizeof(PMSG_EQUIPMENTLIST) == 0x10, "PMSG_EQUIPMENTLIST");

// [0xF3][0x14] 인벤토리 아이템 정보의 수정된 정보를 보낸다.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	BYTE		Pos;
	BYTE		ItemInfo[4];
} PMSG_INVENTORYITEMMODIFY, *LPPMSG_INVENTORYITEMMODIFY;

// [0xF3][0x20] 소환한 몬스터의 체력을 보낸다.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	BYTE		Life;
} PMSG_RECALLMONLIFE, *LPPMSG_RECALLMONLIFE;


// [0xF3][0x22] 시간을 표시한다. (전투 축구)
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	WORD		Second;
} PMSG_TIMEVIEW, *LPPMSG_TIMEVIEW;


// [0xF3][0x23] 골을 알린다. (전투 축구)
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;

	char		RedTeamName[MAX_GUILDNAMESTRING];
	BYTE		RedTeamScore;

	char		BlueTeamName[MAX_GUILDNAMESTRING];
	BYTE		BlueTeamScore;

} PMSG_GOALSEND, *LPPMSG_GOALSEND;

//----------------------------------------------------------------------------
// 이벤트 상태 알림
// 0x0B
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		State;
	BYTE		Event;
} PMSG_EVENT, *LPPMSG_EVENT;



//----------------------------------------------------------------------------

// 날씨 조절 프로토콜
// 0x0F
typedef struct
{
	PBMSG_HEAD	h;

	BYTE		Weather;
} PMSG_WEATHER, *LPPMSG_WEATHER;

//----------------------------------------------------------------------------
// CG [0x10] : 클라이언트가 자신의 움직을 패스를 보낸다.
//----------------------------------------------------------------------------
typedef struct
{	
	PBMSG_HEAD	h;
	
	BYTE	X;
	BYTE	Y;
	BYTE	Path[MAX_PATHDIR];
} PMSG_MOVE, * LPPMSG_MOVE;

//----------------------------------------------------------------------------
// GC [0x10] : 다른클라이언트의 움직인 정보
//----------------------------------------------------------------------------
typedef struct
{	
	PBMSG_HEAD	h;
	
	BYTE	NumberH;
	BYTE	NumberL;
	BYTE	X;
	BYTE	Y;	
	BYTE	Path;//MAX_PATHDIR];
} PMSG_RECVMOVE, * LPPMSG_RECVMOVE;

//----------------------------------------------------------------------------
// CG [0x11] : 좌표 지정용
//----------------------------------------------------------------------------
typedef struct
{	
	PBMSG_HEAD	h;
	BYTE	X;
	BYTE	Y;
} PMSG_POSISTION_SET, * LPPMSG_POSISTION_SET;

//----------------------------------------------------------------------------
// GC [0x11] : 다른사람의 좌표
//----------------------------------------------------------------------------
typedef struct
{	
	PBMSG_HEAD	h;
	
	BYTE	NumberH;
	BYTE	NumberL;
	BYTE	X;
	BYTE	Y;	
} PMSG_RECV_POSISTION_SET, * LPPMSG_RECV_POSISTION_SET;

//----------------------------------------------------------------------------
// 사용자가 게임을 시작할 때 캐릭터 생성 정보를 보낸다.
// 0x11
//----------------------------------------------------------------------------
typedef struct 
{
	PBMSG_HEAD	h;	
	BYTE		subcode;

	BYTE		NumberH;
	BYTE		NumberL;	
	BYTE		X;
	BYTE		Y;
	BYTE		MapNumber;
	BYTE		Dir;
} PMSG_USERMAPJOIN, *LPPMSG_USERMAPJOIN;

//----------------------------------------------------------------------------
// 다른 캐릭터가 뷰포트 안에 들어왔다고 알린다.
// 0x12
//----------------------------------------------------------------------------
typedef struct 
{
	BYTE	NumberH;
	BYTE	NumberL;
	BYTE	X;
	BYTE	Y;
	BYTE	CharSet[MAX_PREVIEWCHARSET+2];	// +0x04 0.96.40: 11 bytes
	WORD	ViewSkillState;					// +0x10 0.96.40: WORD
	char	Id[MAX_IDSTRING];				// +0x12
	BYTE	TX;								// +0x1C
	BYTE	TY;
	BYTE	DirAndPkLevel;					// +0x1E
} PMSG_VIEWPORTCREATE, * LPPMSG_VIEWPORTCREATE;

// 0.96.40: layouts do gObjViewportListProtocol (0x004758B0)
static_assert(sizeof(PMSG_VIEWPORTCREATE) == 0x20, "PMSG_VIEWPORTCREATE");
static_assert(offsetof(PMSG_VIEWPORTCREATE, ViewSkillState) == 0x10, "PMSG_VIEWPORTCREATE::ViewSkillState");
static_assert(offsetof(PMSG_VIEWPORTCREATE, DirAndPkLevel) == 0x1E, "PMSG_VIEWPORTCREATE::DirAndPkLevel");


//----------------------------------------------------------------------------
// 몬스터가 뷰포트 안에 들어왔다고 알린다.
// 0x13
//----------------------------------------------------------------------------
typedef struct 
{
	BYTE	NumberH;
	BYTE	NumberL;
	BYTE	Type;
	WORD	ViewState;						// +0x04 0.96.40: WORD
	BYTE	X;								// +0x06
	BYTE	Y;
	BYTE	TX;
	BYTE	TY;
	BYTE	Path;							// +0x0A
	//BYTE	Path[MAX_PATHDIR];
} PMSG_MONSTER_VIEWPORTCREATE, * LPPMSG_MONSTER_VIEWPORTCREATE;

static_assert(sizeof(PMSG_MONSTER_VIEWPORTCREATE) == 0x0C, "PMSG_MONSTER_VIEWPORTCREATE");
static_assert(offsetof(PMSG_MONSTER_VIEWPORTCREATE, Path) == 0x0A, "PMSG_MONSTER_VIEWPORTCREATE::Path");

//----------------------------------------------------------------------------
// 몬스터가 뷰포트 안에 들어왔다고 알린다.
// 0x1F
//----------------------------------------------------------------------------
typedef struct 
{
	BYTE	NumberH;
	BYTE	NumberL;
	BYTE	Type;
	WORD	ViewState;						// +0x04 0.96.40: WORD
	BYTE	X;
	BYTE	Y;
	BYTE	TX;
	BYTE	TY;
	BYTE	Path;							// +0x0A
	BYTE	Id[MAX_IDSTRING];				// +0x0B
} PMSG_CALLMONSTER_VIEWPORTCREATE, * LPPMSG_CALLMONSTER_VIEWPORTCREATE;

static_assert(sizeof(PMSG_CALLMONSTER_VIEWPORTCREATE) == 0x16, "PMSG_CALLMONSTER_VIEWPORTCREATE");
static_assert(offsetof(PMSG_CALLMONSTER_VIEWPORTCREATE, Id) == 0x0B, "PMSG_CALLMONSTER_VIEWPORTCREATE::Id");


//----------------------------------------------------------------------------
// 0x14
// 다른 유저가 뷰포트에서 사라졌다.
// PBMSG_COUNT 뒤에 따라 붙는다
//----------------------------------------------------------------------------
typedef struct 
{
	BYTE	NumberH;	// 캐릭터 번호를 둘로 나눈다.
	BYTE	NumberL;	
} PMSG_VIEWPORTDESTROY, *LPPMSG_VIEWPORTDESTROY;

//----------------------------------------------------------------------------
// CG [0x15] 캐릭터가 공격을 가 했다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;

	BYTE	NumberH;
	BYTE	NumberL;
	BYTE	AttackAction;
	BYTE	DirDis;
} PMSG_ATTACK, *LPPMSG_ATTACK;

//----------------------------------------------------------------------------
// GC [0x15] 캐릭터 공격에 대한 결과를 알려준다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;

	BYTE	NumberH;
	BYTE	NumberL;
	BYTE	DamageH;
	BYTE	DamageL;
} PMSG_ATTACKRESULT, *LPPMSG_ATTACKRESULT;

//----------------------------------------------------------------------------
// GC [0x16] 누군가를 죽였다면(공격을 가한 유저한테)
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;

	BYTE	NumberH;
	BYTE	NumberL;
	BYTE	ExpH;
	BYTE	ExpL;
	BYTE	DamageH;
	BYTE	DamageL;
} PMSG_KILLPLAYER, *LPPMSG_KILLPLAYER;

//----------------------------------------------------------------------------
// GC [0x17] 누군가가 죽었다면(뷰포트의 다른 유저들에게)
// 번호가 자신이라면 자신이 죽은것임
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;

	BYTE	NumberH;
	BYTE	NumberL;
} PMSG_DIEPLAYER, *LPPMSG_DIEPLAYER;


//----------------------------------------------------------------------------
// CG [0x18] 캐릭터가 특별한 동작을 취했다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;

	BYTE	Dir;
	BYTE	ActionNumber;
} PMSG_ACTION, *LPPMSG_ACTION;

//----------------------------------------------------------------------------
// GC [0x18] 다른 캐릭터가 특별한 동작을 취했다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;

	BYTE	NumberH;
	BYTE	NumberL;
	BYTE	Dir;
	BYTE	ActionNumber;
} PMSG_ACTIONRESULT, *LPPMSG_ACTIONRESULT;

//----------------------------------------------------------------------------
// CG [0x19] 마법공격
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		MagicNumber;
	BYTE		NumberH;
	BYTE		NumberL;
	BYTE		Dis;
} PMSG_MAGICATTACK, *LPPMSG_MAGICATTACK;

//----------------------------------------------------------------------------
// GC [0x19] 마법공격 결과 
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		MagicNumber;
	BYTE		SourceNumberH;
	BYTE		SourceNumberL;
	BYTE		TargetNumberH;
	BYTE		TargetNumberL;
} PMSG_MAGICATTACK_RESULT, *LPPMSG_MAGICATTACK_RESULT;

//----------------------------------------------------------------------------
// CG [0x1A] 특정 위치에 마법 공격
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		MagicNumber;
	BYTE		MapX;
	BYTE		MapY;
} PMSG_POSMAGIC, *LPPMSG_POSMAGIC;

//----------------------------------------------------------------------------
// CG [0x1A] 특정 위치에 마법 공격 결과
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		NumberH;
	BYTE		NumberL;
	BYTE		MagicNumber;
	BYTE		MapX;
	BYTE		MapY;
	BYTE		Count;
} PMSG_POSMAGIC_COUNT, *LPPMSG_POSMAGIC_COUNT;

//----------------------------------------------------------------------------
// CG [0x1A] 특정 위치에 마법 공격 결과
//----------------------------------------------------------------------------
typedef struct
{
	BYTE	NumberH;
	BYTE	NumberL;
} PMSG_POSMAGIC_RESULT, *LPPMSG_POSMAGIC_RESULT;

//----------------------------------------------------------------------------
// GC [0x1B] 지속 마법 해제
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		MagicNumber;
	BYTE		NumberH;
	BYTE		NumberL;
} PMSG_MAGICCANCEL, *LPPMSG_MAGICCANCEL;

//----------------------------------------------------------------------------
// CG [0x1C] 공간이동 사용 
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		MoveNumber;
	BYTE		MapX;
	BYTE		MapY;
} PMSG_TELEPORT, *LPPMSG_TELEPORT;

//----------------------------------------------------------------------------
// CG [0x1C] 공간이동 결과 
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		MoveNumber;
	BYTE		MapNumber;
	BYTE		MapX;
	BYTE		MapY;
	BYTE		Dir;
} PMSG_TELEPORT_RESULT, *LPPMSG_TELEPORT_RESULT;

//----------------------------------------------------------------------------
// CG [0x1D] 나의 공격에 다른 캐릭터가 당했을때 카운터
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		MagicNumber;
	BYTE		X;
	BYTE		Y;
	BYTE		Serial;		// 0.96.40 (0x00426DB0): +6, sequence number of the shot (skill 24)
	BYTE		Count;
} PMSG_BEATTACK_COUNT, *LPPMSG_BEATTACK_COUNT;

//----------------------------------------------------------------------------
// CG [0x1D] 나의 공격에 다른 캐릭터가 당했을때 당한 캐릭터들..
//----------------------------------------------------------------------------
typedef struct
{
	BYTE	NumberH;
	BYTE	NumberL;	
} PMSG_BEATTACK, *LPPMSG_BEATTACK;

//----------------------------------------------------------------------------
// CG [0x1E] 지속적인 마법 발사
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		MagicNumber;
	BYTE		X;
	BYTE		Y;
	BYTE		Dir;
} PMSG_DURATION_MAGIC_RECV, *LPPMSG_DURATION_MAGIC_RECV;

//----------------------------------------------------------------------------
// GC [0x1E] 지속적인 마법 발사
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		MagicNumber;
	BYTE		NumberH;
	BYTE		NumberL;
	BYTE		X;
	BYTE		Y;
	BYTE		Dir;
} PMSG_DURATION_MAGIC_SEND, *LPPMSG_DURATION_MAGIC_SEND;


//----------------------------------------------------------------------------
// 0x20
// 뷰포트에 아이템 생성
//----------------------------------------------------------------------------
typedef struct 
{
	BYTE	NumberH;
	BYTE	NumberL;

	BYTE	px;
	BYTE	py;
	BYTE	ItemInfo[5];					// 0.96.40: 4 for the item; only zen uses the 5th
} PMSG_ITEMVIEWPORTCREATE;

static_assert(sizeof(PMSG_ITEMVIEWPORTCREATE) == 9, "PMSG_ITEMVIEWPORTCREATE");

//----------------------------------------------------------------------------
// 사용자가 아이템 줍겠다고 요청
// 0x22
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;

	BYTE	NumberH;
	BYTE	NumberL;
} PMSG_ITEMGETREQUEST, *LPPMSG_ITEMGETREQUEST;

//----------------------------------------------------------------------------
// 아이템을 줍겠다고 요청한 유저에게 결과를 알린다.
// 0x22
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE	result;
	BYTE	Data[4];	// 돈은 4바이트. 아이템은 3바이트 보냄
} PMSG_ITEMGETRESULT, *LPPMSG_ITEMGETRESULT;

//----------------------------------------------------------------------------
// 유저가 아이템을 버리기 요청
// 0x23 
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		px;
	BYTE		py;
	BYTE		Ipos;	// 인벤토리에서의 위치 
} PMSG_ITEMTHROW, *LPPMSG_ITEMTHROW;

//----------------------------------------------------------------------------
// 유저가 아이템을 버리기 결과
// 0x23 
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Result;
	BYTE		Ipos;	// 인벤토리에서의 위치 
} PMSG_ITEMTHROW_RESULT, *LPPMSG_ITEMTHROW_RESULT;


//----------------------------------------------------------------------------
// 인벤토리에서 아이템을 이동하다
// 0x24
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE	sFlag;
	BYTE	source_item_num;
	BYTE	sItemInfo[4];
	BYTE	tFlag;
	BYTE	target_item_num;
} PMSG_INVENTORYITEMMOVE, *LPPMSG_INVENTORYITEMMOVE;
// 0x24
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		result;
	BYTE		Pos;
	BYTE		ItemInfo[4];
} PMSG_INVENTORYITEMMOVE_RESULT, *LPPMSG_INVENTORYITEMMOVE_RESULT;

//----------------------------------------------------------------------------
// 0x2C: stat fruit result (0.96.40, gObjUsePlusStatFruit 0x0047D810). In 0.96.40 the
// result, the attribute and the points go in a single byte.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE	result;
} PMSG_USE_STAT_FRUIT, *LPPMSG_USE_STAT_FRUIT;

//----------------------------------------------------------------------------
// 다른 장비를 바꿨다.
// 0x25
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;

	BYTE	NumberH;
	BYTE	NumberL;
	BYTE	ItemInfo[4];	// 0.96.40: o item inteiro (0x0041A151 e 0x0041B3FA); o 0.78 mandava 2 bytes
} PMSG_USEREQUIPMENTCHANGED, *LPPMSG_USEREQUIPMENTCHANGED;


//----------------------------------------------------------------------------
// 캐릭터 생명력을 다시 채워주는 용도로 사용된다.
// CS : [0x26]
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		inventoryPos;	// 인벤토리에서 위치 번호
	BYTE		invenrotyTarget;	// 사용하는 대상 아이템	
} PMSG_USEITEM, *LPPMSG_USEITEM;

//----------------------------------------------------------------------------
// 캐릭터 생명력을 다시 채워주는 용도로 사용된다.
// SC : [0x26]
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		IPos;
	BYTE		LifeH;
	BYTE		LifeL;
	BYTE		Flag;
	int			Life32;		// FIX HP 32 bits (2026-12-03): +0x08, real value (the WORD above wrapped above 65535)
} PMSG_REFILL, *LPPMSG_REFILL;

//----------------------------------------------------------------------------
// 캐릭터 마나양을 보낸다.
// SC : [0x27]
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		IPos;
	BYTE		ManaH;
	BYTE		ManaL;
	BYTE		Flag;
} PMSG_MANASEND, *LPPMSG_MANASEND;

//----------------------------------------------------------------------------
// 인벤토리에서 삭제한다.
// SC : [0x28]
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		IPos;
	BYTE		Flag;		// 0 이면 
} PMSG_INVENTORYDELETE, *LPPMSG_INVENTORYDELETE;

//----------------------------------------------------------------------------
// 아이템 사용으로 인해 특수 능력 사용을 알림
// SC : [0x29]
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Number;
	WORD		Time;
} PMSG_ITEMUSESPECIALTIME, *LPPMSG_ITEMUSESPECIALTIME;

// 특정 아이템의 내구력을 알린다.
// SC : [0x2A]
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		IPos;
	BYTE		Dur;
	BYTE		Flag;
} PMSG_ITEMDUR, *LPPMSG_ITEMDUR;

//----------------------------------------------------------------------------
// 0x2B 아이템을 인벤에 추가 
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE	Data[4];	// 아이템 4바이트 보냄
} PMSG_ITEMGIVE, *LPPMSG_ITEMGIVE;

// 어떤 캐릭터에게 말을 걸겠다고 요청한다.
// 0x30
typedef struct
{
	PBMSG_HEAD	h;

	BYTE	NumberH;
	BYTE	NumberL;
} PMSG_TALKREQUEST, *LPPMSG_TALKREQUEST;

// 어떤 캐릭터에게 말을 걸겠다고 요청하면 그에대해 답변해준다.
// 0x30
typedef struct
{
	PBMSG_HEAD	h;
	BYTE	result;
	BYTE	level1;		// 0.96.40: the packet is 8 bytes (0x0041B6A4, 0x00411B66, 0x00411DB0).
	BYTE	level2;		// S5.4 names; the use of these four is from T34.
	BYTE	level3;
	BYTE	level4;
} PMSG_TALKRESULT, *LPPMSG_TALKRESULT;

// 상점에 있는 아이템 리스트 카운트 및 헤더
// 0x31
typedef struct
{
	PWMSG_HEAD	h;
	BYTE		Type;
	BYTE		count;
} PMSG_SHOPITEMCOUNT, * LPPMSG_SHOPITEMCOUNT;


// 상점에 있는 아이템 리스트
// 0x31
typedef struct
{
	BYTE	Pos;
	BYTE	ItemInfo[4];
} PMSG_SHOPITEMLIST, *LPPMSG_SHOPITEMLIST;

// 상점에서 물건을 산다고 요청한다.
// 0x32
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Pos;
} PMSG_BUYREQUEST, *LPPMSG_BUYREQUEST;

// 상점에서 물건을 정상적으로 샀다면 결과를 알려준다.
// 0x32
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Result;
	BYTE		ItemInfo[4];
} PMSG_BUYRESULT, *LPPMSG_BUYRESULT;

// [0x33] 물건 팔기 요청
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Pos;
} PMSG_SELLREQUEST, *LPPMSG_SELLREQUEST;

// [0x33] 물건 팔기 결과 
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Result;
	DWORD		Money;
} PMSG_SELLRESULT,*LPPMSG_SELLRESULT;

// [0x34] conserto de item (0.96.40, CGModifyRequestItem 0x0041D170; nomes do S5.4)
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Position;		// 0xFF: tudo
	BYTE		Requestpos;		// 1: via inventory
} PMSG_ITEMDURREPAIR, *LPPMSG_ITEMDURREPAIR;

// [0x34] result: the money left, 0 if it did not repair (8 bytes)
typedef struct
{
	PBMSG_HEAD	h;
	int			Money;
} PMSG_ITEMDURREPAIR_RESULT, *LPPMSG_ITEMDURREPAIR_RESULT;
static_assert(sizeof(PMSG_ITEMDURREPAIR_RESULT) == 8, "PMSG_ITEMDURREPAIR_RESULT");

// CS [0x36] 물건 교환 요청한다.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		NumberH;
	BYTE		NumberL;
} PMSG_TRADE_REQUEST, *LPPMSG_TRADE_REQUEST;

// SC [0x36] 다른 사람이 물건 교환을 요청 한다.
typedef struct
{
	PBMSG_HEAD	h;
	char		szId[MAX_IDSTRING];
} PMSG_TRADE_REQUESTSEND, *LPPMSG_TRADE_REQUESTSEND;

// CS [0x37] 물건 교환에 응할 것 인지 알린다. (교환하고자 했던 유저에게)
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Response;
	BYTE		Id[MAX_IDSTRING];
	WORD		Level;			// 0.96.40 (0x0041E0D0): +0x0E
	int			GuildNumber;	// +0x10
} PMSG_TRADE_RESPONSE, *LPPMSG_TRADE_RESPONSE;

// SC [0x37] 물건 교환에 응할 것 인가? 에 대한 요청 결과
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Response;
} PMSG_TRADE_RESPONSE_RESULT, *LPPMSG_TRADE_RESPONSE_RESULT;

// SC [0x38] 상대방이 교환창에서 아이템을 제거
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		TradeItemIndex;
	//BYTE		ItemInfo[4];
} PMSG_TRADE_OTHER_DEL, *LPPMSG_TRADE_OTHER_DEL;

// SC [0x39] 상대방이 교환창에 아이템을 올려놓았다.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		TradeItemIndex;
	BYTE		ItemInfo[4];
} PMSG_TRADE_OTHER_MOVE, *LPPMSG_TRADE_OTHER_MOVE;

// CS [0x3A] 돈을 교환창에 넣는다.
typedef struct
{
	PBMSG_HEAD	h;
	DWORD		Money;
} PMSG_TRADE_GOLD, *LPPMSG_TRADE_GOLD;

// CS [0x3B] 상대가 돈을 교환창에 넣었다.
typedef struct
{
	PBMSG_HEAD	h;
	DWORD		Money;
} PMSG_TRADE_OTHER_GOLD, *LPPMSG_TRADE_OTHER_GOLD;

// CS [0x3C] 교환창 확인 버튼 
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Flag;
} PMSG_TRADE_OKBUTTON, *LPPMSG_TRADE_OKBUTTON;

// SC [0x3D] 교환 결과 
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Result;
} PMSG_TRADE_RESULT, *LPPMSG_TRADE_RESULT;

// CS [0x40] 상대에게 파티를 요청한다.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		NumberH;
	BYTE		NumberL;
} PMSG_PARTYREQUEST, *LPPMSG_PARTYREQUEST;


// SC [0x40] 상대가 파티를 요청했다.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		NumberH;
	BYTE		NumberL;
} PMSG_PARTYREQUESTSEND, *LPPMSG_PARTYREQUESTSEND;

// CS [0x41] 파티 요청에 대한 결과를 알린다. 
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Result;
	BYTE		NumberH;
	BYTE		NumberL;
} PMSG_PARTYREQUESTRESULT, *LPPMSG_PARTYREQUESTRESULT;

// CS [0x42] 파티원 리스트 카운트 
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Result;
	BYTE		Count;
} PMSG_PARTYLISTCOUNT, *LPPMSG_PARTYLISTCOUNT;

// CS [0x42] 파티원 리스트
typedef struct
{
	char		szId[MAX_IDSTRING];
	BYTE		Number;
	BYTE		MapNumber;
	BYTE		X;
	BYTE		Y;
	// 0.96.40 (CGPartyList 0x0041F870): +0x0E..+0x0F padding, zeroed by memset
	int			Life;		// +0x10
	int			MaxLife;	// +0x14
} PMSG_PARTYLIST, *LPPMSG_PARTYLIST;
static_assert(sizeof(PMSG_PARTYLIST) == 0x18, "PMSG_PARTYLIST: 0x18 bytes (0x0041F870)");
static_assert(offsetof(PMSG_PARTYLIST, Life) == 0x10, "PMSG_PARTYLIST::Life");
static_assert(offsetof(PMSG_PARTYLIST, MaxLife) == 0x14, "PMSG_PARTYLIST::MaxLife");


// CS [0x43] 파티원을 탈퇴 시킨다.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Number;
} PMSG_PARTYDELUSER, *LPPMSG_PARTYDELUSER;

// SC [0x43] 파티에서 제외
typedef struct
{
	PBMSG_HEAD	h;	
} PMSG_PARTYDELUSERSEND, *LPPMSG_PARTYDELUSERSEND;

// SC [0x44] party members' life (0.96.40, PartyClass::PartyMemberLifeSend 0x00450950;
// S5.4 names): 4-byte header and 1 byte per member
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Count;
} PMSG_DEFAULT_COUNT, *LPPMSG_DEFAULT_COUNT;
static_assert(sizeof(PMSG_DEFAULT_COUNT) == 4, "PMSG_DEFAULT_COUNT: 4 bytes (0x00450950)");

typedef struct
{
	BYTE		Number;		// high nibble: position in the party; low nibble: life in tenths
} PMSG_PARTYLIFEALL, *LPPMSG_PARTYLIFEALL;
static_assert(sizeof(PMSG_PARTYLIFEALL) == 1, "PMSG_PARTYLIFEALL: 1 byte (0x00450950)");



//----------------------------------------------------------------------------
// 변신한 다른 캐릭터가 뷰포트 안에 들어왔다고 알린다.
// 0x45
//----------------------------------------------------------------------------
typedef struct 
{
	BYTE	NumberH;
	BYTE	NumberL;
	BYTE	X;
	BYTE	Y;
	BYTE	Skin;
	WORD	ViewSkillState;					// +0x06 0.96.40: WORD
	char	Id[MAX_IDSTRING];				// +0x08
	BYTE	TX;								// +0x12
	BYTE	TY;
	BYTE	DirAndPkLevel;					// +0x14
} PMSG_VIEWPORTCREATE_CHANGE, * LPPMSG_VIEWPORTCREATE_CHANGE;

static_assert(sizeof(PMSG_VIEWPORTCREATE_CHANGE) == 0x16, "PMSG_VIEWPORTCREATE_CHANGE");
static_assert(offsetof(PMSG_VIEWPORTCREATE_CHANGE, ViewSkillState) == 0x06, "PMSG_VIEWPORTCREATE_CHANGE::ViewSkillState");


//***************************************************************************//
//***************************************************************************//

//----------------------------------------------------------------------------
// CS [0x50] 길드 마스터에게 가입을 요청한다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		NumberH;
	BYTE		NumberL;
} PMSG_GUILDJOINQ, *LPPMSG_GUILDJOINQ;

//----------------------------------------------------------------------------
// SC [0x50] 상대가 길드 가입을 요청해 왔다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		NumberH;
	BYTE		NumberL;
} PMSG_GUILDQUESTSEND, *LPPMSG_GUILDQUESTSEND;

//----------------------------------------------------------------------------
// CS [0x51] 길드 요청에 대한 결과를 알린다. 
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Result;
	BYTE		NumberH;
	BYTE		NumberL;
} PMSG_GUILDQRESULT, *LPPMSG_GUILDQRESULT;

//----------------------------------------------------------------------------
// CS [0x52] 길드원 리스트를 보내준다.
//----------------------------------------------------------------------------
typedef struct
{
	PWMSG_HEAD	h;
	BYTE		Result;
	BYTE		Count;
	int			TotalScore;
	BYTE		Score;
} PMSG_GUILDLISTCOUNT, *LPPMSG_GUILDLISTCOUNT;

//----------------------------------------------------------------------------
// CS [0x52] 길드원 리스트
//----------------------------------------------------------------------------
typedef struct
{
	char		Name[MAX_IDSTRING];
	BYTE		Number;
	BYTE		ConnectAServer;		// 접속 중인지.. 서버명은?
} PMSG_GUILDLIST, *LPPMSG_GUILDLIST;

//----------------------------------------------------------------------------
// CS [0x53] 길드에서 제외 시킨다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	char		Name[MAX_IDSTRING];
	//char		JoominNumber[7];
	char		JoominNumber[10];
} PMSG_GUILDDELUSER, *LPPMSG_GUILDDELUSER;

//----------------------------------------------------------------------------
// SC [0x53] 길드에서 제외
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;	
	BYTE		Result;
} PMSG_GUILDDELUSER_RESULT, *LPPMSG_GUILDDELUSER_RESULT;

//----------------------------------------------------------------------------
// SC [0x54] 길드 마스터가 되겠냐고 물어본다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
} PMSG_GUILDMASTERQUESTION, *LPPMSG_GUILDMASTERQUESTION;

//----------------------------------------------------------------------------
// CS [0x54] 길드 마스터가 되겠냐는 요청에 대한 대답
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Result;
} PMSG_GUILDMASTERANSWER, *LPPMSG_GUILDMASTERANSWER;

//----------------------------------------------------------------------------
// SC [0x55] 길드 마스터가 될 수 있으니 길드 메니져를 실행하라
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
} PMSG_GUILDMASTERMANAGER_RUN;

//----------------------------------------------------------------------------
// CS [0x55] 길드 메니져 완료 (저장)
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	char		GuildName[MAX_GUILDNAMESTRING];
	BYTE		Mark[32];
} PMSG_GUILDINFOSAVE, *LPPMSG_GUILDINFOSAVE;


//----------------------------------------------------------------------------
// CS [0x56] 길드 생성 요청 결과
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Result;
} PMSG_GUILDCREATED_RESULT, *LPPMSG_GUILDCREATED_RESULT;


//----------------------------------------------------------------------------
// CS [0x56] 다른 길드에 전쟁을 선포한다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	char		GuildName[MAX_GUILDNAMESTRING];
} PMSG_GUILDWAR, *LPPMSG_GUILDWAR;

//----------------------------------------------------------------------------
// SC [0x57] 다른 길드가 전쟁을 선포해 왔다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	char		GuildName[MAX_GUILDNAMESTRING];
} PMSG_GUILDWARQ, *LPPMSG_GUILDWARQ;

//----------------------------------------------------------------------------
// CS [0x57] 전쟁 선포에 대한 결과
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	char		Name[MAX_IDSTRING];
	BYTE		Result;
} PMSG_GUILDWARA, *LPPMSG_GUILDWARA;

//----------------------------------------------------------------------------
// SC [0x5A] 뷰포트내 길드 정보
//----------------------------------------------------------------------------
typedef struct
{
	PWMSG_HEAD	h;
	BYTE		Count;
} PMSG_GUILDVIEWPORT_COUNT, *LPPMSG_GUILDVIEWPORT_COUNT;

typedef struct
{
	BYTE		NumberH;
	BYTE		NumberL;
	char		GuildName[MAX_GUILDNAMESTRING];
	BYTE		Mark[32];
} PMSG_GUILDVIEWPORT, *LPPMSG_GUILDVIEWPORT;

//----------------------------------------------------------------------------
// SC [0x5B] 뷰포트내 길드에 속해있는 사람
//----------------------------------------------------------------------------
typedef struct
{
	PWMSG_HEAD	h;
	BYTE		Count;
} PMSG_GUILDVIEWPORT_USERCOUNT, *LPPMSG_GUILDVIEWPORT_USERCOUNT;

typedef struct
{
	BYTE		NumberH;
	BYTE		NumberL;
	BYTE		GNumberH;
	BYTE		GNumberL;
} PMSG_GUILDVIEWPORT_USER, *LPPMSG_GUILDVIEWPORT_USER;



//----------------------------------------------------------------------------
// SC [0x5C] 뷰포트에서 길드에 가입했다.. 즉시 반영한다. 
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	
	BYTE	NumberH;
	BYTE	NumberL;
	char	GuildName[MAX_GUILDNAMESTRING];
	BYTE	Mark[32];
} PMSG_GUILDVIEWPORT_NOW, *LPPMSG_GUILDVIEWPORT_NOW;

//----------------------------------------------------------------------------
// SC [0x5D] 뷰포트에서 길드에서 빠져나왔다.. 즉시 반영한다. 
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;

	BYTE	NumberH;
	BYTE	NumberL;
	
} PMSG_GUILDDEL_VIEWPORT_NOW, *LPPMSG_GUILDDEL_VIEWPORT_NOW;


//----------------------------------------------------------------------------
// SC [0x60] 상대 길드에 전쟁을 선포한 결과
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;

	BYTE		Result;
} PMSG_GUILDWARREQUEST_RESULT, *LPPMSG_GUILDWARREQUEST_RESULT;


//----------------------------------------------------------------------------
// SC [0x61] 다른 길드가 전쟁을 선포했다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;

	char		GuildName[MAX_GUILDNAMESTRING];
	BYTE		Type;	// 길드전 형태
} PMSG_GUILDWARSEND, *LPPMSG_GUILDWARSEND;

//----------------------------------------------------------------------------
// SC [0x61] 전쟁 선포 요청에 대한 결과 
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;

	BYTE		Result;
} PMSG_GUILDWARSEND_RESULT, *LPPMSG_GUILDWARSEND_RESULT;

//----------------------------------------------------------------------------
// SC [0x62] 양쪽에 접속해 있는 모든 길드원에게 전쟁을 알린다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	char		GuildName[MAX_GUILDNAMESTRING];
	BYTE		Type;
	BYTE		TeamCode;
} PMSG_GUILDWAR_DECLARE, *LPPMSG_GUILDWAR_DECLARE;

//----------------------------------------------------------------------------
// SC [0x63] 양쪽에 접속해 있는 모든 길드원에게 전쟁의 종료를 알린다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Result;
	char		GuildName[MAX_GUILDNAMESTRING];
} PMSG_GUILDWAR_END, *LPPMSG_GUILDWAR_END;

//----------------------------------------------------------------------------
// SC [0x64] 길드 점수를 보내준다.
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Score1;	// 우리팀 점수
	BYTE		Score2; // 상대팀 점수
	BYTE		Type;
} PMSG_GUILDSCORE, *LPPMSG_GUILDSCORE;


//***************************************************************************//
//***************************************************************************//
// [0x81] 돈을 입/출금 시킨다.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Type;
	int			Money;
} PMSG_WAREHOUSEMONEYINOUT,*LPPMSG_WAREHOUSEMONEYINOUT;

// [0x81] 돈을 업데이트 시킨다.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Result;
	int			wMoney;
	int			iMoney;
} PMSG_MONEY, *LPPMSG_MONEY;

//***************************************************************************//
//***************************************************************************//
// [0x86] 
typedef struct
{
	PBMSG_HEAD	h;

	BYTE		Result;
	BYTE		ItemInfo[4];
} PMSG_CHAOSMIXRESULT, *LPPMSG_CHAOSMIXRESULT;


//***************************************************************************//
//***************************************************************************//
//----------------------------------------------------------------------------
// [0xF1][0x01] 계정 아이디와 비번을 입력후 접속을 요청한다. 
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;	
	BYTE		subcode;
	char		Id[MAX_IDSTRING];
	char		Pass[MAX_IDSTRING];
	DWORD		TickCount;
	BYTE		CliVersion[5];	// 0.96.40: +0x1C, 5 digits (CSPJoinIdPassRequest 0x00416A40)
	BYTE		CliSerial[16];	// 0.96.40: +0x21
} PMSG_IDPASS, *LPPMSG_IDPASS;


//----------------------------------------------------------------------------
// 0.96.40: [0xF3][0x30] skill keys and game options (0x00418420 and 0x004184F0)
//----------------------------------------------------------------------------
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	BYTE		SkillKey[10];
	BYTE		GameOption;
	BYTE		QkeyDefine;
	BYTE		WkeyDefine;
	BYTE		EkeyDefine;
	BYTE		ChatWindow;
} PMSG_SKILLKEY, *LPPMSG_SKILLKEY;

extern void GCSkillKeySend(int aIndex, LPBYTE keybuffer, BYTE GO, BYTE Qk, BYTE Wk, BYTE Ek, BYTE ChatWnd);

extern void GCCloseMsgSend(int aIndex, BYTE result);

extern void vChatSend(LPOBJECTSTRUCT lpObj, char *szChat, ...);
extern void ChatSend(LPOBJECTSTRUCT lpObj, char *szChat);
extern void PMoveProc(LPPMSG_MOVE lpMove, int aIndex);
extern void GCServerMsgStringSend(char *szMsg, int aIndex, BYTE type);
extern void GCServerMsgStringSendGuild(LPGUILD_INFO lpNode, char *szMsg, BYTE type);
extern void ChatTargetSend(LPOBJECTSTRUCT lpObj, char *szChat, int senduser);

extern void GCEventStateSend(int aIndex, BYTE state, BYTE event);
extern void GCMapEventStateSend(int map, BYTE state, BYTE event);

extern void AllSendServerMsg(char *chatmsg);
extern void MsgSendV2(LPOBJECTSTRUCT lpObj, LPBYTE Msg, int size);
extern void GCCheckMainExeKeySend(int aIndex);

extern void GCResultSend(int aIndex, BYTE headcode, BYTE result);
extern BOOL RecvPositionSetProc(LPPMSG_POSISTION_SET lpMove, int aIndex);
// SECURITY FIX (2026-12-02): 0x10 and 0x11 from the client go through these (ProtocolMove.cpp).
extern void CGMoveRecv(LPPMSG_MOVE lpMove, int aIndex, int aLen);
extern void CGPositionSetRecv(LPPMSG_POSISTION_SET lpMove, int aIndex);
extern void CGActionRecv(LPPMSG_ACTION lpMsg, int aIndex);
extern void ProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen, int aIndex, BOOL Encrypt=0, int serial=-1);
extern void SCPJoinResultSend( int aIndex, BYTE result );
extern void GCReFillSend(int aIndex, int Life, BYTE Ipos, BYTE flag);
extern void CGWeatherSend(int aIndex, BYTE weather);
extern void CGAttack(LPPMSG_ATTACK lpMsg, int aIndex);
extern void CGMagicAttack(LPPMSG_MAGICATTACK lpMsg, int aIndex);
extern void GCLevelUpMsgSend(int aIndex, WORD Level, BYTE LevelUpPoint, int MaxLife, int MaxMana, WORD MaxBP, short AddPoint, short MaxAddPoint);
extern void GCManaSend(int aIndex, int Mana, BYTE Ipos, BYTE flag);
extern void GCManaSend(int aIndex, int Mana, BYTE Ipos, BYTE flag, WORD BP);	// FIX MP 32 bits (2026-12-03): 12 bytes, Mana32 at +8	// 0.96.40 (0x00429050): 8 bytes, with BP
extern void GCDiePlayerSend(LPOBJECTSTRUCT lpObj, int TargetIndex);
extern void GCDamageSend(int aIndex, int TargetIndex, int AttackDamage, int MSBFlag);
extern void GCDamageSend(int aIndex, int TargetIndex, int AttackDamage, int MSBFlag, int MSBDamage);	// 0.96.40 (0x00425880)
extern void GCDamageSend(int aIndex, int damage);
extern void GCMagicCancelSend(LPOBJECTSTRUCT lpObj, BYTE MagicNumber);
extern void GCTeleportSend(LPOBJECTSTRUCT lpObj, BYTE MoveNumber, BYTE MapNumber,BYTE MapX, BYTE MapY, BYTE Dir);
extern void GCMagicListOneSend(int aIndex, char Pos, BYTE type, BYTE level, BYTE skill );
extern void GCMagicListOneDelSend(int aIndex, char Pos, BYTE type, BYTE level, BYTE skill );
extern void CGBeattackRecv(LPBYTE lpRecv, int aIndex, int magic_send=0);
extern void CGDurationMagicRecv(LPPMSG_DURATION_MAGIC_RECV lpMsg, int aIndex);

extern void GCKillPlayerExpSend(int aindex, int TargetIndex, int exp, int AttackDamage, int MSBFlag);
extern void GCActionSend(LPOBJECTSTRUCT lpObj, BYTE ActionNumber, int aIndex);
extern void GCMagicAttackNumberSend(LPOBJECTSTRUCT lpObj, BYTE MagicNumber, int usernumber, BYTE skillsuccess);
extern void GCMagicListMultiSend( LPOBJECTSTRUCT lpObj );
extern void CGPartyRequestRecv(LPPMSG_PARTYREQUEST lpMsg, int aIndex);

extern void GCGuildMasterQuestionSend(int aIndex);
extern void GCGuildDelUserResult(int aIndex, BYTE Result);
extern void GCGuildViewportNowPaint(int aIndex, char *guildname, BYTE *Mark);
extern void GCGuildViewportDelNow(int aIndex);
extern void GCManagerGuildWarEnd(char *GuildName);
extern void GCManagerGuildWarSet(char *GuildName1, char *GuildName2, int type);
extern void GCGuildWarRequestSend(char *GuildName, int aIndex, int type);
extern void GCGuildWarEnd(int aIndex, BYTE result, char *_guildname);
extern void GCGuildWarRequestResult(char *GuildName, int aIndex, int type);
extern void GCGuildWarScore(int aIndex);
extern void GCGuildWarDeclare(int aIndex, char *_guildname);

extern BOOL GCTradeOtherAdd(int aIndex, BYTE tradeindex, BYTE iteminfo1, BYTE iteminfo2, BYTE iteminfo3, BYTE iteminfo4);
extern BOOL GCTradeOtherDel(int aIndex, BYTE tradeindex);
extern void CGTradeResult(int aIndex, BYTE result);
extern void CGTradeCancelButtonRecv(int aIndex);

extern void GCItemInventoryPutSend(int aIndex, BYTE result, BYTE iteminfo1, BYTE iteminfo2);
extern void GCEquipmentListSend(int aIndex);
extern BOOL CGItemDropRequest(LPPMSG_ITEMTHROW lpMsg, int aIndex, int drop_type=0);
extern void GCPkLevelSend(int aIndex, BYTE pklevel);
extern void GCMoneySend(int aIndex, DWORD money);
extern void GCEquipmentSend(int aIndex);
extern void GCEquipmentChange(int aIndex, int pos);
extern void CGPartyDelUser(LPPMSG_PARTYDELUSER lpMsg, int aIndex);
extern void GCInventoryItemOneSend(int aIndex, int pos);
extern void GCItemUseSpecialTimeSend(int aIndex, BYTE number, int time);
extern void GCItemDurSend(int aIndex, BYTE pos, BYTE dur, BYTE flag);
extern void GCItemDurSend2(int aIndex, BYTE pos, BYTE dur, BYTE flag);
extern void GCInventoryItemDeleteSend(int aInex, BYTE pos, BYTE flag);
extern void GCItemGive(int aIndex, LPBYTE data);

extern void GCJoinResult(BYTE result, int aIndex);
extern void GCJoinSocketResult(BYTE result, SOCKET Socket);

extern void GCJoinBillCheckSend(char *AccountId, int aIndex);

extern void GCUserWarehouseSend(LPOBJECTSTRUCT lpObj);
extern void GCWarehouseStateSend(int aIndex, BYTE state);
extern void CGWarehouseUseEnd(int aIndex);

extern void GCRecallMonLife(int aIndex, int maxlife, int life );
extern void GCTimeViewSend(int aIndex, int second);
extern void GCGoalSend(int aIndex, char *Name1, BYTE score1, char *Name2, BYTE score2);



// T04: protocol.cpp functions that came to be used by another file.
extern BOOL PacketCheckTime(LPOBJECTSTRUCT lpObj);

//----------------------------------------------------------------------------
// T46: Devil Square packets in 0.96.40. Names from S5.4; sizes from the binary. 0x91 and 0x92
// also serve Blood Castle (T47).
//----------------------------------------------------------------------------
// GC [0xF3][0x40] server command (0x00429320): NPC message box, among others
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		subcode;
	BYTE		CmdType;		// 0 : 폭죽
	BYTE		X;				// 0 일때 x, y 좌표,   1일때, X가 메시지 번호
	BYTE		Y;
} PMSG_SERVERCMD, *LPPMSG_SERVERCMD;

// CG [0x90] 광장으로 이동요청
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		SquareNumber;				// 광장 번호
	BYTE		InvitationItemPos;			// 초대권의 위치
} PMSG_REQ_MOVEDEVILSQUARE, *LPPMSG_REQ_MOVEDEVILSQUARE;

// GC [0x90] 광장으로 이동요청 결과
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Result;
} PMSG_RESULT_MOVEDEVILSQUARE, *LPPMSG_RESULT_MOVEDEVILSQUARE;

// CG [0x91] 광장오픈시간 요청
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		hEventType;			// 1 : 데빌스퀘어 / 2 : 블러드 캐슬
	BYTE		btItemLevel;		// 퀘스트 아이템 레벨 -> 다리번호 (블러드 캐슬만 사용)
} PMSG_REQ_DEVILSQUARE_REMAINTIME, *LPPMSG_REQ_DEVILSQUARE_REMAINTIME;

// GC [0x91] 오픈시간 요청 결과
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		hEventType;			// 1 : 데빌스퀘어 / 2 : 블러드 캐슬
	BYTE		RemainTime;			// 남은 분
} PMSG_RESULT_DEVILSQUARE_REMAINTIME, *LPPMSG_RESULT_DEVILSQUARE_REMAINTIME;

// GC [0x92] 광장 카운트 알리기
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Type;				// 0 opens in 30 s, 1 starts in 30 s, 2 ends in 30 s
} PMSG_SET_DEVILSQUARE, *LPPMSG_SET_DEVILSQUARE;

// 광장 이벤트 결과 Record
typedef struct
{
	char	Name[10];
	int		TotalScore;	// 토탈 누적점수
	int		BonusExp;	// 보상 경험치
	int		BonusZen;	// 보상 포상금
}DevilSquareScoreInfo, *LPDevilSquareScoreInfo;

#pragma pack(push,1)
// GC [0x93] 광장 이벤트가 끝난후, 결과 전송
typedef struct
{
	PBMSG_HEAD				h;
	BYTE					MyRank;
	BYTE					Count;
	DevilSquareScoreInfo	Score[11];
}PMSG_DEVILSQUARERESULT, *LPPMSG_DEVILSQUARERESULT;
#pragma pack(pop)

//----------------------------------------------------------------------------
// T47: Blood Castle packets in 0.96.40. S5.4 names; binary sizes.
//----------------------------------------------------------------------------
// GC [0x46] attribute of a map area (gate, bridge and Blood Castle entrance). The binary always sends
// 19 bytes: this 7-byte header and up to 6 (x, y) pairs.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE	btType;			// 0 : 범위를 나타냄 (좌X상Y -> 우X하Y)
	BYTE	btMapAttr;		// 맵속성 (0x01 : 안전지대, 0x04 : 백, 0x08 : 땅뚫림)
	BYTE	btMapSetType;	// 맵에 해당 속성을 추가할지 제거할지 (0추가 / 1제거)
	BYTE	btCount;
} PMSG_SETMAPATTR_COUNT, * LPPMSG_SETMAPATTR_COUNT;

typedef struct				// btType이 0이면 이런 몸통이 2개가 붙는다. (좌X상Y, 우X하Y)
{
	BYTE	btX;
	BYTE	btY;
} PMSG_SETMAPATTR, * LPPMSG_SETMAPATTR;

// CG [0x9A] 블러드 캐슬 다리로 이동을 요청한다
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		iBridgeNumber;		// 다리 번호
	BYTE		iItemPos;			// 투명망토의 위치
} PMSG_REQ_MOVEBLOODCASTLE, *LPPMSG_REQ_MOVEBLOODCASTLE;

// GC [0x9A] 블러드 캐슬 다리로 이동요청 결과
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Result;				// 0 entered; 1 wrong cloak; 2 out of time; 3 level above; 4 level below; 5 bridge full
} PMSG_RESULT_MOVEBLOODCASTLE, *LPPMSG_RESULT_MOVEBLOODCASTLE;

// GC [0x9B] 블러드 캐슬 경기진행 상태알림
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		btPlayState;		// 0 started, 1 in game, 2 finished, 4 in game (bosses)
	WORD		wRemainSec;			// 게임시작 후 종료까지 남은 초
	WORD		wMaxKillMonster;	// 잡아야 할 몬스터 할당 수
	WORD		wCurKillMonster;	// 현재까지 잡은 몬스터 수
	WORD		wUserHaveWeapon;	// 절대무기를 가지고 있는 사용자 인덱스
	BYTE		btWeaponNum;		// 절대무기의 종류 (0:무기없음 / 1:지팡이 / 2:검 / 3:석궁)
} PMSG_STATEBLOODCASTLE, *LPPMSG_STATEBLOODCASTLE;

// GC [0x9C] 0x16 with experience in 32 bits (Blood Castle reward); sent as C3
typedef struct
{
	PBMSG_HEAD	h;
	BYTE	NumberH;
	BYTE	NumberL;
	WORD	ExpH;
	WORD	ExpL;
	BYTE	DamageH;
	BYTE	DamageL;
} PMSG_KILLPLAYER_EXT, *LPPMSG_KILLPLAYER_EXT;

static_assert(sizeof(PMSG_SETMAPATTR_COUNT) == 7, "PMSG_SETMAPATTR_COUNT: 7 bytes (0x00497CB0)");
static_assert(sizeof(PMSG_STATEBLOODCASTLE) == 0x0E, "PMSG_STATEBLOODCASTLE: 0x0E bytes (0x004987C0)");
static_assert(sizeof(PMSG_KILLPLAYER_EXT) == 0x0C, "PMSG_KILLPLAYER_EXT: 0x0C bytes (0x0049AF90)");

static_assert(sizeof(PMSG_SERVERCMD) == 7, "PMSG_SERVERCMD: 7 bytes (0x00429320)");
static_assert(sizeof(PMSG_RESULT_DEVILSQUARE_REMAINTIME) == 5, "0x91: 5 bytes (0x00429C10)");
static_assert(sizeof(DevilSquareScoreInfo) == 0x18, "DevilSquareScoreInfo: passo 0x18 no SendScore (0x00432170)");
static_assert(sizeof(PMSG_DEVILSQUARERESULT) == 0x10D, "PMSG_DEVILSQUARERESULT: registros a partir de +5");

// 0x00429320
extern void GCServerCmd(int aIndex, BYTE type, BYTE Cmd1, BYTE Cmd2);
// 0x00429E30: 같은 맵에 잇는 사용자에게 메시지를 보낸다
extern void AllSendSameMapMsg(LPBYTE Msg, int size, BYTE mapnumber);
// 0x0047C940
extern BOOL gUserFindDevilSquareInvitation(int aIndex);

// T19: 0.96.40 dispatch scaffolding. Each function below is a stub in the indicated area; the owning
// task fills in the body (the packet arrives as LPBYTE and the struct is defined by whoever implements it).
// The cases of ProtocolCore, DataServerProtocolCore and SProtocolCore no longer change.
extern void GCSkillKeyRecv(LPBYTE aRecv, int aIndex);					// F3 30  0x00418420  T27  ProtocolAccount.cpp
extern void CGCloseWindow(int aIndex);									// 31     0x0042AB20  T34  ProtocolNpc.cpp
extern void CGModifyRequestItem(LPBYTE aRecv, int aIndex);				// 34     0x0041D170  T34  ProtocolNpc.cpp
extern void GCPingSendRecv(LPBYTE aRecv, int aIndex);					// 71     0x00429F50  T53  ProtocolEtc.cpp
extern void GCPacketCheckSumRecv(LPBYTE aRecv, int aIndex);				// 72     0x0042B310  T24  protocol.cpp
extern void GCWarehouseRecivePassword(int aIndex, LPBYTE aRecv);		// 83     0x00423400  T36  ProtocolWarehouse.cpp
extern void GCReqmoveDevilSquare(LPBYTE aRecv, int aIndex);				// 90     0x00429390  T46  ProtocolDevilSquare.cpp
extern void GCReqDevilSquareRemainTime(LPBYTE aRecv, int aIndex);		// 91     0x00429C10  T46  ProtocolDevilSquare.cpp
extern void GCRegEventChipRecv(LPBYTE aRecv, int aIndex);				// 95     0x00429FC0  T51  ProtocolEventChip.cpp
extern void GCGetMutoNumRecv(LPBYTE aRecv, int aIndex);					// 96     0x0042A3F0  T51  ProtocolEventChip.cpp
extern void GCUseEndEventChipRescv(int aIndex);							// 97     0x0042A5C0  T51  ProtocolEventChip.cpp
extern void GCUseRenaChangeZenRecv(int aIndex);							// 98     0x0042A6E0  T51  ProtocolEventChip.cpp
extern void CGReqMoveOtherServer(LPBYTE aRecv, int aIndex);				// 99     0x0042B130  T53  ProtocolEtc.cpp
extern void CGRequestEnterBloodCastle(LPBYTE aRecv, int aIndex);		// 9A     0x0042AC40  T47  ProtocolBloodCastle.cpp
extern void CGRequestQuestInfo(int aIndex);								// A0     0x0042A7C0  T49  ProtocolQuest.cpp
extern void CGSetQuestState(LPBYTE aRecv, int aIndex);					// A2     0x0042A9C0  T49  ProtocolQuest.cpp
extern void CGTargetTeleportRecv(LPBYTE aRecv, int aIndex);				// B0     0x00426870  T40  ProtocolAttack.cpp


#endif