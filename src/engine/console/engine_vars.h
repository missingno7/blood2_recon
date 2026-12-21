// OURS: reconstructed declarations.
#ifndef ENGINE_ENGINE_VARS_H
#define ENGINE_ENGINE_VARS_H

// Engine declarations for engine_vars.cpp.

#include "concommand.h"

int GetNumEngineVars();
extern int g_CV_ForceRemote;  // 0x4ee6c "ForceRemote"
extern int g_CV_NumConsoleLines;  // Client.exe 0x4877a0 "NumConsoleLines"
extern int g_CV_ShowMemStats;  // Client.exe 0x4902c4 "ShowMemStats"

extern DVector g_ConsoleModelAdd;  // Client.exe 0x490238 (A) name
extern DVector g_ConsoleModelDirAdd;  // Client.exe 0x490228 (A) name
extern char g_SSFile[];
extern int g_bUpdateServer;  // Client.exe 0x48778c (A) name (console variable UpdateServer)

#endif
