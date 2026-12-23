// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/kernel/toport/src/stringmgr.h). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// HSTRING management and module string formatting. Original header name unknown.
// str_GetString appears in Shogo 2.2 debug and has no Blood II 2.1 body.

#ifndef __STRINGMGR_H__
#define __STRINGMGR_H__

    class __HBINDMODULE;

	typedef void (*StringShowFn)(char *pData, void *pUser);

	void str_Init();
	void str_Term();
	void str_ShowAllStringsAllocated(StringShowFn fn, void *pUser);

// bufferLen is set to the number of bytes in the string (see str_FormatString).
// The returned buffer must be freed with str_FreeStringBuffer.
	uint8* str_FormatString(__HBINDMODULE *hModule, int stringCode, va_list *marker, int *bufferLen);
	void str_FreeStringBuffer(uint8 *pBuffer);

BOOL    str_GetString(__HBINDMODULE *hModule, int stringCode, uint8 *pBuffer, int bufferLen, int *pBufferLen);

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
