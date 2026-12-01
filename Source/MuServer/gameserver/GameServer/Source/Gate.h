// Gate.h: interface for the CGate class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_GATE_H__3802B257_1BDE_48D3_88E9_C0FA94F5B4AC__INCLUDED_)
#define AFX_GATE_H__3802B257_1BDE_48D3_88E9_C0FA94F5B4AC__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAX_GATE	256

class CGate  
{

public:
	
	//------------------------------------------------------------------------
	BYTE m_This[MAX_GATE];			// 자신 번호
	BYTE m_Flag[MAX_GATE];			// flag : 0 : 들어갈수만 있는곳, 1 : 나갈수만 있는곳, 2 : 들어가고 나가고 모두 가능
	BYTE m_MapNumber[MAX_GATE];		// 맵 번호
	BYTE m_Sx[MAX_GATE];			// 시작 X 좌표
	BYTE m_Sy[MAX_GATE];			// 시작 Y 좌표
	BYTE m_Ex[MAX_GATE];			// 끝   X 좌표
	BYTE m_Ey[MAX_GATE];			// 끝   Y 좌표
	BYTE m_TargetGate[MAX_GATE];	// 이동하려는 gate number
	BYTE m_Dir[MAX_GATE];
	BYTE m_Level[MAX_GATE];			// 레벨 제한
	
	//------------------------------------------------------------------------
	CGate();
	virtual ~CGate();
	void Init();
	void Load(char *filename="..\\data\\gate.txt");
	BOOL IsGate(int GateNumber);
	int  GetGate(int mgt, short &x, short &y, BYTE & MapNumber, BYTE & dir, short & Level);
	int  GetLevel(int GateNumber);
	BOOL CheckGateLevel(int aIndex, int GateNumber);
};


// 0.96.40: same as 0.78.02 (Load 0x00490D80, Init 0x00490D20). gGateC is at 0x07300E18 and the
// Gate.cpp tokenizer globals start at 0x0730181C: 0xA04 bytes.
static_assert(sizeof(CGate) == 0xA04, "CGate: 0xA04 bytes no 0.96.40");

extern CGate	gGateC;


#endif // !defined(AFX_GATE_H__3802B257_1BDE_48D3_88E9_C0FA94F5B4AC__INCLUDED_)
