#ifndef WORLD_BSP_LT1_H
#define WORLD_BSP_LT1_H

// World BSP storage and physics blocks. Original file name unknown.
// AVP2-Reconstructed de_world.h names PBlock. Reconstructed source, not original Monolith source.
struct Node_t;
struct FastNode_t;
struct WorldBsp_t;
struct Leaf_t;

// A point and the renderer's visibility stamp (0x10 bytes).
typedef struct WorldPoint_t
{
    DVector         m_Vec;
    D_WORD          m_FrameCode;        // Renderer visit stamp.
    D_WORD          m_Unknown0E;
} WorldPoint;

#define SURF_SOLID      (1<<0)  // (Jupiter de_world.h)
#define SURF_LIGHTMAP   (1<<7)  // OURS: name (d_ren LT1 renderer notes: LightMap = 0x80)

// Texture-space surface (0x5c bytes). Starts like the released SurfaceData (O, P, Q): surface effects
// get the Surface itself.
struct SharedTexture_t;
#include "world_surface.h"

// A world poly: 0x44 bytes + its vertices (WORLDPOLY_SIZE).
#include "world_poly.h"

typedef WorldPoly_t WorldPoly;

// Size of a poly with nVerts vertices (the Shogo 2.2 debug build computes sizeof + (n-3) vertices).
#define WORLDPOLY_SIZE(nVerts) (sizeof(WorldPoly) + ((nVerts) - 3) * sizeof(SPolyVertex_t))

// A visibility list of a leaf (8 bytes).
typedef struct LeafList_t
{
    D_WORD          m_iPortal;
    D_WORD          m_ListSize;
    DBYTE           *m_pList;           // +0x04 into WorldBsp_t::m_LeafListData
} LeafList;

// A BSP leaf (0x30 bytes).
#include "world_leaf.h"

#include "world_node.h"

typedef Node_t Node;

// Portal (0x24 bytes). Shogo calls it UserPortal_t (VisitPVSRequest::m_PortalTest).
#include "world_portal.h"

// Physics block table (PBlockTable; 0x30 bytes at WorldBsp_t +0x138).
struct PBlock
{
    DBYTE           *m_pNodes;          // +0x00 m_nNodes mini-BSP nodes of 6 bytes (PBlockNode, collision.cpp)
    D_WORD          m_nNodes;
    D_WORD          m_iRoot;            // +0x06 index of the root node (0xfffe / 0xffff: empty block)
};

typedef struct PBlockTable_t
{
    DVector         m_BlockSize;        // +0x00 size of one block
    DVector         m_Origin;           // +0x0c position of block (0, 0, 0)
    int             m_Size[3];          // +0x18 blocks in x, y, z
    int             m_XSizeTimesYSize;
    int             m_nBlocks;
    PBlock          *m_Blocks;
} PBlockTable;

// One BSP of the world (the main world or a world model; 0x168 bytes).
typedef struct WorldBsp_t
{
    DDWORD               m_MemoryUse;
    DDWORD               m_ClientDataPos;     // +0x004 file position of the lightmap data (w_ReadClientData)
    DPlane               *m_Planes;
    DDWORD               m_nPlanes;
    struct Node_t        *m_Nodes;
    DDWORD               m_nNodes;
    struct FastNode_t    *m_FastNodes;
    DDWORD               m_nFastNodes;
    struct Surface_t     *m_Surfaces;
    DDWORD               m_nSurfaces;
    struct LeafList_t    *m_LeafLists;
    DDWORD               m_nLeafLists;
    struct Leaf_t        *m_Leafs;
    DDWORD               m_nLeafs;
    struct WorldPoly_t   **m_LeafPolies;
    DDWORD               m_nLeafPolies;
    DDWORD               m_LeafListDataSize;
    struct Node_t        *m_RootNode;
    struct FastNode_t    *m_FastRoot;
    struct WorldPoly_t   **m_Polies;
    DDWORD               m_nPolies;
    struct WorldPoint_t  *m_Points;
    DDWORD               m_nPoints;
    struct WorldPortal_t *m_UserPortals;
    DDWORD               m_nUserPortals;
    char                 *m_TextureNameData;
    char                 **m_TextureNames;
    DDWORD               m_nTextures;
    char                 m_WorldName[0x64];
    DDWORD          m_Unknown0D4;
    HOBJECT              m_WorldObjects[2];   // Client world object at index 0, server world object at index 1.
    DVector              m_MinBox;
    DVector              m_MaxBox;
    DVector              m_PosMin;            // Minimum corner padded by 100 units.
    DVector              m_PosMax;            // Maximum corner padded by 100 units.
    DDWORD               m_WorldInfoFlags;
    DDWORD               m_Unknown114;
    DDWORD               m_bLightmapped;      // +0x118 a poly has a lightmap (client)
    DVector              m_WorldTranslation;
    DBYTE                *m_pLightmapData;    // +0x128 the polies' lightmaps (client: w_ReadClientData)
    D_WORD               m_Index;             // +0x12c world model index (0xffff: the main world)
    D_WORD          m_Unknown12E;
    DBYTE                *m_PolyData;         // +0x130 the polies (one block)
    DBYTE                *m_LeafListData;
    PBlockTable          m_PBlockTable;
} WorldBsp;

#endif
