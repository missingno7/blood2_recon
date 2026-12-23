// OURS: BSP leaf layout. Original file name unknown.
#ifndef ENGINE_WORLD_LEAF_H
#define ENGINE_WORLD_LEAF_H

// A visibility list of a leaf (8 bytes).
typedef struct LeafList_t
{
    D_WORD          m_iPortal;
    D_WORD          m_ListSize;
    DBYTE           *m_pList;           // +0x04 into WorldBsp_t::m_LeafListData
} LeafList;

// w_LoadWorldBsp allocates 0x30 per leaf. PolyGrid links start at +0x14.
struct Leaf_t
{
    DVector              m_Center;            // +0x00 bounding sphere (w_CalcBoundingSpheres)
    float                m_Radius;
    struct LeafList_t    *m_LeafLists;
    DLink                m_LeafLinks;         // +0x14 PolyGrids touching the leaf (de_objects.cpp)
    struct WorldPoly_t   **m_Polies;          // +0x20 into WorldBsp_t::m_LeafPolies
    D_WORD               m_nPolies;
    D_WORD               m_FrameCode;         // +0x26 visibility stamp (renderers)
    float                m_MaxVisDist;        // File visibility distance. Zero means 65000 in the software renderer.
    D_WORD               m_nLeafLists;
    D_WORD               m_Unknown2E;
};

#endif
