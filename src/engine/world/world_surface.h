// OURS: reconstructed LT1 declarations.
#ifndef ENGINE_WORLD_SURFACE_H
#define ENGINE_WORLD_SURFACE_H

// The O, P, Q prefix is also passed to SurfaceData callbacks.
struct Surface_t
{
    DVector              O, P, Q;             // +0x00 texture vectors
    DVector              m_LightmapP, m_LightmapQ; // +0x24, +0x30 lightmap axes
    DVector              m_Unknown3C;        // third serialized lightmap vector
    SharedTexture_t      *m_pTexture;         // +0x48 (renderer)
    DPlane               *m_pPlane;           // +0x4c
    DDWORD               m_Flags;             // +0x50 SURF_
    D_WORD               m_TextureFlags;      // +0x54
    D_WORD               m_iTexture;          // +0x56
    D_WORD               m_iFirstPoly;        // +0x58 first poly of this surface (w_BuildSurfacePolyLists)
    DBYTE                m_bNoFastNodes;      // +0x5a nonzero: the BSP nodes of this surface are skipped by the fast tree (ours)
    DBYTE                m_Unknown5B;
};

#endif
