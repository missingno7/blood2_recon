
// This module defines lots of the main 3d operations like transformation,
// clipping, projection, rejection tests, etc..

#ifndef __3D_OPS_H__
#define __3D_OPS_H__

// Blood II reconstruction: LT1 (2.0/2.1 d3d.ren) form of the Jupiter tools/shared/engine 3d_ops.h vertex types.
// TLVertex includes the texture-coordinate accessors (vertextcoord.h) as the Jupiter tools/shared/engine 3d_ops.h does;
// the Shogo Mac renderer shows the members TLVertex::SetTCoords, SetTCoordsRaw, TU and TV out of line.

// The formats for the vertices.
#define BASE_TLVERTEX_FORMAT (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR)
#define TLVERTEX_FORMAT (BASE_TLVERTEX_FORMAT | D3DFVF_TEX1)
#define LMVERTEX_FORMAT (BASE_TLVERTEX_FORMAT | D3DFVF_TEX2)

// STRUCTURES
struct TLRGB    { uint8 b; uint8 g; uint8 r; uint8 a; };
struct RGBColor {
	union {
		TLRGB rgb;
		uint32 color; }; };

// Our internal structure for a D3DTLVERTEX which makes it easier to
// access the color values.
class TLVertex
{
	public:

		// Johnson Engine Tools/shared/engine/3d_ops.h accessor with the LT1 typed clip buffer.
		static TLVertex *GetClipVerts()
		{
			extern TLVertex *g_pClipVerts;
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



