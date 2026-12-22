#ifndef WORLD_BSP_LT1_H
#define WORLD_BSP_LT1_H

// RECONSTRUCTED HEADER -- geometry used by collision and de_bsp_lt1.h.
// See de_bsp_lt1.h for provenance. AVP2 de_world.h names PBlock directly.
struct Node_t;
struct FastNode_t;
struct WorldBsp_t;
struct Leaf_t;

// A vertex of a world poly (0x18 bytes).
typedef struct SPolyVertex_t
{
    DVector         *m_pPoint;          // +0x00 into WorldBsp_t::m_Points
    float           m_U, m_V;           // +0x04 texture coordinates (w_GenerateTextureCoordinates)
    float           m_LMU, m_LMV;       // +0x0c lightmap coordinates (renderer)
    DBYTE           m_Color[4];         // +0x14 b, g, r, a (read r, g, b; alpha 0xff)
} SPolyVertex;

// A point (0x10 bytes; the renderer uses the 4th float).
typedef struct WorldPoint_t
{
    DVector         m_Vec;              // +0x00
    float           m_W;                // +0x0c
} WorldPoint;

#define SURF_SOLID      (1<<0)  // (Jupiter de_world.h)
#define SURF_LIGHTMAP   (1<<7)  // OURS: name (d_ren LT1 renderer notes: LightMap = 0x80)

// Texture-space surface (0x5c bytes). Starts like the released SurfaceData (O, P, Q): surface effects
// get the Surface itself.
typedef struct Surface_t
{
    DVector         O, P, Q;            // +0x00 texture vectors
    DVector         m_LMVecs[3];        // +0x24 (read from the file; renderer)
    struct SharedTexture_t *m_pTexture; // +0x48 (renderer)
    DPlane          *m_pPlane;          // +0x4c
    DDWORD          m_Flags;            // +0x50 SURF_
    D_WORD          m_TextureFlags;     // +0x54
    D_WORD          m_iTexture;         // +0x56
    D_WORD          m_iFirstPoly;       // +0x58 first poly of this surface (w_BuildSurfacePolyLists)
    DBYTE           m_bNoFastNodes;     // +0x5a nonzero: the BSP nodes of this surface are skipped by the fast tree (ours)
    DBYTE           m_Unknown5B;
} Surface;

// A world poly: 0x44 bytes + its vertices (WORLDPOLY_SIZE).
typedef struct WorldPoly_t
{
    DVector         m_Center;           // +0x00 bounding sphere
    float           m_Radius;           // +0x0c
    Surface         *m_pSurface;        // +0x10
    DBYTE           m_Unknown14[0x20 - 0x14];
    DVector         m_LMVec;            // +0x20 (client data: w_ReadClientData)
    DBYTE           m_Unknown2C[0x34 - 0x2c];
    DBYTE           *m_pLightmap;       // +0x34 width, height, then width*height 16-bit texels (client)
    D_WORD          m_iNextPoly;        // +0x38 next poly with the same surface
    DBYTE           m_Unknown3A[0x40 - 0x3a];
    D_WORD          m_nVertices;        // +0x40
    D_WORD          m_nExtraVertices;   // +0x42
    SPolyVertex     m_Vertices[3];      // +0x44 (m_nVertices + m_nExtraVertices of them)
} WorldPoly;

// Size of a poly with nVerts vertices (the Shogo 2.2 debug build computes sizeof + (n-3) vertices).
#define WORLDPOLY_SIZE(nVerts) (sizeof(WorldPoly) + ((nVerts) - 3) * sizeof(SPolyVertex))

// A visibility list of a leaf (8 bytes).
typedef struct LeafList_t
{
    D_WORD          m_iPortal;         // +0x00
    D_WORD          m_ListSize;         // +0x02
    DBYTE           *m_pList;           // +0x04 into WorldBsp_t::m_LeafListData
} LeafList;

// A BSP leaf (0x30 bytes).
typedef struct Leaf_t
{
    DVector         m_Center;           // +0x00 bounding sphere (w_CalcBoundingSpheres)
    float           m_Radius;           // +0x0c
    LeafList        *m_LeafLists;       // +0x10
    DLink           m_LeafLinks;        // +0x14 PolyGrids touching the leaf (de_objects.cpp)
    WorldPoly       **m_Polies;         // +0x20 into WorldBsp_t::m_LeafPolies
    D_WORD          m_nPolies;          // +0x24
    D_WORD          m_FrameCode;        // +0x26 visibility stamp (renderers)
    float           m_MaxVisDist;       // +0x28 read from the file; software renderer: 0 = 65000
    D_WORD          m_nLeafLists;       // +0x2c
    D_WORD          m_Unknown2E;
} Leaf;

// Node_t::m_Flags of the two leaf markers NODE_IN / NODE_OUT.
#define NF_IN           1
#define NF_OUT          2

// A BSP node (0x34 bytes).
typedef struct Node_t
{
    DDWORD          m_Flags;            // +0x00 (8 after loading)
    WorldPoly       *m_pPoly;           // +0x04
    DPlane          *m_pPlane;          // +0x08
    D_WORD          m_PlaneType;        // +0x0c 0..5 = +x, -x, +y, -y, +z, -z; 6 = any
    D_WORD          m_Unknown0E;
    Leaf_t          *m_pLeaf;           // +0x10
    struct WorldBsp_t *m_pWorldBsp;     // +0x14
    DVector         m_Center;           // +0x18
    float           m_Radius;           // +0x24
    struct FastNode_t *m_pFastNode;     // +0x28
    struct Node_t   *m_Sides[2];        // +0x2c
} Node;

// The fast (object) tree: one per BSP node that splits space (0x18 bytes).
typedef struct FastNode_t
{
    DLink           m_Objects;          // +0x00
    Node            *m_pNode;           // +0x0c
    struct FastNode_t *m_Sides[2];      // +0x10
} FastNode;

// Portal (0x24 bytes). Shogo calls it UserPortal_t (VisitPVSRequest::m_PortalTest).
typedef struct WorldPortal_t
{
    char            *m_pName;           // +0x00
    D_WORD          m_Unknown04;        // +0x04 (read from the file)
    D_WORD          m_Flags;            // +0x06 PORTAL_ (sm_SetPortalFlags)
    D_WORD          m_Index;            // +0x08
    D_WORD          m_Unknown0A;
    DVector         m_Center;           // +0x0c
    DVector         m_Dims;             // +0x18
} WorldPortal;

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
    DDWORD          m_MemoryUse;        // +0x000
    DDWORD          m_ClientDataPos;    // +0x004 file position of the lightmap data (w_ReadClientData)
    DPlane          *m_Planes;          // +0x008
    DDWORD          m_nPlanes;          // +0x00c
    Node            *m_Nodes;           // +0x010
    DDWORD          m_nNodes;           // +0x014
    FastNode        *m_FastNodes;       // +0x018
    DDWORD          m_nFastNodes;       // +0x01c
    Surface         *m_Surfaces;        // +0x020
    DDWORD          m_nSurfaces;        // +0x024
    LeafList        *m_LeafLists;       // +0x028
    DDWORD          m_nLeafLists;       // +0x02c
    Leaf            *m_Leafs;           // +0x030
    DDWORD          m_nLeafs;           // +0x034
    WorldPoly       **m_LeafPolies;     // +0x038
    DDWORD          m_nLeafPolies;      // +0x03c
    DDWORD          m_LeafListDataSize; // +0x040
    Node            *m_RootNode;        // +0x044
    FastNode        *m_FastRoot;        // +0x048
    WorldPoly       **m_Polies;         // +0x04c
    DDWORD          m_nPolies;          // +0x050
    WorldPoint      *m_Points;          // +0x054
    DDWORD          m_nPoints;          // +0x058
    WorldPortal     *m_UserPortals;         // +0x05c
    DDWORD          m_nUserPortals;         // +0x060
    char            *m_TextureNameData; // +0x064
    char            **m_TextureNames;   // +0x068
    DDWORD          m_nTextures;        // +0x06c
    char            m_WorldName[0x64];  // +0x070
    DDWORD          m_Unknown0D4;
    HOBJECT         m_WorldObjects[2];  // +0x0d8 the world DObject of the client [0] / server [1]
                                        //   (S_Object.cpp: +0xdc; FullIntersectLine.cpp: [bServer])
    DVector         m_MinBox;           // +0x0e0
    DVector         m_MaxBox;           // +0x0ec
    DVector         m_PosMin;           // +0x0f8 m_MinBox - 100
    DVector         m_PosMax;           // +0x104 m_MaxBox + 100
    DDWORD          m_WorldInfoFlags;   // +0x110
    DDWORD          m_Unknown114;       // +0x114 (client data)
    DDWORD          m_bLightmapped;     // +0x118 a poly has a lightmap (client)
    DVector         m_WorldTranslation; // +0x11c
    DBYTE           *m_pLightmapData;   // +0x128 the polies' lightmaps (client: w_ReadClientData)
    D_WORD          m_Index;            // +0x12c world model index (0xffff: the main world)
    D_WORD          m_Unknown12E;
    DBYTE           *m_PolyData;        // +0x130 the polies (one block)
    DBYTE           *m_LeafListData;    // +0x134
    PBlockTable     m_PBlockTable;      // +0x138
} WorldBsp;

#endif
