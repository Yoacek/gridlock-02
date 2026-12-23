@echo off
setlocal
cd /d "%~dp0..\.."
set "OUT=%CD%\build-windows\west-activity-qa"
if not exist "%OUT%\temp" mkdir "%OUT%\temp"
if not exist "%OUT%\profile" mkdir "%OUT%\profile"
set "TEMP=%OUT%\temp"
set "TMP=%TEMP%"
set "TMPDIR=%TEMP%"
set "HOME=%OUT%\profile"
set "LOCALAPPDATA=%OUT%\profile"
set "APPDATA=%OUT%\profile"
set "CXX=%CD%\.windows-tools\llvm-mingw-20261215-ucrt-x86_64\bin\clang++.exe"
if defined GRIDLOCK_CXX set "CXX=%GRIDLOCK_CXX%"
"%CXX%" -std=c++17 -O0 -ffunction-sections -fdata-sections -Wno-narrowing -Wl,--stack,16777216 -Wl,--gc-sections -static tests\gameplay\west_activities.cpp -o "%OUT%\checks.exe" -lopengl32 -lgdiplus -lwinmm -lgdi32 -luser32
if errorlevel 1 exit /b 1
"%OUT%\checks.exe" %*
exit /b %ERRORLEVEL%
