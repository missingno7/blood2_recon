// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: clipping/model draw unit (name uncertain); Jupiter seed headers, licence unclear.
// OURS: ProjectVertexWithBias name and body, from d3d.ren 2.1 instructions at 0x50f0.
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

// The six clippers are the shared d3d_clipper.h bodies, emitted here as ordinary functions for every image.
#define D3D_CLIPPER_OUT_OF_LINE
#include "d3d_clipper.h"

#include "matrix_ops.h"

struct ViewParams
{
    uint8 m_Unknown000[0x15c];
    DMatrix m_DeviceTimesProjection;
};
extern ViewParams g_ViewParams;

void ProjectVertexWithBias(TLVertex *pDest, DVector *pSrc, float fBias)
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

// OURS: no-extra-copy callback label; original spelling unknown.
// B2 0x6c38/0x6c76 supply 0x5200 in callback slot 4; consumers pass dst in ECX and src in EDX.
// The oracle body is empty. SDK identity is unresolved and remains ambiguous.
void __fastcall d3d_CopyNoExtra(TLVertex *pDest, TLVertex *pSource)
{
}

// OURS: UV-copy callback labels from B2 0x51d0 and 0x51f0; member form models the observed ECX destination.
// The vertex callback consumes an unused UV-pointer stack slot (ret 4), as supplied at 0x6515 and 0x2d52.
void TLVertex::OURS_CopyUVFromPair(float *pUV)
{
 float u=pUV[0];
 float v=pUV[1];
 tu=u;
 tv=v;
}
void __fastcall TLVertex::OURS_CopyUVFromVertex(TLVertex *pSrc, void *)
{
 float u=pSrc->tu;
 float v=pSrc->tv;
 tu=u;
 tv=v;
}

// OURS: name and role. B2 0x5210 (-Qip stub + register entry 0x5214) maps one 0..255 object
// colour channel (ModelInstance +0x30..+0x32) to a right shift for the model-tint paths at
// 0x1000..0x6a14 (36 register calls, three per object); callers keep the low byte.
uint8 ours_ColorChannelShift(int value)
{
    if(value >= 0xfd)
        return 0;
    if(value >= 0x7e)
        return 1;
    if(value >= 0x3e)
        return 2;
    if(value >= 0x1e)
        return 3;
    return 7;
}
