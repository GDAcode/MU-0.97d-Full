// GuildClass.cpp: implementation of the CGuildClass class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include <winbase.h>
#include "GuildClass.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CGuildClass::CGuildClass()
{
	head = NULL;
	tail = NULL;
}

CGuildClass::~CGuildClass()
{
	AllDelete();
}

void CGuildClass::Init()
{
	
}

LPGUILD_INFO CGuildClass::AddGuild(int number, char * guildname, LPBYTE mark, char * mastername, int score )	// 0x00450CD0
{
	LPGUILD_INFO	pNewNode;
	LPGUILD_INFO    pSearchGuild;

	pSearchGuild = SearchGuild(guildname);
	if( pSearchGuild != NULL )
	{
		return NULL;
	}
	pNewNode = (LPGUILD_INFO)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(GUILD_INFO));
	if( pNewNode )
	{
		memset(pNewNode->Name, 0, MAX_GUILDNAMESTRING+1);
		strcpy(pNewNode->Name, guildname);
		strcpy(pNewNode->Names[0], mastername);
		if( mark != NULL )
		{
			memcpy(pNewNode->Mark, mark, MAX_GUILDMARKBUFFER);
		}
		pNewNode->Number		= number;
		pNewNode->Count			= 0;
		pNewNode->TotalCount	= 0;
		pNewNode->PlayScore		= 0;
		pNewNode->TotalScore	= score;
		pNewNode->next			= NULL;
		pNewNode->WarDeclareState = 0;
		pNewNode->WarState		  = 0;
		memset(pNewNode->Notice, 0, MAX_GUILDNOTICE);
		for( int n=0; n<MAX_GUILD; n++)
		{
			pNewNode->Use[n]	= 0;
			pNewNode->Index[n]	= -1;
			pNewNode->pServer[n]= -1;
		}
		BuildMemberTotal(pNewNode);
		AddTail(pNewNode);
		return pNewNode;
	}
	else 
	{
	}
	return NULL;
}

void CGuildClass::AddTail(LPGUILD_INFO pNewNode)	// 0x00450EA0
{
	pNewNode->back	= tail;
	pNewNode->next  = NULL;

	if(head == NULL)
		head = pNewNode;
	else
		tail->next= pNewNode;
	
	tail = pNewNode;
	//printf("%s %p \n", pNewNode->Name, tail);
}

void CGuildClass::Print()
{
	LPGUILD_INFO	pNode;

	pNode = head;
	while(pNode)
	{
		//printf("%s  %s\n",pNode->Name, pNode->Names[0]);
		pNode = pNode->next;
	}
}

void CGuildClass::PrintGuild(char * guildname)
{
	LPGUILD_INFO	pNode;
	pNode = SearchGuild(guildname);
	if( pNode == NULL ) return;

	//printf("search : %s\n",pNode->Name);
}

void CGuildClass::AllDelete()
{
	LPGUILD_INFO	pNode, pTemp;

	pNode = head;
	while(pNode)
	{
		pTemp = pNode;
		//printf("delete %p\n", pTemp);
		pNode = pNode->next;
		HeapFree(GetProcessHeap(), 0, pTemp);
	}
}

// 길드를 삭제한다.
int CGuildClass::DeleteGuild(char * guildname, char *commader)	// 0x00450FF0
{
	LPGUILD_INFO	pNode;
	LPGUILD_INFO	pprev, pnext;
	
	pNode = SearchGuild(guildname);

	if( pNode == NULL )
	{
		return FALSE;
	}	
	pprev = pNode->back;
	pnext = pNode->next;
	if( pprev == NULL && pnext == NULL )
	{
	}
	else if( pprev == NULL && pnext != NULL)
	{
		pnext->back = NULL;
		head = pnext;
	}
	else if( pprev != NULL && pnext == NULL)
	{
		pprev->next = NULL;
		tail = pprev;
	}
	else if( pprev != NULL && pnext != NULL)
	{
		pprev->next = pnext;
		pnext->back = pprev;
	}

	//printf("%s %p \n", pNode->Name, pNode);
	HeapFree(GetProcessHeap(), 0, pNode);
	if( pprev == NULL && pnext == NULL )
	{
		head = NULL;
		tail = NULL;
	}
	return TRUE;
}

// 길드 이름으로 검색해서 리턴한다.
LPGUILD_INFO CGuildClass::SearchGuild(char *guildname)	// 0x00451130
{
	LPGUILD_INFO	pNode;

	pNode = head;
	while(pNode)	
	{
		if( pNode->Name[0] == guildname[0] )
		{
			if( pNode->Name[1] == guildname[1] )
			{
				if( strcmp(pNode->Name, guildname) == 0 )
				{
					return pNode;
				}
			}
		}
		pNode = pNode->next;
	}
	return NULL;
}


// 길드번호로 검색해서 리턴한다.
LPGUILD_INFO CGuildClass::SearchGuild_Number(int number)
{
	LPGUILD_INFO	pNode;

	pNode = head;
	while(pNode)	
	{
		if( pNode->Number == number )
		{
			return pNode;
		}
		pNode = pNode->next;
	}
	return NULL;
}


LPGUILD_INFO CGuildClass::SearchGuild_NumberAndId(int number, char *name)
{
	LPGUILD_INFO	pNode = SearchGuild_Number(number);
	if( pNode != NULL )
	{
		for( int n=0; n<MAX_GUILD; n++)
		{
			if( strcmp(pNode->Names[n], name) == 0 )
			{
				return pNode;
			}
		}
	}
	return NULL;
}

BOOL CGuildClass::ConnectUser(LPGUILD_INFO	lpNode, char *guild_name, char *player_name, int aIndex, int pServer)	// 0x004512B0
{
	if( lpNode == NULL ) return FALSE;

	if( strcmp(guild_name, lpNode->Name) != 0 ) return FALSE;

	for( int n=0; n<MAX_GUILD; n++)
	{
		if( lpNode->Use[n] == 1 )
		{
			if( strcmp(lpNode->Names[n], player_name) == 0 )
			{
				lpNode->Index[n] = aIndex;
				lpNode->pServer[n] = pServer;					
				// 길마가 접속을 했을땐 몇가지를 다시 세팅한다.
				if( n == 0 )
				{
					lpNode->PlayScore		= 0;
					lpNode->WarDeclareState = 0;
					lpNode->WarState		= 0;
				}
				return TRUE;
			}
		}
	}
	AddMember(lpNode, player_name, aIndex, pServer);
	return FALSE;
}

LPGUILD_INFO CGuildClass::AddMember(char* guild_name, char *player_name, int aIndex, int totalcount, int pServer)	// 0x004513F0
{
	LPGUILD_INFO	pNode = SearchGuild(guild_name);
	int				blank=-1;

	if( pNode == NULL )
		return NULL;

	BuildMemberTotal(pNode);
	if( strcmp(player_name, pNode->Names[0]) == 0 )
	{
		blank = 0;
	}
	else
	{
		for( int n=1; n<MAX_GUILD; n++)
		{
			if( pNode->Use[n] == 1 )
			{
				if( strcmp(pNode->Names[n], player_name) == 0 )
				{
					if( aIndex != -1 )
					{
						pNode->Use[n]		= 1;
						pNode->Index[n]		= aIndex;
						pNode->pServer[n]	= pServer;
					}
					BuildMemberTotal(pNode);
					return NULL;
				}
			}
			else {
				if( blank < 0 ) blank = n;
			}
		}
	}

	if( blank < 0 ) return NULL;
	
	strcpy(pNode->Names[blank], player_name);
	pNode->Use[blank] = 1;
	pNode->pServer[blank] = pServer;
	if( aIndex != -1 )
	{
		pNode->Index[blank] = aIndex;
		pNode->Count++;
	}
	if( totalcount > 0 )
	{
		pNode->TotalCount = totalcount;
	}
	//LogAdd("%s길드 %s마스터 %d인덱스 세팅 %d", pNode->Name, pNode->Names[0], pNode->Index[blank], pNode->TotalCount);
	BuildMemberTotal(pNode);
	return pNode;	
}

LPGUILD_INFO CGuildClass::AddMember(LPGUILD_INFO pNode, char *player_name, int aIndex, int totalcount, int pServer)	// 0x004515F0
{
	int				blank=-1;

	if( pNode == NULL )
		return NULL;
	
	if( strcmp(player_name, pNode->Names[0]) == 0 )
	{
		blank = 0;
	}
	else
	{
		for( int n=1; n<MAX_GUILD; n++)
		{
			if( pNode->Use[n] == 1 )
			{
				if( strcmp(pNode->Names[n], player_name) == 0 )
				{
					if( aIndex != -1 )
					{
						pNode->Use[n]	  = 1;
						pNode->Index[n]   = aIndex;
						pNode->pServer[n] = pServer;
					}
					BuildMemberTotal(pNode);
					return NULL;
				}
			}
			else {
				if( blank < 0 ) blank = n;
			}
		}
	}

	if( blank < 0 ) return NULL;
	
	strcpy(pNode->Names[blank], player_name);
	pNode->Use[blank] = 1;
	pNode->pServer[blank] = pServer;
	if( aIndex != -1 )
	{
		pNode->Index[blank] = aIndex;
		pNode->Count++;
	}
	if( totalcount > 0 )
	{
		pNode->TotalCount = totalcount;
	}
	//LogAdd("%s길드 %s마스터 %d인덱스 세팅 %d", pNode->Name, pNode->Names[0], aIndex, pNode->TotalCount);
	BuildMemberTotal(pNode);
	return pNode;
}

BOOL CGuildClass::BuildMemberTotal(LPGUILD_INFO lpNode)	// 0x004517D0
{	
	if( lpNode == NULL ) return FALSE;

	lpNode->TotalCount = 0;
	lpNode->Count = 0;
	for( int n=0; n<MAX_GUILD; n++)
	{
		if( lpNode->Use[n] == 1 )
		{
			lpNode->TotalCount++;
			if( lpNode->Index[n] )
			{
				lpNode->Count++;
			}			
		}
	}
	return TRUE;
}

BOOL CGuildClass::DelMember(char *guild_name, char *player_name)	// 0x00451880
{
	LPGUILD_INFO	pNode = SearchGuild(guild_name);

	if( pNode == NULL ) return FALSE;
	
	for( int n=0; n<MAX_GUILD; n++)
	{
		if( pNode->Use[n] == 1 )
		{
			if( strcmp(pNode->Names[n], player_name) == 0 )
			{
				pNode->Use[n] = 0;
				pNode->Count--;
				BuildMemberTotal(pNode);
				return TRUE;
			}
		}		
	}
	return FALSE;
}

BOOL CGuildClass::CloseMember(char *guild_name, char *player_name)	// 0x00451960
{
	LPGUILD_INFO	pNode = SearchGuild(guild_name);

	if( pNode == NULL ) return FALSE;

	for( int n=0; n<MAX_GUILD; n++)
	{
		if( pNode->Use[n] == 1 )
		{
			if( strcmp(pNode->Names[n], player_name) == 0 )
			{
				pNode->Index[n] = -1;
				pNode->Count--;	
				pNode->pServer[n] = -1;
				BuildMemberTotal(pNode);
				return TRUE;
			}
		}		
	}
	return FALSE;
}


BOOL CGuildClass::SetServer(char *guild_name, char *player_name, int pServer)	// 0x00451A50
{
	LPGUILD_INFO	pNode = SearchGuild(guild_name);

	if( pNode == NULL ) return FALSE;

	for( int n=0; n<MAX_GUILD; n++)
	{
		if( pNode->Use[n] == 1 )
		{
			if( strcmp(pNode->Names[n], player_name) == 0 )
			{
				pNode->pServer[n] = pServer;
				return TRUE;
			}
		}		
	}
	return FALSE;
}

