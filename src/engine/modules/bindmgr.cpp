// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/kernel/sys/win/bindmgr.cpp). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// Windows module loading and symbol lookup.
// Shogo 2.2 debug records C:\proj\DE\win\bindmgr.cpp.
// Server.dll: bind 0x13ab, unbind 0x13da, set instance 0x13f6, lookup 0x144c.

#include "bdefs.h"
#include "bindmgr.h"
#include "winbind.h"

typedef void (*SetInstanceHandleFn)(void *handle);


int bm_BindModule(const char *pModuleName, __HBINDMODULE **ppModule)
{
	HINSTANCE hInstance;
	WinBind *pBind;

	hInstance = LoadLibrary(pModuleName);
	if(!hInstance)
		return BIND_CANTFINDMODULE;

    pBind = (WinBind*)malloc(sizeof(WinBind));
	pBind->m_hInstance = hInstance;
	pBind->m_Type = BINDTYPE_DLL;

    *ppModule = (__HBINDMODULE*)pBind;
	return BIND_NOERROR;
}


void bm_UnbindModule(__HBINDMODULE *hModule)
{
	WinBind *pBind = (WinBind*)hModule;
	ASSERT(pBind);

	if(pBind->m_Type == BINDTYPE_DLL)
		FreeLibrary(pBind->m_hInstance);

    free(pBind);
}


DRESULT bm_SetInstanceHandle(__HBINDMODULE *hModule)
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


// Client.exe 0x1590. The original error message says bm_SetInstanceHandle.
DRESULT bm_GetInstanceHandle(__HBINDMODULE *hModule, void **pHandle)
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

void* bm_GetFunctionPointer(__HBINDMODULE *hModule, const char *pFunctionName)
{
	WinBind *pBind = (WinBind*)hModule;
	ASSERT(pBind);

	return (void*)GetProcAddress(pBind->m_hInstance, pFunctionName);
}
