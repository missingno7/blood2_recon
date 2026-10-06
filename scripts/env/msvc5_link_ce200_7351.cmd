@echo off
rem Variant msvc5_link_ce200_7351: msvc5_sp3 tree with the Windows CE Toolkit for VC++ 5.0 (v2.0, Dec 1997) linker
rem (link.exe 5.011.7351, WINDOWS_CE\VISUALC50\VCCE\VC\BIN) first on PATH. SP3 mspdb50/msdis100 used with it.
rem Linker-only tree in %B2_TOOLS%\msvc5_link_ce200_7351\bin.  Use with  build.py --link-tc msvc5_link_ce200_7351.
if "%B2_TOOLS%"=="" set "B2_TOOLS=C:\tools"
set "B2_LINK_DIR=%B2_TOOLS%\msvc5_link_ce200_7351\bin"
call "%~dp0msvc5_sp3.cmd"
set "B2_VARIANT=msvc5_link_ce200_7351"
