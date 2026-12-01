# Microsoft Developer Studio Project File - Name="GameServer" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Application" 0x0101

CFG=GameServer - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "GameServer.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "GameServer.mak" CFG="GameServer - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "GameServer - Win32 Release" (based on "Win32 (x86) Application")
!MESSAGE "GameServer - Win32 Debug" (based on "Win32 (x86) Application")
!MESSAGE "GameServer - Win32 DebugRelease" (based on "Win32 (x86) Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/GameServer", BAAAAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "GameServer - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /Yu"stdafx.h" /FD /c
# ADD CPP /nologo /MT /W3 /GX /ZI /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /FR /Yu"stdafx.h" /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x412 /d "NDEBUG"
# ADD RSC /l 0x412 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:windows /machine:I386
# ADD LINK32 ws2_32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib mumsg.lib /nologo /subsystem:windows /incremental:yes /debug /machine:I386
# SUBTRACT LINK32 /profile

!ELSEIF  "$(CFG)" == "GameServer - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /Yu"stdafx.h" /FD /GZ /c
# ADD CPP /nologo /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /Yu"stdafx.h" /FD /GZ /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x412 /d "_DEBUG"
# ADD RSC /l 0x412 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:windows /debug /machine:I386 /pdbtype:sept
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib ws2_32.lib mumsg.lib /nologo /subsystem:windows /debug /machine:I386
# SUBTRACT LINK32 /profile /incremental:no

!ELSEIF  "$(CFG)" == "GameServer - Win32 DebugRelease"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "GameServer___Win32_DebugRelease"
# PROP BASE Intermediate_Dir "GameServer___Win32_DebugRelease"
# PROP BASE Ignore_Export_Lib 0
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "GameServer___Win32_DebugRelease"
# PROP Intermediate_Dir "GameServer___Win32_DebugRelease"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /Yu"stdafx.h" /FD /c
# ADD CPP /nologo /MT /W3 /GX /ZI /Od /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /FR /Yu"stdafx.h" /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x412 /d "NDEBUG"
# ADD RSC /l 0x412 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 ws2_32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:windows /machine:I386
# SUBTRACT BASE LINK32 /profile /incremental:yes /debug
# ADD LINK32 ws2_32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib mumsg.lib /nologo /subsystem:windows /incremental:yes /debug /machine:I386
# SUBTRACT LINK32 /profile

!ENDIF 

# Begin Target

# Name "GameServer - Win32 Release"
# Name "GameServer - Win32 Debug"
# Name "GameServer - Win32 DebugRelease"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=AcceptIp.cpp
# End Source File
# Begin Source File

SOURCE=AttackEvent.cpp
# End Source File
# Begin Source File

SOURCE=AttackEvent.h
# End Source File
# Begin Source File

SOURCE=BattleGround.cpp
# End Source File
# Begin Source File

SOURCE=BattleSoccer.cpp
# End Source File
# Begin Source File

SOURCE=ChaosBox.cpp
# End Source File
# Begin Source File

SOURCE=..\common\classdef.cpp
# End Source File
# Begin Source File

SOURCE=closeplayer.cpp
# End Source File
# Begin Source File

SOURCE=ConMember.cpp
# End Source File
# Begin Source File

SOURCE=DbSave.cpp
# End Source File
# Begin Source File

SOURCE=DBSockMng.cpp
# End Source File
# Begin Source File

SOURCE=DBSockMng.h
# End Source File
# Begin Source File

SOURCE=.\DirPath.cpp
# End Source File
# Begin Source File

SOURCE=DragonEvent.cpp
# End Source File
# Begin Source File

SOURCE=DSProtocol.cpp
# End Source File
# Begin Source File

SOURCE=Event.cpp
# End Source File
# Begin Source File

SOURCE=Gamemain.cpp
# End Source File
# Begin Source File

SOURCE=GameServer.cpp
# End Source File
# Begin Source File

SOURCE=.\GameServer.rc
# End Source File
# Begin Source File

SOURCE=Gate.cpp
# End Source File
# Begin Source File

SOURCE=giocp.cpp
# End Source File
# Begin Source File

SOURCE=GMMng.cpp
# End Source File
# Begin Source File

SOURCE=gObjMonster.cpp
# End Source File
# Begin Source File

SOURCE=GuildClass.cpp
# End Source File
# Begin Source File

SOURCE=IpCache.cpp
# End Source File
# Begin Source File

SOURCE=ItemBag.cpp
# End Source File
# Begin Source File

SOURCE=logproc.cpp
# End Source File
# Begin Source File

SOURCE=MagicDamage.cpp
# End Source File
# Begin Source File

SOURCE=MagicInf.cpp
# End Source File
# Begin Source File

SOURCE=MapClass.cpp
# End Source File
# Begin Source File

SOURCE=MapItem.cpp
# End Source File
# Begin Source File

SOURCE=MonsterAttr.cpp
# End Source File
# Begin Source File

SOURCE=MonsterSetBase.cpp
# End Source File
# Begin Source File

SOURCE=.\MoveCheck.cpp
# End Source File
# Begin Source File

SOURCE=..\common\MyWinsockBase.cpp
# End Source File
# Begin Source File

SOURCE=NpcTalk.cpp
# End Source File
# Begin Source File

SOURCE=.\NSerialCheck.cpp
# End Source File
# Begin Source File

SOURCE=PartyClass.cpp
# End Source File
# Begin Source File

SOURCE=protocol.cpp
# End Source File
# Begin Source File

SOURCE=Shop.cpp
# End Source File
# Begin Source File

SOURCE=Sprotocol.cpp
# End Source File
# Begin Source File

SOURCE=StdAfx.cpp
# ADD CPP /Yc"stdafx.h"
# End Source File
# Begin Source File

SOURCE=user.cpp
# End Source File
# Begin Source File

SOURCE=ViewportGuild.cpp
# End Source File
# Begin Source File

SOURCE=WhisperCash.cpp
# End Source File
# Begin Source File

SOURCE=..\common\winutil.cpp
# End Source File
# Begin Source File

SOURCE=wsGameServer.cpp
# End Source File
# Begin Source File

SOURCE=wsJoinServerCli.cpp
# End Source File
# Begin Source File

SOURCE=WzQueue.cpp
# End Source File
# Begin Source File

SOURCE=WzUdp.cpp
# End Source File
# Begin Source File

SOURCE=..\common\zzzitem.cpp
# End Source File
# Begin Source File

SOURCE=zzzmathlib.cpp
# End Source File
# Begin Source File

SOURCE=.\SimpleModulus.lib
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=AcceptIp.h
# End Source File
# Begin Source File

SOURCE=BattleGround.h
# End Source File
# Begin Source File

SOURCE=BattleSoccer.h
# End Source File
# Begin Source File

SOURCE=classdef.h
# End Source File
# Begin Source File

SOURCE=closeplayer.h
# End Source File
# Begin Source File

SOURCE=ConMember.h
# End Source File
# Begin Source File

SOURCE=DbSave.h
# End Source File
# Begin Source File

SOURCE=..\Include\define.h
# End Source File
# Begin Source File

SOURCE=.\DirPath.h
# End Source File
# Begin Source File

SOURCE=DragonEvent.h
# End Source File
# Begin Source File

SOURCE=DSProtocol.h
# End Source File
# Begin Source File

SOURCE=Event.h
# End Source File
# Begin Source File

SOURCE=Gamemain.h
# End Source File
# Begin Source File

SOURCE=GameServer.h
# End Source File
# Begin Source File

SOURCE=Gate.h
# End Source File
# Begin Source File

SOURCE=giocp.h
# End Source File
# Begin Source File

SOURCE=GMMng.h
# End Source File
# Begin Source File

SOURCE=..\Include\GMProtocol.h
# End Source File
# Begin Source File

SOURCE=gObjMonster.h
# End Source File
# Begin Source File

SOURCE=GuildClass.h
# End Source File
# Begin Source File

SOURCE=IpCache.h
# End Source File
# Begin Source File

SOURCE=ItemBag.h
# End Source File
# Begin Source File

SOURCE=..\Include\ItemDef.h
# End Source File
# Begin Source File

SOURCE=LogProc.h
# End Source File
# Begin Source File

SOURCE=MagicDamage.h
# End Source File
# Begin Source File

SOURCE=MagicInf.h
# End Source File
# Begin Source File

SOURCE=MapClass.h
# End Source File
# Begin Source File

SOURCE=MapItem.h
# End Source File
# Begin Source File

SOURCE=MonsterAttr.h
# End Source File
# Begin Source File

SOURCE=.\MoveCheck.h
# End Source File
# Begin Source File

SOURCE=MyWinsockBase.h
# End Source File
# Begin Source File

SOURCE=.\NSerialCheck.h
# End Source File
# Begin Source File

SOURCE=PartyClass.h
# End Source File
# Begin Source File

SOURCE=..\Include\ProDef.h
# End Source File
# Begin Source File

SOURCE=protocol.h
# End Source File
# Begin Source File

SOURCE=..\Include\public.h
# End Source File
# Begin Source File

SOURCE=resource.h
# End Source File
# Begin Source File

SOURCE=Shop.h
# End Source File
# Begin Source File

SOURCE=.\SimpleModulus.h
# End Source File
# Begin Source File

SOURCE=..\Include\Sprodef.h
# End Source File
# Begin Source File

SOURCE=StdAfx.h
# End Source File
# Begin Source File

SOURCE=user.h
# End Source File
# Begin Source File

SOURCE=ViewportGuild.h
# End Source File
# Begin Source File

SOURCE=WhisperCash.h
# End Source File
# Begin Source File

SOURCE=winutil.h
# End Source File
# Begin Source File

SOURCE=wsGameServer.h
# End Source File
# Begin Source File

SOURCE=wsJoinServerCli.h
# End Source File
# Begin Source File

SOURCE=WzIocp.h
# End Source File
# Begin Source File

SOURCE=WzQueue.h
# End Source File
# Begin Source File

SOURCE=zzzitem.h
# End Source File
# Begin Source File

SOURCE=ZzzPath.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# Begin Source File

SOURCE=commonserver.cfg
# End Source File
# Begin Source File

SOURCE=GameServer.ico
# End Source File
# Begin Source File

SOURCE=ServerInfo.dat
# End Source File
# End Group
# Begin Source File

SOURCE=patch.txt
# End Source File
# Begin Source File

SOURCE=ReadMe.txt
# End Source File
# End Target
# End Project
