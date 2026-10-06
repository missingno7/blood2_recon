@echo off
rem Blood II reconstruction: command-line environment for Visual C++ 6.0 RTM (differential reference only).
rem Optional: B2_TOOLS (default C:\tools), B2_DXSDK=dx6sdk|dx61sdk, B2_LINK_DIR, B2_CL_DIR (see msvc5_sp3.cmd)
if "%B2_TOOLS%"=="" set "B2_TOOLS=C:\tools"
set "B2_VARIANT=msvc6_rtm"
set "MSVC_ROOT=%B2_TOOLS%\msvc6_rtm"
set "PATH=%MSVC_ROOT%\VC98\BIN;%MSVC_ROOT%\COMMON\MSDEV98\BIN;%SystemRoot%\system32;%SystemRoot%"
if not "%B2_LINK_DIR%"=="" set "PATH=%B2_LINK_DIR%;%PATH%"
if not "%B2_CL_DIR%"=="" set "PATH=%B2_CL_DIR%;%PATH%"
set "INCLUDE=%MSVC_ROOT%\VC98\INCLUDE;%MSVC_ROOT%\VC98\MFC\INCLUDE;%MSVC_ROOT%\VC98\ATL\INCLUDE"
set "LIB=%MSVC_ROOT%\VC98\LIB;%MSVC_ROOT%\VC98\MFC\LIB"
if not "%B2_DXSDK%"=="" set "INCLUDE=%B2_TOOLS%\%B2_DXSDK%\INCLUDE;%INCLUDE%"
if not "%B2_DXSDK%"=="" set "LIB=%B2_TOOLS%\%B2_DXSDK%\LIB;%LIB%"
