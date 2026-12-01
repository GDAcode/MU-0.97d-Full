#ifndef RSPROTOCOL_H
#define RSPROTOCOL_H

struct PMSG_ANS_EVENTUSERSCORE
{
  PBMSG_HEAD		h;
  char				AccountID[10];	
  char				GameID[10];		
  int				ServerCode;		
  int				Score;			
  int				Class;			
  int				SquareNum;		
};

struct PMSG_REQ_BLOODCASTLE_ENTERCOUNT
{
  PBMSG_HEAD		h;
  char				AccountID[10];		
  char				GameID[10];			
  int				ServerCode;			
  int				iObjIndex;			
};

struct PMSG_ANS_BLOODCASTLESCORE_5TH	
{
  PBMSG_HEAD		h;
  char				AccountID[10];		
  char				GameID[10];			
  int				ServerCode;			
  int				Score;				
  int				Class;				
  int				BridgeNum;			
  int				iLeftTime;			
  int				iAlivePartyCount;	
};

struct PMSG_ANS_BLOODCASTLE_ENTERCOUNT 
{
  PBMSG_HEAD		h;
  char				AccountID[10];
  char				GameID[10];
  int				ServerCode;
  int				iObjIndex;
  int				iLeftCount;
};

#endif /* RSPROTOCOL_H */
