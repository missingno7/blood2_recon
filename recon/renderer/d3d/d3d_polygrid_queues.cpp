// Candidate ordinary-source recovery for the Blood II 2.1 PolyGrid draw body
// at d3d.ren RVA 0x2a36c (9,444 bytes). Provenance: OURS, BINARY_DECOMPILED
// for the control flow, vertex record size, field offsets, and draw calls.
// AVP2-Reconstructed drawpolygrid.cpp was consulted only for algorithm ideas;
// no AVP2 source text is seeded or retained in this proposal.
// The AVP2 40-byte/two-UV vertex is not used: B2.1 uses the verified 32-byte
// TLVertex and FVF 0x1c4. Clipping and texture-path details marked below remain
// written-unproven and require the integrator's full-image gate.

#include "r_common.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include <math.h>
#include <stddef.h>
#include <string.h>

struct PolyGrid_t;
struct ViewParams;
struct RTexture;

// The clipped projection path references the frame-global device-times-
// projection matrix at ViewParams+0x15c. Other ViewParams fields used by the
// entry are kept in the separate local view below.
struct ViewParams
{
    uint8 m_Unknown000[0x15c];
    DMatrix m_DeviceTimesProjection;
};
extern ViewParams g_ViewParams;
typedef char PGGlobalProjectionOffset[(offsetof(ViewParams, m_DeviceTimesProjection) == 0x15c) ? 1 : -1];

struct PolyGridColorView
{
    float r, g, b, a;
};

// Private partial view, kept out of the shared engine header.  Offsets used
// here are observed in the target body; labels beyond those offsets are ours.
struct PolyGridView
{
    uint8 m_Unknown00[0x28];
    uint32 m_Flags;                       // +0x28
    uint32 m_Unknown2c;
    uint8 m_Color[4];                     // +0x30; alpha at +0x33
    void *m_pAttachments;                 // +0x34
    DVector m_Pos;                        // +0x38
    float m_Rotation[4];                  // +0x44
    DVector m_Scale;                      // +0x54
    uint8 m_Unknown60[0x128 - 0x60];
    uint8 *m_pData;                       // +0x128
    WORD *m_pIndices;                     // +0x12c, verified by target load
    void *m_pSprite;                      // +0x130
    uint8 m_SpriteTracker[0x14];          // +0x134
    SharedTexture *m_pEnvMap;             // +0x148
    float m_xPan;                         // +0x14c
    float m_yPan;                         // +0x150
    float m_xTexScale;                    // +0x154
    float m_yTexScale;                    // +0x158
    uint32 m_nTriangles;                  // +0x15c, label provisional
    uint32 m_nIndices;                    // +0x160, observed target count
    uint32 m_Unknown164[3];
    uint32 m_Width;                       // +0x170
    uint32 m_Height;                      // +0x174
    PolyGridColorView m_ColorTable[256];  // +0x178, four floats per sample
};

typedef char PGIndexOffset[(offsetof(PolyGridView, m_pIndices) == 0x12c) ? 1 : -1];
typedef char PGIndexCountOffset[(offsetof(PolyGridView, m_nIndices) == 0x160) ? 1 : -1];
typedef char PGColorTableOffset[(offsetof(PolyGridView, m_ColorTable) == 0x178) ? 1 : -1];
typedef char PGVertexSize[(sizeof(TLVertex) == 0x20) ? 1 : -1];

struct PolyGridSpriteFrame
{
    SharedTexture *m_pTexture;            // +0 in the current frame record
};

struct PolyGridSpriteTracker
{
    uint8 m_Unknown00[8];
    PolyGridSpriteFrame *m_pCurFrame;      // +8; grid offset +0x13c
};

struct PolyGridViewParams
{
    uint8 m_Unknown000[0x11c];
    DMatrix m_View;                       // +0x11c
    DMatrix m_DeviceTimesProjection;      // +0x15c
    uint8 m_Unknown19c[0x40];
    DMatrix m_FullTransform;              // +0x1dc
    float m_Projection[6];                // +0x21c
    uint8 m_Unknown234[0x9c];
    DPlane m_ClipPlanes[6];               // +0x2d0
};

// OURS logical owner of the contiguous native scratch words at5372c..53738.
// Pair offsets are measured; original C++ aggregate/name remains unknown.
struct PolyGridScratchBuffers
{
    uint32 vertexCapacity;
    TLVertex *vertices;
    uint32 indexCapacity;
    WORD *indices;
};
typedef char PGScratchSize[(sizeof(PolyGridScratchBuffers)==16)?1:-1];
typedef char PGScratchVertices[(offsetof(PolyGridScratchBuffers,vertices)==4)?1:-1];
typedef char PGScratchIndexCapacity[(offsetof(PolyGridScratchBuffers,indexCapacity)==8)?1:-1];
typedef char PGScratchIndices[(offsetof(PolyGridScratchBuffers,indices)==12)?1:-1];
PolyGridScratchBuffers g_PolyGridScratch;
float g_PolyGridUOffset, g_PolyGridVOffset;
float g_PolyGridUScale, g_PolyGridVScale;
float g_PolyGridAlphaScale;

extern uint8 g_LightScaleMaps[3][256];
extern int g_NormalTextureStage;
extern int g_LightmapTextureStage;
#ifdef D3D_SDK242
extern float g_NormalTextureUScale, g_NormalTextureVScale;
#else
extern float g_TextureUVScale[2][2];
#endif
extern float g_NearZ, g_FarZ;
extern int d3d_GetSphereClipFlags(DVector *, float, DPlane *, uint32 *);
extern void d3d_SetupTransformation(DVector *, float *, DVector *, DMatrix *);
extern int d3d_BindWorldTexture(SharedTexture *, int);
extern void d3d_DisableTexture();
extern int d3d_ClipPolygon(uint32, TLVertex **, int *);
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
extern void *dalloc(unsigned long);
extern void dfree(void *);

static void PolyGridProjectClippedVertex(TLVertex *pVertex)
{
    // The native clipped path uses the frame-global matrix at +0x15c, even
    // when its view-space transform came from the passed parameter block.
    pVertex->rhw = MatVMul_InPlace_H(&g_ViewParams.m_DeviceTimesProjection,
                                     &pVertex->m_Vec);
}

static float PolyGridUVScale(int stage, int axis)
{
#ifdef D3D_SDK242
    (void)stage;
    return axis ? g_NormalTextureVScale : g_NormalTextureUScale;
#else
    (void)stage;
    return g_TextureUVScale[0][axis];
#endif
}

static int PolyGridInsidePlane(const TLVertex *pVertex, unsigned plane)
{
    switch(plane)
    {
    case 0: return pVertex->m_Vec.z >= g_NearZ;
    case 1: return -pVertex->m_Vec.z < pVertex->m_Vec.x;
    case 2: return pVertex->m_Vec.y < pVertex->m_Vec.z;
    case 3: return pVertex->m_Vec.x < pVertex->m_Vec.z;
    case 4: return -pVertex->m_Vec.z < pVertex->m_Vec.y;
    default: return pVertex->m_Vec.z <= g_FarZ;
    }
}

// Native helper 0x8610 takes (activeMask, outMask, v0, v1, v2). It visits
// planes in bit order 1,4,8,0x10,0x20,2 and returns 0 for fully inside, 1
// for fully outside, or 2 for a crossing. On a crossing it writes the active
// current-and-later plane bits; prior planes have already been proven inside.
static int PolyGridClassifyTriangle(uint32 clipMask, uint32 *pOutClipMask,
                                    TLVertex *pA, TLVertex *pB, TLVertex *pC)
{
    static const uint32 planeBits[6] = { 1, 4, 8, 0x10, 0x20, 2 };
    TLVertex *vertices[3];
    unsigned plane;
    uint32 remaining = clipMask & 0x3f;
    vertices[0] = pA; vertices[1] = pB; vertices[2] = pC;
    for(plane = 0; plane < 6; ++plane)
    {
        uint32 bit = planeBits[plane];
        int nInside;
        if(!(remaining & bit))
            continue;
        nInside = PolyGridInsidePlane(vertices[0], plane) +
                  PolyGridInsidePlane(vertices[1], plane) +
                  PolyGridInsidePlane(vertices[2], plane);
        if(!nInside)
            return 1;
        if(nInside != 3)
        {
            *pOutClipMask = remaining;
            return 2;
        }
        remaining &= ~bit;
    }
    return 0;
}

static void PolyGridBuildVertex(PolyGridView *pGrid, TLVertex *pOut,
                                unsigned x, unsigned z, int sample,
                                int unsignedSamples, float texU, float texV)
{
    unsigned colorIndex;
    PolyGridColorView *color;
    int r, g, b, a;

    pOut->m_Vec.x = (float)x;
    pOut->m_Vec.y = (float)sample;
    pOut->m_Vec.z = (float)z;
    colorIndex = unsignedSamples ? (unsigned char)sample : (unsigned)(sample + 128);
    color = &pGrid->m_ColorTable[colorIndex];
    b = (int)color->b;
    g = (int)color->g;
    r = (int)color->r;
    a = (int)(color->a * g_PolyGridAlphaScale);
    pOut->rgb.b = g_LightScaleMaps[2][(uint8)b];
    pOut->rgb.g = g_LightScaleMaps[1][(uint8)g];
    pOut->rgb.r = g_LightScaleMaps[0][(uint8)r];
    pOut->rgb.a = (uint8)a;

    // Neither native helper (0x2c850 unsigned, 0x2c990 signed) writes the
    // specular field; it keeps the scratch buffer's prior contents.
    // The target helpers add the scratch pan term before multiplying by the
    // per-grid scale. Preserve that native ordering, including its pan scale.
    pOut->tu = (texU + g_PolyGridUOffset) * g_PolyGridUScale;
    pOut->tv = (texV + g_PolyGridVOffset) * g_PolyGridVScale;
}

static void PolyGridBuildEnvironmentUVs(PolyGridView *pGrid)
{
    // Target 0x2cad0 starts at row 1 / column 1 and visits only the interior.
    // It adds each signed sample to its left and above neighbor, normalizes
    // those two sums, and overwrites UV. Border UVs remain the base UVs from
    // the vertex helpers. The formula and bounds are visible in the target
    // helper; exact x87 evaluation order remains unproven here.
    int y, x;
    signed char *data = (signed char *)pGrid->m_pData;

    for(y = 1; y < (int)pGrid->m_Height - 1; ++y)
    {
        for(x = 1; x < (int)pGrid->m_Width - 1; ++x)
        {
            int offset = y * (int)pGrid->m_Width + x;
            int center = (int)data[offset];
            float leftSum = (float)((int)data[offset-1] + center);
            float aboveSum = (float)((int)data[offset-(int)pGrid->m_Width] + center);
            float invLength = 1.0f / (float)sqrt(leftSum*leftSum + aboveSum*aboveSum);
            TLVertex *pVertex = &g_PolyGridScratch.vertices[y*pGrid->m_Width + x];

            pVertex->tu = 0.5f + leftSum * invLength;
            pVertex->tv = 0.5f + aboveSum * invLength;
        }
    }
}

static int PolyGridReserveVertices(uint32 nVertices)
{
    if(nVertices > g_PolyGridScratch.vertexCapacity)
    {
        if(g_PolyGridScratch.vertices)
            dfree(g_PolyGridScratch.vertices);
        g_PolyGridScratch.vertices = (TLVertex *)dalloc(nVertices * sizeof(TLVertex));
        if(!g_PolyGridScratch.vertices)
        {
            g_PolyGridScratch.vertexCapacity = 0;
            return 0;
        }
        g_PolyGridScratch.vertexCapacity = nVertices;
    }
    return 1;
}

static void PolyGridDrawPass(PolyGridView *pGrid,
                             PolyGridViewParams *pParams,
                             uint32 clipMask, int forceClip,
                             int envPass,
                             DVector *pOrigin,
                             DVector *pXAxis,
                             DVector *pYAxis,
                             DVector *pZAxis)
{
    uint32 width = pGrid->m_Width, height = pGrid->m_Height;
    uint32 nVertices = width * height;
    uint32 i, y, x;
    TLVertex *pVertices;
    int unsignedSamples = (pGrid->m_Flags & 2) != 0;
    int clippedPath = forceClip || clipMask;

    pVertices = g_PolyGridScratch.vertices;

    for(y=0; y<height; ++y)
    {
        for(x=0; x<width; ++x)
        {
            int sample = unsignedSamples ? (int)(uint8)pGrid->m_pData[y*width+x] :
                                          (int)(signed char)pGrid->m_pData[y*width+x];
            TLVertex *pVertex = &pVertices[y*width+x];
            PolyGridBuildVertex(pGrid, pVertex, x, y, sample, unsignedSamples,
                                (float)x, (float)y);
            // First transform local grid coordinates into world space with
            // the centered object matrix. The no-clip path below then applies
            // only FullTransform; the clipped path applies only View.
            pVertex->m_Vec.x = pOrigin->x + pXAxis->x*(float)x +
                               pYAxis->x*(float)sample + pZAxis->x*(float)y;
            pVertex->m_Vec.y = pOrigin->y + pXAxis->y*(float)x +
                               pYAxis->y*(float)sample + pZAxis->y*(float)y;
            pVertex->m_Vec.z = pOrigin->z + pXAxis->z*(float)x +
                               pYAxis->z*(float)sample + pZAxis->z*(float)y;
        }
    }

    if(envPass)
        PolyGridBuildEnvironmentUVs(pGrid);

    if(!clippedPath)
    {
        // Vertices already contain object/grid world coordinates.
        for(i=0; i<nVertices; ++i)
            pVertices[i].rhw = MatVMul_InPlace_H(&pParams->m_FullTransform,
                                                  &pVertices[i].m_Vec);
        if(pGrid->m_nIndices)
            g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0x1c4,
                pVertices, nVertices, pGrid->m_pIndices, pGrid->m_nIndices,
                0x1c);
        return;
    }

    for(i=0; i<nVertices; ++i)
        r_TransformFlatClipVertex(&pVertices[i], (ViewParams *)pParams);

    if(pGrid->m_nIndices > g_PolyGridScratch.indexCapacity)
    {
        // The target overwrites this pointer on growth without freeing the
        // previous index buffer; preserve that observed lifetime behavior.
        g_PolyGridScratch.indices = (WORD *)dalloc(pGrid->m_nIndices * sizeof(WORD));
        if(!g_PolyGridScratch.indices)
        {
            g_PolyGridScratch.indexCapacity = 0;
            return;
        }
        g_PolyGridScratch.indexCapacity = pGrid->m_nIndices;
    }

    {
        WORD *pIndices = pGrid->m_pIndices;
        WORD *pOutput = g_PolyGridScratch.indices;
        uint32 rows = height - 1;
        uint32 trianglesPerRow = width * 2 - 2;
        uint32 indicesPerRow = width * 6 - 6;
        uint32 retained = 0;
        uint32 row;

        for(row=0; row<rows; ++row)
        {
            uint32 tri;
            WORD *pRow = pIndices + row * indicesPerRow;
            for(tri=0; tri<trianglesPerRow; ++tri)
            {
                WORD a = pRow[tri*3+0];
                WORD b = pRow[tri*3+1];
                WORD c = pRow[tri*3+2];
                uint32 triangleClipMask = 0;
                int classification = PolyGridClassifyTriangle(clipMask,
                    &triangleClipMask, &pVertices[a], &pVertices[b], &pVertices[c]);
                if(classification == 0)
                {
                    *pOutput++ = a; *pOutput++ = b; *pOutput++ = c;
                    retained += 3;
                }
                else if(classification == 2)
                {
                    TLVertex triangle[3];
                    TLVertex *pClipped = triangle;
                    int nClipped = 3;
                    memcpy(&triangle[0], &pVertices[a], sizeof(TLVertex));
                    memcpy(&triangle[1], &pVertices[b], sizeof(TLVertex));
                    memcpy(&triangle[2], &pVertices[c], sizeof(TLVertex));
                    if(d3d_ClipPolygon(triangleClipMask, &pClipped, &nClipped) && nClipped >= 3)
                    {
                        int j;
                        for(j=0; j<nClipped; ++j)
                            PolyGridProjectClippedVertex(&pClipped[j]);
                        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, 0x1c4,
                            pClipped, nClipped, 0x1c);
                    }
                }
            }
        }

        if(retained)
        {
            for(i=0; i<nVertices; ++i)
                PolyGridProjectClippedVertex(&pVertices[i]);
            g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0x1c4,
                pVertices, nVertices, g_PolyGridScratch.indices, retained, 0x1c);
        }
    }
}

// The ordinary entry signature is the integrator-facing C++ form.  Native
// queue wrappers use an ICL register entry; the root owns those adapters.
void r_DrawPolyGrid(PolyGrid_t *pGridTag, ViewParams *pParamsTag, int forceClip)
{
    PolyGridView *pGrid = (PolyGridView *)pGridTag;
    PolyGridViewParams *pParams = (PolyGridViewParams *)pParamsTag;
    uint32 clipMask;
    uint32 flags;
    DVector halfExtent, scale;
    float radius;
    DMatrix objectTransform, centerTransform, gridTransform;
    DVector origin, xAxis, yAxis, zAxis;
    int envPass;
    SharedTexture *baseTexture = 0;
    PolyGridSpriteTracker *pTracker = (PolyGridSpriteTracker *)pGrid->m_SpriteTracker;

        if(!pGrid->m_pData)
            return;

        halfExtent.x = (float)pGrid->m_Width * 0.5f * pGrid->m_Scale.x;
        halfExtent.y = 128.0f * pGrid->m_Scale.y;
        halfExtent.z = (float)pGrid->m_Height * 0.5f * pGrid->m_Scale.z;
        radius = (float)sqrt(halfExtent.x*halfExtent.x +
                             halfExtent.y*halfExtent.y +
                             halfExtent.z*halfExtent.z) + 1.0f;
        clipMask = 0;
        if(!d3d_GetSphereClipFlags(&pGrid->m_Pos, radius, pParams->m_ClipPlanes,
                                   &clipMask))
            return;

        if(pGrid->m_pSprite && pTracker->m_pCurFrame)
            baseTexture = pTracker->m_pCurFrame->m_pTexture;
        if(!baseTexture || !d3d_BindWorldTexture(baseTexture, g_NormalTextureStage))
            d3d_DisableTexture();

        flags = pGrid->m_Flags;
        pGrid->m_Flags |= 0x20000000;       // target marks the object as drawn

        scale.x = ((float)(pGrid->m_Width + 1) / (float)pGrid->m_Width) * pGrid->m_Scale.x;
        scale.y = pGrid->m_Scale.y;
        scale.z = ((float)(pGrid->m_Height + 1) / (float)pGrid->m_Height) * pGrid->m_Scale.z;
        d3d_SetupTransformation(&pGrid->m_Pos, pGrid->m_Rotation, &scale,
                                &objectTransform);
        memset(&centerTransform, 0, sizeof(centerTransform));
        centerTransform.m[0][0] = 1.0f;
        centerTransform.m[1][1] = 1.0f;
        centerTransform.m[2][2] = 1.0f;
        centerTransform.m[3][3] = 1.0f;
        centerTransform.m[0][3] = -((float)(pGrid->m_Width - 1) * 0.5f);
        centerTransform.m[2][3] = -((float)(pGrid->m_Height - 1) * 0.5f);
        if(flags & 2)
            centerTransform.m[1][3] = -128.0f;
        MatMul(&gridTransform, &objectTransform, &centerTransform);
        xAxis.x=gridTransform.m[0][0]; xAxis.y=gridTransform.m[1][0]; xAxis.z=gridTransform.m[2][0];
        yAxis.x=gridTransform.m[0][1]; yAxis.y=gridTransform.m[1][1]; yAxis.z=gridTransform.m[2][1];
        zAxis.x=gridTransform.m[0][2]; zAxis.y=gridTransform.m[1][2]; zAxis.z=gridTransform.m[2][2];
        origin.x=gridTransform.m[0][3]; origin.y=gridTransform.m[1][3]; origin.z=gridTransform.m[2][3];

        {
            int stage = g_NormalTextureStage;
            float u = PolyGridUVScale(stage, 0);
            float v = PolyGridUVScale(stage, 1);
            g_PolyGridUOffset = pGrid->m_xPan * u;
            g_PolyGridVOffset = pGrid->m_yPan * v;
            g_PolyGridUScale = (u / pGrid->m_xTexScale) * pGrid->m_Scale.x *
                               ((float)pGrid->m_Width / (float)(pGrid->m_Width - 1));
            g_PolyGridVScale = (v / pGrid->m_yTexScale) * pGrid->m_Scale.z *
                               ((float)pGrid->m_Height / (float)(pGrid->m_Height - 1));
        }
        g_PolyGridAlphaScale = (float)pGrid->m_Color[3] * (1.0f / 255.0f);

        // Native reserves the shared vertex array before checking whether
        // flags suppress the base pass. This still occurs when no pass draws.
        if(!PolyGridReserveVertices(pGrid->m_Width * pGrid->m_Height))
            return;

        envPass = 0;
        for(;;)
        {
            if(!(flags & 0x20) || envPass)
                PolyGridDrawPass(pGrid, pParams, clipMask, forceClip,
                                 envPass, &origin, &xAxis, &yAxis, &zAxis);

            if(envPass || !pGrid->m_pEnvMap)
                break;
            if(!d3d_BindWorldTexture(pGrid->m_pEnvMap, g_NormalTextureStage))
                break;
            envPass = 1;
        }
}

// BINARY_DECOMPILED, written-unproven queue drivers. File name OURS.
// B2.1 2a2f0/98 and2cc90/98; SDK ordered queue calls282d0/2a0f0.
#include "r_slots.h"
#define ASSERT(exp)
#include "struct_bank.h"
struct PolyGrid_t;
struct ViewParams;
struct OursPolyGridLink { DLink link; PolyGrid_t *object; };
extern DLink g_SolidPolyGridList;
extern DLink g_TranslucentPolyGridList;
extern StructBank g_ObjectBank;
extern ViewParams g_ViewParams;
extern void r_DrawPolyGrid(PolyGrid_t *,ViewParams *,int);

static void ours_DrawPolyGridList(DLink *head)
{
    DLink *link, *next;
    OursPolyGridLink *entry;

    for(link=head->m_pNext; link!=head; link=next)
    {
        entry=(OursPolyGridLink *)link->m_pData;
        next=link->m_pNext;
        r_DrawPolyGrid(entry->object,(ViewParams *)&g_ViewParams,0);
        sb_Free(&g_ObjectBank,entry);
    }
    dl_TieOff(head);
}
void d3d_DrawSolidPolyGrids()
{
    if(g_SolidPolyGridList.m_pNext==&g_SolidPolyGridList)
        return;
    ours_DrawPolyGridList(&g_SolidPolyGridList);
}

void d3d_DrawTranslucentPolyGrids()
{
    if(g_TranslucentPolyGridList.m_pNext==&g_TranslucentPolyGridList)
        return;
    ours_DrawPolyGridList(&g_TranslucentPolyGridList);
}

// OURS names for ObjectHandler row7; B2 init2cd40/23,term2cd00/53.
// This source records lifetime/effects, not native individual zero-store order.
void d3d_PolyGridInit()
{
    memset(&g_PolyGridScratch,0,sizeof(g_PolyGridScratch));
}
void d3d_PolyGridTerm()
{
    dfree(g_PolyGridScratch.vertices);
    dfree(g_PolyGridScratch.indices);
    memset(&g_PolyGridScratch,0,sizeof(g_PolyGridScratch));
}
