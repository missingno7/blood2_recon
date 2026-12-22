#ifndef R_SPRITE_TRANSFORM_H
#define R_SPRITE_TRANSFORM_H

#include "r_common.h"
#include "r_tl_vertex.h"
#include "3d_ops.h"

// r_TransformPoints<TLVertex> in the Shogo Mac renderer (155c0). The polygrid and sprite units share it.
// Both software builds and SDK d3d.ren compile a copy in each unit: soft.ren 0x1ae20 reads its 1.0 from 0x6418c,
// between d3d_SetupTransformation (0x64188) and the clippers in the polygrid pool. In d3d.ren 2.1 the polygrid unit
// defines it (0x2cbd0, 1.0 at 0x58ec0) and the sprite unit only calls it.
#if defined(RENDERER_SOFT) || defined(D3D_SDK242)
inline void r_TransformPoints(TLVertex *pVerts, int nVerts, DMatrix *pMat)
{
	while(nVerts)
	{
		MatVMul_InPlace_H(pMat, &pVerts->m_Vec);
		--nVerts;
		++pVerts;
	}
}
#else
void r_TransformPoints(TLVertex *pVerts, int nVerts, DMatrix *pMat);
#endif

#endif
