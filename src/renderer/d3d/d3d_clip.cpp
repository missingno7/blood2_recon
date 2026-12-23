// r_ProjectWithBias2 (d3d.ren 2.1 0x50f0; the name is Shogo's template instance): project a point, taking depth and rhw
// from a copy pushed along z by fBias. The fourth argument (TCoord_NoTranslate*) is not read. For the software SDK the
// file also emits the six plain TLVertex clippers of d3d_clipper.h (SDK 0x97b0..0xa861; 2.1 0x40a0..0x50d9).
#include "r_common.h"
#include "ours_lt1_view_params.h"
#include "basetypes_de.h"
#include "3d_ops.h"

// SDK 24.2a retains the plain clippers here. Retail uses the native DoClip instances in drawmodel.cpp.
#ifdef D3D_SDK242
#define D3D_CLIPPER_OUT_OF_LINE
#include "d3d_clipper.h"
#endif

#include "matrix_ops.h"


class TCoord_NoTranslate;

void r_ProjectWithBias2(TLVertex *pDest, DVector *pSrc, float fBias, TCoord_NoTranslate *pTCoords)
{
    DMatrix *pMatrix = &g_ViewParams.m_DeviceTimesProjection;
    float zBiased = pSrc->z + fBias;
    float wBiased = 1.0f / (pMatrix->m[3][0] * pSrc->x + pMatrix->m[3][1] * pSrc->y + pMatrix->m[3][2] * zBiased + pMatrix->m[3][3]);
    float w = 1.0f / (pMatrix->m[3][0] * pSrc->x + pMatrix->m[3][1] * pSrc->y + pMatrix->m[3][2] * pSrc->z + pMatrix->m[3][3]);
    DVector vProjected(
        (pMatrix->m[0][0] * pSrc->x + pMatrix->m[0][1] * pSrc->y + pMatrix->m[0][2] * pSrc->z + pMatrix->m[0][3]) * w,
        (pMatrix->m[1][0] * pSrc->x + pMatrix->m[1][1] * pSrc->y + pMatrix->m[1][2] * pSrc->z + pMatrix->m[1][3]) * w,
        (pMatrix->m[2][0] * pSrc->x + pMatrix->m[2][1] * pSrc->y + pMatrix->m[2][2] * zBiased + pMatrix->m[2][3]) * wBiased);
    pDest->m_Vec.z = vProjected.z;
    pDest->rhw = wBiased;
    pDest->m_Vec.x = vProjected.x;
    pDest->m_Vec.y = vProjected.y;
}
