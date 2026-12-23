// Reconstructed source, not original Monolith source.
// OURS shell binding declarations. Original header name unknown.
#ifndef ENGINE_SHELLBIND_H
#define ENGINE_SHELLBIND_H


#include "bdefs.h"
#include "serverobj_de.h"
#include "servershell_de.h"

class __HBINDMODULE;
struct __HSCHELLMODULE;

__HBINDMODULE* sb_GetBindModule(__HSCHELLMODULE *pModule);  // 0x28a8f (shell binding TU)
void sb_GetShellFunctions(__HSCHELLMODULE *pModule, CreateServerShellFn *pCreate, DeleteServerShellFn *pDelete);  // 0x59070
void sb_UnloadModule(__HSCHELLMODULE *pModule);  // 0x59050

int     sb_LoadModule(char *pModuleName, char *pShellName, __HSCHELLMODULE **ppModule, int version, int *pVersion);

// OURS: names of the results of sb_LoadModule.
#define SB_NOERROR			-1
#define SB_CANTFINDMODULE	0
#define SB_NOTSHELLMODULE	1
#define SB_VERSIONMISMATCH	2

#endif
