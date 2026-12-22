// ---------------------------------------------------------------------------------------------
// DSndMgr\dsnderr.cpp -- DirectSound error report (debug output / message box / beep / break).
//
// PROVENANCE
//   original path : D:\proj\DSndMgr\dsnderr.cpp (debug SoftSnd.dll __FILE__)
//   recovered     : both functions, the error table (case order = the debug build's case bodies),
//                   all strings, buffer sizes, the assert at line 225 (debug build); proven by the
//                   release softsnd.dll (scripts/build_drivers.py).
//   ours          : names and comments. The empty prefix at 0x1974c (debug 0x41dac) is never
//                   written. At most four bytes precede the following CRT storage.
//   class         : DEBUG_BUILD_GUIDED
//   semantics     : all four switches are off by default and DSoundMgrSetErrorOutput is not linked
//                   into softsnd.dll, so in the shipping driver every DirectSound error is silent.
// ---------------------------------------------------------------------------------------------
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "dsndmgr.h"


static BOOL	g_bErrDebugOutput = FALSE;
static BOOL	g_bErrMessageBox = FALSE;
static BOOL	g_bErrBeep = FALSE;
static BOOL	g_bErrBreak = FALSE;
static char	g_szErrTitle[] = "";


// NOT LINKED in softsnd.dll.
void DSoundMgrSetErrorOutput(BOOL bDebugOutput, BOOL bMessageBox, BOOL bBeep, BOOL bBreak)
{
	g_bErrDebugOutput = bDebugOutput;
	g_bErrMessageBox = bMessageBox;
	g_bErrBeep = bBeep;
	g_bErrBreak = bBreak;
}


void DSoundMgrError(char *pFile, int nLine, HRESULT hr)
{
	char	szMsg[256];
	char	szOut[512];
	int		nCode;
	char	szCode[64];

	if(g_bErrBeep)
		MessageBeep(MB_ICONEXCLAMATION);

	if(!g_bErrDebugOutput && !g_bErrMessageBox && !g_bErrBreak)
		return;

	nCode = HRESULT_CODE(hr);
	strcpy(szMsg, "Unknown Error Message");
	sprintf(szCode, "Unknown Error Code");
	strcpy(szOut, g_szErrTitle);

	switch(hr)
	{
		case DS_OK:
			strcpy(szCode, "DS_OK");
			strcpy(szMsg, "No error");
			break;

		case DSERR_ALLOCATED:
			strcpy(szCode, "DSERR_ALLOCATED");
			strcpy(szMsg, "No message");
			break;

		case DSERR_CONTROLUNAVAIL:
			strcpy(szCode, "DSERR_CONTROLUNAVAIL");
			strcpy(szMsg, "No message");
			break;

		case DSERR_INVALIDPARAM:
			strcpy(szCode, "DSERR_INVALIDPARAM");
			strcpy(szMsg, "No message");
			break;

		case DSERR_INVALIDCALL:
			strcpy(szCode, "DSERR_INVALIDCALL");
			strcpy(szMsg, "No message");
			break;

		case DSERR_GENERIC:
			strcpy(szCode, "DSERR_GENERIC");
			strcpy(szMsg, "No message");
			break;

		case DSERR_PRIOLEVELNEEDED:
			strcpy(szCode, "DSERR_PRIOLEVELNEEDED");
			strcpy(szMsg, "No message");
			break;

		case DSERR_OUTOFMEMORY:
			strcpy(szCode, "DSERR_OUTOFMEMORY");
			strcpy(szMsg, "No message");
			break;

		case DSERR_BADFORMAT:
			strcpy(szCode, "DSERR_BADFORMAT");
			strcpy(szMsg, "No message");
			break;

		case DSERR_UNSUPPORTED:
			strcpy(szCode, "DSERR_UNSUPPORTED");
			strcpy(szMsg, "No message");
			break;

		case DSERR_NODRIVER:
			strcpy(szCode, "DSERR_NODRIVER");
			strcpy(szMsg, "No message");
			break;

		case DSERR_NOAGGREGATION:
			strcpy(szCode, "DSERR_NOAGGREGATION");
			strcpy(szMsg, "No message");
			break;

		case DSERR_BUFFERLOST:
			strcpy(szCode, "DSERR_BUFFERLOST");
			strcpy(szMsg, "No message");
			break;

		case DSERR_OTHERAPPHASPRIO:
			strcpy(szCode, "DSERR_OTHERAPPHASPRIO");
			strcpy(szMsg, "No message");
			break;
	}

	if(g_bErrDebugOutput)
	{
		if(pFile && nLine > 0)
			sprintf(szOut, "%s, line %i: %s (%i) - %s\n", pFile, nLine, szCode, nCode, szMsg);
		else
			sprintf(szOut, "%s (%i) - %s\n", szCode, nCode, szMsg);

		OutputDebugString(szOut);
	}

	if(g_bErrMessageBox)
	{
		if(pFile && nLine > 0)
			sprintf(szOut, "%s, line %i\n\n%s (%i)\n\n%s", pFile, nLine, szCode, nCode, szMsg);
		else
			sprintf(szOut, "%s (%i)\n\n%s", szCode, nCode, szMsg);

		MessageBox(NULL, szOut, "DirectSoundMgr", MB_ICONEXCLAMATION);
	}

	if(g_bErrBreak)
	{
#line 225
		assert(0);
	}
}
