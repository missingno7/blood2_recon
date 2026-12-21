// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/kernel/toport/src/stringmgr.h). See docs/licensing.md.
// stringmgr.h -- engine string manager (HSTRING objects, formatted strings from bound modules).
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Seed: LithTech Jupiter runtime/kernel/toport/src/stringmgr.h (later generation)
//   -- function names and parameter lists. Back-evolved to the LT1 form: no IStringMgr interface, no
//   string lookup table (StringTableInit/Term/Lookup), str_GetString present
//   (Shogo 2.2 debug server.dll) but not linked into Blood II 2.1 (unreferenced, /OPT:REF).
// Ours: file layout, comments, the exact header location (stringmgr.cpp is C:\proj\DE\win\).

#ifndef __STRINGMGR_H__
#define __STRINGMGR_H__

    class CBindModuleType;

	typedef void (*StringShowFn)(char *pData, void *pUser);

	void str_Init();
	void str_Term();
	void str_ShowAllStringsAllocated(StringShowFn fn, void *pUser);

// bufferLen is set to the number of bytes in the string (see str_FormatString).
// The returned buffer must be freed with str_FreeStringBuffer.
	uint8* str_FormatString(CBindModuleType *hModule, int stringCode, va_list *marker, int *bufferLen);
	void str_FreeStringBuffer(uint8 *pBuffer);

BOOL    str_GetString(CBindModuleType *hModule, int stringCode, uint8 *pBuffer, int bufferLen, int *pBufferLen);

	HSTRING str_CreateString(uint8 *pBuffer);
	HSTRING str_CreateStringAnsi(char *pString);
	HSTRING str_CopyString(HSTRING hString);
	void str_FreeString(HSTRING hString);
BOOL    str_CompareStrings(HSTRING hString1, HSTRING hString2);
BOOL    str_CompareStringsUpper(HSTRING hString1, HSTRING hString2);
	char* str_GetStringData(HSTRING hString);
	int str_GetNumStringCharacters(HSTRING hString);
	uint8* str_GetStringBytes(HSTRING hString, int *pNumBytes);

#endif  // __STRINGMGR_H__
