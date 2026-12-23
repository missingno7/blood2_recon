// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (tools/shared/engine/parse_world_info.cpp). See docs/licensing.md.
// Parses AmbientLight from the world info string. Server.dll 0x1b322.
// Original file name unknown. Jupiter and AVP2-Reconstructed use parse_world_info.cpp.
// Reconstructed source, not original Monolith source.

#include "bdefs.h"
#include <stdlib.h>


BOOL ParseAmbientLight(char *pStr, DVector *pAmbient)
{
	ConParse parse;


	parse.Init(pStr);
	VEC_INIT(*pAmbient);

	if(parse.ParseFind("AmbientLight", FALSE, 4))
	{
		// <AmbientLight> <r> <g> <b>
		// colors are 0-255
		pAmbient->x = (float)atof(parse.m_Args[1]);
		pAmbient->y = (float)atof(parse.m_Args[2]);
		pAmbient->z = (float)atof(parse.m_Args[3]);
		VEC_CLAMP(*pAmbient, 0.0f, 255.0f);
		return TRUE;
	}
	
	return FALSE;
}
