@echo off
rem Variant msvc5_link_nt5_1592: msvc5_sp3 tree with the link.exe 5.00.7168 + mspdb50 + cvtres from the Windows NT 5.0 beta
rem (build 1592) I386\MSTOOLS directory first on PATH. Linker-only tree in %B2_TOOLS%\msvc5_link_nt5_1592\bin.
if "%B2_TOOLS%"=="" set "B2_TOOLS=C:\tools"
set "B2_LINK_DIR=%B2_TOOLS%\msvc5_link_nt5_1592\bin"
call "%~dp0msvc5_sp3.cmd"
set "B2_VARIANT=msvc5_link_nt5_1592"
