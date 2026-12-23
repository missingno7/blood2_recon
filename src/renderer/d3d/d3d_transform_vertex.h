#ifndef D3D_TRANSFORM_VERTEX_H
#define D3D_TRANSFORM_VERTEX_H

#include "r_tl_vertex.h"
#include "ours_lt1_view_params.h"

// Transform into camera space before clipping. The retail D3D copy is at 0x3b010.
#ifdef RENDERER_SOFT
template<class V>
inline void r_TransformPoint(V *pVert, ViewParams_t *pParams)
#else
inline void r_TransformPoint(TLVertex *pVert, ViewParams_t *pParams)
#endif
{
    DMatrix *pMat = &pParams->m_mView;
    DVector *pSrc = &pVert->m_Vec;
    float x, y, z;

    x = pMat->m[0][0]*pSrc->x + pMat->m[0][1]*pSrc->y + pMat->m[0][2]*pSrc->z + pMat->m[0][3];
    y = pMat->m[1][0]*pSrc->x + pMat->m[1][1]*pSrc->y + pMat->m[1][2]*pSrc->z + pMat->m[1][3];
    z = pMat->m[2][0]*pSrc->x + pMat->m[2][1]*pSrc->y + pMat->m[2][2]*pSrc->z + pMat->m[2][3];
    pSrc->x = x;
    pSrc->y = y;
    pSrc->z = z;
}

#endif
