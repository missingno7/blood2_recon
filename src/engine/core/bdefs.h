// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/shared/src/bdefs.h). See docs/licensing.md.
// Notice of the original file: COPYRIGHT : Microsoft 1996 All Rights Reserved
// Reconstructed source, not original Monolith source.
// Engine-internal types and error handling. Original file name unknown.
// Shogo debug paths put the shared engine sources under C:\proj\DE\Shared\.

#ifndef __BDEFS_H__
#define __BDEFS_H__

#include <windows.h>
#include <stdlib.h>
// The engine uses the C form of the released headers. Server.dll 0x19ea
// uses the BaseClass_t vtable and members at +4 and +8.
#define DIRECTENGINE_COMPILE

#include "basedefs_de.h"        // released Blood II AppHeaders (DRESULT, DE_* codes via de_codes.h)
// Fixed-width integer names follow later LithTech headers. Blood II spelling is unknown.
typedef unsigned int    uint;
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

// Shogo 2.2 debug passes the expression, file and line to the assert handler.
#ifndef ASSERT
    #ifdef _DEBUG
        extern void dsi_Assert(char *pExpr, char *pFile, int line);   // OURS: name of the debug handler
        #define ASSERT(x) { if(!(x)) dsi_Assert(#x, __FILE__, __LINE__); }
    #else
        #define ASSERT(x)
    #endif
#endif

// Stringize the error argument here to print its source name, as in
// DE_INVALIDPARAMS at Server.dll 0x47120.
#define RETURN_ERROR(debugLevel, fnName, err) \
{ \
    dsi_OnReturnError(err);\
    if (g_DebugLevel >= debugLevel)\
    {\
        dsi_PrintToConsole(g_ReturnErrString, #fnName, #err, " "); \
    }\
    return (err); \
}

// Adds a parameter to the error message (LoadServerBinaries, Server.dll 0x1695).
#define RETURN_ERROR_PARAM(debugLevel, fnName, err, param) \
{ \
    dsi_OnReturnError(err);\
    if (g_DebugLevel >= debugLevel)\
    {\
        dsi_PrintToConsole(g_ReturnErrString, #fnName, #err, param); \
    }\
    return (err); \
}

// Reports an error without returning (CSBase::ReadFromMessage, Server.dll 0x4c6d).
#define GENERATE_ERROR(debugLevel, fnName, err, param) \
{ \
    dsi_OnReturnError(err);\
    if (g_DebugLevel >= debugLevel)\
    {\
        dsi_PrintToConsole(g_ReturnErrString, #fnName, #err, param); \
    }\
}


// Largest coordinate. Jupiter has the name in this header.
#define MAX_CREAL		1e37

#define LTCLAMP(x, lo, hi)	((x)<(lo)?(lo):((x)>(hi)?(hi):(x)))

#endif  // __BDEFS_H__
