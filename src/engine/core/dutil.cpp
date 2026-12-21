// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/kernel/toport/src/dutil.cpp). See docs/licensing.md.
// dutil.cpp -- engine string helpers (du_*).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (proposed, Jupiter legacy seed pass docs/seed_pass/jupiter_legacy.md): Jupiter
//   runtime/kernel/toport/src/dutil.cpp -- the port-template copy keeps the older text (while(1) loop,
//   __D_UTIL_H__ guard of the LT1 'd_util' name) of the live runtime/kernel/src/sys/win/dutil.cpp.
// Placement: Blood II 2.1 Client.exe du_UpperStrcmp 0x22a50 (name: atlas/Shogo symbol), between dtxmgr.cpp
//   (dtx_Create 0x22680) and the next TU in link order; du_strupr is not linked (/Gy, unreferenced).
//   Server.dll has no dutil.cpp (its identical 65-byte bodies 0x4125 / 0xae5d are other TUs' copies).
// Ours: these comments.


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



