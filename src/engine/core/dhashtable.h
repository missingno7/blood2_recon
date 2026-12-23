// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (Jupiter/Tools/shared/engine/dhashtable.h). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// Hash table declarations. Original header name unknown.
// Server.dll hs_CreateHashTable (0x8976) uses the four hash types below.

#ifndef __DHASHTABLE_H__
#define __DHASHTABLE_H__

	// Hash types.
	#define HASH_2BYTENUMBER	0	// Treats keys as 2 byte numbers.
	#define HASH_STRING_NOCASE	1	// Treats keys as case-insensitive strings.
	#define HASH_RAW			2	// Keys are raw data (like case-sensitive strings).
	#define HASH_FILENAME		3	// Keys are case-insensitive and / maps to \.
	#define NUM_HASH_TYPES		4

	// Handle types.
	typedef struct __HHASHTABLE {int __nothing;} *HHASHTABLE;
	typedef struct __HHASHELEMENT {int __nothing;} *HHASHELEMENT;
	typedef struct __HHASHITERATOR {int __nothing;} *HHASHITERATOR;

HHASHTABLE      hs_CreateHashTable(DDWORD mapSize, int hashType);
	void hs_DestroyHashTable(HHASHTABLE hTable);

DDWORD          hs_GetNumCollisions(HHASHTABLE hTable);

HHASHELEMENT    hs_AddElement(HHASHTABLE hTable, void *pKey, DDWORD keyLen);
	void hs_RemoveElement(HHASHTABLE hTable, HHASHELEMENT hElement);
	
HHASHELEMENT    hs_FindElement(HHASHTABLE hTable, void *pKey, DDWORD keyLen);
HHASHELEMENT    hs_FindNextElement(HHASHTABLE hTable, HHASHELEMENT hInElement, void *pKey, DDWORD keyLen);

void*           hs_GetElementKey(HHASHELEMENT hElement, DDWORD *pKeyLen);

	void* hs_GetElementUserData(HHASHELEMENT hElement);
	void hs_SetElementUserData(HHASHELEMENT hElement, void *pUser);

	// hIterator = hs_GetFirstElement(hTable);
// while(hIterator) { hElement = hs_GetNextElement(&hIterator); ... }
	HHASHITERATOR hs_GetFirstElement(HHASHTABLE hTable);
	HHASHELEMENT hs_GetNextElement(HHASHITERATOR *pIterator);

#endif  // __DHASHTABLE_H__
