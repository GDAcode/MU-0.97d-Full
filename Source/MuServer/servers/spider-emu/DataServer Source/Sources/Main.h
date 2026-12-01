//-------------------------------------------------------------------------------------------------------------------------------------------
#ifndef MAIN_H
#define MAIN_H
//-------------------------------------------------------------------------------------------------------------------------------------------

#include "GInclude.h"
//-------------------------------------------------------------------------------------------------------------------------------------------

#define MAIN_WORKER_THREAD			void Task(void *dummy){g_Main.Worker();}
#define MAIN_SETUP_WORKER			_beginthread(Task, 0 , 0)
#define MAIN_PROJECT_NAME			"EMU DS"
#define MAIN_PROJECT_WINDOW_WIDTH	700
#define MAIN_PROJECT_WINDOW_HEIGHT	500
//-------------------------------------------------------------------------------------------------------------------------------------------

#if (ZONEEMU_UI == 1)
// #115: the DataServer had no menu; with the ZoneEmu window it gains Help > About, like the CS and the JS
enum CMD_MENU_COMMANDS
{
	CMD_ABOUT,
};
#endif
//-------------------------------------------------------------------------------------------------------------------------------------------

class Main : cApp
{
private:
	friend APP_LPRESULTCB	sWndProc(WNDPROC_ARGS);
	// ----
	CMiniDumper*			m_Dumper;
	// ----
	int						m_iWorkerDelay;
	char					szTemp[1024];
public:
	Main(void);
	~Main(void);
	// ----
	bool	m_bWindowStop;
	bool	m_bWorkStop;
	// ----
	void	Initialize(APP_ARGS);
	void	MsgBox(char * szFormat , ... );
	void	Worker();
	void	MsgWorker();
	void	Exit();
	// ----
	void	OnCreate();
	void	OnPaint();
	void	OnClose();
	void	OnSize();
#if (ZONEEMU_UI == 1)
	void	SetupMenu();
	void	OnCmd(WPARAM Param);
#endif

	// ----
	void inline SetIcon(int icon){m_Icon = icon;};
};
//-------------------------------------------------------------------------------------------------------------------------------------------

extern Main g_Main;
//-------------------------------------------------------------------------------------------------------------------------------------------
#endif /* MAIN_H */
//-------------------------------------------------------------------------------------------------------------------------------------------


