// OURS: reconstructed declarations.
#ifndef ENGINE_SHELLBIND_H
#define ENGINE_SHELLBIND_H

// Engine declarations for shellbind.cpp.

#include "bdefs.h"
#include "serverobj_de.h"
#include "servershell_de.h"

class CBindModuleType;
struct ShellBindModule;

CBindModuleType* sb_GetBindModule(ShellBindModule *pModule);  // 0x28a8f (shell binding TU)
void sb_GetShellFunctions(ShellBindModule *pModule, CreateServerShellFn *pCreate, DeleteServerShellFn *pDelete);  // 0x59070
void sb_UnloadShellModule(ShellBindModule *pModule);  // 0x59050

#endif
