// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/kernel/mem/sys/win/de_memory.cpp). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// Engine allocator, memory counters and cleanup callbacks.
// The original file name de_memory.cpp is inferred from later source and link order.
// Shogo Linux supplies the function names.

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

static MemoryFailureCallback *g_pCleanupHandlers;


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
        g_pCleanupHandlers = NULL;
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
		pCur = g_pCleanupHandlers;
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


// Shogo Linux names the statistics accessors.
DDWORD dm_GetBytesAllocated()
{
    return g_MemoryUsage;
}

DDWORD dm_GetNumAllocations()
{
    return g_nAllocations;
}

void dm_AddCleanupHandler(MemoryFailureFn fn, void *pUser)
{
	MemoryFailureCallback *pCallback;

	pCallback = (MemoryFailureCallback*)malloc(sizeof(MemoryFailureCallback));
	if(pCallback)
	{
		pCallback->m_Fn = fn;
		pCallback->m_pUser = pUser;
		pCallback->m_pNext = g_pCleanupHandlers;
		g_pCleanupHandlers = pCallback;
	}
}


static void dm_CallCleanupHandlers();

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
		dm_CallCleanupHandlers();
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


static void dm_CallCleanupHandlers()
{
	MemoryFailureCallback *pCur;

	pCur = g_pCleanupHandlers;
	while(pCur)
	{
		pCur->m_Fn(pCur->m_pUser);
		pCur = pCur->m_pNext;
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
// The client uses the engine allocator for C++ objects (Client.exe 0x1c720
// and 0x17bf0). Server.dll uses the CRT. DE_CLIENT_COMPILE is OURS.
void* operator new(size_t size)
{
    return dalloc(size);
}

void operator delete(void *ptr)
{
    dfree(ptr);
}
#endif
