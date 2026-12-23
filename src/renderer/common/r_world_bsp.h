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

// Keep the otherwise unused m_W for SDK r_ProcessLeaf to match. Original member unknown.
struct WorldPoint_t
{
    DVector m_Vec;
    union
    {
        float m_W;
        WORD m_FrameCode;              // +0x0c, renderer visit stamp
    };
};

// OURS: renderer views of the engine world layouts with renderer-specific element types.
struct WorldBsp_t
{
    uint32 m_MemoryUse;
    uint32 m_ClientDataPos;
    DPlane *m_Planes;
    uint32 m_nPlanes;
    Node_t *m_Nodes;
    uint32 m_nNodes;
    FastNode_t *m_FastNodes;
    uint32 m_nFastNodes;
    Surface *m_Surfaces;
    uint32 m_nSurfaces;
    LeafList_t *m_LeafLists;
    uint32 m_nLeafLists;
    Leaf_t *m_Leafs;
    uint32 m_nLeafs;
    WorldPoly_t **m_LeafPolies;
    uint32 m_nLeafPolies;
    uint32 m_LeafListDataSize;
    Node_t *m_RootNode;
    FastNode_t *m_FastRoot;
    WorldPoly_t **m_Polies;
    uint32 m_nPolies;
    WorldPoint_t *m_Points;
    uint32 m_nPoints;
    UserPortal_t *m_UserPortals;
    uint32 m_nUserPortals;
    char *m_TextureNameData;
    char **m_TextureNames;
    uint32 m_nTextures;
    char m_WorldName[0x64];
    uint32 m_Unknown0D4;
    HOBJECT m_WorldObjects[2];
    DVector m_MinBox, m_MaxBox;
    DVector m_PosMin, m_PosMax;
    uint32 m_WorldInfoFlags;
    uint32 m_Unknown114;
    uint32 m_bLightmapped;              // Set if a polygon has a lightmap.
    DVector m_WorldTranslation;
    uint8 *m_pLightmapData;
    WORD m_Index, m_Unknown12E;
    uint8 *m_PolyData;
    uint8 *m_LeafListData;
    uint8 m_PBlockTable[0x30];          // Opaque engine physics block table.
};

// A world model's BSPs: the world-space copy and the untransformed original.
struct WorldData
{
    WorldBsp_t *m_pWorldBsp;
    WorldBsp_t *m_pOriginalBsp;
    DLink m_Link;                       // +0x08, in MainWorld::m_WorldModelList
};

// The CoolFog table (byte grid, 400-unit cells).
#define FOG_CELL_SIZE 400.0f  // OURS: w_InitFogTable uses this width on all three axes.
struct FogTable_t
{
    uint8 *m_pData;
    uint32 m_DataSize;
    int m_Dims[3];
    int m_XSizeTimesYSize;
    DVector m_Min;
};

// The loaded world (engine: MainWorld_t, 0xcc bytes).
struct MainWorld
{
    SurfaceEffectInst_t *m_pSurfaceEffects;
    WorldBsp_t *m_pWorldBsp;
    FogTable_t m_FogTable;
    LightTable_t m_LightTable;
    DVector m_ExtentsMin;
    DVector m_ExtentsMax;
    DVector m_ExtentsDiffInv;
    BOOL m_bLoaded;
    DStream *m_pWorldStream;            // Kept open for deferred lightmap loading.
    WorldData **m_WorldModels;
    uint32 m_nWorldModels;
    DList m_WorldModelList;             // +0xa8, of WorldData::m_Link
    char *m_pInfoString;
    DLink m_ShellLink;                   // +0xbc, in CClientShell::m_Worlds
    RenderContext_t *m_hRenderContext;
};

typedef char OursAssert_RWorldBspSize[(sizeof(WorldBsp_t) == 0x168) ? 1 : -1];
typedef char OursAssert_RMainWorldSize[(sizeof(MainWorld) == 0xcc) ? 1 : -1];

#endif
