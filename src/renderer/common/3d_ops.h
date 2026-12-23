// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (tools/shared/engine/3d_ops.h). See docs/licensing.md.

// This module defines lots of the main 3d operations like transformation,
// clipping, projection, rejection tests, etc..

#ifndef __3D_OPS_H__
#define __3D_OPS_H__

// Blood II renderer vertex types. Shogo Mac names TLVertex::SetTCoords, SetTCoordsRaw, TU, and TV.

// The formats for the vertices.
#define BASE_TLVERTEX_FORMAT (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR)
#define TLVERTEX_FORMAT (BASE_TLVERTEX_FORMAT | D3DFVF_TEX1)
#define LMVERTEX_FORMAT (BASE_TLVERTEX_FORMAT | D3DFVF_TEX2)

#include "r_common.h"
#include "r_tl_vertex.h"

// The view frustum planes; the clip masks hold one bit per plane.
#define CPLANE_NEAR_INDEX		0
#define CPLANE_FAR_INDEX		1
#define CPLANE_LEFT_INDEX		2
#define CPLANE_TOP_INDEX		3
#define CPLANE_RIGHT_INDEX		4
#define CPLANE_BOTTOM_INDEX		5

// STRUCTURES

// Our internal structure for a D3DTLVERTEX which makes it easier to
// access the color values.

// Shared DWORD fill, unchanged from the Johnson Engine (Sudden Attack) Tools/shared/engine/3d_ops.h,
// used for model visibility and software depth clears.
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

#endif



