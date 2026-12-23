@echo off
setlocal
cd /d "%~dp0..\.."
set "CXX=%CD%\.windows-tools\llvm-mingw-20261215-ucrt-x86_64\bin\clang++.exe"
if defined GRIDLOCK_CXX set "CXX=%GRIDLOCK_CXX%"
if not exist "%CXX%" (echo Missing compiler. See WINDOWS.md. & exit /b 2)
set "OUT=%CD%\build-windows\gameplay-tests"
if not exist "%OUT%" mkdir "%OUT%"
if not exist "%OUT%\profile" mkdir "%OUT%\profile"
set "LOCALAPPDATA=%OUT%\profile"
if not exist "%OUT%\profile\hit-marks" mkdir "%OUT%\profile\hit-marks"
set "GRIDLOCK_INK_TEST_PROFILE=%OUT%\profile\hit-marks"
if not exist "%OUT%\temp" mkdir "%OUT%\temp"
set "TEMP=%OUT%\temp"
set "TMP=%TEMP%"
set "TMPDIR=%TEMP%"
for %%G in (west_flight npc_reactions taxi occupant_fit street_compat door_transitions cast_reactions street_sound cast_sound hit_marks officer_falls civilian_falls traffic_roles traffic_budgets yellow_shift cab_cinema windows-frame-clock-test) do (
  "%CXX%" -std=c++17 -O1 -Wno-narrowing -mconsole -Wl,--stack,16777216 -static "tests\gameplay\%%G.cpp" -o "%OUT%\%%G.exe" -lopengl32 -lgdiplus -lwinmm -lgdi32 -luser32
  if errorlevel 1 exit /b 1
  "%OUT%\%%G.exe"
  if errorlevel 1 exit /b 1
)
for %%M in (refill transfer) do (
  "%OUT%\traffic_budgets.exe" %%M
  if errorlevel 1 exit /b 1
)
echo All gameplay checks passed.
