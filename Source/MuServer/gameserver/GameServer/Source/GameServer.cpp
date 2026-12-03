// GameServer.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "resource.h"
#include <stdio.h>
#include "..\\Include\\Prodef.H"
#include "..\\Include\\SProdef.h"
#include "wsGameServer.h"
#include "wsJoinServerCli.h"
#include "Gamemain.h"
#include "User.h"
#include "Shop.h"
#include "GameServer.h"
#include "Closeplayer.h"
#include "WhisperCash.h"
#include "MagicDamage.h"
#include "Acceptip.h"
#include "Giocp.h"
#include "DragonEvent.h"
#include "Dirpath.h"
#include "DBSockMng.h"
#include "ChaosBox.h"
#include "AttackEvent.h"
#include "EledoradoEvent.h"
#include "BloodCastle.h"
#include "DSProtocol.h"
#include "ZoneUiGs.h"
#include <commctrl.h>
#pragma comment(lib, "comctl32.lib")	// 0.96.40: o exe importa COMCTL32 (ordinal 17, InitCommonControls)

extern wsJoinServerCli  wsDataCli;
//----------------------------------------------------------------------------
// E X T E R N
//----------------------------------------------------------------------------
extern CWhisperCash	WhisperCash;
extern CDirPath		gDirPath;



#define MAX_LOADSTRING 100

#define MTIME_HOUR			1001
#define MTIME_SECOND		1002	// 1초에 한번씩 호출되는 타이머
#define MTIME_DAY			1003
// 0.96.40: ids and intervals from the binary (SetTimer at 0x0048FA70, WM_TIMER in WndProc 0x0048FD80).
#define MTIME_100			1004	// 100 ms: Blood Castle
#define MTIME_300			1005	// 300 ms: MoveMonsterProc
#define MTIME_500			1006	// 500 ms: MonsterAndMsgProc
#define MTIME_MIN			1007	// 10 s: cDBSMng.Connect
#define MTIME_DBSGUILDLISTREQUEST	1008
// SECURITY FIX N17 (2026-12-03): safe shutdown (saves every character before the window closes).
#define MTIME_SAFECLOSE		1009
#define SAFECLOSE_MAX_WAIT	(30*1000)	// gives up waiting for the players to be saved after 30 s
#define SAFECLOSE_FLUSH		(3*1000)	// then 3 s more so the DataServer/JoinServer sockets flush the saves	// 1 s, uma vez: DGGuildListRequest


// Global Variables:
HINSTANCE hInst;								// current instance
HWND  ghWnd;
TCHAR szTitle[MAX_LOADSTRING];								// The title bar text
TCHAR szWindowClass[MAX_LOADSTRING];								// The title bar text

// Foward declarations of functions included in this code module:
ATOM				MyRegisterClass(HINSTANCE hInstance);
BOOL				InitInstance(HINSTANCE, int);
LRESULT CALLBACK	WndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK	About(HWND, UINT, WPARAM, LPARAM);


int GameServerStart();
int AllServerStart();

extern CwsGameServer	wsGServer;
extern wsJoinServerCli	wsJServerCli;
extern wsJoinServerCli	wsJDataCli;
extern CDragonEvent*	DragonEvent;
extern CAttackEvent*	AttackEvent;

int		gCurPaintMapNumber=0;
int		gCurPaintType=0;
int		gCurPaintPlayer=0;

int		gCloseMsgTime=0;
int		gCloseMsg=0;

int		gServerReady=0;	// 인증서버와 데이터서버 모두 접속이 완료되었는가?
char	JoinServerIp[256]="";
char	DataServerIp[256]="";


int APIENTRY WinMain(HINSTANCE hInstance,
                     HINSTANCE hPrevInstance,
                     LPSTR     lpCmdLine,
                     int       nCmdShow)
{
 	// TODO: Place code here.
	MSG msg;
	HACCEL hAccelTable;

	// Initialize global strings
	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_GAMESERVER, szWindowClass, MAX_LOADSTRING);
	MyRegisterClass(hInstance);
	// 0.96.40 (WinMain): InitCommonControls() between MyRegisterClass and InitInstance, for the
	// progress bar of the guild list window (IDD_GUILDLISTSTATE)
	InitCommonControls();

	// Perform application initialization:
	if (!InitInstance (hInstance, nCmdShow)) 
	{
		return FALSE;
	}

	hAccelTable = LoadAccelerators(hInstance, (LPCTSTR)IDC_GAMESERVER);
	GiocpInit();
	GameMainInit(ghWnd);

	WORD serverport;

	if( strlen(lpCmdLine) > 1 ) sscanf(lpCmdLine, "%s %d %s %d %d", JoinServerIp, &JoinServerPort, DataServerIp, &DataServerPort, &serverport);
	else {
		serverport		= DEFMAPSERVERPORT;
		JoinServerPort	= DEFJOINSERVERPORT;
		DataServerPort	= DEFDATASERVERPORT;
		
		MsgBox(lMsg.Get(114));
	}
	GameServerPort = serverport;
		
	AllServerStart();
	
	while (GetMessage(&msg, NULL, 0, 0)) 
	{
		if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg)) 
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}
	return msg.wParam;
}

// 모든 서버를 시작한다.
// 0.96.40 (0x0048F950). With DevilSquareEventConnect at 0 the GS requires the Ranking Server; with
// EventChipServerConnect other than 0, the Event Server. If one of them fails, it warns and stops here,
// without connecting to the DataServer.
int AllServerStart()
{
	if( !JoinServerConnected )
	{
		if( GMJoinServerConnect(JoinServerIp, WM_ASS_JOINCLIMSG) == FALSE )
		{
			MsgBox(lMsg.Get(400));
			return FALSE;
		}
	}

	if( !DevilSquareEventConnect && !IsDevilSquareEventConnected )
	{
		if( GMRankingServerConnect(gDevilSquareEventServerIp, WM_ASS_RANKINGCLIMSG) == FALSE )
		{
			MsgBox("Ranking Server에 접속 안됨");
			return FALSE;
		}
		IsDevilSquareEventConnected = TRUE;
	}

	if( EventChipServerConnect && !IsEventChipServerConnected )
	{
		if( GMEventChipServerConnect(gEventChipServerIp, WM_ASS_EVENTCHIPCLIMSG) == FALSE )
		{
			MsgBox("Event Chip Server에 접속 안됨");
			return FALSE;
		}
		IsEventChipServerConnected = TRUE;
	}

	cDBSMng.Connect();
	return TRUE;
}

// 게임서버를 시작한다.
int GameServerStart()
{
	if( GameMainServerCreate(WM_ASS_SERVERMSG, WM_ASS_CLIENTMSG) == FALSE )
	{
		MsgBox(lMsg.Get(398));
		return FALSE;
	}

	CreateGIocp(GameServerPort);

	SetTimer(ghWnd, 100, 2000, NULL);
	//SetTimer(ghWnd, 100, 500, NULL);
	SetTimer(ghWnd, 101, 1000, NULL);
	SetTimer(ghWnd, MTIME_HOUR, 1000*60, NULL);
	SetTimer(ghWnd, MTIME_DAY, (1000*60), NULL);
	SetTimer(ghWnd, MTIME_MIN, 1000*10, NULL);
	//SetTimer(ghWnd, MTIME_DAY, 1000, NULL);
	//SetTimer(ghWnd, 1000, 1000, NULL);
	SetTimer(ghWnd, 1000, 1000, NULL);
	SetTimer(ghWnd, MTIME_SECOND, 1000, NULL);
	SetTimer(ghWnd, MTIME_500, 500 , NULL);
	SetTimer(ghWnd, MTIME_300, 300 , NULL);
	SetTimer(ghWnd, MTIME_100, 100 , NULL);
	SetTimer(ghWnd, MTIME_DBSGUILDLISTREQUEST, 1000, NULL);

	return TRUE;
}

//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
//  COMMENTS:
//
//    This function and its usage is only necessary if you want this code
//    to be compatible with Win32 systems prior to the 'RegisterClassEx'
//    function that was added to Windows 95. It is important to call this function
//    so that the application will get 'well formed' small icons associated
//    with it.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
	WNDCLASSEX wcex;

	wcex.cbSize = sizeof(WNDCLASSEX); 

	wcex.style			= CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc	= (WNDPROC)WndProc;
	wcex.cbClsExtra		= 0;
	wcex.cbWndExtra		= 0;
	wcex.hInstance		= hInstance;
	wcex.hIcon			= LoadIcon(hInstance, (LPCTSTR)IDI_GAMESERVER);
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW+1);
	wcex.lpszMenuName	= (LPCSTR)IDC_GAMESERVER;
	wcex.lpszClassName	= szWindowClass;
	wcex.hIconSm		= LoadIcon(wcex.hInstance, (LPCTSTR)IDI_SMALL);

	return RegisterClassEx(&wcex);
}

//
//   FUNCTION: InitInstance(HANDLE, int)
//
//   PURPOSE: Saves instance handle and creates main window
//
//   COMMENTS:
//
//        In this function, we save the instance handle in a global variable and
//        create and display the main program window.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   HWND hWnd;

   hInst = hInstance; // Store instance handle in our global variable

   hWnd = CreateWindow(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, NULL, NULL, hInstance, NULL);

   if (!hWnd)
   {
      return FALSE;
   }

#if (GS_UI_ZONEEMU == 1)
   ZoneGsAttach(hWnd);	// #115: ZoneEmu window (only the display changes)
#endif

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   ghWnd = hWnd;
   return TRUE;
}

//
//  FUNCTION: WndProc(HWND, unsigned, WORD, LONG)
//
//  PURPOSE:  Processes messages for the main window.
//
//  WM_COMMAND	- process the application menu
//  WM_PAINT	- Paint the main window
//  WM_DESTROY	- post a quit message and return
//
//
#include "..\\Include\\Prodef.h"
#include "Protocol.h"

extern void CSPJoinIdPassRequest(LPPMSG_IDPASS lpMsg, short aIndex);
extern void GJPGetCharListRequest(short aIndex);
extern void CSPJoinIdPassRequest(LPPMSG_IDPASS lpMsg, int aIndex);

extern void GraphPaint(HWND hWnd);

extern void TestSend();

extern int gServerMaxUser;
extern void CSPJoinIdPassRequestTEST(LPPMSG_IDPASS lpMsg, int aIndex);

void CGPCharacterMapJoinRequest(LPPMSG_CHARMAPJOIN lpMsg, int aIndex);


void TestDSSend();

extern int gCurConnectUser;

// SECURITY FIX N17 (2026-12-03): before, WM_CLOSE (Stop.bat's taskkill too) opened "GameServer close?" and
// waited for a click; Stop.bat then killed it with /f after 15 s, and DestroyWindow never saved anyone anyway
// (GameMainFree does not save the characters). Now closing disconnects every player (gObjDel saves the
// character on the DataServer and logs the account out on the JoinServer, which sets ConnectStat = 0), keeps
// the message loop running so the sockets flush the saves, and only then destroys the window.
// The confirmation stays for the X button, Alt+F4 and File > Exit; a plain WM_CLOSE (taskkill) does not ask.
static int   gSafeCloseState = 0;	// 0 = running, 1 = waiting for the players, 2 = flushing
static DWORD gSafeCloseTime  = 0;

static int GameServerOnlineCharacters()
{
	int count = 0;
	for( int n=ALLOC_USEROBJECTSTART; n<MAX_OBJECT; n++ )
	{
		if( gObj[n].Connected > 0 && gObj[n].Type == OBJTYPE_CHARACTER ) count++;
	}
	return count;
}

static void GameServerBeginSafeClose(HWND hWnd)
{
	if( gSafeCloseState != 0 ) return;
	gSafeCloseState = 1;
	gSafeCloseTime  = GetTickCount();
	LogAddC(LOGC_RED, "[Close] Saving %d character(s) and closing the GameServer...", GameServerOnlineCharacters());
	gObjAllDisconnect();
	SetTimer(hWnd, MTIME_SAFECLOSE, 250, NULL);
}

static void GameServerSafeCloseTimer(HWND hWnd)
{
	if( gSafeCloseState == 1 )
	{
		int online = GameServerOnlineCharacters();
		if( online == 0 || GetTickCount()-gSafeCloseTime > SAFECLOSE_MAX_WAIT )
		{
			if( online > 0 ) LogAddC(LOGC_RED, "[Close] %d character(s) still online after %d s", online, SAFECLOSE_MAX_WAIT/1000);
			gSafeCloseState = 2;
			gSafeCloseTime  = GetTickCount();
		}
	}
	else if( gSafeCloseState == 2 )
	{
		if( GetTickCount()-gSafeCloseTime > SAFECLOSE_FLUSH )
		{
			KillTimer(hWnd, MTIME_SAFECLOSE);
			LogAddC(LOGC_RED, "[Close] Characters saved, closing.");
			DestroyWindow(hWnd);
		}
	}
}

static BOOL GameServerAskClose()
{
	// 0.96.40 (GsWndProc 0x0048FD80): with gLanguage 3 closes without asking
	if( gLanguage == 3 ) return TRUE;
	return MessageBox(ghWnd, "GameServer close?", "Close", MB_YESNO) == IDYES;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	int wmId, wmEvent;
	//PAINTSTRUCT ps;
	//HDC hdc;
	//TCHAR szHello[MAX_LOADSTRING];
	//LoadString(hInst, IDS_HELLO, szHello, MAX_LOADSTRING);

#if (GS_UI_ZONEEMU == 1)
	// #115: the ZoneEmu window handles only the screen (painting, mouse, search keyboard); the rest follows below
	{
		LRESULT zr;
		if( ZoneGsWndProc(hWnd, message, wParam, lParam, &zr) == TRUE ) return zr;
	}
#endif

	switch (message) 
	{
		case WM_COMMAND:
			wmId    = LOWORD(wParam); 
			wmEvent = HIWORD(wParam); 
			// Parse the menu selections:
			switch (wmId)
			{
				case IDM_ABOUT:
#if (GS_UI_ZONEEMU == 1)
				   if( ZoneGsAbout(hWnd) ) break;	// #115: drawn About (without the new window, the usual dialog)
#endif
				   DialogBox(hInst, (LPCTSTR)IDD_ABOUTBOX, hWnd, (DLGPROC)About);
				   break;
				case IDM_EXIT:
				   if( GameServerAskClose() ) GameServerBeginSafeClose(hWnd);	// SECURITY FIX N17
				   break;
				case ID_MENU_DISPLAYER :
					{
					Ccloseplayer	cp;
					cp.Load("closeplayer.txt");
					}
					break;
				case ID_MENU_DISCONNECT :
					gObjAllDisconnect();
					break;
				case ID_MENU_USERLOGOUT :
					gObjAllLogOut();
					break;
				// 0.96.40 (GsWndProc 0x0048FD80): without ID_LOAD_SKILLLOAD or ID_LOAD_ITEM, which do not exist in the binary
				case ID_LOAD_MONSTERPOS :
					GameMonsterAllCloseAndReLoad();
					break;
				case ID_LOAD_SHOP :
					ShopDataLoad();
					break;
				case ID_LOAD_ACCEPTIPLOAD :
					acceptIP.Load(gDirPath.GetNewPath("Iplist.dat"));
					break;
				case ID_MENUGAMESERVEROPTIONLOAD :	// 게임서버 정보 옵션 읽기
					ReadCommonServerInfo();
					break;
				case ID_VIEW_LOG :
					gCurPaintType = 0;
					break;
				case ID_MAP_1 :
					gCurPaintMapNumber = 0; 
					gCurPaintType = 1;
					break;
				case ID_MAP_2 :
					gCurPaintType = 1;
					gCurPaintMapNumber = 1; 
					break;
				case ID_MAP_3 : 
					gCurPaintType = 1;
					gCurPaintMapNumber = 2; 
					break;
				case ID_MAP_4 :
					gCurPaintType = 1;
					gCurPaintMapNumber = 3; 
					break;
				case ID_MENUITEM_EVENT :
					if( DragonEvent->GetState() )
					{
						DragonEvent->End();
					}
					else DragonEvent->Start();
					break;				
				case ID_MENUITEM_FIRECRACKER :	// 0.96.40 (GsWndProc 0x0048FD80): liga/desliga o FireCracker
					gFireCrackerEvent = gFireCrackerEvent ? 0 : 1;
					break;
				case ID_MENUITEM_XMAS :			// 0.96.40 (GsWndProc 0x0048FD80): toggles the Christmas event
					gXMasEvent = gXMasEvent ? 0 : 1;
					break;
				case ID_MENU_FIVECLOSE :
					if( gCloseMsg == 0 )
					{
						gCloseMsgTime=300;
						gCloseMsg=1;
						AllSendServerMsg(lMsg.Get(1128));
					}
					break;
				case ID_MENU_THREECLOSE :
					if( gCloseMsg == 0 )
					{
						gCloseMsgTime=180;
						gCloseMsg=2;
						AllSendServerMsg(lMsg.Get(1129));	// "3분후 서버가 자동 종료 됩니다."
					}
					break;
				case ID_MENU_ONECLOSE :
					if( gCloseMsg == 0 )
					{
						gCloseMsgTime=60;
						gCloseMsg=3;
						AllSendServerMsg(lMsg.Get(1130));//1분후 서버가 자동 종료 됩니다
					}
					break;
				default:
				   return DefWindowProc(hWnd, message, wParam, lParam);
			}
			break;
		/*case WM_PAINT:
			hdc = BeginPaint(hWnd, &ps);
			// TODO: Add any drawing code here...
			RECT rt;
			GetClientRect(hWnd, &rt);
			DrawText(hdc, szHello, strlen(szHello), &rt, DT_CENTER);
			EndPaint(hWnd, &ps);
			break;*/
		case WM_ASS_SERVERMSG :
			GMServerMsgProc(wParam, lParam);
			break;
		case WM_ASS_CLIENTMSG :
			{
			int wp=wParam;
			int lp=lParam;
			GMClientMsgProc(wParam, lParam);
			//GMClientMsgProc(wp, lp);
			}
			break;
		case WM_ASS_JOINCLIMSG :
			GMJoinClientMsgProc(wParam, lParam);
			break;
		case WM_ASS_DATACLIMSG :
			//GMDataClientMsgProc(wParam, lParam);
			cDBSMng.MsgProc(0, wParam, lParam);
			break;
		case WM_ASS_DATACLIMSG+1 :
			cDBSMng.MsgProc(1, wParam, lParam);
			//GMDataClientMsgProc(wParam, lParam);
			break;
		case WM_ASS_RANKINGCLIMSG :
			GMRankingClientMsgProc(wParam, lParam);
			break;
		case WM_ASS_EVENTCHIPCLIMSG :
			GMEventChipClientMsgProc(wParam, lParam);
			break;
		case WM_ASS_EXDATACLIMSG :
			ExDataClientMsgProc(wParam, lParam);
			break;
		case WM_ASS_CREATEGAMESERVER :	// 게임서버를 만들어도 되는가?
			if( gServerReady == 2 )
			{
				GameServerStart();
			}
			break;
		case WM_TIMER :
			switch( wParam )
			{
			case MTIME_SAFECLOSE :	// SECURITY FIX N17
				GameServerSafeCloseTimer(hWnd);
				break;
			case 100 :
#if (GS_UI_ZONEEMU == 1)
				if( ZoneGsTimerPaint(hWnd) ) break;	// #115: log and viewport in the new window
#endif
				{
				RECT rect;
				HDC hdc = GetDC(hWnd);

				GetClientRect(hWnd, &rect);
				FillRect(hdc, &rect, (HBRUSH)GetStockObject(WHITE_BRUSH));	
				ReleaseDC(hWnd, hdc);
	
				if( gCurPaintType == 0 ) {
					if( LogTextPaint != NULL ) LogTextPaint(hWnd);
				}
				gObjViewportPaint(hWnd, gCurPaintPlayer);
				}
				//GraphPaint(hWnd);
				break;
			case MTIME_500 :
				MonsterAndMsgProc();
				break;
			case MTIME_300 :
				MoveMonsterProc();
				break;
			case MTIME_100 :	// 0.96.40: T47
				g_BloodCastle.Run();
				break;
			case MTIME_DBSGUILDLISTREQUEST :	// 0.96.40: T45
				DGGuildListRequest();
				KillTimer(ghWnd, MTIME_DBSGUILDLISTREQUEST);
				break;
			case 101 :
				{
				int n;
				for( n=0; n<MAX_OBJECT; n++)
					gObjStateSetCreate(n);
				
				for( n=0; n<MAX_OBJECT; n++)
					gObjViewportListDestroy(n);
								
				for( n=0; n<MAX_OBJECT; n++)
				{
					gObjViewportListCreate(n);
					
				}
				
				for( n=0; n<MAX_OBJECT; n++)
					gObjViewportListProtocol(n);
				gObjSetState();
				
				GameServerInfoSend();
				//LogAdd("Server info send");
				
				}
				break;
			case 1000 :

				{
				for( int n=0; n<MAX_MAP; n++)
				{
					MapC[n].WeatherVariationProcess();
				}
				wsGServer.m_SendSec = wsGServer.m_SendSecTmp;
				wsGServer.m_RecvSec = wsGServer.m_RecvSecTmp;
				wsGServer.m_SendSecTmp = 0;
				wsGServer.m_RecvSecTmp = 0;	
				DragonEvent->Run();
				AttackEvent->Run();
				gEledoradoEvent.Run();	// 0.96.40 (0x0049055B)
				}
				break;
			case MTIME_SECOND :
				{				
				if( gCloseMsg )
				{					
					gCloseMsgTime--;
					if( gCloseMsgTime <= 1 )
					{						
						if( gCloseMsgTime == 1 )
						{
							AllSendServerMsg(lMsg.Get(449));
							LogAddC(LOGC_RED, lMsg.Get(449));
						}
					}
					else
					{
						if((gCloseMsgTime%10) == 0 )
						{
							char szTemp[256];
							wsprintf(szTemp,lMsg.Get(450), gCloseMsgTime);
							AllSendServerMsg(szTemp);
							LogAddC(LOGC_RED, szTemp);
						}
					}
					if( gCloseMsgTime < 0 )
					{
						KillTimer(ghWnd, MTIME_SECOND);
						gObjAllLogOut();
						gCloseMsgTime = 0;
						gCloseMsg = 0;
					}
				}
				}
				gObjSecondProc();
				break;
			case MTIME_HOUR :
				WhisperCash.TimeCheckCashDelete();
				break;
			case MTIME_MIN :
				cDBSMng.Connect();
				break;
			case MTIME_DAY :
				LogDateChange();	// 0.96.40 (GsWndProc 0x0048FD80): without checking the return
				break;
			}
			break;
		case WM_SYSCOMMAND :
			// SECURITY FIX N17 (2026-12-03): X button / Alt+F4 ask first, then close saving everyone.
			if( (wParam & 0xFFF0) == SC_CLOSE )
			{
				if( GameServerAskClose() ) GameServerBeginSafeClose(hWnd);
				break;
			}
			return DefWindowProc(hWnd, message, wParam, lParam);
		case WM_CLOSE :
			// SECURITY FIX N17 (2026-12-03): taskkill (Stop.bat) and internal closes: save everyone, no dialog.
			GameServerBeginSafeClose(hWnd);
			break;
		case WM_KEYDOWN :
			switch( wParam )
			{
			case VK_F1 :
				gCurPaintPlayer--;
				if( gCurPaintPlayer < 0 ) gCurPaintPlayer = 0;
				break;
			case VK_F2 :
				gCurPaintPlayer++;
				if( gCurPaintPlayer > MAX_OBJECT-1 ) gCurPaintPlayer = MAX_OBJECT-1;
				break;
			case VK_F4 :
				//GameMainServerCreate(WM_ASS_SERVERMSG, WM_ASS_CLIENTMSG);
				//TestDSSend();
				{
				/*PMSG_IDPASS Msg;
				strcpy(Msg.Id,"saemsong");
				strcpy(Msg.Pass,"ssman");	
				Msg.CliVersion[0] = szClientVersion[0];
				Msg.CliVersion[1] = szClientVersion[1];
				Msg.CliVersion[2] = szClientVersion[2];
				CSPJoinIdPassRequest(&Msg, 0);
				*/
				}
				break;
			case VK_F5 : 
				gServerMaxUser-=10;
				if( gServerMaxUser < 10 ) gServerMaxUser = 10;
				break;
			case VK_F6 :
				gServerMaxUser+=10;
				if( gServerMaxUser > 1500 ) gServerMaxUser = 1500;
				break;
			case VK_F7 :
				{
					PMSG_CHARMAPJOIN Msg;
					strcpy(Msg.Name,"테스트");				
					CGPCharacterMapJoinRequest(&Msg, 0);
				}
				break;
			case VK_F9 :				
				#if( TESTSERVER == 1 )
				//{
					TestDSSend();
				/*PMSG_IDPASS pMsg;
				for( int n=0; n<100; n++)
				{
					CSPJoinIdPassRequestTEST(&pMsg, 0);					
				}
				}*/
				#endif
				break;
			}
			break;
		case WM_DESTROY:
			GameMainFree();
			GiocpDelete();
			PostQuitMessage(0);
			break;
		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
   }
   return 0;
}

// Mesage handler for about box.
LRESULT CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
		case WM_INITDIALOG:
				return TRUE;

		case WM_COMMAND:
			if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) 
			{
				EndDialog(hDlg, LOWORD(wParam));
				return TRUE;
			}
			break;
	}
    return FALSE;
}
