// GuildClass.h: interface for the CGuildClass class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_GUILDCLASS_H__03CDE82E_6D6F_4A93_B874_C1CF57F0C171__INCLUDED_)
#define AFX_GUILDCLASS_H__03CDE82E_6D6F_4A93_B874_C1CF57F0C171__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <stddef.h>

#define MAX_GUILDMARKBUFFER		32			// 길드마크 이미지 버퍼 크기
// 0.96.40 (0x00450CD0): 35 members (0x23); the base had 25. The CGuildClass loops go up to 0x23
// and the HeapAlloc in AddGuild (0x00450CF8) requests 0x2E0 bytes per GUILD_INFO.
#define MAX_GUILD				35			// 길드의 최대 인원 수


#define BTT_WAR					0			// 길드전
#define BTT_SOCCER				1			// 길드 배틀 축구

typedef unsigned char BYTE;
typedef unsigned char* LPBYTE;

typedef struct _GUILD_INFO_STRUCT
{
	int			Number;						// 길드 번호
	char		Name[MAX_GUILDNAMESTRING+1];// 길드 명칭
	BYTE		Mark[MAX_GUILDMARKBUFFER];	// 길드 마크 이미지
	BYTE		Count;						// 길드원 수
	BYTE		TotalCount;
	char		Names[MAX_GUILD][MAX_IDSTRING+1];		// 길드원 이름
	short		Index[MAX_GUILD];			// 길드원의 인덱스
	BYTE		Use[MAX_GUILD];				// Names[n] 원소 사용중인지 확인용 (즉, 길드원의 이름이 사용중인가? 그렇다면 가입된 이름 버퍼)
	char		pServer[MAX_GUILD];			// 사용중인 서버
	char		TargetGuildName[MAX_GUILDNAMESTRING+1];	// 상대 길드 이름
	short		TargetIndex[MAX_GUILD];
	_GUILD_INFO_STRUCT* lpTargetGuildNode;
	BYTE		WarDeclareState;			// 길드전 선포 상태
	BYTE		WarState;					// 길드전 상태
	BYTE		WarType;					// 길드전 타입 : 0 : 일반길드전, 1:전투축구
	BYTE		BattleGroundIndex;			// 경기장 번호
	BYTE		BattleTeamCode;				// 경기때 팀 코드 0 : 레드팀, 1 : 블루팀
	
	BYTE		PlayScore;					// 현재 전쟁 중일경우 점수
	int			TotalScore;					// 누적 점수
	char		Notice[MAX_GUILDNOTICE];	// 길드 공지 
	
	_GUILD_INFO_STRUCT *back;
	_GUILD_INFO_STRUCT *next;

} GUILD_INFO, * LPGUILD_INFO;

// 0.96.40 (0x00450CD0): GUILD_INFO layout with MAX_GUILD 35.
static_assert(sizeof(GUILD_INFO) == 0x2E0, "GUILD_INFO: 0x2E0 bytes no 0.96.40");
static_assert(offsetof(GUILD_INFO, Number) == 0x000, "GUILD_INFO::Number");
static_assert(offsetof(GUILD_INFO, Name) == 0x004, "GUILD_INFO::Name");
static_assert(offsetof(GUILD_INFO, Mark) == 0x00D, "GUILD_INFO::Mark");
static_assert(offsetof(GUILD_INFO, Count) == 0x02D, "GUILD_INFO::Count");
static_assert(offsetof(GUILD_INFO, TotalCount) == 0x02E, "GUILD_INFO::TotalCount");
static_assert(offsetof(GUILD_INFO, Names) == 0x02F, "GUILD_INFO::Names");
static_assert(offsetof(GUILD_INFO, Index) == 0x1B0, "GUILD_INFO::Index");
static_assert(offsetof(GUILD_INFO, Use) == 0x1F6, "GUILD_INFO::Use");
static_assert(offsetof(GUILD_INFO, pServer) == 0x219, "GUILD_INFO::pServer");
static_assert(offsetof(GUILD_INFO, TargetGuildName) == 0x23C, "GUILD_INFO::TargetGuildName");
static_assert(offsetof(GUILD_INFO, TargetIndex) == 0x246, "GUILD_INFO::TargetIndex");
static_assert(offsetof(GUILD_INFO, lpTargetGuildNode) == 0x28C, "GUILD_INFO::lpTargetGuildNode");
static_assert(offsetof(GUILD_INFO, WarDeclareState) == 0x290, "GUILD_INFO::WarDeclareState");
static_assert(offsetof(GUILD_INFO, WarState) == 0x291, "GUILD_INFO::WarState");
static_assert(offsetof(GUILD_INFO, WarType) == 0x292, "GUILD_INFO::WarType");
static_assert(offsetof(GUILD_INFO, BattleGroundIndex) == 0x293, "GUILD_INFO::BattleGroundIndex");
static_assert(offsetof(GUILD_INFO, BattleTeamCode) == 0x294, "GUILD_INFO::BattleTeamCode");
static_assert(offsetof(GUILD_INFO, PlayScore) == 0x295, "GUILD_INFO::PlayScore");
static_assert(offsetof(GUILD_INFO, TotalScore) == 0x298, "GUILD_INFO::TotalScore");
static_assert(offsetof(GUILD_INFO, Notice) == 0x29C, "GUILD_INFO::Notice");
static_assert(offsetof(GUILD_INFO, back) == 0x2D8, "GUILD_INFO::back");
static_assert(offsetof(GUILD_INFO, next) == 0x2DC, "GUILD_INFO::next");

class CGuildClass  
{
	LPGUILD_INFO head, tail;

public:
	CGuildClass();
	virtual ~CGuildClass();


	void Init();
	LPGUILD_INFO AddGuild(int number, char * guildname, LPBYTE mark, char * mastername, int score );
	
	LPGUILD_INFO AddMember(char* guild_name, char *player_name, int aIndex, int totalcount, int pServer=-1);
	LPGUILD_INFO AddMember(LPGUILD_INFO pNode, char *player_name, int aIndex, int totalcount, int pServer=-1);
	BOOL BuildMemberTotal(LPGUILD_INFO lpNode);
	BOOL DelMember(char *guild_name, char *player_name);
	void AddTail(LPGUILD_INFO pNewNode);
	int  DeleteGuild(char * guildname, char *commader);
	void AllDelete();
	void Print();
	void PrintGuild(char * guildname);
	BOOL ConnectUser(LPGUILD_INFO	lpNode, char *guild_name, char *player_name, int aIndex, int pServer);
	BOOL SetServer(char *guild_name, char *player_name, int pServer);
	
	LPGUILD_INFO SearchGuild(char *guildname);
	LPGUILD_INFO SearchGuild_Number(int number);
	LPGUILD_INFO SearchGuild_NumberAndId(int number, char *Id);
	BOOL CloseMember(char *guild_name, char *player_name);

};

#endif // !defined(AFX_GUILDCLASS_H__03CDE82E_6D6F_4A93_B874_C1CF57F0C171__INCLUDED_)


