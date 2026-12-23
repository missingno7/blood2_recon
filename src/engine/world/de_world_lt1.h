// Main world data, light and fog grids, and surface effects.
// Original file name unknown. OURS: split between this header and the BSP declarations.
// Related layouts: AVP2-Reconstructed include/de_mainworld.h and de_world.h. Names also follow Shogo.
// Reconstructed source, not original Monolith source.

#ifndef __DE_WORLD_LT1_H__
#define __DE_WORLD_LT1_H__

#include <stddef.h>

// Compile-time layout checks.
#ifndef LT1_CHECKOFFSET
#define LT1_CHECKOFFSET(type, member, off)     typedef char LT1_check_##type##_##member[(offsetof(type, member) == (off)) ? 1 : -1];
#define LT1_CHECKSIZE(type, size)     typedef char LT1_checksize_##type[(sizeof(type) == (size)) ? 1 : -1];
#endif

#include "de_bsp_lt1.h"

#define WORLD_FILE_VERSION  0x38    // OURS: name; the first dword of a world file

// Fog table (0x24 bytes at MainWorld_t +0x08).
typedef struct FogTable_t
{
    DBYTE           *m_pData;
    DDWORD          m_DataSize;
    int             m_Dims[3];
    int             m_XSizeTimesYSize;
    DVector         m_Min;
} FogTable;

// Light table sample (b, g, r, pad).
typedef struct DRGBColor
{
    DBYTE           b, g, r, a;
} DRGBColor;

// Light grid (0x48 bytes at MainWorld_t +0x2c).
typedef struct LightTable_t
{
    DRGBColor       *m_pData;
    DDWORD          m_nData;
    int             m_Dims[3];
    int             m_DimsMinus1[3];
    int             m_XSizeTimesYSize;
    DVector         m_BlockSize;
    DVector         m_InvBlockSize;
    DVector         m_LookupStart;
} LightTable;

// A surface effect registered by the client shell (released SurfaceEffectDesc's functions + name).
typedef struct SurfaceEffectReg_t
{
    void*           (*InitEffect)(SurfaceData *pSurfaceData, int argc, char **argv);
    int             (*UpdateEffect)(SurfaceData *pSurfaceData, void *pData);
    void            (*TermEffect)(void *pData);
    struct SurfaceEffectReg_t *m_pNext;
    char            m_Name[1];
} SurfaceEffectReg;

// An effect running on a surface (0x14 bytes).
typedef struct SurfaceEffectInst_t
{
    WorldBsp        *m_pBsp;
    Surface_t       *m_pSurface;
    void            *m_pData;           // +0x08 what InitEffect returned
    SurfaceEffectReg *m_pEffect;
    struct SurfaceEffectInst_t *m_pNext;
} SurfaceEffectInst;

// The loaded world (0xcc bytes).
typedef struct MainWorld_t
{
    struct SurfaceEffectInst_t *m_pSurfaceEffects;
    WorldBsp        *m_pWorldBsp;
    FogTable        m_FogTable;
    LightTable      m_LightTable;
    DVector         m_ExtentsMin;       // World minimum minus 200 units.
    DVector         m_ExtentsMax;       // World maximum plus 200 units.
    DVector         m_ExtentsDiffInv;   // Reciprocal of the expanded box size on each axis.
    BOOL            m_bLoaded;
    DStream         *m_pWorldStream;    // +0x9c the open world file (DoStartWorld / DoEndWorld)
    WorldData       **m_WorldModels;
    DDWORD          m_nWorldModels;
    DList           m_WorldModelList;
    char            *m_pInfoString;
    DLink           m_ShellLink;        // +0xbc CClientShell::m_Worlds (ClientShell.cpp)
    void            *m_hRenderContext;  // +0xc8 (ClientShell.cpp BindWorlds / UnbindWorlds)
} MainWorld;

// What the server / client hand to w_LoadWorld.
#include "load_world_request.h"

// A world model object (DObject + its world data).
#include "dobject_lt1.h"
#include "world_model_instance.h"

#endif  // __DE_WORLD_LT1_H__
