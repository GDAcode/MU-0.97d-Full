#include "GInclude.h"
#include "TServersConfig.h"
#include "Main.h"

#include "UDPServerManager.h"

//-------------------------------------------------------------------------------------------------------------------------------------------
//# Made by Leo123[BoR]

//-------------------------------------------------------------------------------------------------------------------------------------------

CServersConfig g_ServersConfig;
_SERVERS m_Servers[MAX_GROUPS];

_MESSAGE m_Message[MAX_MESSAGE];
//-------------------------------------------------------------------------------------------------------------------------------------------

CServersConfig::CServersConfig(void)
{
	// ----
}
//-------------------------------------------------------------------------------------------------------------------------------------------

CServersConfig::~CServersConfig(void)
{
	// ----
}
//-------------------------------------------------------------------------------------------------------------------------------------------

void CServersConfig::SetDefault()
{
	for(int i = 0; i != MAX_GROUPS; i++)
	{
		m_Servers[i].Count = 0;
		m_Servers[i].Group = 0;
		// ----
		for(int n = 0; n != MAX_OBJECT_IN_GROUP; n++)
		{
			memset(m_Servers[i].Server[n].IP, 0, sizeof(m_Servers[i].Server[n].IP));
			// ----
			m_Servers[i].Server[n].Port			= 0;
			m_Servers[i].Server[n].ServerCode	= 0;
			m_Servers[i].Server[n].Status		= false;
		}
	}

	for (int i = 0; i < MAX_MESSAGE; i++)
	{
		m_Message[i].Code[0] = '\0';
		m_Message[i].Text[0] = '\0';
		m_Message[i].Show = false;
	}

}
//-------------------------------------------------------------------------------------------------------------------------------------------

// The string xmlGetProp returns has only the size of the attribute text: copies at most that
// (the fixed-size memcpy read past the heap block and crashed the ConnectServer at startup),
// accepts a missing attribute and frees the copy libxml2 allocated.
static void CopyStrProp(char * lpDest, size_t DestSize, xmlNodePtr pNode, char * szName)
{
	memset(lpDest, 0, DestSize);
	// ----
	xmlChar * sValue = xmlGetProp(pNode, (xmlChar*)szName);
	// ----
	if(sValue != NULL)
	{
		strncpy(lpDest, (const char*)sValue, DestSize - 1);
		xmlFree(sValue);
	}
}
//-------------------------------------------------------------------------------------------------------------------------------------------

bool CServersConfig::Read()
{
	bool bReturn		= true;
	// ----
	SetDefault();
	// ----
	USHORT GroupCount	= 0;
	USHORT ServerCount	= 0;

	USHORT MessageCount = 0;
	// ----
	m_TotalServerCount	= 0;
	// ----
	g_Log.LogAdd(g_Colors.Black(), "[CServersConfig][Read] :: Trying to read config : %s", DATA_PATCH);
	// ----
	if(g_xmlConfig.Load() == true)
	{
		if(g_xmlConfig.EnterNode("ConnectServer"))
		{
			g_UDPServerManager.initialize();

			xmlNodePtr ServersNode = g_xmlConfig.m_thisNode->children;
			// ----
			while(ServersNode)
			{
				if(xmlStrEqual(ServersNode->name, (const xmlChar*)"ServersGroup"))
				{
					ServerCount = 0;
					// ----
					xmlNodePtr subChild = ServersNode->children;
					// ----
					while(subChild)
					{
						if(xmlStrEqual(subChild->name, (const xmlChar*)"Server"))
						{
							_SERVER * lpServer = & m_Servers[GroupCount].Server[ServerCount];
							// ----
							// lpServer->ServerCode = ServerCount + (GroupCount * 20);
							lpServer->ServerCode = g_xmlConfig.GetIntProp(subChild, "Code") + (GroupCount * 20);
							g_UDPServerManager.initIndexForServerCode(lpServer->ServerCode);
							// ----
							memset(lpServer->IP, 0 , sizeof(lpServer->IP));
							CopyStrProp(lpServer->IP, sizeof(lpServer->IP), subChild, "Ip");
							// ----
							lpServer->Port		= g_xmlConfig.GetIntProp(subChild, "Port");
							lpServer->Status	= g_xmlConfig.GetBoolProp(subChild, "Show");
							// ----
							ServerCount++;
							m_TotalServerCount++;
						}
						// ----
						subChild = subChild->next;
					}
					// ----
					m_Servers[GroupCount].Count = ServerCount;
					m_Servers[GroupCount].Group = GroupCount;
					// ----
					GroupCount++;
				}
				else if (xmlStrEqual(ServersNode->name, (const xmlChar*)"WelcomeMessage"))
				{
					MessageCount = 0;
					xmlNodePtr subChild = ServersNode->children;
					while (subChild)
					{
						if (xmlStrEqual(subChild->name, (const xmlChar*)"Message"))
						{
							_MESSAGE * lpMessage = &m_Message[MessageCount];
							memset(lpMessage->Code, 0, sizeof(lpMessage->Code));
							CopyStrProp(lpMessage->Code, sizeof(lpMessage->Code), subChild, "Code");
							memset(lpMessage->Text, 0, sizeof(lpMessage->Text));
							CopyStrProp(lpMessage->Text, sizeof(lpMessage->Text), subChild, "Text");
							lpMessage->Show = g_xmlConfig.GetBoolProp(subChild, "Show");
							MessageCount++;
						}
						subChild = subChild->next;
					}
				}
				// ----
				ServersNode = ServersNode->next;
			}
		}
	}
	else
	{
		bReturn = false;
		// ----
		g_Log.LogAdd(g_Colors.Red(), "[CServersConfig][Read] :: Failed to read config : %s", DATA_PATCH);
	}
	// ----
	if(bReturn) for(USHORT i = 0; i != GroupCount; i++)
	{
		_SERVERS * lpGroup = &m_Servers[i];
		// ----
		for(USHORT n = 0; n != lpGroup->Count; n++)
		{
			_SERVER * lpServer = &lpGroup->Server[n];
			// ----
			g_Log.LogAdd(g_Colors.Green(), "[CServersConfig][Read] :: Server [%d/%d] [Code(%d),IP(%s),PORT(%d),Status(%d)]",
				lpGroup->Group, n , lpServer->ServerCode, lpServer->IP , lpServer->Port, lpServer->Status);
		}
	}
	g_Log.LogAdd(g_Colors.Purple(), "[CServersConfig][Read] :: Total server count GroupCount(%d)", GroupCount);
	// ----
	if (bReturn)
	{
		for (int i = 0; i < MessageCount; i++)
		{
			_MESSAGE * lpMessage = &m_Message[i];
			if (lpMessage->Code[0] == '\0')
			{
				break;
			}
			g_Log.LogAdd(g_Colors.Green(), "[CServersConfig][Read] :: Message(%d) [Code(%s),Text(%s),Show(%s)]",
				i, lpMessage->Code, lpMessage->Text, lpMessage->Show ? "true" : "false");
		}
	}
	g_Log.LogAdd(g_Colors.Purple(), "[CServersConfig][Read] :: Total message count MessageCount(%d)", MessageCount);
	// ----
	g_Log.LogAdd(g_Colors.Black(), "[CServersConfig][Read] :: Config has been readed: %s", DATA_PATCH);
	m_nTotalGroupsCount = GroupCount;
	// ----
	g_xmlConfig.UnLoad();
	// ----
	return bReturn;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
// UNFISNIHED !

_SERVER	* CServersConfig::GetServerByCode(int Code)
{
	_SERVER * lpReturn = {0};
	// ----
	for(USHORT i = 0 ; i != MAX_GROUPS ; i++)
	{
		for(USHORT n = 0 ; n != MAX_OBJECT_IN_GROUP ; n++)
		{
			if(m_Servers[i].Server[n].ServerCode == Code)
			{
				lpReturn = &m_Servers[i].Server[n];
				// ----
				return lpReturn;
			}
		}
	}
	// ----
	return NULL;
}
//-------------------------------------------------------------------------------------------------------------------------------------------

_SERVERS * CServersConfig::GetGroupByIndex(int Index)
{
	return & m_Servers[Index];
}
//-------------------------------------------------------------------------------------------------------------------------------------------

_MESSAGE * CServersConfig::getMessageByCode(char * code)
{
	for (int i = 0; i < MAX_MESSAGE; i++)
	{
		_MESSAGE * lpMessage = &m_Message[i];

		if (strcmp(lpMessage->Code, code) == 0)
		{
			return lpMessage;
		}

		if (lpMessage->Code[0] == '\0')
		{
			break;
		}
	}

	return NULL;
}
