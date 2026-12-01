// CLoginCount.cpp: counter of in-game characters by billing type (0.96.40, T27).
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "CLoginCount.h"

CLoginCount	gLCount[MAX_LOGIN_COUNT];	// 0x062D36E0

CLoginCount::CLoginCount()
{
	Init();
}

CLoginCount::~CLoginCount()
{
}

void CLoginCount::Init()
{
	m_count = 0;
}

void CLoginCount::Add()
{
	m_count++;
}

void CLoginCount::Delete()
{
	m_count--;
}

int CLoginCount::Get()
{
	return m_count;
}
