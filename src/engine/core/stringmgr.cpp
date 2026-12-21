// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/kernel/toport/src/stringmgr.cpp). See docs/licensing.md.
// Notice of the original file: lithtech (c) 1999
// stringmgr.cpp -- engine string manager: reference-counted HSTRINGs and strings formatted from a
// bound module's string table.
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: C:\proj\DE\win\stringmgr.cpp (path from the ASSERTs of the Shogo 2.2 debug server.dll,
//   whose stringmgr functions sit at 0x626e0..0x62c00 in the same order as below).
// Seeds: Jupiter runtime/kernel/toport/src/stringmgr.cpp (later generation) --
//   names, StringWrapper layout, statement structure of the HSTRING functions; the Shogo 2.2 debug
//   build (1999-01) -- the LT1 str_FormatString (LoadString + FormatMessage, 5000-byte buffer,
//   bytes = n*3+1) and the str_CalcSize/AllocateStringWrapper helpers and the use of the <tchar.h>
//   MBCS wrappers (_tcsinc/_tcscmp/_tcsicmp are emitted out of line there, calling _mbsinc/_mbscmp/
//   _mbsicmp). Back-evolution to 2.1: the NULL checks of the Jupiter form are present in Blood II
//   2.1 (CreateString/CreateStringAnsi/CopyString/Compare*/GetStringBytes), not yet in the Shogo
//   debug build (which ASSERTs instead).
//   str_GetString and str_GetNumStringCharacters exist in the debug build but are not linked into
//   2.1 (unreferenced; /O1 implies /Gy, link /OPT:REF).
// Ours: comments, local variable names, g_bDebugStrings (Jupiter name of the global at 0x4eea0),
//   the declaration order of the statics.

#include "bdefs.h"
#include <tchar.h>
#include "glink.h"              // released Blood II Misc/glink.h (StdLith)
#include "bindmgr.h"
#include "winbind.h"
#include "stringmgr.h"


// StringWrapper: sizeof 0x18; offsets verified by str_CreateString (malloc(nBytes + 0x17),
//   m_RefCount +0xC, m_StringLen +0x10, m_DataLen +0x12, m_Bytes +0x14, m_GLink.m_pData +8).
struct StringWrapper
{
	GLink m_GLink;
	int m_RefCount;
    D_WORD  m_StringLen;    // Number of characters in the string.
    D_WORD  m_DataLen;      // Length of m_Bytes, including the null terminator.
	uint8 m_Bytes[1];
};


extern int32 g_bDebugStrings;   // name and type: Jupiter; compared as a dword

static GLink g_StringHead;      // All the strings.
static int g_StringMgrInitCount=0;

// Used for "" strings so we don't allocate lots of extra memory.
static StringWrapper g_ZeroLengthStringWrapper =
{
	NULL, NULL, NULL,
	0, 0, 0, 0
};


void str_Init()
{
	if(g_StringMgrInitCount == 0)
	{
		gn_TieOff(&g_StringHead);
	}

	++g_StringMgrInitCount;
}


void str_Term()
{
	GLink *pCur, *pNext;

	--g_StringMgrInitCount;
	if(g_StringMgrInitCount == 0)
	{
		// Free all the allocated strings.
		pCur = g_StringHead.m_pNext;
		while(pCur != &g_StringHead)
		{
			pNext = pCur->m_pNext;
			free(pCur->m_pData);
			pCur = pNext;
		}

		gn_TieOff(&g_StringHead);
	}
}


void str_ShowAllStringsAllocated(StringShowFn fn, void *pUser)
{
	GLink *pCur;
	StringWrapper *pString;

	pCur = g_StringHead.m_pNext;
	while(pCur != &g_StringHead)
	{
		pString = (StringWrapper*)pCur->m_pData;
		fn((char*)pString->m_Bytes, pUser);

		pCur = pCur->m_pNext;
	}
}


uint8* str_FormatString(CBindModuleType *hModule, int stringCode, va_list *marker, int *bufferLen)
{
	WinBind *pBind = (WinBind*)hModule;
    char tempBuffer[5000];
    uint32 nBytes;
    uint8 *pRet;

	*bufferLen = 0;

    nBytes = LoadString(pBind->m_hInstance, stringCode, tempBuffer, sizeof(tempBuffer));
    if(nBytes == 0)
    {
        if(g_bDebugStrings)
            dsi_PrintToConsole("Couldn't get string %d", stringCode);

        return NULL;
	}

    nBytes = FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER|FORMAT_MESSAGE_FROM_STRING,
        tempBuffer, 0, 0, (char*)&pRet, 1, marker);
    if(nBytes == 0)
    {
        if(g_bDebugStrings)
            dsi_PrintToConsole("FormatMessage error on string %d", stringCode);

        return NULL;
    }

    // FormatMessage doesn't define its return value very well, so allow for
    // multi-byte characters.
    nBytes += nBytes*2 + 1;
    *bufferLen = (int)nBytes;
    return pRet;
}


void str_FreeStringBuffer(uint8 *pBuffer)
{
    if(pBuffer)
        LocalFree(pBuffer);
}


BOOL str_GetString(CBindModuleType *hModule, int stringCode,
	uint8 *pBuffer, int bufferLen, int *pBufferLen)
{
	WinBind *pBind = (WinBind*)hModule;
	uint32 nBytes;

    nBytes = LoadString(pBind->m_hInstance, stringCode, (char*)pBuffer, bufferLen);
	if(nBytes == 0)
	{
		if(g_bDebugStrings)
            dsi_PrintToConsole("Couldn't get string %d", stringCode);

		return FALSE;
	}
	else
	{
		nBytes += nBytes*2 + 1;
		*pBufferLen = (int)nBytes;
		return TRUE;
	}
}


static inline StringWrapper* AllocateStringWrapper(int nStringBytes)
{
    return (StringWrapper*)malloc(sizeof(StringWrapper) + (nStringBytes-1));
}

static inline void FreeStringWrapper(StringWrapper *pString)
{
    free(pString);
}


static inline void str_CalcSize(uint8 *pString, int *pNumBytes, int *pNumChars)
{
    char *pCur;

    *pNumChars = 0;
    pCur = (char*)pString;
    while(*pCur)
    {
        ++(*pNumChars);
        pCur = _tcsinc(pCur);
    }

    *pNumBytes = (pCur - (char*)pString) + 1;
}


HSTRING str_CreateString(uint8 *pBuffer)
{
	StringWrapper *pString;
	int nBytes, nChars;

    if(!pBuffer)
        return (HSTRING)NULL;

    if(pBuffer[0] == 0)
	{
		return (HSTRING)&g_ZeroLengthStringWrapper;
	}

	str_CalcSize(pBuffer, &nBytes, &nChars);
	pString = AllocateStringWrapper(nBytes);

	pString->m_RefCount = 1;
	pString->m_StringLen = nChars;
	pString->m_DataLen = nBytes;
	memcpy(pString->m_Bytes, pBuffer, nBytes);

	pString->m_GLink.m_pData = pString;
	gn_Insert(&g_StringHead, &pString->m_GLink);
	return (HSTRING)pString;
}


HSTRING str_CreateStringAnsi(char *pStringData)
{
	StringWrapper *pString;
	int nBytes, nChars;

    if(!pStringData)
        return (HSTRING)NULL;

	if(pStringData[0] == 0)
	{
		return (HSTRING)&g_ZeroLengthStringWrapper;
	}

	nChars = strlen(pStringData);
	nBytes = nChars+1;

	pString = AllocateStringWrapper(nBytes);

	pString->m_RefCount = 1;
	pString->m_StringLen = nChars;
	pString->m_DataLen = nBytes;
	strcpy((char*)pString->m_Bytes, pStringData);

	pString->m_GLink.m_pData = pString;
	gn_Insert(&g_StringHead, &pString->m_GLink);
	return (HSTRING)pString;
}


HSTRING str_CopyString(HSTRING hString)
{
	StringWrapper *pString = (StringWrapper*)hString;

    if(!pString)
        return (HSTRING)NULL;

	++pString->m_RefCount;
	return hString;
}


void str_FreeString(HSTRING hString)
{
	StringWrapper *pString = (StringWrapper*)hString;

	// Don't free this one!
	if(pString == &g_ZeroLengthStringWrapper)
		return;

    if(!pString)
		return;

	--pString->m_RefCount;
	if(pString->m_RefCount == 0)
	{
		gn_Remove(&pString->m_GLink);
		FreeStringWrapper(pString);
	}
}


BOOL str_CompareStrings(HSTRING hString1, HSTRING hString2)
{
	StringWrapper *pString1 = (StringWrapper*)hString1;
	StringWrapper *pString2 = (StringWrapper*)hString2;

    if(!pString1 || !pString2)
		return FALSE;

    return _tcscmp((char*)pString1->m_Bytes, (char*)pString2->m_Bytes) == 0;
}


BOOL str_CompareStringsUpper(HSTRING hString1, HSTRING hString2)
{
	StringWrapper *pString1 = (StringWrapper*)hString1;
	StringWrapper *pString2 = (StringWrapper*)hString2;

    if(!pString1 || !pString2)
		return FALSE;

    return _tcsicmp((char*)pString1->m_Bytes, (char*)pString2->m_Bytes) == 0;
}


char* str_GetStringData(HSTRING hString)
{
	StringWrapper *pString = (StringWrapper*)hString;

    if(!pString)
		return NULL;

	return (char*)pString->m_Bytes;
}


int str_GetNumStringCharacters(HSTRING hString)
{
	StringWrapper *pString = (StringWrapper*)hString;

    if(!pString)
		return 0;

	return pString->m_StringLen;
}


uint8* str_GetStringBytes(HSTRING hString, int *pNumBytes)
{
	StringWrapper *pString = (StringWrapper*)hString;

    if(!pString)
	{
        if(pNumBytes)
			*pNumBytes = 0;
		return NULL;
	}

	if(pNumBytes)
		*pNumBytes = pString->m_DataLen;

	return (uint8*)pString->m_Bytes;
}
