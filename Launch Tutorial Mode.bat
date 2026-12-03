@echo off
rem Starts the TMR tutorial build. It keeps its own settings and progress in
rem %APPDATA%\TMR-Tutorial, so it never touches a normal Inkscape install.
set INKSCAPE_PROFILE_DIR=%APPDATA%\TMR-Tutorial
set EXE=%~dp0build\install\bin\inkscape.exe
if not exist "%EXE%" (
  echo Tutorial Mode is not built yet. Run "Build Tutorial Mode.bat" first.
  pause
  exit /b 1
)
start "" "%EXE%" %*
