@echo off
rem (2026-12-02) The EMU exes are named Mu*.exe: Norton 360 blocked the original names in this folder.
rem Starts the EMU (DataServer, JoinServer, ConnectServer) and then the GameServer.
rem The GameServer reads its data from M:\, so the Data folder is mapped to M: first.
cd /d "%~dp0"

rem (2026-12-02) Refuse to start a second copy: it cannot open the ports and the first one keeps running.
for %%P in (GameServer.exe ConnectServer.exe JoinServer.exe DataServer.exe) do (
  tasklist /fi "imagename eq %%P" 2>nul | "%SystemRoot%\System32\find.exe" /i "%%P" >nul && (
    echo %%P is already running. Run Stop.bat first.
    pause
    exit /b 1
  )
)

if exist M:\ (
  echo Drive M: already exists. Run Stop.bat first, or remove it with: subst M: /d
  pause
  exit /b 1
)
subst M: "%~dp0Data"
if errorlevel 1 (
  echo Could not map "%~dp0Data" to M:.
  pause
  exit /b 1
)
rem (2026-12-03, N36) Marker: Stop.bat removes M: only when Start.bat made it (and it points to Data).
> "%~dp0.subst_M" echo %~dp0Data

start "" /d "%~dp0EMU" "%~dp0EMU\DataServer.exe"
"%SystemRoot%\System32\ping.exe" -n 3 127.0.0.1 >nul
start "" /d "%~dp0EMU" "%~dp0EMU\JoinServer.exe"
"%SystemRoot%\System32\ping.exe" -n 3 127.0.0.1 >nul
start "" /d "%~dp0EMU" "%~dp0EMU\ConnectServer.exe"
"%SystemRoot%\System32\ping.exe" -n 4 127.0.0.1 >nul

rem Arguments: JoinServer IP and port, DataServer IP and port, GameServer port.
if not exist "%~dp0GameServer\log" mkdir "%~dp0GameServer\log"
start "" /d "%~dp0GameServer" "%~dp0GameServer\GameServer.exe" 127.0.0.1 44470 127.0.0.1 55960 55901
