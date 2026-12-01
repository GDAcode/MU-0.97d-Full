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

#ifdef _DEBUG
	#pragma comment(lib, "../EMU/Debug/App.lib")
	#pragma comment(lib, "../EMU/Debug/IOCP.lib")
	#pragma comment(lib, "../EMU/Debug/WzaTool.lib")
	#pragma comment(lib, "../EMU/Debug/Log.lib")
	#pragma comment(lib, "../EMU/Debug/MyTools.lib")
	#pragma comment(lib, "../EMU/Debug/DataBase.lib")
	#pragma comment(lib, "../EMU/Debug/libxml2.lib")
#else
	#pragma comment(lib, "../EMU/Release/App.lib")
	#pragma comment(lib, "../EMU/Release/IOCP.lib")
	#pragma comment(lib, "../EMU/Release/WzaTool.lib")
	#pragma comment(lib, "../EMU/Release/Log.lib")
	#pragma comment(lib, "../EMU/Release/MyTools.lib")
	#pragma comment(lib, "../EMU/Release/DataBase.lib")
	#pragma comment(lib, "../EMU/Debug/libxml2.lib")
#endif

//-----------------------------------------------------------------------------------------------------------
#ifndef DEBUG
#define DEBUG 0
#endif
