// de_world_lt1.h -- LithTech 1.0 world structures (main world, world BSP, nodes, leaves, polies,
// surfaces, light / fog tables) as Blood II 2.1 loads them.
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// OURS: this header and de_bsp_lt1.h (file names, layout of the declarations, comments).
// The BSP data is separate from the main world and loader as in AVP2 de_world.h and de_mainworld.h.
// Names: Shogo Linux server.dll symbols (MainWorld_t, WorldBsp_t, WorldData_t, Node_t, FastNode_t,
//   LightTable_t, FogTable_t, LoadWorldRequest_t, WorldModelInstance_t, NODE_IN/NODE_OUT,
//   FASTNODE_IN/FASTNODE_OUT); member names follow the released AppHeaders / Jupiter / AVP2-
//   Reconstructed where a member has a descendant there (m_Polies, m_Leafs, m_RootNode, m_Sides,
//   m_TextureNames, O/P/Q, m_PBlockTable ...), otherwise they are ours.
// Layouts:  from the Blood II 2.1 Server.dll code of de_mainworld.cpp (w_LoadWorldBsp's reads
//   and allocations, w_DestroyWorldBsp's frees, the memory-use sum: sizeof(WorldBsp_t) = 0x168,
//   sizeof(Node_t) = 0x34, sizeof(Surface) = 0x5c, sizeof(Leaf) = 0x30, sizeof(MainWorld_t) = 0xcc);
//   cross-checked with the Shogo 2.2 debug server.dll and the d_ren LT1 renderer notes.

#ifndef __DE_WORLD_LT1_H__
#define __DE_WORLD_LT1_H__

#include <stddef.h>

// Compile-time layout checks (VC5 has no static_assert; same macros as servermgr_lt1.h).
#ifndef LT1_CHECKOFFSET
#define LT1_CHECKOFFSET(type, member, off)     typedef char LT1_check_##type##_##member[(offsetof(type, member) == (off)) ? 1 : -1];
#define LT1_CHECKSIZE(type, size)     typedef char LT1_checksize_##type[(sizeof(type) == (size)) ? 1 : -1];
#endif

#include "de_bsp_lt1.h"

#define WORLD_FILE_VERSION  0x38    // OURS: name; the first dword of a world file

// Fog table (0x24 bytes at MainWorld_t +0x08).
typedef struct FogTable_t
{
    DBYTE           *m_pData;           // +0x00
    DDWORD          m_DataSize;         // +0x04
    int             m_Dims[3];          // +0x08
    int             m_XSizeTimesYSize;  // +0x14
    DVector         m_Min;              // +0x18
} FogTable;

// Light table sample (b, g, r, pad).
typedef struct DRGBColor
{
    DBYTE           b, g, r, a;
} DRGBColor;

// Light grid (0x48 bytes at MainWorld_t +0x2c).
typedef struct LightTable_t
{
    DRGBColor       *m_pData;           // +0x00
    DDWORD          m_nData;            // +0x04
    int             m_Dims[3];          // +0x08
    int             m_DimsMinus1[3];    // +0x14
    int             m_XSizeTimesYSize;  // +0x20
    DVector         m_BlockSize;        // +0x24
    DVector         m_InvBlockSize;     // +0x30
    DVector         m_LookupStart;      // +0x3c
} LightTable;

// A surface effect registered by the client shell (released SurfaceEffectDesc's functions + name).
typedef struct SurfaceEffectReg_t
{
    void*           (*InitEffect)(SurfaceData *pSurfaceData, int argc, char **argv);   // +0x00
    int             (*UpdateEffect)(SurfaceData *pSurfaceData, void *pData);           // +0x04
    void            (*TermEffect)(void *pData);                                        // +0x08
    struct SurfaceEffectReg_t *m_pNext;                                                // +0x0c
    char            m_Name[1];                                                         // +0x10
} SurfaceEffectReg;

// An effect running on a surface (0x14 bytes).
typedef struct SurfaceEffectInst_t
{
    WorldBsp        *m_pBsp;            // +0x00
    Surface         *m_pSurface;        // +0x04
    void            *m_pData;           // +0x08 what InitEffect returned
    SurfaceEffectReg *m_pEffect;        // +0x0c
    struct SurfaceEffectInst_t *m_pNext;    // +0x10
} SurfaceEffectInst;

// The loaded world (0xcc bytes).
typedef struct MainWorld_t
{
    SurfaceEffectInst *m_pSurfaceEffects;   // +0x00
    WorldBsp        *m_pWorldBsp;       // +0x04
    FogTable        m_FogTable;         // +0x08
    LightTable      m_LightTable;       // +0x2c
    DVector         m_ExtentsMin;       // +0x74 world box - 200
    DVector         m_ExtentsMax;       // +0x80 world box + 200
    DVector         m_ExtentsDiffInv;   // +0x8c 1 / (max - min)
    BOOL            m_bLoaded;          // +0x98 (DoStartWorld)
    DStream         *m_pWorldStream;    // +0x9c the open world file (DoStartWorld / DoEndWorld)
    WorldData       **m_WorldModels;    // +0xa0
    DDWORD          m_nWorldModels;     // +0xa4
    DList           m_WorldModelList;   // +0xa8
    char            *m_pInfoString;     // +0xb8
    DLink           m_ShellLink;        // +0xbc CClientShell::m_Worlds (ClientShell.cpp)
    void            *m_hRenderContext;  // +0xc8 (ClientShell.cpp BindWorlds / UnbindWorlds)
} MainWorld;

// What the server / client hand to w_LoadWorld.
typedef struct LoadWorldRequest_t
{
    DStream         *m_pFile;           // +0x00
    SurfaceEffectReg *m_pSurfaceEffects;    // +0x04
    void            (*m_PingFn)(void *pUser); // +0x08 called between the world models
    void            *m_pPingUser;       // +0x0c
    MainWorld       **m_ppWorld;        // +0x10 the result
} LoadWorldRequest;

// A world model object (DObject + its world data).
typedef struct WorldModelInstance_t
{
    DBYTE           m_Object[0x128];    // the DObject
    WorldData       *m_pWorldData;      // +0x128
    DMatrix         m_Transform;        // +0x12c (FullIntersectLine.cpp)
    DMatrix         m_BackTransform;    // +0x16c inverse of m_Transform (FullIntersectLine.cpp)
} WorldModelInstance;

#endif  // __DE_WORLD_LT1_H__
