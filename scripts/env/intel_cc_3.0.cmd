@echo off
rem Variant intel_cc_3.0: Intel C/C++ Compiler 3.0 build P98309 ("Intel C Compiler Version 3.0 98309", binaries 1998-11-10;
rem plug-in for VC5; icl.exe -> mcpcom.exe, xilink.exe -> Microsoft link.exe), statically extracted from the
rem "Intel C/C++ Compiler Plug-in P98309 Patch" P98309.EXE (12/18/98) on the Intel Technologies Developers Insight CD
rem (May 1999), support\perfor~1\c\ (docs/toolchain_acquisition_log.md). The patch ships bin + lib only (no include):
rem Intel headers (mmintrin.h) come from the 2.4 tree; headers/libs/link.exe/rc.exe from msvc5_sp3 (Intel ships none).
if "%B2_TOOLS%"=="" set "B2_TOOLS=C:\tools"
call "%~dp0msvc5_sp3.cmd"
set "B2_VARIANT=intel_cc_3.0"
set "PATH=%B2_TOOLS%\intel_cc_3.0_p98309\bin;%PATH%"
set "INCLUDE=%B2_TOOLS%\intel_cc_2.4_icc98012\include;%INCLUDE%"
set "LIB=%B2_TOOLS%\intel_cc_3.0_p98309\lib;%LIB%"
