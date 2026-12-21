// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/kernel/sys/win/musicdriver.cpp). See docs/licensing.md.
// RECONSTRUCTED ordinary source, not original Monolith source.
// MusicDriver.cpp family: Shogo attribution/native adjacency and AVP2 kernel/sys/win/musicdriver.cpp.
// Native layout reuses the recovered SMusicMgr interface shared with the ima oracle.
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include "musicmgr.h"
void con_PrintString(unsigned long, int, char *);
// OURS: exploratory ordinary-C++ hypothesis for the Client.exe musicdriver
// island at 0x3e7a0..0x3e8d9. AVP2 source is ancestry evidence; names/layout
// still need parent review and native verification. Assumes the parent TU
// supplies Windows, stdio/varargs, SMusicMgr/MusicDLLSetupFn, con_PrintString,
// and declarations.

static HINSTANCE g_hMusicDLL = NULL;       // OURS name from AVP2 seed; native data 0x490f58.
static SMusicMgr *g_pMusicMgr = NULL;      // OURS name from AVP2 seed; native data 0x490f5c.

void music_TermDriver(); // OURS hypothesis name; the native callee is at 0x3e8a0.

void music_ConsolePrint(char *pMsg, ...)
{
	char text[500];
	va_list marker;
	va_start(marker, pMsg);
	// Native call at 0x3e7b8 has three cdecl arguments (buffer, format, va_list).
	// This differs from AVP2's four-argument bounded _vsnprintf call.
	vsprintf(text, pMsg, marker);
	va_end(marker);
	con_PrintString(0x64ff64, 0, text);
}

int music_InitDriver(char *pDLLName, SMusicMgr *pMusicMgr)
{
	MusicDLLSetupFn pSetupFn;

	if (!pMusicMgr || !pDLLName)
		return 3; // Native return value: INVALIDOPTIONS.

	music_TermDriver();
	pMusicMgr->m_bValid = 0;
	g_hMusicDLL = LoadLibrary(pDLLName);
	if (!g_hMusicDLL)
	{
		GetLastError(); // Native call is present; its value is discarded.
		return 1; // Native return value: CANTLOADLIBRARY.
	}

	pSetupFn = (MusicDLLSetupFn)GetProcAddress(g_hMusicDLL, "MusicDLLSetup");
	if (!pSetupFn)
	{
		FreeLibrary(g_hMusicDLL);
		g_hMusicDLL = NULL;
		return 2; // Native return value: INVALIDDLL.
	}

	pSetupFn(pMusicMgr);
	pMusicMgr->ConsolePrint = music_ConsolePrint;
	if (!pMusicMgr->Init(pMusicMgr))
	{
		FreeLibrary(g_hMusicDLL);
		g_hMusicDLL = NULL;
		return 3; // Native return value: INVALIDOPTIONS.
	}

	g_pMusicMgr = pMusicMgr;
	return 0; // Native return value: OK.
}

// OURS reconstructed spelling, inferred from the paired AVP2 seed and native callers.
void music_TermDriver()
{
	if (g_pMusicMgr)
	{
		g_pMusicMgr->Term();
		g_pMusicMgr->m_bValid = 0;
		g_pMusicMgr = NULL;
	}

	if (g_hMusicDLL)
	{
		FreeLibrary(g_hMusicDLL);
		g_hMusicDLL = NULL;
	}
}
