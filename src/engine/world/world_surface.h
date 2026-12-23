// OURS: the world surface layout. Original file name unknown.
#ifndef ENGINE_WORLD_SURFACE_H
#define ENGINE_WORLD_SURFACE_H

// The O, P, Q prefix is also passed to SurfaceData callbacks.
struct Surface_t
{
    DVector              O, P, Q;             // +0x00 texture vectors
    DVector              m_LightmapP, m_LightmapQ; // +0x24, +0x30 lightmap axes
    DVector              m_Unknown3C;        // third serialized lightmap vector
    SharedTexture_t      *m_pTexture;
    DPlane               *m_pPlane;
    DDWORD               m_Flags;             // +0x50 SURF_
    D_WORD               m_TextureFlags;
    D_WORD               m_iTexture;
    D_WORD               m_iFirstPoly;        // +0x58 first poly of this surface (w_BuildSurfacePolyLists)
    DBYTE                m_bNoFastNodes;      // OURS: nonzero skips this surface's BSP nodes in the fast tree.
    DBYTE                m_Unknown5B;
};

#endif
