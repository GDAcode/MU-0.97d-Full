@echo off
rem Starts the EMU (DataServer, JoinServer, ConnectServer) and then the GameServer.
rem The GameServer reads its data from M:\, so the Data folder is mapped to M: first.
cd /d "%~dp0"

if exist M:\ (
  echo Drive M: already exists. Run Stop.bat first, or remove it with: subst M: /d
  pause
  exit /b 1
)
subst M: "%~dp0Data"

start "" /d "%~dp0EMU" "%~dp0EMU\DataServer.exe"
timeout /t 2 /nobreak >nul
start "" /d "%~dp0EMU" "%~dp0EMU\JoinServer.exe"
timeout /t 2 /nobreak >nul
start "" /d "%~dp0EMU" "%~dp0EMU\ConnectServer.exe"
timeout /t 3 /nobreak >nul

rem Arguments: JoinServer IP and port, DataServer IP and port, GameServer port.
if not exist "%~dp0GameServer\log" mkdir "%~dp0GameServer\log"
start "" /d "%~dp0GameServer" "%~dp0GameServer\GameServer.exe" 127.0.0.1 44470 127.0.0.1 55960 55901
