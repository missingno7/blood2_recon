// RECONSTRUCTED PARTIAL TU CANDIDATE -- source-backed definitions from AVP2-Reconstructed LT2.2 Talon client.cpp.
// Native Blood II source/TU attribution is unresolved; only the helper function bodies are retained.
#include <stdio.h>
#include <stdlib.h>
// Declaration copied from AVP2-Reconstructed StdLith helpers.h; Blood II target bind is verified.
class CHelpers { public: static int UpperStrcmp(const char *, const char *); };
extern char g_EmptyString[]; // declaration in Blood II engine_jupiter/bdefs.h
#define LTNULL 0

char* cl_FindArg(const char *pArgName, int argc, char **argv)
{
	char dashArg[256];
	int i;

	sprintf(dashArg, "%s%s", "-", pArgName);

	for(i=0; i < argc; i++)
	{
		if(CHelpers::UpperStrcmp(argv[i], pArgName) || CHelpers::UpperStrcmp(argv[i], dashArg))
		{
			if(i < argc-1)
				return argv[i+1];
			else
				return g_EmptyString;
		}
	}

	return LTNULL;
}


// Searches the real command line.
// FUNCTION: LITHTECH 0x00402f90
char* cl_FindCommandLineArg(const char *pArgName)
{
	return cl_FindArg(pArgName, __argc, __argv);
}
