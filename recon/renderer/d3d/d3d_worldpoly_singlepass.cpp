// Recovered ordinary source (written-unproven) for d3d.ren 2.1 RVA 0x37b60 (13,483 bytes).
// Provenance: OURS, BINARY_GUIDED; the source body remains unproven.
// This is ordinary C++ algorithm source, not a code-generation claim. The six
// clip passes are factored from the target's repeated inline blocks. The
// dispatcher-owned clip arena and existing LM / texture helpers are retained.
#include "r_slots.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include <string.h>

struct WorldPoly;
struct SPolyVertex;
struct SharedTexture;
struct RTexture;
struct LMPoly;
struct FramePackedColor { uint8 b, g, r, a; };
struct ViewParams
{
    uint8 m_Unknown000[0x21c];
    float m_ProjXScale, m_ProjXOffset;
    float m_ProjYScale, m_ProjYOffset;
};

// Parent-owned shared declaration: measured 0x24-byte FVF 0x244 record.
struct WorldLMVertex
{
    DVector m_Pos;             // +0x00
    float m_Rhw;               // +0x0c
    uint32 m_Diffuse;          // +0x10, bytes BGRA
    float m_U, m_V;            // +0x14,+0x18
    float m_LMU, m_LMV;        // +0x1c,+0x20
};

// Cached lightmap page is a different view from RTexture. The binary reads
// its byte count at +8, frame code at +0xc and D3D texture at +0x14.
struct CachedLightmapPage
{
    uint32 m_Unknown00[2];
    uint32 m_MemoryBytes;      // +0x08
    uint32 m_FrameCode;        // +0x0c
    uint32 m_Unknown10;
    LPDIRECT3DTEXTURE2 m_pTexture; // +0x14
};

static const unsigned kPolySurface = 0x10;
static const unsigned kPolyLightLinks = 0x18;
static const unsigned kPolyCachedLightmap = 0x2c;
static const unsigned kPolyVertexCount = 0x40;
static const unsigned kPolyVertices = 0x44;
static const unsigned kSourceVertexSize = 0x18;
static const int kLocalVertexCapacity = 64;
static const int kClipClassificationCapacity = 50;

extern ViewParams g_ViewParams;                   // 0x1005255c
extern uint32 g_ClipMask;                         // 0x10052554
extern float g_NearZ, g_FarZ;                      // 0x100525e4, 0x100525ec
extern int g_nClipTests;                           // 0x100529f8
extern int g_nWorldPoliesDrawn;                    // 0x10052a10
extern FramePackedColor g_FrameLightColorPacked;   // 0x10052a18
extern WorldLMVertex *g_pWorldLMClipVerts;         // 0x10054f10, 512 records
extern LPDIRECT3DDEVICE3 g_pD3DDevice;
extern RenderStruct *g_pStruct;
extern RTexture *g_pBoundTextures[2];              // 0x10053560
#ifndef D3D_SDK242
extern float g_TextureUVScale[2][2];               // 0x10053550, B2.1 only
#endif
extern int g_LightmapTextureStage;                 // 0x10053078
extern WORD g_CurFrameCode;                        // 0x10052a5c
extern int g_NormalTextureStage;                   // 0x1005307c

// These helper bodies are independently assigned/recognized: 0x37760 builds
// world/lightmap vertices, and 0x37830 changes only LM UVs. Standard C++
// prototypes are used here; the oracle's ICL register entry is whole-TU detail.
extern void d3d_BuildWorldLightmapVertex(
    WorldPoly *, SPolyVertex *, WorldLMVertex *, long);
extern void d3d_UpdateWorldLightmapUVs(
    WorldPoly *, SPolyVertex *, WorldLMVertex *, long);
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
extern int d3d_BindLightmap(LMPoly *);
extern RTexture *d3d_BindWorldTexture(SharedTexture *, int);
extern void r_QueueFlatPoly(WorldPoly *);

// Typed prefix readers also compile with the SDK's pre-standard ICL 2.4.
static void *ReadPointer(const void *pData, unsigned offset)
{
    void *value;
    memcpy(&value, (const uint8 *)pData + offset, sizeof(value));
    return value;
}
static WORD ReadVertexCount(const void *pData, unsigned offset)
{
    WORD value;
    memcpy(&value, (const uint8 *)pData + offset, sizeof(value));
    return value;
}

static int r_BindCachedLightmap(WorldPoly *pPoly)
{
    CachedLightmapPage *pPage = (CachedLightmapPage *)ReadPointer(pPoly, kPolyCachedLightmap);
    const unsigned stage = (unsigned)g_LightmapTextureStage;
    if(!pPage)
        return 0;
    if((RTexture *)pPage == g_pBoundTextures[stage])
        return 1;

    if(pPage->m_FrameCode != (uint32)g_CurFrameCode)
    {
        g_pStruct->m_Unknown40[1] += pPage->m_MemoryBytes; // RenderStruct +0x44
        pPage->m_FrameCode = (uint32)g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(stage, pPage->m_pTexture);
    g_pBoundTextures[stage] = (RTexture *)pPage;
    return 1;
}

enum ClipPlaneId
{
    kNearPlane, kLeftPlane, kTopPlane, kRightPlane, kBottomPlane, kFarPlane
};

static int InsidePlane(const WorldLMVertex *pVertex, ClipPlaneId plane)
{
    switch(plane)
    {
    case kNearPlane:   return !(pVertex->m_Pos.z < g_NearZ);
    case kLeftPlane:   return !(-pVertex->m_Pos.z >= pVertex->m_Pos.x);
    case kTopPlane:    return !(pVertex->m_Pos.y >= pVertex->m_Pos.z);
    case kRightPlane:  return !(pVertex->m_Pos.x >= pVertex->m_Pos.z);
    case kBottomPlane: return !(-pVertex->m_Pos.z >= pVertex->m_Pos.y);
    default:           return !(pVertex->m_Pos.z > g_FarZ);
    }
}

static void IntersectPlane(const WorldLMVertex *pA,
                           const WorldLMVertex *pB,
                           ClipPlaneId plane,
                           WorldLMVertex *pOut)
{
    float t = 0.0f;
    // Preserve the unused RHW bytes copied by the binary before overwriting
    // the fields used by FVF 0x244.
    memcpy(pOut, pA, sizeof(*pOut));
    switch(plane)
    {
    case kNearPlane:
        t = (g_NearZ - pA->m_Pos.z) / (pB->m_Pos.z - pA->m_Pos.z);
        pOut->m_Pos.x = pA->m_Pos.x + t * (pB->m_Pos.x - pA->m_Pos.x);
        pOut->m_Pos.y = pA->m_Pos.y + t * (pB->m_Pos.y - pA->m_Pos.y);
        pOut->m_Pos.z = g_NearZ;
        break;
    case kFarPlane:
        t = (g_FarZ - pA->m_Pos.z) / (pB->m_Pos.z - pA->m_Pos.z);
        pOut->m_Pos.x = pA->m_Pos.x + t * (pB->m_Pos.x - pA->m_Pos.x);
        pOut->m_Pos.y = pA->m_Pos.y + t * (pB->m_Pos.y - pA->m_Pos.y);
        pOut->m_Pos.z = g_FarZ;
        break;
    case kLeftPlane:
        t = -(pA->m_Pos.x + pA->m_Pos.z) /
            ((pB->m_Pos.x - pA->m_Pos.x) + pB->m_Pos.z - pA->m_Pos.z);
        pOut->m_Pos.y = pA->m_Pos.y + t * (pB->m_Pos.y - pA->m_Pos.y);
        pOut->m_Pos.z = pA->m_Pos.z + t * (pB->m_Pos.z - pA->m_Pos.z);
        pOut->m_Pos.x = -pOut->m_Pos.z;
        break;
    case kTopPlane:
        t = -(pA->m_Pos.y - pA->m_Pos.z) /
            ((pB->m_Pos.y - pA->m_Pos.y) - pB->m_Pos.z + pA->m_Pos.z);
        pOut->m_Pos.x = pA->m_Pos.x + t * (pB->m_Pos.x - pA->m_Pos.x);
        pOut->m_Pos.z = pA->m_Pos.z + t * (pB->m_Pos.z - pA->m_Pos.z);
        pOut->m_Pos.y = pOut->m_Pos.z;
        break;
    case kRightPlane:
        t = -(pA->m_Pos.x - pA->m_Pos.z) /
            ((pB->m_Pos.x - pA->m_Pos.x) - pB->m_Pos.z + pA->m_Pos.z);
        pOut->m_Pos.y = pA->m_Pos.y + t * (pB->m_Pos.y - pA->m_Pos.y);
        pOut->m_Pos.z = pA->m_Pos.z + t * (pB->m_Pos.z - pA->m_Pos.z);
        pOut->m_Pos.x = pOut->m_Pos.z;
        break;
    default: // bottom
        t = -(pA->m_Pos.y + pA->m_Pos.z) /
            ((pB->m_Pos.y - pA->m_Pos.y) + pB->m_Pos.z - pA->m_Pos.z);
        pOut->m_Pos.x = pA->m_Pos.x + t * (pB->m_Pos.x - pA->m_Pos.x);
        pOut->m_Pos.z = pA->m_Pos.z + t * (pB->m_Pos.z - pA->m_Pos.z);
        pOut->m_Pos.y = -pOut->m_Pos.z;
        break;
    }

    pOut->m_U = pA->m_U + t * (pB->m_U - pA->m_U);
    pOut->m_V = pA->m_V + t * (pB->m_V - pA->m_V);
    pOut->m_LMU = pA->m_LMU + t * (pB->m_LMU - pA->m_LMU);
    pOut->m_LMV = pA->m_LMV + t * (pB->m_LMV - pA->m_LMV);
    {
        uint8 *pOutColor = (uint8 *)&pOut->m_Diffuse;
        const uint8 *pAColor = (const uint8 *)&pA->m_Diffuse;
        const uint8 *pBColor = (const uint8 *)&pB->m_Diffuse;
        unsigned i;
        for(i=0; i<4; ++i)
        {
            // B2.1 sets x87 RC=truncate around FISTP for each byte in 37b60.
            pOutColor[i] = (uint8)(pAColor[i] + t *
                ((int)pBColor[i] - (int)pAColor[i]));
        }
    }
}

// One binary-shaped clip pass: classify first, return unchanged for all-inside,
// reject all-outside, otherwise emit the previous inside vertex and crossing
// edge intersection. After emitting N records, the target advances its shared
// clip cursor by another N records, leaving an unused N-record gap.
static int ClipOnePlane(WorldLMVertex **ppVertices, int *pnVertices,
                        WorldLMVertex **ppClipCursor, ClipPlaneId plane)
{
    // The target stores one DWORD classification per input vertex. Its
    // separated stack regions and the existing LT1 polyclip.h body both show
    // a 50-entry table; keep this capacity distinct from the 64-record vertex
    // staging buffer above.
    int inside[kClipClassificationCapacity];
    int nInside = 0;
    int i, iPrev;
    WorldLMVertex *pVertices = *ppVertices;
    WorldLMVertex *pOut;
    WorldLMVertex *pOldOut;

    ++g_nClipTests;
    for(i=0; i<*pnVertices; ++i)
    {
        inside[i] = InsidePlane(pVertices + i, plane);
        nInside += inside[i];
    }
    if(nInside == 0)
        return 0;
    if(nInside == *pnVertices)
        return 1;

    pOldOut = *ppClipCursor;
    pOut = pOldOut;
    iPrev = *pnVertices - 1;
    for(i=0; i<*pnVertices; ++i)
    {
        if(inside[iPrev])
        {
            memcpy(pOut, pVertices + iPrev, sizeof(*pOut));
            ++pOut;
        }
        if(inside[iPrev] != inside[i])
        {
            IntersectPlane(pVertices + iPrev, pVertices + i, plane, pOut);
            ++pOut;
        }
        iPrev = i;
    }
    *pnVertices = (int)(pOut - pOldOut);
    *ppVertices = pOldOut;
    *ppClipCursor = pOut + *pnVertices;
    return *pnVertices != 0;
}

static int ClipWorldLMVertices(WorldLMVertex **ppVertices, int *pnVertices,
                               WorldLMVertex **ppClipCursor, uint32 mask)
{
    if((mask & 0x01) && !ClipOnePlane(ppVertices, pnVertices, ppClipCursor, kNearPlane)) return 0;
    if((mask & 0x04) && !ClipOnePlane(ppVertices, pnVertices, ppClipCursor, kLeftPlane)) return 0;
    if((mask & 0x08) && !ClipOnePlane(ppVertices, pnVertices, ppClipCursor, kTopPlane)) return 0;
    if((mask & 0x10) && !ClipOnePlane(ppVertices, pnVertices, ppClipCursor, kRightPlane)) return 0;
    if((mask & 0x20) && !ClipOnePlane(ppVertices, pnVertices, ppClipCursor, kBottomPlane)) return 0;
    if((mask & 0x02) && !ClipOnePlane(ppVertices, pnVertices, ppClipCursor, kFarPlane)) return 0;
    return 1;
}

static int TransformAndProject(WorldLMVertex **ppVertices, int *pnVertices,
                               WorldLMVertex **ppClipCursor, uint32 clipMask,
                               int *pbClipped)
{
    WorldLMVertex *pInitial = *ppVertices;
    WorldLMVertex *pVertices = *ppVertices;
    int i;
    if(clipMask)
    {
        for(i=0; i<*pnVertices; ++i)
            r_TransformFlatClipVertex((TLVertex *)(pVertices + i), &g_ViewParams);
        if(!ClipWorldLMVertices(ppVertices, pnVertices, ppClipCursor, clipMask))
            return 0;
        pVertices = *ppVertices;
        for(i=0; i<*pnVertices; ++i)
            ProjectVertexToScreen((TLVertex *)(pVertices + i), &g_ViewParams);
    }
    else
    {
        for(i=0; i<*pnVertices; ++i)
        {
            DMatrix *pMatrix = (DMatrix *)((uint8 *)&g_ViewParams + 0x1dc);
            pVertices[i].m_Rhw = MatVMul_InPlace_H(pMatrix, &pVertices[i].m_Pos);
        }
    }
    *pbClipped = (*ppVertices != pInitial);
    return 1;
}

static int CopyInputVertices(WorldPoly *pPoly, WorldLMVertex *pLocal)
{
    const int count = (int)ReadVertexCount(pPoly, kPolyVertexCount);
    const uint8 *pSource = (const uint8 *)pPoly + kPolyVertices;
    int i;
    for(i=0; i<count; ++i)
    {
        const uint8 *pInput = pSource + i * kSourceVertexSize;
        DVector *pPoint = (DVector *)ReadPointer(pInput, 0);
        memcpy(&pLocal[i].m_Pos, pPoint, sizeof(DVector));
        // RHW remains the stack's original record bytes, as in the oracle.
        memcpy(&pLocal[i].m_Diffuse, &g_FrameLightColorPacked, sizeof(uint32));
        memcpy(&pLocal[i].m_U, pInput + 4, sizeof(float));
        memcpy(&pLocal[i].m_V, pInput + 8, sizeof(float));
        memcpy(&pLocal[i].m_LMU, pInput + 0x0c, sizeof(float));
        memcpy(&pLocal[i].m_LMV, pInput + 0x10, sizeof(float));
    }
    return count;
}

// OURS: semantic reconstruction of B2.1 d3d.ren RVA 0x37b60.
int r_ReallyDrawSinglePassLMPoly(WorldPoly *pPoly)
{
    WorldLMVertex localVertices[kLocalVertexCapacity];
    WorldLMVertex *pVertices = localVertices;
    WorldLMVertex *pClipCursor = g_pWorldLMClipVerts;
    uint32 clipMask = g_ClipMask;
    int nVertices = CopyInputVertices(pPoly, localVertices);
    int clipped = 0;
    SPolyVertex *pSource = (SPolyVertex *)((uint8 *)pPoly + kPolyVertices);
    SharedTexture *pShared;
    RTexture *pTexture;

    if(!TransformAndProject(&pVertices, &nVertices, &pClipCursor,
                            clipMask, &clipped))
        return 0;

    if(ReadPointer(pPoly, kPolyLightLinks))
    {
        if(!d3d_BindLightmap((LMPoly *)pPoly) && !r_BindCachedLightmap(pPoly))
        {
            r_QueueFlatPoly(pPoly);
            return 0;
        }
    }
    else if(!r_BindCachedLightmap(pPoly))
    {
        r_QueueFlatPoly(pPoly);
        return 0;
    }

    if(clipped)
    {
        // The target rebuilds computed LM UVs in the local 64-record array and
        // restarts the shared clip cursor before its second clip/project pass.
        nVertices = (int)ReadVertexCount(pPoly, kPolyVertexCount);
        pVertices = localVertices;
        d3d_BuildWorldLightmapVertex(pPoly, pSource, localVertices, nVertices);
        pClipCursor = g_pWorldLMClipVerts;
        clipped = 0;
        if(!TransformAndProject(&pVertices, &nVertices, &pClipCursor,
                                clipMask, &clipped))
            return 0;
    }
    else if(nVertices)
    {
        d3d_UpdateWorldLightmapUVs(pPoly, pSource, pVertices, nVertices);
    }

    {
        const void *pSurface = ReadPointer(pPoly, kPolySurface);
        memcpy(&pShared, (const uint8 *)pSurface + 0x48, sizeof(pShared));
    }
    pTexture = d3d_BindWorldTexture(pShared, g_NormalTextureStage);
    if(!pTexture)
    {
        r_QueueFlatPoly(pPoly);
        return 0;
    }

    {
        float scaleU, scaleV;
        int i;
#ifdef D3D_SDK242
        // SDK RTexture starts with the U/V scales; its image has no B2.1
        // g_TextureUVScale table.
        memcpy(&scaleU, (const uint8 *)g_pBoundTextures[g_NormalTextureStage], sizeof(float));
        memcpy(&scaleV, (const uint8 *)g_pBoundTextures[g_NormalTextureStage] + 4, sizeof(float));
#else
        scaleU = g_TextureUVScale[g_NormalTextureStage][0];
        scaleV = g_TextureUVScale[g_NormalTextureStage][1];
#endif
        for(i=0; i<nVertices; ++i)
        {
            pVertices[i].m_U *= scaleU;
            pVertices[i].m_V *= scaleV;
        }
    }
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, 0x244,
        pVertices, (DWORD)nVertices, 0x1c);
    ++g_nWorldPoliesDrawn;
    return 1;
}
