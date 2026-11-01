// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: clipping/model draw unit (name uncertain); Jupiter seed headers, licence unclear.
// 0x50f0: genuine name r_ProjectWithBias2 (Shogo Mac SW-Renderer symbol r_ProjectWithBias2<TLVertex,TCoord_NoTranslate>
// (TLVertex*, _CVector<float>*, float, TCoord_NoTranslate*); ICL 3.0 decorates a function-template instance like a
// plain function, so the B2 symbol is the same). OURS: written as a plain function; the body is from the d3d.ren 2.1
// instructions. B2 callers pass the fourth formal as 0 and TCoord_NoTranslate does nothing, so the body never reads it.
// The UV/specular callbacks (0x51d0/0x51f0/0x5200) and the colour shift (0x5210) moved to the model-draw unit
// d3d_model_draw.cpp (lane opus-fallback). Retail clipper identities now belong to that unit; SDK plain clippers
// remain here. The plain projection copy remains a protected twin (projection migration is a separate task).
// Verified with scripts/build_renderer.py; SDK projection copy remains unproven.
// Blood II reconstruction -- LT1 renderer (d3d.ren) polygon clippers for TLVertex polygons, one per view-frustum plane.
// OURS (this file); the clipping body (now d3d_clipper.h) is the seeded polyclip.h (Jupiter runtime/render_a polyclip.h, LT1 form) and the
// vertex type the seeded 3d_ops.h (Jupiter tools/shared/engine 3d_ops.h, LT1 form). d3d.ren 2.1 0x40a0-0x50d9 (ICL 3.0
// -O2 -Qip), LithTech SDK 24.2a d3d.ren 0x97b0-0xa861 (ICL 2.4). Each clipper is called with the polygon by reference
// (pointer, count, output cursor: the polyclip.h body uses them as variables, the binary reads and writes them through
// the pointers) and returns 0 when the polygon is completely outside. Callers: the model/world draw code at 0x1000 and
// 0x26d0 (inline per-flag sequences) and the flag dispatcher 0x9290 (bit 1 near, 2 far, 4 left, 8 top, 0x10 right,
// 0x20 bottom -- the Jupiter CPLANE_*_INDEX order). The first argument is never read (the callers pass the address of a
// distinct local each time). Plane tests and intersections are written from the binary (Talon/AVP2 has the same planes
// with an epsilon guard and specular alpha that LT1 does not have). Names are ours.
#include "r_common.h"
#include "basetypes_de.h"
#include "3d_ops.h"

// SDK 24.2a retains the plain clippers here. Retail uses the native DoClip instances in unit A.
#ifdef D3D_SDK242
#define D3D_CLIPPER_OUT_OF_LINE
#include "d3d_clipper.h"
#endif

#include "matrix_ops.h"

struct ViewParams
{
    uint8 m_Unknown000[0x15c];
    DMatrix m_DeviceTimesProjection;
};
extern ViewParams g_ViewParams;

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
