// Mac SW-Renderer r_FullSetupPoly2, shared with the D3D fill-info pass.
#ifdef RENDERER_SOFT
#define TransformClipProject r_FullSetupPoly2
#endif
// The world-poly transform/clip/project helper of the dual-pass unit (d3d_world_lightmap_dualpass.cpp), inlined here.
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);
#ifdef RENDERER_SOFT
template<class V>
int TransformClipProject(V **ppVertices, int *pnVertices, ViewParams *pParams, int unused)
#else
inline int TransformClipProject(TLVertex **ppVertices, int *pnVertices, ViewParams *pParams, int unused)
#endif
{
#ifdef RENDERER_SOFT
    V *pVert;
#else
    TLVertex *pVert;
#endif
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
        r_TransformFlatClipVertex(pVert, pParams);
        ++pVert;
    }

    if(!d3d_ClipPolygon(g_ClipMask, ppVertices, pnVertices))
        return 0;

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        ProjectVertexToScreen(pVert, pParams);
        ++pVert;
    }
    return 1;
}

#include "d3d_clipper.h"

