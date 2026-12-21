// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (tools/shared/engine/3d_ops.h). See docs/licensing.md.
#ifndef R_TL_VERTEX_H
#define R_TL_VERTEX_H

#include "r_common.h"
#include "d3d_clip_state.h"

// The LT1 0x20-byte transformed vertex. Jupiter's 3d_ops.h supplies the
// structure ancestry, and Shogo Mac shows the texture-coordinate accessors.

struct TLRGB    { uint8 b; uint8 g; uint8 r; uint8 a; };

struct RGBColor {
	union {
		TLRGB rgb;
		uint32 color; }; };

class TLVertex
{
	public:

		// Johnson Engine Tools/shared/engine/3d_ops.h accessor with the LT1 typed clip buffer.
		static TLVertex *GetClipVerts()
		{
			return g_pClipVerts;
		}

		// OURS: callback ABI declarations from B2 callers; original method spelling is unknown.
		void OURS_CopyUVFromPair(float *pUV);
		void __fastcall OURS_CopyUVFromVertex(TLVertex *pSrc, void *pUnused);

			static void ClipExtra(TLVertex *pPrev, TLVertex *pCur, TLVertex *pOut, float t)
			{
				pOut->tu = pPrev->tu + t * (pCur->tu - pPrev->tu);
				pOut->tv = pPrev->tv + t * (pCur->tv - pPrev->tv);
				pOut->rgb.r = (uint8)RoundFloatToInt(pPrev->rgb.r + t * (pCur->rgb.r - pPrev->rgb.r));  
				pOut->rgb.g = (uint8)RoundFloatToInt(pPrev->rgb.g + t * (pCur->rgb.g - pPrev->rgb.g));  
				pOut->rgb.b = (uint8)RoundFloatToInt(pPrev->rgb.b + t * (pCur->rgb.b - pPrev->rgb.b)); 
				pOut->rgb.a = (uint8)RoundFloatToInt(pPrev->rgb.a + t * (pCur->rgb.a - pPrev->rgb.a)); 
			}

		DVector m_Vec;
		float rhw;

		union
		{
			TLRGB rgb;
			uint32 color;
		};

		RGBColor specular;

		#include "vertextcoord.h"

		float tu, tv;
};

#endif
