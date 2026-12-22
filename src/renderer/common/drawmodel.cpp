// Project model vertices into TLVertex, optionally scaling them by the 32-entry ModelWarble wave.
// The projection uses released AppHeaders MatVMul_H and the Jupiter-derived TLVertex. The AVP2 setupmodel.cpp has the same projection.
// Software renderer copies live here. The Direct3D copies are in d3d_model_core.cpp.
#include "r_slots.h"
#include "r_model.h"
#include "3d_ops.h"


void __fastcall TransformNormal(DVector *pSrc, TLVertex *pDest, DMatrix *pMat)
{
	pDest->rhw = MatVMul_H(&pDest->m_Vec, pMat, pSrc);
}

void TransformStartWarble()
{
	g_TempWarbleOffset = (int)g_ModelWarbleOffset;
}

void __fastcall TransformWarble(DVector *pSrc, TLVertex *pDest, DMatrix *pMat)
{
	float scale;
	DVector vScaled;

	scale = g_ModelWarbleTableDiff[g_TempWarbleOffset & 31] * g_ModelWarbleBetween + g_ModelWarbleTable[g_TempWarbleOffset & 31];
	g_TempWarbleOffset++;
	VEC_MULSCALAR(vScaled, *pSrc, scale);
	pDest->rhw = MatVMul_H(&pDest->m_Vec, pMat, &vScaled);
}
