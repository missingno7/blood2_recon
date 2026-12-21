// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/kernel/sys/win/bindmgr.cpp). See docs/licensing.md.
// bindmgr.cpp -- engine module (DLL) binding, Windows.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: C:\proj\DE\win\bindmgr.cpp (source path recorded in the Shogo 2.2 debug server.dll;
//   Blood II 2.1 Server.dll functions attributed by layout between functions of that file).
// Seed: LithTech Jupiter runtime/kernel/src/sys/win/bindmgr.cpp (later generation; provenance
//   unclear) -- function names and statement structure; back-evolved to the LT1 form shown by the
//   Blood II 2.1 code (plain LoadLibrary/FreeLibrary/GetProcAddress, malloc/free, no temp files).
// Targets (Blood II 2.1 Server.dll): bm_BindModule 0x13ab, bm_UnbindModule 0x13da,
//   bm_SetInstanceHandle 0x13f6 (name also recovered from its own error string),
//   bm_GetFunctionPointer 0x144c. Identical bodies back to Blood II 1.0 / SDK 24.2a.
//   Client.exe also links bm_GetInstanceHandle (0x1590, proposed by the Jupiter legacy seed pass).
// Ours: comments, local variable names, whether the original spelled malloc/free directly or through
//   an allocation macro (codegen is identical either way).

#include "bdefs.h"
#include "bindmgr.h"
#include "winbind.h"

typedef void (*SetInstanceHandleFn)(void *handle);


int bm_BindModule(char *pModuleName, CBindModuleType **ppModule)
{
	HINSTANCE hInstance;
	WinBind *pBind;

	hInstance = LoadLibrary(pModuleName);
	if(!hInstance)
		return BIND_CANTFINDMODULE;

    pBind = (WinBind*)malloc(sizeof(WinBind));
	pBind->m_hInstance = hInstance;
	pBind->m_Type = BINDTYPE_DLL;

    *ppModule = (CBindModuleType*)pBind;
	return BIND_NOERROR;
}


void bm_UnbindModule(CBindModuleType *hModule)
{
	WinBind *pBind = (WinBind*)hModule;

	if(pBind->m_Type == BINDTYPE_DLL)
		FreeLibrary(pBind->m_hInstance);

    free(pBind);
}


DRESULT bm_SetInstanceHandle(CBindModuleType *hModule)
{
	SetInstanceHandleFn fn;
	WinBind *pBind;

	pBind = (WinBind*)hModule;
	if(!pBind)
	{
        RETURN_ERROR(1, bm_SetInstanceHandle, DE_INVALIDPARAMS);
	}

	fn = (SetInstanceHandleFn)GetProcAddress(pBind->m_hInstance, "SetInstanceHandle");
	if(fn)
	{
		fn((void*)pBind->m_hInstance);
	}

    return DE_OK;
}


// Client.exe only (0x1590; not linked in Server.dll). The LT1 code reports the error under the name
// bm_SetInstanceHandle (copy-paste in the original, kept by AVP2/Talon; Jupiter's runtime and tools copies
// print bm_GetInstanceHandle).
DRESULT bm_GetInstanceHandle(CBindModuleType *hModule, void **pHandle)
{
	WinBind *pBind;

	pBind = (WinBind*)hModule;
	if(!pBind)
	{
		RETURN_ERROR(1, bm_SetInstanceHandle, DE_INVALIDPARAMS);
	}

	*pHandle = (void*)pBind->m_hInstance;
	return DE_OK;
}

void* bm_GetFunctionPointer(CBindModuleType *hModule, char *pFunctionName)
{
	WinBind *pBind = (WinBind*)hModule;

	return (void*)GetProcAddress(pBind->m_hInstance, pFunctionName);
}
