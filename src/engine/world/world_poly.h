// OURS: reconstructed LT1 declarations.
#ifndef ENGINE_WORLD_POLY_H
#define ENGINE_WORLD_POLY_H

// RelightWorldPoints stores the fog value in the last byte of each vertex.
struct SPolyVertex_t
{
    DVector         *m_pPoint;          // +0x00 into WorldBsp_t::m_Points
    float           m_U, m_V;           // +0x04 texture coordinates (w_GenerateTextureCoordinates)
    float           m_LMU, m_LMV;       // +0x0c lightmap coordinates (renderer)
    DBYTE           m_Color[3];         // +0x14 b, g, r
    DBYTE           m_FogVal;           // +0x17 initially 0xff
};

// The polygon has m_nVertices + m_nExtraVertices vertices at +0x44.
struct WorldPoly_t
{
    DVector              m_Center;            // +0x00 bounding sphere
    float                m_Radius;            // +0x0c
    struct Surface_t     *m_pSurface;         // +0x10
    DDWORD               m_Unknown14;
    void                 *m_pLightLinks;    // +0x18 renderer light links
    DDWORD               m_Unknown1C;
    DVector              m_LMVec;             // +0x20 (client data: w_ReadClientData)
    void                 *m_pLightmapPage;  // +0x2c renderer lightmap page
    DBYTE                m_LMX, m_LMY, m_LMWidth, m_LMHeight;
    DBYTE                *m_pLightmap;        // +0x34 width, height, then width*height 16-bit texels (client)
    D_WORD               m_iNextPoly;         // +0x38 next poly with the same surface
    D_WORD               m_FrameCode;
    DDWORD               m_LightmapProcessed;  // +0x3c also used as the sky clip mask
    D_WORD               m_nVertices;         // +0x40
    D_WORD               m_nExtraVertices;    // +0x42
    SPolyVertex_t        m_Vertices[3];       // +0x44 (m_nVertices + m_nExtraVertices of them)
};

#endif
