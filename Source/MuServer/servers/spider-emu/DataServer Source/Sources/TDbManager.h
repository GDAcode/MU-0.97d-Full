//-------------------------------------------------------------------------------------------------------------------------------------------
#ifndef CDBMANAGER_H
#define CDBMANAGER_H
//-------------------------------------------------------------------------------------------------------------------------------------------

class CDbManager : public CDataBase
{
public:
	CDbManager(void);
	~CDbManager(void);
	// ----
	void OnMessage(const char * szMessage, ...);
	void OnError(const char * szMessage, ...);
	void OnQuery(const char * szMessage, ...);
};
//-------------------------------------------------------------------------------------------------------------------------------------------

extern CDbManager	g_DbManager;
extern CDbManager	g_ESDbManager;	// #138: event module connection
extern CDbManager	g_EXDbManager;	// #138: connection of the guild module (ExDB)
extern CDbManager	g_RSDbManager;	// #138: ranking module connection
//-------------------------------------------------------------------------------------------------------------------------------------------
#endif /* CDBMANAGER_H */
//-------------------------------------------------------------------------------------------------------------------------------------------
