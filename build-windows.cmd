@echo off
setlocal
cd /d "%~dp0"
set "CXX=%~dp0.windows-tools\llvm-mingw-20261215-ucrt-x86_64\bin\clang++.exe"
if defined GRIDLOCK_CXX set "CXX=%GRIDLOCK_CXX%"
if not exist "%CXX%" (
  echo Compiler missing. See WINDOWS.md for the pinned portable LLVM-MinGW compiler.
  exit /b 1
)
if not exist build-windows mkdir build-windows
rem Keep this build's large compiler temporary files beside its output.
if not exist "build-windows\temp" mkdir "build-windows\temp"
set "TMP=%CD%\build-windows\temp"
set "TEMP=%TMP%"
set "TMPDIR=%TMP%"
"%CXX%" -std=c++17 -O1 -Wno-narrowing -mwindows -Wl,--stack,16777216 -static gridlock.cpp -o build-windows\Gridlock02.exe -lopengl32 -lgdiplus -lwinmm -lgdi32 -luser32
exit /b %ERRORLEVEL%
