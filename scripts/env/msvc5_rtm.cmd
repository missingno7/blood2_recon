@echo off
rem Blood II reconstruction: command-line environment for Visual C++ 5.0 (msvc5_rtm)
rem Self-contained: touches only this process's PATH/INCLUDE/LIB. No registry / IDE needed.
rem Optional: set B2_DXSDK=dx6sdk or dx61sdk before calling to prepend that DirectX SDK
rem (headers in C:\tools\<sdk>\INCLUDE, libs in C:\tools\<sdk>\LIB).  Optional: set B2_TOOLS to override C:\tools.
if "%B2_TOOLS%"=="" set "B2_TOOLS=C:\tools"
set "B2_VARIANT=msvc5_rtm"
set "MSVC_ROOT=%B2_TOOLS%\msvc5_rtm"
set "PATH=%MSVC_ROOT%\VC\BIN;%MSVC_ROOT%\SHAREDIDE\BIN;%SystemRoot%\system32;%SystemRoot%"
set "INCLUDE=%MSVC_ROOT%\VC\INCLUDE;%MSVC_ROOT%\VC\MFC\INCLUDE;%MSVC_ROOT%\VC\ATL\INCLUDE"
set "LIB=%MSVC_ROOT%\VC\LIB;%MSVC_ROOT%\VC\MFC\LIB"
if not "%B2_DXSDK%"=="" set "INCLUDE=%B2_TOOLS%\%B2_DXSDK%\INCLUDE;%INCLUDE%"
if not "%B2_DXSDK%"=="" set "LIB=%B2_TOOLS%\%B2_DXSDK%\LIB;%LIB%"
