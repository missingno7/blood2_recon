// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (tools/shared/engine/parse_world_info.cpp). See docs/licensing.md.
// parse_world_info.cpp -- world info string parsing: the "AmbientLight r g b" key.
// Blood II 2.1 Server.dll 0x1b322 (the whole TU; link order PacketCompress.cpp < parse_world_info.cpp <
// ratetracker.cpp < s_client.cpp).
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/parse_world_info): Jupiter tools/shared/engine/parse_world_info.cpp (the
//   LT1-era tools snapshot, docs/seed_pass/jupiter_legacy.md); same function in AVP2-Reconstructed
//   src/shared/parse_world_info.cpp. Name ParseAmbientLight: Jupiter / AVP2 (the image has no symbol).
// LT1 vs the seed: DBOOL / DVector (released basedefs_de.h ConParse, AppHeaders DVector.h VEC_INIT /
//   VEC_CLAMP); BOOL (int) result (push 1 / pop eax); no ParseLightTableRes in this TU (the
//   function after it is ratetracker.cpp's).
// Ours: the edits and comments.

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
