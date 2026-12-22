// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/shared/src/bdefs.h). See docs/licensing.md.
// Notice of the original file: COPYRIGHT : Microsoft 1996 All Rights Reserved
// bdefs.h -- engine-internal base definitions (LithTech 1.0 / DirectEngine, Blood II 2.1 engine).
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Location: the Shogo 2.2 debug server.dll records engine sources under C:\proj\DE\Shared\ (and a
//   bdefs.h exists in the LithTech Jupiter descendant at runtime/shared/src/bdefs.h); the original
//   LT1 file name/location is a hypothesis.
// Seed: Jupiter runtime/shared/src/bdefs.h (later generation) -- only the shape
//   of the error-reporting macros was taken; every expansion below is verified against the code of
//   Blood II 2.1 Server.dll (e.g. bm_SetInstanceHandle @ rva 0x13f6: dsi_OnReturnError(err);
//   if (g_DebugLevel >= level) dsi_PrintToConsole(g_ReturnErrString, "fn", "ERR", " "); return err).
// Ours: this file's layout, comments, and the subset of declarations present (grown on demand).

#ifndef __BDEFS_H__
#define __BDEFS_H__

#include <windows.h>
#include <stdlib.h>
// The engine compiles the released AppHeaders in their C form (basedefs_de.h: DIRECTENGINE_COMPILE
// -> COMPILE_WITH_C; BaseClass_t = {vtable slot, m_pFirstAggregate +4, m_hObject +8}, verified by
// sm_AllocateObjectOfClass, Server.dll 0x19ea).
#define DIRECTENGINE_COMPILE

#include "basedefs_de.h"        // released Blood II AppHeaders (DRESULT, DE_* codes via de_codes.h)
// OURS: sized integer names follow Jupiter; the original LT1 spellings remain uncertain.
// mangled names, which the image does not record).
typedef unsigned char   uint8;
typedef unsigned short  uint16;
typedef unsigned long   uint32;
typedef char            int8;
typedef short           int16;
typedef long            int32;

extern void dsi_PrintToConsole(char *pMsg, ...);
extern void dsi_OnReturnError(int err);

extern int  g_DebugLevel;
extern char *g_ReturnErrString;

// ASSERT: the Shogo 2.2 debug build calls an assert handler (expr, __FILE__, __LINE__); in the release
// build it expands to nothing. Expansion of the release form is reconstructed.
#ifndef ASSERT
    #ifdef _DEBUG
        extern void dsi_Assert(char *pExpr, char *pFile, int line);   // OURS: name of the debug handler
        #define ASSERT(x) { if(!(x)) dsi_Assert(#x, __FILE__, __LINE__); }
    #else
        #define ASSERT(x)
    #endif
#endif

// LT1 form (back-evolved): RETURN_ERROR stringizes its own arguments. The Jupiter form forwards err
// through RETURN_ERROR_NO_TOKEN_PASTE, which would stringize the *expanded* code ("60"); Blood II
// 2.1 prints the code name ("DE_INVALIDPARAMS", string at Server.dll rva 0x47120).
#define RETURN_ERROR(debugLevel, fnName, err) \
{ \
    dsi_OnReturnError(err);\
    if (g_DebugLevel >= debugLevel)\
    {\
        dsi_PrintToConsole(g_ReturnErrString, #fnName, #err, " "); \
    }\
    return (err); \
}

// RETURN_ERROR_PARAM: as RETURN_ERROR with a parameter string printed in place of " " (verified:
// LoadServerBinaries, Server.dll 0x1695, prints "BaseClass"/"World").
#define RETURN_ERROR_PARAM(debugLevel, fnName, err, param) \
{ \
    dsi_OnReturnError(err);\
    if (g_DebugLevel >= debugLevel)\
    {\
        dsi_PrintToConsole(g_ReturnErrString, #fnName, #err, param); \
    }\
    return (err); \
}

// GENERATE_ERROR (name: Jupiter seed): report without returning (verified: CSBase::ReadFromMessage*,
// Server.dll 0x4c6d.., which pass an empty string as the parameter and then return a default).
#define GENERATE_ERROR(debugLevel, fnName, err, param) \
{ \
    dsi_OnReturnError(err);\
    if (g_DebugLevel >= debugLevel)\
    {\
        dsi_PrintToConsole(g_ReturnErrString, #fnName, #err, param); \
    }\
}

// OURS: the original has only the pooled literal "" here (Client.exe 0x8ed98, Server.dll 0x4e924). Four files still
// read this name (recon/knowledge/semantics/findings.tsv); do not use it in others.
extern char g_EmptyString[];

#endif  // __BDEFS_H__
