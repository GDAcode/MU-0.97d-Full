#ifndef EXPROTOCOL_H
#define EXPROTOCOL_H

struct SDHP_USERCLOSE
{
	PBMSG_HEAD		h;
	char			CharName[10];	
	char			GuildName[8];	
	//	unsigned char	Type;			
};

struct SDHP_GUILDCREATE
{
	PBMSG_HEAD	h;
	char		GuildName[9];	
	char		Master[11];		
	BYTE		Mark[32];		
	BYTE		NumberH;		
	BYTE		NumberL;		
	//	BYTE		btGuildType;	
};

struct SDHP_GUILDCREATE_RESULT
{
	/*
	C1 44 30 01 01 CC CC CC 1D 01 00 00 12 C0 45 63 6C 69 70 73 65 00 CC CC CC 68 6F 6C 61 78 00 CC CC CC
	C1 44 30 01 01 CC CC CC 00 00 00 00 12 C0 45 63 6C 69 70 73 65 00 00 00 00 68 6F 6C 61 78 00 00 00 00
	*/

	PBMSG_HEAD		h;
	unsigned char	Result;			
	unsigned char	Flag;
	BYTE unk[3];
	int GuildNumber;
	unsigned char	NumberH;		
	unsigned char	NumberL;		
	char			Master[11];		
	char			GuildName[9];	
	unsigned char	Mark[32];		
	BYTE unk2[2];
	//unsigned char	btGuildType;	
};

struct SDHP_GUILDDESTROY
{
	PBMSG_HEAD	h;
	BYTE		NumberH;		
	BYTE		NumberL;		
	char		GuildName[8];	
	char		Master[10];		
};

struct SDHP_GUILDDESTROY_RESULT
{
	PBMSG_HEAD		h;
	unsigned char	Result;			
	unsigned char	Flag;			
	unsigned char	NumberH;		
	unsigned char	NumberL;		
	char			GuildName[9];	
	char			Master[11];		
};

struct SDHP_GUILDMEMBERADD
{
	PBMSG_HEAD	h;
	char		GuildName[9];	
	char		MemberID[11];	
	BYTE		NumberH;		
	BYTE		NumberL;		
};

struct SDHP_GUILDMEMBERADD_RESULT
{
	PBMSG_HEAD		h;
	unsigned char	Result;			
	unsigned char	Flag;			
	unsigned char	NumberH;		
	unsigned char	NumberL;		
	char			GuildName[9];	
	char			MemberID[11];	
	short			pServer;		
};

struct SDHP_GUILDMEMBERDEL
{
	PBMSG_HEAD	h;				
	BYTE		NumberH;		
	BYTE		NumberL;		
	char		GuildName[8];	
	char		MemberID[10];	
};

struct SDHP_GUILDMEMBERDEL_RESULT
{
	PBMSG_HEAD		h;
	unsigned char	Result;			
	unsigned char	Flag;			
	unsigned char	NumberH;		
	unsigned char	NumberL;		
	char			GuildName[9];	
	char			MemberID[11];	
};

struct SDHP_GUILDUPDATE
{
	PBMSG_HEAD		h;				
	char			GuildName[9];	
	char			Master[11];		
	unsigned char	Mark[32];		
	int				Score;			
	unsigned char	Count;			
};

struct SDHP_GUILDMEMBER_INFO_REQUEST
{
	PBMSG_HEAD	h;				
	BYTE		NumberH;		
	BYTE		NumberL;		
	char		MemberID[10];	
};

struct SDHP_GUILDMEMBER_INFO
{
	PBMSG_HEAD		h;				
	char			GuildName[9];	
	char			MemberID[11];	
	//unsigned char	btGuildStatus;	
	//unsigned char	btGuildType;	
	//BYTE unk;

	short			pServer;		
};

struct SDHP_GUILDALL_COUNT
{
	PWMSG_HEAD		h;
	//int				Number;					
	char			GuildName[9];
	unsigned char	Count;
	char			Master[11];
	short	pServer;
	//unsigned char	Mark[32];				
	//int				score;					
	//BYTE			btGuildType;			
	//int				iGuildUnion;			
	//int				iGuildRival;			
	//char			szGuildRivalName[9];	
};

struct SDHP_GUILDALL
{
	char	MemberID[11];	
	//BYTE	btGuildStatus;	
	short	pServer;		
};

struct SDHP_GUILDSCOREUPDATE
{
	PBMSG_HEAD	h;				
	char		GuildName[9];	
	int			Score;			
};

struct SDHP_GUILDNOTICE
{
	PBMSG_HEAD	h;					
	char		GuildName[9];		
	char		szGuildNotice[60];	
};

struct SDHP_GUILDCREATED
{
	PBMSG_HEAD		h;				
	BYTE unk[1];
	unsigned short	Number;
	char			GuildName[9];	
	char			Master[11];		
	unsigned char	Mark[32];		
	BYTE unk2[2];
	int				score;
};

struct SDHP_GUILDLISTSTATE
{
	PBMSG_HEAD		h;		
	unsigned char	State;	
	int				Count;	
};

struct EXSDHP_GUILD_ASSIGN_STATUS_REQ
{
	PBMSG_HEAD	h;
	WORD		wUserIndex;			
	BYTE		btType;				
	//BYTE		btGuildStatus;		
	char		szGuildName[9];		
	char		szTargetName[11];	
};

struct EXSDHP_GUILD_ASSIGN_TYPE_REQ
{
	PBMSG_HEAD	h;
	WORD		wUserIndex;		
	//BYTE		btGuildType;	
	char		szGuildName[9];	
};

struct EXSDHP_GUILD_ASSIGN_TYPE_RESULT
{
	PBMSG_HEAD		h;				
	unsigned char	btFlag;			
	unsigned short	wUserIndex;		
	//unsigned char	btGuildType;	
	unsigned char	btResult;		
	char			szGuildName[9];	
};

struct EXSDHP_GUILD_ASSIGN_STATUS_RESULT
{
	PBMSG_HEAD		h;					
	unsigned char	btFlag;				
	unsigned short	wUserIndex;			
	unsigned char	btType;				
	unsigned char	btResult;			
	//unsigned char	btGuildStatus;		
	char			szGuildName[9];		
	char			szTargetName[11];	
};

struct EXSDHP_SERVERGROUP_GUILD_CHATTING_RECV
{
	PBMSG_HEAD	h;						
	int			iGuildNum;				
	char		szCharacterName[10];	
	char		szChattingMsg[60];		
};

struct EXSDHP_SERVERGROUP_UNION_CHATTING_RECV
{
	PBMSG_HEAD	h;						
	int			iUnionNum;				
	char		szCharacterName[10];	
	char		szChattingMsg[60];		
};

struct EXSDHP_RELATIONSHIP_JOIN_RESULT
{
	PBMSG_HEAD		h;						
	unsigned char	btFlag;					
	unsigned short	wRequestUserIndex;		
	unsigned short	wTargetUserIndex;		
	unsigned char	btResult;				
	unsigned char	btRelationShipType;		
	int				iRequestGuildNum;		
	int				iTargetGuildNum;		
	char			szRequestGuildName[9];	
	char			szTargetGuildName[9];	
};

struct EXSDHP_RELATIONSHIP_BREAKOFF_RESULT
{
	PBMSG_HEAD		h;					
	unsigned char	btFlag;				
	unsigned short	wRequestUserIndex;	
	unsigned short	wTargetUserIndex;	
	unsigned char	btResult;			
	unsigned char	btRelationShipType;	
	int				iRequestGuildNum;	
	int				iTargetGuildNum;	
};

struct EXSDHP_NOTIFICATION_RELATIONSHIP
{
	PWMSG_HEAD		h;					
	unsigned char	btFlag;				
	unsigned char	btUpdateFlag;		
	unsigned char	btGuildListCount;	
	int				iGuildList[100];	
};

struct EXSDHP_UNION_RELATIONSHIP_LIST
{
	PWMSG_HEAD		h;							
	unsigned char	btFlag;						
	unsigned char	btRelationShipType;			
	unsigned char	btRelationShipMemberCount;	
	char			szUnionMasterGuildName[9];	
	int				iUnionMasterGuildNumber;	
	int				iRelationShipMember[100];	
};

struct EXSDHP_KICKOUT_UNIONMEMBER_RESULT
{
	PBMSG_HEAD2		h;							
	unsigned char	btFlag;						
	unsigned short	wRequestUserIndex;			
	unsigned char	btRelationShipType;			
	unsigned char	btResult;					
	char			szUnionMasterGuildName[9];	
	char			szUnionMemberGuildName[9];	
};

struct FHP_WAITFRIENDLIST_COUNT
{
	PBMSG_HEAD	h;				
	short		Number;			
	char		Name[10];		
	char		FriendName[10];	
};

struct PMSG_FRIEND_ADD_REQ
{
	PBMSG_HEAD	h;
	char		Name[10];	
};

struct PMSG_FRIEND_STATE_C
{
	PBMSG_HEAD		h;			
	unsigned char	ChatVeto;	
};

struct FHP_FRIEND_STATE
{
	PBMSG_HEAD		h;				
	short			Number;			
	char			Name[10];		
	char			FriendName[10];	
	unsigned char	State;			
};

struct FHP_FRIEND_ADD_RESULT
{
	PBMSG_HEAD		h;
	short			Number;			
	unsigned char	Result;			
	char			Name[10];		
	char			FriendName[10];	
	unsigned char	Server;			
};

struct PMSG_FRIEND_ADD_SIN_RESULT
{
	PBMSG_HEAD			h;		
	unsigned char	Result;		
	char			Name[10];	
};

struct FHP_WAITFRIEND_ADD_RESULT
{
	PBMSG_HEAD		h;				
	short			Number;			
	unsigned char	Result;			
	char			Name[10];		
	char			FriendName[10];	
	unsigned char	pServer;		
};

struct PMSG_FRIEND_DEL_REQ
{
	PBMSG_HEAD	h;			
	char		Name[10];	
};

struct FHP_FRIEND_DEL_RESULT
{
	PBMSG_HEAD		h;				
	short			Number;			
	unsigned char	Result;			
	char			Name[10];		
	char			FriendName[10];	
};

struct PMSG_FRIEND_ROOMCREATE_REQ
{
	PBMSG_HEAD	h;			
	char		Name[10];	
};

struct FHP_FRIEND_CHATROOM_CREATE_RESULT
{
	PBMSG_HEAD		h;				
	unsigned char	Result;			
	short			Number;			
	char			Name[10];		
	char			FriendName[10];	
	char			ServerIp[15];	
	unsigned short	RoomNumber;		
	unsigned long	Ticket;			
	unsigned char	Type;			
};

struct PMSG_FRIEND_MEMO
{
	PWMSG_HEAD		h;				
	unsigned long	WindowGuid;		
	char			Name[10];		
	char			Subject[32];	
	unsigned char	Dir;			
	unsigned char	Action;			
	short			MemoSize;		
	char			Memo[1000];		
};

struct PMSG_JG_MEMO_SEND
{
	PWMSG_HEAD	h;
	char		Name[10];		
	char		TargetName[10];	
	char		Subject[32];	
	short		MemoSize;		
	char		Memo[1000];		
};

struct FHP_FRIEND_MEMO_SEND_RESULT
{
	PBMSG_HEAD		h;			
	short			Number;		
	char			Name[10];	
	unsigned char	Result;		
	unsigned long	WindowGuid;	
};

struct FHP_FRIEND_MEMO_LIST
{
	PWMSG_HEAD		h;
	unsigned short	Number;			
	unsigned short	MemoIndex;		
	char			SendName[10];	
	char			RecvName[10];	
	char			Date[30];		
	char			Subject[32];	
	unsigned char	read;			
};

struct PMSG_FRIEND_READ_MEMO_REQ
{
	PBMSG_HEAD		h;
	unsigned short	MemoIndex;	
};

struct FHP_FRIEND_MEMO_RECV
{
	PWMSG_HEAD		h;
	short			Number;		
	char			Name[10];	
	unsigned short	MemoIndex;	
	short			MemoSize;	
	unsigned char	Photo[18];	
	unsigned char	Dir;		
	unsigned char	Action;		
	char			Memo[1000];	
};

struct PMSG_FRIEND_MEMO_DEL_REQ
{
	PBMSG_HEAD		h;
	unsigned short	MemoIndex;	
};

struct FHP_FRIEND_MEMO_DEL_RESULT
{
	PBMSG_HEAD		h;	
	unsigned char	Result;		
	unsigned short	MemoIndex;	
	short			Number;		
	char			Name[10];	
};

struct PMSG_ROOM_INVITATION
{
	PBMSG_HEAD		h;
	char			Name[10];	
	unsigned short	RoomNumber;	
	unsigned long	WindowGuid;	
};

struct FHP_FRIEND_INVITATION_RET
{
	PBMSG_HEAD		h;
	unsigned char	Result;		
	short			Number;		
	char			Name[10];	
	DWORD			WindowGuid;	
};

//#pragma pack()
#endif /* EXPROTOCOL_H */