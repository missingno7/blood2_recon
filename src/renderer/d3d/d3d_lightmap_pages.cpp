// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// The lightmap pages of a render context: the world's polygon lightmaps packed into 64x64 texture surfaces.
// Function names are Shogo's (glx.ren symbols); names of members and local helpers are ours.
#include "r_slots.h"
#include "d3d_lightmap_vertex.h"
#include "r_dynamic_light.h"
#include "visit_pvs.h"
#include "r_world_geometry.h"
#include "d3d_texture.h"
#include "d3d_texture_types.h"
#include "d3d_render_context.h"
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
#define LM_CELL_SIZE 4                  // texels per occupancy bit, each way
#define LM_CELLS_PER_ROW 0x40
#define LM_OCCUPANCY_BYTES 0x80         // one bit per cell

// Statistics of the pages built by r_CreateLMPages, in bytes.
uint32 g_TotalLMPageSize;          // 0x54efc: all pages
uint32 g_ApproxLMSize;             // 0x54ef8: the lightmaps rounded up to power of two sizes
uint32 g_TotalLMDataSize;          // 0x54f00: the lightmaps themselves

RenderContext_t *g_pLeafCBContext; // 0x54ef4, the context r_LeafCB adds to
LMPage_t **g_pLeafCBPage;          // 0x54ef0
static uint32 g_LightmapBucketSizes[4] = {2, 4, 8, 16};     // 0x4ea90

typedef char LightmapPageSizeCheck[sizeof(LMPage_t) == 0x1c ? 1 : -1];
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
    uint32 cell = (y / LM_CELL_SIZE) * LM_CELLS_PER_ROW + (x / LM_CELL_SIZE);
    return pPage->m_pOccupancy[cell >> 3] & (1u << (cell & 7));
}

// Returns 1 when no cell of the rectangle (page coordinates) is taken.
static int d3d_IsLightmapRectFree(const LMPage_t *pPage, uint32 x, uint32 y, uint32 width, uint32 height)
{
    int result=1;
    if(width > 0)
    {
        uint32 testX=0;
        do
        {
            for(uint32 testY=0; testY<height; testY+=LM_CELL_SIZE)
                if(d3d_IsLMCellOccupied(pPage,x+testX,y+testY))
                {
                    result=0;
                    goto tested;
                }
            testX+=LM_CELL_SIZE;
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
        for(uint32 y=0; y < LM_PAGE_SIDE+1-height; y+=LM_CELL_SIZE)
            for(uint32 x=0; x < LM_PAGE_SIDE+1-width; x+=LM_CELL_SIZE)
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

    pPage->m_pOccupancy = (uint8 *)dalloc_z(LM_OCCUPANCY_BYTES);
    if (!pPage->m_pOccupancy)
    {
        dfree(pPage);
        return 0;
    }

    pPage->m_MemoryUse = LM_PAGE_BYTES;

    DDSURFACEDESC2 desc;
    memset(&desc, 0, sizeof(desc));
    desc.dwWidth = LM_PAGE_SIDE;
    desc.dwHeight = LM_PAGE_SIDE;
    desc.dwSize = sizeof(desc);
    desc.dwTextureStage = g_LightmapTextureStage;
    desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_TEXTURESTAGE;
    desc.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
    desc.ddsCaps.dwCaps2 = DDSCAPS2_TEXTUREMANAGE | DDSCAPS2_HINTDYNAMIC;
    memcpy(&desc.ddpfPixelFormat, &g_TextureFormats[FORMAT_LIGHTMAP]->m_PF, sizeof(desc.ddpfPixelFormat));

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
    ++pContext->m_nLightmapPages;
    pContext->m_pLightmapPages = pPage;
    g_TotalLMPageSize += LM_PAGE_BYTES;
    g_pStruct->m_TextureMemory += pPage->m_MemoryUse;
    return pPage;
}

static void d3d_FreePageOccupancy(LMPage_t *pPage)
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
            uint32 cell = ((row + y) / LM_CELL_SIZE) * LM_CELLS_PER_ROW + ((col + x) / LM_CELL_SIZE);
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



// Rounds a lightmap dimension up to a supported size.
static uint32 d3d_LightmapBucketSize(uint32 dimension)
{
    for(uint32 i=0; i<4; ++i)
        if(dimension <= g_LightmapBucketSizes[i])
            return g_LightmapBucketSizes[i];
    return g_LightmapBucketSizes[3];
}

// Puts a polygon's lightmap into a free rectangle of a page (making a new page when none fits), converts it to the
// lightmap texture format and sets the vertices' page texture coordinates. The source lightmap is a width and height
// byte followed by 16-bit texels. ppPage is passed by every caller but not read.
int r_AddToLMPage(RenderContext_t *pContext, LMPage_t **ppPage, WorldPoly_t *pPoly)
{
    (void)ppPage;
    Surface *pSurface = pPoly->m_pSurface;
    if (!(pSurface->m_Flags & SURF_LIGHTMAP))
        return 1;
    if (pPoly->m_LightmapProcessed)
        return 1;
    pPoly->m_LightmapProcessed = 1;

#ifdef D3D_SDK242
    uint8 *pSource = pPoly->m_pLightmapSource;
    TextureFormat *pFormat = g_TextureFormats[FORMAT_LIGHTMAP];
#else
    TextureFormat *pFormat = g_TextureFormats[FORMAT_LIGHTMAP];
    uint8 *pSource = pPoly->m_pLightmapSource;
#endif
    if (!pSource)
    {
        pPoly->m_pSurface->m_Flags &= ~SURF_LIGHTMAP;
        pPoly->m_pSurface->m_Flags |= SURF_GOURAUDSHADE;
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
    if (pPage->m_pSurface->Lock(0, &desc, DDLOCK_WAIT | DDLOCK_WRITEONLY, 0) != DD_OK)
        return 0;

    int pitch=desc.lPitch >> 1;
    int bDirectCopy=pFormat->m_b565;
    WORD *pRow=(WORD *)desc.lpSurface+(pitch*y+x);
    WORD *pSourceTexels=(WORD *)(pSource+2);
#ifdef D3D_SDK242
    WORD *pEnd=pSourceTexels+pSource[0]*pSource[1];
#else
    WORD *pEnd=pSourceTexels+pSource[1]*pSource[0];
#endif
    if(bDirectCopy)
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

    // d3d_MarkLightmapRect written out: calling it here changes the code.
    for(uint32 row=0; row < pSource[1]; ++row)
        for(uint32 col=0; col < pSource[0]; ++col)
        {
            uint32 cell=((row+y)>>2)*LM_CELLS_PER_ROW+((col+x)>>2);
            pPage->m_pOccupancy[cell>>3] |= 1u << (cell&7);
            ++pPage->m_nUsedTexels;
        }

    {
    SPolyVertex *pVertex=pPoly->m_Vertices;
    SPolyVertex *pVertexEnd=pVertex+pPoly->m_nVertices+pPoly->m_nExtraVertices;
    for(; pVertex != pVertexEnd; ++pVertex)
    {
        DVector relative;
        VEC_SUB(relative, *pVertex->m_pPoint, pPoly->m_LightmapOrigin);
        pVertex->m_LMU=VEC_DOT(relative,pPoly->m_pSurface->m_LightmapP)*(1.0f/LM_TEXEL_SIZE)+0.5f;
        pVertex->m_LMV=VEC_DOT(relative,pPoly->m_pSurface->m_LightmapQ)*(1.0f/LM_TEXEL_SIZE)+0.5f;
        pVertex->m_LMU+=(float)x;
        pVertex->m_LMV+=(float)y;
        pVertex->m_LMU*=(1.0f/LM_PAGE_SIDE);
        pVertex->m_LMV*=(1.0f/LM_PAGE_SIDE);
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

static void r_ClearLMPageInfo(WorldBsp_t *pBsp)
{
    for (uint32 i = 0; i < pBsp->m_nLeaves; ++i)
        pBsp->m_pLeaves[i].m_FrameCode = 0;
    for (uint32 polyIndex = 0; polyIndex < pBsp->m_nPolies; ++polyIndex)
        pBsp->m_ppPolies[polyIndex]->m_LightmapProcessed = 0;
}

static void r_ClearLMRenderData(WorldBsp_t *pBsp)
{
    for (uint32 i = 0; i < pBsp->m_nPolies; ++i)
        pBsp->m_ppPolies[i]->m_pLightmapPage = 0;
}

struct WorldData
{
    uint32 m_Unknown00;
    WorldBsp_t *m_pOriginalBsp;           // +0x04
};

// The part of the engine's MainWorld that the lightmap pages use.
struct MainWorld
{
    uint32 m_Unknown00;
    WorldBsp_t *m_pWorldBsp;              // +0x04
    uint8 m_Unknown08[0xa4];
    DLink m_WorldModels;                  // +0xac, m_pData = WorldData
};

static void d3d_FreeLightmapPageObjects(RenderContext_t *pContext)
{
    d3d_FreePageOccupancy(pContext->m_pLightmapPages);
    LMPage_t *pPage = pContext->m_pLightmapPages;
    while (pPage)
    {
        LMPage_t *pNext = pPage->m_pNext;
        if (pPage->m_pTexture)
            pPage->m_pTexture->Release();
        if (pPage->m_pSurface)
        {
            pPage->m_pSurface->Release();
            g_pStruct->m_TextureMemory -= pPage->m_MemoryUse;
        }
        dfree(pPage);
        pPage = pNext;
    }
    pContext->m_pLightmapPages = 0;
}

// d3d.ren 2.1 0x37670.
void r_DestroyLMPages(RenderContext_t *pContext)
{
    d3d_FreeLightmapPageObjects(pContext);
    r_ClearLMRenderData(pContext->m_pMainWorld->m_pWorldBsp);
    DLink *pHead = &pContext->m_pMainWorld->m_WorldModels;
    for (DLink *pLink = pHead->m_pNext; pLink != pHead; pLink = pLink->m_pNext)
        r_ClearLMRenderData(((WorldData *)pLink->m_pData)->m_pOriginalBsp);
}

// d3d.ren 2.1 0x36be0. The visibility walk calls this with each leaf; a polygon that fails to page stops the leaf
// (the walk cannot report an error).
void r_LeafCB(Leaf_t *pLeaf, void *pUser)
{
    for (uint32 i = 0; i < pLeaf->m_nPolies; ++i)
        if (!r_AddToLMPage(g_pLeafCBContext, g_pLeafCBPage, pLeaf->m_ppPolies[i]))
            return;
}

// d3d.ren 2.1 0x36c30. Pages the main BSP through the visibility walk when it has leaf lists (else polygon by
// polygon), then every world model's BSP.
int r_CreateLMPages(RenderContext_t *pContext)
{
    LMPage_t *pCurPage;
    WorldBsp_t *pBsp;
    uint32 startTime;

    pCurPage = 0;
    pBsp = pContext->m_pMainWorld->m_pWorldBsp;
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

    DLink *pHead = &pContext->m_pMainWorld->m_WorldModels;
    for (DLink *pLink = pHead->m_pNext; pLink != pHead; pLink = pLink->m_pNext)
    {
        WorldData *pModel = (WorldData *)pLink->m_pData;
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

    d3d_FreePageOccupancy(pContext->m_pLightmapPages);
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

// d3d.ren 2.1 0x378d0. Adds every linked dynamic light to the diffuse colour of the world-light vertices. A light's
// contribution is c - (255 - c) per channel, so colours below 128 darken.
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

        VEC_COPY(lightPos, pLight->m_Pos);
        red = (float)pLight->m_ColorR - (255.0f - (float)pLight->m_ColorR);
        green = (float)pLight->m_ColorG - (255.0f - (float)pLight->m_ColorG);
        blue = (float)pLight->m_ColorB - (255.0f - (float)pLight->m_ColorB);
        ++g_nLightTests;
        pPlane = pPoly->m_pSurface->m_pPlane;
        planeDistance = VEC_DOT(lightPos, pPlane->m_Normal) - pPlane->m_Distance;
        planeDistance = planeDistance < 0.0f ? -planeDistance : planeDistance;
        if (planeDistance >= pLight->m_LightRadius)
            continue;

        invRadius = 1.0f / pLight->m_LightRadius;
        radiusSquared = pLight->m_LightRadius * pLight->m_LightRadius;
        pVertex = pVertices;
        for (nVertices = pPoly->m_nVertices; nVertices > 0; --nVertices)
        {
            VEC_SUB(delta, pVertex->m_Vec, lightPos);
            float distanceSquared = VEC_MAGSQR(delta);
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
