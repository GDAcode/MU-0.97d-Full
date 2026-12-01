@echo off
rem Closes the GameServer and the EMU and removes the M: drive. Close the GameServer window first
rem (File > Exit) if you want its log written to GameServer\log.
taskkill /im GameServer.exe >nul 2>&1
taskkill /im ConnectServer.exe >nul 2>&1
taskkill /im JoinServer.exe >nul 2>&1
taskkill /im DataServer.exe >nul 2>&1
subst M: /d >nul 2>&1
echo Stopped.
