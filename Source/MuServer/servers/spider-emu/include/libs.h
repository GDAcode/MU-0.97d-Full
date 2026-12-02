//-----------------------------------------------------------------------------------------------------------

#include "version.h"
#include "sharednames.h"
#include "../../Libs/WzaTool/WzaTool.h"
#include "../../Libs/App/TApp.h"
#include "../../Libs/Log/TLog.h"
#include "../../Libs/MyTools/TColors.h"
#include "../../libs/MyTools/TTimer.h"
#include "../../libs/MyTools/TMiniDumper.h"
#include "../../Libs/MyTools/TXmlReader.h"
#include "../../Libs/DataBase/TDataBase.h"
#include "../../libs/IOCP/TIOCP.h"
#include "TSynchro.h"

//-----------------------------------------------------------------------------------------------------------

// FIX (2026-12-02): plain names; the folders (the output folder and lib/) come from Directory.Build.props.
#ifdef _DEBUG
	#pragma comment(lib, "App.lib")
	#pragma comment(lib, "IOCP.lib")
	#pragma comment(lib, "WzaTool.lib")
	#pragma comment(lib, "Log.lib")
	#pragma comment(lib, "MyTools.lib")
	#pragma comment(lib, "DataBase.lib")
	#pragma comment(lib, "libxml2.lib")	// FIX (2026-12-02): import library of libxml2.dll, in lib/ (same for Debug and Release)
#else
	#pragma comment(lib, "App.lib")
	#pragma comment(lib, "IOCP.lib")
	#pragma comment(lib, "WzaTool.lib")
	#pragma comment(lib, "Log.lib")
	#pragma comment(lib, "MyTools.lib")
	#pragma comment(lib, "DataBase.lib")
	#pragma comment(lib, "libxml2.lib")	// FIX (2026-12-02): import library of libxml2.dll, in lib/ (same for Debug and Release)
#endif

//-----------------------------------------------------------------------------------------------------------
#ifndef DEBUG
#define DEBUG 0
#endif
