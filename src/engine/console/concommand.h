// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (tools/shared/engine/concommand.h). See docs/licensing.md.
// concommand.h -- console variables and commands (ConsoleState).
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Seeds: AVP2-Reconstructed include/concommand.h (Talon layout, Jupiter names).
// LT1 layout verified by Blood II 2.1 Server.dll concommand code (0x3e13..0x4607):
//   ConsoleState is 0x4C bytes (cc_TermState memsets 0x4C); +0x00..+0x40 as in the seed
//   (+0x38 the server manager used to send console variable updates); +0x44 the LASM manager (created on demand by
//   cc_HandleCommand3), +0x48 the LASM-mode flag ('$' toggles it) -- both names OURS.
//   DECommandVar 0x24, DEEngineVar 0x14, DECommandStruct 0xC, DEExtraCommandStruct 0x18: as the seed.
// The engine's DLink (AppHeaders dlink.h) stands where the seed has LTLink.
// Type names ConsoleState_t, DECommandVar_t, DEExtraCommandStruct_t, LAsmMgr_t: SIBLING_SYMBOL (mangled
//   parameter types in the symbolised Shogo Linux server.dll, Shogo symbols); DEEngineVar
//   and DECommandStruct are OURS by analogy (the seed's LT* names).

#ifndef __CONCOMMAND_H__
#define __CONCOMMAND_H__

#include <stdio.h>
#include "dlink.h"
#include "dhashtable.h"

struct ConsoleState_t;
struct LAsmMgr_t;
class CServerMgr;
typedef struct ConsoleState_t ConsoleState;
typedef struct LAsmMgr_t LAsmMgr;

	// Flags to cc_HandleCommand2.
	#define CC_NOVARS		(1<<0)	// Don't set variables.
	#define CC_NOCOMMANDS	(1<<1)	// Don't run commands.

	#define VARFLAG_SAVE	(1<<0)	// Save in cc_SaveConfigFile.

	#define VARBUF_LEN		16

typedef void (*LTCommandFn)(int argc, char **argv);
	typedef void (*LTSaveFn)(FILE *fp);
	
	// This is a general variable that can be added/changed thru the console.
typedef struct DECommandVar_t
	{
		char			m_Buffer[VARBUF_LEN]; // This is used instead of allocating if possible.
		char			*pVarName;
		char			*pStringVal;
		float			floatVal;
		HHASHELEMENT	hElement;
    DDWORD          m_VarFlags;             // Combination of VARFLAG_ stuff.
} DECommandVar;

// Engine vars are command vars bound to the address of a global.
struct DEEngineVar
	{
		char	*pVarName;
		float	*pValueAddressFloat;
    long            *pValueAddressLong;
    DECommandVar    **pCommandVarAddress;
		char	**pValueAddressString;
	};

// Only used in cc_InitState to register a list of commands.
struct DECommandStruct
	{
		char			*pCmdName;
		LTCommandFn		fn;
    DDWORD          flags;
	};

// These are used for 'extra' commands registered with cc_AddCommand.
typedef struct DEExtraCommandStruct_t
	{
		char			*pCmdName;
		LTCommandFn		fn;
    DLink           link;
    DDWORD          flags;
} DEExtraCommandStruct;

// A console state is a global state for all your variables and functions.
struct ConsoleState_t
{
    LTSaveFn        *m_SaveFns;
    int             m_nSaveFns;
    DEEngineVar     *m_pEngineVars;
    int             m_nEngineVars;
    DECommandStruct *m_pCommandStructs;
    int             m_nCommandStructs;
    DLink           m_ExtraCommands;
		void			(*ConsolePrint)(char *pMsg, ...);
    void*           (*Alloc)(unsigned long size);
    void            (*Free)(void *ptr);
    void            (*NewVar)(ConsoleState *pState, DECommandVar *pVar);
    void            (*VarChange)(ConsoleState *pState, DECommandVar *pVar);
    CServerMgr      *m_pServerMgr;          // OURS: context for the server variable callback
    HHASHTABLE      m_VarHash;
    HHASHTABLE      m_StringHash;
    LAsmMgr         *m_pLAsmMgr;            // OURS (name)
    BOOL            m_bLASMMode;            // OURS (name)
	};

	void cc_InitState(ConsoleState *pState);
	void cc_TermState(ConsoleState *pState);
DEExtraCommandStruct*   cc_AddCommand(ConsoleState *pState, char *pCmdName, LTCommandFn fn, DDWORD flags);
void                    cc_RemoveCommand(ConsoleState *pState, DEExtraCommandStruct *pCommand);
DEExtraCommandStruct*   cc_FindCommand(ConsoleState *pState, char *pName);
	void cc_HandleCommand(ConsoleState *pState, char *pCommand);
void                    cc_HandleCommand2(ConsoleState *pState, char *pCommand, DDWORD flags);
void                    cc_HandleCommand3(ConsoleState *pState, char *pCommand, DDWORD flags, DDWORD varFlags);
void                    cc_SetConsoleVariable(ConsoleState *pState, char *pName, char *pValue);
DECommandVar*           cc_FindConsoleVar(ConsoleState *pState, char *pName);
BOOL                    cc_RunConfigFile(ConsoleState *pState, char *pFilename, DDWORD flags, DDWORD varFlags);
BOOL                    cc_SaveConfigFile(ConsoleState *pState, char *pFilename);
void                    cc_PrintVarDescription(ConsoleState *pState, DECommandVar *pVar);

#endif  // __CONCOMMAND_H__
