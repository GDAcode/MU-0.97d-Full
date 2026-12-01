// DevilSquare.cpp: implementation of the CDevilSquare class.
//
// 0.96.40: T17 brought the DevilSquare.dat reader; T46, the event. S5.4 body (path
// FOR_BLOODCASTLE, without DEVILSQUARE_EXTEND_20050221), checked function by function against the binary:
// four squares, fixed map 9 and its own thread.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include <time.h>
#include <process.h>
#include "..\\Include\\ReadScript.h"
#include "DevilSquare.h"

#include "GameServer.h"
#include "Gamemain.h"
#include "wsJoinServerCli.h"
#include "MonsterSetBase.h"
#include "gObjMonster.h"
#include "PartyClass.h"
#include "MapClass.h"

extern wsJoinServerCli	wsRServerCli;		//  랭킹서버
extern PartyClass		gParty;
extern CMonsterSetBase	gMSetBase;

CDevilSquare			g_DevilSquare;

// 0.96.40: whoever is in Blood Castle (maps 11 to 16) does not get the Devil Square notices.
#define CHECK_BLOODCASTLE(C_VALUE)		((C_VALUE) < 11 ? FALSE : (C_VALUE) > 16 ? FALSE : TRUE)

UINT WINAPI	DevilSquareThreadFunc(void* p)
{
	CDevilSquare* pDevilSquare = (CDevilSquare*)p;
	return pDevilSquare->Run();
}

// 0x0042E3A0: sends to the Ranking Server, reconnecting first if the connection dropped.
void DataSendRank(char* pMsg, int size)
{
	if( !IsDevilSquareEventConnected && !DevilSquareEventConnect )
	{
		wsRServerCli.Close();
		wsRServerCli.CreateSocket(ghWnd);
		if( GMRankingServerConnect(gDevilSquareEventServerIp, WM_ASS_RANKINGCLIMSG) == FALSE )
		{
			IsDevilSquareEventConnected = 0;
			LogAddTD("Can not connect Ranking Server");
			return;
		}
		IsDevilSquareEventConnected = 1;
	}

	if( !DevilSquareEventConnect && IsDevilSquareEventConnected )
		wsRServerCli.DataSend(pMsg, size);
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

// 0x0042E460
CDevilSquare::CDevilSquare()
{
	static_assert(sizeof(CDevilSquare) == 0x1000, "CDevilSquare: 0x1000 bytes no 0.96.40");
	static_assert(offsetof(CDevilSquare, m_eState) == 0x04, "CDevilSquare::m_eState");
	static_assert(offsetof(CDevilSquare, m_hThread) == 0x20, "CDevilSquare::m_hThread");
	static_assert(offsetof(CDevilSquare, m_iCloseTime) == 0x24, "CDevilSquare::m_iCloseTime");
	static_assert(offsetof(CDevilSquare, m_iOpenTime) == 0x28, "CDevilSquare::m_iOpenTime");
	static_assert(offsetof(CDevilSquare, m_iPlaytime) == 0x2C, "CDevilSquare::m_iPlaytime");
	static_assert(offsetof(CDevilSquare, m_DevilSquareGround) == 0x30, "CDevilSquare::m_DevilSquareGround");
	static_assert(offsetof(CDevilSquare, m_BonusScoreTable) == 0xFC0, "CDevilSquare::m_BonusScoreTable");

	m_bQuit = FALSE;
	m_iCloseTime = 2;
	m_iOpenTime = 2;
	m_iPlaytime = 10;

	m_BonusScoreTable[CLASS_WIZARD][0] = 0;
	m_BonusScoreTable[CLASS_WIZARD][1] = 0;
	m_BonusScoreTable[CLASS_WIZARD][2] = 0;
	m_BonusScoreTable[CLASS_WIZARD][3] = 170;

	m_BonusScoreTable[CLASS_KNIGHT][0] = 20;
	m_BonusScoreTable[CLASS_KNIGHT][1] = 90;
	m_BonusScoreTable[CLASS_KNIGHT][2] = 120;
	m_BonusScoreTable[CLASS_KNIGHT][3] = 400;

	m_BonusScoreTable[CLASS_ELF][0] = 10;
	m_BonusScoreTable[CLASS_ELF][1] = 10;
	m_BonusScoreTable[CLASS_ELF][2] = 10;
	m_BonusScoreTable[CLASS_ELF][3] = 200;

	m_BonusScoreTable[CLASS_MAGUMSA][0] = 0;
	m_BonusScoreTable[CLASS_MAGUMSA][1] = 0;
	m_BonusScoreTable[CLASS_MAGUMSA][2] = 0;
	m_BonusScoreTable[CLASS_MAGUMSA][3] = 0;
}

// 0x0042E640
CDevilSquare::~CDevilSquare()
{
	m_bQuit = TRUE;
}

// 0x0042E690 (DevilSquare_Init): stops the previous thread, closes the event and creates the thread.
void CDevilSquare::Init()
{
	m_bQuit = TRUE;

	Sleep(500);

	SetState(DevilSquare_CLOSE);

	m_bQuit = FALSE;

	UINT	dwThreadId;
	m_hThread = _beginthreadex(NULL, NULL, DevilSquareThreadFunc, this, NULL, &dwThreadId);
}

// 0x0042E710 (DevilSquare_Load). Sections: 0 times, 1 monsters, 2 bosses, 3 bonus by position.
void CDevilSquare::Load(char* filename)
{
	for( int i = 0; i < MAX_DEVILSQUARE; i++ )
	{
		m_DevilSquareGround[i].Init(i);
	}

	if((SMDFile=fopen(filename,"r")) == NULL)
	{
		MsgBox("[DevilSquare] Info file Load Fail [%s]", filename);
		return ;
	}
	SMDToken Token;

	int  number, type;
	int	 monstertype;
	int	 starttime;
	int  endtime;

	int  x, y, tx, ty;

	while( true )
	{
		Token = (*GetToken)();
		if(Token == END) break;
		type = (int)TokenNumber;
		while(1)
		{
			if( type == 0 )
			{	// 악마의 광장 게임시간 설정
				Token = (*GetToken)();
				if(strcmp("end",TokenString)==NULL) break;

				m_iCloseTime = (int)TokenNumber;
				Token = (*GetToken)(); m_iOpenTime = (int)TokenNumber;
				Token = (*GetToken)(); m_iPlaytime = (int)TokenNumber;
			}
			else if( type == 1 )
			{	// 기본 몬스터 리젠 설정
				Token = (*GetToken)();
				if(strcmp("end",TokenString)==NULL) break;

				number = (int)TokenNumber;
				Token = (*GetToken)(); monstertype		= (int)TokenNumber;
				Token = (*GetToken)(); starttime		= (int)TokenNumber;
				Token = (*GetToken)(); endtime			= (int)TokenNumber;

				m_DevilSquareGround[number].Set(monstertype, starttime, endtime);
			}
			else if( type == 2 )
			{
				Token = (*GetToken)();
				if(strcmp("end",TokenString)==NULL) break;

				number = (int)TokenNumber;
				Token = (*GetToken)(); monstertype		= (int)TokenNumber;
				Token = (*GetToken)(); starttime		= (int)TokenNumber;

				Token = (*GetToken)(); x		= (int)TokenNumber;
				Token = (*GetToken)(); y		= (int)TokenNumber;
				Token = (*GetToken)(); tx		= (int)TokenNumber;
				Token = (*GetToken)(); ty		= (int)TokenNumber;

				m_DevilSquareGround[number].SetBoss(monstertype, starttime, x, y, tx, ty);
			}
			else if( type == 3 )
			{
				int index, rank, zen, exp;

				Token = (*GetToken)();
				if(strcmp("end",TokenString)==NULL) break;

				index = (int)TokenNumber;
				Token = (*GetToken)(); rank		= (int)TokenNumber;
				Token = (*GetToken)(); exp		= (int)TokenNumber;
				Token = (*GetToken)(); zen		= (int)TokenNumber;
				m_DevilSquareGround[index].SetBonus(rank, exp, zen);
			}
		}
	}
	fclose(SMDFile);

	LogAdd("%s file load!", filename);
}

// 0x0042EFE0 (DevilSquare_SetState)
void CDevilSquare::SetState(eDevilSquareState eState)
{
	m_eState = eState;

	switch(m_eState)
	{
		case DevilSquare_CLOSE:
			{
				SetClose();
			}
		break;

		case DevilSquare_OPEN:
			{
				SetOpen();
			}
		break;

		case DevilSquare_PLAYING:
			{
				SetPlaying();
			}
		break;
	}
}

// 0x0042F050 (DevilSquare_SetClose)
void CDevilSquare::SetClose()
{
	if( LogAdd )
	{
		LogAddTD("[DevilSquare] Close");
	}

	// 몬스터 정리
	ClearMonstr();
	// 등수 계산 (등수 계산 하면서, 보너스 경험치 젠 정보를 같이 전송해준다)
	CalcScore();

	for( int i = 0; i < MAX_DEVILSQUARE; i++ )
	{
		m_DevilSquareGround[i].Clear();
	}

	m_iRemainTime = m_iCloseTime;

	CheckSync();

	m_bFlag = FALSE;

	if( m_iRemainTime <= 1 )
	{
		m_iTime = GetTickCount();
		m_iremainTimeSec = 60;
	}
	else
	{
		m_iTime = GetTickCount()+DEVILSQUARE_MIN;
		m_iremainTimeSec = -1;
	}
	m_bSendTimeCount = FALSE;
}

// 0x0042F150 (DevilSquare_SetOpen)
void CDevilSquare::SetOpen()
{
	m_iRemainTime = m_iOpenTime;

	if( m_iOpenTime <= 1 )
	{
		m_iTime = GetTickCount();
		m_iremainTimeSec = 60;
	}
	else
	{
		m_iTime = GetTickCount()+DEVILSQUARE_MIN;
		m_iremainTimeSec = -1;
	}

	m_bSendTimeCount = FALSE;
}

// 0x0042F1D0 (DevilSquare_SetPlaying)
void CDevilSquare::SetPlaying()
{
	gObjScoreClear();
	SetMonster();

	m_iRemainTime = m_iPlaytime;

	if( m_iPlaytime <= 1 )
	{
		m_iTime = GetTickCount();
		m_iremainTimeSec = 60;
	}
	else
	{
		m_iTime = GetTickCount()+DEVILSQUARE_MIN;
		m_iremainTimeSec = -1;
	}

	m_bSendTimeCount = FALSE;
}

// 0x0042F270 (DevilSquare_Thread): the thread loop, every 100 ms; every minute, the heartbeat
// to the Ranking Server.
BOOL CDevilSquare::Run()
{
	int count = 0;
	while(!m_bQuit)
	{
		if( gDevilSquareEvent )
		{
			switch(m_eState)
			{
				case DevilSquare_CLOSE:
					{
						ProcClose();
					}
				break;

				case DevilSquare_OPEN:
					{
						ProcOpen();
					}
				break;

				case DevilSquare_PLAYING:
					{
						ProcPlaying();
					}
				break;
			}
		}

		Sleep(100);

		count++;
		if( count > 10*60 )
		{
			SendLiveCall();
			count = 0;
		}
	}

	return TRUE;
}

// 0x0042F330 (DevilSquare_SyncOpenTime): the event opens on even hours, every two hours.
void CDevilSquare::CheckSync()
{
	struct tm *today;
	time_t ltime;

	time( &ltime );
	today = localtime( &ltime );

	if( (today->tm_hour%2) == 1 )
	{
		m_iRemainTime = 120 - today->tm_min - m_iOpenTime;
	}
	else
	{
		if( today->tm_min >= 55 )
		{
			m_iRemainTime = 60 - today->tm_min - m_iOpenTime;
			m_iRemainTime += 120;
		}
		else
		{
			m_iRemainTime = 60 - today->tm_min - m_iOpenTime;
		}
	}

	if( m_iRemainTime < 0 )
	{
		m_iRemainTime += 60;
	}

	LogAddTD("[DevilSquare] Sync Open Time. [%d]min remain", m_iRemainTime);
}

// 0x0042F440 (DevilSquare_ProcClose)
void CDevilSquare::ProcClose()
{
	if( m_iremainTimeSec != -1 )
	{	// 1분대 부터 초단위 카운트

		int	iTime = (GetTickCount()-m_iTime)/1000;

		if( iTime != 0 )
		{
			m_iremainTimeSec -= iTime;
			m_iTime += iTime*1000;

			if( m_iremainTimeSec <= 30 && !m_bSendTimeCount )
			{	// 30초에 카운트 명령 보낸다
				PMSG_SET_DEVILSQUARE pMsg;
				PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof( pMsg ));
				pMsg.Type = 0;
				for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
				{
					if( gObj[n].Connected == 3 && (gObj[n].Type == OBJTYPE_CHARACTER) && (!CHECK_BLOODCASTLE(gObj[n].MapNumber)) )
					{
						DataSend(n, (LPBYTE)&pMsg, pMsg.h.size);
					}
				}
				m_bSendTimeCount = TRUE;
			}

			if( m_iremainTimeSec < 1 )
			{	// 상태 전환
				PMSG_NOTICE	pNotice;

				pNotice.type		= 0;
				strcpy(pNotice.Notice, lMsg.Get(703));	//"[악마의 광장] 문이 열렸습니다"
				PHeadSetB((LPBYTE)&pNotice, 0x0D, 4+(strlen(pNotice.Notice)+1));

				for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
				{
					if( gObj[n].Connected == 3 && (gObj[n].Type == OBJTYPE_CHARACTER) && (!CHECK_BLOODCASTLE(gObj[n].MapNumber)) )
					{
						DataSend(n, (LPBYTE)&pNotice, pNotice.h.size);
					}
				}
				LogAddTD(pNotice.Notice);
				SetState(DevilSquare_OPEN);
			}
		}
	}
	else if( m_iTime < GetTickCount() )
	{
		ClearMonstr();
		m_iRemainTime--;

		if( !m_bFlag )
		{	// 광장을 빠져나가기까지 일분의 시간을 준다
			for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
			{
				if( gObj[n].Connected == 3 && gObj[n].MapNumber == 9 )
				{
					gObjMoveGate(n, 27);
				}
			}
			ItemClear();
		}
		else
		{
			CheckInvalidUser();
		}

		if( m_iRemainTime <= 15 )
		{
			if( !(m_iRemainTime % 5) )
			{
				PMSG_NOTICE	pNotice;

				pNotice.type		= 0;
				wsprintf(pNotice.Notice, lMsg.Get(704), m_iRemainTime);	//[악마의 광장] 문이 열리기 %d분전
				PHeadSetB((LPBYTE)&pNotice, 0x0D, 4+(strlen(pNotice.Notice)+1));

				for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
				{
					if( gObj[n].Connected == 3 && (gObj[n].Type == OBJTYPE_CHARACTER) && (!CHECK_BLOODCASTLE(gObj[n].MapNumber)) )
					{
						DataSend(n, (LPBYTE)&pNotice, pNotice.h.size);
					}
				}
				LogAddTD(pNotice.Notice);
			}
		}

		if( m_iRemainTime == 1 && m_iremainTimeSec == -1 )
		{
			m_iremainTimeSec = 60;
			m_iTime = GetTickCount();
		}
		else
		{
			m_iTime = GetTickCount()+DEVILSQUARE_MIN;
		}
	}
}

// 0x0042FA60 (DevilSquare_ProcOpen)
void CDevilSquare::ProcOpen()
{
	if( m_iremainTimeSec != -1 )
	{	// 1분대 부터 초단위 카운트
		int	iTime = (GetTickCount()-m_iTime)/1000;

		if( iTime != 0 )
		{
			m_iremainTimeSec -= iTime;
			m_iTime += iTime*1000;

			if( m_iremainTimeSec <= 30 && !m_bSendTimeCount )
			{	// 30초에 카운트 명령 보낸다
				PMSG_SET_DEVILSQUARE pMsg;
				PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof( pMsg ));
				pMsg.Type = 1;
				for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
				{
					if( gObj[n].Connected == 3 && (gObj[n].Type == OBJTYPE_CHARACTER) && (!CHECK_BLOODCASTLE(gObj[n].MapNumber)) )
					{
						DataSend(n, (LPBYTE)&pMsg, pMsg.h.size);
					}
				}

				m_bSendTimeCount = TRUE;
			}

			if( m_iremainTimeSec < 1 )
			{	// 상태 전환
				SendEventStartMsg();
				SetState(DevilSquare_PLAYING);
			}
		}
	}
	else if( m_iTime < GetTickCount() )
	{
		ClearMonstr();
		m_iRemainTime--;
		if( m_iRemainTime > 0 )
		{
			PMSG_NOTICE	pNotice;

			pNotice.type		= 0;
			wsprintf(pNotice.Notice, lMsg.Get(705), m_iRemainTime);	//%d분후 [악마의 광장] 이벤트가 시작 됩니다
			PHeadSetB((LPBYTE)&pNotice, 0x0D, 4+(strlen(pNotice.Notice)+1));

			for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
			{
				if( gObj[n].Connected == 3 && (gObj[n].Type == OBJTYPE_CHARACTER) && (!CHECK_BLOODCASTLE(gObj[n].MapNumber)) )
				{
					DataSend(n, (LPBYTE)&pNotice, pNotice.h.size);
				}
			}

			LogAddTD(pNotice.Notice);
			m_iTime = GetTickCount();
		}

		if( m_iRemainTime == 1 && m_iremainTimeSec == -1 )
		{
			m_iremainTimeSec = 60;
			m_iTime = GetTickCount();
		}
		else
		{
			m_iTime = GetTickCount()+DEVILSQUARE_MIN;
		}
	}
}

// 0x0042FE60 (DevilSquare_ProcPlaying)
void CDevilSquare::ProcPlaying()
{
	if( m_iremainTimeSec != -1 )
	{	// 1분대 부터 초단위 카운트
		int	iTime = (GetTickCount()-m_iTime)/1000;

		if( iTime != 0 )
		{
			m_iremainTimeSec -= iTime;
			m_iTime += iTime*1000;

			if( m_iremainTimeSec <= 30 && !m_bSendTimeCount )
			{
				PMSG_SET_DEVILSQUARE pMsg;
				PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof( pMsg ));
				pMsg.Type = 2;
				AllSendSameMapMsg((LPBYTE)&pMsg, sizeof( pMsg ), 9);
				m_bSendTimeCount = TRUE;
			}

			if( m_iremainTimeSec < 1 )
			{	// 상태 전환
				SetState(DevilSquare_CLOSE);
			}
		}
	}
	else if( m_iTime < GetTickCount() )
	{
		m_iRemainTime--;
		if( m_iRemainTime > 0 )
		{
			if( !(m_iRemainTime % 5) )
			{
				PMSG_NOTICE	pMsg;

				wsprintf(pMsg.Notice, lMsg.Get(706), m_iRemainTime);	// %d분후 [악마의 광장] 문이 닫힙니다
				LogAddTD(pMsg.Notice);

				PHeadSetB((LPBYTE)&pMsg, 0x0D, 4+(strlen(pMsg.Notice)+1));
				pMsg.type		= 0;

				AllSendSameMapMsg((LPBYTE)&pMsg, pMsg.h.size, 9);
			}

			for( int i = 0; i < MAX_DEVILSQUARE; i++ )
			{	// 보스 몬스터 리젠을 설정한다
				m_DevilSquareGround[i].RegenBossMonster(m_iPlaytime-m_iRemainTime);
			}

			if( m_iRemainTime == 1 && m_iremainTimeSec == -1 )
			{
				m_iremainTimeSec = 60;
				m_iTime = GetTickCount();
			}
			else
			{
				m_iTime = GetTickCount()+DEVILSQUARE_MIN;
			}
		}
	}
}

// 0x004300F0: places the map 9 monsters from MonsterSetBase. The square comes from the position X.
void CDevilSquare::SetMonster()
{
	int result;
	for( int n=0; n<gMSetBase.m_Count; n++)
	{
		if( gMSetBase.m_Mp[n].m_MapNumber == 9 )
		{
			BYTE monstertype = gMSetBase.m_Mp[n].m_Type;

			BYTE devilSquareIndex = 0xff;

			if( gMSetBase.m_Mp[n].m_X == 119 )
			{
				devilSquareIndex = 0;
			}
			else if( gMSetBase.m_Mp[n].m_X == 121 )
			{
				devilSquareIndex = 1;
			}
			else if( gMSetBase.m_Mp[n].m_X == 49 )
			{
				devilSquareIndex = 2;
			}
			else if( gMSetBase.m_Mp[n].m_X == 53 )
			{
				devilSquareIndex = 3;
			}

			if( devilSquareIndex == 0xff )
			{	// 악마의 광장에 들어가는 몬스터가 아니다
				LogAddTD("[DevilSquare] [%d] Invalid MonterType", monstertype);
				continue;
			}

			result = gObjAdd();
			if( result >= 0 )
			{
				gObjSetPosMonster(result, n);
				gObjSetMonster(result, monstertype);

				gObj[result].MaxRegenTime = 1000;
				gObj[result].m_bDevilSquareIndex = devilSquareIndex;
			}
		}
	}
}

// 0x004302A0
void CDevilSquare::ClearMonstr()
{
	for( int n=0; n<MAX_MONSTER; n++)
	{
		if( gObj[n].MapNumber == 9 )
		{
			gObjDel(n);
		}
	}
}

// 0x00430310: the event monster respawns as another type, drawn for the minute. The boss
// (m_PosNum -1) does not respawn.
void CDevilSquare::gDevilSquareMonsterRegen(LPOBJECTSTRUCT lpObj)
{
	BYTE devilsquareindex = lpObj->m_bDevilSquareIndex;
	if( devilsquareindex < 0 || devilsquareindex >= MAX_DEVILSQUARE )
	{
		LogAddTD("[DevilSquare] Invalid DevilSquareIndex [%d]", devilsquareindex);
		return;
	}

	if( lpObj->m_PosNum == -1 )
	{	// 보스 몬스터는 한번죽으면 다시 리젠되지 않는다
		gObjDel(lpObj->m_Index);
		return;
	}

	BYTE monstertype = m_DevilSquareGround[devilsquareindex].GetMonsterType(m_iPlaytime-m_iRemainTime);
	if( monstertype == 0xff )
	{
		LogAddTD("[DevilSquare] [%d] Invalid MonterType", monstertype);
		return;
	}

	for( int n=0; n<MAX_MAGIC; n++)
	{
		lpObj->Magic[n].Clear();
	}

	gObjSetMonster(lpObj->m_Index, monstertype);
	lpObj->DieRegen	= 0;
	gObjMonsterRegen(lpObj);
	CreateFrustrum(lpObj->X,lpObj->Y, lpObj->m_Index);

	lpObj->m_bDevilSquareIndex = devilsquareindex;
	lpObj->MaxRegenTime = 1000;

	LogAddTD("[DevilSquare] Monter Regen [%d][%d][%d,%d]", monstertype, devilsquareindex, lpObj->X,lpObj->Y);
}

// 0x00430520 (DevilSquare_SendStartMsg)
void CDevilSquare::SendEventStartMsg()
{
	PMSG_NOTICE	pToEventer;
	PMSG_NOTICE	pWithOutEvneter;

	pToEventer.type		= 0;
	strcpy(pToEventer.Notice, lMsg.Get(707));	// [악마의 광장]이벤트가 시작되었습니다
	PHeadSetB((LPBYTE)&pToEventer, 0x0D, 4+(strlen(pToEventer.Notice)+1));

	pWithOutEvneter.type		= 0;
	strcpy(pWithOutEvneter.Notice, lMsg.Get(708));	//[악마의 광장] 문이 닫혔습니다. 늦으신 분들은 다음기회를 이용해주세요
	PHeadSetB((LPBYTE)&pWithOutEvneter, 0x0D, 4+(strlen(pWithOutEvneter.Notice)+1));

	for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
	{
		if( gObj[n].Connected == 3 )
		{
			if( gObj[n].MapNumber == 9 )
			{
				DataSend(n, (LPBYTE)&pToEventer, pToEventer.h.size);
			}
			else
			{
				DataSend(n, (LPBYTE)&pWithOutEvneter, pWithOutEvneter.h.size);
			}
		}
	}

	LogAddTD("[DevilSquare] Start Event");
}

// 0x004306E0: whoever dies in the event gets the notice with the score and, if scored, it goes to the
// Ranking Server. The per-class weight only applies to the DK (class 1).
void CDevilSquare::DieProcDevilSquare(LPOBJECTSTRUCT lpObj)
{
	char msg[255];

	wsprintf(msg, lMsg.Get(709), lpObj->m_nEventScore);	//실패하셨군요. 사냥점수는%d점이며 다음 기회에 다시 도전해보시기 바랍니다
	GCServerMsgStringSend(msg, lpObj->m_Index, 1);

	if( lpObj->m_nEventScore <= 0 )
		return;

	PMSG_ANS_EVENTUSERSCORE pMsg;

	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x01;
	pMsg.h.size		= sizeof( pMsg );

	pMsg.SquareNum = lpObj->m_bDevilSquareIndex;
	pMsg.Class = lpObj->Class;

	if( lpObj->Class == 1 )
	{	// 가중치 적용
		if( lpObj->Class >= 0 && lpObj->Class < 4 &&
			lpObj->m_bDevilSquareIndex >= 0 && lpObj->m_bDevilSquareIndex < 4 )
		{
			lpObj->m_nEventScore += m_BonusScoreTable[lpObj->Class][lpObj->m_bDevilSquareIndex]/100;
		}
		pMsg.Score = lpObj->m_nEventScore;
	}
	else
	{
		pMsg.Score	= lpObj->m_nEventScore;
	}

	pMsg.ServerCode=gGameServerCode;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_IDSTRING);
	memcpy(pMsg.GameID,    lpObj->Name, MAX_IDSTRING);

	DataSendRank((char*)&pMsg, pMsg.h.size);
	LogAddTD("[DevilSquare] Dead [%s][%s][%d][%d]", lpObj->AccountID, lpObj->Name, lpObj->m_nEventExp, lpObj->m_nEventScore);

	lpObj->m_nEventScore = 0;
	lpObj->m_nEventMoney = 0;
	lpObj->m_nEventExp = 0;
}

// 0x00430970: the regular gObjMonsterExpSingle formula (0x00467970), without the Blood Castle 60%, and
// adds up the experience gained in the event.
int CDevilSquare::gObjMonsterExpSingle(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int dmg, int tot_dmg)
{
	int exp, maxexp=0;
	int level = ((lpTargetObj->Level+10)*lpTargetObj->Level)/4;

	// 자신의 레벨보다 10 작으면 깎이기 시작해서..
	if( (lpTargetObj->Level+10) < lpObj->Level )
	{
		level =  level * (lpTargetObj->Level+10) / lpObj->Level;
	}

	if( lpTargetObj->Level >= 65 )
	{
		level += (lpTargetObj->Level-64)*(lpTargetObj->Level/4);
	}

	if( level > 0 )
	{
		// 50%를 랜덤 하게 추가
		maxexp = level/2;
	}
	else level = 0;

	if( maxexp < 1 ) {
		exp = level;
	}
	else exp = level+(rand()%maxexp);

	exp = (dmg*exp)/tot_dmg;

	int mymaxexp = gLevelExperience[lpObj->Level];
	// 자신의 경험치 최대값보다 크면..
	if( exp > mymaxexp ) exp = mymaxexp;

	exp = (int)((float)exp*gAddExperience);

	if( exp > 0 )
	{
		if( lpObj->Type == OBJTYPE_CHARACTER )
		{
			lpObj->Experience += exp;
			lpObj->m_nEventExp += exp;

			gObjLevelUp(lpObj, exp);
		}
	}
	return exp;
}

// 0x00430B60: the regular gObjExpParty math (0x00467BD0), with the event's party table (170,
// 190 and 220 with DW, DK and elf nearby), without Blood Castle's 60%, and adds the experience gained
// in the event. In the binary this function's bCheckSetParty is not zeroed (it keeps whatever is on the
// stack); here it starts zeroed.
void CDevilSquare::gObjExpParty(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj, int AttackDamage, int MSBFlag)
{
	int n;
	int exp, maxexp=0, totalexp;
	int level = ((lpTargetObj->Level+10)*lpTargetObj->Level)/4;
	int number;
	int partynum=0;
	int totallevel=0;
	int partylevel;
	int partycount;
	int dis[MAX_PARTYUSER];
	int viewplayer=0;
	int viewpercent=100;
	BOOL bApplaySetParty = FALSE;
	char bCheckSetParty[MAX_CLASSTYPE];

	LPOBJECTSTRUCT lpPartyObj;

	memset(bCheckSetParty, 0, sizeof(bCheckSetParty));

	partynum = lpObj->PartyNumber;

	if( !CHECK_LIMIT(partynum, MAX_PARTY) )
	{
		LogAdd("error : %s %d",__FILE__, __LINE__);
		return;
	}

	partycount = gParty.m_PartyS[partynum].Count;
	for( n=0; n<MAX_PARTYUSER; n++)
	{
		number = gParty.m_PartyS[partynum].Number[n];
		if( number >= 0 )
		{
			lpPartyObj = (LPOBJECTSTRUCT)&gObj[number];

			// 같은 맵에 존재하거나..
			if( lpTargetObj->MapNumber == lpPartyObj->MapNumber)
			{
				dis[n] = gObjCalDistance(lpTargetObj, &gObj[number]);
				if( dis[n] < 10 )
				{
					lpPartyObj = (LPOBJECTSTRUCT)&gObj[number];
					totallevel += lpPartyObj->Level;
					viewplayer++;
					bCheckSetParty[lpPartyObj->Class] = 1;
				}
			}
		}
	}

	if( bCheckSetParty[CLASS_WIZARD] && bCheckSetParty[CLASS_KNIGHT] && bCheckSetParty[CLASS_ELF] )
	{
		bApplaySetParty = TRUE;
	}

	if( viewplayer > 1 )
	{
		if( bApplaySetParty )
		{
			     if( viewplayer == 3 )	viewpercent = 170;
			else if( viewplayer == 4 )	viewpercent = 190;
			else if( viewplayer >= 5 )	viewpercent = 220;
			else viewpercent = 120;
		}
		else
		{
			     if( viewplayer == 3 )	viewpercent = 150;
			else if( viewplayer == 4 )	viewpercent = 170;
			else if( viewplayer >= 5 )	viewpercent = 190;
			else viewpercent = 120;
		}

		partylevel = totallevel/viewplayer;
	}
	else
	{
		partylevel = totallevel;
	}

	if((lpTargetObj->Level+10) < partylevel)
	{
		level =  level * (lpTargetObj->Level+10) / partylevel;
	}

	if( lpTargetObj->Level >= 65 )
	{
		if( viewplayer == 1 )
		{
			level += (lpTargetObj->Level-64)*(lpTargetObj->Level/4);
		}
		else
		{
			level = (int)((double)level+(200.0-(double)lpObj->Level*0.2));
		}
	}

	if( level > 0 )
	{
		maxexp = level/2;
	}
	else level = 0;
	if( maxexp < 1 ) {
		totalexp = level;
	}
	else totalexp = level+(rand()%maxexp);

	if( lpTargetObj->Type == OBJTYPE_MONSTER )
	{
		lpTargetObj->Money = totalexp;
	}

	for( n=0; n<MAX_PARTYUSER; n++)
	{
		number = gParty.m_PartyS[partynum].Number[n];
		if( number >= 0 )
		{
			lpPartyObj = (LPOBJECTSTRUCT)&gObj[number];

			// 같은 맵에 존재하거나..
			if( lpTargetObj->MapNumber == lpPartyObj->MapNumber)
			{
				// 비슷한 거리에 존재하는 플레이어만..
				if( dis[n] < 10 )
				{
					int mymaxexp = gLevelExperience[lpPartyObj->Level];

					exp = (totalexp*viewpercent)*lpPartyObj->Level/totallevel/100;

					// 자신의 경험치 최대값보다 크면..
					if( exp > mymaxexp ) exp = mymaxexp;

					// PK는 경험치를 안준다.
					if( lpPartyObj->Type == OBJTYPE_CHARACTER && lpTargetObj->Type == OBJTYPE_CHARACTER )
					{
						exp = 0;
					}
					exp = (int)((float)exp*gAddExperience);

					if( exp > 0 ) {
						if( lpPartyObj->Type == OBJTYPE_CHARACTER )
						{
							lpPartyObj->Experience += exp;
							lpPartyObj->m_nEventExp += exp;
							gObjLevelUp(lpPartyObj, exp);
						}
					}
					if( lpPartyObj->Type == OBJTYPE_CHARACTER )
					{
						GCKillPlayerExpSend(lpPartyObj->m_Index, lpTargetObj->m_Index, exp, AttackDamage, MSBFlag);
					}
				}
			}
		}
	}
}

// 0x00431140: the score of the killed monster goes to whoever hit last, in proportion to his
// damage, times the monster level and the square number.
void CDevilSquare::gObjMonsterScoreDivision(LPOBJECTSTRUCT lpMonObj, LPOBJECTSTRUCT lpObj, int AttackDamage, int MSBFlag)
{
	LPOBJECTSTRUCT lpTargetObj;
	gObjMonsterHitDamageUserDel(lpMonObj);

	lpMonObj->Money = 0;

	int HitIndex;
	int LastHitObjNum = gObjMonsterLastHitDamageUser(lpMonObj, HitIndex);

	if( LastHitObjNum != -1 )
	{
		lpTargetObj = &gObj[LastHitObjNum];
		int score = (int)(float)((lpMonObj->sHD[HitIndex].HitDamage/lpMonObj->MaxLife)*lpMonObj->Level);
		score *= (lpTargetObj->m_bDevilSquareIndex+1);
		lpTargetObj->m_nEventScore += score;
	}
}

// 0x00431230: marks the items dropped on map 9 to vanish.
void CDevilSquare::ItemClear()
{
	DWORD CurTime=GetTickCount();
	for( int i = 0; i < MAX_MAPITEM; i++ )
	{
		MapC[9].m_cItem[i].m_State	= OBJST_DIECMD;
	}
}

// 0x00431290
void CDevilSquare::CalcScore()
{	// 랭킹을 구하고, 각각의 클라이언트에게 전송해준다
	int n;
	for( n = 0 ;n < MAX_DEVILSQUARE; n++ )
	{	// 점수 초기화
		m_DevilSquareGround[n].ClearScore();
	}

	for( n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
	{	// 각각의 광장에 객체를 넣어주고,
		if( gObj[n].Connected == 3 && gObj[n].MapNumber == 9 )
		{
			m_DevilSquareGround[gObj[n].m_bDevilSquareIndex].InsertObj(&gObj[n]);
		}
	}

	for( n = 0 ;n < MAX_DEVILSQUARE; n++ )
	{	// 점수별로 정렬한후
		m_DevilSquareGround[n].SortScore();
		// 각각에게 스코어를 보낸다
		m_DevilSquareGround[n].SendScore();
	}
}

// 0x004313D0
void CDevilSquare::SendLiveCall()
{
	PMSG_ANS_EVENTLIVE pMsg;
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x03;
	pMsg.h.size		= sizeof( pMsg );
	DataSendRank((char*)&pMsg, pMsg.h.size);
}

// 0x00431420
void CDevilSquare::gObjScoreClear()
{
	for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
	{
		if( gObj[n].Connected == 3 && gObj[n].MapNumber == 9 )
		{
			gObj[n].m_nEventScore = 0;
			gObj[n].m_nEventMoney = 0;
			gObj[n].m_nEventExp = 0;
		}
	}
}

// 0x004314E0. Only runs with m_bFlag on, and in the binary nobody turns it on (SetClose turns it off).
void CDevilSquare::CheckInvalidUser()
{
	for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
	{
		if( gObj[n].Connected == 3 && gObj[n].MapNumber == 9 )
		{
			if( m_eState == DevilSquare_CLOSE )
			{	// 게임중이 아니다
				LogAddC(LOGC_RED,"[DevilSquare] [%s][%s] Found user in DevilSquare [State:Close]",
						gObj[n].AccountID,
						gObj[n].Name);
				gObjUserKill(gObj[n].m_Index);
			}
		}
	}
}

// 0.96.40 (0x0042E370): dispatch of what arrives from the Ranking Server. In the binary the switch has
// no case at all: the GS only sends scores, it does not handle replies.
void DevilSquareEventProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen)
{
	switch( protoNum )
	{
	case 0 :
		break;
	}
}
