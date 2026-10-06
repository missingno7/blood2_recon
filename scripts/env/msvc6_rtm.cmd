@echo off
rem Blood II reconstruction: command-line environment for Visual C++ 6.0 RTM (differential reference only).
rem Self-contained: touches only this process's PATH/INCLUDE/LIB. No registry / IDE needed.
rem Optional: B2_DXSDK=dx6sdk|dx61sdk prepends that DirectX SDK; B2_TOOLS overrides C:\tools.
if "%B2_TOOLS%"=="" set "B2_TOOLS=C:\tools"
set "B2_VARIANT=msvc6_rtm"
set "MSVC_ROOT=%B2_TOOLS%\msvc6_rtm"
set "PATH=%MSVC_ROOT%\VC98\BIN;%MSVC_ROOT%\COMMON\MSDEV98\BIN;%SystemRoot%\system32;%SystemRoot%"
set "INCLUDE=%MSVC_ROOT%\VC98\INCLUDE;%MSVC_ROOT%\VC98\MFC\INCLUDE;%MSVC_ROOT%\VC98\ATL\INCLUDE"
set "LIB=%MSVC_ROOT%\VC98\LIB;%MSVC_ROOT%\VC98\MFC\LIB"
if not "%B2_DXSDK%"=="" set "INCLUDE=%B2_TOOLS%\%B2_DXSDK%\INCLUDE;%INCLUDE%"
if not "%B2_DXSDK%"=="" set "LIB=%B2_TOOLS%\%B2_DXSDK%\LIB;%LIB%"
