// OURS: reconstructed LT1 declarations.
#ifndef ENGINE_WORLD_LEAF_H
#define ENGINE_WORLD_LEAF_H

// w_LoadWorldBsp allocates 0x30 per leaf. PolyGrid links start at +0x14.
struct Leaf_t
{
    DVector              m_Center;            // +0x00 bounding sphere (w_CalcBoundingSpheres)
    float                m_Radius;            // +0x0c
    struct LeafList_t    *m_LeafLists;        // +0x10
    DLink                m_LeafLinks;         // +0x14 PolyGrids touching the leaf (de_objects.cpp)
    struct WorldPoly_t   **m_Polies;          // +0x20 into WorldBsp_t::m_LeafPolies
    D_WORD               m_nPolies;           // +0x24
    D_WORD               m_FrameCode;         // +0x26 visibility stamp (renderers)
    float                m_MaxVisDist;        // +0x28 read from the file; software renderer: 0 = 65000
    D_WORD               m_nLeafLists;        // +0x2c
    D_WORD               m_Unknown2E;
};

#endif
