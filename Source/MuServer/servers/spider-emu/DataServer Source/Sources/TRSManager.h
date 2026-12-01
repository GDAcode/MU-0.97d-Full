//-------------------------------------------------------------------------------------------------------------------------------------------
// RankingServer inside the DataServer (#138): the ranking port (44455), in the same process.
#ifndef TRSMANAGER_H
#define TRSMANAGER_H
//-------------------------------------------------------------------------------------------------------------------------------------------

class CRSManager : public IOCP
{
public:
	CRSManager(void);
	~CRSManager(void);
	// ----
	void OnError(const char * szMessage, ...);
	void OnMessage(const char * szMessage, ...);
	void OnRecv(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);
	void OnSearch(int aIndex);
	void OnConnect(int aIndex);
	void OnDisconnect(int aIndex);
};
//-------------------------------------------------------------------------------------------------------------------------------------------

extern CRSManager		g_RSManager;
//-------------------------------------------------------------------------------------------------------------------------------------------
#endif /* TRSMANAGER_H */
//-------------------------------------------------------------------------------------------------------------------------------------------
