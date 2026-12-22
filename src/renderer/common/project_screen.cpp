// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU unknown: LT1 cached vertex projection, called by the sprite/model drawing paths.
// OURS (BINARY_DECOMPILED): function and member names. Layout and operations from the shipping instructions.
// The vertex declaration uses renderer_jupiter's copy-range 3d_ops.h (Jupiter descendant; licence unclear).
// ProjectVertexToScreen, d3d.ren 2.1 0x0aaf0 and soft.ren 2.1 0x12a30.
#include "r_common.h"
#include "ours_lt1_view_params.h"
#include "3d_ops.h"


// The body is shared with the callers that expand it inline (lt1_project_vertex.h); this file emits the ordinary
// function.
#if !(defined(RENDERER_D3D) && !defined(D3D_SDK242))
#define PROJECTVERTEX_OUT_OF_LINE
#endif
#include "lt1_project_vertex.h"

// The no-divide camera transform uses released matrix_ops.h. d3d.ren 2.1 0x3b010.
#if !(defined(RENDERER_D3D) && !defined(D3D_SDK242))
void r_TransformFlatClipVertex(TLVertex *pVert, ViewParams_t *pParams)
{
    MatVMul_InPlace(&pParams->m_mView, &pVert->m_Vec);
}

#endif
