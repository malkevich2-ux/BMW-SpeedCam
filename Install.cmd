@echo off
setlocal
cd /d "%~dp0"
chcp 65001 >nul
where python >nul 2>&1
if errorlevel 1 (
 echo Install Python 3.10+ with Tcl/Tk and add Python to PATH.
 pause
 exit /b 1
)
python -X utf8 installer.py %*
set rc=%errorlevel%
pause
exit /b %rc%
