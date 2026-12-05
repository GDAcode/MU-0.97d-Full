//----------------------------------------------------------------------------
// GAME SERVER - PROTOCOLQUEST.CPP
// T19: andaime de despacho do 0.96.40. T49: pacotes de quest e 2ª classe (0xA0 a 0xA3).
//----------------------------------------------------------------------------
#include "stdafx.h"
#include "..\\Include\\Prodef.h"
#include "User.h"
#include "Protocol.h"
#include "DSProtocol.h"
#include "..\\Common\\winutil.h"
#include "giocp.h"
#include "QuestInfo.h"

//----------------------------------------------------------------------------
// Pacotes de quest (T49). Layout do 0.96.40, igual ao do S5.4.
//----------------------------------------------------------------------------

// SC [0xA0] state of all quests. CGRequestQuestInfo (0x0042A7C0): header at EBP-0x44,
// Count at EBP-0x41, State (memcpy of 50 bytes) at EBP-0x40.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		Count;					// +0x03
	BYTE		State[MAX_DBQUEST];		// +0x04
}PMSG_SEND_QEUSTINFO, *LPPMSG_SEND_QEUSTINFO;

// CS [0xA2] request to change a quest's state; SC [0xA1] a quest's state.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		QuestIndex;		// +0x03
	BYTE		State;			// +0x04
}PMSG_SETQUEST, *LPPMSG_SETQUEST;

// SC [0xA2] reply to the state change request.
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		QuestIndex;		// +0x03
	BYTE		Result;			// +0x04 0: changed; 0xFF or code of the failed condition
	BYTE		State;			// +0x05 m_Quest byte that holds the quest
}PMSG_SETQUEST_RESULT, *LPPMSG_SETQUEST_RESULT;

// SC [0xA3] quest reward (for oneself and for those around).
typedef struct
{
	PBMSG_HEAD	h;
	BYTE		NumberH;		// +0x03
	BYTE		NumberL;		// +0x04
	BYTE		Type;			// +0x05 QRT_STATUP (200) or QRT_CHANGEUP (201)
	BYTE		Count;			// +0x06
}PMSG_SETQUEST_PRIZE, *LPPMSG_SETQUEST_PRIZE;

static_assert(sizeof(PMSG_SEND_QEUSTINFO) == 3+1+MAX_DBQUEST, "PMSG_SEND_QEUSTINFO: 54 bytes (0x0042A7C0)");
static_assert(sizeof(PMSG_SETQUEST) == 5, "PMSG_SETQUEST: 5 bytes (0x0042A947)");
static_assert(sizeof(PMSG_SETQUEST_RESULT) == 6, "PMSG_SETQUEST_RESULT: 6 bytes (0x0042A9DA)");
static_assert(sizeof(PMSG_SETQUEST_PRIZE) == 7, "PMSG_SETQUEST_PRIZE: 7 bytes (0x0042AA97)");

// 0.96.40 (0x0042A7C0, 0xA0): the client asks for the quest state. Sent once per connection
// (m_SendQuestInfo). The size is (i/4)+4, with i the index of the last loaded quest: one byte
// less than S5.4's 3+(i/4)+2.
void CGRequestQuestInfo(int aIndex)
{
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	if( lpObj->m_SendQuestInfo )
	{
		return;
	}

	int questcount = g_QuestInfo.GetQeustCount();
	int	foundquest = 0;

	PMSG_SEND_QEUSTINFO pMsg;
	memcpy(pMsg.State, lpObj->m_Quest, MAX_DBQUEST);

	LPQUEST_INFO lpQuestInfo;
	int i;
	for( i = 0; i < MAX_QUEST; i++ )
	{
		lpQuestInfo = g_QuestInfo.GetQuestInfo(i);
		if( lpQuestInfo )
		{
			foundquest++;
			if( foundquest == questcount )
				break;
		}
	}

	int	iSize = (i/4)+4;
	PHeadSetB((LPBYTE)&pMsg, 0xA0, iSize);
	pMsg.Count = (BYTE)i;

	DataSend(aIndex, (LPBYTE)&pMsg, iSize);

	lpObj->m_SendQuestInfo = TRUE;
}

// 0.96.40 (0x0042A920, 0xA1): state of one quest, after ensuring the table (0xA0). Only sent if
// the m_Quest byte is not zero.
void GCSendQuestInfo(int aIndex, int QuestIndex)
{
	CGRequestQuestInfo(aIndex);

	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	PMSG_SETQUEST pMsg;
	PHeadSetB((LPBYTE)&pMsg, 0xA1, sizeof(pMsg));

	pMsg.QuestIndex = (BYTE)QuestIndex;
	pMsg.State = g_QuestInfo.GetQuestStateBYTE(lpObj, QuestIndex);

	if( pMsg.State != 0 )
		DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 0.96.40 (0x0042A9C0, 0xA2): the client changes the state of a quest.
void CGSetQuestState(LPBYTE aRecv, int aIndex)
{
	LPPMSG_SETQUEST lpMsg = (LPPMSG_SETQUEST)aRecv;
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	PMSG_SETQUEST_RESULT pMsg;
	PHeadSetB((LPBYTE)&pMsg, 0xA2, sizeof(pMsg));

	pMsg.QuestIndex = lpMsg->QuestIndex;

	// SECURITY FIX N22 (2026-12-03): only with the quest NPC window open (CQuestInfo::NpcTalk sets
	// m_IfState type 10). Before, quests could be accepted/completed from anywhere.
	if( !(lpObj->m_IfState.use && lpObj->m_IfState.type == 10) )
	{
		pMsg.Result = 0xFF;
		pMsg.State = g_QuestInfo.GetQuestStateBYTE(lpObj, lpMsg->QuestIndex);
		DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	pMsg.Result = g_QuestInfo.SetQuestState(lpObj, lpMsg->QuestIndex, lpMsg->State);
	pMsg.State = g_QuestInfo.GetQuestStateBYTE(lpObj, lpMsg->QuestIndex);

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 0.96.40 (0x0042AA70, 0xA3): quest reward, for oneself and for the viewport.
void GCSendQuestPrize(int aIndex, BYTE Type, BYTE Count)
{
	CGRequestQuestInfo(aIndex);

	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	PMSG_SETQUEST_PRIZE pMsg;
	PHeadSetB((LPBYTE)&pMsg, 0xA3, sizeof(pMsg));

	pMsg.NumberH = HIBYTE(lpObj->m_Index);
	pMsg.NumberL = LOBYTE(lpObj->m_Index);

	pMsg.Type = Type;
	pMsg.Count = Count;

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	MsgSendV2(lpObj, (LPBYTE)&pMsg, sizeof(pMsg));
}
