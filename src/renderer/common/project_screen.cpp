// Vertex projection and camera-space transform of the SDK Direct3D renderer.
// File name OURS. Shogo Mac names r_ProjectPoint2; in soft.ren it belongs to soft_addpoly.cpp.
#include "r_common.h"
#include "ours_lt1_view_params.h"
#include "3d_ops.h"


// A referenced definition is needed to retain the SDK D3D projection routine.
#ifdef D3D_SDK242
#define PROJECTVERTEX_OUT_OF_LINE
#endif
#include "lt1_project_vertex.h"

// The no-divide camera transform uses released matrix_ops.h. d3d.ren 2.1 0x3b010.
// The other builds get it from the units that use it inline.
#if defined(RENDERER_D3D) && defined(D3D_SDK242)
void r_TransformPoint(TLVertex *pVert, ViewParams_t *pParams)
{
    MatVMul_InPlace(&pParams->m_mView, &pVert->m_Vec);
}
#endif
