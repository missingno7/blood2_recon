@echo off
rem Variant msvc5_link_psdk1197: msvc5_sp3 tree with the Nov-1997 Platform SDK linker (link.exe 5.10.7168 "(NT)",
rem mspdb50.dll, msdis100.dll) first on PATH.  Linker-only tree in %B2_TOOLS%\msvc5_link_psdk1197\bin.
rem NOTE: this linker emits NO Rich header.  Use with  build.py --link-tc msvc5_link_psdk1197.
if "%B2_TOOLS%"=="" set "B2_TOOLS=C:\tools"
set "B2_LINK_DIR=%B2_TOOLS%\msvc5_link_psdk1197\bin"
call "%~dp0msvc5_sp3.cmd"
set "B2_VARIANT=msvc5_link_psdk1197"
