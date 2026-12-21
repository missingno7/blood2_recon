@echo off
rem Builds trace.ren, the self-test mock renderer and host, and the ABI layout check (all 32-bit x86).
rem Output: <repo>\build\renderer_trace\ . Requires Visual Studio 2022 (or newer) C++ x86 tools.
rem Usage: tools\renderer_trace\build.cmd [test]   ("test" also runs the self-test at levels 0..3)
setlocal
set ROOT=%~dp0..\..
set OUT=%ROOT%\build\renderer_trace
set "ABI_INCLUDE="
for /f "delims=" %%I in ('python -B "%ROOT%\scripts\suites.py" --renderer-abi-includes') do set "ABI_INCLUDE=%%I"
if not defined ABI_INCLUDE exit /b 1
set INC=/I"%ROOT%\%ABI_INCLUDE%"
if not defined VSCMD_VER (
  for %%V in ("%ProgramFiles%\Microsoft Visual Studio\2022\Community" "%ProgramFiles%\Microsoft Visual Studio\2022\Professional" "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise" "%ProgramFiles%\Microsoft Visual Studio\18\Community") do (
    if exist "%%~V\VC\Auxiliary\Build\vcvars32.bat" if not defined VSCMD_VER call "%%~V\VC\Auxiliary\Build\vcvars32.bat" >nul
  )
)
if not defined VSCMD_VER ( echo vcvars32.bat not found & exit /b 1 )
if not exist "%OUT%" mkdir "%OUT%"
set CF=/nologo /std:c++20 /O2 /MT /W3 /D_CRT_SECURE_NO_WARNINGS /Zc:__cplusplus %INC%
cl %CF% /LD "%~dp0trace_ren.cpp" /Fe"%OUT%\trace.ren" /Fo"%OUT%\\" /link /DEF:"%~dp0trace_ren.def" /INCREMENTAL:NO user32.lib || exit /b 1
cl %CF% /LD "%~dp0selftest\mock_ren.cpp" /Fe"%OUT%\mock.ren" /Fo"%OUT%\\" /link /INCREMENTAL:NO || exit /b 1
cl %CF% "%~dp0selftest\host_test.cpp" /Fe"%OUT%\host_test.exe" /Fo"%OUT%\\" /link /INCREMENTAL:NO || exit /b 1
cl %CF% /c "%~dp0abi_check.cpp" /Fo"%OUT%\abi_check.obj" || exit /b 1
echo built: %OUT%
if /i not "%1"=="test" exit /b 0
copy /y "%~dp0selftest\trace_ren.ini" "%OUT%\trace_ren.ini" >nul
set RC=0
for %%L in (0 1 2 3) do (
  del /q "%OUT%\trace_selftest.jsonl" 2>nul
  "%OUT%\host_test.exe" "%OUT%" %%L || set RC=1
  if %%L GEQ 1 python "%ROOT%\scripts\renderer_trace.py" check "%OUT%\trace_selftest.jsonl" --expect-selftest %%L || set RC=1
)
exit /b %RC%
