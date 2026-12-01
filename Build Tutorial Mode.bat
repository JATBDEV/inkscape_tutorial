@echo off
rem Builds the TMR tutorial fork with MSYS2 (UCRT64). Needs C:\msys64.
set MSYSTEM=UCRT64
set CHERE_INVOKING=1
cd /d "%~dp0"
C:\msys64\usr\bin\bash.exe -lc "bash tutorial/build.sh"
pause
