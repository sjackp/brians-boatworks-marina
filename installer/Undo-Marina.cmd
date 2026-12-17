@echo off
title Undo Brian's Boatworks and Marina
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install-Marina.ps1" -Undo %*
set result=%errorlevel%
echo.
pause
exit /b %result%
