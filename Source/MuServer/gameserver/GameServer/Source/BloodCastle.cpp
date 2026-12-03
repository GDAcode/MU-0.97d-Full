// BloodCastle.cpp: implementation of the CBloodCastle class.
//
// 0.96.40 (T17): constructor, destructor and the BloodCastle.dat reader. The event is T47's.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "..\\Include\\ReadScript.h"
#include "..\\common\\winutil.h"
#include "BloodCastle.h"
#include "DirPath.h"
#include "Gamemain.h"
#include "..\\Common\\Classdef.h"
#include "Protocol.h"
#include "DSProtocol.h"
#include "GameServer.h"
#include "wsJoinServerCli.h"
#include "MonsterSetBase.h"
#include "gObjMonster.h"
#include "PartyClass.h"
#include "MapClass.h"
#include "ChaosBox.h"

extern wsJoinServerCli	wsRServerCli;		//  랭킹서버
extern PartyClass		gParty;
extern CMonsterSetBase	gMSetBase;
extern classdef			DCInfo;

void gObjNextExpCal(LPOBJECTSTRUCT lpObj);
void GCUserChaosBoxSend(LPOBJECTSTRUCT lpObj);

extern CDirPath		gDirPath;

CBloodCastle			g_BloodCastle;		// 블러드 캐슬 이벤트 객체

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

// 0x00491A00
CBloodCastle::CBloodCastle()
{
	static_assert(offsetof(CBloodCastle, m_BridgeData) == 0x004, "CBloodCastle::m_BridgeData");
	static_assert(offsetof(CBloodCastle, m_bBC_EVENT_ENABLE) == 0xE74, "CBloodCastle::m_bBC_EVENT_ENABLE");
	static_assert(offsetof(CBloodCastle, m_iBC_TIME_MIN_OPEN) == 0xE78, "CBloodCastle::m_iBC_TIME_MIN_OPEN");
	static_assert(offsetof(CBloodCastle, m_iBC_TIME_MIN_REST) == 0xE80, "CBloodCastle::m_iBC_TIME_MIN_REST");
	static_assert(offsetof(CBloodCastle, m_iBC_NORMAL_ITEM_DROP) == 0xE84, "CBloodCastle::m_iBC_NORMAL_ITEM_DROP");
	static_assert(offsetof(CBloodCastle, m_iBC_MONSTER_REGEN) == 0xE8C, "CBloodCastle::m_iBC_MONSTER_REGEN");
	static_assert(sizeof(CBloodCastle) == 0xE90, "CBloodCastle: 0xE90 bytes no 0.96.40");

	m_bBC_EVENT_ENABLE = false;

	m_iBC_TIME_MIN_OPEN = 10;		// 나중에 파일에서 읽어야 함

	m_iBC_NORMAL_ITEM_DROP = 100;
	m_iBC_EXCEL_ITEM_DROP = 1200;
	m_iBC_MONSTER_REGEN = 0;

	for (int i = 0 ; i < MAX_BLOODCASTLE_BRIDGE_COUNT ; i++) {
		m_BridgeData[i].m_iBC_STATE = BLOODCASTLE_STATE_NONE;
		m_BridgeData[i].m_iMapNumber = 11 + i;		// MAP_INDEX_BLOODCASTLE1 (11) + i; the new maps are from T14
		m_BridgeData[i].m_iBridgeIndex = i;
		m_BridgeData[i].m_iBC_REMAIN_MSEC = -1;
		m_BridgeData[i].m_iBC_TICK_COUNT = -1;
		m_BridgeData[i].m_nSaintStatuePosNum = -1;
		m_BridgeData[i].m_nCastleDoorPosNum = -1;
		m_BridgeData[i].m_iAngelKingPosNum = -1;

		InitializeCriticalSection (& m_BridgeData[i].m_critUserData);

		ClearBridgeData(i);
	}
}

CBloodCastle::~CBloodCastle()
{
	for (int i = 0 ; i < MAX_BLOODCASTLE_BRIDGE_COUNT ; i++) {
		DeleteCriticalSection (& m_BridgeData[i].m_critUserData);
	}
}

// 0x00491C60
void CBloodCastle::Init (bool bEVENT_ENABLE)
{
	m_bBC_EVENT_ENABLE = bEVENT_ENABLE;

	// 1 . 광장의 보스 몬스터 데이터를 초기화 한다.
	for (int i = 0 ; i < MAX_BLOODCASTLE_BRIDGE_COUNT ; i++) {
		for (int j = 0 ; j < MAX_BLOODCASTLE_BOSS_COUNT ; j++) {
			m_BridgeData[i].m_iAngelKingPosNum = -1;
			m_BridgeData[i].m_nBossMonsterPosNum[j] = -1;
		}
	}

	// 2 . MonsterSetBase.txt를 읽어서 성자의석상, 성문, 보스몹의 인덱스를 읽어서 저장한다.
	for( int n=0; n<gMSetBase.m_Count; n++)
	{
		if( CHECK_BLOODCASTLE(gMSetBase.m_Mp[n].m_MapNumber) )		// 블러드 캐슬에 들어가는 몬스터만
		{
			BYTE btMonsterType = gMSetBase.m_Mp[n].m_Type;
			BYTE btMapNumber = gMSetBase.m_Mp[n].m_MapNumber;
			BYTE btBloodCastleIndex = btMapNumber - MAP_INDEX_BLOODCASTLE1;

			if (btMonsterType == NPC_ANGELKING) {					// 대천사는 미리 추가되므로 여기서 새로 추가하지 않는다. -> 대신 포지션 번호만 읽어둔다.
				m_BridgeData[gMSetBase.m_Mp[n].m_MapNumber - MAP_INDEX_BLOODCASTLE1].m_iAngelKingPosNum = n;
				continue;
			}

			if (CHECK_LIMIT(btMonsterType-BC_SAINT_STATUE_1, 3)) {	// 성자의 석상의 포지션 번호를 읽는다.
				m_BridgeData[btBloodCastleIndex].m_nSaintStatuePosNum = n;
				continue;
			}

			if (btMonsterType == 131) {								// 성문의 포지션 번호를 읽는다.
				m_BridgeData[btBloodCastleIndex].m_nCastleDoorPosNum = n;
				continue;
			}

			// 보스로 정해진 몹의 포지션 번호를 읽는다.
			if ((btMonsterType == 89) ||							// 마법해골1
				(btMonsterType == 95) ||							// 마법해골2
				(btMonsterType == 112) ||							// 마법해골3
				(btMonsterType == 118) ||							// 마법해골4
				(btMonsterType == 124) ||							// 마법해골5
				(btMonsterType == 130)								// 마법해골6
				)
			{
				for (int i = 0 ; i < MAX_BLOODCASTLE_BOSS_COUNT ; i++) {
					if (m_BridgeData[btBloodCastleIndex].m_nBossMonsterPosNum[i] == -1) {
						m_BridgeData[btBloodCastleIndex].m_nBossMonsterPosNum[i] = n;
						break;
					}
				}				
			}
		}
	}

	for (int i = 0 ; i < MAX_BLOODCASTLE_BRIDGE_COUNT ; i++)
		SetState(i, BLOODCASTLE_STATE_CLOSED);
}

// 0x00491FD0 (BloodCastle_Load). Sections: 0 times, 1 drop and regen, 2 saint and gate life per
// bridge. The binary writes TokenNumber (float) directly into both life fields.
void CBloodCastle::Load(char* filename)
{
	if((SMDFile=fopen(filename,"r")) == NULL)
	{
		MsgBox("[Blood Castle] Info file Load Fail [%s]", filename);
		return ;
	}
	SMDToken Token;

	int type = -1;
	int iBridgeNum;

	while( true )
	{
		Token = (*GetToken)();
		if(Token == END) break;
		type = (int)TokenNumber;
		while(1)
		{
			if( type == 0 )
			{	// 블러드캐슬 게임시간 설정
				Token = (*GetToken)();
				if(strcmp("end",TokenString)==NULL) break;

				m_iBC_TIME_MIN_OPEN = (int)TokenNumber;
				Token = (*GetToken)(); m_iBC_TIME_MIN_PLAY = (int)TokenNumber;
				Token = (*GetToken)(); m_iBC_TIME_MIN_REST = (int)TokenNumber;
			}
			else if( type == 1 )
			{	// 블러드캐슬 기본 및 엑셀 아이템 드롭율, 몬스터 리젠시간 설정
				Token = (*GetToken)();
				if(strcmp("end",TokenString)==NULL) break;

				m_iBC_NORMAL_ITEM_DROP = (int)TokenNumber;
				Token = (*GetToken)(); m_iBC_EXCEL_ITEM_DROP	= (int)TokenNumber;
				Token = (*GetToken)(); m_iBC_MONSTER_REGEN		= (int)TokenNumber;
			}
			else if( type == 2 )
			{
				Token = (*GetToken)();
				if(strcmp("end",TokenString)==NULL) break;

				iBridgeNum = (int)TokenNumber;

				if (CHECK_LIMIT(iBridgeNum, MAX_BLOODCASTLE_BRIDGE_COUNT)) {
					Token = (*GetToken)(); m_BridgeData[iBridgeNum].m_iCastleStatueHealth = TokenNumber;
					Token = (*GetToken)(); m_BridgeData[iBridgeNum].m_iCastleDoorHealth = TokenNumber;
				}
				else {
					Token = (*GetToken)();
					Token = (*GetToken)();
				}
			}
		}
	}
	fclose(SMDFile);

	LogAdd("%s file load!", filename);
}

// 0.96.40 (0x00492730): rereads only the event activation and the drop rates.
void CBloodCastle::LoadItemDropRate()
{
	g_bBloodCastle				= GetPrivateProfileInt("GameServerInfo", "BloodCastleEvent", 0, gDirPath.GetNewPath("commonserver.cfg"));
	g_iAngelKingsPaperDropRate	= GetPrivateProfileInt("GameServerInfo", "AngelKingsPaperDropRate", 0, gDirPath.GetNewPath("commonserver.cfg"));
	g_iBloodBoneDropRate		= GetPrivateProfileInt("GameServerInfo", "BloodBoneDropRate", 0, gDirPath.GetNewPath("commonserver.cfg"));
	g_iStoneDropRate			= GetPrivateProfileInt("GameServerInfo", "StoneDropRate", 0, gDirPath.GetNewPath("commonserver.cfg"));
	g_bStoneItemDrop			= GetPrivateProfileInt("GameServerInfo", "StoneItemDrop", 0, gDirPath.GetNewPath("commonserver.cfg"));
}

// 0x00492840
void CBloodCastle::CheckSync(int iBridgeIndex)			// 최초에 BLOODCASTLE_STATE_CLOSED -> BLOODCASTLE_STATE_PLAYING 상태로 변하기 까지의 시간체크
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;
	
	
	
	struct tm * today;
	time_t ltime;
	
	time( &ltime );
	today = localtime( &ltime );

	if(!CHECK_LIMIT(g_iBloodCastle_StartHour-1,2))
		g_iBloodCastle_StartHour = 1;

	switch(g_iBloodCastle_StartHour) {
	case 2 :	// 2시간마다
		{
			if( !(today->tm_hour%2) )
			{
				// 짝수시간
				if ((today->tm_min * 60 + today->tm_sec) >= 30 * 60) {
					// 30분을 넘겼다 -> 2시간 후의 30분을 기약
					m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC = (((60*2 + 30) * 60) - (today->tm_min * 60 + today->tm_sec)) * 1000;
				}
				else {
					// 30분을 아직 않넘겼다 -> 시간잡음
					m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC = ((30*60) - (today->tm_min * 60 + today->tm_sec)) * 1000;
				}
			}
			else
			{
				// 홀수시간
				m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC = (((60 + 30) * 60) - (today->tm_min * 60 + today->tm_sec)) * 1000;
			}
			
			if( m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC < 0 )
			{
				m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC += (60 * 60) * 1000;
			}
			
			m_BridgeData[iBridgeIndex].m_iBC_TICK_COUNT = GetTickCount();
		}
		break;
	case 1 :	// 1시간마다
	default:
		{
			if ((today->tm_min * 60 + today->tm_sec) >= 30 * 60) {
				// 30분을 넘겼다 -> 1시간 후의 30분을 기약
				m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC = ((60*60) + (30*60) - (today->tm_min * 60 + today->tm_sec)) * 1000;
			}
			else {
				// 30분을 아직 않넘겼다 -> 시간잡음
				m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC = ((30*60) - (today->tm_min * 60 + today->tm_sec)) * 1000;
			}

			if( m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC < 0 )
			{
				m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC += ((60 * 60)) * 1000;
			}

			m_BridgeData[iBridgeIndex].m_iBC_TICK_COUNT = GetTickCount();
		}
		break;
	}
	
	LogAddTD("[Blood Castle] (%d) Sync Open Time. [%d] min remain", iBridgeIndex+1, m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC / (60 * 1000));

}


// 0x00492BB0
void CBloodCastle::ClearBridgeData (int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	m_BridgeData[iBridgeIndex].m_iTOTAL_EXP							= 0;
	m_BridgeData[iBridgeIndex].m_iBC_MONSTER_MAX_COUNT				= 0;
	m_BridgeData[iBridgeIndex].m_iBC_MONSTER_KILL_COUNT				= 0;
	m_BridgeData[iBridgeIndex].m_iBC_MONSTER_SUCCESS_MSG_COUNT		= 0;
	m_BridgeData[iBridgeIndex].m_iBC_BOSS_MONSTER_MAX_COUNT			= 0;
	m_BridgeData[iBridgeIndex].m_iBC_BOSS_MONSTER_KILL_COUNT		= 0;
	m_BridgeData[iBridgeIndex].m_iBC_BOSS_MONSTER_SUCCESS_MSG_COUNT	= 0;
	m_BridgeData[iBridgeIndex].m_btBC_QUEST_ITEM_NUMBER				= 0;
	m_BridgeData[iBridgeIndex].m_dwBC_TICK_DOOR_OPEN				= -1;
	m_BridgeData[iBridgeIndex].m_nBC_QUESTITEM_SERIAL				= -1;
	m_BridgeData[iBridgeIndex].m_iBC_QUEST_ITEM_USER_INDEX			= -1;
	m_BridgeData[iBridgeIndex].m_iMISSION_SUCCESS					= -1;
	m_BridgeData[iBridgeIndex].m_iBC_NOTIFY_COUNT					= -1;
	m_BridgeData[iBridgeIndex].m_bCASTLE_DOOR_LIVE					= TRUE;
	m_BridgeData[iBridgeIndex].m_bBC_REWARDED						= FALSE;
	m_BridgeData[iBridgeIndex].m_bBC_MSG_BEFORE_ENTER				= FALSE;
	m_BridgeData[iBridgeIndex].m_bBC_MSG_BEFORE_PLAY				= FALSE;
	m_BridgeData[iBridgeIndex].m_bBC_MSG_BEFORE_END					= FALSE;
	m_BridgeData[iBridgeIndex].m_bBC_MSG_BEFORE_QUIT				= FALSE;
	m_BridgeData[iBridgeIndex].m_bBC_CAN_ENTER						= FALSE;
	m_BridgeData[iBridgeIndex].m_bBC_CAN_PARTY						= FALSE;
	m_BridgeData[iBridgeIndex].m_bBC_PLAY_START						= FALSE;
	m_BridgeData[iBridgeIndex].m_bBC_MONSTER_KILL_COMPLETE			= FALSE;
	m_BridgeData[iBridgeIndex].m_bBC_BOSS_MONSTER_KILL_COMPLETE		= FALSE;

	m_BridgeData[iBridgeIndex].m_bBC_DOOR_TERMINATE_COMPLETE		= FALSE;
	

	m_BridgeData[iBridgeIndex].m_iExtraEXP_Kill_Door_Index			= -10;
	m_BridgeData[iBridgeIndex].m_iExtraEXP_Kill_Door_Party			= -10;
	m_BridgeData[iBridgeIndex].m_iExtraEXP_Kill_Statue_Index		= -10;
	m_BridgeData[iBridgeIndex].m_iExtraEXP_Kill_Statue_Party		= -10;
	m_BridgeData[iBridgeIndex].m_iExtraEXP_Win_Quest_Index			= -10;
	m_BridgeData[iBridgeIndex].m_iExtraEXP_Win_Quest_Party			= -10;

	memset(m_BridgeData[iBridgeIndex].m_szKill_Door_CharName, '\0', MAX_IDSTRING+1);
	memset(m_BridgeData[iBridgeIndex].m_szKill_Status_CharName, '\0', MAX_IDSTRING+1);
	memset(m_BridgeData[iBridgeIndex].m_szWin_Quest_CharName, '\0', MAX_IDSTRING+1);

	memset(m_BridgeData[iBridgeIndex].m_szKill_Door_AccountID, '\0', MAX_IDSTRING+1);
	memset(m_BridgeData[iBridgeIndex].m_szKill_Status_AccountID, '\0', MAX_IDSTRING+1);
	memset(m_BridgeData[iBridgeIndex].m_szWin_Quest_AccountID, '\0', MAX_IDSTRING+1);
	
	for (INT i = 0 ; i < MAX_BLOODCASTLE_USER_COUNT ; i++) {
		if (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex != -1) {
			gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_iBloodCastleEXP = 0;
			gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleIndex = -1;
			gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleSubIndex = -1;
		}

		m_BridgeData[iBridgeIndex].m_UserData[i].m_iEXP					= 0;
		m_BridgeData[iBridgeIndex].m_UserData[i].m_iScore				= 0;
		m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex				= -1;
		m_BridgeData[iBridgeIndex].m_UserData[i].m_iUserState			= BC_USER_ALIVE;
		m_BridgeData[iBridgeIndex].m_UserData[i].m_bSendQuitMsg			= false;
		m_BridgeData[iBridgeIndex].m_UserData[i].m_bLiveWhenDoorBreak	= false;


		
	}
}


// 0x00493200
void CBloodCastle::SetState(int iBridgeIndex, int iBC_STATE)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	if ((iBC_STATE < BLOODCASTLE_STATE_NONE) || (iBC_STATE > BLOODCASTLE_STATE_PLAYEND))
		return;

	m_BridgeData[iBridgeIndex].m_iBC_STATE = iBC_STATE;

	switch(m_BridgeData[iBridgeIndex].m_iBC_STATE) {
	case BLOODCASTLE_STATE_NONE :
		SetState_None(iBridgeIndex);
		break;
	case BLOODCASTLE_STATE_CLOSED :
		SetState_Closed(iBridgeIndex);
		break;
	case BLOODCASTLE_STATE_PLAYING :
		SetState_Playing(iBridgeIndex);
		break;
	case BLOODCASTLE_STATE_PLAYEND :
		SetState_PlayEnd(iBridgeIndex);
		break;
	default:
		break;
	}
}


// 0x00493300
void CBloodCastle::Run()					// 초 단위로 시간을 깍는다.
{
	if (m_bBC_EVENT_ENABLE) {
	
		for (INT i = 0 ; i < MAX_BLOODCASTLE_BRIDGE_COUNT ; i++) {
			switch (m_BridgeData[i].m_iBC_STATE) {
			case BLOODCASTLE_STATE_NONE :
				ProcState_None(i);
				break;
			case BLOODCASTLE_STATE_CLOSED :
				ProcState_Closed(i);
				break;
			case BLOODCASTLE_STATE_PLAYING :
				ProcState_Playing(i);
				break;
			case BLOODCASTLE_STATE_PLAYEND :
				ProcState_PlayEnd(i);
				break;
			default:
				break;
			}
		}

	}
}


// 0x004933E0
void CBloodCastle::ProcState_None(int iBridgeIndex)
{
	
}


// 0x00493400
void CBloodCastle::ProcState_Closed(int iBridgeIndex)
{
//	INT iTICK_SEC = (GetTickCount() - m_BridgeData[iBridgeIndex].m_iBC_TICK_COUNT) / 1000;
	INT iTICK_MSEC = (GetTickCount() - m_BridgeData[iBridgeIndex].m_iBC_TICK_COUNT);
	
	if (iTICK_MSEC >= 1000) {
		m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC -= iTICK_MSEC;
		m_BridgeData[iBridgeIndex].m_iBC_TICK_COUNT = GetTickCount();

		if (g_bBloodCastle) {
			if ( (m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC <= m_iBC_TIME_MIN_OPEN * 60 * 1000) && (! m_BridgeData[iBridgeIndex].m_bBC_CAN_ENTER) ) {
				// 이제부터 블러드캐슬에 입장과 파티가 가능하다.
				m_BridgeData[iBridgeIndex].m_bBC_CAN_ENTER = true;
				m_BridgeData[iBridgeIndex].m_bBC_CAN_PARTY = true;
			}
			
			// 주의> . 공지가 잘 않될 수 있다. !!
			if ((m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC <= m_iBC_TIME_MIN_OPEN * 60 * 1000) && (m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC > 0) && (m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC / (60*1000) != m_BridgeData[iBridgeIndex].m_iBC_NOTIFY_COUNT )) {	
				m_BridgeData[iBridgeIndex].m_iBC_NOTIFY_COUNT = m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC / (60*1000);

				// 입장 가능시간부터 1분마다 공지한다.
				if (!iBridgeIndex) {
					// 다하면 너무 많으니 1번 다리만 대표로 => 접속한 모든 사용자들에게
					PMSG_NOTICE	pNotice;

					pNotice.type = 0;
					wsprintf(pNotice.Notice, lMsg.Get(1160), m_BridgeData[iBridgeIndex].m_iBC_NOTIFY_COUNT + 1);		// "블러드캐슬 입장까지 %d 분 남았습니다."
					PHeadSetB((LPBYTE)&pNotice, 0x0D, 4+(strlen(pNotice.Notice)+1));
					SendAllUserAnyMsg ((LPBYTE) &pNotice, pNotice.h.size);
				}
			}

			if ((m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC <= 30 * 1000) && (m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC > 0) && (!m_BridgeData[iBridgeIndex].m_bBC_MSG_BEFORE_ENTER)) {
				m_BridgeData[iBridgeIndex].m_bBC_MSG_BEFORE_ENTER = true;

				if (!iBridgeIndex) {
					// 다하면 너무 많으니 1번 다리만 대표로 => 접속한 모든 사용자들에게
					PMSG_SET_DEVILSQUARE pMsg;
					PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof( pMsg ));
					pMsg.Type = BC_MSG_BEFORE_ENTER;

					for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
					{
						if( gObj[n].Connected == 3 && (gObj[n].Type == OBJTYPE_CHARACTER) )
						{
							if (!CHECK_BLOODCASTLE(gObj[n].MapNumber)
								)		// 블러드캐슬에 접속하지 않은 사람들만 골라서 보낸다.
								DataSend(n, (LPBYTE)&pMsg, pMsg.h.size);
						}
					}
				}
			}
		}
	}

	if (m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC <= 0) {
		if (g_bBloodCastle)
			SetState (iBridgeIndex, BLOODCASTLE_STATE_PLAYING);
		else
			SetState (iBridgeIndex, BLOODCASTLE_STATE_CLOSED);
	}

}


// 0x004938C0
void CBloodCastle::ProcState_Playing(int iBridgeIndex)
{
//	INT iTICK_SEC = (GetTickCount() - m_BridgeData[iBridgeIndex].m_iBC_TICK_COUNT) / 1000;
	INT iTICK_MSEC = (GetTickCount() - m_BridgeData[iBridgeIndex].m_iBC_TICK_COUNT);
	
	if (iTICK_MSEC >= 1000) {
		m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC -= iTICK_MSEC;
		m_BridgeData[iBridgeIndex].m_iBC_TICK_COUNT = GetTickCount();

		if ((m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC <= (m_iBC_TIME_MIN_PLAY * 60 - BC_MAX_START_WAIT_TERM + 30) * 1000) && (!m_BridgeData[iBridgeIndex].m_bBC_MSG_BEFORE_PLAY)) {
			m_BridgeData[iBridgeIndex].m_bBC_MSG_BEFORE_PLAY = true;
			PMSG_SET_DEVILSQUARE pMsg;
			PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof( pMsg ));
			pMsg.Type = BC_MSG_BEFORE_PLAY;
			SendBridgeAnyMsg ((LPBYTE)&pMsg, sizeof( pMsg ), iBridgeIndex);
		}

		if (m_BridgeData[iBridgeIndex].m_bBC_MONSTER_KILL_COMPLETE) {
			if (m_BridgeData[iBridgeIndex].m_dwBC_TICK_DOOR_OPEN != -1) {
				if (GetTickCount() > m_BridgeData[iBridgeIndex].m_dwBC_TICK_DOOR_OPEN) {
					// 이제 BC_MAX_TICK_DOOR_OPEN 초가 지났다 -> 성문앞 다리속성 바꾸어라
					ReleaseCastleBridge(iBridgeIndex);						
					SendCastleBridgeBlockInfo(iBridgeIndex, false);
					LogAddTD ("[Blood Castle] (%d) Bridge Change Bridge Attribute -> Open", iBridgeIndex+1);

					m_BridgeData[iBridgeIndex].m_dwBC_TICK_DOOR_OPEN = -1;

				}
			}
		}

		if ((m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC <= (m_iBC_TIME_MIN_PLAY * 60 - BC_MAX_START_WAIT_TERM) * 1000) && (!m_BridgeData[iBridgeIndex].m_bBC_PLAY_START)) {
			// 경기시간 재설정
			m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC = m_iBC_TIME_MIN_PLAY * 60 * 1000;		// BLOODCASTLE_STATE_PLAYING -> BLOODCASTLE_STATE_PLAYEND 까지의 남은 시간
			m_BridgeData[iBridgeIndex].m_bBC_CAN_PARTY = false;

			// 이벤트 시작 메시지 필요!!
			PMSG_NOTICE	pNotice;

			pNotice.type = 0;
			wsprintf(pNotice.Notice, lMsg.Get(1161), iBridgeIndex + 1);				// "제 %d 블러드 캐슬 퀘스트가 시작되었습니다."
			PHeadSetB((LPBYTE)&pNotice, 0x0D, 4+(strlen(pNotice.Notice)+1));
			SendBridgeAnyMsg ((LPBYTE)&pNotice, pNotice.h.size, iBridgeIndex);


			// 다리의 입구속성을 해제하고 전체 인원에게 입구상태 속성의 해제를 알린다.
			ReleaseCastleEntrance(iBridgeIndex);
			SendCastleEntranceBlockInfo(iBridgeIndex, false);

			m_BridgeData[iBridgeIndex].m_bBC_PLAY_START = true;
			SetMonster(iBridgeIndex);

			
			// 다리의 전체 인원에게 상태를 보내준다.
			SendNoticeState(iBridgeIndex, BC_STATE_START);

			LogAddTD ("[Blood Castle] (%d) Blood Castle Quest Start", iBridgeIndex+1);
		}


		if ((m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC <= 30 * 1000) && (m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC > 0) && (!m_BridgeData[iBridgeIndex].m_bBC_MSG_BEFORE_END)) {
			m_BridgeData[iBridgeIndex].m_bBC_MSG_BEFORE_END = true;
			PMSG_SET_DEVILSQUARE pMsg;
			PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof( pMsg ));
			pMsg.Type = BC_MSG_BEFORE_END;
			SendBridgeAnyMsg ((LPBYTE)&pMsg, sizeof( pMsg ), iBridgeIndex);
		}


		if (CheckEveryUserDie(iBridgeIndex)) {
			// 만약 전원 사망했다면 실패 메시지를 보낸다.
			PMSG_NOTICE	pNotice;
			
			pNotice.type = 0;
			wsprintf(pNotice.Notice, lMsg.Get(1162));								// "블러드 캐슬로의 잠입은 실패했습니다."
			PHeadSetB((LPBYTE)&pNotice, 0x0D, 4+(strlen(pNotice.Notice)+1));
			SendBridgeAnyMsg ((LPBYTE)&pNotice, pNotice.h.size, iBridgeIndex);

			LogAddTD ("[Blood Castle] (%d) Blood Castle Quest Fail Result -> Destroy Castle Door [%s][%s]", 
				iBridgeIndex+1, 
				m_BridgeData[iBridgeIndex].m_szKill_Door_AccountID,
				m_BridgeData[iBridgeIndex].m_szKill_Door_CharName
				);
			LogAddTD ("[Blood Castle] (%d) Blood Castle Quest Fail Result -> Destroy Saint Status [%s][%s]",
				iBridgeIndex+1, 
				m_BridgeData[iBridgeIndex].m_szKill_Door_AccountID,
				m_BridgeData[iBridgeIndex].m_szKill_Status_CharName
				);

			// 실패는 했지만 점수는 준다.
			GiveReward_Fail(iBridgeIndex);
			
			SetState (iBridgeIndex, BLOODCASTLE_STATE_CLOSED);

			LogAddTD ("[Blood Castle] (%d) Blood Castle Quest Failed -> Every User Out", iBridgeIndex+1);
		}
		else {
			if (m_BridgeData[iBridgeIndex].m_bBC_PLAY_START) {
				// 아니고 경기 진행중이라면 현재 상태를 계속 보내준다.
				if ( !m_BridgeData[iBridgeIndex].m_bBC_DOOR_TERMINATE_COMPLETE || m_BridgeData[iBridgeIndex].m_bBC_BOSS_MONSTER_KILL_COMPLETE )
					SendNoticeState(iBridgeIndex, BC_STATE_PLAY);
				else
					SendNoticeState(iBridgeIndex, BC_STATE_PLAY_BOSS);
			}
		}

	}

	if (m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC <= 0) {
		if (!m_BridgeData[iBridgeIndex].m_bBC_REWARDED) {
			LogAddTD ("[Blood Castle] (%d) Blood Castle Quest Fail Result -> Destroy Castle Door [%s][%s]", 
				iBridgeIndex+1, 
				m_BridgeData[iBridgeIndex].m_szKill_Door_AccountID,
				m_BridgeData[iBridgeIndex].m_szKill_Door_CharName
				);
			LogAddTD ("[Blood Castle] (%d) Blood Castle Quest Fail Result -> Destroy Saint Status [%s][%s]",
				iBridgeIndex+1, 
				m_BridgeData[iBridgeIndex].m_szKill_Door_AccountID,
				m_BridgeData[iBridgeIndex].m_szKill_Status_CharName
				);

			// 실패는 했지만 점수는 준다.
			GiveReward_Fail(iBridgeIndex);

			LogAddTD ("[Blood Castle] (%d) Blood Castle Quest Failed -> Time Out", iBridgeIndex+1);
		}

		SetState (iBridgeIndex, BLOODCASTLE_STATE_PLAYEND);
	}
}


// 0x00494020
void CBloodCastle::ProcState_PlayEnd(int iBridgeIndex)
{
//	INT iTICK_SEC = (GetTickCount() - m_BridgeData[iBridgeIndex].m_iBC_TICK_COUNT) / 1000;
	INT iTICK_MSEC = (GetTickCount() - m_BridgeData[iBridgeIndex].m_iBC_TICK_COUNT);
	
	if (iTICK_MSEC >= 1000) {
		m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC -= iTICK_MSEC;
		m_BridgeData[iBridgeIndex].m_iBC_TICK_COUNT = GetTickCount();

		if ((m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC <= 30*1000) && (m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC > 0) && (!m_BridgeData[iBridgeIndex].m_bBC_MSG_BEFORE_QUIT)) {
			m_BridgeData[iBridgeIndex].m_bBC_MSG_BEFORE_QUIT = true;
			PMSG_SET_DEVILSQUARE pMsg;
			PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof( pMsg ));
			pMsg.Type = BC_MSG_BEFORE_QUIT;
			SendBridgeAnyMsg ((LPBYTE)&pMsg, sizeof( pMsg ), iBridgeIndex);
		}
	}

	if (m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC <= 0) {
		SetState (iBridgeIndex, BLOODCASTLE_STATE_CLOSED);
	}
}


// 0x004941A0
void CBloodCastle::SetState_None(int iBridgeIndex)
{
	// 현재 진행중인 이벤트를 중지하고 초기화 함 (갑자기 이벤트를 중지시켜야 할 때 사용한다.)
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC	= -1;
	m_BridgeData[iBridgeIndex].m_iBC_TICK_COUNT		= -1;

	SendNoticeState(iBridgeIndex, BC_STATE_END);

	ClearBridgeData(iBridgeIndex);

	ClearMonster(iBridgeIndex, true);

	// 혹시 블러드캐슬에 남아있는 사람이 있으면 모두 데비아스로 이동시킨다.
	for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
	{
		if( (gObj[n].MapNumber == MAP_INDEX_BLOODCASTLE1 + iBridgeIndex) && (gObj[n].Connected == 3) )
		{					
			gObjMoveGate(n, 22);
		}
	}

	// 문의 속성 상태를 벽으로 막아놓는다.
	BlockCastleDoor(iBridgeIndex);
}


// 0x004942E0
void CBloodCastle::SetState_Closed(int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	SendNoticeState(iBridgeIndex, BC_STATE_END);

	ClearBridgeData(iBridgeIndex);

	ClearMonster(iBridgeIndex, true);

	CheckAngelKingExist (iBridgeIndex);				// 대천사가 존재하는지 체크 -> 없으면 만든다.

//	BlockSector(iBridgeIndex + MAP_INDEX_BLOODCASTLE1, 13,	77,	15,	78);		// !!> 단지 테스트임 -> 성문 안밖의 몬스터 이동이 격리됨

	// 혹시 블러드캐슬에 남아있는 사람이 있으면 절대무기가 있는지 찾아서 지우고 모두 데비아스로 이동시킨다.
	for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
	{
		if( (gObj[n].MapNumber == MAP_INDEX_BLOODCASTLE1 + iBridgeIndex) && (gObj[n].Connected > 2) )
		{
			SearchUserDeleteQuestItem(n);			
			gObjMoveGate(n, 22);
		}
	}

	// 문의 속성 상태를 벽으로 막아놓는다.
	BlockCastleDoor(iBridgeIndex);
	// 문앞 다리의 속성 상태를 벽으로 막아놓는다.
	BlockCastleBridge(iBridgeIndex);
	// 다리앞 입구의 속성 상태를 뚫림으로 막아놓는다.
	BlockCastleEntrance(iBridgeIndex);

	CheckSync(iBridgeIndex);						// BLOODCASTLE_STATE_CLOSED -> BLOODCASTLE_STATE_PLAYING 까지의 남은 시간을 계산해줌

	LogAddTD("[Blood Castle] (%d) SetState CLOSED", iBridgeIndex+1);
}


// 0x00494440
void CBloodCastle::SetState_Playing(int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	m_BridgeData[iBridgeIndex].m_bBC_CAN_ENTER = false;
	m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC = m_iBC_TIME_MIN_PLAY * 60 * 1000;			// BLOODCASTLE_STATE_PLAYING -> BLOODCASTLE_STATE_PLAYEND 까지의 남은 시간
	
	
	PMSG_NOTICE	pNotice;

	pNotice.type = 1;
	wsprintf(pNotice.Notice, lMsg.Get(1163), iBridgeIndex + 1, BC_MAX_START_WAIT_TERM);		// "제 %d 블러드 캐슬의 퀘스트 시작은 %d 초 후 입니다."
	PHeadSetB((LPBYTE)&pNotice, 0x0D, 4+(strlen(pNotice.Notice)+1));

	SendBridgeAnyMsg ((LPBYTE) &pNotice, pNotice.h.size, iBridgeIndex);

	PMSG_SERVERCMD	ServerCmd;
	PHeadSubSetB((LPBYTE)&ServerCmd, 0xF3, 0x40, sizeof(ServerCmd));			
	ServerCmd.CmdType = 1;
	ServerCmd.X = 45;
	ServerCmd.Y = 0;
	SendBridgeAnyMsg ((LPBYTE) &ServerCmd, ServerCmd.h.size, iBridgeIndex);

	// 블러드캐슬에 남아있는 사람이 있으면 절대무기가 있는지 찾아서 지운다.
	for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++)
	{
		if( (gObj[n].MapNumber == MAP_INDEX_BLOODCASTLE1 + iBridgeIndex) && (gObj[n].Connected > 2) ) {
			SearchUserDeleteQuestItem(n);
		}
	}

	LogAddTD("[Blood Castle] (%d) SetState PLAYING", iBridgeIndex+1);
}


// 0x00494680
void CBloodCastle::SetState_PlayEnd(int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	SendNoticeState(iBridgeIndex, BC_STATE_END);

	ClearMonster(iBridgeIndex, false);

	m_BridgeData[iBridgeIndex].m_bBC_CAN_ENTER = false;
	m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC = m_iBC_TIME_MIN_REST * 60 * 1000;		// BLOODCASTLE_STATE_PLAYEND -> BLOODCASTLE_STATE_CLOSED 까지의 남은 시간

	LogAddTD("[Blood Castle] (%d) SetState PLAYEND", iBridgeIndex+1);

	for (int n=0 ; n < MAX_BLOODCASTLE_USER_COUNT ; n++) {
		if (CHECK_LIMIT(m_BridgeData[iBridgeIndex].m_UserData[n].m_iIndex, MAX_OBJECT)) {
			SearchUserDeleteQuestItem(m_BridgeData[iBridgeIndex].m_UserData[n].m_iIndex);
		}
	}

//	테스트 !! - 자신이 획특한 경험치를 보내줌
//	SendNoticeScore(iBridgeIndex);
}


// 0x00494810
int CBloodCastle::GetCurrentState(int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return -1;

	return m_BridgeData[iBridgeIndex].m_iBC_STATE;
}


// 0x00494880
int CBloodCastle::GetCurrentRemainSec(int iBridgeIndex)
{
	return m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC / 1000;
}


// 0x004948C0
int CBloodCastle::CheckEnterLevel (int iIndex, int iLevel)		// 해당 사용자가 블러드 캐슬에 입장할 수 있는지 확인
{
	if(!CHECK_LIMIT( iIndex, MAX_OBJECT ) )
		return 2;

	if ((gObj[iIndex].Type != OBJTYPE_CHARACTER) || (gObj[iIndex].Connected <= 2))
		return 2;


	if (gObj[iIndex].Class == CLASS_MAGUMSA) {
		if ( (gObj[iIndex].Level >= g_sttBLOODCASTLE_LEVEL[iLevel-1].iLOWER_BOUND_MAGUMSA) && (gObj[iIndex].Level <= g_sttBLOODCASTLE_LEVEL[iLevel-1].iUPPER_BOUND_MAGUMSA))
			return 0;		// 갈수있다.
		else if (gObj[iIndex].Level < g_sttBLOODCASTLE_LEVEL[iLevel-1].iLOWER_BOUND_MAGUMSA)
			return -1;		// 내 레벨이 낮다.
		else if (gObj[iIndex].Level > g_sttBLOODCASTLE_LEVEL[iLevel-1].iUPPER_BOUND_MAGUMSA)
			return 1;		// 내 레벨이 높다.
	}
	else {
		if ( (gObj[iIndex].Level >= g_sttBLOODCASTLE_LEVEL[iLevel-1].iLOWER_BOUND) && (gObj[iIndex].Level <= g_sttBLOODCASTLE_LEVEL[iLevel-1].iUPPER_BOUND))
			return 0;		// 갈수있다.
		else if (gObj[iIndex].Level < g_sttBLOODCASTLE_LEVEL[iLevel-1].iLOWER_BOUND)
			return -1;		// 내 레벨이 낮다.
		else if (gObj[iIndex].Level > g_sttBLOODCASTLE_LEVEL[iLevel-1].iUPPER_BOUND)
			return 1;		// 내 레벨이 높다.
	}

	return 2;
}


// 0x00494B00
bool CBloodCastle::BloodCastleChaosMix (int iIndex, int iLEVEL)		// 블러드캐슬 입장권 (투망) 조합을 시작한다.
{
	if(!CHECK_LIMIT( iIndex, MAX_OBJECT ) )
		return false;
	
	if(!CHECK_BLOODCASTLE( iLEVEL - 1 + MAP_INDEX_BLOODCASTLE1 ) )
		return false;
	
	BOOL bMIX_RESULT=FALSE;		// 조합의 결과가 성공인지 실패인지 ?
	
	PMSG_CHAOSMIXRESULT	pMsg;
	PHeadSetB((LPBYTE)&pMsg, 0x86, sizeof( pMsg ));
	pMsg.Result		= 0x00;
	
	gObj[iIndex].ChaosLock = TRUE;
	LogAddTD("[Blood Castle] 투명망토 Mix Chaos Mix Start (Account:%s, Name:%s, Level:%d)", 
		gObj[iIndex].AccountID, 
		gObj[iIndex].Name, 
		iLEVEL);

	LogChaosItem(&gObj[iIndex], "투명망토 Mix");
	
	INT iMIX_SUCCESS_RATE = g_iBC_ChoasMixSuccessRate[iLEVEL-1];
	if ( (iMIX_SUCCESS_RATE < 0) || (iMIX_SUCCESS_RATE > 100) ) {
		// 성공확률 요류 (자체오류 ->  거의 나올 확률은 없다.)
		DataSend( iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		LogAddTD("[Blood Castle] 투명망토 Mix Chaos Mix Failed - MixRate Out of Bound (Account:%s, Name:%s, Level:%d)",
			gObj[iIndex].AccountID, 
			gObj[iIndex].Name, 
			iLEVEL
			);
		return FALSE;
	}
	


	
	INT iMIX_NEED_MONEY = g_iBC_ChoasMixMoney[iLEVEL-1];
	

	if ( iMIX_NEED_MONEY < 0 ) {
		// 돈 오류 (자체오류 ->  거의 나올 확률은 없다.)
		DataSend( iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		LogAddTD("[Blood Castle] 투명망토 Mix Chaos Mix Failed - MixMoney < 0 (Account:%s, Name:%s, Level:%d)", 
			gObj[iIndex].AccountID, 
			gObj[iIndex].Name, 
			iLEVEL
			);
		return FALSE;
	}
	
	if( (gObj[iIndex].Money - iMIX_NEED_MONEY) < 0 )
	{
		// 돈이 모자르다. (0x86, Result: 0x0B 로 알림)
		pMsg.Result	= 0x0B;
		DataSend( iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		LogAddTD("[Blood Castle] 투명망토 Mix Chaos Mix Failed - Not Enough Money (Account:%s, Name:%s, Level:%d)", 
			gObj[iIndex].AccountID, 
			gObj[iIndex].Name, 
			iLEVEL
			);
		return FALSE;
	}
	
	gObj[iIndex].Money -= iMIX_NEED_MONEY;
	GCMoneySend(iIndex, gObj[iIndex].Money);
	
	if (rand()%100 < iMIX_SUCCESS_RATE) {
		// 확률이 적용되어 조합에 성공했다. => 만들어 진다.
		int iItemType  = MAKE_ITEMNUM(13, 18);
		ItemSerialCreateSend(iIndex, 255, 0, 0, iItemType, iLEVEL, 255, 0, 0, 0);
		bMIX_RESULT = TRUE;	// SECURITY FIX (2026-12-03): the cloak is on its way; the caller keeps ChaosLock (audit N4)

		LogAddTD("[투명망토 Mix] [%s][%s] CBMix Success %d Money : %d-%d", 
			   gObj[iIndex].AccountID, gObj[iIndex].Name, 
			   iMIX_SUCCESS_RATE, gObj[iIndex].Money, iMIX_NEED_MONEY);
	}
	else {
		// 조합에 실패했다.
		ChaosBoxInit(&gObj[iIndex]);
		GCUserChaosBoxSend(&gObj[iIndex]);
		DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		LogAddTD("[투명망토 Mix] [%s][%s] CBMix Fail %d Money : %d-%d",  
			   gObj[iIndex].AccountID, gObj[iIndex].Name, 
			   iMIX_SUCCESS_RATE, gObj[iIndex].Money, iMIX_NEED_MONEY);
		
	}
	
	gObjInventoryCommit(iIndex);
	
	// SECURITY FIX (2026-12-03): true only when an item was requested from the DataServer (ChaosLock stays
	// until it arrives); false when the mix ended here and the caller may release the lock (audit N4)
	return (bMIX_RESULT == TRUE);
}


// 0x00494F80
int CBloodCastle::CheckChoasMixItem	(int iIndex)		// 해당 사용자가 투명망토를 만들 재료 (대천사의서, 블러드본) 를 가지고 있는지 확인 (0 이면 없음 / 1 ~ 7 은 각 레벨의 재료) / 8 은 다른아이템 발견 / 9는 레벨 않맞음 / 10은 혼석없음 / 11은 아이템중 하나 없음 / 12는 이벤트아이템이 너무 많음 / 13은 돈이 모자르다. / 14 은 내 레벨이 낮다.
{
	if(!CHECK_LIMIT( iIndex, MAX_OBJECT ) )
		return 0;

	INT iCHAOS_MIX_LEVEL = 0;					// 몇레벨의 입장권을 생산할 수 있는가 ?

	BOOL bIsChaosGemExist = FALSE;				// 혼돈의 보석이 있는지 ?
	BOOL bIsAngelKingPaperExist = FALSE;		// 대천사의서가 있는지 ?
	BOOL bIsBloodBoneExist = FALSE;				// 블러드본이 있는지 ?
	BOOL bIsOtherItemExist = FALSE;				// 다른 아이템이 존재하는지 ?

	INT iEventItemCount = 0;

	INT iAngelKingPaperLevel = 0;
	INT iBloodBoneLevel = 0;


	for( int i=0; i<MAX_CHAOSBOXITEMS; i++)
	{
		if( gObj[iIndex].pChaosBox[i].IsItem() == TRUE )
		{
			if( gObj[iIndex].pChaosBox[i].m_Type == MAKE_ITEMNUM(12, 15) )
			{	// 혼돈의 보석
				bIsChaosGemExist = TRUE;
			}
			else if( gObj[iIndex].pChaosBox[i].m_Type == MAKE_ITEMNUM(13, 16) )
			{	// 대천사의 서
				INT iITEM_LEVEL = gObj[iIndex].pChaosBox[i].m_Level;

				iEventItemCount++;
				bIsAngelKingPaperExist = TRUE;

				iAngelKingPaperLevel = iITEM_LEVEL;
			}
			else if( gObj[iIndex].pChaosBox[i].m_Type == MAKE_ITEMNUM(13, 17) )
			{	// 블러드 본
				INT iITEM_LEVEL = gObj[iIndex].pChaosBox[i].m_Level;

				iEventItemCount++;
				bIsBloodBoneExist = TRUE;

				iBloodBoneLevel = iITEM_LEVEL;
			}
			else
			{	// 이외의 아이템이 올려져 있다
				bIsOtherItemExist = TRUE;
			}
		}		
	}


	if (bIsOtherItemExist) {
		return 8;		// 다른 아이템 발견 -> 기존의 카오스 시스템으로 넘긴다.
	}

	if ((!bIsAngelKingPaperExist) && (!bIsBloodBoneExist)) {
		return 0;		// 블러드캐슬이 아닌 다른 조합일 수 있으므로 넘어간다.
	}

	else if ((!bIsAngelKingPaperExist) || (!bIsBloodBoneExist)) {
		return 11;		// 대천사의서, 블러드본 중 하나가 없음
	}

	if (iEventItemCount > 2) {
		return 12;		// 이벤트 아이템이 너무 많다.
	}


	if (iAngelKingPaperLevel != iBloodBoneLevel) {
		return 9;		// 아이템 레벨이 맞지 않음
	}
	else {
		if (!CHECK_LIMIT(iAngelKingPaperLevel-1, MAX_BLOODCASTLE_BRIDGE_COUNT)) 
			return 9;

		if (!CHECK_LIMIT(iBloodBoneLevel-1, MAX_BLOODCASTLE_BRIDGE_COUNT))
			return 9;
	}


	// 0.96.40 (0x00494F80): with both items at level 1 the Jewel of Chaos is not required
	if ((iAngelKingPaperLevel == 1) && (iBloodBoneLevel == 1)) {
		bIsChaosGemExist = TRUE;
	}

	if (!bIsChaosGemExist) {
		return 10;		// 혼석 없음
	}

	// 블러드캐슬 카오스 조합을 할 수 있는 최소레벨 체크
	if (gObj[iIndex].Class == CLASS_MAGUMSA) {
		if (gObj[iIndex].Level < g_sttBLOODCASTLE_LEVEL[0].iLOWER_BOUND_MAGUMSA) {
			return 14;
		}
	}
	else {
		if (gObj[iIndex].Level < g_sttBLOODCASTLE_LEVEL[0].iLOWER_BOUND) {
			return 14;
		}
	}

	if (bIsChaosGemExist && bIsAngelKingPaperExist && bIsBloodBoneExist) {
		// 모든 조건이 일치하므로 대천사의서 레벨을 보냄 (블러드본의 레벨도 상관없음)
		return iAngelKingPaperLevel;	
	}

	return 0;			// 그외의 예상치 못한 다른 오류
}


// 0x00495350
int CBloodCastle::CheckEnterItem (int iIndex)					// 해당 사용자가 블러드 캐슬에 입장할 수 있는 아이템 (투명망토) 이 있는지 확인
{
	INT iITEM_LEVEL = 0;

	if(!CHECK_LIMIT( iIndex, MAX_OBJECT ) )
		return 0;

	if ((gObj[iIndex].Type != OBJTYPE_CHARACTER) || (gObj[iIndex].Connected <= 2))
		return 0;

	for(int x=0; x<MAX_INVENTORY; x++)
	{
		if( gObj[iIndex].pInventory[x].IsItem() == TRUE )
		{
			if( gObj[iIndex].pInventory[x].m_Type == MAKE_ITEMNUM(13, 18) )		// 투명방토가 존재한다면
			{
				iITEM_LEVEL = gObj[iIndex].pInventory[x].m_Level;				// 아이템 레벨을 얻는다.
				if (!CHECK_LIMIT(iITEM_LEVEL, 8))
					iITEM_LEVEL = 0;

				if (iITEM_LEVEL)	return iITEM_LEVEL;
			}
		}
	}

	return iITEM_LEVEL;
}


// 0x004954E0
int CBloodCastle::CheckQuestItem (int iIndex)					// 해당 사용자가 블러드 캐슬의 퀘스트 아이템 중 하나를 기지고 있는지 확인
{
	INT iITEM_LEVEL = -1;

	if (!CHECK_LIMIT(iIndex, MAX_OBJECT))
		return -1;

	if (!CHECK_BLOODCASTLE(gObj[iIndex].MapNumber))
		return -1;

	if (m_BridgeData[gObj[iIndex].MapNumber - MAP_INDEX_BLOODCASTLE1].m_nBC_QUESTITEM_SERIAL == -1)
		return -1;

	if ((gObj[iIndex].Type != OBJTYPE_CHARACTER) || (gObj[iIndex].Connected <= 2))
		return -1;

	for(int x=0; x<MAX_INVENTORY; x++)
	{
		if( gObj[iIndex].pInventory[x].IsItem() == TRUE )
		{
			if( gObj[iIndex].pInventory[x].m_Type == MAKE_ITEMNUM(13, 19) )		// 대천사 시리즈가 존재한다면
			{
				if (gObj[iIndex].pInventory[x].m_Number == m_BridgeData[gObj[iIndex].MapNumber - MAP_INDEX_BLOODCASTLE1].m_nBC_QUESTITEM_SERIAL) {
					// 저장된 시리얼 번호까지 같다면
					iITEM_LEVEL = gObj[iIndex].pInventory[x].m_Level;			// 아이템 레벨을 얻는다.

					if ((iITEM_LEVEL < 0) || (iITEM_LEVEL > 2))
						iITEM_LEVEL = -1;

					break;
				}
			}
		}
	}

	return iITEM_LEVEL;
}


// 0x00495730
bool CBloodCastle::CheckWalk (int iIndex, int iMoveX, int iMoveY)
{
	if(!CHECK_LIMIT( iIndex, MAX_OBJECT ) )
		return false;

	if(!CHECK_BLOODCASTLE(gObj[iIndex].MapNumber) )
		return false;

	if ((gObj[iIndex].Type != OBJTYPE_CHARACTER) || (gObj[iIndex].Connected <= 2))
		return false;
	
	if (this->GetCurrentState(gObj[iIndex].MapNumber) == BLOODCASTLE_STATE_CLOSED) {	// 경기시작 직전이고 (BLOODCASTLE_STATE_CLOSED -> 바뀌어야 함!!)
//		if (CHECK_BLOODCASTLE(gObj[iIndex].MapNumber)) {								// 블러드 캐슬 안이라면
			
		BYTE attr = MapC[gObj[iIndex].MapNumber].GetAttr(iMoveX, iMoveY);

		if( ((attr&MAP_ATTR_SAFTYZONE) != MAP_ATTR_SAFTYZONE) )			// 안전지대가 아니라면
			return true;					// 단지 조건에 맞다는 뜻이다. (1>.경기직전, 2>.블러드캐슬안, 3>.안전지대아님)
//		}
	}

	return false;
}


// 0x00495890
bool CBloodCastle::CheckCanEnter (int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return false;

	return m_BridgeData[iBridgeIndex].m_bBC_CAN_ENTER;
}


// 0x004958F0
bool CBloodCastle::CheckCanParty (int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return false;

	return m_BridgeData[iBridgeIndex].m_bBC_CAN_PARTY;
}


// 0x00495950
bool CBloodCastle::CheckQuestItemSerial (int iBridgeIndex, CMapItem * lpItem)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return false;

	if (m_BridgeData[iBridgeIndex].m_nBC_QUESTITEM_SERIAL == -1)
		return false;

	if( lpItem->IsItem() == TRUE )
	{
		if( lpItem->m_Type == MAKE_ITEMNUM(13, 19) )		// 대천사 시리즈가 존재한다면
		{
			INT iITEM_LEVEL = lpItem->m_Level;				// 아이템 레벨을 얻는다.

			if (CHECK_LIMIT(iITEM_LEVEL, 3)) {
				// 레벨은 일단 맞다.
				if (m_BridgeData[iBridgeIndex].m_nBC_QUESTITEM_SERIAL == lpItem->m_Number) {
					// 시리얼까지 맞다면 바로 이것이다.
					return true;
				}
			}
		}
	}

	return false;
}


// 0x00495A50
bool CBloodCastle::CheckPlayStart (int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return false;

	return m_BridgeData[iBridgeIndex].m_bBC_PLAY_START;
}


// 0x00495AB0
int CBloodCastle::GetRemainTime(int iBridgeIndex)
{
	INT iREMAIN_MINUTE = 0;

	if (this->GetCurrentState(iBridgeIndex) == BLOODCASTLE_STATE_CLOSED) {
		iREMAIN_MINUTE = (m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC / (60 * 1000) - m_iBC_TIME_MIN_OPEN);
	}
	else {
		struct tm * today;
		time_t ltime;

		time( &ltime );
		today = localtime( &ltime );

		switch(g_iBloodCastle_StartHour) {
		case 2 :	// 2시간마다 매 짝수시 30분
			{
				if( !(today->tm_hour%2) )
				{
					// 짝수시간
					if ((today->tm_min * 60 + today->tm_sec) >= 30 * 60) {
						// 30분을 넘겼다 -> 2시간 후의 30분을 기약
						iREMAIN_MINUTE = (((60*2 + 30) * 60) - (today->tm_min * 60 + today->tm_sec)) / 60;
					}
					else {
						// 30분을 아직 않넘겼다 -> 시간잡음
						iREMAIN_MINUTE  = ((30*60) - (today->tm_min * 60 + today->tm_sec)) / 60;
					}
				}
				else
				{
					// 홀수 시간대라면
					iREMAIN_MINUTE = ((30*60) - (today->tm_min * 60 + today->tm_sec)) / 60;
				}

				if( iREMAIN_MINUTE < 0 )
				{
					iREMAIN_MINUTE += 60;
				}
			}
			break;
		case 1 :	// 1시간마다 매시 30분
		default:
			{
				if ((today->tm_min * 60 + today->tm_sec) >= 30 * 60) {
					// 매시 30분을 넘겼다 -> 1시간 후의 30분을 기약
					iREMAIN_MINUTE = ((60*60) + (30*60) - (today->tm_min * 60 + today->tm_sec)) / 60;
				}
				else {
					// 매시 30분을 아직 않넘겼다 -> 시간잡음
					iREMAIN_MINUTE = ((30*60) - (today->tm_min * 60 + today->tm_sec)) / 60;
				}

				if( iREMAIN_MINUTE < 0 )
				{
					iREMAIN_MINUTE += 60;
				}
			}
			break;
		}
	}

	return iREMAIN_MINUTE;
}


// 0x00495CC0
void CBloodCastle::ClearMonster(int iBridgeIndex, bool bClearCastleDoor)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;
	
	for( int n=0; n<MAX_MONSTER; n++)
	{
		if (gObj[n].MapNumber == (MAP_INDEX_BLOODCASTLE1 + iBridgeIndex)) {	// 만약 특정 블러드 캐슬에 있다면 상태가 어떠하든지 상관없이 다 제거

			if (!bClearCastleDoor && (gObj[n].Class == 131))				// 만약에 성문을 없애지 말라고 하면 놔둔다.
				continue;
			if (gObj[n].Class == NPC_ANGELKING)										// 그래도 대천사는 뺀다
				continue;

			gObjDel(n);
		}
	}
}


// 0x00495DC0
void CBloodCastle::SetMonster(int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT)) {			// 인덱스를 벗어나면 무시
		return;
	}

	// 1 . 사용자 수로 우선 잡아야할 몬스터 수를 정한 후
	SetMonsterKillCount(iBridgeIndex);

	// !!> 테스트
//	m_BridgeData[iBridgeIndex].m_iBC_MONSTER_MAX_COUNT = 3;
	

	// 2 . 성문을 생성한다.
	int nCastleDoorPosNum = m_BridgeData[iBridgeIndex].m_nCastleDoorPosNum;

	BYTE btMonsterType = gMSetBase.m_Mp[nCastleDoorPosNum].m_Type;
	BYTE btMapNumber = gMSetBase.m_Mp[nCastleDoorPosNum].m_MapNumber;

	BYTE btBloodCastleIndex = btMapNumber - MAP_INDEX_BLOODCASTLE1;

	if (nCastleDoorPosNum != -1) {
		if (btMonsterType == 131) {											// 확실히 성문이 맞을때만 추가
			int result = gObjAdd();
			if( result >= 0 )
			{
				gObjSetPosMonster(result, nCastleDoorPosNum);
				gObjSetMonster(result, btMonsterType);
				
				gObj[result].m_cBloodCastleIndex = btBloodCastleIndex;
				gObj[result].m_ItemRate = m_iBC_NORMAL_ITEM_DROP;
				gObj[result].Dir = 1;
				gObj[result].m_PosNum = -1;
				gObj[result].Live	= 1;
				gObj[result].DieRegen = 0;
				gObj[result].m_State	= OBJST_CREATE;
				gObj[result].MaxRegenTime = 0;
				gObj[result].MaxLife	= m_BridgeData[btBloodCastleIndex].m_iCastleStatueHealth;
				gObj[result].Life		= m_BridgeData[btBloodCastleIndex].m_iCastleStatueHealth;
			}
		}
		else {
			// 성문이 아니다. (심각한 에러)
		}
	}


	// 3 . 일반 몬스터들을 추가한다.
	int result;	
	for( int n=0; n<gMSetBase.m_Count; n++)
	{
		if( CHECK_BLOODCASTLE(gMSetBase.m_Mp[n].m_MapNumber) )		// 블러드 캐슬에 들어가는 몬스터만
		{
			BYTE btMonsterType = gMSetBase.m_Mp[n].m_Type;
			BYTE btMapNumber = gMSetBase.m_Mp[n].m_MapNumber;
			BYTE btBloodCastleIndex = btMapNumber - MAP_INDEX_BLOODCASTLE1;

			if (btBloodCastleIndex != iBridgeIndex)					// 생성되어야 할 맵이 아니면 무시					
				continue;

			if (btMonsterType == NPC_ANGELKING)						// 대천사는 미리 추가되므로 여기서 새로 추가하지 않는다.
				continue;

			if (btMonsterType == 131)								// 성문도 미리 추가되었으므로 여기서 새로 추가하면 않된다.
				continue;

			// 보스로 정해진 몹들도 여기서 추가하지 않는다.
			if ((btMonsterType == 89) ||							// 마법해골1							
				(btMonsterType == 95) ||							// 마법해골2
				(btMonsterType == 112) ||							// 마법해골3
				(btMonsterType == 118) ||							// 마법해골4
				(btMonsterType == 124) ||							// 마법해골5
				(btMonsterType == 130)								// 마법해골6
				)
				continue;

			if (CHECK_LIMIT(btMonsterType-BC_SAINT_STATUE_1, 3))	// 성자의 석상은 성문이 부서진후 보스몹과 함께 추가되므로 여기서 추가하지 않는다.
				continue;

//			if (MAP_ATTR_NONE != MapC[gObj[result].MapNumber].GetAttr(gObj[result].X, gObj[result].Y))
//				continue;

			result = gObjAdd();
			if( result >= 0 )
			{
				gObj[result].m_PosNum   = n;
				gObj[result].X			= gMSetBase.m_Mp[n].m_X;
				gObj[result].Y			= gMSetBase.m_Mp[n].m_Y;
				gObj[result].MapNumber	= gMSetBase.m_Mp[n].m_MapNumber;
				gObj[result].TX			= gObj[result].X;
				gObj[result].TY			= gObj[result].Y;
				gObj[result].m_OldX		= gObj[result].X;
				gObj[result].m_OldY		= gObj[result].Y;
				gObj[result].Dir		= gMSetBase.m_Mp[n].m_Dir;
				gObj[result].StartX     = (BYTE)gObj[result].X;
				gObj[result].StartY     = (BYTE)gObj[result].Y;
				LogAddTD ("[BTEST] Pos:%d, X:%d, Y:%d, Type:%d, MapAttr:%d",
					n,
					gObj[result].X,
					gObj[result].Y,
					gObj[result].Class,
					MapC[gObj[result].MapNumber].GetAttr(gObj[result].X, gObj[result].Y)
					);
				gObjSetMonster(result, btMonsterType);

				gObj[result].MaxRegenTime = m_iBC_MONSTER_REGEN;
				gObj[result].m_cBloodCastleIndex = btBloodCastleIndex;
//				gObj[result].m_ItemRate = m_iBC_NORMAL_ITEM_DROP;
				gObj[result].Dir = rand()%8;					// 원래 Dir에는 다리번호만 있었으므로 여기에서 실제 방향을 준다.
			}
		}
	}
}


// 0x004964A0
void CBloodCastle::SetBossMonster(int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT)) {		// 인덱스를 벗어나면 무시
		return;
	}

	// * . 보스몹들을 추가한다.
	int result;
	for (int x = 0 ; x < MAX_BLOODCASTLE_BOSS_COUNT ; x++) {
		if (m_BridgeData[iBridgeIndex].m_nBossMonsterPosNum[x] != -1) {
			INT iBossPosNum = m_BridgeData[iBridgeIndex].m_nBossMonsterPosNum[x];
			BYTE btMonsterType = gMSetBase.m_Mp[iBossPosNum].m_Type;
			BYTE btMapNumber = gMSetBase.m_Mp[iBossPosNum].m_MapNumber;
			BYTE btBloodCastleIndex = btMapNumber - MAP_INDEX_BLOODCASTLE1;

			if (btBloodCastleIndex != iBridgeIndex)				// 생성되어야 할 맵이 아니면 무시					
				continue;

			// 확실히 보스몹이 맞을때만 추가
			if ((btMonsterType == 89) ||							// 마법해골1						
				(btMonsterType == 95) ||							// 마법해골2
				(btMonsterType == 112) ||							// 마법해골3
				(btMonsterType == 118) ||							// 마법해골4
				(btMonsterType == 124) ||							// 마법해골5
				(btMonsterType == 130)								// 마법해골6
				)
			{
				result = gObjAdd();
				if( result >= 0 )
				{
					gObjSetPosMonster(result, iBossPosNum);
					gObjSetMonster(result, btMonsterType);

					gObj[result].MaxRegenTime = m_iBC_MONSTER_REGEN;
					gObj[result].m_cBloodCastleIndex = btBloodCastleIndex;
					gObj[result].m_ItemRate = m_iBC_NORMAL_ITEM_DROP;
					gObj[result].Dir = rand()%8;				// 원래 Dir에는 다리번호만 있었으므로 여기에서 실제 방향을 준다.
				}
			}
		}
	}
}


// 0x004966F0
void CBloodCastle::SetSaintStatue(int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT)) {		// 인덱스를 벗어나면 무시
		return;
	}

	// * . 성자의석상을 우선 추가한다.
	int nSaintStatuePosNum = m_BridgeData[iBridgeIndex].m_nSaintStatuePosNum;

	BYTE btMonsterType = gMSetBase.m_Mp[nSaintStatuePosNum].m_Type;
	BYTE btMapNumber = gMSetBase.m_Mp[nSaintStatuePosNum].m_MapNumber;
	BYTE btBloodCastleIndex = btMapNumber - MAP_INDEX_BLOODCASTLE1;

	if (nSaintStatuePosNum != -1) {
		if (CHECK_LIMIT(btMonsterType-BC_SAINT_STATUE_1, 3)) {			// 확실히 성자의 석상의 맞을때만 추가
			int result = gObjAdd();
			if( result >= 0 )
			{
				gObjSetPosMonster(result, nSaintStatuePosNum);
				gObjSetMonster(result, btMonsterType);
				
				gObj[result].Class = BC_SAINT_STATUE_1 + rand()%3;
				gObj[result].m_cBloodCastleIndex	= btBloodCastleIndex;
				gObj[result].m_ItemRate		= m_iBC_NORMAL_ITEM_DROP;
				gObj[result].Dir			= 1;
				gObj[result].m_PosNum		= -1;
				gObj[result].Live			= 1;
				gObj[result].DieRegen		= 0;
				gObj[result].m_State		= OBJST_CREATE;
				gObj[result].MaxRegenTime	= 0;
				gObj[result].MaxLife		= m_BridgeData[btBloodCastleIndex].m_iCastleStatueHealth;
				gObj[result].Life			= m_BridgeData[btBloodCastleIndex].m_iCastleStatueHealth;

			}
		}
		else {
			// 성자의 석상이 아니다. (심각한 에러)
		}
	}
}




// 0x00496980
int CBloodCastle::LeaveUserBridge (int iBridgeIndex, int iBridgeSubIndex, int iUserIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return -1;

	if (!CHECK_LIMIT(iBridgeSubIndex, MAX_BLOODCASTLE_USER_COUNT))
		return -1;

	INT iRET_VAL = -1;

	EnterCriticalSection(& m_BridgeData[iBridgeIndex].m_critUserData);

	if (m_BridgeData[iBridgeIndex].m_UserData[iBridgeSubIndex].m_iIndex == iUserIndex) {
		iRET_VAL = iUserIndex;
		m_BridgeData[iBridgeIndex].m_UserData[iBridgeSubIndex].m_iIndex = -1;
		m_BridgeData[iBridgeIndex].m_UserData[iBridgeSubIndex].m_iEXP = 0;
		m_BridgeData[iBridgeIndex].m_UserData[iBridgeSubIndex].m_iScore = 0;
		m_BridgeData[iBridgeIndex].m_UserData[iBridgeSubIndex].m_iUserState = BC_USER_ALIVE;
	}

	LeaveCriticalSection(& m_BridgeData[iBridgeIndex].m_critUserData);

	return iRET_VAL;
}


// 0x00496B10
int	CBloodCastle::EnterUserBridge (int iBridgeIndex, int iUserIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return -1;


	INT iRET_VAL = -1;

	EnterCriticalSection(& m_BridgeData[iBridgeIndex].m_critUserData);
	
	for (int i = 0 ; i < MAX_BLOODCASTLE_USER_COUNT ; i++) {
		if (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex != -1) {
			// 사용자의 중복 가입을 막는다.
			if (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex == iUserIndex) {
				iRET_VAL = i;
				break;
			}
		}

		if (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex == -1) {
			iRET_VAL = i;
			m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex = iUserIndex;
			m_BridgeData[iBridgeIndex].m_UserData[i].m_iEXP = 0;
			m_BridgeData[iBridgeIndex].m_UserData[i].m_iScore = 0;
			m_BridgeData[iBridgeIndex].m_UserData[i].m_iUserState = BC_USER_ALIVE;
			break;
		}
	}

	LeaveCriticalSection(& m_BridgeData[iBridgeIndex].m_critUserData);
	
	return iRET_VAL;
}


// 0x00496CF0
int	CBloodCastle::LevelUp (int iIndex, int iAddExp)
{
	if(!CHECK_LIMIT( iIndex, MAX_OBJECT ) )
		return 0;

	INT iLEFT_EXP = 0;

	LogAddTD("Experience : [%s][%s](%d) %u %d", gObj[iIndex].AccountID, gObj[iIndex].Name, gObj[iIndex].Level, gObj[iIndex].Experience-iAddExp, iAddExp);

	// 최대 레벨을 MAX_LEVEL로 한다.
	if( gObj[iIndex].Level >= MAX_LEVEL )
	{
		GCServerMsgStringSend(lMsg.Get(1136), gObj[iIndex].m_Index, 1);
		return 0;
	}

	if( gObj[iIndex].Experience + iAddExp < gObj[iIndex].NextExp ) {
		gObj[iIndex].Experience += iAddExp;
	}
	else {
		iLEFT_EXP = gObj[iIndex].Experience + iAddExp - gObj[iIndex].NextExp;

		gObj[iIndex].Experience = gObj[iIndex].NextExp;
		gObj[iIndex].Level += 1;
		if(gObj[iIndex].Class == CLASS_MAGUMSA )
    		gObj[iIndex].LevelUpPoint += 7;
		else
    		gObj[iIndex].LevelUpPoint += MAX_LEVELUPPOINT;

		gObj[iIndex].MaxLife += DCInfo.DefClass[gObj[iIndex].Class].LevelLife;
		gObj[iIndex].MaxMana += DCInfo.DefClass[gObj[iIndex].Class].LevelMana;
		gObj[iIndex].Life = gObj[iIndex].MaxLife;
		gObj[iIndex].Mana = gObj[iIndex].MaxMana;
		gObjNextExpCal(&gObj[iIndex]);

		LogAddTD(lMsg.Get(520), gObj[iIndex].AccountID, gObj[iIndex].Name, gObj[iIndex].Level);
	}

	// 0.96.40 (0x00496FEA): from here down always runs, whether the level went up or not. The level
	// up packet goes out on every call.
	// 서버에 자동 저장한다.
	GJSetCharacterInfo(&gObj[iIndex], gObj[iIndex].m_Index);

	gObjSetBP(gObj[iIndex].m_Index);

	short AddPoint		= 0;
	short MaxAddPoint	= 0;
	gObjGetStatPointState(gObj[iIndex].m_Index, AddPoint, MaxAddPoint);
	GCLevelUpMsgSend(gObj[iIndex].m_Index, gObj[iIndex].Level, gObj[iIndex].LevelUpPoint,
					 (WORD)(gObj[iIndex].MaxLife+gObj[iIndex].AddLife),
					 (WORD)(gObj[iIndex].MaxMana+gObj[iIndex].AddMana),
					 gObj[iIndex].MaxBP+gObj[iIndex].AddBP,
					 AddPoint, MaxAddPoint);

	gObjCalcMaxLifePower(gObj[iIndex].m_Index);	// 최대 생명력을 다시 계산한다

	return iLEFT_EXP;
}


// 0x00497250
bool CBloodCastle::AddExperience (int iIndex, int iEXP)
{
	if(!CHECK_LIMIT( iIndex, MAX_OBJECT ) )
		return false;

	if (!CHECK_LIMIT(gObj[iIndex].m_cBloodCastleIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return false;

	if (!CHECK_LIMIT(gObj[iIndex].m_cBloodCastleSubIndex, MAX_BLOODCASTLE_USER_COUNT))
		return false;

	if (iEXP > 0) {		// 일단 누적 경험치는 양쪽에 다 저장한다.
		m_BridgeData[gObj[iIndex].m_cBloodCastleIndex].m_UserData[gObj[iIndex].m_cBloodCastleSubIndex].m_iEXP += iEXP;
		gObj[iIndex].m_iBloodCastleEXP += iEXP;
	}

	return true;
}


// 0x00497410
void CBloodCastle::BlockCastleEntrance(int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	for (INT i = g_btCastleEntranceMapXY[iBridgeIndex][0] ; i <= g_btCastleEntranceMapXY[iBridgeIndex][2] ; i++) {
		for (INT j = g_btCastleEntranceMapXY[iBridgeIndex][1] ; j <= g_btCastleEntranceMapXY[iBridgeIndex][3] ; j++) {
			MapC[MAP_INDEX_BLOODCASTLE1 + iBridgeIndex].m_attrbuf[(j*MAX_TERRAIN_SIZE)+i] |= (BYTE) MAP_ATTR_BLOCK;
		}
	}
}


// 0x00497520
void CBloodCastle::ReleaseCastleEntrance(int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	for (INT i = g_btCastleEntranceMapXY[iBridgeIndex][0] ; i <= g_btCastleEntranceMapXY[iBridgeIndex][2] ; i++) {
		for (INT j = g_btCastleEntranceMapXY[iBridgeIndex][1] ; j <= g_btCastleEntranceMapXY[iBridgeIndex][3] ; j++) {
			MapC[MAP_INDEX_BLOODCASTLE1 + iBridgeIndex].m_attrbuf[(j*MAX_TERRAIN_SIZE)+i] &= ~((BYTE) MAP_ATTR_BLOCK);
		}
	}
}


// 0x00497630
void CBloodCastle::BlockCastleBridge(int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	for (INT i = g_btCastleBridgeMapXY[iBridgeIndex][0] ; i <= g_btCastleBridgeMapXY[iBridgeIndex][2] ; i++) {
		for (INT j = g_btCastleBridgeMapXY[iBridgeIndex][1] ; j <= g_btCastleBridgeMapXY[iBridgeIndex][3] ; j++) {
			MapC[MAP_INDEX_BLOODCASTLE1 + iBridgeIndex].m_attrbuf[(j*MAX_TERRAIN_SIZE)+i] |= (BYTE) MAP_ATTR_HOLLOW;
		}
	}
}


// 0x00497740
void CBloodCastle::ReleaseCastleBridge(int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	for (INT i = g_btCastleBridgeMapXY[iBridgeIndex][0] ; i <= g_btCastleBridgeMapXY[iBridgeIndex][2] ; i++) 
	{
		for (INT j = g_btCastleBridgeMapXY[iBridgeIndex][1] ; j <= g_btCastleBridgeMapXY[iBridgeIndex][3] ; j++) 
		{
			MapC[MAP_INDEX_BLOODCASTLE1 + iBridgeIndex].m_attrbuf[(j*MAX_TERRAIN_SIZE)+i] &= ~((BYTE) MAP_ATTR_HOLLOW);


		}
	}
}


// 0x00497850
void CBloodCastle::BlockCastleDoor(int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	for (INT x = 0 ; x < 3 ; x++) {
		for (INT i = g_btCastleDoorMapXY[iBridgeIndex][x][0] ; i <= g_btCastleDoorMapXY[iBridgeIndex][x][2] ; i++) {
			for (INT j = g_btCastleDoorMapXY[iBridgeIndex][x][1] ; j <= g_btCastleDoorMapXY[iBridgeIndex][x][3] ; j++) {
				MapC[MAP_INDEX_BLOODCASTLE1 + iBridgeIndex].m_attrbuf[(j*MAX_TERRAIN_SIZE)+i] |= (BYTE) MAP_ATTR_BLOCK;
			}
		}
	}
}


// 0x004979B0
void CBloodCastle::ReleaseCastleDoor(int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	for (INT x = 0 ; x < 3 ; x++) {
		for (INT i = g_btCastleDoorMapXY[iBridgeIndex][x][0] ; i <= g_btCastleDoorMapXY[iBridgeIndex][x][2] ; i++) {
			for (INT j = g_btCastleDoorMapXY[iBridgeIndex][x][1] ; j <= g_btCastleDoorMapXY[iBridgeIndex][x][3] ; j++) {
				MapC[MAP_INDEX_BLOODCASTLE1 + iBridgeIndex].m_attrbuf[(j*MAX_TERRAIN_SIZE)+i] &= ~((BYTE) MAP_ATTR_BLOCK);
			}
		}
	}
}


// 0x00497B10
void CBloodCastle::BlockSector(
	INT iMAP_NUM,
	INT iSTART_X, 
	INT iSTART_Y, 
	INT iEND_X, 
	INT iEND_Y
	)
{
	if(!CHECK_BLOODCASTLE(iMAP_NUM))
		return;

	for (INT i = iSTART_X ; i <= iEND_X ; i++) {
		for (INT j = iSTART_Y ; j <= iEND_Y ; j++) {
			MapC[iMAP_NUM].m_attrbuf[(j*MAX_TERRAIN_SIZE)+i] |= (BYTE) MAP_ATTR_BLOCK;
		}
	}
}


// 0x00497BE0
void CBloodCastle::ReleaseSector(						
	INT iMAP_NUM,
	INT iSTART_X, 
	INT iSTART_Y, 
	INT iEND_X, 
	INT iEND_Y
	)
{
	if(!CHECK_BLOODCASTLE(iMAP_NUM))
		return;

	for (INT i = iSTART_X ; i <= iEND_X ; i++) {
		for (INT j = iSTART_Y ; j <= iEND_Y ; j++) {
			MapC[iMAP_NUM].m_attrbuf[(j*MAX_TERRAIN_SIZE)+i] &= ~((BYTE) MAP_ATTR_BLOCK);
		}
	}
}


// 0x00497CB0
void CBloodCastle::SendCastleEntranceBlockInfo (int iBridgeIndex, bool bLive)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	char cTEMP_BUF [256];
	LPPMSG_SETMAPATTR_COUNT lpMsg = (LPPMSG_SETMAPATTR_COUNT) cTEMP_BUF;
	PHeadSetB((LPBYTE)lpMsg, 0x46, sizeof(PMSG_SETMAPATTR_COUNT) + sizeof(PMSG_SETMAPATTR) * 2 * 3);

	LPPMSG_SETMAPATTR lpMsgBody = (LPPMSG_SETMAPATTR) (cTEMP_BUF + sizeof(PMSG_SETMAPATTR_COUNT));

	lpMsg->btType = 0;
	lpMsg->btCount = 1;
	lpMsg->btMapAttr = MAP_ATTR_BLOCK;
	(bLive) ? lpMsg->btMapSetType = 0 : lpMsg->btMapSetType = 1;

	lpMsgBody[0].btX = g_btCastleEntranceMapXY[iBridgeIndex][0];
	lpMsgBody[0].btY = g_btCastleEntranceMapXY[iBridgeIndex][1];
	lpMsgBody[1].btX = g_btCastleEntranceMapXY[iBridgeIndex][2];
	lpMsgBody[1].btY = g_btCastleEntranceMapXY[iBridgeIndex][3];

	for (int i = MAX_MONSTER ; i < MAX_OBJECT ; i++) {
		if ((gObj[i].MapNumber == MAP_INDEX_BLOODCASTLE1 + iBridgeIndex) && (gObj[i].Connected > 2)) {
			DataSend (i, (unsigned char*) lpMsg, lpMsg->h.size);
		}
	}
}


// 0x00497EA0
void CBloodCastle::SendCastleBridgeBlockInfo (int iBridgeIndex, bool bLive)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	char cTEMP_BUF [256];
	LPPMSG_SETMAPATTR_COUNT lpMsg = (LPPMSG_SETMAPATTR_COUNT) cTEMP_BUF;
	PHeadSetB((LPBYTE)lpMsg, 0x46, sizeof(PMSG_SETMAPATTR_COUNT) + sizeof(PMSG_SETMAPATTR) * 2 * 3);

	LPPMSG_SETMAPATTR lpMsgBody = (LPPMSG_SETMAPATTR) (cTEMP_BUF + sizeof(PMSG_SETMAPATTR_COUNT));

	lpMsg->btType = 0;
	lpMsg->btCount = 1;
	lpMsg->btMapAttr = MAP_ATTR_HOLLOW;
	(bLive) ? lpMsg->btMapSetType = 0 : lpMsg->btMapSetType = 1;

	lpMsgBody[0].btX = g_btCastleBridgeMapXY[iBridgeIndex][0];
	lpMsgBody[0].btY = g_btCastleBridgeMapXY[iBridgeIndex][1];
	lpMsgBody[1].btX = g_btCastleBridgeMapXY[iBridgeIndex][2];
	lpMsgBody[1].btY = g_btCastleBridgeMapXY[iBridgeIndex][3];

	for (int i = MAX_MONSTER ; i < MAX_OBJECT ; i++) 
	{
		if ((gObj[i].MapNumber == MAP_INDEX_BLOODCASTLE1 + iBridgeIndex) && (gObj[i].Connected > 2)) 
		{
			DataSend (i, (unsigned char*) lpMsg, lpMsg->h.size);

		}
	}
}


// 0x00498090
void CBloodCastle::SendCastleDoorBlockInfo (int iBridgeIndex, bool bLive)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	char cTEMP_BUF [256];
	LPPMSG_SETMAPATTR_COUNT lpMsg = (LPPMSG_SETMAPATTR_COUNT) cTEMP_BUF;
	PHeadSetB((LPBYTE)lpMsg, 0x46, sizeof(PMSG_SETMAPATTR_COUNT) + sizeof(PMSG_SETMAPATTR) * 2 * 3);

	LPPMSG_SETMAPATTR lpMsgBody = (LPPMSG_SETMAPATTR) (cTEMP_BUF + sizeof(PMSG_SETMAPATTR_COUNT));

	lpMsg->btType = 0;
	lpMsg->btCount = 3;
	lpMsg->btMapAttr = MAP_ATTR_BLOCK;
	(bLive) ? lpMsg->btMapSetType = 0 : lpMsg->btMapSetType = 1;

	lpMsgBody[0].btX = g_btCastleDoorMapXY[iBridgeIndex][0][0];
	lpMsgBody[0].btY = g_btCastleDoorMapXY[iBridgeIndex][0][1];
	lpMsgBody[1].btX = g_btCastleDoorMapXY[iBridgeIndex][0][2];
	lpMsgBody[1].btY = g_btCastleDoorMapXY[iBridgeIndex][0][3];
	lpMsgBody[2].btX = g_btCastleDoorMapXY[iBridgeIndex][1][0];
	lpMsgBody[2].btY = g_btCastleDoorMapXY[iBridgeIndex][1][1];
	lpMsgBody[3].btX = g_btCastleDoorMapXY[iBridgeIndex][1][2];
	lpMsgBody[3].btY = g_btCastleDoorMapXY[iBridgeIndex][1][3];
	lpMsgBody[4].btX = g_btCastleDoorMapXY[iBridgeIndex][2][0];
	lpMsgBody[4].btY = g_btCastleDoorMapXY[iBridgeIndex][2][1];
	lpMsgBody[5].btX = g_btCastleDoorMapXY[iBridgeIndex][2][2];
	lpMsgBody[5].btY = g_btCastleDoorMapXY[iBridgeIndex][2][3];

	for (int i = MAX_MONSTER ; i < MAX_OBJECT ; i++) {
		if ((gObj[i].MapNumber == MAP_INDEX_BLOODCASTLE1 + iBridgeIndex) && (gObj[i].Connected > 2)) {
			DataSend (i, (unsigned char*) lpMsg, lpMsg->h.size);
		}
	}
}


// 0x00498360
void CBloodCastle::SendNoticeMessage (int iBridgeIndex, char * lpszMSG)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	PMSG_NOTICE	pNotice;

	pNotice.type = 0;
	strcpy(pNotice.Notice, lpszMSG);
	PHeadSetB((LPBYTE)&pNotice, 0x0D, 4+(strlen(pNotice.Notice)+1));

	for (int i = 0 ; i < MAX_BLOODCASTLE_USER_COUNT ; i++) {
		if ((m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex != -1) && (gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Connected > 2)) {
			if ((gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleIndex != -1) && (gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleSubIndex != -1))
				DataSend(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, (LPBYTE)&pNotice, pNotice.h.size);
		}
	}
}


// 0x00498570
void CBloodCastle::SendNoticeScore (int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	PMSG_NOTICE	pNotice;
		
	pNotice.type = 0;

	for (int i = 0 ; i < MAX_BLOODCASTLE_USER_COUNT ; i++) {
		if ((m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex != -1) && (gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Connected > 2)) {
			if ((gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleIndex != -1) && (gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleSubIndex != -1)) {

				wsprintf(pNotice.Notice, lMsg.Get(1164), iBridgeIndex+1, m_BridgeData[iBridgeIndex].m_UserData[i].m_iEXP);	// "제 %d 블러드 캐슬에서의 당신의 총 획득 경험치는 %d 입니다."
				PHeadSetB((LPBYTE)&pNotice, 0x0D, 4+(strlen(pNotice.Notice)+1));
				DataSend(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, (LPBYTE)&pNotice, pNotice.h.size);
			}
		}
	}
}


// 0x004987C0
void CBloodCastle::SendNoticeState (int iBridgeIndex, int iPlayState)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

//	return;
	PMSG_STATEBLOODCASTLE pMsg;
	PHeadSetB((LPBYTE)&pMsg, 0x9B, sizeof(pMsg));
	pMsg.btPlayState		= iPlayState;
	pMsg.wRemainSec			= m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC / 1000;

	if (iPlayState == BC_STATE_PLAY_BOSS) {
		pMsg.wMaxKillMonster	= m_BridgeData[iBridgeIndex].m_iBC_BOSS_MONSTER_MAX_COUNT;
		pMsg.wCurKillMonster	= m_BridgeData[iBridgeIndex].m_iBC_BOSS_MONSTER_KILL_COUNT;
	}
	else {
		pMsg.wMaxKillMonster	= m_BridgeData[iBridgeIndex].m_iBC_MONSTER_MAX_COUNT;
		pMsg.wCurKillMonster	= m_BridgeData[iBridgeIndex].m_iBC_MONSTER_KILL_COUNT;
	}

	pMsg.wUserHaveWeapon	= m_BridgeData[iBridgeIndex].m_iBC_QUEST_ITEM_USER_INDEX;
	pMsg.btWeaponNum		= m_BridgeData[iBridgeIndex].m_btBC_QUEST_ITEM_NUMBER + 1;	// 이렇게 해야 무기번호가 제대로 맞는다.

	for (int i = 0 ; i < MAX_BLOODCASTLE_USER_COUNT ; i++) {
		if ((m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex != -1) && (gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Connected > 2)) {
			if ((gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleIndex != -1) && (gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleSubIndex != -1))
				DataSend(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		}
	}
}


// 0x00498A50
bool CBloodCastle::CheckUserBridgeMember( int iBridgeIndex,	int iIndex )
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return false;

	if (!CHECK_LIMIT(iIndex, MAX_OBJECT))
		return false;

	for (int i = 0 ; i < MAX_BLOODCASTLE_USER_COUNT ; i++) {
		if (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex == iIndex) {
			return true;
		}
	}

	return false;
}


// 0x00498B20
int CBloodCastle::GetAliveUserTotalEXP (INT iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return 0;

	int iRET_EXP = 0;

	for (int i = 0 ; i < MAX_BLOODCASTLE_USER_COUNT ; i++) {
		if ((m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex != -1) && (gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Connected > 2)) {
			if (CHECK_BLOODCASTLE(gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].MapNumber)) {
				iRET_EXP += m_BridgeData[iBridgeIndex].m_UserData[i].m_iEXP;
			}
		}
	}

	return iRET_EXP;
}


// 0x00498CC0
void CBloodCastle::SearchUserDeleteQuestItem (int iIndex)						// 사용자를 검색하여 퀘스트 아이템을 지운다.
{
	if(!CHECK_LIMIT( iIndex, MAX_OBJECT ) )
		return;

	if ((gObj[iIndex].Type != OBJTYPE_CHARACTER) || (gObj[iIndex].Connected <= 2))
		return;

	for(int x=0; x<MAX_INVENTORY; x++)
	{
		if( gObj[iIndex].pInventory[x].IsItem() == TRUE )
		{
			if( gObj[iIndex].pInventory[x].m_Type == MAKE_ITEMNUM(13, 19) )		// 대천사 시리즈가 존재한다면
			{
				INT iITEM_LEVEL = gObj[iIndex].pInventory[x].m_Level;			// 아이템 레벨을 얻는다.

				if (CHECK_LIMIT(iITEM_LEVEL, 3)) {
					// 이것이 확실하므로 아이템을 지운다.
					gObjInventoryItemSet(iIndex, x, 0xFF);
					gObjInventoryDeleteItem(iIndex, x);
					GCInventoryItemDeleteSend(iIndex, x, 1);

					LogAddTD("[Blood Castle] Force (Account:%s, Name:%s) to Delete Angel King's Weapon (%d) [Serial:%d]",
						gObj[iIndex].AccountID,
						gObj[iIndex].Name,
						iITEM_LEVEL,
						gObj[iIndex].pInventory[x].m_Number
						);
				}
			}
		}
	}
}


// 0x00498ED0
void CBloodCastle::SearchUserDropQuestItem (int iIndex)							// 사용자를 검색하여 퀘스트 아이템을 드롭시킨다.
{
	if(!CHECK_LIMIT( iIndex, MAX_OBJECT ) )
		return;

	if ((gObj[iIndex].Type != OBJTYPE_CHARACTER) || (gObj[iIndex].Connected <= 2))
		return;

	for(int x=0; x<MAX_INVENTORY; x++)
	{
		if( gObj[iIndex].pInventory[x].IsItem() == TRUE )
		{
			if( gObj[iIndex].pInventory[x].m_Type == MAKE_ITEMNUM(13, 19) )		// 대천사 시리즈가 존재한다면
			{
				INT iITEM_LEVEL = gObj[iIndex].pInventory[x].m_Level;			// 아이템 레벨을 얻는다.

				if (CHECK_LIMIT(iITEM_LEVEL, 3)) {
					// 이것이 확실하므로 아이템을 드롭한다.
					PMSG_ITEMTHROW	pDropItem;
					pDropItem.Ipos  = x;
					pDropItem.px    = (BYTE)gObj[iIndex].X;
					pDropItem.py	= (BYTE)gObj[iIndex].Y;
					CGItemDropRequest((LPPMSG_ITEMTHROW)&pDropItem, gObj[iIndex].m_Index, 1);

					// 그리고 시리얼까지 같다면 현재 다리에 무기를 가진사람은 없는것이다.
					if (CHECK_BLOODCASTLE(gObj[iIndex].MapNumber)) {
						INT iBridgeIndex = gObj[iIndex].MapNumber - MAP_INDEX_BLOODCASTLE1;

						if (m_BridgeData[iBridgeIndex].m_nBC_QUESTITEM_SERIAL != -1) {
							if (m_BridgeData[iBridgeIndex].m_nBC_QUESTITEM_SERIAL == gObj[iIndex].pInventory[x].m_Number) {
								m_BridgeData[iBridgeIndex].m_iBC_QUEST_ITEM_USER_INDEX = -1; 
							}
						}

						LogAddTD("[Blood Castle] Force (Account:%s, Name:%s) to Drop Angel King's Weapon (%d) [Serial:%d-%d]",
							gObj[iIndex].AccountID,
							gObj[iIndex].Name,
							iITEM_LEVEL,
							m_BridgeData[iBridgeIndex].m_nBC_QUESTITEM_SERIAL,
							gObj[iIndex].pInventory[x].m_Number
							);
					}
					else {
						LogAddTD("[Blood Castle] Force (Account:%s, Name:%s) to Drop Angel King's Weapon (%d) [Serial:%d]",
							gObj[iIndex].AccountID,
							gObj[iIndex].Name,
							iITEM_LEVEL,
							gObj[iIndex].pInventory[x].m_Number
							);
					}
				}
			}
		}
	}
}


// 0x00499260
void CBloodCastle::SetUserState(int iIndex, int iState)
{
	if (!CHECK_LIMIT(iIndex, MAX_OBJECT))
		return;

	int iBridgeIndex = gObj[iIndex].m_cBloodCastleIndex;
	int iBridgeSubIndex = gObj[iIndex].m_cBloodCastleSubIndex;

	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	if (!CHECK_LIMIT(iBridgeSubIndex, MAX_BLOODCASTLE_USER_COUNT))
		return;

/*	if( (!CHECK_BLOODCASTLE(gObj[iIndex].MapNumber)) || (gObj[iIndex].Connected <= 2))
	{
		m_BridgeData[iBridgeIndex].m_UserData[iBridgeSubIndex].m_iUserState = BC_USER_DEAD;
		return;
	}
*/

	switch (iState) {
	case BC_USER_ALIVE :			// 사실상 거의 쓰이지 않음.
		{
			m_BridgeData[iBridgeIndex].m_UserData[iBridgeSubIndex].m_iUserState = BC_USER_ALIVE;
		}
		break;
	case BC_USER_DEAD :				// 퀘스트 아이템 드롭은 -> gObjUserDie() 에서
		{
			m_BridgeData[iBridgeIndex].m_UserData[iBridgeSubIndex].m_iUserState = BC_USER_DEAD;
		}
		break;
	case BC_USER_WINNER :			// 승자라면 파티원들을 찾아서 BC_USER_WINNER_PARTY 상태를 준다.
		{
			if( gObj[iIndex].PartyNumber >= 0 )
			{
//				int iPartyCount = gParty.m_PartyS[gObj[iIndex].PartyNumber].Count;

				for (int i = 0 ; i < MAX_BLOODCASTLE_USER_COUNT ; i++) {
					if (i == iBridgeSubIndex) {
						// 우승자는 넘어간다.
						continue;
					}
					else {
						
						if (gObj[iIndex].PartyNumber == gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].PartyNumber) {
							// 우승자와 같은 파티원이라면 BC_USER_WINNER_PARTY 상태를 준다.
							if (CHECK_BLOODCASTLE(gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].MapNumber))
								m_BridgeData[iBridgeIndex].m_UserData[i].m_iUserState = BC_USER_WINNER_PARTY_ALIVE;
							else
								m_BridgeData[iBridgeIndex].m_UserData[i].m_iUserState = BC_USER_WINNER_PARTY_DEAD;
						}
					}
				}
			}

			m_BridgeData[iBridgeIndex].m_UserData[iBridgeSubIndex].m_iUserState = BC_USER_WINNER;
			m_BridgeData[iBridgeIndex].m_iMISSION_SUCCESS = iBridgeSubIndex;
		}
		break;
	case BC_USER_WINNER_PARTY_ALIVE :		// 사실상 거의 쓰이지 않음.
		{
			m_BridgeData[iBridgeIndex].m_UserData[iBridgeSubIndex].m_iUserState = BC_USER_WINNER_PARTY_ALIVE;
		}
		break;
	case BC_USER_WINNER_PARTY_DEAD :		// 사실상 거의 쓰이지 않음.
		{
			m_BridgeData[iBridgeIndex].m_UserData[iBridgeSubIndex].m_iUserState = BC_USER_WINNER_PARTY_DEAD;
		}
		break;
	}
}


// 0x004995E0
void CBloodCastle::GiveReward_Win(int iIndex, int iBridgeIndex)
{

	CHAR szNOTIFY_MSG [256];
	INT iREWARD_EXP = 0;
	INT iREWARD_ZEN = 0;
	INT iREWARD_SCR = 0;


	if (!CHECK_LIMIT(iIndex, MAX_OBJECT))
		return;
	
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	if (m_BridgeData[iBridgeIndex].m_bBC_REWARDED)
		return;

	if (gObj[iIndex].Connected > 2) {
		gObj[iIndex].Name[10] = '\0';
		wsprintf(szNOTIFY_MSG, lMsg.Get(1165), gObj[iIndex].Name);		// "%s 님에 의해 블러드캐슬 퀘스트가 성공하였습니다."
	}
	else {
		wsprintf(szNOTIFY_MSG, lMsg.Get(1166));							// "블러드캐슬 퀘스트가 성공하였습니다."
	}

	if (m_BridgeData[iBridgeIndex].m_iMISSION_SUCCESS != -1) {			// 미션이 성공했다면
		// 살아있는 사람들의 경험치의 총합을 미리 구한다.
		INT iALIVE_USER_TOTAL_EXP = GetAliveUserTotalEXP(iBridgeIndex);
		LogAddTD("[Blood Castle] (%d) Quest Complete - All Alive User's Total EXP:%d",
			iBridgeIndex+1,
			iALIVE_USER_TOTAL_EXP
			);


		for (int i = 0 ; i < MAX_BLOODCASTLE_USER_COUNT ; i++) {
			if (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex == -1)
				continue;
			
			// 접속이 않되어 있다면 보상을 못받는다.
			if (gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Connected < 3) {
				continue;
			}

			if ((gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleIndex == -1) || 
				(gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleSubIndex == -1)
				) 
			{
				// 정보가 맞는 사용자만 체크
				continue;
			}

			// 우선 축하메시지를 보내고
			
			GCServerMsgStringSend(szNOTIFY_MSG, m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, 0);

			// 사용자의 성문, 석상파괴, 퀘스트 성공 여부에 따라 추가적인 경험치를 준다.
			// 1 . 성문
			INT iEXTRA_EXP = 0;
			if ((gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].PartyNumber != -1) &&
				(gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].PartyNumber == m_BridgeData[iBridgeIndex].m_iExtraEXP_Kill_Door_Party) 
				||
				(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex == m_BridgeData[iBridgeIndex].m_iExtraEXP_Kill_Door_Index)
				)
			{
				iEXTRA_EXP += g_iBC_Add_Exp[iBridgeIndex][ADD_EXP_KILL_DOOR];
			}
			// 2 . 석상
			if ((gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].PartyNumber != -1) &&
				(gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].PartyNumber == m_BridgeData[iBridgeIndex].m_iExtraEXP_Kill_Statue_Party)
				||
				(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex == m_BridgeData[iBridgeIndex].m_iExtraEXP_Kill_Statue_Index)
				)
			{
				iEXTRA_EXP += g_iBC_Add_Exp[iBridgeIndex][ADD_EXP_KILL_STATUE];
			}
			// 3 . 퀘스트성공
			if ((gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].PartyNumber != -1) &&
				(gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].PartyNumber == m_BridgeData[iBridgeIndex].m_iExtraEXP_Win_Quest_Party)
				||
				(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex == m_BridgeData[iBridgeIndex].m_iExtraEXP_Win_Quest_Index)
				)
			{
				iEXTRA_EXP += g_iBC_Add_Exp[iBridgeIndex][ADD_EXP_WIN_QUEST];
			}


			// 이전까지로 해서 모든 상태가 지정되었으므로 여기서는 루프를 돌면서 보상만 하면 된다.
			switch (m_BridgeData[iBridgeIndex].m_UserData[i].m_iUserState) {
			case BC_USER_ALIVE :		
				{
					// 퀘스트 완료자 추가 경험치
					iEXTRA_EXP += (m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC / 1000) * g_iBC_Add_Exp[iBridgeIndex][ADD_EXP_PER_SEC];
					// 경험치 증가
//					iREWARD_EXP = CalcSendRewardEXP (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iALIVE_USER_TOTAL_EXP * g_iQuestWinExpendEXP[iBridgeIndex][BC_REWARD_ALIVE] / 100 + iEXTRA_EXP);
					iREWARD_EXP = CalcSendRewardEXP (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iEXTRA_EXP);
					// 젠 증가
					iREWARD_ZEN = CalcSendRewardZEN (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, g_iQuestWinExpendZEN[iBridgeIndex][BC_REWARD_LOSER]);
					// 점수 증가
					iREWARD_SCR = g_iBC_EventScore[iBridgeIndex][BC_USER_ALIVE];

/*					wsprintf(szNOTIFY_MSG2, lMsg.Get(1167),	// "경험치 %d 와 %d 젠, %d 포인트를 추가로 획득하였습니다."
						iREWARD_EXP, 
						iREWARD_ZEN,
						iREWARD_SCR
						);
*/
					// 다리 점수를 랭킹서버에 누적
					SendRewardScore(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iREWARD_SCR);


					LogAddTD("[Blood Castle] (%d) Quest Complete Rewarded (Account:%s, Name:%s [State:%d], Exp:%d, ExtExp:%d, Zen:%d, Score:%d)", 
						iBridgeIndex+1,
						gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].AccountID,
						gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Name,
						BC_USER_ALIVE,
						gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_iBloodCastleEXP,
						iREWARD_EXP,
						iREWARD_ZEN,
						iREWARD_SCR
						);
				}
				break;
			case BC_USER_DEAD :				
				{
					// 퀘스트 완료자 추가 경험치
					iEXTRA_EXP += (m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC / 1000) * g_iBC_Add_Exp[iBridgeIndex][ADD_EXP_PER_SEC];
					// 경험치 증가
//					iREWARD_EXP = CalcSendRewardEXP (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iALIVE_USER_TOTAL_EXP * g_iQuestWinExpendEXP[iBridgeIndex][BC_REWARD_LOSER] / 100 + iEXTRA_EXP);
					iREWARD_EXP = CalcSendRewardEXP (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iEXTRA_EXP);
					// 젠 증가
					iREWARD_ZEN = CalcSendRewardZEN (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, g_iQuestWinExpendZEN[iBridgeIndex][BC_REWARD_LOSER]);
					// 점수 증가
					iREWARD_SCR = g_iBC_EventScore[iBridgeIndex][BC_USER_DEAD];

/*					wsprintf(szNOTIFY_MSG2, lMsg.Get(1167),	// "경험치 %d 와 %d 젠, %d 포인트를 추가로 획득하였습니다."
						iREWARD_EXP,
						iREWARD_ZEN,
						iREWARD_SCR
						);
*/
					// 다리 점수를 랭킹서버에 누적
					SendRewardScore(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iREWARD_SCR);


					LogAddTD("[Blood Castle] (%d) Quest Complete Rewarded (Account:%s, Name:%s [State:%d], Exp:%d, ExtExp:%d, Zen:%d, Score:%d)", 
						iBridgeIndex+1,
						gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].AccountID,
						gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Name,
						BC_USER_DEAD,
						gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_iBloodCastleEXP,
						iREWARD_EXP,
						iREWARD_ZEN,
						iREWARD_SCR
						);
				}
				break;
			case BC_USER_WINNER :			
				{
					// 퀘스트 완료자 추가 경험치
					iEXTRA_EXP += (m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC / 1000) * g_iBC_Add_Exp[iBridgeIndex][ADD_EXP_PER_SEC];
					// 경험치 증가
//					iREWARD_EXP = CalcSendRewardEXP (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iALIVE_USER_TOTAL_EXP * g_iQuestWinExpendEXP[iBridgeIndex][BC_REWARD_WINNER] / 100 + iEXTRA_EXP);
					iREWARD_EXP = CalcSendRewardEXP (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iEXTRA_EXP);
					// 젠 증가
					iREWARD_ZEN = CalcSendRewardZEN (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, g_iQuestWinExpendZEN[iBridgeIndex][BC_REWARD_WINNER]);
					// 점수 증가
					iREWARD_SCR = g_iBC_EventScore[iBridgeIndex][BC_USER_WINNER];


/*					wsprintf(szNOTIFY_MSG2, lMsg.Get(1167),	// "경험치 %d 와 %d 젠, %d 포인트를 추가로 획득하였습니다."
						iREWARD_EXP, 
						iREWARD_ZEN,
						iREWARD_SCR
						);
*/					
					// 혼석 떨굼 (iLootTime = 5 * 60 * 1000)
					if (CHECK_BLOODCASTLE(gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].MapNumber)) {
						// 성공한 사람도 하나만 받는다.
						DropChaosGem(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex);
						DropChaosGem(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex);
					}

					// 다리 점수를 랭킹서버에 누적
					SendRewardScore(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iREWARD_SCR);


					LogAddTD("[Blood Castle] (%d) Quest Complete Rewarded (Account:%s, Name:%s [State:%d], Exp:%d, ExtExp:%d, Zen:%d, Score:%d)", 
						iBridgeIndex+1,
						gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].AccountID,
						gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Name,
						BC_USER_WINNER,
						gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_iBloodCastleEXP,
						iREWARD_EXP,
						iREWARD_ZEN,
						iREWARD_SCR
						);
				}
				break;
			case BC_USER_WINNER_PARTY_ALIVE :
				{
					// 퀘스트 완료자 추가 경험치
					iEXTRA_EXP += (m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC / 1000) * g_iBC_Add_Exp[iBridgeIndex][ADD_EXP_PER_SEC];
					// 경험치 증가
//					iREWARD_EXP = CalcSendRewardEXP (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iALIVE_USER_TOTAL_EXP * g_iQuestWinExpendEXP[iBridgeIndex][BC_REWARD_WINNER] / 100 + iEXTRA_EXP);
					iREWARD_EXP = CalcSendRewardEXP (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iEXTRA_EXP);
					// 젠 증가
					iREWARD_ZEN = CalcSendRewardZEN (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, g_iQuestWinExpendZEN[iBridgeIndex][BC_REWARD_WINNER]);
					// 점수 증가
					iREWARD_SCR = g_iBC_EventScore[iBridgeIndex][BC_USER_WINNER_PARTY_ALIVE];


/*					wsprintf(szNOTIFY_MSG2, lMsg.Get(1167),	// "경험치 %d 와 %d 젠, %d 포인트를 추가로 획득하였습니다."
						iREWARD_EXP, 
						iREWARD_ZEN,
						iREWARD_SCR
						);
*/					
					// 혼석 떨굼 (iLootTime = 5 * 60 * 1000)
					if (CHECK_BLOODCASTLE(gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].MapNumber))
						DropChaosGem(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex);

					// 다리 점수를 랭킹서버에 누적
					SendRewardScore(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iREWARD_SCR);


					LogAddTD("[Blood Castle] (%d) Quest Complete Rewarded (Account:%s, Name:%s [State:%d], Exp:%d, ExtExp:%d, Zen:%d, Score:%d)", 
						iBridgeIndex+1,
						gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].AccountID,
						gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Name,
						BC_USER_WINNER_PARTY_ALIVE,
						gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_iBloodCastleEXP,
						iREWARD_EXP,
						iREWARD_ZEN,
						iREWARD_SCR
						);
				}
				break;
			case BC_USER_WINNER_PARTY_DEAD :		
				{
					// 퀘스트 완료자 추가 경험치
					iEXTRA_EXP += (m_BridgeData[iBridgeIndex].m_iBC_REMAIN_MSEC / 1000) * g_iBC_Add_Exp[iBridgeIndex][ADD_EXP_PER_SEC];
					// 경험치 증가
//					iREWARD_EXP = CalcSendRewardEXP (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iALIVE_USER_TOTAL_EXP * g_iQuestWinExpendEXP[iBridgeIndex][BC_REWARD_WINNER] / 100 + iEXTRA_EXP);
					iREWARD_EXP = CalcSendRewardEXP (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iEXTRA_EXP);
					// 젠 증가
					iREWARD_ZEN = CalcSendRewardZEN (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, g_iQuestWinExpendZEN[iBridgeIndex][BC_REWARD_WINNER]);
					// 점수 증가
					iREWARD_SCR = g_iBC_EventScore[iBridgeIndex][BC_USER_WINNER_PARTY_DEAD];

/*					wsprintf(szNOTIFY_MSG2, lMsg.Get(1167),	// "경험치 %d 와 %d 젠, %d 포인트를 추가로 획득하였습니다."
						iREWARD_EXP, 
						iREWARD_ZEN,
						iREWARD_SCR
						);
*/					
					// 다리 점수를 랭킹서버에 누적
					SendRewardScore(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iREWARD_SCR);

					LogAddTD("[Blood Castle] (%d) Quest Complete Rewarded (Account:%s, Name:%s [State:%d], Exp:%d, ExtExp:%d, Zen:%d, Score:%d)", 
						iBridgeIndex+1,
						gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].AccountID,
						gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Name,
						BC_USER_WINNER_PARTY_DEAD,
						gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_iBloodCastleEXP,
						iREWARD_EXP,
						iREWARD_ZEN,
						iREWARD_SCR
						);
				}
				break;
			}

			// 획득한 경험치와 젠을 알려준다.
			PMSG_DEVILSQUARERESULT pMsg;
			pMsg.MyRank = 1;	// 성공
			pMsg.Count = 255;
			memcpy(pMsg.Score[0].Name, gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Name, sizeof(pMsg.Score[0].Name));


			pMsg.Score[0].BonusExp		= iREWARD_EXP;


			pMsg.Score[0].BonusZen		= iREWARD_ZEN;
			pMsg.Score[0].TotalScore	= iREWARD_SCR;
			PHeadSetB((LPBYTE)&pMsg, 0x93, sizeof(PBMSG_HEAD) + 2 + sizeof(DevilSquareScoreInfo) * 2);

			DataSend(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, (LPBYTE)&pMsg, pMsg.h.size);
//			SendBridgeAnyMsg((LPBYTE)&pMsg, pMsg.h.size, iBridgeIndex);

		}

		// 이미 보상이 이루어졌음을 기록한다.
		m_BridgeData[iBridgeIndex].m_bBC_REWARDED = true;
	}
}


// 0x0049A8B0
void CBloodCastle::GiveReward_Fail(int iBridgeIndex)
{

	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	INT iUserWhoGotUltimateWeapon = -1;
	if ( (iUserWhoGotUltimateWeapon = GetWhoGotUltimateWeapon(iBridgeIndex)) != -1 ) {
		if (CHECK_LIMIT(iUserWhoGotUltimateWeapon, MAX_OBJECT)) {
			LogAddTD("[Blood Castle] (%d) (Account:%s, Name:%s) got Ultimate Weapon (%d) but Failed - Time Out", 
				iBridgeIndex+1,
				gObj[iUserWhoGotUltimateWeapon].AccountID,
				gObj[iUserWhoGotUltimateWeapon].Name,
				m_BridgeData[iBridgeIndex].m_btBC_QUEST_ITEM_NUMBER				
				);
		}
	}

	for (int i = 0 ; i < MAX_BLOODCASTLE_USER_COUNT ; i++) {
		if (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex == -1)
			continue;

		// 접속이 않되어 있다면 보상을 못받는다.
		if (gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Connected < 3) {
			continue;
		}

		if ((gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleIndex == -1) || (gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleSubIndex == -1))
			continue;

		// 사용자의 성문, 석상파괴 여부에 따라 추가적인 경험치를 준다.
		// 1 . 성문
		INT iEXTRA_EXP = 0;
		if ((gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].PartyNumber != -1) &&
			(gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].PartyNumber == m_BridgeData[iBridgeIndex].m_iExtraEXP_Kill_Door_Party)
			||
			(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex == m_BridgeData[iBridgeIndex].m_iExtraEXP_Kill_Door_Index)
			)
		{
			iEXTRA_EXP += g_iBC_Add_Exp[iBridgeIndex][ADD_EXP_KILL_DOOR];
		}

		// 2 . 석상
		if ((gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].PartyNumber != -1) &&
			(gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].PartyNumber == m_BridgeData[iBridgeIndex].m_iExtraEXP_Kill_Statue_Party)
			||
			(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex == m_BridgeData[iBridgeIndex].m_iExtraEXP_Kill_Statue_Index)
			)
		{
			iEXTRA_EXP += g_iBC_Add_Exp[iBridgeIndex][ADD_EXP_KILL_STATUE];
		}
		
		// 경험치 증가
		CalcSendRewardEXP (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, iEXTRA_EXP);

		// 다리 점수를 랭킹서버에 누적
		SendRewardScore(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, g_iBC_EventScore_Fail[iBridgeIndex]);

		LogAddTD("[Blood Castle] (%d) Quest Fail Rewarded (Account:%s, Name:%s, Score:%d, ExtEXP:%d)",
			iBridgeIndex+1,
			gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].AccountID,
			gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Name,
			g_iBC_EventScore_Fail[iBridgeIndex],
			iEXTRA_EXP
			);


		// 획득한 경험치와 젠을 알려준다.
		PMSG_DEVILSQUARERESULT pMsg;
		pMsg.MyRank = 0;	// 실패
		pMsg.Count = 255;
		memcpy(pMsg.Score[0].Name, gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Name, sizeof(pMsg.Score[0].Name));
		pMsg.Score[0].BonusExp		= iEXTRA_EXP;
		pMsg.Score[0].BonusZen		= 0;
		pMsg.Score[0].TotalScore	= g_iBC_EventScore_Fail[iBridgeIndex];
		PHeadSetB((LPBYTE)&pMsg, 0x93, sizeof(PBMSG_HEAD) + 2 + sizeof(DevilSquareScoreInfo) * 2);

		// 다리의 정식 등록자를 기준으로 블러드 캐슬맵에 없어도 살아만 있다면 메시지를 보내준다.
		if ((gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleIndex != -1) && (gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleSubIndex != -1)) {
			// 다만 재접한 사람이 인덱스가 겹치는 경우 제외
			DataSend(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, (LPBYTE)&pMsg, pMsg.h.size);
			LogAddTD("[Blood Castle] (%d) Send User Quest Fail Message (Account:%s, Name:%s [State:%d], MapNumber:%d)",
				iBridgeIndex+1,
				gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].AccountID,
				gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Name,
				m_BridgeData[iBridgeIndex].m_UserData[i].m_iUserState,
				gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].MapNumber
				);
		}

//		SendBridgeAnyMsg((LPBYTE)&pMsg, pMsg.h.size, iBridgeIndex);
	}	
}


// 0x0049AF90
int CBloodCastle::CalcSendRewardEXP(int iIndex, int iEXP) 
{
	if (iEXP <= 0)
		return 0;

	INT iRET_EXP = 0;
	INT iCAL_EXP = iEXP;

	

	if (!CHECK_LIMIT(iIndex, MAX_OBJECT))
		return 0;

	if (gObj[iIndex].Connected < 3)
		return 0;

	iRET_EXP = iCAL_EXP;

	if( gObj[iIndex].Type == OBJTYPE_CHARACTER ) {
		while (iCAL_EXP > 0) {
			if (iCAL_EXP > 0) {
				

				

//--> MODIFY_BUFF_EFFECT_SYSTEM_CHECKLOGIC 적용 후 아래코드 삭제할 예정

		// 계산이 끝난 보상 경험치에 경험치 비율을 적용시킴

				
//<--

	//버그 픽스후 삭제 예정 riverstyx

				iCAL_EXP = LevelUp( iIndex, iCAL_EXP );

			}
		}

		PMSG_KILLPLAYER_EXT	pkillMsg;

		PHeadSetBE((LPBYTE)&pkillMsg, 0x9C, sizeof( pkillMsg));		// 원래 0x16 이었으나 INT로 확장하기 위해 0x9C를 쓴다.

		pkillMsg.NumberH	= HIBYTE( 0xFFFF );
		pkillMsg.NumberL	= LOBYTE( 0xFFFF );
		pkillMsg.ExpH		= HIWORD( iRET_EXP ) ;
		pkillMsg.ExpL		= LOWORD( iRET_EXP ) ;
		pkillMsg.DamageH    = HIBYTE( 0 );
		pkillMsg.DamageL    = LOBYTE( 0 );


		// 사용자에게 보상경험치를 보낸다.
		DataSend(iIndex, (LPBYTE)&pkillMsg, pkillMsg.h.size);
	}

	
	return iRET_EXP;
}


// 0x0049B0E0
int CBloodCastle::CalcSendRewardZEN (int iIndex, int iZEN)
{
	if (iZEN <= 0)
		return 0;

	INT iRET_ZEN = 0;

	if (!CHECK_LIMIT(iIndex, MAX_OBJECT))
		return 0;

	if (gObj[iIndex].Connected < 3)
		return 0;

	gObj[iIndex].Money = gObjMoneyAddCapped(gObj[iIndex].Money, iZEN);	// SECURITY FIX (2026-12-02): capped, int zen used to wrap to negative

	iRET_ZEN = iZEN;


	GCMoneySend(iIndex, gObj[iIndex].Money);

	return iRET_ZEN;
}


// 0x0049B1C0
void CBloodCastle::DropChaosGem (int iIndex)
{
	if (!CHECK_LIMIT(iIndex, MAX_OBJECT))
		return;

	int iMaxHitUser = iIndex;
	int iType = ItemGetNumberMake(12, 15);
	ItemSerialCreateSend(gObj[iIndex].m_Index, BC_MAPNUMBER_BASE_CHAOSGEM + gObj[iIndex].MapNumber, (BYTE)gObj[iIndex].X, (BYTE)gObj[iIndex].Y, iType, 0, (BYTE)0, 0, 0, 0, iMaxHitUser);
}

// 0x0049B2A0
void CBloodCastle::SendRewardScore (int iIndex, int iSCORE)	// 랭킹서버에 보상점수를 보낸다.
{
	if (!CHECK_LIMIT(iIndex, MAX_OBJECT))
		return;

	PMSG_ANS_BLOODCASTLESCORE pMsg;	
	
	pMsg.h.c		= PMHC_BYTE;
	pMsg.h.headcode	= 0x07;
	pMsg.h.size		= sizeof( pMsg );

	pMsg.Score	= iSCORE;
	pMsg.BridgeNum = gObj[iIndex].m_cBloodCastleIndex;
	pMsg.Class = gObj[iIndex].Class;

	pMsg.ServerCode=gGameServerCode;
	memcpy(pMsg.AccountID, gObj[iIndex].AccountID, MAX_IDSTRING);
	memcpy(pMsg.GameID,    gObj[iIndex].Name, MAX_IDSTRING);

	
	// 실제로 랭킹서버에 전송하는 부분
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
		wsRServerCli.DataSend((char*)&pMsg, pMsg.h.size);
}




// 0x0049B440
void CBloodCastle::SendBridgeAnyMsg(LPBYTE lpMsg, int iSize, int iBridgeIndex )		// 특정 다리의 사용자들에게 메시지를 보낸다.
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	for (INT i = 0 ; i < MAX_BLOODCASTLE_USER_COUNT ; i++) {
		if (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex != -1) {
			if(gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Connected == 3)
			{
				// 다리의 정식 등록자를 기준으로 블러드 캐슬맵에 없어도 살아만 있다면 메시지를 보내준다.
				if ((gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleIndex != -1) && (gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].m_cBloodCastleSubIndex != -1))
					DataSend(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, (LPBYTE)lpMsg, iSize);
			}
		}
	}
}


// 0x0049B5C0
void CBloodCastle::SendAllUserAnyMsg(LPBYTE lpMsg, int iSize)						// 접속해있는 모든 사용자들에게 메시지를 보낸다.
{
	for( int i=ALLOC_USEROBJECTSTART ; i<MAX_OBJECT; i++)
	{
		if( (gObj[i].Connected == 3) && (gObj[i].Type == OBJTYPE_CHARACTER))
		{

			DataSend(i, (LPBYTE)lpMsg, iSize);
		}
	}
}


// 0x0049B650
void CBloodCastle::SetMonsterKillCount		(int iBridgeIndex)						// 특정 다리의 몬스터 제거 할당수를 지정한다.
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return;

	INT iTOT_USER_COUNT		= 0;
	INT iLIVE_USER_COUNT	= 0;
	INT iKILL_USER_COUNT	= 0;

	for (INT i = 0 ; i < MAX_BLOODCASTLE_USER_COUNT ; i++) {
		
		
		if (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex != -1) {
			iTOT_USER_COUNT++;

			if (CHECK_BLOODCASTLE(gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].MapNumber)) {
				if (gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Connected > 2) {
					iLIVE_USER_COUNT++;
				}
				else {
					iKILL_USER_COUNT++;
				
				}
			}
			else {
				iKILL_USER_COUNT++;
			}
		}
	}
	
//	m_BridgeData[iBridgeIndex].m_iBC_MONSTER_MAX_COUNT = (iTOT_USER_COUNT * BC_PERUSER_MONSTER_KILL) - (iKILL_USER_COUNT * BC_PERUSER_MONSTER_KILL * 8 /10);

	m_BridgeData[iBridgeIndex].m_iBC_MONSTER_MAX_COUNT = iLIVE_USER_COUNT * BC_PERUSER_MONSTER_KILL;
}


// 0x0049B820
bool CBloodCastle::CheckMonsterKillCount	(int iBridgeIndex)		// 특정 다리의 몬스터 제거 할당수가 채워졌는지 확인한다.
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return false;

	if (m_BridgeData[iBridgeIndex].m_iBC_MONSTER_KILL_COUNT >= m_BridgeData[iBridgeIndex].m_iBC_MONSTER_MAX_COUNT)
		return true;

	return false;
}


// 0x0049B8B0
bool CBloodCastle::CheckMonsterKillSuccess	(int iBridgeIndex)		// 특정 다리의 몬스터 제거 할당수가 채워졌는지 확인한다.
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return false;

	return m_BridgeData[iBridgeIndex].m_bBC_MONSTER_KILL_COMPLETE;
}


// 0x0049B910
bool CBloodCastle::CheckBossKillCount	(int iBridgeIndex)			// 특정 다리의 보스 몬스터 제거 할당수가 채워졌는지 확인한다.
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return false;

	if (m_BridgeData[iBridgeIndex].m_iBC_BOSS_MONSTER_KILL_COUNT >= m_BridgeData[iBridgeIndex].m_iBC_BOSS_MONSTER_MAX_COUNT)
		return true;

	return false;
}


// 0x0049B9A0
bool CBloodCastle::CheckBossKillSuccess	(int iBridgeIndex)		// 특정 다리의 보스 몬스터 제거 할당수가 채워졌는지 확인한다.
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return false;

	return m_BridgeData[iBridgeIndex].m_bBC_BOSS_MONSTER_KILL_COMPLETE;
}


// 0x0049BA00
bool CBloodCastle::CheckEveryUserDie	(int iBridgeIndex)			// 특정 다리의 모든 사용자가 맵에 없거나 죽었는지 확인한다.
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return false;

	bool bRET_VAL = true;

	for (INT i = 0 ; i < MAX_BLOODCASTLE_USER_COUNT ; i++) {
		if (m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex != -1) {
			if (!CHECK_LIMIT(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, MAX_OBJECT)) {
				LogAddTD("error-L3 : [Blood Castle] (%d) User Out of Bound UserIndex:%d, SubIndex:%d", iBridgeIndex+1, m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, i);
				continue;
			}

			if (gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].MapNumber == MAP_INDEX_BLOODCASTLE1 + iBridgeIndex) {
				if (gObj[m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex].Connected > 2) {
					// 블러드맵 안에도 있고 버젓이 살아있다면 아직 다 죽지 않은 것이다.
					bRET_VAL = false;
				}
				else
				{
					LogAddTD("error-L3 : [Blood Castle] (%d) Connection Closed UserIndex:%d, SubIndex:%d", iBridgeIndex+1, m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, i);
				}
			}
			else {
				if (!m_BridgeData[iBridgeIndex].m_UserData[i].m_bSendQuitMsg) {
					// 아직 종료메시지를 보내주지 않았다면 종료되었다는 메시지를 여기서 보내준다.
					m_BridgeData[iBridgeIndex].m_UserData[i].m_bSendQuitMsg = true;

					PMSG_STATEBLOODCASTLE pMsg;
					PHeadSetB((LPBYTE)&pMsg, 0x9B, sizeof(pMsg));
					pMsg.btPlayState		= BC_STATE_END;
					pMsg.wRemainSec			= 0;
					pMsg.wMaxKillMonster	= 0;
					pMsg.wCurKillMonster	= 0;
					pMsg.wUserHaveWeapon	= 0;
					pMsg.btWeaponNum		= -1;

					DataSend(m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex, (LPBYTE)&pMsg, pMsg.h.size);
				}
			}
		}
	}

	return bRET_VAL;
}


// 0x0049BCE0
bool CBloodCastle::CheckAngelKingExist	(int iBridgeIndex)			// 특정 다리의 대천사가 있는지 없는지 체크 -> 없으면 만들어줌
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return false;

	bool bRET_VAL = false;

	if (m_BridgeData[iBridgeIndex].m_iAngelKingPosNum == -1) {
		// 아예 대천사가 몬스터 포지션에서 빠졌다. -> 치명적인 에러
		LogAddTD("[Blood Castle] (%d) Angel King's Monster Position Doesn't Exist", iBridgeIndex+1);
		return false;
	}

	for( int i=0 ; i<ALLOC_USEROBJECTSTART ; i++) {
		if( gObj[i].Connected == 3 && (gObj[i].Type == OBJTYPE_NPC) ) {
			if (gObj[i].Class == NPC_ANGELKING) {
				if (gObj[i].MapNumber == MAP_INDEX_BLOODCASTLE1 + iBridgeIndex) {
					// 대천사가 있다면 -> 그냥 나간다.
					bRET_VAL = true;
					break;
				}
			}
		}
	}

	if (!bRET_VAL) {
		// 대천사가 없다!! -> 만든다
		int result = gObjAdd();
		if( result >= 0 )
		{
			gObjSetPosMonster(result, m_BridgeData[iBridgeIndex].m_iAngelKingPosNum);
			gObjSetMonster(result, NPC_ANGELKING);

			gObj[result].m_cBloodCastleIndex = gObj[result].MapNumber - MAP_INDEX_BLOODCASTLE1;

			bRET_VAL = true;
		}
		else {
			LogAddTD("[Blood Castle] (%d) Angel King - gObjAdd() failed (no space to add monster, result:%d)", iBridgeIndex+1, result);
			return false;
		}
	}

	return bRET_VAL;
}


// 0x0049BED0
int CBloodCastle::GetWhoGotUltimateWeapon (int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return -1;

	int iBridgeUserIndex = -1;


	for (int i = 0 ; i < MAX_BLOODCASTLE_USER_COUNT ; i++) {
		int iIndex = m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex;

		if (!CHECK_LIMIT(iIndex, MAX_OBJECT))
			continue;

		if ((gObj[iIndex].Type != OBJTYPE_CHARACTER) || (gObj[iIndex].Connected <= 2))
			continue;

		if (!CHECK_BLOODCASTLE(gObj[iIndex].MapNumber))
			continue;

		for(int x=0; x<MAX_INVENTORY; x++)
		{
			if( gObj[iIndex].pInventory[x].IsItem() == TRUE )
			{
				if( gObj[iIndex].pInventory[x].m_Type == MAKE_ITEMNUM(13, 19) )		// 대천사 시리즈가 존재한다면
				{
					INT iITEM_LEVEL = gObj[iIndex].pInventory[x].m_Level;			// 아이템 레벨을 얻는다.
					if (CHECK_LIMIT(iITEM_LEVEL, 3)) {
						if (m_BridgeData[iBridgeIndex].m_nBC_QUESTITEM_SERIAL != -1) {
							if (m_BridgeData[iBridgeIndex].m_nBC_QUESTITEM_SERIAL == gObj[iIndex].pInventory[x].m_Number) {
								// 시리얼까지 맞다. -> 이 케릭이 대천사의 절대무기를 가지고 있는것이 확실함
								iBridgeUserIndex = iIndex;
								break;
							}
						}
					}
				}
			}
		}
	}

	return iBridgeUserIndex;
}


// 0x0049C180
int CBloodCastle::GetCurrentLiveUserCount (int iBridgeIndex)
{
	if (!CHECK_LIMIT(iBridgeIndex, MAX_BLOODCASTLE_BRIDGE_COUNT))
		return -1;

	int iRetLiveUserCount = 0;


	for (int i = 0 ; i < MAX_BLOODCASTLE_USER_COUNT ; i++) {
		int iIndex = m_BridgeData[iBridgeIndex].m_UserData[i].m_iIndex;

		if (!CHECK_LIMIT(iIndex, MAX_OBJECT))
			continue;

		if (!CHECK_BLOODCASTLE(gObj[iIndex].MapNumber))
			continue;

		if (gObj[iIndex].Type != OBJTYPE_CHARACTER)
			continue;

		if (gObj[iIndex].Connected > 2) {
			iRetLiveUserCount++;
		}
	}

	return iRetLiveUserCount;
}




// 0x0049C300
bool CBloodCastle::CheckUserHaveUlimateWeapon (int iIndex)						// 사용자를 검색하여 절대무기를 가지고 있는지 확인
{
	if(!CHECK_LIMIT( iIndex, MAX_OBJECT ) )
		return false;

	if ((gObj[iIndex].Type != OBJTYPE_CHARACTER) || (gObj[iIndex].Connected <= 2))
		return false;

	bool bRetVal = false;

	for(int x=0; x<MAX_INVENTORY; x++)
	{
		if( gObj[iIndex].pInventory[x].IsItem() == TRUE )
		{
			if( 
				(gObj[iIndex].pInventory[x].m_Type == MAKE_ITEMNUM(0, 19)) ||	// 절대검
				(gObj[iIndex].pInventory[x].m_Type == MAKE_ITEMNUM(5, 10)) ||	// 절대지팡이		
				(gObj[iIndex].pInventory[x].m_Type == MAKE_ITEMNUM(4, 18))		// 절대석궁			
				)
			{
				// 위의 세가지 아이템 중 하나라도 가지고 있다면 참
				bRetVal = true;
				break;
			}
		}
	}

	return bRetVal;
}
