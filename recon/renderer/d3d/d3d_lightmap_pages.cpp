// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Blood II 2.1 lightmap page / polygon-lighting unit; verification lives in the immutable search receipt.
// No original source filename is asserted. All local type/member/function labels are OURS.
// Provenance: BINARY_DECOMPILED for target-side field accesses, ordering and formulas;
// SIBLING_SOURCE_GUIDED for the 64x64 page/4x4 occupancy search and world/model traversal
// shape compared with AVP2-Reconstructed unk/10034000.cpp and Ozymandias.
// Shogo Mac r_CopyLMPage/r_SetupLitLightmap corroborate signed rectangular copy inputs;
// the retail D3D placement helpers and their names/boundaries are OURS, binary-guided.
// The typed WORD mask fields preserve the observed layout; original member spelling is unknown.
// Retail AssignWorldPolyLightmap: recovered full native extent 0x37050..0x37670, including padding.
// SDK assignment body is retained verbatim behind D3D_SDK242. SDK call-linked counterparts
// 30ca4/30e30/30e80/312dc/31950 corroborate page lifecycle and layout.
// This recovered source is compiled against both renderer oracles; see publication receipt.
#include "r_slots.h"
#include <math.h>
#include <stddef.h>
#include <string.h>
#include <mmsystem.h>

#define LM_PAGE_SIDE 64
#define LM_PAGE_BYTES 0x2000
#define LM_SURFACE_HAS_LIGHTMAP 0x80
#define LM_SURFACE_NO_DATA 0x1000

struct LightmapPage
{
    uint8 *m_pOccupancy;                 // +0x00, 128-byte one-bit-per-4x4-cell map.
    uint32 m_nUsedTexels;                // +0x04, incremented once for every assigned texel.
    uint32 m_MemoryBytes;                // +0x08, 0x2000 in the target.
    uint32 m_FrameCode;                   // +0x0c, cached D3D texture frame tag.
    LPDIRECTDRAWSURFACE4 m_pSurface;     // +0x10
    LPDIRECT3DTEXTURE2 m_pTexture;       // +0x14, queried from m_pSurface.
    LightmapPage *m_pNext;               // +0x18
};

// Prefix fields only. The first fields and world pointer are from the measured
// CreateContext/world ABI; +4 is incremented for each successful page insertion.
struct RenderContext
{
    LightmapPage *m_pLightmapPages;       // +0x00
    uint32 m_Unknown04;                   // +0x04; incremented on page insertion, not cleared here.
    void *m_pMainWorld;                   // +0x08
    WORD m_FrameCode;                     // +0x0c
};

struct TextureFormat
{
    DLink m_Link;
    DDPIXELFORMAT m_PixelFormat;          // +0x0c
    uint32 m_ChannelBits[4];
    int m_Shifts[20];                     // +0x3c; RGB565 pairs at +0x5c..+0x70.
#ifdef D3D_SDK242
    WORD m_Masks[4];
#else
    // OURS field labels: native WORD loads at 0x8c, 0x8e, 0x90, 0x92.
    WORD m_RMask, m_GMask, m_BMask, m_AMask;
#endif
    int m_b1555;                          // +0x94
    int m_b565;                           // +0x98
};

struct Surface
{
    uint8 m_Unknown00[0x24];
    DVector m_LMVecs[3];                  // +0x24, +0x30, +0x3c; serialized by the engine.
    void *m_pTexture;                     // +0x48
    struct LightmapPlane *m_pPlane;       // +0x4c
    uint32 m_Flags;                       // +0x50; bit 0x80 is read/cleared by the target.
};

struct LightLink;
struct SPolyVertex
{
    DVector *m_pPoint;                    // +0x00
    float m_U;                            // +0x04
    float m_V;                            // +0x08
    float m_LMU;                          // +0x0c
    float m_LMV;                          // +0x10
    uint8 m_Color[4];                     // +0x14
};

struct WorldPoly
{
    uint8 m_Unknown00[0x10];
    Surface *m_pSurface;                  // +0x10
    uint32 m_Unknown14;
    LightLink *m_pDynamicLights;          // +0x18 (world-light pass also observes this chain).
    uint32 m_Unknown1c;
    DVector m_LightmapOrigin;             // +0x20
    LightmapPage *m_pLightmapPage;        // +0x2c
    uint8 m_LMX, m_LMY, m_LMWidth, m_LMHeight; // +0x30..+0x33
    uint8 *m_pLightmapSource;             // +0x34: width, height, then WORD texels.
    WORD m_iNextPoly;
    WORD m_Unknown3a;
    uint32 m_LightmapProcessed;           // +0x3c one-shot guard set by assignment.
    WORD m_nVertices;                     // +0x40
    WORD m_nExtraVertices;                // +0x42
    SPolyVertex m_Vertices[1];            // +0x44, 0x18-byte records.
};

struct WorldLMVertex
{
    float m_X, m_Y, m_Z;                  // +0x00..+0x08
    uint32 m_Unknown0c;
    union { uint32 m_Diffuse; uint8 m_Color[4]; }; // +0x10
    float m_U, m_V;                       // +0x14, +0x18
    float m_LMU, m_LMV;                   // +0x1c, +0x20
};

struct LightmapPlane
{
    DVector m_Normal;
    float m_Distance;
};

struct LightLink
{
    LightLink *m_pNext;
    void *m_pLight;
};

struct DynamicLight
{
    uint8 m_Unknown00[0x30];
    uint8 m_Color[3];                     // +0x30..+0x32; accumulated into output RGB.
    uint8 m_Unknown33[5];
    DVector m_Position;                   // +0x38
    uint8 m_Unknown44[0xe4];
    float m_Radius;                       // +0x128
};

struct Leaf
{
    uint8 m_Unknown00[0x20];
    WorldPoly **m_ppPolies;               // +0x20
    WORD m_nPolies;                       // +0x24
    WORD m_Unknown26;
    uint32 m_Unknown28;
    WORD m_nLeafLists;                    // +0x2c
    WORD m_Unknown2e;
};

struct WorldBsp
{
    uint8 m_Unknown00[0x2c];
    uint32 m_nLeafLists;                  // +0x2c, selects the leaf-walk path.
    Leaf *m_pLeafs;                        // +0x30
    uint32 m_nLeafs;                      // +0x34
    uint8 m_Unknown38[0x14];
    WorldPoly **m_ppPolies;               // +0x4c
    uint32 m_nPolies;                     // +0x50
};

struct LightmapWorldModel
{
    uint32 m_Unknown00;
    WorldBsp *m_pOriginalBsp;             // +0x04
};

struct LightmapWorldModelLink
{
    LightmapWorldModelLink *m_pPrevious;
    LightmapWorldModelLink *m_pNext;
    LightmapWorldModel *m_pData;
};

struct TagDLink;
struct LTObject;
extern void r_CollectVisibleObjects(TagDLink *, LTObject ***, uint32 *); // target 0x100407e0.
static int d3d_LightmapPortalVisible(void *) { return 1; } // OURS: the target uses the unconditional-true callback.
// d3d_SetSoftSky, declared by r_slots.h, is the existing empty D3D callback at +1d170.

// Genuine shared VisitPVS defaults, also used by strict r_VLTagPolies.
// Provider: common/visit_pvs.cpp; Shogo Linux retains both global identities.
// The original context identity is VisitPVSRequest; TagDrawContext and its member labels remain OURS.
extern void DummyIterateObject(LTObject *, uint32);
extern void DummyIterateLeaf(Leaf *, uint32);

struct TagDrawContext
{
    // OURS: the inline default constructor native expands for each leaf context (0x36df5..0x36e1c: no leaf, no
    // BSP, the empty callback for the first two slots, the visible-object collector and the always-true portal test);
    // r_VLTagPolies (world_visibility.cpp) starts from the same defaults.
#ifdef D3D_SDK242
    TagDrawContext()
    {
        m_pCallbacks[0] = (void *)d3d_SetSoftSky;
        m_pCallbacks[1] = (void *)d3d_SetSoftSky;
        m_pCallbacks[2] = (void *)r_CollectVisibleObjects;
        m_pCallbacks[3] = (void *)d3d_LightmapPortalVisible;
        m_Unknown18 = 0;
        m_pWorldBsp = 0;
        m_pStartLeaf = 0;
    }
#else
    TagDrawContext()
    {
        m_pStartLeaf = 0;
        m_pWorldBsp = 0;
        m_ObjectCallback = DummyIterateObject;
        m_LeafCallback = DummyIterateLeaf;
        m_AddObjects = r_CollectVisibleObjects;
        m_PortalTest = d3d_LightmapPortalVisible;
        m_Unknown18 = 0;
    }
#endif
    void *m_pStartLeaf;                   // +0x00
    WorldBsp *m_pWorldBsp;                 // +0x04
#ifdef D3D_SDK242
    void *m_pCallbacks[4];
#else
    // VisitPVSRequest callback fields; names follow the strict visibility unit.
    void (*m_ObjectCallback)(LTObject *, uint32);
    void (*m_LeafCallback)(Leaf *, uint32);
    void (*m_AddObjects)(TagDLink *, LTObject ***, uint32 *);
    int (*m_PortalTest)(void *);
#endif
    uint32 m_Unknown18;                   // +0x18
    WORD m_FrameCode;                     // +0x1c
};

// OURS: the word whose address the page-in passes as the second argument of d3d_AssignWorldPolyLightmap (and
// publishes for the leaf callback); native zeroes it on entry (0x36c3f) and the callee never reads it.
struct LightmapPageInState
{
    uint32 m_Unknown00;
};

extern TextureFormat *g_TextureFormats[5]; // FORMAT_LIGHTMAP is index 4, target pointer at 0x1005357c.
extern int g_LightmapTextureStage;        // target global 0x10053078.
#ifdef D3D_SDK242
extern float g_LightmapUVScale[2];        // SDK target's stage scale in d3d_texture.cpp.
#define LM_UV_SCALE_U g_LightmapUVScale[0]
#define LM_UV_SCALE_V g_LightmapUVScale[1]
#else
extern float g_TextureUVScale[2][2];      // B2.1 stage-1 scale at 0x10053558/0x1005355c.
#define LM_UV_SCALE_U g_TextureUVScale[1][0]
#define LM_UV_SCALE_V g_TextureUVScale[1][1]
#endif
struct FramePackedColor { uint8 b, g, r, a; };
extern FramePackedColor g_FrameLightColorPacked; // common_draw global at 0x10052a18.
uint32 g_LightmapPageCounter;     // target global 0x10054efc: +=0x2000 per inserted page.
uint32 g_LightmapMetric0;         // target global 0x10054ef8; bucketed texel-byte metric.
uint32 g_LightmapMetric1;         // target global 0x10054f00; source texel bytes.
extern int g_nLightTests;                 // common_draw global at 0x100529fc.
extern void r_RenderWorldBlocks(TagDrawContext *pContext); // verified target at 0x10040860.

RenderContext *g_pPageInRenderContext; // target callback context at 0x10054ef4.
LightmapPageInState *g_pPageInDrawContext; // target stack-state pointer at 0x10054ef0.
#ifdef D3D_SDK242
static const uint32 g_LightmapBucketSizes[4] = {2, 4, 8, 16};
#else
// OURS label; native retail 0x4ea90 is writable .data, outside the float pool.
static uint32 g_LightmapBucketSizes[4] = {2, 4, 8, 16};
#endif // values compared at 0x1004ea90; local view only.

typedef char LightmapPageSizeCheck[sizeof(LightmapPage) == 0x1c ? 1 : -1];
typedef char LightmapPageSurfaceOffsetCheck[offsetof(LightmapPage, m_pSurface) == 0x10 ? 1 : -1];
typedef char LightmapPageFrameCodeOffsetCheck[offsetof(LightmapPage, m_FrameCode) == 0x0c ? 1 : -1];
typedef char LightmapPageNextOffsetCheck[offsetof(LightmapPage, m_pNext) == 0x18 ? 1 : -1];
typedef char WorldPolySourceOffsetCheck[offsetof(WorldPoly, m_pLightmapSource) == 0x34 ? 1 : -1];
typedef char WorldPolyPageOffsetCheck[offsetof(WorldPoly, m_pLightmapPage) == 0x2c ? 1 : -1];
typedef char WorldPolyVerticesOffsetCheck[offsetof(WorldPoly, m_Vertices) == 0x44 ? 1 : -1];
typedef char SurfacePlaneOffsetCheck[offsetof(Surface, m_pPlane) == 0x4c ? 1 : -1];
typedef char SurfaceFlagsOffsetCheck[offsetof(Surface, m_Flags) == 0x50 ? 1 : -1];
typedef char SPolyVertexSizeCheck[sizeof(SPolyVertex) == 0x18 ? 1 : -1];
typedef char WorldLMVertexSizeCheck[sizeof(WorldLMVertex) == 0x24 ? 1 : -1];
typedef char TagDrawContextFrameOffsetCheck[offsetof(TagDrawContext, m_FrameCode) == 0x1c ? 1 : -1];

static int d3d_IsLMCellOccupied(const LightmapPage *pPage, uint32 x, uint32 y)
{
    uint32 cell = (y >> 2) * 0x40 + (x >> 2);
#ifdef D3D_SDK242
    return (pPage->m_pOccupancy[cell >> 3] & (1u << (cell & 7))) != 0;
#else
    return pPage->m_pOccupancy[cell >> 3] & (1u << (cell & 7));
#endif
}

#ifdef D3D_SDK242
// First-fit placement, with a first-cell rejection followed by a full 4x4-cell scan.
static int d3d_FindLightmapRect(RenderContext *pContext, uint32 width, uint32 height,
                                uint32 *pX, uint32 *pY, LightmapPage **ppPage)
{
    const uint32 area = width * height;
    for (LightmapPage *pPage = pContext->m_pLightmapPages; pPage; pPage = pPage->m_pNext)
    {
        // Target's observed early-reject uses occupied texels as a lower-bound check for the requested area.
        // The comparison may look counterintuitive, but it is retained as a target-native quirk.
        if (pPage->m_nUsedTexels < area)
            continue;
        for (uint32 y = 0; y < 0x41 - height; y += 4)
        {
            for (uint32 x = 0; x < 0x41 - width; x += 4)
            {
                if (d3d_IsLMCellOccupied(pPage, x, y))
                    continue;
                int freeRect = 1;
                for (uint32 dx = 0; dx < width && freeRect; dx += 4)
                    for (uint32 dy = 0; dy < height; dy += 4)
                        if (d3d_IsLMCellOccupied(pPage, x + dx, y + dy))
                        {
                            freeRect = 0;
                            break;
                        }
                if (freeRect)
                {
                    *pX = x;
                    *pY = y;
                    *ppPage = pPage;
                    return 1;
                }
            }
        }
    }
    return 0;
}

#else
// OURS name/boundary: native first-fit candidate validation, on absolute page coordinates.
static int d3d_IsLightmapRectFree(const LightmapPage *pPage, uint32 x, uint32 y, uint32 width, uint32 height)
{
    int result=1;
    if(width > 0)
    {
        uint32 testX=0;
        do
        {
            for(uint32 testY=0; testY<height; testY+=4)
                if(d3d_IsLMCellOccupied(pPage,x+testX,y+testY))
                {
                    result=0;
                    goto tested;
                }
            testX+=4;
        } while(testX<width);
    }
    else return result;
tested:
    return result;
}

static int d3d_FindLightmapRect(RenderContext *pContext, uint32 width, uint32 height,
                                int *pX, int *pY, LightmapPage **ppPage)
{
    const uint32 area=height*width;
    for(LightmapPage *pPage=pContext->m_pLightmapPages; pPage; pPage=pPage->m_pNext)
    {
        if(pPage->m_nUsedTexels < area) continue;
        for(uint32 y=0; y < 0x41-height; y+=4)
            for(uint32 x=0; x < 0x41-width; x+=4)
                if(!d3d_IsLMCellOccupied(pPage, x, y))
                {
                    if(d3d_IsLightmapRectFree(pPage,x,y,width,height))
                    {
                        *pX=x; *pY=y; *ppPage=pPage;
                        return 1;
                    }
                }
    }
    return 0;
}

#endif

LightmapPage *d3d_CreateLightmapPage(RenderContext *pContext)
{
    LightmapPage *pPage = (LightmapPage *)dalloc_z(sizeof(LightmapPage));
    if (!pPage)
        return 0;

    pPage->m_pOccupancy = (uint8 *)dalloc_z(0x80);
    if (!pPage->m_pOccupancy)
    {
        dfree(pPage);
        return 0;
    }

    pPage->m_MemoryBytes = LM_PAGE_BYTES;

    DDSURFACEDESC2 desc;
    memset(&desc, 0, sizeof(desc));
    desc.dwWidth = LM_PAGE_SIDE;
    desc.dwHeight = LM_PAGE_SIDE;
    desc.dwSize = sizeof(desc);
    desc.dwTextureStage = g_LightmapTextureStage;
    desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_TEXTURESTAGE;
    desc.ddsCaps.dwCaps = 0x1000;
    desc.ddsCaps.dwCaps2 = 0x14;
    memcpy(&desc.ddpfPixelFormat, &g_TextureFormats[4]->m_PixelFormat, sizeof(desc.ddpfPixelFormat));

    if (g_pDirectDraw->CreateSurface(&desc, &pPage->m_pSurface, 0) != DD_OK)
    {
        dfree(pPage->m_pOccupancy);
        dfree(pPage);
        AddDebugMessage(4, "Unable to create (%dx%d) lightmap page.", LM_PAGE_SIDE, LM_PAGE_SIDE);
        return 0;
    }

    if (pPage->m_pSurface->QueryInterface(IID_IDirect3DTexture2, (void **)&pPage->m_pTexture) != DD_OK)
    {
        pPage->m_pSurface->Release();
        dfree(pPage->m_pOccupancy);
        dfree(pPage);
        AddDebugMessage(4, "Unable to create (%dx%d) lightmap page.", LM_PAGE_SIDE, LM_PAGE_SIDE);
        return 0;
    }

    pPage->m_pNext = pContext->m_pLightmapPages;
    ++pContext->m_Unknown04;
    pContext->m_pLightmapPages = pPage;
    g_LightmapPageCounter += LM_PAGE_BYTES;
    g_pStruct->m_TextureMemory += pPage->m_MemoryBytes;
    return pPage;
}

static void d3d_ForgetPageOccupancy(LightmapPage *pPage)
{
    for (; pPage; pPage = pPage->m_pNext)
    {
        if (pPage->m_pOccupancy)
        {
            dfree(pPage->m_pOccupancy);
            pPage->m_pOccupancy = 0;
        }
    }
}

static void d3d_MarkLightmapRect(LightmapPage *pPage, uint32 x, uint32 y,
                                 uint32 width, uint32 height)
{
    for (uint32 row = 0; row < height; ++row)
    {
        for (uint32 col = 0; col < width; ++col)
        {
            uint32 cell = ((row + y) >> 2) * 0x40 + ((col + x) >> 2);
            pPage->m_pOccupancy[cell >> 3] |= (uint8)(1u << (cell & 7));
            ++pPage->m_nUsedTexels;
        }
    }
}

#ifdef D3D_SDK242
static void d3d_ConvertLightmapTexel(WORD source, const TextureFormat *pFormat, WORD *pDest)
{
    if (pFormat->m_b565)
    {
        *pDest = source;
        return;
    }
    uint32 red = (((source >> pFormat->m_Shifts[8]) << pFormat->m_Shifts[9]) & pFormat->m_Masks[0]);
    uint32 green = (((source >> pFormat->m_Shifts[10]) << pFormat->m_Shifts[11]) & pFormat->m_Masks[1]);
    uint32 blue = (((source >> pFormat->m_Shifts[12]) << pFormat->m_Shifts[13]) & pFormat->m_Masks[2]);
    *pDest = (WORD)(red | green | blue);
}

#else
static WORD d3d_ConvertLightmapColor(WORD source, const TextureFormat *pFormat)
{
    WORD red=(WORD)(((source >> pFormat->m_Shifts[8]) << pFormat->m_Shifts[9]) & pFormat->m_RMask);
    WORD green=(WORD)(((source >> pFormat->m_Shifts[10]) << pFormat->m_Shifts[11]) & pFormat->m_GMask);
    WORD blue=(WORD)(((source >> pFormat->m_Shifts[12]) << pFormat->m_Shifts[13]) & pFormat->m_BMask);
    return red|green|blue;
}

#endif

#ifdef D3D_SDK242
static void d3d_SetPolyLightmapCoordinates(WorldPoly *pPoly, uint32 x, uint32 y)
{
    Surface *pSurface = pPoly->m_pSurface;
    const DVector *uAxis = &pSurface->m_LMVecs[0];
    const DVector *vAxis = &pSurface->m_LMVecs[1];
    const float scale = 0.015625f;
    const float gridScale = 0.05f;
    const float halfTexel = 0.5f;

    for (uint32 i = 0; i < pPoly->m_nVertices; ++i)
    {
        SPolyVertex *pVertex = (SPolyVertex *)((uint8 *)pPoly + 0x44 + i * 0x18);
        DVector *point = pVertex->m_pPoint;
        float dx = point->x - pPoly->m_LightmapOrigin.x;
        float dy = point->y - pPoly->m_LightmapOrigin.y;
        float dz = point->z - pPoly->m_LightmapOrigin.z;
        float u = (dx * uAxis->x + dy * uAxis->y + dz * uAxis->z) * gridScale + halfTexel + (float)x;
        float v = (dx * vAxis->x + dy * vAxis->y + dz * vAxis->z) * gridScale + halfTexel + (float)y;
        pVertex->m_LMU = u * scale;
        pVertex->m_LMV = v * scale;
    }
}


#endif

#ifndef D3D_SDK242
// OURS name: round the requested dimension to a supported lightmap size.
static uint32 d3d_LightmapBucketSize(uint32 dimension)
{
    for(uint32 i=0; i<4; ++i)
        if(dimension <= g_LightmapBucketSizes[i])
            return g_LightmapBucketSizes[i];
    return g_LightmapBucketSizes[3];
}
#endif

// Applies the lightmap page to one world polygon. The source stream starts with byte width/height,
// followed by width*height 16-bit texels; the assigned rectangle and page pointer are written last.
// The middle parameter is passed by every caller (the page-in draw context) but not read (native 0x37069 overwrites edx).
int d3d_AssignWorldPolyLightmap(RenderContext *pContext, LightmapPageInState *pDraw, WorldPoly *pPoly)
{
#ifdef D3D_SDK242
    (void)pDraw;
    Surface *pSurface = pPoly->m_pSurface;
    if (!(pSurface->m_Flags & LM_SURFACE_HAS_LIGHTMAP))
        return 1;
    if (pPoly->m_LightmapProcessed)
        return 1;
    pPoly->m_LightmapProcessed = 1;

    uint8 *pSource = pPoly->m_pLightmapSource;
    if (!pSource)
    {
        pSurface->m_Flags = (pSurface->m_Flags & ~LM_SURFACE_HAS_LIGHTMAP) | LM_SURFACE_NO_DATA;
        return 1;
    }

    uint32 width = pSource[0];
    uint32 height = pSource[1];
    LightmapPage *pPage = 0;
    uint32 x = 0, y = 0;
    if (!d3d_FindLightmapRect(pContext, width, height, &x, &y, &pPage))
    {
        pPage = d3d_CreateLightmapPage(pContext);
        if (!pPage)
            return 0;
        x = y = 0;
    }

    DDSURFACEDESC2 desc;
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    if (pPage->m_pSurface->Lock(0, &desc, 0x21, 0) != DD_OK)
        return 0;

    TextureFormat *pFormat = g_TextureFormats[4];
    WORD *pSourceTexels = (WORD *)(pSource + 2);
    WORD *pPageTexels = (WORD *)desc.lpSurface;
    uint32 pagePitchWords = (uint32)(desc.lPitch / 2);
    for (uint32 row = 0; row < height; ++row)
    {
        WORD *pDest = pPageTexels + (y + row) * pagePitchWords + x;
        for (uint32 col = 0; col < width; ++col)
            d3d_ConvertLightmapTexel(pSourceTexels[row * width + col], pFormat, &pDest[col]);
    }
    pPage->m_pSurface->Unlock(0);

    d3d_MarkLightmapRect(pPage, x, y, width, height);
    d3d_SetPolyLightmapCoordinates(pPoly, x, y);
    pPoly->m_LMX = (uint8)x;
    pPoly->m_LMY = (uint8)y;
    pPoly->m_LMWidth = (uint8)width;
    pPoly->m_LMHeight = (uint8)height;
    pPoly->m_pLightmapPage = pPage;

    g_LightmapMetric1 += width * height * 2;
    uint32 bucketWidth = 16, bucketHeight = 16;
    for (uint32 i = 0; i < 4; ++i)
    {
        if (width <= g_LightmapBucketSizes[i]) { bucketWidth = g_LightmapBucketSizes[i]; break; }
    }
    for (uint32 j = 0; j < 4; ++j)
    {
        if (height <= g_LightmapBucketSizes[j]) { bucketHeight = g_LightmapBucketSizes[j]; break; }
    }
    g_LightmapMetric0 += bucketWidth * bucketHeight * 2;
    return 1;
#else
    (void)pDraw;
    Surface *pSurface = pPoly->m_pSurface;
    if (!(pSurface->m_Flags & LM_SURFACE_HAS_LIGHTMAP))
        return 1;
    if (pPoly->m_LightmapProcessed)
        return 1;
    pPoly->m_LightmapProcessed = 1;

    TextureFormat *pFormat = g_TextureFormats[4];
    uint8 *pSource = pPoly->m_pLightmapSource;
    if (!pSource)
    {
        pPoly->m_pSurface->m_Flags &= ~LM_SURFACE_HAS_LIGHTMAP;
        pPoly->m_pSurface->m_Flags |= LM_SURFACE_NO_DATA;
        return 1;
    }

    uint32 width = pSource[0];
    uint32 height = pSource[1];
    LightmapPage *pPage;
    int x, y;
    if (!d3d_FindLightmapRect(pContext, width, height, &x, &y, &pPage))
    {
        pPage = d3d_CreateLightmapPage(pContext);
        if (!pPage)
            return 0;
        x = y = 0;
    }

    DDSURFACEDESC2 desc;
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    if (pPage->m_pSurface->Lock(0, &desc, 0x21, 0) != DD_OK)
        return 0;

    int pitch=desc.lPitch >> 1;
    int direct=pFormat->m_b565;
    WORD *pRow=(WORD *)desc.lpSurface+(pitch*y+x);
    WORD *pSourceTexels=(WORD *)(pSource+2);
    WORD *pEnd=pSourceTexels+pSource[1]*pSource[0];
    if(direct)
    {
        while(pSourceTexels < pEnd)
        {
            WORD *pDest=pRow;
            for(uint32 n=pSource[0]; n; --n)
            {
                WORD value=*pSourceTexels;
                ++pSourceTexels;
                *pDest=value;
                ++pDest;
            }
            pRow+=(desc.lPitch >> 1);
        }
    }
    else
    {
        while(pSourceTexels < pEnd)
        {
            WORD *pDest=pRow;
            for(uint32 n=pSource[0]; n; --n)
            {
                WORD value=*pSourceTexels;
                ++pSourceTexels;
                *pDest=d3d_ConvertLightmapColor(value,pFormat);
                ++pDest;
            }
            pRow+=(desc.lPitch >> 1);
        }
    }
    pPage->m_pSurface->Unlock(0);

    for(uint32 row=0; row < pSource[1]; ++row)
        for(uint32 col=0; col < pSource[0]; ++col)
        {
            uint32 cell=((row+y)>>2)*0x40+((col+x)>>2);
            pPage->m_pOccupancy[cell>>3] |= 1u << (cell&7);
            ++pPage->m_nUsedTexels;
        }

    {
    SPolyVertex *pVertex=pPoly->m_Vertices;
    SPolyVertex *pEnd=pVertex+pPoly->m_nVertices+pPoly->m_nExtraVertices;
    for(; pVertex != pEnd; ++pVertex)
    {
        DVector relative;
        VEC_SUB(relative, *pVertex->m_pPoint, pPoly->m_LightmapOrigin);
        pVertex->m_LMU=VEC_DOT(relative,pPoly->m_pSurface->m_LMVecs[0])*0.05f+0.5f;
        pVertex->m_LMV=VEC_DOT(relative,pPoly->m_pSurface->m_LMVecs[1])*0.05f+0.5f;
        pVertex->m_LMU+=(float)x;
        pVertex->m_LMV+=(float)y;
        pVertex->m_LMU*=0.015625f;
        pVertex->m_LMV*=0.015625f;
    }

    }
    pPoly->m_LMX = (uint8)x;
    pPoly->m_LMY = (uint8)y;
    pPoly->m_LMWidth = pPoly->m_pLightmapSource[0];
    pPoly->m_LMHeight = pPoly->m_pLightmapSource[1];

    g_LightmapMetric1 += pSource[0] * pSource[1] * 2;
    uint32 bucketWidth=d3d_LightmapBucketSize(pSource[0]);
    uint32 bucketHeight=d3d_LightmapBucketSize(pSource[1]);
    g_LightmapMetric0 += bucketWidth * bucketHeight * 2;
    pPoly->m_pLightmapPage = pPage;
    return 1;
#endif
}

// The visibility walk calls this with each leaf. As in the target, a failed poly stops this
// leaf callback; the visibility dispatcher has no return channel for a page-allocation failure.
static void d3d_ClearBspPagingTags(WorldBsp *pBsp)
{
    for (uint32 i = 0; i < pBsp->m_nLeafs; ++i)
        *(WORD *)((uint8 *)pBsp->m_pLeafs + i * 0x30 + 0x26) = 0;
    for (uint32 polyIndex = 0; polyIndex < pBsp->m_nPolies; ++polyIndex)
        pBsp->m_ppPolies[polyIndex]->m_LightmapProcessed = 0;
}

static void d3d_ClearBspLightmapPointers(WorldBsp *pBsp)
{
    for (uint32 i = 0; i < pBsp->m_nPolies; ++i)
        pBsp->m_ppPolies[i]->m_pLightmapPage = 0;
}

struct PageInMainWorldView
{
    uint32 m_Unknown00;
    WorldBsp *m_pWorldBsp;
    uint8 m_Unknown08[0xa4];
    LightmapWorldModelLink m_WorldModels;
};

static void d3d_FreeLightmapPageObjects(RenderContext *pContext)
{
    d3d_ForgetPageOccupancy(pContext->m_pLightmapPages);
    LightmapPage *pPage = pContext->m_pLightmapPages;
    while (pPage)
    {
        LightmapPage *pNext = pPage->m_pNext;
        if (pPage->m_pTexture)
            pPage->m_pTexture->Release();
        if (pPage->m_pSurface)
        {
            pPage->m_pSurface->Release();
            g_pStruct->m_TextureMemory -= pPage->m_MemoryBytes;
        }
        dfree(pPage);
        pPage = pNext;
    }
    pContext->m_pLightmapPages = 0;
}

// Target d3d.ren 2.1 0x37670. The RenderContext and engine-world offsets are verified
// in d3d_init.cpp / engine wave 4; names in these local views are ours.
void d3d_FreeLightmapPages(RenderContext *pContext)
{
    d3d_FreeLightmapPageObjects(pContext);
    d3d_ClearBspLightmapPointers(((PageInMainWorldView *)pContext->m_pMainWorld)->m_pWorldBsp);
    LightmapWorldModelLink *pSentinel = &((PageInMainWorldView *)pContext->m_pMainWorld)->m_WorldModels;
    for (LightmapWorldModelLink *pLink = pSentinel->m_pNext; pLink != pSentinel; pLink = pLink->m_pNext)
        d3d_ClearBspLightmapPointers(pLink->m_pData->m_pOriginalBsp);
}

// Target d3d.ren 2.1 0x36be0. The global context is set by d3d_PageInLightmaps before
// r_RenderWorldBlocks invokes this leaf callback.
void d3d_AssignLeafLightmaps(Leaf *pLeaf, uint32 unused)
{
    (void)unused;
    for (uint32 i = 0; i < pLeaf->m_nPolies; ++i)
        if (!d3d_AssignWorldPolyLightmap(g_pPageInRenderContext, g_pPageInDrawContext, pLeaf->m_ppPolies[i]))
            return;
}

// Target d3d.ren 2.1 0x36c30. It builds the main BSP through the visibility walk when
// leaf lists exist, then directly processes each world-model BSP's polygon array.
int d3d_PageInLightmaps(RenderContext *pContext)
{
    LightmapPageInState state;
    WorldBsp *pBsp;
    uint32 startTime;

    state.m_Unknown00 = 0;
    pBsp = ((PageInMainWorldView *)pContext->m_pMainWorld)->m_pWorldBsp;
    g_LightmapMetric0 = 0;
    g_LightmapPageCounter = 0;
    g_LightmapMetric1 = 0;
    startTime = timeGetTime();

    d3d_ClearBspPagingTags(pBsp);

    if (pBsp->m_nLeafLists > 0)
    {
        for (uint32 i = 0; i < pBsp->m_nLeafs; ++i)
        {
            Leaf *pLeaf = (Leaf *)((uint8 *)pBsp->m_pLeafs + i * 0x30);
#ifdef D3D_SDK242
            // OURS form: the context is filled through a pointer (with direct member stores ICL 3.0 frames the
            // per-leaf context below the page-in state; native has it above, 0x36dd5) -- a layout-driven guess.
            TagDrawContext draw, *pDraw = &draw;
            pDraw->m_pStartLeaf = pLeaf;
            g_pPageInRenderContext = pContext;
            pDraw->m_pWorldBsp = pBsp;
            g_pPageInDrawContext = &state;
            pDraw->m_pCallbacks[2] = (void *)r_CollectVisibleObjects;
            pDraw->m_pCallbacks[1] = (void *)d3d_AssignLeafLightmaps;
            r_RenderWorldBlocks(pDraw);
#else
            // Capture the callback user-data context before constructing the per-leaf request.
            LightmapPageInState *pState = &state;
            TagDrawContext draw;
            draw.m_pStartLeaf = pLeaf;
            g_pPageInRenderContext = pContext;
            g_pPageInDrawContext = pState;
            draw.m_pWorldBsp = pBsp;
            draw.m_LeafCallback = d3d_AssignLeafLightmaps;
            draw.m_AddObjects = r_CollectVisibleObjects;
            r_RenderWorldBlocks(&draw);
#endif
        }
    }
    else
    {
        for (uint32 i = 0; i < pBsp->m_nPolies; ++i)
        {
            if (!d3d_AssignWorldPolyLightmap(pContext, &state, pBsp->m_ppPolies[i]))
            {
                d3d_FreeLightmapPages(pContext);
                return 0;
            }
        }
    }

    LightmapWorldModelLink *pSentinel = &((PageInMainWorldView *)pContext->m_pMainWorld)->m_WorldModels;
    for (LightmapWorldModelLink *pLink = pSentinel->m_pNext; pLink != pSentinel; pLink = pLink->m_pNext)
    {
        LightmapWorldModel *pModel = pLink->m_pData;
        d3d_ClearBspPagingTags(pModel->m_pOriginalBsp);
        for (uint32 i = 0; i < pModel->m_pOriginalBsp->m_nPolies; ++i)
        {
            if (!d3d_AssignWorldPolyLightmap(pContext, &state, pModel->m_pOriginalBsp->m_ppPolies[i]))
            {
                d3d_FreeLightmapPages(pContext);
                return 0;
            }
        }
    }

    d3d_ForgetPageOccupancy(pContext->m_pLightmapPages);
    {
        float elapsed = (float)(timeGetTime() - startTime) * 0.001f;
        AddDebugMessage(0, "Lightmaps paged in %.1f seconds.", elapsed);
    }
    return 1;
}

// d3d_BuildWorldLightmapVertex (0x37760) and d3d_UpdateWorldLightmapUVs (0x37830) are static helpers of the
// single-pass polygon unit (d3d_worldpoly_singlepass.cpp): register arguments, called only from 0x37b60.
// 2026-10-13: B2's d3d_ApplyWorldPolyLights (0x378d0) is the out-of-line copy of an inline function of that unit too
// (its code and FP constants lie between the unit's helpers and its single-pass body; the panning pass calls it); the
// SDK 24.2a build keeps the earlier two-argument definition here for its own (unproven) panning pass.
#ifdef D3D_SDK242

// Target d3d.ren 2.1 0x378d0. Applies every linked dynamic light to the diffuse RGB
// bytes of the 0x24-byte world-light vertex records. Native forms each light's
// contribution as c - (255 - c) in floating point (fsubr 255.0 / fsubp at
// 0x37967..0x37987), the LT1 light-colour convention of the strict
// d3d_CalcLightAdd; colours below 128 darken. The contribution conversion truncates.
// Source form (OURS, binary-verified, not original text): statement order of the AVP2 sibling
// FUN_10019923 (copy the light position, colours, light-test count, plane distance); at -O1 the
// vertex pointer and unsigned countdown are explicit, the abs is a ternary and the clamps are
// if/else-if chains stored after all three.
void d3d_ApplyWorldPolyLights(WorldPoly *pPoly, WorldLMVertex *pVertices)
{
    LightLink *pLink = pPoly->m_pDynamicLights;
    for (; pLink; pLink = pLink->m_pNext)
    {
        DynamicLight *pLight = (DynamicLight *)pLink->m_pLight;
        LightmapPlane *pPlane;
        DVector lightPos, delta;
        float red, green, blue;
        float invRadius, radiusSquared;
        float planeDistance;
        WorldLMVertex *pVertex;
        uint32 nVertices;

        lightPos.x = pLight->m_Position.x;
        lightPos.y = pLight->m_Position.y;
        lightPos.z = pLight->m_Position.z;
        red = (float)pLight->m_Color[0] - (255.0f - (float)pLight->m_Color[0]);
        green = (float)pLight->m_Color[1] - (255.0f - (float)pLight->m_Color[1]);
        blue = (float)pLight->m_Color[2] - (255.0f - (float)pLight->m_Color[2]);
        ++g_nLightTests;
        pPlane = pPoly->m_pSurface->m_pPlane;
        planeDistance = lightPos.x * pPlane->m_Normal.x + lightPos.y * pPlane->m_Normal.y +
            lightPos.z * pPlane->m_Normal.z - pPlane->m_Distance;
        planeDistance = planeDistance < 0.0f ? -planeDistance : planeDistance;
        if (planeDistance >= pLight->m_Radius)
            continue;

        invRadius = 1.0f / pLight->m_Radius;
        radiusSquared = pLight->m_Radius * pLight->m_Radius;
        pVertex = pVertices;
        for (nVertices = pPoly->m_nVertices; nVertices > 0; --nVertices)
        {
            delta.x = pVertex->m_X - lightPos.x;
            delta.y = pVertex->m_Y - lightPos.y;
            delta.z = pVertex->m_Z - lightPos.z;
            float distanceSquared = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
            if (distanceSquared < radiusSquared)
            {
                float attenuation = 1.0f - (float)sqrt(distanceSquared) * invRadius;
                int red8 = pVertex->m_Color[2] + (int)(attenuation * red);
                int green8 = pVertex->m_Color[1] + (int)(attenuation * green);
                int blue8 = pVertex->m_Color[0] + (int)(attenuation * blue);
                if (red8 > 255)
                    red8 = 255;
                else if (red8 < 0)
                    red8 = 0;
                if (green8 > 255)
                    green8 = 255;
                else if (green8 < 0)
                    green8 = 0;
                if (blue8 > 255)
                    blue8 = 255;
                else if (blue8 < 0)
                    blue8 = 0;
                pVertex->m_Color[2] = (uint8)red8;
                pVertex->m_Color[1] = (uint8)green8;
                pVertex->m_Color[0] = (uint8)blue8;
            }
            ++pVertex;
        }
    }
}
#endif
