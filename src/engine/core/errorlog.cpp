// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/client/errorlog.cpp). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// Client error log. Original file name unknown.
#include "bdefs.h"
#include "concommand.h"
#include "consolecommands.h"
#include "engine_vars.h"
void con_SetErrorLog(void (*)(char *));

static FILE *g_ErrorLogFP;      // OURS name based on AVP2. Client.exe VA 0x490304.

// Client.exe 0x23200.
void PrintToErrorLog(char *pMsg)
{
	if (g_bErrorLog && g_ErrorLogFP)
	{
		fprintf(g_ErrorLogFP, "- %s\n", pMsg);
		if (g_bAlwaysFlushLog)
			fflush(g_ErrorLogFP);
	}
}

// Client.exe 0x23240.
void InitErrorLog()
{
	char *pFilename = "error.log";
	DECommandVar *pVar = cc_FindConsoleVar(&g_ClientConsoleState, "errorlogfile");
	if (pVar)
		pFilename = pVar->pStringVal;

	if (g_bErrorLog)
		g_ErrorLogFP = fopen(pFilename, "wtc");

// Installs the callback even if the file was never opened.
	con_SetErrorLog(PrintToErrorLog);
}

// Client.exe 0x23290.
void TermErrorLog()
{
    if (g_ErrorLogFP)
    {
        fflush(g_ErrorLogFP);
        fclose(g_ErrorLogFP);
        g_ErrorLogFP = NULL;
    }
}
