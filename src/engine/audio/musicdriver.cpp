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
// What music_InitDriver returns (Jupiter musicdriver_status).
#define MUSICDRIVER_OK					0
#define MUSICDRIVER_CANTLOADLIBRARY		1
#define MUSICDRIVER_INVALIDDLL			2
#define MUSICDRIVER_INVALIDOPTIONS		3

#define CONRGB(r, g, b)		(((r)<<16) | ((g)<<8) | (b))

static HINSTANCE g_hMusicDLL = NULL;  	// Client.exe data 0x490f58
static SMusicMgr *g_pMusicMgr = NULL;    	// Client.exe data 0x490f5c

void music_TermDriver();	// Client.exe 0x3e8a0

void music_ConsolePrint(char *pMsg, ...)
{
	char text[500];
	va_list marker;
	va_start(marker, pMsg);
	vsprintf(text, pMsg, marker);
	va_end(marker);
	con_PrintString(CONRGB(100,255,100), 0, text);
}

int music_InitDriver(char *pDLLName, SMusicMgr *pMusicMgr)
{
	MusicDLLSetupFn pSetupFn;

	if (!pMusicMgr || !pDLLName)
		return MUSICDRIVER_INVALIDOPTIONS;

	music_TermDriver();
	pMusicMgr->m_bValid = 0;
	g_hMusicDLL = LoadLibrary(pDLLName);
	if (!g_hMusicDLL)
	{
		GetLastError();	// the value is not used
		return MUSICDRIVER_CANTLOADLIBRARY;
	}

	pSetupFn = (MusicDLLSetupFn)GetProcAddress(g_hMusicDLL, "MusicDLLSetup");
	if (!pSetupFn)
	{
		FreeLibrary(g_hMusicDLL);
		g_hMusicDLL = NULL;
		return MUSICDRIVER_INVALIDDLL;
	}

	pSetupFn(pMusicMgr);
	pMusicMgr->ConsolePrint = music_ConsolePrint;
	if (!pMusicMgr->Init(pMusicMgr))
	{
		FreeLibrary(g_hMusicDLL);
		g_hMusicDLL = NULL;
		return MUSICDRIVER_INVALIDOPTIONS;
	}

	g_pMusicMgr = pMusicMgr;
	return MUSICDRIVER_OK;
}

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
