@echo off
rem Variant msvc5_cc_sp3_jpn: msvc5_sp3 tree, compiler passes (cl.exe, c1.dll, c1xx.dll, c2.exe) from the Japanese SP3 payload
rem (JPN\VC\BIN).  Compiler-only overlay in %B2_TOOLS%\msvc5_cc_sp3_jpn\bin.
if "%B2_TOOLS%"=="" set "B2_TOOLS=C:\tools"
set "B2_CL_DIR=%B2_TOOLS%\msvc5_cc_sp3_jpn\bin"
call "%~dp0msvc5_sp3.cmd"
set "B2_VARIANT=msvc5_cc_sp3_jpn"
