#ifndef OURS_LIGHT_POLY_BOUNDS_H
#define OURS_LIGHT_POLY_BOUNDS_H

// Shogo glx.ren/Mac genuine helper name and signature; LT1 sphere-versus-poly bounds test.
// The two float vectors, cached countdown, separate VEC_SET component stores and six early returns follow
// those sibling bodies. Exact B2 text remains unknown; no source-specific placement is imposed.
static int r_DoesLightTouchPoly(DynamicLight_t *pLight, WorldPoly_t *pPoly, float planeDistance)
{
    DVector vMin, vMax;
    VEC_SET(vMin, 100000.0f, 100000.0f, 100000.0f);
    VEC_SET(vMax, -100000.0f, -100000.0f, -100000.0f);
    uint32 nVertices = pPoly->m_nVertices;
    SPolyVertex *pVertex = pPoly->m_Vertices;
    while(nVertices--)
    {
        if(pVertex->m_pPoint->x < vMin.x) vMin.x = pVertex->m_pPoint->x;
        if(pVertex->m_pPoint->y < vMin.y) vMin.y = pVertex->m_pPoint->y;
        if(pVertex->m_pPoint->z < vMin.z) vMin.z = pVertex->m_pPoint->z;
        if(pVertex->m_pPoint->x > vMax.x) vMax.x = pVertex->m_pPoint->x;
        if(pVertex->m_pPoint->y > vMax.y) vMax.y = pVertex->m_pPoint->y;
        if(pVertex->m_pPoint->z > vMax.z) vMax.z = pVertex->m_pPoint->z;
        ++pVertex;
    }
    if(pLight->m_Pos.x - vMax.x > pLight->m_LightRadius) return 0;
    if(pLight->m_Pos.y - vMax.y > pLight->m_LightRadius) return 0;
    if(pLight->m_Pos.z - vMax.z > pLight->m_LightRadius) return 0;
    if(vMin.x - pLight->m_Pos.x > pLight->m_LightRadius) return 0;
    if(vMin.y - pLight->m_Pos.y > pLight->m_LightRadius) return 0;
    if(vMin.z - pLight->m_Pos.z > pLight->m_LightRadius) return 0;
    if((pLight->m_Flags & 0x40) && planeDistance < 0.01f) return 0;
    return 1;
}

#endif
