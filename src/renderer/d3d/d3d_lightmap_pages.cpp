// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// No original source filename is asserted. All local type/member/function labels are OURS.
// Provenance: BINARY_DECOMPILED for target-side field accesses, ordering and formulas;
// SIBLING_SOURCE_GUIDED for the 64x64 page/4x4 occupancy search and world/model traversal
// shape compared with AVP2-Reconstructed unk/10034000.cpp and Ozymandias.
// Shogo Mac r_CopyLMPage/r_SetupLitLightmap corroborate signed rectangular copy inputs;
// the retail D3D placement helpers and their names/boundaries are OURS, binary-guided.
// The typed WORD mask fields preserve the observed layout; original member spelling is unknown.
// SDK 24.2a uses post-decrement copy counters and computes the source width before the height.
#include "r_slots.h"
#include "d3d_lightmap_vertex.h"
#include "r_dynamic_light.h"
#include "visit_pvs.h"
#include "r_world_geometry.h"
#include "d3d_texture.h"
#include "r_lighting.h"
#include "r_object_queues.h"
#include "r_world.h"
#include "r_frame.h"
#include <math.h>
#include <stddef.h>
#include <string.h>
#include <mmsystem.h>

#define LM_PAGE_SIDE 64
#define LM_PAGE_BYTES 0x2000
#define LM_SURFACE_HAS_LIGHTMAP 0x80
#define LM_SURFACE_NO_DATA 0x1000

struct LMPage_t
{
    uint8 *m_pOccupancy;                 // +0x00, 128-byte one-bit-per-4x4-cell map.
    uint32 m_nUsedTexels;                // +0x04, incremented once for every assigned texel.
    uint32 m_MemoryBytes;                // +0x08, 0x2000 in the target.
    uint32 m_FrameCode;                   // +0x0c, cached D3D texture frame tag.
    LPDIRECTDRAWSURFACE4 m_pSurface;     // +0x10
    LPDIRECT3DTEXTURE2 m_pTexture;       // +0x14, queried from m_pSurface.
    LMPage_t *m_pNext;               // +0x18
};

// Prefix fields only. The first fields and world pointer are from the measured
// CreateContext/world ABI; +4 is incremented for each successful page insertion.
struct RenderContext_t
{
    LMPage_t *m_pLightmapPages;       // +0x00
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
    // OURS field labels: native WORD loads at 0x8c, 0x8e, 0x90, 0x92.
    WORD m_RMask, m_GMask, m_BMask, m_AMask;
    int m_b1555;                          // +0x94
    int m_b565;                           // +0x98
};


struct LightLink;

struct LightmapWorldModel
{
    uint32 m_Unknown00;
    WorldBsp_t *m_pOriginalBsp;             // +0x04
};

struct LightmapWorldModelLink
{
    LightmapWorldModelLink *m_pPrevious;
    LightmapWorldModelLink *m_pNext;
    LightmapWorldModel *m_pData;
};

#ifdef D3D_SDK242
#define LM_UV_SCALE_U g_LightmapUVScale[0]
#define LM_UV_SCALE_V g_LightmapUVScale[1]
#else
#define LM_UV_SCALE_U g_TMul[1][0]
#define LM_UV_SCALE_V g_TMul[1][1]
#endif
uint32 g_TotalLMPageSize;     // target global 0x10054efc: +=0x2000 per inserted page.
uint32 g_ApproxLMSize;         // target global 0x10054ef8; bucketed texel-byte metric.
uint32 g_TotalLMDataSize;         // target global 0x10054f00; source texel bytes.

RenderContext_t *g_pLeafCBContext; // target callback context at 0x10054ef4.
LMPage_t **g_pLeafCBPage; // target pointer to the page-in local at 0x10054ef0.
// OURS label; native retail 0x4ea90 and SDK 0x44a80 are writable .data, outside the float pool.
static uint32 g_LightmapBucketSizes[4] = {2, 4, 8, 16};
// values compared at 0x1004ea90; local view only.

typedef char LightmapPageSizeCheck[sizeof(LMPage_t) == 0x1c ? 1 : -1];
typedef char LightmapPageSurfaceOffsetCheck[offsetof(LMPage_t, m_pSurface) == 0x10 ? 1 : -1];
typedef char LightmapPageFrameCodeOffsetCheck[offsetof(LMPage_t, m_FrameCode) == 0x0c ? 1 : -1];
typedef char LightmapPageNextOffsetCheck[offsetof(LMPage_t, m_pNext) == 0x18 ? 1 : -1];
typedef char WorldPolySourceOffsetCheck[offsetof(WorldPoly_t, m_pLightmapSource) == 0x34 ? 1 : -1];
typedef char WorldPolyPageOffsetCheck[offsetof(WorldPoly_t, m_pLightmapPage) == 0x2c ? 1 : -1];
typedef char WorldPolyVerticesOffsetCheck[offsetof(WorldPoly_t, m_Vertices) == 0x44 ? 1 : -1];
typedef char SurfacePlaneOffsetCheck[offsetof(Surface, m_pPlane) == 0x4c ? 1 : -1];
typedef char SurfaceFlagsOffsetCheck[offsetof(Surface, m_Flags) == 0x50 ? 1 : -1];
typedef char SPolyVertexSizeCheck[sizeof(SPolyVertex) == 0x18 ? 1 : -1];
typedef char WorldLMVertexSizeCheck[sizeof(LMVertex) == 0x24 ? 1 : -1];
typedef char TagDrawContextFrameOffsetCheck[offsetof(VisitPVSRequest, m_VisitCode) == 0x1c ? 1 : -1];

static int d3d_IsLMCellOccupied(const LMPage_t *pPage, uint32 x, uint32 y)
{
    uint32 cell = (y >> 2) * 0x40 + (x >> 2);
    return pPage->m_pOccupancy[cell >> 3] & (1u << (cell & 7));
}

// OURS name/boundary: native first-fit candidate validation, on absolute page coordinates.
static int d3d_IsLightmapRectFree(const LMPage_t *pPage, uint32 x, uint32 y, uint32 width, uint32 height)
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

static int r_FindFreeSlot(RenderContext_t *pContext, uint32 width, uint32 height,
                                int *pX, int *pY, LMPage_t **ppPage)
{
    const uint32 area=height*width;
    for(LMPage_t *pPage=pContext->m_pLightmapPages; pPage; pPage=pPage->m_pNext)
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


LMPage_t *r_CreateNewPage(RenderContext_t *pContext)
{
    LMPage_t *pPage = (LMPage_t *)dalloc_z(sizeof(LMPage_t));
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
    g_TotalLMPageSize += LM_PAGE_BYTES;
    g_pStruct->m_TextureMemory += pPage->m_MemoryBytes;
    return pPage;
}

static void d3d_ForgetPageOccupancy(LMPage_t *pPage)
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

static void d3d_MarkLightmapRect(LMPage_t *pPage, uint32 x, uint32 y,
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

static WORD d3d_ConvertLightmapColor(WORD source, const TextureFormat *pFormat)
{
    WORD red=(WORD)(((source >> pFormat->m_Shifts[8]) << pFormat->m_Shifts[9]) & pFormat->m_RMask);
    WORD green=(WORD)(((source >> pFormat->m_Shifts[10]) << pFormat->m_Shifts[11]) & pFormat->m_GMask);
    WORD blue=(WORD)(((source >> pFormat->m_Shifts[12]) << pFormat->m_Shifts[13]) & pFormat->m_BMask);
    return red|green|blue;
}



// OURS name: round the requested dimension to a supported lightmap size.
static uint32 d3d_LightmapBucketSize(uint32 dimension)
{
    for(uint32 i=0; i<4; ++i)
        if(dimension <= g_LightmapBucketSizes[i])
            return g_LightmapBucketSizes[i];
    return g_LightmapBucketSizes[3];
}

// Applies the lightmap page to one world polygon.
// SIBLING_SOURCE_GUIDED: Shogo r_CopyLMPage/r_SetupLitLightmap and the later D3D page allocator lineage;
// exact historical D3D helper/member spelling remains unknown. SDK source forms below are measured with ICL2.4,
// one CSE pass; no retail two-pass operation-id formula is asserted for this generation. The source stream starts with byte width/height,
// followed by width*height 16-bit texels; the assigned rectangle and page pointer are written last.
// The middle parameter is passed by every caller (r_CreateLMPages' page pointer) but not read (native 0x37069 overwrites edx).
int r_AddToLMPage(RenderContext_t *pContext, LMPage_t **ppPage, WorldPoly_t *pPoly)
{
    (void)ppPage;
    Surface *pSurface = pPoly->m_pSurface;
    if (!(pSurface->m_Flags & LM_SURFACE_HAS_LIGHTMAP))
        return 1;
    if (pPoly->m_LightmapProcessed)
        return 1;
    pPoly->m_LightmapProcessed = 1;

#ifdef D3D_SDK242
    uint8 *pSource = pPoly->m_pLightmapSource;
    TextureFormat *pFormat = g_TextureFormats[4];
#else
    TextureFormat *pFormat = g_TextureFormats[4];
    uint8 *pSource = pPoly->m_pLightmapSource;
#endif
    if (!pSource)
    {
        pPoly->m_pSurface->m_Flags &= ~LM_SURFACE_HAS_LIGHTMAP;
        pPoly->m_pSurface->m_Flags |= LM_SURFACE_NO_DATA;
        return 1;
    }

    uint32 width = pSource[0];
    uint32 height = pSource[1];
    LMPage_t *pPage;
    int x, y;
    if (!r_FindFreeSlot(pContext, width, height, &x, &y, &pPage))
    {
        pPage = r_CreateNewPage(pContext);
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
#ifdef D3D_SDK242
    WORD *pEnd=pSourceTexels+pSource[0]*pSource[1];
#else
    WORD *pEnd=pSourceTexels+pSource[1]*pSource[0];
#endif
    if(direct)
    {
        while(pSourceTexels < pEnd)
        {
            WORD *pDest=pRow;
#ifdef D3D_SDK242
            for(uint32 n=pSource[0]; n--;)
#else
            for(uint32 n=pSource[0]; n; --n)
#endif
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
#ifdef D3D_SDK242
            for(uint32 n=pSource[0]; n--;)
#else
            for(uint32 n=pSource[0]; n; --n)
#endif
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
        pVertex->m_LMU=VEC_DOT(relative,pPoly->m_pSurface->m_LightmapP)*0.05f+0.5f;
        pVertex->m_LMV=VEC_DOT(relative,pPoly->m_pSurface->m_LightmapQ)*0.05f+0.5f;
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

    g_TotalLMDataSize += pSource[0] * pSource[1] * 2;
    uint32 bucketWidth=d3d_LightmapBucketSize(pSource[0]);
    uint32 bucketHeight=d3d_LightmapBucketSize(pSource[1]);
    g_ApproxLMSize += bucketWidth * bucketHeight * 2;
    pPoly->m_pLightmapPage = pPage;
    return 1;
}

// The visibility walk calls this with each leaf. As in the target, a failed poly stops this
// leaf callback; the visibility dispatcher has no return channel for a page-allocation failure.
static void r_ClearLMPageInfo(WorldBsp_t *pBsp)
{
    for (uint32 i = 0; i < pBsp->m_nLeaves; ++i)
        *(WORD *)((uint8 *)pBsp->m_pLeaves + i * 0x30 + 0x26) = 0;
    for (uint32 polyIndex = 0; polyIndex < pBsp->m_nPolies; ++polyIndex)
        pBsp->m_ppPolies[polyIndex]->m_LightmapProcessed = 0;
}

static void r_ClearLMRenderData(WorldBsp_t *pBsp)
{
    for (uint32 i = 0; i < pBsp->m_nPolies; ++i)
        pBsp->m_ppPolies[i]->m_pLightmapPage = 0;
}

struct PageInMainWorldView
{
    uint32 m_Unknown00;
    WorldBsp_t *m_pWorldBsp;
    uint8 m_Unknown08[0xa4];
    LightmapWorldModelLink m_WorldModels;
};

static void d3d_FreeLightmapPageObjects(RenderContext_t *pContext)
{
    d3d_ForgetPageOccupancy(pContext->m_pLightmapPages);
    LMPage_t *pPage = pContext->m_pLightmapPages;
    while (pPage)
    {
        LMPage_t *pNext = pPage->m_pNext;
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

// Target d3d.ren 2.1 0x37670. The RenderContext_t and engine-world offsets are verified
// in d3d_init.cpp / engine wave 4; names in these local views are ours.
void r_DestroyLMPages(RenderContext_t *pContext)
{
    d3d_FreeLightmapPageObjects(pContext);
    r_ClearLMRenderData(((PageInMainWorldView *)pContext->m_pMainWorld)->m_pWorldBsp);
    LightmapWorldModelLink *pSentinel = &((PageInMainWorldView *)pContext->m_pMainWorld)->m_WorldModels;
    for (LightmapWorldModelLink *pLink = pSentinel->m_pNext; pLink != pSentinel; pLink = pLink->m_pNext)
        r_ClearLMRenderData(pLink->m_pData->m_pOriginalBsp);
}

// Target d3d.ren 2.1 0x36be0. The global context is set by r_CreateLMPages before
// VisitPVS invokes this leaf callback.
void r_LeafCB(Leaf_t *pLeaf, void *pUser)
{
    for (uint32 i = 0; i < pLeaf->m_nPolies; ++i)
        if (!r_AddToLMPage(g_pLeafCBContext, g_pLeafCBPage, pLeaf->m_ppPolies[i]))
            return;
}

// Target d3d.ren 2.1 0x36c30. It builds the main BSP through the visibility walk when
// leaf lists exist, then directly processes each world-model BSP's polygon array.
int r_CreateLMPages(RenderContext_t *pContext)
{
    LMPage_t *pCurPage; // zeroed on entry (0x36c3f); r_AddToLMPage never reads it
    WorldBsp_t *pBsp;
    uint32 startTime;

    pCurPage = 0;
    pBsp = ((PageInMainWorldView *)pContext->m_pMainWorld)->m_pWorldBsp;
    g_ApproxLMSize = 0;
    g_TotalLMPageSize = 0;
    g_TotalLMDataSize = 0;
    startTime = timeGetTime();

    r_ClearLMPageInfo(pBsp);

    if (pBsp->m_nLeafLists > 0)
    {
        for (uint32 i = 0; i < pBsp->m_nLeaves; ++i)
        {
            Leaf_t *pLeaf = &pBsp->m_pLeaves[i];
            // Capture the callback user-data context before constructing the per-leaf request.
            LMPage_t **ppPage = &pCurPage;
            VisitPVSRequest draw;
            draw.m_pViewNode = pLeaf;
            g_pLeafCBContext = pContext;
            g_pLeafCBPage = ppPage;
            draw.m_pWorldBsp = pBsp;
            draw.m_LeafCallback = r_LeafCB;
            draw.m_AddObjects = AddClientObjects;
            VisitPVS(&draw);
        }
    }
    else
    {
        for (uint32 i = 0; i < pBsp->m_nPolies; ++i)
        {
            if (!r_AddToLMPage(pContext, &pCurPage, pBsp->m_ppPolies[i]))
            {
                r_DestroyLMPages(pContext);
                return 0;
            }
        }
    }

    LightmapWorldModelLink *pSentinel = &((PageInMainWorldView *)pContext->m_pMainWorld)->m_WorldModels;
    for (LightmapWorldModelLink *pLink = pSentinel->m_pNext; pLink != pSentinel; pLink = pLink->m_pNext)
    {
        LightmapWorldModel *pModel = pLink->m_pData;
        r_ClearLMPageInfo(pModel->m_pOriginalBsp);
        for (uint32 i = 0; i < pModel->m_pOriginalBsp->m_nPolies; ++i)
        {
            if (!r_AddToLMPage(pContext, &pCurPage, pModel->m_pOriginalBsp->m_ppPolies[i]))
            {
                r_DestroyLMPages(pContext);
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
// SDK 24.2a uses the two-argument lighting function for its panning pass.
#ifdef D3D_SDK242

// Target d3d.ren 2.1 0x378d0. Applies every linked dynamic light to the diffuse RGB
// bytes of the 0x24-byte world-light vertex records. Native forms each light's
// contribution as c - (255 - c) in floating point (fsubr 255.0 / fsubp at
// 0x37967..0x37987), the LT1 light-colour convention of the strict
// r_CalcLightAdd; colours below 128 darken. The contribution conversion truncates.
// Source form (OURS, binary-verified, not original text): statement order of the AVP2 sibling
// FUN_10019923 (copy the light position, colours, light-test count, plane distance); at -O1 the
// vertex pointer and unsigned countdown are explicit, the abs is a ternary and the clamps are
// if/else-if chains stored after all three.
void d3d_ApplyWorldPolyLights(WorldPoly_t *pPoly, LMVertex *pVertices)
{
    LightLink *pLink = pPoly->m_pLightLinks;
    for (; pLink; pLink = pLink->m_pNext)
    {
        DynamicLight_t *pLight = (DynamicLight_t *)pLink->m_pLight;
        LightmapPlane *pPlane;
        DVector lightPos, delta;
        float red, green, blue;
        float invRadius, radiusSquared;
        float planeDistance;
        LMVertex *pVertex;
        uint32 nVertices;

        lightPos.x = pLight->m_Pos.x;
        lightPos.y = pLight->m_Pos.y;
        lightPos.z = pLight->m_Pos.z;
        red = (float)pLight->m_ColorR - (255.0f - (float)pLight->m_ColorR);
        green = (float)pLight->m_ColorG - (255.0f - (float)pLight->m_ColorG);
        blue = (float)pLight->m_ColorB - (255.0f - (float)pLight->m_ColorB);
        ++g_nLightTests;
        pPlane = pPoly->m_pSurface->m_pPlane;
        planeDistance = lightPos.x * pPlane->m_Normal.x + lightPos.y * pPlane->m_Normal.y +
            lightPos.z * pPlane->m_Normal.z - pPlane->m_Distance;
        planeDistance = planeDistance < 0.0f ? -planeDistance : planeDistance;
        if (planeDistance >= pLight->m_LightRadius)
            continue;

        invRadius = 1.0f / pLight->m_LightRadius;
        radiusSquared = pLight->m_LightRadius * pLight->m_LightRadius;
        pVertex = pVertices;
        for (nVertices = pPoly->m_nVertices; nVertices > 0; --nVertices)
        {
            delta.x = pVertex->m_Vec.x - lightPos.x;
            delta.y = pVertex->m_Vec.y - lightPos.y;
            delta.z = pVertex->m_Vec.z - lightPos.z;
            float distanceSquared = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
            if (distanceSquared < radiusSquared)
            {
                float attenuation = 1.0f - (float)sqrt(distanceSquared) * invRadius;
                int red8 = pVertex->rgb.r + (int)(attenuation * red);
                int green8 = pVertex->rgb.g + (int)(attenuation * green);
                int blue8 = pVertex->rgb.b + (int)(attenuation * blue);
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
                pVertex->rgb.r = (uint8)red8;
                pVertex->rgb.g = (uint8)green8;
                pVertex->rgb.b = (uint8)blue8;
            }
            ++pVertex;
        }
    }
}
#endif
