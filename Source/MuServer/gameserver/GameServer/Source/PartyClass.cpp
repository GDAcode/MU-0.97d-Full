// PartyClass.cpp: implementation of the PartyClass class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "..\\Include\\ProDef.h"
#include "..\\Common\\Winutil.h"
#include "user.h"
#include "Protocol.h"
#include "PartyClass.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

PartyClass::PartyClass()
{

}

PartyClass::~PartyClass()
{
	
}


// 파티에 접근 가능한지 체크해본다.
BOOL PartyClass::IsParty(int party_number)
{
	if( party_number < 0 || 
		party_number > MAX_PARTY ) return FALSE;
	
	if( m_PartyS[party_number].Count == 0 )	// 파티가 없는거라면??
		return FALSE;

	return TRUE;
}

// 파티의 리더가 맞는지 검사한다.
BOOL PartyClass::Isleader(int party_number, int usernumber, int dbnumber)
{
	if( IsParty(party_number) == FALSE ) return FALSE;

	if( (m_PartyS[party_number].Number[0] == usernumber) &&
		(m_PartyS[party_number]. DbNumber[0] == dbnumber) )
	{
		return TRUE;
	}
	return FALSE;
}

// 파티의 인원수를 리턴한다.
int PartyClass::GetCount(int party_number)
{
	if( IsParty(party_number) == FALSE )
		return 0;

	return m_PartyS[party_number].Count;
}

BOOL PartyClass::GetIndexUser(int party_number, int index, int & usernumber, int & dbnumber)
{
	if( IsParty(party_number) == FALSE ) return FALSE;
	if( index < 0 || index > MAX_PARTYUSER-1 ) return FALSE;

	usernumber = m_PartyS[party_number].Number[index];
	dbnumber   = m_PartyS[party_number].DbNumber[index];

	return TRUE;
}

int PartyClass::GetIndex(int party_number, int usernumber, int dbnumber)
{
	if( IsParty(party_number) == FALSE ) return FALSE;
	
	for( int n=0; n<MAX_PARTYUSER; n++)
	{
		if( m_PartyS[party_number].Number[n] == usernumber ||
			m_PartyS[party_number].DbNumber[n] == dbnumber )
		{
			return n;
		}
	}	
	return -1;
}



/*BOOL PartyClass::GetIndexUser(int party_number, int index, int & usernumber, int & dbnumber)
{
	if( IsParty(party_number) == FALSE ) return FALSE;
	if( index < 0 || index > MAX_PARTYUSER-1 ) return FALSE;

	usernumber = m_PartyS[party_number].Number[index];
	dbnumber   = m_PartyS[party_number].DbNumber[index];
}*/

// 파티를 생성한다.
int PartyClass::Create(int usernumber, int dbnumber, int level)	// 0x004500A0
{
	int n=m_PartyCount;
	int loopcount=0;

	while(1)
	{
		if( m_PartyS[n].Count == 0 )
		{
			m_PartyS[n].Count = 1;
			m_PartyS[n].Number[0] = usernumber;
			m_PartyS[n].DbNumber[0] = dbnumber;
			for( int i=1; i<MAX_PARTYUSER; i++)
			{
				m_PartyS[n].DbNumber[i] = -1;
				m_PartyS[n].Number[i]   = -1;
			}
			m_PartyCount++;
			m_PartyS[n].m_MaxLevel = 0;
			m_PartyS[n].m_MinLevel = 0;	// 0.96.40 (0x00450180): also zeroes the minimum
			SetLevel(n, level);
			if( m_PartyCount > MAX_PARTY-1 ) m_PartyCount = 0;
			return n;
		}
		n++;
		if( n > MAX_PARTY-1 ) n = 0;
		loopcount++;
		if( loopcount > MAX_PARTY-1 ) break;
	}

	return -1;
}

BOOL PartyClass::SetLevel(int party_number, int level)	// 0x00450250
{
	if(m_PartyS[party_number].m_MaxLevel < level )
		m_PartyS[party_number].m_MaxLevel = level;

	if( m_PartyS[party_number].m_MinLevel == 0 )
		m_PartyS[party_number].m_MinLevel = level;

	if(m_PartyS[party_number].m_MinLevel > level )
		m_PartyS[party_number].m_MinLevel = level;

	// 0.96.40 (0x00450250): without the 0.78.02 LogAdd for maximum and minimum level
	return TRUE;
}


BOOL  PartyClass::GetLevel(int party_number, int & maxlevel, int & minlevel )
{
	if( IsParty(party_number) == FALSE ) return 0;

	maxlevel = m_PartyS[party_number].m_MaxLevel;
	minlevel = m_PartyS[party_number].m_MinLevel;
	return TRUE;
}

BOOL PartyClass::Destroy(int party_number)
{
	if( IsParty(party_number) == FALSE ) return FALSE;

	/*if( usernumber == m_PartyS[party_number].Number[0] &&
		dbnumber   == m_PartyS[party_number].DbNumber[0] )
	{
	*/
		m_PartyS[party_number].Count = 0;
		m_PartyS[party_number].Number[0] = -1;
		m_PartyS[party_number].DbNumber[0] = -1;
		m_PartyCount--;
//		return TRUE;
//	}
	return FALSE;
}

// 파티에 사용자를 추가한다.
int PartyClass::Add(int party_number, int usernumber, int dbnumber, int level)
{
	int i;
	if( IsParty(party_number) == FALSE ) return -1;

	// 파티가 꽉찼다면 
	if( m_PartyS[party_number].Count >= MAX_PARTY ) 
		return -1;


	// 같은 캐릭터가 있는지..
	for( i=0; i<MAX_PARTYUSER; i++)
	{
		if( m_PartyS[party_number].Number[i] >= 0 )
		{
			if( m_PartyS[party_number].Number[i] == usernumber &&
				m_PartyS[party_number].DbNumber[i] == dbnumber )
			{
				return -2;
			}
		}
	}
	for( i=0; i<MAX_PARTYUSER; i++)
	{
		if( m_PartyS[party_number].Number[i] == -1 )
		{
			m_PartyS[party_number].Number[i]   = usernumber;
			m_PartyS[party_number].DbNumber[i] = dbnumber;
			m_PartyS[party_number].Count++;
			SetLevel(party_number, level);
			return i;
		}
	}
	return -1;
}

// 파티에서 사용자를 삭제한다.
int PartyClass::Delete(int party_number, int usernumber, int dbnumber)
{
	if( IsParty(party_number) == FALSE ) return -1;

	for( int i=0; i<MAX_PARTYUSER; i++)
	{
		if( m_PartyS[party_number].Number[i] == usernumber && 
			m_PartyS[party_number].DbNumber[i] == dbnumber )
		{
			m_PartyS[party_number].Number[i] = -1;
			m_PartyS[party_number].Count--;
			return i;
		}
	}
	
	return -1;
}

// 파티에서 사용자를 삭제한다.
void PartyClass::Delete(int party_number, int index)
{
	if( IsParty(party_number) == FALSE ) return;
	if( index < 0 || index > MAX_PARTYUSER-1 ) return;

	if( m_PartyS[party_number].Number[index] >= 0 )
	{
		m_PartyS[party_number].Number[index] = -1;
		m_PartyS[party_number].Count--;
	}
}

int PartyClass::GetPartyCount(int party_number)
{
	if( IsParty(party_number) == FALSE ) return -1;

	return m_PartyS[party_number].Count;
}

void PartyClass::Paint(int party_number)	// 0x00450790
{
	// 0.96.40 (0x0045079C): jumps straight to the epilogue; the body below is dead
	return;

	if( IsParty(party_number) == FALSE ) return;
	int usern=0;
	
	wsprintf(m_szTempPaint, "PartyMember(%d) :",m_PartyS[party_number].Count);

	for( int i=0; i<MAX_PARTYUSER; i++)
	{
		if( m_PartyS[party_number].Number[i] && m_PartyS[party_number].DbNumber[i] )
		{
			usern = m_PartyS[party_number].Number[i];
			strcat(m_szTempPaint,"[");
			strcat(m_szTempPaint, gObj[usern].Name);
			strcat(m_szTempPaint,"] ");
		}
	}
	LogAddTD(m_szTempPaint);
}

// 0.96.40: [0x44] sends each member the life of everyone (called by gObjSecondProc, 0x00473907).
// As in the binary: tests Number and DbNumber != 0 (not >= 0), does not check the connection and does not remove
// from the party whoever dropped.
void PartyClass::PartyMemberLifeSend(int party_number)	// 0x00450950
{
	if( IsParty(party_number) == FALSE ) return;

	PMSG_DEFAULT_COUNT	pCount;
	PMSG_PARTYLIFEALL	pList;
	int usern;
	BYTE sendbuf[512];
	int lOfs = 0;
	int tlife = 0;
	int i;

	PHeadSetB((LPBYTE)&pCount, 0x44, sizeof(pCount));
	pCount.Count = m_PartyS[party_number].Count;
	lOfs += sizeof(pCount);

	for( i=0; i<MAX_PARTYUSER; i++)
	{
		if( m_PartyS[party_number].Number[i] && m_PartyS[party_number].DbNumber[i] )
		{
			usern = m_PartyS[party_number].Number[i];
			if( usern >= 0 )
			{
				pList.Number = (i<<4)&0xF0;
				// Life / ((AddLife + MaxLife) / 10.0f), truncado, em BYTE e no nibble baixo
				tlife = ((BYTE)(int)(gObj[usern].Life/((gObj[usern].AddLife+gObj[usern].MaxLife)/10.0f)))&0x0F;
				pList.Number |= tlife;
				memcpy(sendbuf+lOfs, (char*)&pList, 1);
				lOfs += 1;
			}
		}
	}
	pCount.h.size = lOfs;
	memcpy(sendbuf, (char*)&pCount, sizeof(pCount));

	for( i=0; i<MAX_PARTYUSER; i++)
	{
		usern = m_PartyS[party_number].Number[i];
		if( usern >= 0 )
		{
			DataSend(usern, sendbuf, lOfs);
		}
	}
}