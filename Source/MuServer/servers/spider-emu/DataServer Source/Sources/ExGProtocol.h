// ExDB inside the DataServer (#138). Copy of "ExDB Source/Sources/GProtocol.h" with the colliding names
// renamed (CServerManager -> CEXManager, g_ServerManager -> g_EXManager, g_DbManager ->
// g_EXDbManager, tagSERVER_DATA/tagUSER_DATA, m_ServObj/m_UserObj, MAX_USER, SLOT_FREE).
//-------------------------------------------------------------------------------------------------------------------------------------------
#ifndef GEX_PROTOCOLH
#define GEX_PROTOCOLH
//-------------------------------------------------------------------------------------------------------------------------------------------

#include "..\..\Protocol\ExProtocol.h"
//-------------------------------------------------------------------------------------------------------------------------------------------

void	ExProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);
// ----
void	ExDataServerLogin(int aIndex, SDHP_SERVERINFO * lpMsg);
void	GDCharCloseRecv(int aIndex, SDHP_USERCLOSE * aRecv);
void	GDGuildCreateSend(int aIndex, SDHP_GUILDCREATE * aRecv);
void	GDGuildDestroyRecv(int aIndex, SDHP_GUILDDESTROY * aRecv);
void	GDGuildMemberAdd(int aIndex, SDHP_GUILDMEMBERADD * aRecv);
void	GDGuildMemberDel(int aIndex, SDHP_GUILDMEMBERDEL * aRecv);
void	DGGuildMemberInfoRequest(int aIndex, SDHP_GUILDMEMBER_INFO_REQUEST * aRecv);
void	DGGuildMemberInfoRequest(int aIndex, char* gMaster);
void	DGGuildScoreUpdate(int aIndex, SDHP_GUILDSCOREUPDATE * aRecv);
void	GDGuildNoticeSave(int aIndex, SDHP_GUILDNOTICE * aRecv);
//void	GDGuildReqAssignStatus(int aIndex, EXSDHP_GUILD_ASSIGN_STATUS_REQ * aRecv);
//void	GDGuildReqAssignType(int aIndex, EXSDHP_GUILD_ASSIGN_TYPE_REQ * aRecv);

/*
void JSProtocolCore			(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);
// ----
void JoinServerLogin		(int aIndex, SDHP_SERVERINFO * lpMsg);
void JGPAccountRequest		(int aIndex, SDHP_IDPASS * lpMsg);
void GJPAccountFail			(int aIndex, SDHP_JOINFAIL * lpMsg);
void GJPAccountBlock		(int aIndex, SDHP_COMMAND_BLOCK * lpMsg);
void GJPUserClose			(int aIndex, SDHP_USERCLOSE_ID * lpMsg);
void GJReqMapSvrMove		(int aIndex, PMSG_REQ_MAPSVRMOVE * lpMsg);
void GJReqMapSvrAuth		(int aIndex, PMSG_REQ_MAPSVRAUTH * lpMsg);
void GJNotifyMaxUserCount	(int aIndex, PMSG_NOTIFY_MAXUSER * lpMsg);
void GJAllNoticeSend		(int aIndex, PMSG_SETENTIRENOTICE * lpMsg);
void GJUserNoticeSend		(int aIndex, PMSG_USERNOTICE * lpMsg);
*/

//-------------------------------------------------------------------------------------------------------------------------------------------
#endif /* GEX_PROTOCOLH */
//-------------------------------------------------------------------------------------------------------------------------------------------