// Blood II reconstruction -- LT1 renderers, model drawing unit (partial): the per-vertex projection of model vertices
// into TLVertex (plain and with the "ModelWarble" scale) and the warble index reset. d3d.ren 2.1 0x10c50 / 0x10cd0 /
// 0x10d10 (ICL 3.0 -O2 -Qip), soft.ren 2.1 0xf190 / 0xf210 / 0xf230 (-O2 -Qip -Qrcd: the (int) conversion without the
// truncating control word); no matching copies in the SDK 24.2a builds.
// OURS (own file of the seeded unit renderer_jupiter, for its TLVertex): the projection is the released AppHeaders
// MatVMul_H (matrix_ops.h) storing its 1/w into rhw; the warble scale is a 32-entry wave table walked one step per vertex
// (VEC_MULSCALAR of the AppHeaders). __fastcall as in the binaries (vertex in ecx, output in edx). The AVP2 seed
// setupmodel.cpp FUN_1000ddc5 is the same projection (NEAR_CODEGEN_ONLY). Names and globals ours; the rest of the
// soft.ren unit is not reconstructed yet. This file builds soft.ren only: the d3d.ren copies belong to the model unit
// 0x10630..0x12c01 and are compiled there (recon/renderer/d3d/d3d_model_core.cpp).
#include "r_slots.h"
#include "3d_ops.h"

extern DDWORD	g_WarbleIndex;			// d3d.ren 0x10052420, soft.ren 0x1003d000
extern float	g_WarbleScale;			// d3d.ren 0x10052424
extern float	g_WarbleStart;			// d3d.ren 0x10052428, soft.ren 0x1003d008
extern float	g_WarbleTable1[32];		// d3d.ren 0x1005242c
extern float	g_WarbleTable2[32];		// d3d.ren 0x100524ac

void __fastcall d3d_TransformModelVert(DVector *pSrc, TLVertex *pDest, DMatrix *pMat)
{
	pDest->rhw = MatVMul_H(&pDest->m_Vec, pMat, pSrc);
}

void d3d_ResetModelWarble()
{
	g_WarbleIndex = (int)g_WarbleStart;
}

void __fastcall d3d_TransformModelVertWarble(DVector *pSrc, TLVertex *pDest, DMatrix *pMat)
{
	float scale;
	DVector vScaled;

	scale = g_WarbleTable1[g_WarbleIndex & 31] * g_WarbleScale + g_WarbleTable2[g_WarbleIndex & 31];
	g_WarbleIndex++;
	VEC_MULSCALAR(vScaled, *pSrc, scale);
	pDest->rhw = MatVMul_H(&pDest->m_Vec, pMat, &vScaled);
}
