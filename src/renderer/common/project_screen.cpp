// Projects camera-space vertices and transforms them without the perspective divide.
// Original file name unknown. Shogo Mac names r_ProjectPoint2.
// The vertex declaration follows Jupiter 3d_ops.h.
// r_ProjectPoint2 is at retail D3D 0x0aaf0 and retail software 0x12a30.
// Reconstructed source, not original Monolith source.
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
