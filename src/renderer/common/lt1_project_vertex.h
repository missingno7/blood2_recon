// Shared r_ProjectPoint2 definition for vertex projection. Original file name unknown.
// The prior extern declaration preserves an out-of-line copy. Projection terms start at ViewParams_t +0x21c.
// OURS: PROJECTVERTEX_OUT_OF_LINE. Reconstructed source, not original Monolith source.
#ifndef LT1_PROJECT_VERTEX_H
#define LT1_PROJECT_VERTEX_H

#ifdef PROJECTVERTEX_OUT_OF_LINE
	#define PROJECTVERTEX_FN
#else
	#define PROJECTVERTEX_FN inline
#endif

#include "r_projection.h"

PROJECTVERTEX_FN void r_ProjectPoint2(TLVertex *pVert, ViewParams_t *pParams)
{
    float reciprocalZ = 1.0f / pVert->m_Vec.z;
    pVert->rhw = reciprocalZ;
    pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_fProjXScale + pVert->m_Vec.z * pParams->m_fProjXOffset) * reciprocalZ;
    pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_fProjYScale + pVert->m_Vec.z * pParams->m_fProjYOffset) * reciprocalZ;
    pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_fProjZScale + pParams->m_fProjZOffset) * reciprocalZ;
}

#endif
