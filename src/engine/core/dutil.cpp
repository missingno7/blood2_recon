// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/kernel/toport/src/dutil.cpp). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// Engine string helpers. Original file name unknown.
// Shogo symbols name du_UpperStrcmp (Client.exe 0x22a50).


#include "dutil.h"

// Let's combine some of these types of things a bit better // MJS

void du_strupr(char *pStr)
{
	while(*pStr != 0)
	{
		*pStr = du_Toupper(*pStr);
		++pStr;
	}
}


int du_UpperStrcmp(const char *pStr1, const char *pStr2)
{
	while(1)
	{
		if(du_Toupper(*pStr1) != du_Toupper(*pStr2))
			return 0;
		
		if(*pStr1 == 0)
			return 1;

		++pStr1;
		++pStr2;
	}

	return 0;
}



