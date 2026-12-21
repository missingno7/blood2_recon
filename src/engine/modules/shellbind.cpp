// shellbind.cpp -- binds a game module's shell interface (ServerShell): looks up Get<Shell>Functions /
// Get<Shell>Version in a module bound with bindmgr and keeps the create / delete functions.
// Blood II 2.1 Server.dll 0x28997..0x28a95 (the whole TU).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/engine_avp2): decompiled from Server.dll; the text coincides largely with
//   AVP2-Reconstructed src/shared/shellbind.cpp (same function, same names), so it is stored as edits
//   against that file (licence hygiene). File name: the seed's (link order fits: between ServerMgr.cpp
//   and slmessagehelper.cpp).
// Names: the callers' declarations (dsys_interface.cpp, ClassMgr.cpp: sb_LoadModule, sb_UnloadShellModule,
//   sb_GetShellFunctions, ShellBindModule) so every reference binds to one symbol; the Shogo Linux
//   server.dll calls them sb_LoadModule(const char*, const char*, __HSCHELLMODULE**, int, int*),
//   sb_UnloadModule(__HSCHELLMODULE*) and sb_GetBindModule (slmessagehelper.cpp's caller). Return codes:
//   dsys_interface.cpp's SB_* values (0, 1, 2) and -1 on success [STRICT].
// LT1 vs the seed: typed server shell functions (CreateServerShellFn / DeleteServerShellFn), char*
//   parameters and the names above (seed: sb_LoadShellModule, sb_GetModule); bm_BindModule's result is
//   compared with BIND_CANTFINDMODULE [STRICT test eax].
#include <stdio.h>
#include <stdlib.h>
#include "de_codes.h"
#include "shellbind.h"
#include "basedefs_de.h"
#include "serverobj_de.h"
#include "servershell_de.h"
#include "bindmgr.h"

#define SB_NOERROR          -1      // OURS (names)
#define SB_CANTFINDMODULE	0
#define SB_NOTSHELLMODULE	1
#define SB_VERSIONMISMATCH	2

typedef void (*GetShellFunctionsFn)(CreateServerShellFn *pCreate, DeleteServerShellFn *pDelete);
typedef int (*GetShellVersionFn)();

// 12 bytes [STRICT malloc(0xc)].
struct ShellBindModule
{
    CBindModuleType     *m_hModule;
    CreateServerShellFn m_CreateFn;
    DeleteServerShellFn m_DeleteFn;
};


int sb_LoadModule(char *pModuleName, char *pShellName, ShellBindModule **ppModule, int version, int *pVersion)
{
	CBindModuleType *hModule;
    char funcName[100];
    GetShellFunctionsFn pGetFunctions;
    GetShellVersionFn pGetVersion;
    CreateServerShellFn createFn;
    DeleteServerShellFn deleteFn;
	ShellBindModule *pModule;

    if(bm_BindModule(pModuleName, &hModule) == BIND_CANTFINDMODULE)
		return SB_CANTFINDMODULE;

	bm_SetInstanceHandle(hModule);

	sprintf(funcName, "Get%sFunctions", pShellName);
    pGetFunctions = (GetShellFunctionsFn)bm_GetFunctionPointer(hModule, funcName);
    if(!pGetFunctions)
	{
		bm_UnbindModule(hModule);
		return SB_NOTSHELLMODULE;
	}

	sprintf(funcName, "Get%sVersion", pShellName);
    pGetVersion = (GetShellVersionFn)bm_GetFunctionPointer(hModule, funcName);
    if(!pGetVersion)
	{
		bm_UnbindModule(hModule);
		return SB_NOTSHELLMODULE;
	}

    *pVersion = pGetVersion();
    if(*pVersion != version)
	{
		bm_UnbindModule(hModule);
		return SB_VERSIONMISMATCH;
	}

    pGetFunctions(&createFn, &deleteFn);

	pModule = (ShellBindModule*)malloc(sizeof(ShellBindModule));
	pModule->m_hModule = hModule;
	pModule->m_CreateFn = createFn;
	pModule->m_DeleteFn = deleteFn;
	*ppModule = pModule;
	return SB_NOERROR;
}


void sb_UnloadShellModule(ShellBindModule *pModule)
{
	bm_UnbindModule(pModule->m_hModule);
	free(pModule);
}


void sb_GetShellFunctions(ShellBindModule *pModule, CreateServerShellFn *pCreate, DeleteServerShellFn *pDelete)
{
	*pCreate = pModule->m_CreateFn;
	*pDelete = pModule->m_DeleteFn;
}


CBindModuleType* sb_GetBindModule(ShellBindModule *pModule)
{
	return pModule->m_hModule;
}
