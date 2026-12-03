@echo off
rem Plays every lesson automatically and prints a pass/fail report.
rem Windows open on screen for a minute or two; the mouse and keyboard are not touched.
set MSYSTEM=UCRT64
set CHERE_INVOKING=1
cd /d "%~dp0"
C:\msys64\usr\bin\bash.exe -lc "bash tutorial/selftest.sh"
pause
