// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (tools/shared/engine/concommand.cpp). See docs/licensing.md.
// concommand.cpp -- console variables and commands.
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: name/location OURS (Jupiter: runtime/shared/src/concommand.cpp). In Blood II 2.1 the
//   code (0x3e13..0x4607) precedes conparse.cpp, consistent with alphabetical link order.
// Seed: AVP2-Reconstructed src/shared/concommand.cpp (Jupiter text) -- names, most statements.
// Back-evolved to 2.1 (binary-guided): cc_HandleCommand3 has the LT1 LASM console: a leading '#' forces
//   a console command, '$' toggles LASM mode, and in LASM mode the line goes to a LASM manager created
//   on demand (lasm code, Server.dll 0x12005); cc_SetConsoleVariable clears the LASM-mode flag and does
//   not mark a changed value as changed (only new variables reach the callbacks); cc_FindCommand is
//   not linked into Server.dll (it is in Client.exe).
// The client build (DE_CLIENT_COMPILE, macro name from the Jupiter seed) prints LASM debug output on
//   the console; verified against Client.exe (/O2), where cc_UpperStrcmp is inlined (it is an inline
//   function that /O1 declines to inline in Server.dll).
// Names: all function names, ConsoleState_t, DECommandVar_t, DEExtraCommandStruct_t, LAsmMgr_t,
//   lasm_Create and cc_PrintStringColor agree with the symbolised Shogo Linux server.dll (SIBLING_SYMBOL,
//   Shogo symbols).
// Ours: the LAsmMgr member names, comments.

#include "bdefs.h"
#include <stdarg.h>
#include <ctype.h>
#include "concommand.h"


// The LASM manager as far as this file uses it (member names OURS).
typedef void (*LAsmCommandFn)(LAsmMgr *pMgr, char *pCommand);
struct LAsmMgr_t
{
    LAsmCommandFn   m_HandleCommand;                    // +0x00
    DDWORD          m_Unknown4[2];
    void            (*m_PrintFn)(char *pMsg, ...);      // +0x0C
    void            (*m_DebugPrintFn)(DBYTE r, DBYTE g, DBYTE b, char *pMsg, ...);   // +0x10
    void            *m_pUser;                           // +0x14
};

unsigned long lasm_Create(LAsmMgr **ppMgr);    // name: SIBLING_SYMBOL; Server.dll 0x12005, nonzero = failure


// ------------------------------------------------------------------ //
// Helpers..
// ------------------------------------------------------------------ //

inline char cc_Toupper(char theChar)
{
	if(theChar >= 'a' && theChar <= 'z')
		return 'A' + (theChar - 'a');
	else
		return theChar;
}

inline int cc_UpperStrcmp(char *pStr1, char *pStr2)
{
	for(;;)
	{
		if(cc_Toupper(*pStr1) != cc_Toupper(*pStr2))
			return 0;

		if(*pStr1 == 0)
			return 1;

		++pStr1;
		++pStr2;
	}
}


#ifdef DE_CLIENT_COMPILE
    // The client's console (Client.exe 0x16bb0 is called with (CONRGB(r,g,b), 0, msg)).
    typedef DDWORD CONCOLOR;
    #define CONRGB(r,g,b) (((DDWORD)(b)<<16) | ((DDWORD)(g)<<8) | (DDWORD)(r))
    void con_PrintString(CONCOLOR theColor, int filterLevel, char *pMsg);
#endif

// The LASM manager's colored print callback. Only the client build prints (the server build formats
// the message and drops it: Server.dll 0x3e13).
void cc_PrintStringColor(DBYTE r, DBYTE g, DBYTE b, char *pMsg, ...)
{
    char msg[256];
	va_list marker;

	va_start(marker, pMsg);
	vsprintf(msg, pMsg, marker);
	va_end(marker);

	#ifdef DE_CLIENT_COMPILE
		con_PrintString(CONRGB(r,g,b), 0, msg);
	#endif
}


static char *cc_AddString(ConsoleState *pState, char *pName);
static DECommandVar* cc_AddConsoleVar(ConsoleState *pState, char *pName);
static void cc_SetEngineVar(ConsoleState *pState, DECommandVar *pVar);
static DEEngineVar* cc_FindEngineVar(ConsoleState *pState, char *pName);


// ------------------------------------------------------------------ //
// Main functions.
// ------------------------------------------------------------------ //

void cc_HandleCommand(ConsoleState *pState, char *pCommand)
{
	cc_HandleCommand2(pState, pCommand, 0);
}

void cc_HandleCommand2(ConsoleState *pState, char *pCommand, DDWORD flags)
{
	cc_HandleCommand3(pState, pCommand, flags, 0);
}

void cc_HandleCommand3(ConsoleState *pState, char *pCommand, DDWORD flags, DDWORD varFlags)
{
	int bNew, bChanged, bFound;
    DECommandVar *pVar;
    DLink *pCur;
    DEExtraCommandStruct *pExtraCommand;
	char tempNumString[50];
	int tempNum;
	char *pVarName, *pString;
    BOOL bForceNoSave;
    DDWORD newFlags;
	ConParse parse;


    if(pCommand[0] == '#')
    {
        // Forced console command (even in LASM mode).
        ++pCommand;
    }
    else if(pCommand[0] == '$')
    {
        pState->m_bLASMMode = !pState->m_bLASMMode;
        if(pState->m_bLASMMode)
            pState->ConsolePrint("---- Entering LASM mode ----");
        else
            pState->ConsolePrint("---- Exiting LASM mode ----");
        return;
    }
    else if(pState->m_bLASMMode)
    {
        if(!pState->m_pLAsmMgr)
        {
            if(lasm_Create(&pState->m_pLAsmMgr))
            {
                pState->ConsolePrint("Unable to create LASM manager");
                return;
            }

            pState->m_pLAsmMgr->m_PrintFn = pState->ConsolePrint;
            pState->m_pLAsmMgr->m_DebugPrintFn = cc_PrintStringColor;
            pState->m_pLAsmMgr->m_pUser = pState;
        }

        pState->m_pLAsmMgr->m_HandleCommand(pState->m_pLAsmMgr, pCommand);
        return;
    }

	parse.Init(pCommand);
	while(parse.Parse())
	{
		if(parse.m_nArgs > 0)
		{
			// Forward the command to command structs.
			bFound = 0;

			if(!(flags & CC_NOCOMMANDS))
			{
					pCur = pState->m_ExtraCommands.m_pNext;
					while(pCur != &pState->m_ExtraCommands)
					{
                    pExtraCommand = (DEExtraCommandStruct*)pCur->m_pData;

						if(cc_UpperStrcmp(pExtraCommand->pCmdName, parse.m_Args[0]))
						{
							pExtraCommand->fn(parse.m_nArgs-1, &parse.m_Args[1]);
							bFound = 1;
							break;
						}

						pCur = pCur->m_pNext;
					}
				}

			// Check if it was a command...
            if(bFound)
				continue;

			// Treat it like a variable.
			if(parse.m_nArgs == 2 && !(flags & CC_NOVARS))
			{
				bChanged = 0;
				bNew = 0;

				newFlags = varFlags;
				pVarName = parse.m_Args[0];
                bForceNoSave = FALSE;
				if(pVarName[0] == '+')
				{
					newFlags |= VARFLAG_SAVE;
					++pVarName;
				}
				else if(pVarName[0] == '-')
				{
                    bForceNoSave = TRUE;
					++pVarName;
				}


				// Add the variable if not already there.
				pVar = cc_FindConsoleVar(pState, pVarName);
				if(!pVar)
				{
					bNew = bChanged = 1;
					pVar = cc_AddConsoleVar(pState, pVarName);
				}

				pVar->m_VarFlags |= newFlags;
				if(bForceNoSave)
					pVar->m_VarFlags &= ~VARFLAG_SAVE;

				// Check the negation syntax.
				if(parse.m_Args[1][0] == '!' && parse.m_Args[1][1] == 0)
				{
					if(pVar->pStringVal)
					{
						if(isdigit(pVar->pStringVal[0]) || pVar->pStringVal[0] == '-')
						{
							tempNum = !((int)pVar->floatVal);
							sprintf(tempNumString, "%d", tempNum);
							parse.m_Args[1] = tempNumString;
						}
					}
					else
					{
						parse.m_Args[1] = "1";
					}
				}

				// Check if it changed..
				if(pVar->pStringVal && strcmp(pVar->pStringVal, parse.m_Args[1])==0)
				{
				}
				else
				{
					if(strlen(parse.m_Args[1]) < VARBUF_LEN)
					{
						// Put it in its own buffer so we don't have to allocate or search.
						strcpy(pVar->m_Buffer, parse.m_Args[1]);
						pString = pVar->m_Buffer;
					}
					else
					{
						pString = cc_AddString(pState, parse.m_Args[1]);
					}

					pVar->pStringVal = pString;
					pVar->floatVal = (float)atof(parse.m_Args[1]);
					bChanged = 1;
				}

				cc_SetEngineVar(pState, pVar);

				// Call the appropriate callback.
				if(bChanged)
				{
					if(bNew)
					{
						if(pState->NewVar)
							pState->NewVar(pState, pVar);
					}
					else
					{
						if(pState->VarChange)
							pState->VarChange(pState, pVar);
					}
				}
			}
			else if(parse.m_nArgs == 1)
			{
				pVar = cc_FindConsoleVar(pState, parse.m_Args[0]);
				if(pVar)
					cc_PrintVarDescription(pState, pVar);
			}
		}
	}
}


static char *cc_AddString(ConsoleState *pState, char *pName)
{
	HHASHELEMENT hElement;
	char *pString;
	int nStrLen;

    nStrLen = strlen(pName);

    // See if it's in the hash table.
    hElement = hs_FindElement(pState->m_StringHash, pName, nStrLen + 1);
    if(hElement)
    {
        pString = (char*)hs_GetElementKey(hElement, NULL);
        return pString;
    }

    // Make a new one...
    hElement = hs_AddElement(pState->m_StringHash, pName, nStrLen + 1);
    if(!hElement)
        return NULL;

    pString = (char*)hs_GetElementKey(hElement, NULL);

    return pString;
}


static DECommandVar* cc_AddConsoleVar(ConsoleState *pState, char *pName)
{
    DECommandVar *pVar;
    HHASHELEMENT hElement;
    int nStrLen;

    nStrLen = strlen(pName);

    // See if it's in the hash table.
    hElement = hs_FindElement(pState->m_VarHash, pName, nStrLen + 1);
    if(hElement)
    {
        return (DECommandVar*)hs_GetElementUserData(hElement);
    }

    // Make a new one...
    pVar = (DECommandVar*)pState->Alloc(sizeof(DECommandVar));
    if(!pVar)
        return NULL;
    memset(pVar, 0, sizeof(DECommandVar));

    // Add to the var hash table...
    hElement = hs_AddElement(pState->m_VarHash, pName, nStrLen + 1);
    if(!hElement)
    {
        pState->Free(pVar);
        return NULL;
    }

    // Setup member variables...
    pVar->pVarName = (char*)hs_GetElementKey(hElement, NULL);
	pVar->hElement = hElement;
    hs_SetElementUserData(hElement, pVar);

    return pVar;
}


static void cc_SetEngineVar(ConsoleState *pState, DECommandVar *pVar)
{
    DEEngineVar *pEngineVar = cc_FindEngineVar(pState, pVar->pVarName);

	if(pEngineVar)
	{
		if(pEngineVar->pCommandVarAddress)
			*pEngineVar->pCommandVarAddress = pVar;

		if(pEngineVar->pValueAddressFloat)
			*pEngineVar->pValueAddressFloat = pVar->floatVal;

		if(pEngineVar->pValueAddressLong)
            *pEngineVar->pValueAddressLong = (long)pVar->floatVal;

		if(pEngineVar->pValueAddressString)
			*pEngineVar->pValueAddressString = pVar->pStringVal;
	}
}


static DEEngineVar* cc_FindEngineVar(ConsoleState *pState, char *pName)
{
	int i;

	for(i=0; i < pState->m_nEngineVars; i++)
	{
		if(cc_UpperStrcmp(pState->m_pEngineVars[i].pVarName, pName))
			return &pState->m_pEngineVars[i];
	}

    return NULL;
}


// Sets a specific variable without having to parse it...
void cc_SetConsoleVariable(ConsoleState *pState, char *pName, char *pValue)
{
	int bNew, bChanged;
    DECommandVar *pVar;
	char *pString;

	bChanged = 0;
	bNew = 0;
    pState->m_bLASMMode = FALSE;

	// Add the variable if not already there.
	pVar = cc_FindConsoleVar(pState, pName);
	if(!pVar)
	{
		bNew = bChanged = 1;
		pVar = cc_AddConsoleVar(pState, pName);
	}

	// Try to add the string.  If it returns the same pointer var
	// already has, then the string didn't change.
	pString = cc_AddString(pState, pValue);
    if(pString != pVar->pStringVal)
	{
		pVar->pStringVal = pString;
		pVar->floatVal = (float)atof(pValue);
	}

	cc_SetEngineVar(pState, pVar);

	// Call the appropriate callback.
	if(bChanged)
	{
		if(bNew)
		{
			if(pState->NewVar)
				pState->NewVar(pState, pVar);
		}
		else
		{
			if(pState->VarChange)
				pState->VarChange(pState, pVar);
		}
	}
}


void cc_InitState(ConsoleState *pState)
{
	int i;

	pState->m_StringHash = hs_CreateHashTable(500, HASH_STRING_NOCASE);
	pState->m_VarHash = hs_CreateHashTable(500, HASH_STRING_NOCASE);
	dl_TieOff(&pState->m_ExtraCommands);

	// Register the commands.
	for(i=0; i < pState->m_nCommandStructs; i++)
	{
		cc_AddCommand(pState, pState->m_pCommandStructs[i].pCmdName, pState->m_pCommandStructs[i].fn,
			pState->m_pCommandStructs[i].flags);
	}
}


void cc_TermState(ConsoleState *pState)
{
    DECommandVar *pVar;
	char *pString;
	HHASHITERATOR hIterator;
	HHASHELEMENT hElement;
    DLink *pCur, *pNext;
	int i;


	// Clear the console variable strings.
	for(i=0; i < pState->m_nEngineVars; i++)
	{
		if(pState->m_pEngineVars[i].pValueAddressString)
            *pState->m_pEngineVars[i].pValueAddressString = NULL;
	}

	// Remove the extra commands.
	pCur = pState->m_ExtraCommands.m_pNext;
	while(pCur && pCur != &pState->m_ExtraCommands)
	{
		pNext = pCur->m_pNext;
        cc_RemoveCommand(pState, (DEExtraCommandStruct*)pCur->m_pData);
		pCur = pNext;
	}

	// Delete the strings...
	hIterator = hs_GetFirstElement(pState->m_StringHash);
	while(hIterator)
	{
		hElement = hs_GetNextElement(&hIterator);
        if(!hElement)
			continue;

        pString = (char*)hs_GetElementUserData(hElement);
        pState->Free(pString);
	}
	hs_DestroyHashTable(pState->m_StringHash);

	// Delete the vars...
	hIterator = hs_GetFirstElement(pState->m_VarHash);
	while(hIterator)
	{
		hElement = hs_GetNextElement(&hIterator);
        if(!hElement)
			continue;

        pVar = (DECommandVar*)hs_GetElementUserData(hElement);
        pState->Free(pVar);
	}
	hs_DestroyHashTable(pState->m_VarHash);

	memset(pState, 0, sizeof(ConsoleState));
}


DEExtraCommandStruct* cc_AddCommand(ConsoleState *pState, char *pCmdName, LTCommandFn fn, DDWORD flags)
{
    DEExtraCommandStruct *pCommand;

    pCommand = (DEExtraCommandStruct*)pState->Alloc(sizeof(DEExtraCommandStruct));
	if(!pCommand)
		return 0;

	pCommand->fn = fn;
	pCommand->pCmdName = pCmdName;
	pCommand->flags = flags;
	pCommand->link.m_pData = pCommand;
	dl_Insert(&pState->m_ExtraCommands, &pCommand->link);

	return pCommand;
}


void cc_RemoveCommand(ConsoleState *pState, DEExtraCommandStruct *pCommand)
{
	dl_Remove(&pCommand->link);
	pState->Free(pCommand);
}


DEExtraCommandStruct* cc_FindCommand(ConsoleState *pState, char *pName)
{
    DLink *pCur;
    DEExtraCommandStruct *pCommand;

	pCur = pState->m_ExtraCommands.m_pNext;
	while(pCur != &pState->m_ExtraCommands)
	{
        pCommand = (DEExtraCommandStruct*)pCur->m_pData;
		if(cc_UpperStrcmp(pCommand->pCmdName, pName))
			return pCommand;

		pCur = pCur->m_pNext;
	}

	return 0;
}


DECommandVar* cc_FindConsoleVar(ConsoleState *pState, char *pName)
{
	HHASHELEMENT hElement;

	// See if it's in the hash table.
    hElement = hs_FindElement(pState->m_VarHash, pName, strlen(pName) + 1);
    if(hElement)
	{
        return (DECommandVar*)hs_GetElementUserData(hElement);
	}

    return NULL;
}


BOOL cc_RunConfigFile(ConsoleState *pState, char *pFilename, DDWORD flags, DDWORD varFlags)
{
	FILE *fp;
	char line[500];
	
	fp = fopen(pFilename, "rt");
    if(fp)
    {
	while(fgets(line, 500, fp))
	{
		cc_HandleCommand3(pState, line, flags, varFlags);
	}

	fclose(fp);
        return TRUE;
    }

    return FALSE;
}


BOOL cc_SaveConfigFile(ConsoleState *pState, char *pFilename)
{
	FILE *fp;
	int i;
    DECommandVar *pVar;
	HHASHITERATOR hIterator;
	HHASHELEMENT hElement;

	fp = fopen(pFilename, "wt");
    if(fp)
    {
	// Save the vars.
	hIterator = hs_GetFirstElement(pState->m_VarHash);
	while(hIterator)
	{
		hElement = hs_GetNextElement(&hIterator);
            if(!hElement)
			continue;
		
            pVar = (DECommandVar*)hs_GetElementUserData(hElement);
		if(pVar->m_VarFlags & VARFLAG_SAVE)
		{
			fprintf(fp, "\"%s\" \"%s\"\n", pVar->pVarName, pVar->pStringVal);
		}
	}
	
	// Call the save functions.
	for(i=0; i < pState->m_nSaveFns; i++)
	{
		pState->m_SaveFns[i](fp);
	}
	
	fclose(fp);
        return TRUE;
}

    return FALSE;
}


void cc_PrintVarDescription(ConsoleState *pState, DECommandVar *pVar)
{
	if(pVar->pStringVal)
	{
		pState->ConsolePrint("%s = %s", pVar->pVarName, pVar->pStringVal);
	}
}