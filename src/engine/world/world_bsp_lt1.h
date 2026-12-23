#ifndef WORLD_BSP_LT1_H
#define WORLD_BSP_LT1_H

// RECONSTRUCTED HEADER -- geometry used by collision and de_bsp_lt1.h.
// See de_bsp_lt1.h for provenance. AVP2 de_world.h names PBlock directly.
struct Node_t;
struct FastNode_t;
struct WorldBsp_t;
struct Leaf_t;

// A point and the renderer's visibility stamp (0x10 bytes).
typedef struct WorldPoint_t
{
    DVector         m_Vec;              // +0x00
    D_WORD          m_FrameCode;        // +0x0c renderer visit stamp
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
    D_WORD          m_iPortal;         // +0x00
    D_WORD          m_ListSize;         // +0x02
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
    D_WORD          m_nNodes;           // +0x04
    D_WORD          m_iRoot;            // +0x06 index of the root node (0xfffe / 0xffff: empty block)
};

typedef struct PBlockTable_t
{
    DVector         m_BlockSize;        // +0x00 size of one block
    DVector         m_Origin;           // +0x0c position of block (0, 0, 0)
    int             m_Size[3];          // +0x18 blocks in x, y, z
    int             m_XSizeTimesYSize;  // +0x24
    int             m_nBlocks;          // +0x28
    PBlock          *m_Blocks;          // +0x2c
} PBlockTable;

// One BSP of the world (the main world or a world model; 0x168 bytes).
typedef struct WorldBsp_t
{
    DDWORD               m_MemoryUse;         // +0x000
    DDWORD               m_ClientDataPos;     // +0x004 file position of the lightmap data (w_ReadClientData)
    DPlane               *m_Planes;           // +0x008
    DDWORD               m_nPlanes;           // +0x00c
    struct Node_t        *m_Nodes;            // +0x010
    DDWORD               m_nNodes;            // +0x014
    struct FastNode_t    *m_FastNodes;        // +0x018
    DDWORD               m_nFastNodes;        // +0x01c
    struct Surface_t     *m_Surfaces;         // +0x020
    DDWORD               m_nSurfaces;         // +0x024
    struct LeafList_t    *m_LeafLists;        // +0x028
    DDWORD               m_nLeafLists;        // +0x02c
    struct Leaf_t        *m_Leafs;            // +0x030
    DDWORD               m_nLeafs;            // +0x034
    struct WorldPoly_t   **m_LeafPolies;      // +0x038
    DDWORD               m_nLeafPolies;       // +0x03c
    DDWORD               m_LeafListDataSize;  // +0x040
    struct Node_t        *m_RootNode;         // +0x044
    struct FastNode_t    *m_FastRoot;         // +0x048
    struct WorldPoly_t   **m_Polies;          // +0x04c
    DDWORD               m_nPolies;           // +0x050
    struct WorldPoint_t  *m_Points;           // +0x054
    DDWORD               m_nPoints;           // +0x058
    struct WorldPortal_t *m_UserPortals;      // +0x05c
    DDWORD               m_nUserPortals;      // +0x060
    char                 *m_TextureNameData;  // +0x064
    char                 **m_TextureNames;    // +0x068
    DDWORD               m_nTextures;         // +0x06c
    char                 m_WorldName[0x64];   // +0x070
    DDWORD          m_Unknown0D4;
    HOBJECT              m_WorldObjects[2];   // +0x0d8 the world DObject of the client [0] / server [1]
                                        //   (S_Object.cpp: +0xdc; FullIntersectLine.cpp: [bServer])
    DVector              m_MinBox;            // +0x0e0
    DVector              m_MaxBox;            // +0x0ec
    DVector              m_PosMin;            // +0x0f8 m_MinBox - 100
    DVector              m_PosMax;            // +0x104 m_MaxBox + 100
    DDWORD               m_WorldInfoFlags;    // +0x110
    DDWORD               m_Unknown114;        // +0x114 (client data)
    DDWORD               m_bLightmapped;      // +0x118 a poly has a lightmap (client)
    DVector              m_WorldTranslation;  // +0x11c
    DBYTE                *m_pLightmapData;    // +0x128 the polies' lightmaps (client: w_ReadClientData)
    D_WORD               m_Index;             // +0x12c world model index (0xffff: the main world)
    D_WORD          m_Unknown12E;
    DBYTE                *m_PolyData;         // +0x130 the polies (one block)
    DBYTE                *m_LeafListData;     // +0x134
    PBlockTable          m_PBlockTable;       // +0x138
} WorldBsp;

#endif
