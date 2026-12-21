// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/kernel/mem/sys/win/de_memory.cpp). See docs/licensing.md.
// de_memory.cpp -- engine memory manager: dalloc/dfree with allocation counters and failure callbacks.
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: name/location OURS (Jupiter: runtime/kernel/mem/src/sys/win/de_memory.cpp). In Blood II
//   2.1 the code lies between de_mainworld.cpp and dhashtable.cpp, consistent with alphabetical link
//   order.
// Seeds: AVP2-Reconstructed src/kernel/mem/sys/win/de_memory.cpp (gh_avp2_recon; a decompilation of
//   the later Talon engine, itself seeded from Jupiter) -- names, statement structure. Back-evolved to
//   the 2.1 code: no PlayDemo CountAdder profiling, LT1 types.
// Globals (Blood II 2.1 Server.dll): g_MemoryUsage 0x4ece8, g_OldNewHandler 0x4ecec,
//   g_nTotalFrees 0x4ecf0, g_pMemoryFailureCallbacks 0x4ecf4, g_nTotalAllocations 0x4ecf8,
//   g_nAllocations 0x4ecfc, g_MemRefCount 0x4ed00 (names: seed).
// Not linked into Server.dll 2.1 (unreferenced): dm_HeapCompact, dm_AddCleanupHandler.
// Function names agree with the symbolised Shogo Linux server.dll (SIBLING_SYMBOL); the seed calls
//   dm_AddCleanupHandler dm_AddMemoryFailureCallback.
// The two functions not linked into Server.dll are linked into Client.exe
//   (Client.exe 0x1c520 dm_HeapCompact, 0x1c610 dm_AddCleanupHandler).
// Ours: comments.

#include "bdefs.h"
#include <new.h>
#include "de_memory.h"


struct MemoryFailureCallback
{
    MemoryFailureFn         m_Fn;
    void                    *m_pUser;
    MemoryFailureCallback   *m_pNext;
};


static DDWORD g_MemoryUsage;
static DDWORD g_nAllocations;

DDWORD g_nTotalAllocations;
DDWORD g_nTotalFrees;

static int g_MemRefCount=0;
static _PNH g_OldNewHandler;

static MemoryFailureCallback *g_pMemoryFailureCallbacks;


static int dm_NewHandler(size_t size)
{
	dsi_OnMemoryFailure();
	return 0;
}


void dm_HeapCompact()
{
	HANDLE hHeap;

	if(hHeap = GetProcessHeap())
	{
		HeapCompact(hHeap, 0);
	}
}


void dm_Init()
{
	if(g_MemRefCount == 0)
	{
        g_pMemoryFailureCallbacks = NULL;
		g_OldNewHandler = _set_new_handler(dm_NewHandler);

		g_MemoryUsage = 0;
		g_nAllocations = 0;
		g_nTotalAllocations = g_nTotalFrees = 0;
	}

	g_MemRefCount++;
}


void dm_Term()
{
	MemoryFailureCallback *pCur, *pNext;

	g_MemRefCount--;
	if(g_MemRefCount == 0)
	{
		pCur = g_pMemoryFailureCallbacks;
		while(pCur)
		{
			pNext = pCur->m_pNext;
			free(pCur);
			pCur = pNext;
		}

		// Restore the old new handler.
		_set_new_handler(g_OldNewHandler);

		g_MemoryUsage = 0;
		g_nAllocations = 0;
	}
}


void dm_AddCleanupHandler(MemoryFailureFn fn, void *pUser)
{
	MemoryFailureCallback *pCallback;

	pCallback = (MemoryFailureCallback*)malloc(sizeof(MemoryFailureCallback));
	if(pCallback)
	{
		pCallback->m_Fn = fn;
		pCallback->m_pUser = pUser;
		pCallback->m_pNext = g_pMemoryFailureCallbacks;
		g_pMemoryFailureCallbacks = pCallback;
	}
}


static void dm_CallMemoryFailureCallbacks();

void* dalloc(unsigned long size)
{
	char *ptr;

	if(size == 0)
        return NULL;

	// Try to allocate the memory.
		ptr = (char*)malloc(size);
	if(!ptr)
	{
		// Let everyone free what they can and try again.
		dm_CallMemoryFailureCallbacks();
		ptr = (char*)malloc(size);
		if(!ptr)
		{
			dsi_OnMemoryFailure();
		}
	}

	++g_nAllocations;
	++g_nTotalAllocations;

	return ptr;
}


static void dm_CallMemoryFailureCallbacks()
{
	MemoryFailureCallback *pCur;

	for(pCur=g_pMemoryFailureCallbacks; pCur; pCur=pCur->m_pNext)
	{
		pCur->m_Fn(pCur->m_pUser);
	}
}


void* dalloc_z(unsigned long size)
{
	void *ret;

	ret = dalloc(size);
	if(ret)
	{
		memset(ret, 0, size);
	}

	return ret;
}


void dfree(void *ptr)
{
	if(!ptr)
		return;

	--g_nAllocations;
	++g_nTotalFrees;

		free(ptr);
	}


#ifdef DE_CLIENT_COMPILE
// The client build routes C++ allocation through the engine allocator: Client.exe operator new
// 0x1c720 (after dfree); operator delete is identical-code folded with another dfree wrapper at
// 0x17bf0. Server.dll uses the CRT operators. Same definitions as Jupiter's de_memory.cpp; the
// DE_CLIENT_COMPILE condition is OURS (the original's switch is unknown).
void* operator new(size_t size)
{
    return dalloc(size);
}

void operator delete(void *ptr)
{
    dfree(ptr);
}
#endif

// OURS: source-absent LT1 statistics getters identified by Shogo sibling symbols.
// The counters retain the original observed accounting behavior.
DDWORD dm_GetBytesAllocated()
{
    return g_MemoryUsage;
}

DDWORD dm_GetNumAllocations()
{
    return g_nAllocations;
}
