// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU unknown: LT1 cached vertex projection, called by the sprite/model drawing paths.
// OURS (BINARY_DECOMPILED): function and member names. Layout and operations from the shipping instructions.
// The vertex declaration uses renderer_jupiter's copy-range 3d_ops.h (Jupiter descendant; licence unclear).
// Strictly verified by scripts/build_renderer.py: Blood II 2.1 d3d.ren 0xaaf0 and soft.ren 0x12a30;
// SDK 24.2a d3d.ren 0x22450. The SDK soft standalone copy remains unproven.
#include "r_common.h"
#include "ours_lt1_view_params.h"
#include "3d_ops.h"


// The body is shared with the callers that expand it inline (lt1_project_vertex.h); this file emits the ordinary
// function.
#if !(defined(RENDERER_D3D) && !defined(D3D_SDK242))
#define PROJECTVERTEX_OUT_OF_LINE
#endif
#include "lt1_project_vertex.h"

// OURS: provisional name for the no-divide camera transform. Strict B2 D3D 0x3b010
// and soft 0x12aa0; SDK copies are unproven. The body uses released matrix_ops.h.
#if !(defined(RENDERER_D3D) && !defined(D3D_SDK242))
void r_TransformFlatClipVertex(TLVertex *pVert, ViewParams *pParams)
{
    MatVMul_InPlace(&pParams->m_mView, &pVert->m_Vec);
}

#endif
