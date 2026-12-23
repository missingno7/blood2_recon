#ifdef RENDERER_SOFT
// Mac SW-Renderer 0x17254 passes TCoord_NoTranslate to 0x172c8.
// Mac transform and projection helpers appear at 0x176fc and 0x17470.
#define R_CLIPPOLY_TEMPLATE
#include "d3d_clipper.h"
#undef R_CLIPPOLY_TEMPLATE

template<class V>
inline void r_TransformPoint(V *pVert, ViewParams_t *pParams)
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

// The 2.1 callers share the 0x12a30 projection with other render paths.
#include "lt1_project_vertex.h"

template<class V, class TC>
inline int r_FullSetupPoly3(V **ppVertices, int *pnVertices, ViewParams_t *pParams, TC *coords)
{
    V *pVert;
    int i;

    // Mac 0x1734c joins the clipped path at the common success return.
    if(!g_ClipMask)
    {
        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            pVert->rhw = MatVMul_InPlace_H(&pParams->m_FullTransform, &pVert->m_Vec);
            TC::HandleTCoords(pVert);
            ++pVert;
        }
    }
    else
    {
        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            r_TransformPoint(pVert, pParams);
            ++pVert;
        }

        if(!r_ClipPoly(g_ClipMask, ppVertices, pnVertices))
            return 0;

        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            r_ProjectPoint2(pVert, pParams);
            TC::HandleTCoords(pVert);
            ++pVert;
        }
    }
    return 1;
}

template<class V>
inline int r_FullSetupPoly2(V **ppVertices, int *pnVertices, ViewParams_t *pParams)
{
    return r_FullSetupPoly3(ppVertices, pnVertices, pParams, (TCoord_NoTranslate *)NULL);
}

#else
// The world-poly transform/clip/project helper of the dual-pass unit (lm_dualpass.cpp), inlined here.
#ifdef D3D_SDK242
#include "d3d_world_clip_polygon.h"
#else
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);
#endif
class TCoord_NoTranslate;
inline int r_FullSetupPoly3(TLVertex **ppVertices, int *pnVertices, ViewParams_t *pParams, TCoord_NoTranslate *)
{
    TLVertex *pVert;
    int i;

    if(!g_ClipMask)
    {
        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            pVert->rhw = MatVMul_InPlace_H(&pParams->m_FullTransform, &pVert->m_Vec);
            ++pVert;
        }
        return 1;
    }

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        r_TransformPoint(pVert, pParams);
        ++pVert;
    }

#ifdef D3D_SDK242
    if(!r_ClipWorldPoly(g_ClipMask, ppVertices, pnVertices))
#else
    if(!d3d_ClipPolygon(g_ClipMask, ppVertices, pnVertices))
#endif
        return 0;

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        r_ProjectPoint2(pVert, pParams);
        ++pVert;
    }
    return 1;
}

#ifndef D3D_SDK242
#include "d3d_clipper.h"
#endif
#endif
