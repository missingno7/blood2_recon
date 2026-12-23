#ifndef R_WORLD_BSP_H
#define R_WORLD_BSP_H

#include "r_common.h"
#include "dlink.h"
#include "lt1_light_grid.h"

struct FastNode_t;
struct LeafList_t;
struct SurfaceEffectInst_t;
struct RenderContext_t;
class DStream;
struct Leaf_t;
struct Node_t;
struct Surface;
struct UserPortal_t;		// engine: WorldPortal_t
struct WorldPoly_t;

// A point of the world (engine/world/world_bsp_lt1.h). Only the frame code at +0x0c is used. m_W has no witness of its
// own; without it the SDK 24.2a r_ProcessLeaf is no longer exact, so the original declaration remains open.
struct WorldPoint_t
{
    DVector m_Vec;                      // +0x00
    union
    {
        float m_W;
        WORD m_FrameCode;              // +0x0c, renderer visit stamp
    };
};

// OURS: the renderer's declarations of the engine's world records. Sizes, offsets and member names are those of
// engine/world/world_bsp_lt1.h, de_bsp_lt1.h and de_world_lt1.h; the element types are the renderer's own.
struct WorldBsp_t
{
    uint32 m_MemoryUse;                 // +0x000
    uint32 m_ClientDataPos;             // +0x004
    DPlane *m_Planes;                   // +0x008
    uint32 m_nPlanes;                   // +0x00c
    Node_t *m_Nodes;                    // +0x010
    uint32 m_nNodes;                    // +0x014
    FastNode_t *m_FastNodes;            // +0x018
    uint32 m_nFastNodes;                // +0x01c
    Surface *m_Surfaces;                // +0x020
    uint32 m_nSurfaces;                 // +0x024
    LeafList_t *m_LeafLists;              // +0x028
    uint32 m_nLeafLists;                // +0x02c
    Leaf_t *m_Leafs;                    // +0x030
    uint32 m_nLeafs;                    // +0x034
    WorldPoly_t **m_LeafPolies;         // +0x038
    uint32 m_nLeafPolies;               // +0x03c
    uint32 m_LeafListDataSize;          // +0x040
    Node_t *m_RootNode;                 // +0x044
    FastNode_t *m_FastRoot;             // +0x048
    WorldPoly_t **m_Polies;             // +0x04c
    uint32 m_nPolies;                   // +0x050
    WorldPoint_t *m_Points;             // +0x054
    uint32 m_nPoints;                   // +0x058
    UserPortal_t *m_UserPortals;            // +0x05c
    uint32 m_nUserPortals;                  // +0x060
    char *m_TextureNameData;            // +0x064
    char **m_TextureNames;              // +0x068
    uint32 m_nTextures;                 // +0x06c
    char m_WorldName[0x64];             // +0x070
    uint32 m_Unknown0D4;
    HOBJECT m_WorldObjects[2];          // +0x0d8
    DVector m_MinBox, m_MaxBox;         // +0x0e0, +0x0ec
    DVector m_PosMin, m_PosMax;         // +0x0f8, +0x104
    uint32 m_WorldInfoFlags;            // +0x110
    uint32 m_Unknown114;                // +0x114
    uint32 m_bLightmapped;              // +0x118, a polygon has a lightmap
    DVector m_WorldTranslation;         // +0x11c
    uint8 *m_pLightmapData;             // +0x128
    WORD m_Index, m_Unknown12E;         // +0x12c
    uint8 *m_PolyData;                  // +0x130
    uint8 *m_LeafListData;              // +0x134
    uint8 m_PBlockTable[0x30];          // +0x138, engine PBlockTable_t (the renderers do not read it)
};

// A world model's BSPs: the world-space copy and the untransformed original.
struct WorldData
{
    WorldBsp_t *m_pWorldBsp;            // +0x00
    WorldBsp_t *m_pOriginalBsp;         // +0x04
    DLink m_Link;                       // +0x08, in MainWorld::m_WorldModelList
};

// The CoolFog table (byte grid, 400-unit cells).
#define FOG_CELL_SIZE 400.0f  // OURS: w_InitFogTable uses this width on all three axes.
struct FogTable_t
{
    uint8 *m_pData;                     // +0x00
    uint32 m_DataSize;                  // +0x04
    int m_Dims[3];                      // +0x08
    int m_XSizeTimesYSize;              // +0x14
    DVector m_Min;                      // +0x18
};

// The loaded world (engine: MainWorld_t, 0xcc bytes).
struct MainWorld
{
    SurfaceEffectInst_t *m_pSurfaceEffects;            // +0x00
    WorldBsp_t *m_pWorldBsp;            // +0x04
    FogTable_t m_FogTable;              // +0x08
    LightTable_t m_LightTable;      // +0x2c
    DVector m_ExtentsMin;               // +0x74
    DVector m_ExtentsMax;               // +0x80
    DVector m_ExtentsDiffInv;           // +0x8c
    BOOL m_bLoaded;                     // +0x98
    DStream *m_pWorldStream;            // +0x9c, kept open for deferred lightmap loading
    WorldData **m_WorldModels;          // +0xa0
    uint32 m_nWorldModels;              // +0xa4
    DList m_WorldModelList;             // +0xa8, of WorldData::m_Link
    char *m_pInfoString;                // +0xb8
    DLink m_ShellLink;                   // +0xbc, in CClientShell::m_Worlds
    RenderContext_t *m_hRenderContext; // +0xc8
};

typedef char OursAssert_RWorldBspSize[(sizeof(WorldBsp_t) == 0x168) ? 1 : -1];
typedef char OursAssert_RMainWorldSize[(sizeof(MainWorld) == 0xcc) ? 1 : -1];

#endif
