// Reconstructed source, not original Monolith source.
// Binds a server shell module and looks up its create and delete functions.
// Original shellbind.cpp name inferred from AVP2-Reconstructed src/shared/shellbind.cpp.
// Shogo Linux symbols name the __HSCHELLMODULE type and shell binding functions.
// Server.dll 0x28997-0x28a95.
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

struct __HSCHELLMODULE
{
    __HBINDMODULE     *m_hModule;
    CreateServerShellFn m_CreateFn;
    DeleteServerShellFn m_DeleteFn;
};


int sb_LoadModule(char *pModuleName, char *pShellName, __HSCHELLMODULE **ppModule, int version, int *pVersion)
{
	__HBINDMODULE *hModule;
    char funcName[100];
    GetShellFunctionsFn pGetFunctions;
    GetShellVersionFn pGetVersion;
    CreateServerShellFn createFn;
    DeleteServerShellFn deleteFn;
	__HSCHELLMODULE *pModule;

    int result = bm_BindModule(pModuleName, &hModule);
    if(result == BIND_CANTFINDMODULE)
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

	pModule = (__HSCHELLMODULE*)malloc(sizeof(__HSCHELLMODULE));
	pModule->m_hModule = hModule;
	pModule->m_CreateFn = createFn;
	pModule->m_DeleteFn = deleteFn;
	*ppModule = pModule;
	return SB_NOERROR;
}


void sb_UnloadModule(__HSCHELLMODULE *pModule)
{
	bm_UnbindModule(pModule->m_hModule);
	free(pModule);
}


void sb_GetShellFunctions(__HSCHELLMODULE *pModule, CreateServerShellFn *pCreate, DeleteServerShellFn *pDelete)
{
	*pCreate = pModule->m_CreateFn;
	*pDelete = pModule->m_DeleteFn;
}


__HBINDMODULE* sb_GetBindModule(__HSCHELLMODULE *pModule)
{
	return pModule->m_hModule;
}
