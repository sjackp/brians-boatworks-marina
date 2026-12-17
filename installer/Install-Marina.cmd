@echo off
title Install Brian's Boatworks and Marina
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install-Marina.ps1" %*
set result=%errorlevel%
echo.
pause
exit /b %result%
