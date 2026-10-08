// lt1_port_abi.h -- the Blood II 2.1 LT1 renderer ABI as one self-contained header, with compile-time offset checks.
//
// RECONSTRUCTED / OURS: a port reference for renderer DLLs (d_ren, the SDL3 port). It is not compiled into any
// strict-verified unit; docs/seed_pass/renderer_port_abi.md gives the per-field confidence and evidence. Names
// follow that document (ours unless marked there). Only fields a renderer reads or writes are named; the rest
// is padding of the proven size. Pointers are 32-bit; build for a 32-bit target.
#ifndef LT1_PORT_ABI_H
#define LT1_PORT_ABI_H

#include <stddef.h>

#define LT1P_CHECK(type, member, off)   typedef char lt1p_off_##type##_##member[(offsetof(type, member) == (off)) ? 1 : -1];
#define LT1P_SIZE(type, size)           typedef char lt1p_size_##type[(sizeof(type) == (size)) ? 1 : -1];

typedef unsigned int    lt1_u32;
typedef unsigned short  lt1_u16;
typedef unsigned char   lt1_u8;

struct LT1Vector   { float x, y, z; };
struct LT1Rotation { float x, y, z, w; };
struct LT1Matrix   { float m[4][4]; };               // row-major, translation in m[0..2][3]
struct LT1Plane    { LT1Vector m_Normal; float m_Dist; };
struct LT1Rect     { int left, top, right, bottom; };
struct LT1Link     { LT1Link *m_pPrev, *m_pNext; void *m_pData; };
struct LT1List     { lt1_u32 m_nElements; LT1Link m_Head; };

struct LT1SharedTexture;
struct LT1DEPalette;
struct LT1MainWorld;
struct LT1DObject;

// ---------------------------------------------------------------- interface
struct LT1RMode
{
    int             m_bHardware;            // +0x000
    char            m_RenderDLL[200];       // +0x004
    char            m_InternalName[100];    // +0x0cc
    char            m_Description[100];     // +0x130
    lt1_u32         m_Width, m_Height, m_BitDepth;  // +0x194
    LT1RMode        *m_pNext;               // +0x1a0
};
LT1P_SIZE(LT1RMode, 0x1a4)

struct LT1RenderStructInit
{
    LT1RMode        m_Mode;                 // +0x000
    void            *m_hWnd;                // +0x1a4 HWND
};
LT1P_CHECK(LT1RenderStructInit, m_hWnd, 0x1a4)

struct LT1BlitRequest
{
    void            *m_hBuffer;             // +0x00 the renderer's surface
    lt1_u32         m_BlitOptions;          // +0x04 bit 0: transparent
    lt1_u32         m_TransparentColor;     // +0x08
    LT1Rect         *m_pSrcRect;            // +0x0c
    LT1Rect         *m_pDestRect;           // +0x10
};
LT1P_SIZE(LT1BlitRequest, 0x14)

struct LT1RenderContextInit { LT1MainWorld *m_pMainWorld; };     // one pointer (d_ren X01)

struct LT1GlobalPanInfo
{
    LT1SharedTexture *m_pTexture;           // +0x00
    float           m_xOffset, m_zOffset;   // +0x04
    float           m_xScale, m_zScale;     // +0x0c
};
LT1P_SIZE(LT1GlobalPanInfo, 0x14)

struct LT1RenderStruct
{
    // Engine callbacks (r_InitRenderStruct, Client.exe 0x44e50).
    void            *(*GetAttachmentObject)(void *pParent, void *pAttachment);     // +0x00
    void            *(*GetTexture)(LT1SharedTexture *pTexture, void *pOut);       // +0x04
    void            (*FreeTexture)(LT1SharedTexture *pTexture);                   // +0x08
    LT1DEPalette    *(*DLinkToPalette)(LT1Link *pLink);                           // +0x0c
    void            *(*GetPaletteColours)(LT1DEPalette *pPalette);                // +0x10
    void            *(*GetPaletteRenderData)(LT1DEPalette *pPalette);             // +0x14
    void            (*SetPaletteRenderData)(LT1DEPalette *pPalette, void *pData); // +0x18
    void            (*RunConsoleString)(char *pStr);                              // +0x1c
    void            (*CPrint)(char *pMsg, ...);                                   // +0x20
    void            *(*GetConsoleVar)(char *pName);                               // +0x24
    float           (*GetVarValueFloat)(void *hVar);                              // +0x28
    char            *(*GetVarValueString)(void *hVar);                            // +0x2c
    void            (*UnknownFunc_5)();     // +0x30 empty in release; called between object queues
    lt1_u32         m_Width, m_Height;      // +0x34
    int             m_bInitted;             // +0x3c
    lt1_u32         m_SceneTextureMemory, m_SceneLightmapMemory;    // +0x40
    lt1_u32         m_TextureMemory, m_MPTextureMemorySaved;        // +0x48
    void            *m_Slots[34];           // +0x50 .. +0xd4 renderer slots (docs table)
    lt1_u32         m_UnknownD8;            // +0xd8
    LT1SharedTexture *m_pEnvMapTexture;     // +0xdc
    LT1GlobalPanInfo m_GlobalPans[2];       // +0xe0 GLOBALPAN_SKYSHADOW, GLOBALPAN_FOGLAYER
    void            *m_hRenderDLL;          // +0x108
    void            *m_PaletteList;         // +0x10c
};
LT1P_CHECK(LT1RenderStruct, UnknownFunc_5, 0x30)
LT1P_CHECK(LT1RenderStruct, m_Width, 0x34)
LT1P_CHECK(LT1RenderStruct, m_TextureMemory, 0x48)
LT1P_CHECK(LT1RenderStruct, m_Slots, 0x50)
LT1P_CHECK(LT1RenderStruct, m_UnknownD8, 0xd8)
LT1P_CHECK(LT1RenderStruct, m_GlobalPans, 0xe0)
LT1P_CHECK(LT1RenderStruct, m_hRenderDLL, 0x108)
LT1P_SIZE(LT1RenderStruct, 0x110)

// Renderer slot indices into m_Slots (offset = 0x50 + 4 * index).
enum LT1RenderSlot
{
    LT1RS_Init, LT1RS_Term, LT1RS_SetSoftSky, LT1RS_BindTexture, LT1RS_UnbindTexture, LT1RS_QueryDeletePalette,
    LT1RS_SetMasterPalette, LT1RS_CreateContext, LT1RS_DeleteContext, LT1RS_Clear, LT1RS_Start3D, LT1RS_End3D,
    LT1RS_IsIn3D, LT1RS_StartOptimized2D, LT1RS_EndOptimized2D, LT1RS_IsInOptimized2D, LT1RS_RenderScene,
    LT1RS_RenderCommand, LT1RS_GetHook, LT1RS_SwapBuffers, LT1RS_GetInfoFlags, LT1RS_GetBufferFormat,
    LT1RS_CreateSurface, LT1RS_DeleteSurface, LT1RS_GetSurfaceInfo, LT1RS_LockSurface, LT1RS_UnlockSurface,
    LT1RS_OptimizeSurface, LT1RS_UnoptimizeSurface, LT1RS_LockScreen, LT1RS_UnlockScreen, LT1RS_BlitToScreen,
    LT1RS_MakeScreenShot, LT1RS_ReadConsoleVariables, LT1RS_Count
};
typedef char lt1p_slotcount[(LT1RS_Count == 34) ? 1 : -1];

struct LT1SkyDef { LT1Vector m_Min, m_Max, m_ViewMin, m_ViewMax; };

struct LT1ModelHookData
{
    LT1DObject      *m_hObject;             // +0x00
    lt1_u32         m_Flags;                // +0x04 MHF_*
    lt1_u32         m_ObjectFlags;          // +0x08
    LT1Vector       *m_LightAdd;            // +0x0c
};

#define LT1_DRAWMODE_NORMAL      1
#define LT1_DRAWMODE_OBJECTLIST  2

struct LT1SceneDesc
{
    int             m_DrawMode;             // +0x00
    lt1_u32         *m_pTicks[6];           // +0x04 objects, models, sprites, world models, particles, polygrids
    LT1Vector       m_GlobalModelLightAdd;  // +0x1c console "ModelAdd"
    LT1Vector       m_GlobalModelDirAdd;    // +0x28 console "ModelDirAdd"
    void            *m_pRenderContext;      // +0x34 MainWorld +0xc8
    LT1Vector       m_GlobalLightColor;     // +0x38 copied but never read by d3d.ren
    LT1Vector       m_GlobalLightDir;       // +0x44 copied but never read by d3d.ren
    LT1Vector       m_GlobalLightScale;     // +0x50
    LT1Vector       m_GlobalLightAdd;       // +0x5c camera light add
    float           m_FrameTime;            // +0x68
    lt1_u16         m_FrameCode;            // +0x6c
    lt1_u16         m_Pad6E;
    LT1SkyDef       m_SkyDef;               // +0x70
    LT1DObject      **m_SkyObjects;         // +0xa0
    int             m_nSkyObjects;          // +0xa4
    LT1Rect         m_Rect;                 // +0xa8
    float           m_xFov, m_yFov;         // +0xb8
    float           m_FarZ;                 // +0xc0
    LT1Vector       m_Pos;                  // +0xc4
    LT1Rotation     m_Rotation;             // +0xd0
    LT1DObject      **m_pObjectList;        // +0xe0
    int             m_ObjectListSize;       // +0xe4
    void            (*m_ModelHookFn)(LT1ModelHookData *pData, void *pUser);    // +0xe8
    void            *m_ModelHookUser;       // +0xec
};
LT1P_CHECK(LT1SceneDesc, m_GlobalModelLightAdd, 0x1c)
LT1P_CHECK(LT1SceneDesc, m_pRenderContext, 0x34)
LT1P_CHECK(LT1SceneDesc, m_GlobalLightScale, 0x50)
LT1P_CHECK(LT1SceneDesc, m_FrameTime, 0x68)
LT1P_CHECK(LT1SceneDesc, m_SkyDef, 0x70)
LT1P_CHECK(LT1SceneDesc, m_SkyObjects, 0xa0)
LT1P_CHECK(LT1SceneDesc, m_Rect, 0xa8)
LT1P_CHECK(LT1SceneDesc, m_Pos, 0xc4)
LT1P_CHECK(LT1SceneDesc, m_Rotation, 0xd0)
LT1P_CHECK(LT1SceneDesc, m_pObjectList, 0xe0)
LT1P_CHECK(LT1SceneDesc, m_ModelHookFn, 0xe8)
LT1P_SIZE(LT1SceneDesc, 0xf0)

// ---------------------------------------------------------------- world
struct LT1Surface;
struct LT1WorldPoly;
struct LT1Leaf;
struct LT1WorldBsp;

struct LT1SPolyVertex
{
    LT1Vector       *m_pPoint;              // +0x00
    float           m_U, m_V;               // +0x04 texels
    float           m_LMU, m_LMV;           // +0x0c renderer-written
    lt1_u8          m_Color[4];             // +0x14 b, g, r, a
};
LT1P_SIZE(LT1SPolyVertex, 0x18)

struct LT1Surface
{
    LT1Vector       O, P, Q;                // +0x00
    LT1Vector       m_LMVecs[3];            // +0x24
    LT1SharedTexture *m_pTexture;           // +0x48
    LT1Plane        *m_pPlane;              // +0x4c
    lt1_u32         m_Flags;                // +0x50 SURF_*
    lt1_u16         m_TextureFlags;         // +0x54
    lt1_u16         m_iTexture;             // +0x56
    lt1_u16         m_iFirstPoly;           // +0x58
    lt1_u8          m_bNoFastNodes, m_Unknown5B;
};
LT1P_CHECK(LT1Surface, m_pTexture, 0x48)
LT1P_CHECK(LT1Surface, m_Flags, 0x50)
LT1P_SIZE(LT1Surface, 0x5c)

struct LT1WorldPoly
{
    LT1Vector       m_Center;               // +0x00
    float           m_Radius;               // +0x0c
    LT1Surface      *m_pSurface;            // +0x10
    lt1_u32         m_Unknown14;
    void            *m_pDynamicLights;      // +0x18 renderer chain {next, light}
    lt1_u32         m_Unknown1C;
    LT1Vector       m_LMOrigin;             // +0x20
    void            *m_pLightmapPage;       // +0x2c renderer
    lt1_u8          m_LMX, m_LMY, m_LMWidth, m_LMHeight;   // +0x30 renderer
    lt1_u8          *m_pLightmap;           // +0x34 w, h, then w*h RGB565 words
    lt1_u16         m_iNextPoly;            // +0x38
    lt1_u16         m_Unknown3A;
    lt1_u32         m_LightmapPaged;        // +0x3c renderer
    lt1_u16         m_nVertices;            // +0x40
    lt1_u16         m_nExtraVertices;       // +0x42
    LT1SPolyVertex  m_Vertices[3];          // +0x44 (m_nVertices + m_nExtraVertices)
};
LT1P_CHECK(LT1WorldPoly, m_pSurface, 0x10)
LT1P_CHECK(LT1WorldPoly, m_pDynamicLights, 0x18)
LT1P_CHECK(LT1WorldPoly, m_pLightmap, 0x34)
LT1P_CHECK(LT1WorldPoly, m_nVertices, 0x40)
LT1P_CHECK(LT1WorldPoly, m_Vertices, 0x44)

struct LT1Node
{
    lt1_u32         m_Flags;                // +0x00 NF_IN 1 / NF_OUT 2
    LT1WorldPoly    *m_pPoly;               // +0x04
    LT1Plane        *m_pPlane;              // +0x08
    lt1_u16         m_PlaneType, m_Unknown0E;   // +0x0c
    LT1Leaf         *m_pLeaf;               // +0x10
    LT1WorldBsp     *m_pWorldBsp;           // +0x14
    LT1Vector       m_Center;               // +0x18
    float           m_Radius;               // +0x24
    void            *m_pFastNode;           // +0x28
    LT1Node         *m_Sides[2];            // +0x2c [0] back, [1] front
};
LT1P_SIZE(LT1Node, 0x34)

struct LT1LeafList { lt1_u16 m_PortalID, m_ListSize; lt1_u8 *m_pList; };

struct LT1Leaf
{
    LT1Vector       m_Center;               // +0x00
    float           m_Radius;               // +0x0c
    LT1LeafList     *m_LeafLists;           // +0x10
    LT1Link         m_LeafLinks;            // +0x14 objects in the leaf
    LT1WorldPoly    **m_Polies;             // +0x20
    lt1_u16         m_nPolies, m_Unknown26; // +0x24
    lt1_u32         m_Unknown28;
    lt1_u16         m_nLeafLists, m_Unknown2E;  // +0x2c
};
LT1P_SIZE(LT1Leaf, 0x30)

struct LT1WorldBsp
{
    lt1_u32         m_MemoryUse;            // +0x000
    lt1_u32         m_ClientDataPos;        // +0x004
    LT1Plane        *m_Planes;              // +0x008
    lt1_u32         m_nPlanes;
    LT1Node         *m_Nodes;               // +0x010
    lt1_u32         m_nNodes;
    void            *m_FastNodes;           // +0x018
    lt1_u32         m_nFastNodes;
    LT1Surface      *m_Surfaces;            // +0x020
    lt1_u32         m_nSurfaces;
    LT1LeafList     *m_LeafLists;           // +0x028
    lt1_u32         m_nLeafLists;
    LT1Leaf         *m_Leafs;               // +0x030
    lt1_u32         m_nLeafs;
    LT1WorldPoly    **m_LeafPolies;         // +0x038
    lt1_u32         m_nLeafPolies;
    lt1_u32         m_LeafListDataSize;     // +0x040
    LT1Node         *m_RootNode;            // +0x044
    void            *m_FastRoot;            // +0x048
    LT1WorldPoly    **m_Polies;             // +0x04c
    lt1_u32         m_nPolies;              // +0x050
    float           *m_Points;              // +0x054 4 floats each
    lt1_u32         m_nPoints;
    void            *m_Portals;             // +0x05c 0x24 each
    lt1_u32         m_nPortals;
    char            *m_TextureNameData;     // +0x064
    char            **m_TextureNames;       // +0x068
    lt1_u32         m_nTextures;            // +0x06c
    char            m_WorldName[100];       // +0x070
    lt1_u32         m_Unknown0D4;
    LT1DObject      *m_WorldObjects[2];     // +0x0d8
    LT1Vector       m_MinBox, m_MaxBox;     // +0x0e0
    LT1Vector       m_PosMin, m_PosMax;     // +0x0f8
    lt1_u32         m_WorldInfoFlags;       // +0x110
    lt1_u32         m_Unknown114;
    lt1_u32         m_bLightmapped;         // +0x118
    LT1Vector       m_WorldTranslation;     // +0x11c
    lt1_u8          *m_pLightmapData;       // +0x128
    lt1_u16         m_Index, m_Unknown12E;  // +0x12c 0xffff = main world
    lt1_u8          *m_PolyData;            // +0x130
    lt1_u8          *m_LeafListData;        // +0x134
    lt1_u8          m_PBlockTable[0x30];    // +0x138
};
LT1P_CHECK(LT1WorldBsp, m_RootNode, 0x44)
LT1P_CHECK(LT1WorldBsp, m_Polies, 0x4c)
LT1P_CHECK(LT1WorldBsp, m_WorldName, 0x70)
LT1P_CHECK(LT1WorldBsp, m_WorldTranslation, 0x11c)
LT1P_SIZE(LT1WorldBsp, 0x168)

struct LT1WorldData { LT1WorldBsp *m_pWorldBsp, *m_pOriginalBsp; LT1Link m_Link; };
LT1P_SIZE(LT1WorldData, 0x14)

struct LT1LightTable
{
    lt1_u8          *m_pData;               // +0x00 b, g, r, pad per sample
    lt1_u32         m_nData;
    int             m_Dims[3];              // +0x08
    int             m_DimsMinus1[3];        // +0x14
    int             m_XSizeTimesYSize;      // +0x20
    LT1Vector       m_BlockSize;            // +0x24
    LT1Vector       m_InvBlockSize;         // +0x30
    LT1Vector       m_LookupStart;          // +0x3c
};
LT1P_SIZE(LT1LightTable, 0x48)

struct LT1MainWorld
{
    void            *m_pSurfaceEffects;     // +0x00
    LT1WorldBsp     *m_pWorldBsp;           // +0x04
    lt1_u8          m_FogTable[0x24];       // +0x08
    LT1LightTable   m_LightTable;           // +0x2c
    LT1Vector       m_ExtentsMin, m_ExtentsMax, m_ExtentsDiffInv;  // +0x74
    lt1_u32         m_Unknown98;
    void            *m_pUnknown9C;
    LT1WorldData    **m_WorldModels;        // +0xa0
    lt1_u32         m_nWorldModels;         // +0xa4
    LT1List         m_WorldModelList;       // +0xa8
    char            *m_pInfoString;         // +0xb8
    lt1_u32         m_Unknown0BC[3];
    void            *m_pRenderContext;      // +0xc8 (d_ren X02)
};
LT1P_CHECK(LT1MainWorld, m_LightTable, 0x2c)
LT1P_CHECK(LT1MainWorld, m_WorldModels, 0xa0)
LT1P_CHECK(LT1MainWorld, m_pRenderContext, 0xc8)
LT1P_SIZE(LT1MainWorld, 0xcc)

// ---------------------------------------------------------------- textures
struct LT1SharedTexture
{
    lt1_u32         m_Unknown00;
    struct LT1TextureData *m_pEngineData;   // +0x04
    void            *m_pRenderData;         // +0x08 renderer-owned (0 = not bound)
    lt1_u32         m_Unknown0C[3];
    void            *m_pRendererQueue;      // +0x18 renderer-owned in d3d.ren
    lt1_u32         m_Unknown1C;
    void            *m_pFile;               // +0x20
};
LT1P_CHECK(LT1SharedTexture, m_pRenderData, 0x08)
LT1P_CHECK(LT1SharedTexture, m_pFile, 0x20)

struct LT1TextureMip
{
    lt1_u32         m_Width, m_Height, m_Pitch;     // +0x00
    lt1_u8          *m_Data;                // +0x0c 8-bit palette indices
    lt1_u8          *m_AlphaData;           // +0x10 4-bit alpha mask
};
LT1P_SIZE(LT1TextureMip, 0x14)

struct LT1TextureData
{
    lt1_u32         m_Unknown00;
    lt1_u32         m_ResType, m_Version;   // +0x04
    lt1_u16         m_BaseWidth, m_BaseHeight;  // +0x0c
    lt1_u16         m_nMipmaps;             // +0x10
    lt1_u16         m_Pad12;
    lt1_u32         m_DtxFlags;             // +0x14
    lt1_u32         m_UserFlags;            // +0x18
    lt1_u8          m_TextureGroup;         // +0x1c
    lt1_u8          m_nMipmapsToUse;        // +0x1d
    lt1_u8          m_AlphaCutoff;          // +0x1e bit 7 valid; soft.ren alpha test only
    lt1_u8          m_AlphaAverage;         // +0x1f soft.ren only
    lt1_u8          m_Unknown20[4];
    lt1_u32         m_Unknown24;
    LT1Link         m_Link;                 // +0x28
    lt1_u32         m_AllocSize;            // +0x34
    LT1DEPalette    *m_pPalette;            // +0x38
    void            *m_Unknown3C;
    LT1SharedTexture *m_pSharedTexture;     // +0x40
    lt1_u32         m_Flags;                // +0x44
    LT1TextureMip   m_Mips[4];              // +0x48
};
LT1P_CHECK(LT1TextureData, m_DtxFlags, 0x14)
LT1P_CHECK(LT1TextureData, m_AlphaCutoff, 0x1e)
LT1P_CHECK(LT1TextureData, m_Unknown24, 0x24)
LT1P_CHECK(LT1TextureData, m_pPalette, 0x38)
LT1P_CHECK(LT1TextureData, m_Mips, 0x48)

struct LT1DEPalette
{
    LT1Link         m_Link;                 // +0x00
    void            *m_pRenderData;         // +0x0c
    lt1_u32         m_Keys[2];              // +0x10
    lt1_u8          m_Colors[256][4];       // +0x18 (unused/a, r, g, b)
};
LT1P_CHECK(LT1DEPalette, m_Colors, 0x18)

// ---------------------------------------------------------------- objects
struct LT1DObject
{
    LT1Link         m_WTLink;               // +0x00
    lt1_u8          m_Unknown0C[0x0c];
    void            *m_pBspLinks;           // +0x18
    lt1_u8          m_Unknown1C[0x0c];
    lt1_u32         m_Flags;                // +0x28 FLAG_*
    lt1_u32         m_UserFlags;            // +0x2c
    lt1_u8          m_ColorR, m_ColorG, m_ColorB, m_ColorA;    // +0x30
    void            *m_Attachments;         // +0x34
    LT1Vector       m_Pos;                  // +0x38
    LT1Rotation     m_Rotation;             // +0x44
    LT1Vector       m_Scale;                // +0x54
    float           m_Radius;               // +0x60
    float           m_Unknown64;
    lt1_u16         m_ObjectID;             // +0x68
    lt1_u16         m_SerializeID;          // +0x6a
    lt1_u16         m_WTFrameCode;          // +0x6c
    signed char     m_ObjectType;           // +0x6e OT_*
    lt1_u8          m_BPriority;            // +0x6f
    void            *m_pUserData;           // +0x70
    lt1_u8          m_Unknown74[0x11c - 0x74];
    lt1_u16         m_ClientFlags;          // +0x11c
    lt1_u8          m_Unknown11E[6];
    void            *sd;                    // +0x124
};
LT1P_CHECK(LT1DObject, m_Flags, 0x28)
LT1P_CHECK(LT1DObject, m_ColorR, 0x30)
LT1P_CHECK(LT1DObject, m_Pos, 0x38)
LT1P_CHECK(LT1DObject, m_Scale, 0x54)
LT1P_CHECK(LT1DObject, m_ObjectType, 0x6e)
LT1P_SIZE(LT1DObject, 0x128)

enum { LT1_OT_NORMAL, LT1_OT_MODEL, LT1_OT_WORLDMODEL, LT1_OT_SPRITE, LT1_OT_LIGHT, LT1_OT_CAMERA,
       LT1_OT_PARTICLESYSTEM, LT1_OT_POLYGRID, LT1_OT_LINESYSTEM, LT1_OT_CONTAINER };

struct LT1AnimTracker
{
    lt1_u8          m_Unknown00[0x0c];
    void            *m_StringKeyCallback;   // +0x0c
    void            *m_pUserData;           // +0x10
    void            *m_pModel;              // +0x14
    lt1_u32         m_CurKey;               // +0x18
    lt1_u16         m_Flags;                // +0x1c AT_*
    lt1_u16         m_InterpolationMS;      // +0x1e 0xffff = not interpolating
    void            *m_pPrevAnim;           // +0x20
    void            *m_pPrevFrame;          // +0x24
    lt1_u32         m_PrevTime;             // +0x28
    lt1_u32         m_PrevFrameIndex;       // +0x2c
    void            *m_pCurAnim;            // +0x30
    void            *m_pCurFrame;           // +0x34
    lt1_u32         m_CurTime;              // +0x38 ms
    lt1_u32         m_CurFrameIndex;        // +0x3c
    float           m_Percent;              // +0x40 pose blend t
};
LT1P_SIZE(LT1AnimTracker, 0x44)

struct LT1ModelInstance
{
    LT1DObject      m_Object;               // +0x000
    LT1SharedTexture *m_pSkin;              // +0x128
    LT1AnimTracker  m_AnimTracker;          // +0x12c
    lt1_u8          m_Unknown170[0x0c];
    lt1_u8          *m_HiddenNodes;         // +0x17c 0xff-terminated
};
LT1P_CHECK(LT1ModelInstance, m_AnimTracker, 0x12c)
LT1P_CHECK(LT1ModelInstance, m_HiddenNodes, 0x17c)

struct LT1ModelVertex
{
    float           m_Pos[3];               // +0x00
    float           m_U, m_V;               // +0x0c
    signed char     m_Normal[3];            // +0x14 /127
    lt1_u8          m_NodeIndex;            // +0x17
    lt1_u16         m_Remap[2];             // +0x18 role open
};
LT1P_SIZE(LT1ModelVertex, 0x1c)

struct LT1NodeKeyFrame { LT1Vector m_Translation; LT1Rotation m_Quat; };
LT1P_SIZE(LT1NodeKeyFrame, 0x1c)

struct LT1WorldModelInstance
{
    LT1DObject      m_Object;               // +0x000
    LT1WorldData    *m_pWorldData;          // +0x128
    LT1Matrix       m_Transform;            // +0x12c local -> world
    LT1Matrix       m_BackTransform;        // +0x16c world -> local
};
LT1P_CHECK(LT1WorldModelInstance, m_Transform, 0x12c)
LT1P_CHECK(LT1WorldModelInstance, m_BackTransform, 0x16c)
LT1P_SIZE(LT1WorldModelInstance, 0x1ac)

struct LT1DynamicLight { LT1DObject m_Object; float m_LightRadius; };      // colour = DObject +0x30, pos +0x38
LT1P_CHECK(LT1DynamicLight, m_LightRadius, 0x128)

struct LT1PSParticle
{
    LT1Vector       m_Velocity;             // +0x00
    LT1Vector       m_Color;                // +0x0c 0..255
    LT1PSParticle   *m_pNext;               // +0x18
    LT1Vector       m_Pos;                  // +0x1c
    float           m_Lifetime;             // +0x28
    LT1PSParticle   *m_pPrev;               // +0x2c
};
LT1P_SIZE(LT1PSParticle, 0x30)

struct LT1ParticleSystem
{
    LT1DObject      m_Object;               // +0x000
    LT1PSParticle   m_ParticleHead;         // +0x128 (first = m_ParticleHead.m_pNext at +0x140)
    void            *m_pParticleBank;       // +0x158
    LT1SharedTexture *m_pTexture;           // +0x15c
    lt1_u8          m_SoftwareR, m_SoftwareG, m_SoftwareB, m_Pad163;   // +0x160
    lt1_u8          m_Unknown164[0x17c - 0x164];
    LT1Vector       m_SystemCenter;         // +0x17c world space
    float           m_SystemRadius;         // +0x188
    lt1_u8          m_Unknown18C[0x19c - 0x18c];
    lt1_u32         m_nParticles;           // +0x19c
    lt1_u32         m_nChangedParticles;    // +0x1a0
    LT1Vector       m_MinPos, m_MaxPos;     // +0x1a4
    float           m_GravityAccel;         // +0x1bc
    float           m_ParticleRadius;       // +0x1c0
    lt1_u32         m_PSFlags;              // +0x1c4
};
LT1P_CHECK(LT1ParticleSystem, m_pTexture, 0x15c)
LT1P_CHECK(LT1ParticleSystem, m_SystemCenter, 0x17c)
LT1P_CHECK(LT1ParticleSystem, m_nParticles, 0x19c)
LT1P_CHECK(LT1ParticleSystem, m_PSFlags, 0x1c4)

struct LT1PolyGrid
{
    LT1DObject      m_Object;               // +0x000
    signed char     *m_Data;                // +0x128 heights
    lt1_u16         *m_pIndices;            // +0x12c
    void            *m_pSprite;             // +0x130
    lt1_u8          m_SpriteTracker[0x14];  // +0x134 (current frame record at +0x13c)
    LT1SharedTexture *m_pEnvMap;            // +0x148
    float           m_xPan, m_yPan;         // +0x14c
    float           m_xScale, m_yScale;     // +0x154
    lt1_u32         m_nTriangles;           // +0x15c
    lt1_u32         m_nIndices;             // +0x160
    LT1Link         m_LeafLinks;            // +0x164
    lt1_u32         m_Width, m_Height;      // +0x170
    // +0x178 colour table (256 entries)
};
LT1P_CHECK(LT1PolyGrid, m_pEnvMap, 0x148)
LT1P_CHECK(LT1PolyGrid, m_LeafLinks, 0x164)
LT1P_CHECK(LT1PolyGrid, m_Width, 0x170)

struct LT1LineSegment
{
    LT1Vector       m_Start;                // +0x00
    float           m_StartColor[4];        // +0x0c RGBA
    LT1Vector       m_End;                  // +0x1c
    float           m_EndColor[4];          // +0x28 RGBA
    lt1_u32         m_Unknown38[2];
    LT1LineSegment  *m_pNext;               // +0x40
};
LT1P_SIZE(LT1LineSegment, 0x44)

struct LT1LineSystem
{
    LT1DObject      m_Object;               // +0x000
    lt1_u8          m_Unknown128[8];
    LT1LineSegment  m_LineHead;             // +0x130 (first = +0x170; empty when it points back at +0x130)
};
LT1P_CHECK(LT1LineSystem, m_LineHead, 0x130)

struct LT1SpriteInstance
{
    LT1DObject      m_Object;               // +0x000
    lt1_u8          m_Unknown128[4];
    void            *m_pAnimation;          // +0x12c
    void            *m_pFrame;              // +0x130 { LT1SharedTexture* }
    lt1_u8          m_Unknown134[8];
    lt1_u32         m_ClipperPoly;          // +0x13c
};
LT1P_CHECK(LT1SpriteInstance, m_ClipperPoly, 0x13c)

#endif
