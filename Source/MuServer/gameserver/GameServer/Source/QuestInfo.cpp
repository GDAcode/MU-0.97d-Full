// QuestInfo.cpp: implementation of the CQuestInfo class.
//
// 0.96.40 (T18): constructor, Init, the Quest(kor).txt reader and InitQuestItem. The rest of the
// class is from T49.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "..\\Include\\ReadScript.h"
#include "..\\common\\winutil.h"
#include "..\\common\\zzzitem.h"
#include "User.h"
#include "gObjMonster.h"
#include "PartyClass.h"
#include "DSProtocol.h"
#include "QuestInfo.h"

extern PartyClass		gParty;

extern ITEM_ATTRIBUTE   ItemAttribute[MAX_ITEM];

// ProtocolQuest.cpp (T49)
extern void GCSendQuestInfo(int aIndex, int QuestIndex);			// 0x0042A920
extern void GCSendQuestPrize(int aIndex, BYTE Type, BYTE Count);	// 0x0042AA70
// protocol.cpp
extern void GCMoneySend(int aIndex, DWORD money);

BYTE	QuestBitMask[8];	// 0x04BD29B8, right after g_QuestInfo

CQuestInfo	g_QuestInfo;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

// No function in Ghidra; its end is at 0x0043BD60..0x0043BD8E.
CQuestInfo::CQuestInfo()
{
	static_assert(sizeof(QUEST_CONDITION) == 0x18, "QUEST_CONDITION: 0x18 bytes no 0.96.40");
	static_assert(sizeof(QUEST_SUB_INFO) == 0x40, "QUEST_SUB_INFO: 0x40 bytes no 0.96.40");
	static_assert(offsetof(QUEST_SUB_INFO, RequireClass) == 0x3C, "QUEST_SUB_INFO::RequireClass");
	static_assert(sizeof(QUEST_INFO) == 0x3B8, "QUEST_INFO: 0x3B8 bytes no 0.96.40");
	static_assert(offsetof(QUEST_INFO, QuestIndex) == 0x34, "QUEST_INFO::QuestIndex");
	static_assert(offsetof(QUEST_INFO, QuestSubInfoCount) == 0x40, "QUEST_INFO::QuestSubInfoCount");
	static_assert(offsetof(QUEST_INFO, QuestConditionCount) == 0x2C4, "QUEST_INFO::QuestConditionCount");
	static_assert(offsetof(QUEST_INFO, QuestCondition) == 0x2C8, "QUEST_INFO::QuestCondition");	// GetQuestCondition (0x0043D20F)
	static_assert(offsetof(QUEST_SUB_INFO, RewardType) == 0x1C, "QUEST_SUB_INFO::RewardType");	// QuestClear (0x0043DBF2)
	static_assert(offsetof(QUEST_SUB_INFO, RewardCount) == 0x24, "QUEST_SUB_INFO::RewardCount");	// QuestClear (0x0043DC0B)
	static_assert(offsetof(QUEST_SUB_INFO, LinkConditionIndex) == 0x28, "QUEST_SUB_INFO::LinkConditionIndex");	// QuestRunConditionCheck (0x0043D403)
	static_assert(offsetof(QUEST_CONDITION, StartContext) == 0x14, "QUEST_CONDITION::StartContext");	// QuestRunConditionCheck (0x0043D3EE)
	static_assert(sizeof(CQuestInfo) == 0x2E7C8, "CQuestInfo: 0x2E7C8 bytes no 0.96.40");

	QuestBitMask[0] = 0xFC;
	QuestBitMask[1] = 0xFC;
	QuestBitMask[2] = 0xF3;
	QuestBitMask[3] = 0xF3;

	QuestBitMask[4] = 0xCF;
	QuestBitMask[5] = 0xCF;
	QuestBitMask[6] = 0x3F;
	QuestBitMask[7] = 0x3F;

	Init();
}

CQuestInfo::~CQuestInfo()
{

}

// 0x0043BE30
void CQuestInfo::Init()
{
	m_QuestCount = 0;
	memset(QuestInfo, -1, sizeof(QuestInfo));

	for( int i = 0; i < MAX_QUEST; i++ )
	{
		QuestInfo[i].QuestConditionCount = 0;
		QuestInfo[i].QuestSubInfoCount = 0;
	}
}

// 0x0043BED0. Section 0: the quest and steps up to "end"; section 1: the conditions up to "end".
BOOL CQuestInfo::LoadQuestInfo(char* filename)
{
	if((SMDFile=fopen(filename,"r")) == NULL)
	{
		MsgBox("load error %s", filename);
		return FALSE;
	}

	Init();

	SMDToken Token;

	while( true )
	{
		Token = (*GetToken)();
		if(Token == END) break;
		if(Token == NUMBER)
		{
			int Type = (int)TokenNumber;

			if( Type == 0 )
			{
				Token = (*GetToken)();
				int QuestIndex = (int)TokenNumber;
				// SECURITY FIX N35 (2026-12-03): the index and the step/condition counts come from the file and were never bounded
				if( QuestIndex < 0 || QuestIndex >= MAX_QUEST )
				{
					MsgBox("Quest Info Read Fail: index out of range");
					fclose(SMDFile);
					return FALSE;
				}
				QuestInfo[QuestIndex].QuestIndex = QuestIndex;

				Token = (*GetToken)();
				QuestInfo[QuestIndex].QuestStartType = (int)TokenNumber;

				Token = (*GetToken)();
				QuestInfo[QuestIndex].QuestStartSubType = (int)TokenNumber;

				Token = (*GetToken)();
				strncpy(QuestInfo[QuestIndex].Name, TokenString, sizeof(QuestInfo[QuestIndex].Name)-1);	// SECURITY FIX N35 (2026-12-03)
				QuestInfo[QuestIndex].Name[sizeof(QuestInfo[QuestIndex].Name)-1] = 0;

				QuestInfo[QuestIndex].QuestSubInfoCount = 0;

				while(1)
				{
					int index = QuestInfo[QuestIndex].QuestSubInfoCount;

					Token = (*GetToken)();
					if(Token==NAME && strcmp("end",TokenString)==NULL)
						break;
					if( index >= MAX_QUEST_SUBINFO )	// SECURITY FIX N35 (2026-12-03)
					{
						MsgBox("Quest Info Read Fail: index out of range");
						fclose(SMDFile);
						return FALSE;
					}

					QuestInfo[QuestIndex].QuestSubInfo[index].QuestType = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].NeedType = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].NeedSubType = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].NeedNumber = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].NeedTargetMinLevel = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].NeedTargetMaxLevel = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].NeedDropRate = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].RewardType = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].RewardSubType = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].RewardCount = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].LinkConditionIndex = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].ContextBeforeReg = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].ContextAfterReg = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].ContextCompleteQuest = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].ContextQuestClear = (int)TokenNumber;

					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].RequireClass[0] = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].RequireClass[1] = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].RequireClass[2] = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestSubInfo[index].RequireClass[3] = (int)TokenNumber;

					QuestInfo[QuestIndex].QuestSubInfoCount++;
				}

				LogAdd("[Quest] (%s) Load : Index %d, SubInfoCount %d",
					   QuestInfo[QuestIndex].Name, QuestIndex, QuestInfo[QuestIndex].QuestSubInfoCount);

				m_QuestCount++;
			}
			else if( Type == 1 )
			{
				Token = (*GetToken)();
				int QuestIndex = (int)TokenNumber;
				// SECURITY FIX N35 (2026-12-03): the index and the step/condition counts come from the file and were never bounded
				if( QuestIndex < 0 || QuestIndex >= MAX_QUEST )
				{
					MsgBox("Quest Info Read Fail: index out of range");
					fclose(SMDFile);
					return FALSE;
				}

				while(1)
				{
					int index = QuestInfo[QuestIndex].QuestConditionCount;

					Token = (*GetToken)();
					if(Token==NAME && strcmp("end",TokenString)==NULL) break;

					if( index >= MAX_QUEST_CONDITION )	// SECURITY FIX N35 (2026-12-03)
					{
						MsgBox("Quest Info Read Fail: index out of range");
						fclose(SMDFile);
						return FALSE;
					}

					QuestInfo[QuestIndex].QuestCondition[index].Index = (int)TokenNumber;

					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestCondition[index].NeedQuestIndex = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestCondition[index].MinLevel = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestCondition[index].MaxLevel = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestCondition[index].NeedZen = (int)TokenNumber;
					Token = (*GetToken)();	QuestInfo[QuestIndex].QuestCondition[index].StartContext = (int)TokenNumber;

					QuestInfo[QuestIndex].QuestConditionCount++;
				}
			}
			else
			{
				MsgBox("Quest Info Read Fail");
				fclose(SMDFile);
				return FALSE;
			}
		}
	}
	fclose(SMDFile);

	InitQuestItem();
	return TRUE;
}

// 0x0043CC60: marks as quest item (ITEM_ATTRIBUTE::QuestItem) the item of each type-1 step.
void CQuestInfo::InitQuestItem()
{
	int questcount = GetQeustCount();
	int	foundquest = 0;

	LPQUEST_INFO lpQuestInfo;
	LPQUEST_SUB_INFO	lpSubInfo;

	for( int i = 0; i < MAX_QUEST; i++ )
	{
		lpQuestInfo = GetQuestInfo(i);
		if( !lpQuestInfo )
			continue;

		for( int j = 0; j < lpQuestInfo->QuestSubInfoCount; j++ )
		{
			lpSubInfo = &lpQuestInfo->QuestSubInfo[j];

			if( lpSubInfo )
			{
				if( lpSubInfo->QuestType == 1  )
				{
					ITEM_ATTRIBUTE *p = &ItemAttribute[lpSubInfo->NeedType*MAX_ITEM_INDEX+lpSubInfo->NeedSubType];
					p->QuestItem = TRUE;
					LogAddTD("[Quest] [SetQuestItem] %s", p->Name);
				}
			}
		}

		foundquest++;
		if( foundquest == questcount )
			break;
	}
}

// 0x0043D0C0. The limit is "> MAX_QUEST" in the binary (as in S5.4), not ">=".
LPQUEST_INFO CQuestInfo::GetQuestInfo(int QuestIndex)
{
	if( QuestIndex < 0 || QuestIndex >= MAX_QUEST )	// SECURITY FIX (2026-12-02): >= (index 200 read past QuestInfo[200])
		return NULL;

	if( QuestInfo[QuestIndex].QuestIndex == -1 )
	{
		return NULL;
	}

	return &QuestInfo[QuestIndex];
}

// 0x0043CDE0. Quest state on the character: 2 bits per quest in m_Quest.
int CQuestInfo::GetQuestState(LPOBJECTSTRUCT lpObj, int QuestIndex)
{
	if( QuestIndex < 0 || QuestIndex >= MAX_QUEST )	// SECURITY FIX (2026-12-02): >= (index 200 read past QuestInfo[200])
		return 0;

	int index = QuestIndex/4;
	int shift = (QuestIndex%4)*2;

	return (lpObj->m_Quest[index]>>shift)&0x03;
}

// 0.96.40 (0x0043CE60). The whole m_Quest byte that holds the quest (4 quests per byte).
BYTE CQuestInfo::GetQuestStateBYTE(LPOBJECTSTRUCT lpObj, int QuestIndex)
{
	if( QuestIndex < 0 || QuestIndex >= MAX_QUEST )	// SECURITY FIX (2026-12-02): >= (index 200 read past QuestInfo[200])
		return 0;

	int index = QuestIndex/4;
	return lpObj->m_Quest[index];
}

// 0.96.40 (0x0043CEC0). No quest or nothing done: checks the conditions and accepts. Accepted: checks
// the items and completes. The State the client sends is not used: it becomes QS_ACCEPT or QS_CLEAR.
// Returns 0 if changed, 0xFF if there is no quest or the state does not change, or the code of the condition that
// failed (StartContext, or 1 if items are missing).
BYTE CQuestInfo::SetQuestState(LPOBJECTSTRUCT lpObj, int QuestIndex, int State)
{
	if( QuestIndex < 0 || QuestIndex >= MAX_QUEST )	// SECURITY FIX (2026-12-02): >= (index 200 read past QuestInfo[200])
		return 0xFF;

	int QuestState = GetQuestState(lpObj, QuestIndex);

	if( QuestState == QS_NOTHING || QuestState == QS_NONE )
	{
		BYTE result = QuestRunConditionCheck(lpObj, QuestIndex);
		if( result != 0 )
		{
			return result;
		}

		QuestAccept(lpObj, QuestIndex);

		LogAddTD("[Quest] AcceptQuest [%s][%s] (%s)",
				 lpObj->AccountID, lpObj->Name, GetQuestInfo(QuestIndex)->Name);

		State = QS_ACCEPT;
	}
	else if( QuestState == QS_ACCEPT )
	{
		BYTE result = QuestClearConditionCheck(lpObj, QuestIndex);
		if( result != 0 )
		{
			return result;
		}

		QuestClear(lpObj, QuestIndex);
		State = QS_CLEAR;

		LogAddTD("[Quest] ClearQuest [%s][%s] (%s)",
				 lpObj->AccountID, lpObj->Name, GetQuestInfo(QuestIndex)->Name);
	}
	else
	{
		return 0xFF;
	}

	int index = QuestIndex/4;
	int shift = (QuestIndex%4)*2;

	lpObj->m_Quest[index] &= QuestBitMask[shift];
	lpObj->m_Quest[index] |= ((State&0x03)<<shift);

	return 0;
}

// 0x0043D130. Quest step, if it applies to the character's class. The limit is
// "> MAX_QUEST_SUBINFO" in the binary (as in S5.4), not ">=".
LPQUEST_SUB_INFO CQuestInfo::GetSubquestInfo(LPOBJECTSTRUCT lpObj, LPQUEST_INFO lpQuestInfo, int subquestindex)
{
	if( !lpQuestInfo )
		return NULL;

	if( subquestindex < 0 || subquestindex > MAX_QUEST_SUBINFO )
		return NULL;

	LPQUEST_SUB_INFO lpSubInfo = &lpQuestInfo->QuestSubInfo[subquestindex];

	int Class = lpObj->Class;
	int ChangeUP = lpObj->ChangeUP;

	int requireclass = lpSubInfo->RequireClass[Class];
	if( requireclass == 0 ) return NULL;
	if( requireclass > 1 )
	{
		if( requireclass != ChangeUP+1 )
			return NULL;
	}
	return lpSubInfo;
}

// 0.96.40 (0x0043D1E0). The limit is "> MAX_QUEST_CONDITION" in the binary (as in S5.4), not ">=".
LPQUEST_CONDITION CQuestInfo::GetQuestCondition(LPQUEST_INFO lpQuestInfo, int conditionindex)
{
	if( !lpQuestInfo )
		return NULL;

	if( conditionindex < 0 || conditionindex > MAX_QUEST_CONDITION )
		return NULL;

	return &lpQuestInfo->QuestCondition[conditionindex];
}

// 0.96.40 (0x0043D230). To complete: the character must have the items of each type 1 step.
// Unlike S5.4, does not return 0xFF when no step applies to the class.
BYTE CQuestInfo::QuestClearConditionCheck(LPOBJECTSTRUCT lpObj, int QuestIndex)
{
	LPQUEST_INFO lpQuestInfo = GetQuestInfo(QuestIndex);

	if( !lpQuestInfo )
		return 0xFF;

	int subquestcount = lpQuestInfo->QuestSubInfoCount;
	LPQUEST_SUB_INFO lpSubInfo;

	BOOL bAnySubquest = FALSE;	// SECURITY FIX N22 (2026-12-03)

	for( int subquest = 0; subquest < subquestcount; subquest++ )
	{
		lpSubInfo = GetSubquestInfo(lpObj, lpQuestInfo, subquest);
		if( lpSubInfo ) bAnySubquest = TRUE;

		if( lpSubInfo && lpSubInfo->QuestType == 1 )
		{
			int itemcount = gObjGetItemCountInInventory(lpObj->m_Index, lpSubInfo->NeedType, lpSubInfo->NeedSubType);

			if( itemcount < lpSubInfo->NeedNumber )
			{
				return 1;
			}
		}
	}

	// SECURITY FIX N22 (2026-12-03): no step of this quest is for the character's class: nothing to complete (before, it passed with no condition and the quest was marked done, unlocking the next ones).
	if( bAnySubquest == FALSE )
		return 0xFF;

	return 0;
}

// 0.96.40 (0x0043D320). To accept: the general conditions (Index -1) and those linked to the step
// (LinkConditionIndex). Returns the StartContext of the first that fails. Unlike S5.4, does not
// return 0xFF when no step applies to the class.
BYTE CQuestInfo::QuestRunConditionCheck(LPOBJECTSTRUCT lpObj, int QuestIndex)
{
	LPQUEST_INFO lpQuestInfo = GetQuestInfo(QuestIndex);

	if( !lpQuestInfo )
		return 0xFF;

	int subquestcount = lpQuestInfo->QuestSubInfoCount;
	int concount = lpQuestInfo->QuestConditionCount;
	LPQUEST_SUB_INFO lpSubInfo;
	LPQUEST_CONDITION lpCondition;

	BOOL bAnySubquest = FALSE;	// SECURITY FIX N22 (2026-12-03)

	for( int subquest = 0; subquest < subquestcount; subquest++ )
	{
		lpSubInfo = GetSubquestInfo(lpObj, lpQuestInfo, subquest);
		if( lpSubInfo ) bAnySubquest = TRUE;

		if( lpSubInfo )
		{
			for( int condition = 0; condition < concount; condition++ )
			{
				lpCondition = GetQuestCondition(lpQuestInfo, condition);

				if( lpCondition && lpCondition->Index == -1 )
				{
					if( !CompareCondition(lpObj, lpCondition) )
					{
						return (BYTE)lpCondition->StartContext;
					}
				}
				else if( lpCondition && lpCondition->Index == lpSubInfo->LinkConditionIndex )
				{
					if( !CompareCondition(lpObj, lpCondition) )
					{
						return (BYTE)lpCondition->StartContext;
					}
				}
			}
		}
	}

	// SECURITY FIX N22 (2026-12-03): no step for this class: the quest cannot be accepted.
	if( bAnySubquest == FALSE )
		return 0xFF;

	return 0;
}

// 0.96.40 (0x0043D480). Previous quest completed, level range and zen. Without S5.4's ReqStr.
BOOL CQuestInfo::CompareCondition(LPOBJECTSTRUCT lpObj, LPQUEST_CONDITION lpCondition)
{
	if( lpCondition->NeedQuestIndex != -1 )
	{
		if( GetQuestState(lpObj, lpCondition->NeedQuestIndex) != QS_CLEAR )
			return FALSE;
	}

	if( lpCondition->MinLevel != 0 )
	{
		if( lpCondition->MinLevel > lpObj->Level )
			return FALSE;
	}

	if( lpCondition->MaxLevel != 0 )
	{
		if( lpCondition->MaxLevel < lpObj->Level )
			return FALSE;
	}

	if( lpCondition->NeedZen > lpObj->Money )
		return FALSE;

	return TRUE;
}

// 0.96.40 (0x0043D540). Quest NPC (QuestStartType 2, QuestStartSubType = NPC class): sends
// the quest state and opens the window. If there is more than one quest on the NPC, moves to the next
// while the previous one is completed. Without the QuestMonsterKillInfoSend of S5.4.
BOOL CQuestInfo::NpcTalk(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj)
{
	int questcount = GetQeustCount();
	int	foundquest = 0;
	LPQUEST_INFO lpQuestInfo;

	int queststate = -1;
	int questindex = -1;

	for( int i = 0; i < MAX_QUEST; i++ )
	{
		lpQuestInfo = GetQuestInfo(i);
		if( !lpQuestInfo )
			continue;

		if( lpQuestInfo->QuestStartType == 2 )
		{
			if( lpNpc->Class == lpQuestInfo->QuestStartSubType )
			{
				if( queststate == -1 )
				{
					questindex = lpQuestInfo->QuestIndex;
					queststate = GetQuestState(lpObj, lpQuestInfo->QuestIndex);
				}
				else if( queststate == QS_CLEAR )
				{
					questindex = lpQuestInfo->QuestIndex;
					queststate = GetQuestState(lpObj, lpQuestInfo->QuestIndex);
				}
			}
		}

		foundquest++;
		if( foundquest == questcount )
			break;
	}

	if( queststate != -1 )
	{
		GCSendQuestInfo(lpObj->m_Index, questindex);

		lpObj->m_IfState.type   = 10;	// I_QUEST (0x0043D646: OR CL,0xA0)
		lpObj->m_IfState.state  = 0;
		lpObj->m_IfState.use    = 1;

		return TRUE;
	}

	return FALSE;
}

// 0x0043D6F0. Quest item dropped by the monster, for whoever dealt the most damage: only outside a party,
// with the quest accepted (state 1), monster in the step's level range and while the character does not
// have the requested quantity. Returns TRUE if dropped.
BOOL CQuestInfo::MonsterItemDrop(LPOBJECTSTRUCT lpObj)
{
	int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
	if( MaxHitUser == -1 )
		return FALSE;

	int partycount = gParty.GetPartyCount(gObj[MaxHitUser].PartyNumber);
	if( partycount > 0 )
		return FALSE;

	LPOBJECTSTRUCT lpTarget = &gObj[MaxHitUser];

	int questcount = GetQeustCount();
	int	foundquest = 0;

	LPQUEST_INFO		lpQuestInfo;
	LPQUEST_SUB_INFO	lpSubInfo;

	int type, level, x, y;
	float dur=0;
	int Option1 = 0;
	int Option2 = 0;
	int Option3 = 0;

	for( int i = 0; i < MAX_QUEST; i++ )
	{
		lpQuestInfo = GetQuestInfo(i);
		if( !lpQuestInfo )
			continue;

		for( int j = 0; j < lpQuestInfo->QuestSubInfoCount; j++ )
		{
			lpSubInfo = GetSubquestInfo(lpTarget, lpQuestInfo, j);
			if( !lpSubInfo ) continue;
			if( lpSubInfo->QuestType != 1 ) continue;

			if( lpObj->Level >= lpSubInfo->NeedTargetMinLevel &&
				lpObj->Level <= lpSubInfo->NeedTargetMaxLevel )
			{
				if( GetQuestState(lpTarget, lpQuestInfo->QuestIndex) == 1 )
				{
					if( rand()%1000 < lpSubInfo->NeedDropRate )
					{
						int itemcount = gObjGetItemCountInInventory(MaxHitUser, lpSubInfo->NeedType, lpSubInfo->NeedSubType);
						if( itemcount >= lpSubInfo->NeedNumber )
							continue;

						dur  = 0;
						x    = lpObj->X;
						y    = lpObj->Y;
						level= 0;
						type = ItemGetNumberMake(lpSubInfo->NeedType, lpSubInfo->NeedSubType);
						ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);

						LogAddTD("[Quest] Quest Item Drop [%s]: [%s][%s] (%s) (%d,%d)",
								 lpObj->Name, lpTarget->AccountID, lpTarget->Name,
								 lpQuestInfo->Name, lpSubInfo->NeedType, lpSubInfo->NeedSubType);
						return TRUE;
					}
				}
			}
		}

		foundquest++;
		if( foundquest == questcount )
			break;
	}
	return FALSE;
}

// 0.96.40 (0x0043DA30). Deducts the zen of all conditions, for each step that applies to the
// class (without the Index/LinkConditionIndex filter of S5.4's MODIFY_QUEST_SYSTEM_20070525).
BOOL CQuestInfo::QuestAccept(LPOBJECTSTRUCT lpObj, int QuestIndex)
{
	LPQUEST_INFO lpQuestInfo = GetQuestInfo(QuestIndex);

	if( !lpQuestInfo )
		return 0xFF;

	int subquestcount = lpQuestInfo->QuestSubInfoCount;
	int concount = lpQuestInfo->QuestConditionCount;
	LPQUEST_SUB_INFO lpSubInfo;
	LPQUEST_CONDITION lpCondition;

	int NeedZen = 0;

	for( int subquest = 0; subquest < subquestcount; subquest++ )
	{
		lpSubInfo = GetSubquestInfo(lpObj, lpQuestInfo, subquest);

		if( lpSubInfo )
		{
			for( int condition = 0; condition < concount; condition++ )
			{
				lpCondition = GetQuestCondition(lpQuestInfo, condition);
				NeedZen += lpCondition->NeedZen;
			}
		}
	}

	lpObj->Money -= NeedZen;
	GCMoneySend(lpObj->m_Index, lpObj->Money);
	return TRUE;
}

// 0.96.40 (0x0043DB70). Reward for each step that applies to the class: points (QRT_STATUP) or
// 2nd class with points (QRT_CHANGEUP); then removes the quest items. The logs go through LogAdd
// (0x04BEAD9C), not through the LogAddTD of S5.4.
BOOL CQuestInfo::QuestClear(LPOBJECTSTRUCT lpObj, int QuestIndex)
{
	LPQUEST_INFO lpQuestInfo = GetQuestInfo(QuestIndex);

	if( !lpQuestInfo )
		return 0xFF;

	int subquestcount = lpQuestInfo->QuestSubInfoCount;
	LPQUEST_SUB_INFO lpSubInfo;

	for( int subquest = 0; subquest < subquestcount; subquest++ )
	{
		lpSubInfo = GetSubquestInfo(lpObj, lpQuestInfo, subquest);

		if( lpSubInfo )
		{
			if( lpSubInfo->RewardType == QRT_CHANGEUP )
			{
				lpObj->LevelUpPoint += lpSubInfo->RewardCount;

				GCSendQuestPrize(lpObj->m_Index, QRT_STATUP, (BYTE)lpSubInfo->RewardCount);

				lpObj->ChangeUP = 1;
				lpObj->DbClass |= 0x01;

				gObjMakePreviewCharSet(lpObj->m_Index);

				BYTE Class = ((lpObj->Class<<5)&0xE0);
				Class |= (lpObj->ChangeUP<<4)&0x10;
				GCSendQuestPrize(lpObj->m_Index, QRT_CHANGEUP, Class);

				LogAdd("[Quest] Quest Clear (%s) : [%s][%s] Stat(%d,%d), ChangeUp",
					   lpQuestInfo->Name, lpObj->AccountID, lpObj->Name,
					   lpObj->LevelUpPoint, lpSubInfo->RewardCount);
			}
			else if( lpSubInfo->RewardType == QRT_STATUP )
			{
				lpObj->LevelUpPoint += lpSubInfo->RewardCount;
				GCSendQuestPrize(lpObj->m_Index, QRT_STATUP, (BYTE)lpSubInfo->RewardCount);

				LogAdd("[Quest] Quest Clear (%s) : [%s][%s] Stat(%d,%d)",
					   lpQuestInfo->Name, lpObj->AccountID, lpObj->Name,
					   lpObj->LevelUpPoint, lpSubInfo->RewardCount);
			}

			if( lpSubInfo->QuestType == 1 )
			{
				gObjDelteItemCountInInventory(lpObj->m_Index, lpSubInfo->NeedType,
											  lpSubInfo->NeedSubType, lpSubInfo->NeedNumber);
			}
		}
	}

	return TRUE;
}

// 0x005130BC: state name in the QuestInfoSave log.
char sQuestString[4][50] =
{
	"None", "Accept", "Clear", "None"
};

// 0.96.40 (0x0043DE10). Log only: the state of each loaded quest, when the character is saved
// (GJSetCharacterInfo).
void CQuestInfo::QuestInfoSave(LPOBJECTSTRUCT lpObj)
{
	int questcount = GetQeustCount();
	int	foundquest = 0;

	LPQUEST_INFO lpQuestInfo;

	for( int i = 0; i < MAX_QUEST; i++ )
	{
		lpQuestInfo = GetQuestInfo(i);
		if( !lpQuestInfo )
			continue;

		LogAddTD("[Quest] QuestSave [%s][%s] index(%d) name(%s) state(%s)",
				 lpObj->AccountID, lpObj->Name,
				 i, lpQuestInfo->Name, sQuestString[GetQuestState(lpObj, i)]);

		foundquest++;
		if( foundquest == questcount )
			break;
	}
}
