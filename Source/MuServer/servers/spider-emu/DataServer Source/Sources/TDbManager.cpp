#include "GInclude.h"
#include "TDbManager.h"
//-------------------------------------------------------------------------------------------------------------------------------------------
// # Made by Leo123[BoR]
//-------------------------------------------------------------------------------------------------------------------------------------------

CDbManager	g_DbManager;
#if (ZONEEMU_UI == 1)
volatile LONG	g_ZoneDbQueries	= 0;	// #115: database queries and errors, for the ZoneEmu window (count only)
volatile LONG	g_ZoneDbErrors	= 0;
#endif
CDbManager	g_RSDbManager;
CDbManager	g_ESDbManager;
CDbManager	g_EXDbManager;
//-------------------------------------------------------------------------------------------------------------------------------------------

CDbManager::CDbManager(void)
{
	// ----
}
//-------------------------------------------------------------------------------------------------------------------------------------------

CDbManager::~CDbManager(void)
{
	// ----
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void CDbManager::OnError(const char * szMessage, ...)
{
#if (ZONEEMU_UI == 1)
	InterlockedIncrement(&g_ZoneDbErrors);	// #115
#endif
	g_Log.VLogAddFormat(g_Colors.Red(), szMessage);
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void CDbManager::OnMessage(const char * szMessage, ...)
{
	g_Log.VLogAddFormat(g_Colors.Green(), szMessage);
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void CDbManager::OnQuery(const char * szMessage, ...)
{
#if (ZONEEMU_UI == 1)
	InterlockedIncrement(&g_ZoneDbQueries);	// #115
#endif
	g_Log.VLogAddFormat(g_Colors.Firebrick(), szMessage);
}
//-------------------------------------------------------------------------------------------------------------------------------------------