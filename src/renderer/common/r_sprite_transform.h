#ifndef R_SPRITE_TRANSFORM_H
#define R_SPRITE_TRANSFORM_H

#include "r_common.h"
#include "r_tl_vertex.h"
#include "3d_ops.h"

// Shogo Mac names r_TransformPoints<TLVertex> (0x155c0).
// Retail D3D shares the polygrid copy at 0x2cbd0. Software and SDK units use separate copies.
inline void r_TransformPoints(TLVertex *pVerts, int nVerts, DMatrix *pMat)
{
	while(nVerts)
	{
		MatVMul_InPlace_H(pMat, &pVerts->m_Vec);
		--nVerts;
		++pVerts;
	}
}

#endif
