@echo off
rem Variant msvc5_cc_nt5_1691: msvc5_sp3 tree, compiler passes (cl.exe, c1.dll, c1xx.dll, c2.exe 11.00.7156) from the
rem Windows NT 5.0 beta (build 1691) I386\MSTOOLS directory (archive.org item cairo5.00.1691.1). Compiler-only overlay.
if "%B2_TOOLS%"=="" set "B2_TOOLS=C:\tools"
set "B2_CL_DIR=%B2_TOOLS%\msvc5_cc_nt5_1691\bin"
call "%~dp0msvc5_sp3.cmd"
set "B2_VARIANT=msvc5_cc_nt5_1691"
