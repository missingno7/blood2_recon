@echo off
rem Blood II reconstruction: command-line environment for Visual C++ 5.0 (msvc5_sp3)
rem Self-contained: touches only this process's PATH/INCLUDE/LIB. No registry / IDE needed.
rem Optional knobs (set before calling):
rem   B2_TOOLS     override C:\tools
rem   B2_DXSDK     dx6sdk | dx61sdk  -> prepend that DirectX SDK INCLUDE/LIB
rem   B2_LINK_DIR  directory with an alternative link.exe (+mspdb50.dll etc.), put first on PATH,
rem                e.g. %B2_TOOLS%\msvc5_link_psdk1197\bin  (linker-only trees)
rem   B2_CL_DIR    directory with alternative cl.exe/c1.dll/c1xx.dll/c2.exe, put first on PATH (compiler-only overlay)
if "%B2_TOOLS%"=="" set "B2_TOOLS=C:\tools"
set "B2_VARIANT=msvc5_sp3"
set "MSVC_ROOT=%B2_TOOLS%\msvc5_sp3"
set "PATH=%MSVC_ROOT%\VC\BIN;%MSVC_ROOT%\SHAREDIDE\BIN;%SystemRoot%\system32;%SystemRoot%"
if not "%B2_LINK_DIR%"=="" set "PATH=%B2_LINK_DIR%;%PATH%"
if not "%B2_CL_DIR%"=="" set "PATH=%B2_CL_DIR%;%PATH%"
set "INCLUDE=%MSVC_ROOT%\VC\INCLUDE;%MSVC_ROOT%\VC\MFC\INCLUDE;%MSVC_ROOT%\VC\ATL\INCLUDE"
set "LIB=%MSVC_ROOT%\VC\LIB;%MSVC_ROOT%\VC\MFC\LIB"
if not "%B2_DXSDK%"=="" set "INCLUDE=%B2_TOOLS%\%B2_DXSDK%\INCLUDE;%INCLUDE%"
if not "%B2_DXSDK%"=="" set "LIB=%B2_TOOLS%\%B2_DXSDK%\LIB;%LIB%"
