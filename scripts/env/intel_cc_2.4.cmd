@echo off
rem Variant intel_cc_2.4: Intel C/C++ Compiler 2.4 P98012 (plug-in for VC5; icl.exe -> mcpcom.exe, xilink.exe -> Microsoft link.exe)
rem extracted from archive.org Intel Developers Insight CD (Aug 1998), DESIGN\PERFTOOL\ICL24\EXES\ICC98012.EXE.
rem Uses the msvc5_sp3 tree for headers/libs/link.exe/rc.exe (Intel ships none of these).
if "%B2_TOOLS%"=="" set "B2_TOOLS=C:\tools"
call "%~dp0msvc5_sp3.cmd"
set "B2_VARIANT=intel_cc_2.4"
set "PATH=%B2_TOOLS%\intel_cc_2.4_icc98012\bin;%PATH%"
set "INCLUDE=%B2_TOOLS%\intel_cc_2.4_icc98012\include;%INCLUDE%"
set "LIB=%B2_TOOLS%\intel_cc_2.4_icc98012\lib;%LIB%"
