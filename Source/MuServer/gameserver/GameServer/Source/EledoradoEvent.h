// EledoradoEvent.h: interface for the CEledoradoEvent class.
//
// 0.96.40: Eledorado event (golden monsters). Global object gEledoradoEvent at 0x04B9DBC0,
// 0x4C bytes, vtable 0x0050B0A8 (only the virtual destructor). Without the S5.4 renewal monsters
// (ADD_GOLDEN_EVENT_RENEWAL_20090311) and without m_bMenualStart (EVENT_MANAGEMENT_20040711).
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_ELEDORADOEVENT_H__B4B4C46B_2260_4EB7_B899_D54AE29314DC__INCLUDED_)
#define AFX_ELEDORADOEVENT_H__B4B4C46B_2260_4EB7_B899_D54AE29314DC__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <stddef.h>

class CEledoradoEvent
{
	// public (in S5.4 only m_BossGoldDerconMapNumber is) for the layout static_asserts below
public:
	BOOL    EventState;							// +0x04

	DWORD	GoldGoblenEventStartTime;			// +0x08
	DWORD	TitanEventStartTime;				// +0x0C
	DWORD	GoldDerconEventStartTime;			// +0x10
	DWORD	DevilLizardKingEventStartTime;		// +0x14
	DWORD	KanturEventStartTime;				// +0x18

	int		m_BossTitanMapNumber;				// +0x1C
	int		m_BossTitanMapX;					// +0x20
	int		m_BossTitanMapY;					// +0x24

	int		m_BossDevilLizardKingMapNumber;		// +0x28
	int		m_BossDevilLizardKingMapX;			// +0x2C
	int		m_BossDevilLizardKingMapY;			// +0x30

	int		m_BossKanturMapNumber;				// +0x34
	int		m_BossKanturMapX;					// +0x38
	int		m_BossKanturMapY;					// +0x3C

public:
	CEledoradoEvent();							// 0x00434DD0
	virtual ~CEledoradoEvent();					// 0x00434EB0

	void	Init();								// 0x00434EE0
	void	SetEventState(BOOL State);			// 0x00434F00

	void	Run();								// 0x00434F30

	void	RegenGoldGoblen();					// 0x00435130
	void	RegenTitan();						// 0x004353D0
	void	RegenGoldDercon();					// 0x004358A0
	void	RegenDevilLizardKing();				// 0x00435CF0
	void    RegenKantur();						// 0x004361C0

	void	CheckGoldDercon(int MapNumber);		// 0x004366E0

public:

	int		m_BossGoldDerconMapNumber[3];		// +0x40 (0x04B9DC00)
};

// 0.96.40: layout checked against the accesses in the constructor, Run, the regens and CheckGoldDercon.
static_assert(offsetof(CEledoradoEvent, EventState) == 0x04, "CEledoradoEvent::EventState");
static_assert(offsetof(CEledoradoEvent, GoldGoblenEventStartTime) == 0x08, "CEledoradoEvent::GoldGoblenEventStartTime");
static_assert(offsetof(CEledoradoEvent, KanturEventStartTime) == 0x18, "CEledoradoEvent::KanturEventStartTime");
static_assert(offsetof(CEledoradoEvent, m_BossTitanMapNumber) == 0x1C, "CEledoradoEvent::m_BossTitanMapNumber");
static_assert(offsetof(CEledoradoEvent, m_BossDevilLizardKingMapNumber) == 0x28, "CEledoradoEvent::m_BossDevilLizardKingMapNumber");
static_assert(offsetof(CEledoradoEvent, m_BossKanturMapNumber) == 0x34, "CEledoradoEvent::m_BossKanturMapNumber");
static_assert(offsetof(CEledoradoEvent, m_BossGoldDerconMapNumber) == 0x40, "CEledoradoEvent::m_BossGoldDerconMapNumber");
static_assert(sizeof(CEledoradoEvent) == 0x4C, "CEledoradoEvent: 0x4C bytes no 0.96.40");

extern CEledoradoEvent gEledoradoEvent;		// 0x04B9DBC0

#endif // !defined(AFX_ELEDORADOEVENT_H__B4B4C46B_2260_4EB7_B899_D54AE29314DC__INCLUDED_)
