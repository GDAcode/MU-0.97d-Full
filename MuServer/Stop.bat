@echo off
rem Closes the GameServer and the EMU and removes the M: drive. Close the GameServer window first
rem (File > Exit) if you want its log written to GameServer\log.
rem (2026-12-02) Waits until every server has really exited (up to 15 s, then forces it), so Start.bat
rem never opens a second copy while the old one still holds the ports.
setlocal
set "LIST=GameServer.exe ConnectServer.exe JoinServer.exe DataServer.exe"
for %%P in (%LIST%) do taskkill /im %%P >nul 2>&1

set /a WAITED=0
:wait
set "RUNNING="
for %%P in (%LIST%) do tasklist /fi "imagename eq %%P" 2>nul | "%SystemRoot%\System32\find.exe" /i "%%P" >nul && set "RUNNING=1"
if not defined RUNNING goto done
if %WAITED% geq 15 goto force
"%SystemRoot%\System32\ping.exe" -n 2 127.0.0.1 >nul
set /a WAITED+=1
goto wait

:force
echo Some servers did not close in 15 s: forcing.
for %%P in (%LIST%) do taskkill /f /im %%P >nul 2>&1
"%SystemRoot%\System32\ping.exe" -n 3 127.0.0.1 >nul

:done
subst M: /d >nul 2>&1
echo Stopped.
