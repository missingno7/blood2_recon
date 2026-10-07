// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU unknown: LT1 cached vertex projection, called by the sprite/model drawing paths.
// OURS (BINARY_DECOMPILED): function and member names. Layout and operations from the shipping instructions.
// The vertex declaration uses renderer_jupiter's copy-range 3d_ops.h (Jupiter descendant; licence unclear).
// Strictly verified by scripts/build_renderer.py: Blood II 2.1 d3d.ren 0xaaf0 and soft.ren 0x12a30;
// SDK 24.2a d3d.ren 0x22450. The SDK soft standalone copy remains unproven.
#include "r_common.h"
#include "3d_ops.h"

struct ViewParams
{
    uint8 m_Unknown000[0x21c];
    float m_fProjXScale, m_fProjXOffset, m_fProjYScale, m_fProjYOffset, m_fProjZScale, m_fProjZOffset;
};

void ProjectVertexToScreen(TLVertex *pVert, ViewParams *pParams)
{
    float reciprocalZ = 1.0f / pVert->m_Vec.z;
    pVert->rhw = reciprocalZ;
    pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_fProjXScale + pVert->m_Vec.z * pParams->m_fProjXOffset) * reciprocalZ;
    pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_fProjYScale + pVert->m_Vec.z * pParams->m_fProjYOffset) * reciprocalZ;
    pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_fProjZScale + pParams->m_fProjZOffset) * reciprocalZ;
}

// OURS: provisional name for the no-divide camera transform. Strict B2 D3D 0x3b010
// and soft 0x12aa0; SDK copies are unproven. The body uses released matrix_ops.h.
void r_TransformFlatClipVertex(TLVertex *pVert, ViewParams *pParams)
{
    MatVMul_InPlace((DMatrix *)((uint8 *)pParams+0x11c), &pVert->m_Vec);
}
