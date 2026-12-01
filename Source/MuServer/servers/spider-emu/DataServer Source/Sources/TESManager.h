//-------------------------------------------------------------------------------------------------------------------------------------------
// EventServer inside the DataServer (#138): the events port (44456), in the same process.
#ifndef TESMANAGER_H
#define TESMANAGER_H
//-------------------------------------------------------------------------------------------------------------------------------------------

class CESManager : public IOCP
{
public:
	CESManager(void);
	~CESManager(void);
	// ----
	void OnError(const char * szMessage, ...);
	void OnMessage(const char * szMessage, ...);
	void OnRecv(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);
	void OnSearch(int aIndex);
	void OnConnect(int aIndex);
	void OnDisconnect(int aIndex);
};
//-------------------------------------------------------------------------------------------------------------------------------------------

extern CESManager		g_ESManager;
//-------------------------------------------------------------------------------------------------------------------------------------------
#endif /* TESMANAGER_H */
//-------------------------------------------------------------------------------------------------------------------------------------------
