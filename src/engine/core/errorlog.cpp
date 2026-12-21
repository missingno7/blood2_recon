// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/client/errorlog.cpp). See docs/licensing.md.
// RECONSTRUCTED ordinary source, not original Monolith source.
// Native Client error-log island; AVP2 src/client/errorlog.cpp is the structural seed.
#include "bdefs.h"
#include "concommand.h"
#include "consolecommands.h"
void con_SetErrorLog(void (*)(char *));
// OURS: exploratory ordinary-C++ hypothesis for Client.exe error-log bodies
// at 0x23200 and 0x23240. AVP2 src/client/errorlog.cpp is a seed, not proof.
// Assumes parent TU supplies stdio, LTCommandVar/ConsoleState, cc_FindConsoleVar,
// con_SetErrorLog, and the global declarations noted in the audit.

extern int g_bErrorLog;         // Native data 0x4902dc; source-derived name.
extern int g_bAlwaysFlushLog;   // Native data 0x4902e0; source-derived name.
static FILE *g_ErrorLogFP;      // OURS name from AVP2 seed; native data 0x490304.

void PrintToErrorLog(char *pMsg)
{
	if (g_bErrorLog && g_ErrorLogFP)
	{
		fprintf(g_ErrorLogFP, "- %s\n", pMsg);
		if (g_bAlwaysFlushLog)
			fflush(g_ErrorLogFP);
	}
}

void InitErrorLog()
{
	char *pFilename = "error.log";
	DECommandVar *pVar = cc_FindConsoleVar(&g_ClientConsoleState, "errorlogfile");
	if (pVar)
		pFilename = pVar->pStringVal;

	if (g_bErrorLog)
		g_ErrorLogFP = fopen(pFilename, "wtc");

	// Native always installs this callback, whether or not fopen was attempted.
	con_SetErrorLog(PrintToErrorLog);
}

// Native Client23290/43B closes the same file. Seed/ClientMgr named boundary agrees.
void TermErrorLog()
{
    if (g_ErrorLogFP)
    {
        fflush(g_ErrorLogFP);
        fclose(g_ErrorLogFP);
        g_ErrorLogFP = NULL;
    }
}
