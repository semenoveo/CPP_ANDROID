@echo off
setlocal
cd /d "%~dp0\.."
powershell -ExecutionPolicy Bypass -File "%~dp0install-debug.ps1"
exit /b %ERRORLEVEL%
