// OURS: partial private reconstruction of the client startup TU from the AVP2/Jupiter
// runtime/kernel/src/sys/win/client.cpp helper sequence. LT1 source path remains a hypothesis.
#include <stdio.h>
#include <stdlib.h>
#include "helpers.h"
extern char g_EmptyString[];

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

	return NULL;
}

char* cl_FindCommandLineArg(const char *pArgName)
{
	return cl_FindArg(pArgName, __argc, __argv);
}
