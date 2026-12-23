@echo off
setlocal
cd /d "%~dp0"
if not exist "build-windows\Gridlock02.exe" (
  echo Run build-windows.cmd first.
  exit /b 1
)
rem Keep this branch's careers and display settings separate from the installed game.
set "LOCALAPPDATA=%CD%\build-windows\vale-player"
set "GRIDLOCK_SURVEY="
if not exist "%LOCALAPPDATA%" mkdir "%LOCALAPPDATA%"
if not exist "%LOCALAPPDATA%" exit /b 1
set "TEMP=%LOCALAPPDATA%"
set "TMP=%TEMP%"
set "TMPDIR=%TEMP%"
"build-windows\Gridlock02.exe"
exit /b %ERRORLEVEL%