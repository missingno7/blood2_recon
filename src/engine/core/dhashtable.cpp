// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (Jupiter/Tools/shared/engine/dhashtable.cpp). See docs/licensing.md.
// dhashtable.cpp -- hash table mapping keys to void pointers.
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: name/location OURS (Jupiter: runtime/shared/src/dhashtable.cpp; in Blood II 2.1 the
//   code lies between de_mainworld.cpp and DPlayDriver2.cpp, consistent with alphabetical link order).
// Seed: Jupiter Tools/shared/engine/dhashtable.cpp (gh_jupiter; later generation)
//   -- taken nearly verbatim; the Blood II 2.1 code (Server.dll 0x893d..0x8e5b) shows the same
//   algorithm. Back-evolved: LT1 types (DLink, DDWORD), the element bank is the released StdLith
//   ObjectBank<HashElement>(32, 64) (object_bank.h), dalloc/dfree from struct_bank.h.
// Ours: comment layout; everything that the seed did not name is noted inline.

#include "bdefs.h"
#include "dlink.h"
#include "object_bank.h"        // released Blood II Misc (StdLith)
#include "dhashtable.h"

// ------------------------------------------------------------ //
// Structures.
// ------------------------------------------------------------ //

typedef DDWORD (*GetCodeFn)(const void *pData, DDWORD dataLen);
typedef int (*CompareKeyFn)(void *pData1, void *pData2, DDWORD dataLen);

struct HashTable_t;

struct MapEntry_t
{
	HashTable_t		*m_pHashTable;
	DDWORD	m_Index;
	DDWORD	m_nElements;
	DLink			m_Elements;
};

struct HashElement
{
	DLink			m_Link;
	MapEntry_t		*m_pMapEntry;
	void			*m_pUser;
	unsigned short	m_KeySize;
	char			m_Key[2];
};

struct HashTable_t
{
	int				m_HashType;
	DDWORD	m_nCollisions;
	DDWORD	m_MapSize;
	MapEntry_t		m_Map[1]; // The remaining buckets follow this first entry in the same allocation.
};


// ------------------------------------------------------------ //
// Globals.
// ------------------------------------------------------------ //

static GetCodeFn g_GetHashCodeFns[NUM_HASH_TYPES];
static CompareKeyFn g_CompareKeyFns[NUM_HASH_TYPES];
static ObjectBank< HashElement > g_HashElementBank( 32, 64 );


// ------------------------------------------------------------ //
// Internal functions.
// ------------------------------------------------------------ //

static inline char hs_Toupper(const char theChar)
{
	if(theChar >= 'a' && theChar <= 'z')
		return 'A' + (theChar - 'a');
	else
		return theChar;
}


static DDWORD hs_GetCode_2ByteNumber(const void *pData, DDWORD dataLen)
{
	return *((unsigned short*)pData);
}


static DDWORD hs_GetCode_StringNoCase(const void *pData, DDWORD dataLen)
{
	char *pCurByte;
	DDWORD sum, i;

	sum = 0;

	pCurByte = (char*)pData;
	for(i=0; i < dataLen; i++)
	{
		sum += ((DDWORD)hs_Toupper(*pCurByte)) * i;
		++pCurByte;
	}

	return sum;
}

static DDWORD hs_GetCode_Raw(const void *pData, DDWORD dataLen)
{
	char *pCurByte;
	DDWORD sum, i;

	sum = 0;

	pCurByte = (char*)pData;
	for(i=0; i < dataLen; i++)
	{
		sum += ((DDWORD)*pCurByte) * i;
		++pCurByte;
	}

	return sum;
}

static inline char hs_FilenameChar(char theChar)
{
	theChar = hs_Toupper(theChar);
	if(theChar == '/')
		theChar = '\\';

	return theChar;
}

static DDWORD hs_GetCode_Filename(const void *pData, DDWORD dataLen)
{
	char *pCurByte;
	DDWORD sum, i;

	sum = 0;

	pCurByte = (char*)pData;
	for(i=0; i < dataLen; i++)
	{
		sum += ((DDWORD)hs_FilenameChar(*pCurByte)) * i;
		++pCurByte;
	}

	return sum;
}

static int hs_CompareKey_2ByteNumber(void *pData1, void *pData2, DDWORD dataLen)
{
	unsigned short num1, num2;

	num1 = *((unsigned short*)pData1);
	num2 = *((unsigned short*)pData2);

	return num1 == num2;
}

static int hs_CompareKey_StringNoCase(void *pData1, void *pData2, DDWORD dataLen)
{
	char *pEndKey1, *pKey1, *pKey2;

	pKey1 = (char*)pData1;
	pKey2 = (char*)pData2;
	pEndKey1 = pKey1 + dataLen;
	
	while(pKey1 < pEndKey1)
	{
		if(hs_Toupper(*pKey1) != hs_Toupper(*pKey2))
			return 0;

		++pKey1;
		++pKey2;
	}

	return 1;
}

static int hs_CompareKey_Raw(void *pData1, void *pData2, DDWORD dataLen)
{
	char *pEndKey1, *pKey1, *pKey2;

	pKey1 = (char*)pData1;
	pKey2 = (char*)pData2;
	pEndKey1 = pKey1 + dataLen;
	
	while(pKey1 < pEndKey1)
	{
		if(*pKey1 != *pKey2)
			return 0;

		++pKey1;
		++pKey2;
	}

	return 1;
}

static int hs_CompareKey_Filename(void *pData1, void *pData2, DDWORD dataLen)
{
	char *pEndKey1, *pKey1, *pKey2;

	pKey1 = (char*)pData1;
	pKey2 = (char*)pData2;
	pEndKey1 = pKey1 + dataLen;
	
	while(pKey1 < pEndKey1)
	{
		if(hs_FilenameChar(*pKey1) != hs_FilenameChar(*pKey2))
			return 0;

		++pKey1;
		++pKey2;
	}

	return 1;
}



// Back-evolved: LT1 loop form (early returns). The Jupiter for(;;)/continue/break form compiles to a
// rotated loop that Blood II 2.1 does not have (0x8e0b).
static DLink* hs_SeekToNext(MapEntry_t *pMapEntry, DLink *pCur)
{
	while(1)
	{
		pCur = pCur->m_pNext;
		
		// If we're not at the end, that's the one.
		if(pCur != &pMapEntry->m_Elements)
			return pCur;

		// All thru?
		if(pMapEntry->m_Index == (pMapEntry->m_pHashTable->m_MapSize-1))
			return 0;

		// Seek to the next map entry.
		++pMapEntry;
		pCur = &pMapEntry->m_Elements;
	}
}


static inline int hs_CompareKeys(HashTable_t *pTable, char *pKey1, char *pKey2, DDWORD len)
{
	return g_CompareKeyFns[pTable->m_HashType](pKey1, pKey2, len);
}


static DDWORD hs_GetMapEntryIndex(HashTable_t *pTable, const void *pKey, DDWORD keyLen)
{
	DDWORD sum;

	sum = g_GetHashCodeFns[pTable->m_HashType](pKey, keyLen);
	sum %= pTable->m_MapSize - 1;
	return sum;
}


// ------------------------------------------------------------ //
// Interface functions.
// ------------------------------------------------------------ //

HHASHTABLE hs_CreateHashTable(DDWORD mapSize, int hashType)
{
	HashTable_t *pTable;
	DDWORD size, i;

	if(mapSize == 0)
		return 0;

	if(hashType < 0 || hashType >= NUM_HASH_TYPES)
		return 0;

	size = sizeof(HashTable_t) + (sizeof(MapEntry_t) * (mapSize-1));
	pTable = (HashTable_t*)dalloc(size);
	memset(pTable, 0, size);
	pTable->m_HashType = hashType;

	pTable->m_MapSize = mapSize;
	for(i=0; i < mapSize; i++)
	{
		pTable->m_Map[i].m_pHashTable = pTable;
		pTable->m_Map[i].m_Index = i;
		dl_TieOff(&pTable->m_Map[i].m_Elements);
	}

	// Initialize the global hashing tables..
	g_GetHashCodeFns[HASH_2BYTENUMBER] = hs_GetCode_2ByteNumber;
	g_GetHashCodeFns[HASH_STRING_NOCASE] = hs_GetCode_StringNoCase;
	g_GetHashCodeFns[HASH_RAW] = hs_GetCode_Raw;
	g_GetHashCodeFns[HASH_FILENAME] = hs_GetCode_Filename;

	g_CompareKeyFns[HASH_2BYTENUMBER] = hs_CompareKey_2ByteNumber;
	g_CompareKeyFns[HASH_STRING_NOCASE] = hs_CompareKey_StringNoCase;
	g_CompareKeyFns[HASH_RAW] = hs_CompareKey_Raw;
	g_CompareKeyFns[HASH_FILENAME] = hs_CompareKey_Filename;

	return (HHASHTABLE)pTable;
}


void hs_DestroyHashTable(HHASHTABLE hTable)
{
	HashTable_t *pTable;
	HashElement *pElement;
	DLink *pCur, *pNext;
	DDWORD i;

	if(!hTable)
		return;
	
	pTable = (HashTable_t*)hTable;

	// Free all the elements.
	for(i=0; i < pTable->m_MapSize; i++)
	{
		pCur = pTable->m_Map[i].m_Elements.m_pNext;
		while(pCur != &pTable->m_Map[i].m_Elements)
		{
			pNext = pCur->m_pNext;
			pElement = ( HashElement * )pCur->m_pData;

			if( pTable->m_HashType == HASH_2BYTENUMBER )
			{
				g_HashElementBank.Free( pElement );
			}
			else
			{
				dfree(pElement);
			}

			pCur = pNext;
		}
	}

	// Free the table.
	dfree(pTable);
}


DDWORD hs_GetNumCollisions(HHASHTABLE hTable)
{
	if(!hTable)
		return 0;

	return ((HashTable_t*)hTable)->m_nCollisions;
}


HHASHELEMENT hs_AddElement(HHASHTABLE hTable, void *pKey, DDWORD keyLen)
{
	HashTable_t *pTable;
	DDWORD mapEl;
	HashElement *pElement;
	MapEntry_t *pMapEntry;

	if(!hTable)
		return 0;

	pTable = (HashTable_t*)hTable;
	mapEl = hs_GetMapEntryIndex(pTable, pKey, keyLen);
	pMapEntry = &pTable->m_Map[mapEl];

	if( pTable->m_HashType == HASH_2BYTENUMBER )
	{
		pElement = g_HashElementBank.Allocate( );
	}
	else
	{
		pElement = (HashElement*)dalloc(sizeof(HashElement) + (((int)keyLen)-2));
	}
	pElement->m_KeySize = (unsigned short)keyLen;
	memcpy(pElement->m_Key, pKey, keyLen);
	pElement->m_pUser = 0;
	pElement->m_pMapEntry = pMapEntry;
	pElement->m_Link.m_pData = pElement;

	dl_Insert(&pMapEntry->m_Elements, &pElement->m_Link);
	++pMapEntry->m_nElements;
	
	if(pMapEntry->m_nElements > 1)
	{
		++pTable->m_nCollisions;
	}

	return (HHASHELEMENT)pElement;
}


void hs_RemoveElement(HHASHTABLE hTable, HHASHELEMENT hElement)
{
	HashElement *pElement;
	HashTable_t *pTable;

	if(!hTable)
		return;
	if(!hElement)
		return;

	pTable = (HashTable_t*)hTable;

	pElement = (HashElement*)hElement;
	pElement->m_pMapEntry->m_nElements--;
	dl_Remove(&pElement->m_Link);
	if( pTable->m_HashType == HASH_2BYTENUMBER )
	{
		g_HashElementBank.Free( pElement );
	}
	else
	{
		dfree(pElement);
	}
}


HHASHELEMENT hs_FindElement(HHASHTABLE hTable, void *pKey, DDWORD keyLen)
{
	HashTable_t *pTable;
	DDWORD mapEl;
	MapEntry_t *pMapEntry;
	HashElement *pElement;
	DLink *pCur;

	if(!hTable)
		return 0;

	pTable = (HashTable_t*)hTable;
	
	mapEl = hs_GetMapEntryIndex(pTable, pKey, keyLen);
	pMapEntry = &pTable->m_Map[mapEl];

	pCur = pMapEntry->m_Elements.m_pNext;
	while(pCur != &pMapEntry->m_Elements)
	{
		pElement = (HashElement*)pCur->m_pData;

		if(pElement->m_KeySize == keyLen)
		{
			if(hs_CompareKeys(pTable, (char*)pElement->m_Key, (char*)pKey, keyLen))
				return (HHASHELEMENT)pElement;
		}

		pCur = pCur->m_pNext;
	}

	return 0;
}


HHASHELEMENT hs_FindNextElement(HHASHTABLE hTable, HHASHELEMENT hInElement, void *pKey, DDWORD keyLen)
{
	HashTable_t *pTable;
	MapEntry_t *pMapEntry;
	HashElement *pElement, *pInElement;
	DLink *pCur;

	if(!hTable || !hInElement)
		return 0;

	pInElement = (HashElement*)hInElement;
	pTable = (HashTable_t*)hTable;
	pMapEntry = pInElement->m_pMapEntry;

	pCur = pInElement->m_Link.m_pNext;
	while(pCur != &pMapEntry->m_Elements)
	{
		pElement = (HashElement*)pCur->m_pData;

		if(pElement->m_KeySize == keyLen)
		{
			if(hs_CompareKeys(pTable, (char*)pElement->m_Key, (char*)pKey, keyLen))
				return (HHASHELEMENT)pElement;
		}

		pCur = pCur->m_pNext;
	}

	return 0;
}


void* hs_GetElementKey(HHASHELEMENT hElement, DDWORD *pKeyLen)
{
	if(!hElement)
		return 0;

	if(pKeyLen)
		*pKeyLen = ((HashElement*)hElement)->m_KeySize;

	return ((HashElement*)hElement)->m_Key;
}


void* hs_GetElementUserData(HHASHELEMENT hElement)
{
	if(!hElement)
		return 0;

	return ((HashElement*)hElement)->m_pUser;
}


void hs_SetElementUserData(HHASHELEMENT hElement, void *pUser)
{
	if(!hElement)
		return;

	((HashElement*)hElement)->m_pUser = pUser;
}


HHASHITERATOR hs_GetFirstElement(HHASHTABLE hTable)
{
	DLink *pIterator;
	HashTable_t *pTable;

	if(!hTable)
		return 0;

	pTable = (HashTable_t*)hTable;
	pIterator = &pTable->m_Map[0].m_Elements;
	return (HHASHITERATOR)hs_SeekToNext(&pTable->m_Map[0], pIterator);
}


HHASHELEMENT hs_GetNextElement(HHASHITERATOR *pIterator)
{
	DLink *pRet;

	if(!pIterator || !*pIterator)
		return 0;

	pRet = (DLink*)(*pIterator);
	
	*pIterator = (HHASHITERATOR)hs_SeekToNext(((HashElement*)pRet)->m_pMapEntry, pRet);
	return (HHASHELEMENT)pRet->m_pData;
}



