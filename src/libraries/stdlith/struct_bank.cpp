// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/lithshared/stdlith/struct_bank.cpp). See docs/licensing.md.
// struct_bank.cpp -- StdLith StructBank: fixed-size structure allocator (pages + free list).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: C:\proj\StdLith\struct_bank.cpp (path in the Shogo 2.2 debug server.dll); linked into
//   Blood II 2.1 Server.dll as a library object (StdLith.lib, 0x2bc70..0x2bd9f).
// Seeds: the released Blood II Misc/StdLith.lib member .\Release\struct_bank.obj (VC6 build of
//   1999-03-18 -- same functions, dalloc/dfree page allocation) and AVP2-Reconstructed
//   lithshared/stdlith/struct_bank.cpp (Jupiter text; g_DefAlloc replaced by dalloc/dfree as the VC6
//   object shows). Header: the released Misc/struct_bank.h.
// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.
// Ours: nothing beyond the seed text; comments.

#include "StdLithDefs.h"
#include "struct_bank.h"


int g_bDebugStructBanks = 0;



void sb_Init(StructBank *pBank, unsigned long structSize, unsigned long cacheSize)
{
	pBank->m_StructSize = structSize;
	
	pBank->m_AlignedStructSize = structSize;
	if(pBank->m_AlignedStructSize < sizeof(StructLink))
		pBank->m_AlignedStructSize = sizeof(StructLink);

	if(pBank->m_AlignedStructSize % 4 != 0)
	{
		pBank->m_AlignedStructSize += (4 - (pBank->m_AlignedStructSize % 4));
 	}
	
	pBank->m_nPages = 0;
	pBank->m_nTotalObjects = 0;
	pBank->m_CacheSize = cacheSize;
	pBank->m_PageHead = NULL;
	pBank->m_FreeListHead = NULL;
}


int sb_Init2(StructBank *pBank, unsigned long structSize, unsigned long cacheSize, unsigned long nPreallocations)
{
	sb_Init(pBank, structSize, cacheSize);

	#ifdef _DEBUG
		// No preallocations if debugging..
		if(g_bDebugStructBanks)
			return 1;
	#endif

	return sb_AllocateNewStructPage(pBank, nPreallocations);
}


void sb_FreeAll(StructBank *pBank)
{
	StructBankPage *pPage;
	StructLink *pStruct;
	BYTE *pDataPos;
	unsigned long count;

	pBank->m_FreeListHead = NULL;

	pPage = pBank->m_PageHead;
	while(pPage)
	{
		#ifdef _DEBUG
			memset(pPage->m_Data, 0xEA, pBank->m_AlignedStructSize * pPage->m_nObjects);
		#endif

		pDataPos = (BYTE*)pPage->m_Data;
		count = pPage->m_nObjects;
		while(count--)
		{
			pStruct = (StructLink*)pDataPos;
			pStruct->m_pSLNext = pBank->m_FreeListHead;
			pBank->m_FreeListHead = pStruct;
			pDataPos += pBank->m_AlignedStructSize;
		}
		
		pPage = pPage->m_pNext;
	}
}


void sb_Term2(StructBank *pBank, int bCheckObjects)
{
	StructBankPage *pPage;
	StructBankPage *pNext;

	#ifdef _DEBUG
		unsigned long freeListCount;
		StructLink *pCur;

		if(bCheckObjects)
		{
			// Make sure everything is freed.
			freeListCount = 0;
			for(pCur=pBank->m_FreeListHead; pCur; pCur=pCur->m_pSLNext)
			{
				++freeListCount;
			}

			ASSERT(freeListCount == pBank->m_nTotalObjects);
		}
	#endif

	pPage = pBank->m_PageHead;
	while(pPage)
	{
		pNext = pPage->m_pNext;
		dfree(pPage);
		pPage = pNext;
	}

	pBank->m_PageHead = NULL;
	pBank->m_FreeListHead = NULL;
	pBank->m_nPages = 0;
	pBank->m_nTotalObjects = 0;
}


void sb_Term(StructBank *pBank)
{
	sb_Term2(pBank, 0);
}


int sb_AllocateNewStructPage(StructBank *pBank, unsigned long nAllocations)
{
	StructLink *pStruct;
	StructBankPage *pPage;
	BYTE *pDataPos;
	unsigned long count;

	
	if(nAllocations == 0)
		return 1;

	// Allocate a new page.
	pPage = (StructBankPage*)dalloc((pBank->m_AlignedStructSize*nAllocations) + (sizeof(StructBankPage)-sizeof(unsigned long)));
	if(!pPage)
		return 0;

	pPage->m_pNext = pBank->m_PageHead;
	pPage->m_nObjects = nAllocations;

	pBank->m_PageHead = pPage;

	++pBank->m_nPages;
	pBank->m_nTotalObjects += nAllocations;

	// Put its contents into the free list.
	pDataPos = (BYTE*)pPage->m_Data;
	count = nAllocations;
	while(count--)
	{
		pStruct = (StructLink*)pDataPos;
		pStruct->m_pSLNext = pBank->m_FreeListHead;
		pBank->m_FreeListHead = pStruct;
		pDataPos += pBank->m_AlignedStructSize;
	}

	return 1;
}


BOOL sb_IsObjectAllocated(StructBank *pBank, void *pObj)
{
	BYTE *pBytes;
	unsigned long count;

	// The first 4 bytes are our StructLink, but the rest should be 0xEA.

	pBytes = (BYTE*)pObj;
	pBytes += sizeof(StructLink*);

	if(pBank->m_StructSize > sizeof(StructLink*))
	{
		count = pBank->m_StructSize - sizeof(StructLink*);
		while(count--)
		{
			if(*pBytes != 0xEA)
				return TRUE;
		
			++pBytes;
		}
	
		// All bytes are 0xEA.. this object is freed.
		return FALSE;
	}
	else
	{
		return TRUE;
	}
}

