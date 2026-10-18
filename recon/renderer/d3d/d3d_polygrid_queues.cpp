// Blood II reconstruction -- d3d.ren polygrid drawing and its queue drivers. File name OURS.
// B2 2.1 (the #else branch below): the native polygrid unit, BINARY_DECOMPILED from the shipping instructions
// (r_DrawPolyGrid 0x2a360/0x2a36c and its three static helpers; header inlines shared through d3d_clipper.h,
// lt1_object_transform.h and lt1_project_vertex.h). SDK 24.2a (D3D_SDK242): the earlier written-unproven body, an older
// counterpart of the same algorithm (SDK 0x28330 calls the clippers), kept until that build is reconstructed.
// AVP2-Reconstructed drawpolygrid.cpp was consulted only for algorithm ideas; no AVP2 source text is retained.

#include "r_common.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include <math.h>
#include <stddef.h>
#include <string.h>

#ifdef D3D_SDK242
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

// OURS names for the four native scratch words at 0x5372c..0x53738. Each is written on its own
// (d3d_PolyGridInit/Term), so they are separate globals rather than one aggregate.
TLVertex *g_pPolyGridVertices;        // 0x53730
uint32 g_PolyGridVertexCapacity;      // 0x5372c
WORD *g_pPolyGridIndices;             // 0x53738
uint32 g_PolyGridIndexCapacity;       // 0x53734
float g_PolyGridUOffset, g_PolyGridVOffset;
float g_PolyGridUScale, g_PolyGridVScale;
float g_PolyGridAlphaScale;

extern uint8 g_LightScaleMaps[3][256];
extern int g_NormalTextureStage;
extern int g_LightmapTextureStage;
extern float g_NormalTextureUScale, g_NormalTextureVScale;
extern float g_NearZ, g_FarZ;
// The sphere clip test (the B2 branch below has the native inline form).
#define ALL_CLIP_FLAGS 0x3f
int d3d_GetSphereClipFlags(DVector *pPos, float fRadius, DPlane *pPlanes, DDWORD *pFlags)
{
	int i;
	float dot;
	DPlane *pPlane;

	*pFlags = ALL_CLIP_FLAGS;
	pPlane = pPlanes;
	for(i=0; i < 6; i++)
	{
		dot = VEC_DOT(pPlane->m_Normal, *pPos) - pPlane->m_Dist;
		if(dot < -fRadius)
			return 0;
		else if(dot > fRadius)
			*pFlags &= ~(1 << i);
		++pPlane;
	}
	return 1;
}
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
    (void)stage;
    return axis ? g_NormalTextureVScale : g_NormalTextureUScale;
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
            TLVertex *pVertex = &g_pPolyGridVertices[y*pGrid->m_Width + x];

            pVertex->tu = 0.5f + leftSum * invLength;
            pVertex->tv = 0.5f + aboveSum * invLength;
        }
    }
}

static int PolyGridReserveVertices(uint32 nVertices)
{
    if(nVertices > g_PolyGridVertexCapacity)
    {
        if(g_pPolyGridVertices)
            dfree(g_pPolyGridVertices);
        g_pPolyGridVertices = (TLVertex *)dalloc(nVertices * sizeof(TLVertex));
        if(!g_pPolyGridVertices)
        {
            g_PolyGridVertexCapacity = 0;
            return 0;
        }
        g_PolyGridVertexCapacity = nVertices;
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

    pVertices = g_pPolyGridVertices;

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

    if(pGrid->m_nIndices > g_PolyGridIndexCapacity)
    {
        // The target overwrites this pointer on growth without freeing the
        // previous index buffer; preserve that observed lifetime behavior.
        g_pPolyGridIndices = (WORD *)dalloc(pGrid->m_nIndices * sizeof(WORD));
        if(!g_pPolyGridIndices)
        {
            g_PolyGridIndexCapacity = 0;
            return;
        }
        g_PolyGridIndexCapacity = pGrid->m_nIndices;
    }

    {
        WORD *pIndices = pGrid->m_pIndices;
        WORD *pOutput = g_pPolyGridIndices;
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
                pVertices, nVertices, g_pPolyGridIndices, retained, 0x1c);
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

#else
// ---------------------------------------------------------------------------------------------------------------------
// Blood II 2.1 d3d.ren (B2): the native polygrid unit, 0x2a180..0x2cd5f. BINARY_DECOMPILED against the shipping
// instructions; all names below are OURS unless they are existing renderer interfaces. Native unit order (code and
// .data1 0x10058e50..): the discarded copies of the header inlines (Mat_Identity 0x2a180 kept, the sphere test 0x2a1c0
// kept, d3d_SetupTransformation, the six clippers, ProjectVertexToScreen), d3d_PolyGridPreFrame, d3d_ProcessPolyGrid,
// d3d_DrawSolidPolyGrids, r_DrawPolyGrid (stack entry 0x2a360, register body 0x2a36c), its three static helpers
// 0x2c850/0x2c990/0x2cad0, d3d_TransformSpriteVerts 0x2cbd0, d3d_DrawTranslucentPolyGrids, d3d_PolyGridTerm,
// d3d_PolyGridInit. Still packaged elsewhere (OURS): PreFrame/ProcessPolyGrid and the two lists (d3d_objectqueues.cpp,
// .bss 0x10053700/0x1005370c just below this unit's statics) and d3d_TransformSpriteVerts (drawsprite.cpp part 3).

struct PolyGrid_t;

// OURS partial view of the LT1 ViewParams (offsets measured; projection terms named as in project_screen.cpp).
struct ViewParams
{
    uint8 m_Unknown000[0x11c];
    DMatrix m_View;                         // +0x11c
    DMatrix m_DeviceTimesProjection;        // +0x15c
    uint8 m_Unknown19c[0x40];
    DMatrix m_FullTransform;                // +0x1dc
    float m_fProjXScale, m_fProjXOffset, m_fProjYScale, m_fProjYOffset, m_fProjZScale, m_fProjZOffset;   // +0x21c
    uint8 m_Unknown234[0x9c];
    DPlane m_ClipPlanes[6];                 // +0x2d0
};
extern ViewParams g_ViewParams;

struct PolyGridColorView
{
    float r, g, b, a;
};

struct SharedTexture;
struct PolyGridSpriteFrame
{
    SharedTexture *m_pTex;                // +0 of the current frame record
};
struct PolyGridSpriteTracker
{
    uint8 m_Unknown00[8];
    PolyGridSpriteFrame *m_pCurFrame;     // +8 (grid +0x13c)
    uint8 m_Unknown0c[8];
};

// Private partial view of the released PolyGrid_t (recon/engine/include/clientde_impl/de_objects_lt1.h).
struct PolyGridView
{
    uint8 m_Unknown00[0x28];
    uint32 m_Flags;                       // +0x28
    uint32 m_Unknown2c;
    uint8 m_ColorR, m_ColorG, m_ColorB, m_ColorA;   // +0x30
    void *m_pAttachments;                 // +0x34
    DVector m_Pos;                        // +0x38
    float m_Rotation[4];                  // +0x44
    DVector m_Scale;                      // +0x54
    uint8 m_Unknown60[0x128 - 0x60];
    char *m_pData;                        // +0x128
    WORD *m_pIndices;                     // +0x12c
    void *m_pSprite;                      // +0x130
    PolyGridSpriteTracker m_SpriteTracker;// +0x134
    SharedTexture *m_pEnvMap;             // +0x148
    float m_xPan;                         // +0x14c
    float m_yPan;                         // +0x150
    float m_xScale;                       // +0x154
    float m_yScale;                       // +0x158
    uint32 m_nTriangles;                  // +0x15c, label provisional
    uint32 m_nIndices;                    // +0x160
    uint32 m_Unknown164[3];
    uint32 m_Width;                       // +0x170
    uint32 m_Height;                      // +0x174
    PolyGridColorView m_ColorTable[256];  // +0x178
};
typedef char PGIndexOffset[(offsetof(PolyGridView, m_pIndices) == 0x12c) ? 1 : -1];
typedef char PGIndexCountOffset[(offsetof(PolyGridView, m_nIndices) == 0x160) ? 1 : -1];
typedef char PGColorTableOffset[(offsetof(PolyGridView, m_ColorTable) == 0x178) ? 1 : -1];
typedef char PGVertexSize[(sizeof(TLVertex) == 0x20) ? 1 : -1];

#define FLAG_UNSIGNED           (1<<1)    // released basetypes_de.h: polygrid data bytes are unsigned
#define FLAG_ENVIRONMENTMAPONLY (1<<5)    // released: polygrids draw only the environment map
#define FLAG_INTERNAL1          (1<<29)   // released: did the renderer see the object

// The unit's file statics (.bss 0x10053718..0x1005373b; names OURS). Static: the UV terms are not aliased by the grid
// pointer, so the (float)width shared by the UV scale and the object scale is converted once (0x2a4ba). ICL lays them
// out in first-reference order of r_DrawPolyGrid.
static TLVertex *g_pPolyGridVertices;        // 0x10053730
static uint32 g_PolyGridVertexCapacity;      // 0x1005372c
static WORD *g_pPolyGridIndices;             // 0x10053738
static uint32 g_PolyGridIndexCapacity;       // 0x10053734
static float g_PolyGridUOffset, g_PolyGridVOffset;    // 0x10053718
static float g_PolyGridUScale, g_PolyGridVScale;      // 0x10053720
static float g_PolyGridAlphaScale;                    // 0x10053728

extern uint8 g_LightScaleMaps[3][256];
extern int g_NormalTextureStage;
extern float g_TextureUVScale[2][2];
extern IDirect3DDevice3 *g_pD3DDevice;

// The sphere clip test (OURS: header placement of an inline the particle unit expands; this unit refuses it at its
// only call, so the kept copy 0x2a1c0 is this unit's, its zero packet 0x10058e58).
#define ALL_CLIP_FLAGS 0x3f
inline int d3d_GetSphereClipFlags(DVector *pPos, float fRadius, DPlane *pPlanes, DDWORD *pFlags)
{
	int i;
	float dot;
	DPlane *pPlane;

	*pFlags = ALL_CLIP_FLAGS;
	pPlane = pPlanes;
	for(i=0; i < 6; i++)
	{
		dot = VEC_DOT(pPlane->m_Normal, *pPos) - pPlane->m_Dist;
		if(dot < -fRadius)
			return 0;
		else if(dot > fRadius)
			*pFlags &= ~(1 << i);
		++pPlane;
	}
	return 1;
}

#include "lt1_object_transform.h"

extern void d3d_DisableTexture();
extern void *dalloc(unsigned long);
extern void dfree(void *);
extern void d3d_TransformSpriteVerts(TLVertex *pVerts, int nVerts, DMatrix *pMat);
// The triangle classifier of the model shadow unit (0x8610): 0 inside, 1 outside, else crossing (*pOutFlags = the
// planes still to clip). Name of the kept definition OURS.
extern int ours_ClassifyShadowTriangle_08610(uint32 active, uint32 *clipPlanes, TLVertex *v0, TLVertex *v1, TLVertex *v2);

// The stage texture bind of the B2 draw passes (same helpers as d3d_world_cached.cpp and drawsprite.cpp): the base
// texture site calls the kept copy 0xae40, the environment-map site expands it (0x2c68d..0x2c7e6).
struct RTexture
{
    float m_UScale, m_VScale;
    LPDIRECT3DTEXTURE2 m_pD3DTexture;
    IDirectDrawSurface4 *m_pSurface;
    uint32 m_MemoryBytes;
    WORD m_FrameCode;
    void *m_pData;
    DLink m_Link;
    WORD m_Width, m_Height;
    SharedTexture *m_pSharedTexture;
    uint8 m_bFullbrite, m_Stage;
    WORD m_b8Bit;
    uint32 m_Flags;
    RTexture *m_pNext;
};
struct SharedTexture { uint32 m_Unknown00; void *m_pEngineData; RTexture *m_pRenderData; };
extern RTexture *g_pBoundTextures[2];
extern RTexture *d3d_LoadTexture(SharedTexture *, uint32, uint32);
extern WORD g_CurFrameCode;
extern DLink g_Textures;
extern int g_nTextureChanges;

inline RTexture *r_FindStageTexture(RTexture *pList, int stage)
{
    RTexture *pCur;
    for(pCur=pList;pCur;pCur=pCur->m_pNext)
        if(pCur->m_Stage==(uint8)stage)
            return pCur;
    return 0;
}
inline void r_SetCurrentTexture(RTexture *pTexture)
{
    g_pBoundTextures[pTexture->m_Stage]=pTexture;
    if(pTexture->m_FrameCode!=g_CurFrameCode)
    {
        dl_Remove(&pTexture->m_Link);
        dl_Insert(g_Textures.m_pPrev,&pTexture->m_Link);
        g_pStruct->m_Unknown40[0]+=pTexture->m_MemoryBytes;
        pTexture->m_FrameCode=g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(pTexture->m_Stage,pTexture->m_pD3DTexture);
    float uScale=pTexture->m_UScale, vScale=pTexture->m_VScale;
    float *pUVScale=g_TextureUVScale[pTexture->m_Stage];
    pUVScale[0]=uScale;
    pUVScale[1]=vScale;
    ++g_nTextureChanges;
}
inline int d3d_BindWorldTexture(SharedTexture *pShared, int stage)
{
    RTexture *pTexture, *pHead=pShared->m_pRenderData;
    if(pHead && (pTexture=r_FindStageTexture(pHead,stage)))
    {
        if(g_pBoundTextures[stage]==pTexture)
            return 1;
    }
    else
    {
        pTexture=pShared->m_pRenderData;
        if(pTexture)
        {
            RTexture *pNew=d3d_LoadTexture(pShared,stage,1);
            if(!pNew)
                return 0;
            pNew->m_pNext=pTexture->m_pNext;
            pTexture->m_pNext=pNew;
            pTexture=pNew;
        }
        else
        {
            pTexture=d3d_LoadTexture(pShared,stage,0);
            if(!pTexture)
                return 0;
        }
    }
    r_SetCurrentTexture(pTexture);
    return 1;
}

#include "d3d_clipper.h"
#include "lt1_project_vertex.h"

static void PolyGrid_SetupVertexUnsigned(PolyGridView *pGrid, TLVertex *pVert, float x, float z, uint32 value);
static void PolyGrid_SetupVertexSigned(PolyGridView *pGrid, TLVertex *pVert, float x, float z, int value);
static void PolyGrid_SetupEnvMapUVs(PolyGridView *pGrid);

// B2 0x2a360 (stack entry) / 0x2a36c (register body, 9,444 bytes). Bounding-sphere test, base texture bind, the UV and
// object-scale terms, the grid transform (object x centre; view x that for the clipped path), the shared vertex
// buffer, then one pass with the base texture and, when the grid has an environment map, a second pass with the env
// map bound and its UVs regenerated from the height field. Each pass fills the vertices through the static helpers,
// then either transforms them all with the full transform (no clip plane touched) or classifies every grid triangle
// against the touched planes: inside triangles go to an index list drawn at the end, crossing ones are copied, clipped
// (inline d3d_ClipPolygon), projected and drawn as fans. The native code expands MatMul once (no-clip path),
// MatVMul_InPlace_H twice, the clipper chain, ProjectVertexToScreen and the env-map bind; the inline budget order
// reproduces which calls stay out of line. The third argument forces the clipped path.
// OURS: existing homogeneous temporary supplied explicitly; no additional storage.
static inline float OURS_ProjectGridWithTemp(DMatrix *pMat, DVector *pSrc, DVector &temp)
	{
		float one_over_w = 1.0f / (pMat->m[3][0]*pSrc->x + pMat->m[3][1]*pSrc->y + pMat->m[3][2]*pSrc->z + pMat->m[3][3]);

		temp.x = one_over_w * (pMat->m[0][0]*pSrc->x + pMat->m[0][1]*pSrc->y + pMat->m[0][2]*pSrc->z + pMat->m[0][3]);
		temp.y = one_over_w * (pMat->m[1][0]*pSrc->x + pMat->m[1][1]*pSrc->y + pMat->m[1][2]*pSrc->z + pMat->m[1][3]);
		temp.z = one_over_w * (pMat->m[2][0]*pSrc->x + pMat->m[2][1]*pSrc->y + pMat->m[2][2]*pSrc->z + pMat->m[2][3]);
	
		VEC_COPY(*pSrc, temp);
		return one_over_w;
	}
// OURS: used setup conversion source-form diagnostics.
static inline int OURS_GridNeedsClip(uint32 flags) { uint32 mask=flags & ALL_CLIP_FLAGS; return mask != 0; }
// OURS: actual global indexed-grid projection stage.
static inline void OURS_GridGlobalStage(TLVertex *pVert,uint32 i) { 
                for(; i; i--)
                {
                    DMatrix *pMat=&g_ViewParams.m_DeviceTimesProjection; DVector *pSrc=&pVert->m_Vec;
		float one_over_w = 1.0f / (pMat->m[3][0]*pSrc->x + pMat->m[3][1]*pSrc->y + pMat->m[3][2]*pSrc->z + pMat->m[3][3]);
		DVector temp;

		temp.x = one_over_w * (pMat->m[0][0]*pSrc->x + pMat->m[0][1]*pSrc->y + pMat->m[0][2]*pSrc->z + pMat->m[0][3]);
		temp.y = one_over_w * (pMat->m[1][0]*pSrc->x + pMat->m[1][1]*pSrc->y + pMat->m[1][2]*pSrc->z + pMat->m[1][3]);
		temp.z = one_over_w * (pMat->m[2][0]*pSrc->x + pMat->m[2][1]*pSrc->y + pMat->m[2][2]*pSrc->z + pMat->m[2][3]);
	
		VEC_COPY(*pSrc, temp);
		pVert->rhw=one_over_w;
	
                    pVert++;
                }
 }
void r_DrawPolyGrid(PolyGrid_t *pGridTag, ViewParams *pParams, int bForceClip)
{
    // OURS: construct the clip array before defining the grid view; use the array directly below.
    TLVertex clipVerts[3];
    PolyGridView *pGrid = (PolyGridView *)pGridTag;
    DVector vHalf, vScale;
    DDWORD clipFlags, triFlags;
    DMatrix mObject, mCenter, mTemp, mGrid, mTemp2, mFinal;
    int bEnvMap, bClip;
    uint32 nVerts, x, y, i;
    TLVertex *pVerts, *pVert, *pClip;
    int nClip, result, nIndices;
    float fV;
    WORD *pRow, *pTri, *pOutIndex;
    uint32 nRowTris, nRowIndices;

    if(!pGrid->m_pData)
        return;

    // OURS: named dimensions and X/Y/Z initialization reproduce native half-extent scheduling; source spelling unproven.
    uint32 width=pGrid->m_Width, height=pGrid->m_Height;
    vHalf.x = (float)width * 0.5f * pGrid->m_Scale.x;
    vHalf.y = 128.0f * pGrid->m_Scale.y;
    vHalf.z = (float)height * 0.5f * pGrid->m_Scale.z;
    if(!d3d_GetSphereClipFlags(&pGrid->m_Pos, VEC_MAG(vHalf) + 1.0f, pParams->m_ClipPlanes, &clipFlags))
        return;

    if(!pGrid->m_pSprite || !pGrid->m_SpriteTracker.m_pCurFrame || !pGrid->m_SpriteTracker.m_pCurFrame->m_pTex ||
        !d3d_BindWorldTexture(pGrid->m_SpriteTracker.m_pCurFrame->m_pTex, g_NormalTextureStage))
        d3d_DisableTexture();

    bEnvMap = 0;
    // The stage-0 UV scale through a row pointer (the global is loaded before the grid terms, 0x2a4f7..); bClip here:
    // computed right after the UV statics it reorders their .bss layout (native UO..alpha).
    float *pUVScale = g_TextureUVScale[0];
    g_PolyGridUOffset = pUVScale[0] * pGrid->m_xPan;
    g_PolyGridVOffset = pUVScale[1] * pGrid->m_yPan;
    g_PolyGridUScale = (pUVScale[0] / pGrid->m_xScale) * pGrid->m_Scale.x * ((float)pGrid->m_Width / (float)(pGrid->m_Width - 1));
    g_PolyGridVScale = (pUVScale[1] / pGrid->m_yScale) * pGrid->m_Scale.z * ((float)pGrid->m_Height / (float)(pGrid->m_Height - 1));
    // OURS: late drawn-flag assignment matches setup scheduling more closely; original spelling unproven.
    g_PolyGridAlphaScale = (float)pGrid->m_ColorA * (1.0f / 255.0f);
    pGrid->m_Flags |= FLAG_INTERNAL1;
    bClip = OURS_GridNeedsClip(clipFlags);

    vScale.x = pGrid->m_Scale.x * (float)(pGrid->m_Width + 1) / (float)pGrid->m_Width;
    vScale.y = pGrid->m_Scale.y;
    vScale.z = pGrid->m_Scale.z * (float)(pGrid->m_Height + 1) / (float)pGrid->m_Height;
    d3d_SetupTransformation(&pGrid->m_Pos, pGrid->m_Rotation, &vScale, &mObject);
    Mat_Identity(&mCenter);
    mCenter.m[0][3] = -((float)(pGrid->m_Width - 1) * 0.5f);
    mCenter.m[2][3] = -((float)(pGrid->m_Height - 1) * 0.5f);
    if(pGrid->m_Flags & FLAG_UNSIGNED)
        mCenter.m[1][3] = -128.0f;
    MatMul(&mTemp, &pParams->m_View, &mObject);
    MatMul(&mGrid, &mTemp, &mCenter);

    nVerts = pGrid->m_Width * pGrid->m_Height;
    if(nVerts > g_PolyGridVertexCapacity)
    {
        dfree(g_pPolyGridVertices);
        g_pPolyGridVertices = (TLVertex *)dalloc(nVerts * sizeof(TLVertex));
        if(!g_pPolyGridVertices)
        {
            g_PolyGridVertexCapacity = 0;
            return;
        }
        g_PolyGridVertexCapacity = nVerts;
    }

DrawPass:
    if(!(pGrid->m_Flags & FLAG_ENVIRONMENTMAPONLY) || bEnvMap)
    {
        pVerts = g_pPolyGridVertices;
        pVert = pVerts;
        fV = 0.0f;
        y = pGrid->m_Height;    // read once for both data forms (0x2a776)
        if(pGrid->m_Flags & FLAG_UNSIGNED)
        {
            uint8 *pDataRow, *pData;
            uint32 x;
            float fU;

            pDataRow = (uint8 *)pGrid->m_pData;
            while(y--)
            {
                pData = pDataRow;
                fU = 0.0f;
                x = pGrid->m_Width;
                while(x--)
                {
                    PolyGrid_SetupVertexUnsigned(pGrid, pVert, fU, fV, *pData);
                    fU += 1.0f;
                    pData++;
                    pVert++;
                }
                fV += 1.0f;
                pDataRow += pGrid->m_Width;
            }
        }
        else
        {
            char *pDataRow, *pData;
            uint32 x;
            float fU;

            pDataRow = pGrid->m_pData;
            while(y--)
            {
                pData = pDataRow;
                fU = 0.0f;
                x = pGrid->m_Width;
                while(x--)
                {
                    PolyGrid_SetupVertexSigned(pGrid, pVert, fU, fV, *pData);
                    fU += 1.0f;
                    pData++;
                    pVert++;
                }
                fV += 1.0f;
                pDataRow += pGrid->m_Width;
            }
        }

        if(bEnvMap)
            PolyGrid_SetupEnvMapUVs(pGrid);

        if(bForceClip || bClip)
        {
            // Native grows the index list without freeing the previous one.
            if(pGrid->m_nIndices > g_PolyGridIndexCapacity)
            {
                g_pPolyGridIndices = (WORD *)dalloc(pGrid->m_nIndices * sizeof(WORD));
                if(!g_pPolyGridIndices)
                {
                    g_PolyGridIndexCapacity = 0;
                    return;
                }
                g_PolyGridIndexCapacity = pGrid->m_nIndices;
            }

            d3d_TransformSpriteVerts(pVerts, nVerts, &mGrid);

            // Row counts kept in locals (computed before the row loop, 0x2ae9c): with them the grid pointer leaves its
            // register for the whole pass loop, as native.
            nRowIndices = (pGrid->m_Width*3-3)*2;
            nRowTris = (pGrid->m_Width-1)*2;
            pRow = pGrid->m_pIndices;
            pOutIndex = g_pPolyGridIndices;
            for(y=pGrid->m_Height-1; y; y--)
            {
                pTri = pRow;
                for(x=nRowTris; x; x--)
                {
    // OURS: live destination of the actual clipped triangle copy.
    TLVertex *copy=clipVerts;
                    result = ours_ClassifyShadowTriangle_08610(clipFlags, &triFlags,
                        &pVerts[pTri[0]], &pVerts[pTri[1]], &pVerts[pTri[2]]);
                    if(result == 0)
                    {
                        *pOutIndex++ = pTri[0];
                        *pOutIndex++ = pTri[1];
                        *pOutIndex++ = pTri[2];
                    }
                    else if(result != 1)
                    {
                        copy[0] = pVerts[pTri[0]];
                        copy[1] = pVerts[pTri[1]];
                        copy[2] = pVerts[pTri[2]];
                        pClip = clipVerts;
                        nClip = 3;
                        if(d3d_ClipPolygon(triFlags, &pClip, &nClip))
                        {
                            uint32 j=(uint32)nClip; TLVertex *pProj=pClip; while(j) { --j; ProjectVertexToScreen(pProj,&g_ViewParams); ++pProj; }
                            g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, 0x1c4, pClip, nClip, 0x1c);
                        }
                    }
                    pTri += 3;
                }
                pRow += nRowIndices;
            }

            nIndices = pOutIndex - g_pPolyGridIndices;
            if(nIndices > 0)
            {
                OURS_GridGlobalStage(pVerts,nVerts);
                g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0x1c4, pVerts, nVerts,
                    g_pPolyGridIndices, nIndices, 0x1c);
            }
        }
        else
        {
            DMatrix *tempMatrix=&mTemp2;
            DVector finalTemp; DVector *tempPtr=&finalTemp;
            MatMul(tempMatrix, &pParams->m_FullTransform, &mObject);
            MatMul(&mFinal, tempMatrix, &mCenter);
            pVert=pVerts; for(i=nVerts;i;--i) {pVert->rhw = OURS_ProjectGridWithTemp(&mFinal, &pVert->m_Vec,*tempPtr); ++pVert;}
            if(pGrid->m_nIndices)
                g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0x1c4, pVerts, nVerts,
                    pGrid->m_pIndices, pGrid->m_nIndices, 0x1c);
        }
    }

    if(pGrid->m_pEnvMap && !bEnvMap)
    {
        if(d3d_BindWorldTexture(pGrid->m_pEnvMap, g_NormalTextureStage))
        {
            bEnvMap = 1;
            goto DrawPass;
        }
    }
}

// B2 0x2c850 (unsigned data) / 0x2c990 (signed: colour index biased by 128): one grid vertex from its column x, row z
// and height sample. -Qip static helpers: grid, vertex and sample in eax/edx/ecx, the column in st0 (the first float
// argument), the row on the stack; that argument order is fixed by those slots. The specular word is not written.
static void PolyGrid_SetupVertexUnsigned(PolyGridView *pGrid, TLVertex *pVert, float x, float z, uint32 value)
{
    pVert->m_Vec.x = x;
    pVert->m_Vec.y = (float)value;
    pVert->m_Vec.z = z;
    pVert->rgb.r = g_LightScaleMaps[0][(uint8)pGrid->m_ColorTable[value].r];
    pVert->rgb.g = g_LightScaleMaps[1][(uint8)pGrid->m_ColorTable[value].g];
    pVert->rgb.b = g_LightScaleMaps[2][(uint8)pGrid->m_ColorTable[value].b];
    pVert->rgb.a = (uint8)(g_PolyGridAlphaScale * pGrid->m_ColorTable[value].a);
    pVert->tu = (x + g_PolyGridUOffset) * g_PolyGridUScale;
    pVert->tv = (z + g_PolyGridVOffset) * g_PolyGridVScale;
}

static void PolyGrid_SetupVertexSigned(PolyGridView *pGrid, TLVertex *pVert, float x, float z, int value)
{
    pVert->m_Vec.x = x;
    pVert->m_Vec.y = (float)value;
    pVert->m_Vec.z = z;
    pVert->rgb.r = g_LightScaleMaps[0][(uint8)pGrid->m_ColorTable[value+128].r];
    pVert->rgb.g = g_LightScaleMaps[1][(uint8)pGrid->m_ColorTable[value+128].g];
    pVert->rgb.b = g_LightScaleMaps[2][(uint8)pGrid->m_ColorTable[value+128].b];
    pVert->rgb.a = (uint8)(g_PolyGridAlphaScale * pGrid->m_ColorTable[value+128].a);
    pVert->tu = (x + g_PolyGridUOffset) * g_PolyGridUScale;
    pVert->tv = (z + g_PolyGridVOffset) * g_PolyGridVScale;
}

// B2 0x2cad0: the environment-map UVs of the interior vertices from the (signed) height field: the sample plus its
// left and upper neighbours give the two slope terms, normalised and biased into 0..1. Border vertices keep the base
// UVs.
static void PolyGrid_SetupEnvMapUVs(PolyGridView *pGrid)
{
    TLVertex *pVertRow, *pVert;
    char *pDataRow, *pData;
    uint32 x, y;
    float a, b, inv;

    pVertRow = g_pPolyGridVertices + pGrid->m_Width + 1;
    pDataRow = pGrid->m_pData + pGrid->m_Width + 1;
    y = pGrid->m_Height - 2;
    while(y--)
    {
        pVert = pVertRow;
        pData = pDataRow;
        x = pGrid->m_Width - 2;
        while(x--)
        {
            a = (float)(*pData + *(pData-1));
            b = (float)(*pData + *(pData - pGrid->m_Width));
            inv = 1.0f / (float)sqrt(a*a + b*b);
            pVert->tu = a*inv + 0.5f;
            pVert->tv = b*inv + 0.5f;
            pVert++;
            pData++;
        }
        pVertRow += pGrid->m_Width;
        pDataRow += pGrid->m_Width;
    }
}
#endif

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
    g_pPolyGridVertices = 0;
    g_PolyGridVertexCapacity = 0;
    g_pPolyGridIndices = 0;
    g_PolyGridIndexCapacity = 0;
}
void d3d_PolyGridTerm()
{
    dfree(g_pPolyGridVertices);
    dfree(g_pPolyGridIndices);
    g_pPolyGridVertices = 0;
    g_PolyGridVertexCapacity = 0;
    g_pPolyGridIndices = 0;
    g_PolyGridIndexCapacity = 0;
}
