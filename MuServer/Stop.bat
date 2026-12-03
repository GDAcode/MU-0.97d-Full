@echo off
rem Closes the GameServer and the EMU and removes the M: drive.
rem (2026-12-03, N17) Closes in order so no character is lost:
rem   1. only the GameServer gets the close request (taskkill without /f). It disconnects and saves the
rem      online characters (up to ~33 s) and exits by itself; an older GameServer.exe asks "GameServer
rem      close?" instead: answer Sim/Yes in its window. The script waits up to 60 s; then it warns and
rem      asks (W = wait more, F = force; with no answer in 30 s it forces). Forcing does NOT save the
rem      online characters;
rem   2. waits 5 s so the DataServer finishes writing those saves;
rem   3. closes ConnectServer, JoinServer and DataServer (up to 15 s, then forces them).
rem (2026-12-03, N17) Only processes whose exe is inside this MuServer folder are closed (PowerShell
rem   checks the path; a process whose path cannot be read, e.g. started as administrator while this
rem   script is not, is still taken by its name). Without PowerShell it falls back to the image names.
rem (2026-12-03, N36) M: is removed only when it points to this folder's Data (the mapping Start.bat
rem   makes; Start.bat also writes the marker .subst_M). Another M: drive is left alone.
rem Sleeps use ping and find is called by full path: Git Bash's timeout/find break this script.
setlocal EnableDelayedExpansion
cd /d "%~dp0"
set "MUDIR=%~dp0"
set "PINGEXE=%SystemRoot%\System32\ping.exe"
set "FINDEXE=%SystemRoot%\System32\find.exe"
set "PSEXE=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"

rem ---- 1. GameServer -------------------------------------------------------------------------
set "PIDS="
call :getpids GameServer.exe
set "GSPIDS=!PIDS!"
if not defined GSPIDS (
  echo GameServer is not running.
  goto emu
)
for %%E in (!GSPIDS!) do for /f "tokens=1,2 delims=/" %%A in ("%%E") do taskkill /pid %%B >nul 2>&1
echo.
echo ==========================================================================
echo  Closing the GameServer: saving the online characters, please wait.
echo  (An older GameServer.exe asks "GameServer close?": answer Sim/Yes there.)
echo  Waiting up to 60 s...
echo ==========================================================================
set /a WAITED=0
:gswait
call :alive GSPIDS
if not defined ALIVE goto gsclosed
if !WAITED! geq 60 goto gsask
"%PINGEXE%" -n 2 127.0.0.1 >nul
set /a WAITED+=1
goto gswait

:gsask
echo.
echo WARNING: the GameServer is still open after 60 s.
echo   W = wait 60 s more
echo   F = force it closed now: the characters still online are NOT saved
echo   (no answer in 30 s = F)
"%SystemRoot%\System32\choice.exe" /c WF /n /t 30 /d F /m "Choose W or F: "
if errorlevel 2 goto gsforce
set /a WAITED=0
goto gswait

:gsforce
echo Forcing the GameServer closed.
for %%E in (!GSPIDS!) do for /f "tokens=1,2 delims=/" %%A in ("%%E") do taskkill /f /pid %%B >nul 2>&1
"%PINGEXE%" -n 3 127.0.0.1 >nul

:gsclosed
echo GameServer closed. Waiting 5 s for the DataServer to finish saving...
"%PINGEXE%" -n 6 127.0.0.1 >nul

rem ---- 2. EMU --------------------------------------------------------------------------------
:emu
set "PIDS="
call :getpids ConnectServer.exe
call :getpids JoinServer.exe
call :getpids DataServer.exe
set "EMUPIDS=!PIDS!"
if not defined EMUPIDS goto done
for %%E in (!EMUPIDS!) do for /f "tokens=1,2 delims=/" %%A in ("%%E") do taskkill /pid %%B >nul 2>&1

set /a WAITED=0
:emuwait
call :alive EMUPIDS
if not defined ALIVE goto done
if !WAITED! geq 15 goto emuforce
"%PINGEXE%" -n 2 127.0.0.1 >nul
set /a WAITED+=1
goto emuwait

:emuforce
echo Some servers did not close in 15 s: forcing.
for %%E in (!EMUPIDS!) do for /f "tokens=1,2 delims=/" %%A in ("%%E") do taskkill /f /pid %%B >nul 2>&1
"%PINGEXE%" -n 3 127.0.0.1 >nul

:done
rem ---- 3. Drive M: ---------------------------------------------------------------------------
subst | "%FINDEXE%" /i "M:\: => %MUDIR%Data" >nul && (
  subst M: /d >nul 2>&1
  goto substdone
)
if exist "%MUDIR%.subst_M" echo Drive M: does not point to "%MUDIR%Data": left alone.
:substdone
if exist "%MUDIR%.subst_M" del "%MUDIR%.subst_M" >nul 2>&1
echo Stopped.
endlocal
exit /b 0

rem ---- helpers -------------------------------------------------------------------------------
rem :getpids image.exe -> appends "image.exe/pid" to PIDS for each copy running from this folder.
:getpids
if not exist "%PSEXE%" goto getpids_tl
for /f "usebackq delims=" %%I in (`%PSEXE% -NoProfile -NonInteractive -Command "$d=$env:MUDIR; Get-Process -Name '%~n1' -ErrorAction SilentlyContinue | Where-Object { -not $_.Path -or $_.Path.StartsWith($d, [StringComparison]::OrdinalIgnoreCase) } | ForEach-Object { $_.Id }" 2^>nul`) do set "PIDS=!PIDS! %~1/%%I"
exit /b 0
:getpids_tl
for /f "tokens=2 delims=," %%I in ('tasklist /fi "imagename eq %~1" /fo csv /nh 2^>nul ^| "%FINDEXE%" /i "%~1"') do set "PIDS=!PIDS! %~1/%%~I"
exit /b 0

rem :alive VARNAME -> ALIVE=1 if any "image.exe/pid" listed in VARNAME is still running.
:alive
set "ALIVE="
for %%E in (!%~1!) do for /f "tokens=1,2 delims=/" %%A in ("%%E") do (
  tasklist /fi "pid eq %%B" /nh 2>nul | "%FINDEXE%" /i "%%A" >nul && set "ALIVE=1"
)
exit /b 0
