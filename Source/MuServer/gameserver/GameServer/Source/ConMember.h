// ConMember.h: interface for the CConMember class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_CONMEMBER_H__69F6AFDF_3B57_4270_85A5_C2923B65C76F__INCLUDED_)
#define AFX_CONMEMBER_H__69F6AFDF_3B57_4270_85A5_C2923B65C76F__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAX_CONNECTMEMBER		60

class CConMember  
{
public:
	CConMember();
	virtual ~CConMember();

	char szAccount[MAX_CONNECTMEMBER][MAX_IDSTRING+1];


	void Init();
	BOOL IsMember(char *AccountID);
	void Load(char *filename);



};


extern CConMember	ConMember;

#endif // !defined(AFX_CONMEMBER_H__69F6AFDF_3B57_4270_85A5_C2923B65C76F__INCLUDED_)
