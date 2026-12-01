// QuestInfo.h: interface for the CQuestInfo class.
//
// 0.96.40 (T18): layout and reader of Quest(kor).txt. The rest of the class (quest state on the
// character, NPC, drop, reward) belongs to T49. S5.4 names, without SECOND_QUEST (the binary does not
// have ItemLevel nor ReqStr).
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_QUESTINFO_H__03AD8F22_587B_40B0_9861_69BA091B280F__INCLUDED_)
#define AFX_QUESTINFO_H__03AD8F22_587B_40B0_9861_69BA091B280F__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAX_QUEST				200		// Init (0x0043BE30): 200 * 0x3B8 = 0x2E7C0
#define MAX_QUEST_SUBINFO		10		// 0x40 each, from +0x44 to +0x2C4 of QUEST_INFO
#define MAX_QUEST_CONDITION		10		// 0x18 each, from +0x2C8 to +0x3B8

// Quest state on the character (2 bits per quest in m_Quest)
#define QS_NONE					0
#define QS_ACCEPT				1
#define QS_CLEAR				2
#define QS_NOTHING				3

// Step reward type (QUEST_SUB_INFO::RewardType)
#define QRT_STATUP				200		// QuestClear (0x0043DCDA): CMP [ECX+0x1C],0xC8
#define QRT_CHANGEUP			201		// QuestClear (0x0043DBF2): CMP [ECX+0x1C],0xC9

// Condition to take the quest
typedef struct
{
	int		Index;					// +0x00 -1 applies to all
	int		NeedQuestIndex;			// +0x04 quest que precisa estar feita (-1 se nenhuma)
	int		MinLevel;				// +0x08
	int		MaxLevel;				// +0x0C
	int		NeedZen;				// +0x10
	int		StartContext;			// +0x14 text shown if the condition fails
}QUEST_CONDITION,* LPQUEST_CONDITION;

// Etapa da quest
typedef struct
{
	int		QuestType;				// +0x00 1: item
	int		NeedType;				// +0x04 item type
	int		NeedSubType;			// +0x08 item index
	int		NeedNumber;				// +0x0C
	int		NeedTargetMinLevel;		// +0x10
	int		NeedTargetMaxLevel;		// +0x14
	int		NeedDropRate;			// +0x18
	int		RewardType;				// +0x1C
	int		RewardSubType;			// +0x20
	int		RewardCount;			// +0x24
	int		LinkConditionIndex;		// +0x28
	int		ContextBeforeReg;		// +0x2C
	int		ContextAfterReg;		// +0x30
	int		ContextCompleteQuest;	// +0x34
	int		ContextQuestClear;		// +0x38
	BYTE	RequireClass[MAX_CLASSTYPE];	// +0x3C
}QUEST_SUB_INFO,* LPQUEST_SUB_INFO;

typedef struct
{
	char	Name[50];				// +0x000
	int		QuestIndex;				// +0x034 -1: empty
	int		QuestStartType;			// +0x038
	int		QuestStartSubType;		// +0x03C

	int		QuestSubInfoCount;		// +0x040
	QUEST_SUB_INFO	QuestSubInfo[MAX_QUEST_SUBINFO];		// +0x044

	int		QuestConditionCount;	// +0x2C4
	QUEST_CONDITION	QuestCondition[MAX_QUEST_CONDITION];	// +0x2C8
}QUEST_INFO, * LPQUEST_INFO;

class CQuestInfo
{
	int				m_QuestCount;				// +0x04

	QUEST_INFO		QuestInfo[MAX_QUEST];		// +0x08

public:
	CQuestInfo();
	virtual ~CQuestInfo();

	void	Init();

	int		GetQeustCount(){return m_QuestCount;}

	BOOL	LoadQuestInfo(char* filename);

	void	InitQuestItem();

	LPQUEST_INFO		GetQuestInfo(int QuestIndex);
	LPQUEST_SUB_INFO	GetSubquestInfo(LPOBJECTSTRUCT lpObj, LPQUEST_INFO lpQuestInfo, int subquestindex);

	int		GetQuestState(LPOBJECTSTRUCT lpObj, int QuestIndex);
	BYTE	GetQuestStateBYTE(LPOBJECTSTRUCT lpObj, int QuestIndex);
	BYTE	SetQuestState(LPOBJECTSTRUCT lpObj, int QuestIndex, int State);

	LPQUEST_CONDITION	GetQuestCondition(LPQUEST_INFO lpQuestInfo, int conditionindex);

	BYTE	QuestClearConditionCheck(LPOBJECTSTRUCT lpObj, int QuestIndex);
	BYTE	QuestRunConditionCheck(LPOBJECTSTRUCT lpObj, int QuestIndex);
	BOOL	CompareCondition(LPOBJECTSTRUCT lpObj, LPQUEST_CONDITION lpCondition);

	BOOL	NpcTalk(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);

	BOOL	MonsterItemDrop(LPOBJECTSTRUCT lpObj);

	BOOL	QuestAccept(LPOBJECTSTRUCT lpObj, int QuestIndex);
	BOOL	QuestClear(LPOBJECTSTRUCT lpObj, int QuestIndex);

	void	QuestInfoSave(LPOBJECTSTRUCT lpObj);
};

extern CQuestInfo	g_QuestInfo;	// 0x04BA41F0

#endif // !defined(AFX_QUESTINFO_H__03AD8F22_587B_40B0_9861_69BA091B280F__INCLUDED_)
