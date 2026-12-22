// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (tools/shared/engine/3d_ops.h). See docs/licensing.md.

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

#include "r_common.h"
#include "r_tl_vertex.h"

// STRUCTURES

// Our internal structure for a D3DTLVERTEX which makes it easier to
// access the color values.

// Asm version of this useful routine (Johnson Engine tools/shared/engine/3d_ops.h, unchanged). Its repne stosd (F2 AB) is
// in all four renderers: the node visibility fill of the model body and the software Z clears.
static inline void DWordClear(void *pDest, uint32 val, int nBlocks)
{
	__asm
	{
		mov ecx, nBlocks
		mov edi, pDest
		mov eax, val
		repnz stosd
	}
}

extern const float g_OURS_CameraReciprocal;
extern const float g_OURS_CameraHalf;
extern const float g_OURS_CameraHalfPi;

#endif



