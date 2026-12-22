// Blood II reconstruction -- d3d.ren polygrid drawing and its queue drivers. File name OURS.
// BINARY_DECOMPILED from B2 2.1 and SDK 24.2a. Both renderers use the same height field, colour table,
// transforms and fill passes. The SDK (0x28330) expands all three setup helpers. Its outer pass loop,
// per-triangle classification, projection templates and stage binding differ from retail.
// OURS names and private type views unless identified below. Original source spelling unknown.
// AVP2-Reconstructed drawpolygrid.cpp was consulted only for algorithm ideas; no AVP2 source text is retained.

#include "r_common.h"
#include "d3d_texture_types.h"
#include "r_lighting.h"
#include "r_object_queues.h"
#ifndef RENDERER_SOFT
#include "d3d_texture.h"
#endif
#include "r_frame.h"
#include "ours_lt1_view_params.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include <math.h>
#include <stddef.h>
#include <string.h>

// ---------------------------------------------------------------------------------------------------------------------
// Blood II 2.1 d3d.ren (B2): the native polygrid unit, 0x2a180..0x2cd5f. BINARY_DECOMPILED against the shipping
// instructions; all names below are OURS unless they are existing renderer interfaces. Native unit order (code and
// .data1 0x10058e50..): the discarded copies of the header inlines (Mat_Identity 0x2a180 kept, the sphere test 0x2a1c0
// kept, d3d_SetupTransformation, the six clippers, ProjectVertexToScreen), d3d_PolyGridPreFrame, d3d_ProcessPolyGrid,
// d3d_DrawSolidPolyGrids, r_DrawPolyGrid (stack entry 0x2a360, register body 0x2a36c), its three static helpers
// 0x2c850/0x2c990/0x2cad0, d3d_TransformSpriteVerts 0x2cbd0, d3d_DrawTranslucentPolyGrids, r_TermPolyGridDraw,
// r_InitPolyGridDraw. Still packaged elsewhere (OURS): PreFrame/ProcessPolyGrid and the two lists (d3d_objectqueues.cpp,
// .bss 0x10053700/0x1005370c just below this unit's statics) and d3d_TransformSpriteVerts (drawsprite.cpp part 3).

struct PolyGrid_t;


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

// SDK 0x10049708..0x1004972b. Shogo Linux glx.ren has local g_TriVertList, g_TriVertListSize,
// g_TriIndexList, g_TriIndexListSize, g_xPan, g_yPan, g_xScale, g_yScale and g_PolyGridAlpha.
// The B2 unit's file statics (.bss 0x10053718..0x1005373b; names OURS). Static: the UV terms are not aliased by the grid
// pointer, so the (float)width shared by the UV scale and the object scale is converted once (0x2a4ba). ICL lays them
// out in first-reference order of r_DrawPolyGrid.
static TLVertex *g_pPolyGridVertices;        // 0x10053730
static uint32 g_PolyGridVertexCapacity;      // 0x1005372c
static WORD *g_pPolyGridIndices;             // 0x10053738
static uint32 g_PolyGridIndexCapacity;       // 0x10053734
static float g_PolyGridUOffset, g_PolyGridVOffset;    // 0x10053718
static float g_PolyGridUScale, g_PolyGridVScale;      // 0x10053720
static float g_PolyGridAlphaScale;                    // 0x10053728


// The sphere clip test (OURS: header placement of an inline the particle unit expands; this unit refuses it at its
// only call, so the kept copy 0x2a1c0 is this unit's, its zero packet 0x10058e58).
#define ALL_CLIP_FLAGS 0x3f
#ifdef RENDERER_SOFT
// Soft calls the kept common/setupmodel and transform copies at 0x1b332 / 0x1b4a9.
#include "r_object_transform.h"
int d3d_GetSphereClipFlags(DVector *, float, DPlane *, DDWORD *);
#else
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
#endif

#ifdef D3D_SDK242
// Same SDK binding code as the sprite and model units. SDK 0x28494 calls 0x248f0,
// 0x2849d calls the unbind at 0x248a0. The pass-loop bind expands at 0x29f98.
// OURS name for the SDK stage update.
inline void d3d_SetCurrentTexture(SharedTexture *pShared, int stage)
{
    RTextureNode *pNode = pShared->m_pRenderData;
    RTexture_t *pTexture = &pNode->m_Tex;
    g_pBoundTextures[stage]=pTexture;
    if(pNode->m_Tex.m_FrameCode!=g_CurFrameCode)
    {
        dl_Remove(&pNode->m_Link);
        dl_Insert(g_Textures.m_pPrev,&pNode->m_Link);
        g_pStruct->m_Unknown40[0]+=pNode->m_Tex.m_MemoryUse;
        pNode->m_Tex.m_FrameCode=g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(stage,pNode->m_Tex.m_pD3DTexture);
    g_NormalTextureUScale=pNode->m_Tex.m_UScale;
    g_NormalTextureVScale=pNode->m_Tex.m_VScale;
    ++g_nTextureChanges;
}

// OURS name. SDK 0x248f0 is called by both 0x28494 and 0x2aa44. In the billboard
// path the same test and the stage update (callee of 0x2492f) expand inline.
inline int r_BindSpriteTexture(SharedTexture *pShared)
{
    if(pShared->m_pRenderData)
    {
        if(&pShared->m_pRenderData->m_Tex == g_pBoundTextures[g_NormalTextureStage])
            return 1;
    }
    else if(!d3d_LoadTexture(pShared))
        return 0;
    d3d_SetCurrentTexture(pShared, g_NormalTextureStage);
    return 1;
}

// SDK 0x2849d and debug bounds at 0x2497c share the 0x248a0 unbind.
inline void r_DisableTexture()
{
    if (g_pBoundTextures[g_NormalTextureStage])
    {
        g_pD3DDevice->SetTexture(0, 0);
        g_pBoundTextures[g_NormalTextureStage] = 0;
    }
}

template<class V>
inline void r_TransformPoints(V *pVerts, int nVerts, DMatrix *pMat)
{
    while(nVerts)
    {
        MatVMul_InPlace_H(pMat, &pVerts->m_Vec);
        --nVerts;
        ++pVerts;
    }
}
#define D3D_CLIPPER_SDK_TEMPLATES
#else
#include "r_sprite_transform.h"
// The triangle classifier of the model shadow unit (0x8610): 0 inside, 1 outside, else crossing (*pOutFlags = the
// planes still to clip). Name of the kept definition OURS.
#include "d3d_model_shadow_geometry.h"

#ifdef RENDERER_SOFT
// LT1 software renderer, Shogo ELF signatures. The existing texture and
// triangle helpers are shared with other software drawing passes.
#define ours_ClassifyShadowTriangle_08610 r_GetTriClipStatus
extern int r_GetTriClipStatus(uint32, uint32 *, TLVertex *, TLVertex *, TLVertex *);
extern int d3d_SetTexture(SharedTexture *, int, int);
extern void d3d_DisableTexture();
extern float g_GridTextureScale[2]; // OURS, 0x5c648
#include "../software/soft_spans.h"

float r_CalcDoubleArea(DVector *, DVector *, DVector *);

// Soft 0x1aee0. The software span walker requires consistent winding.
void r_DrawIndexedTris(TLVertex *verts, WORD *indices, int count)
{
    TLVertex tri[3];
    while(count >= 3)
    {
        if(r_CalcDoubleArea(&verts[indices[0]].m_Vec, &verts[indices[1]].m_Vec, &verts[indices[2]].m_Vec) > 0.0f)
        {
            tri[0] = verts[*indices++];
            tri[1] = verts[*indices++];
            tri[2] = verts[*indices++];
        }
        else
        {
            tri[2] = verts[*indices++];
            tri[1] = verts[*indices++];
            tri[0] = verts[*indices++];
        }
        r_RasterizePoly(tri, 3, 0, 255, 1, r_DrawTRW);
        count -= 3;
    }
}
#else
// The stage texture bind of the B2 draw passes (same helpers as d3d_world_cached.cpp and drawsprite.cpp): the base
// texture site calls the kept copy 0xae40, the environment-map site expands it (0x2c68d..0x2c7e6).

inline RTexture_t *r_FindStageTexture(RTexture_t *pList, int stage)
{
    RTexture_t *pCur;
    for(pCur=pList;pCur;pCur=pCur->m_pNext)
        if(pCur->m_Stage==(uint8)stage)
            return pCur;
    return 0;
}
inline void r_SetCurrentTexture(RTexture_t *pTexture)
{
    g_pBoundTextures[pTexture->m_Stage]=pTexture;
    if(pTexture->m_FrameCode!=g_CurFrameCode)
    {
        dl_Remove(&pTexture->m_Link);
        dl_Insert(g_Textures.m_pPrev,&pTexture->m_Link);
        g_pStruct->m_Unknown40[0]+=pTexture->m_MemoryUse;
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
    RTexture_t *pTexture, *pHead=pShared->m_pRenderData;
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
            RTexture_t *pNew=d3d_LoadTexture(pShared,stage,1);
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

#endif
#endif
#include "d3d_clipper.h"
#include "lt1_project_vertex.h"

#ifdef D3D_SDK242
#include "d3d_clip_planes.h"

// Genuine LT 3d_ops.h triangle classification (TEST_TRICLIP / r_GetTriClipStatus), with the LT1 plane tests above.
// 0 = fully inside, 1 = fully outside, 2 = clipped (outClipMask = remaining planes).

// SDK 0x28330+0x16b2 compares AL, like the model triangles.
inline uint8 r_GetTriClipStatus(uint32 clipMask, uint32 *outClipMask, DVector *pV1, DVector *pV2, DVector *pV3)
{
	int added;

	if(clipMask & 1)
		TEST_TRICLIP(NEARTEST, 1|4|8|16|32|2)

	if(clipMask & 4)
		TEST_TRICLIP(LEFTTEST, 4|8|16|32|2)

	if(clipMask & 8)
		TEST_TRICLIP(TOPTEST, 8|16|32|2)

	if(clipMask & 16)
		TEST_TRICLIP(RIGHTTEST, 16|32|2)

	if(clipMask & 32)
		TEST_TRICLIP(BOTTOMTEST, 32|2)

	if(clipMask & 2)
		TEST_TRICLIP(FARTEST, 2)

	return 0;
}

// Shogo Mac SW-Renderer r_DrawPolyGrid (0x12dec) calls r_TransformPoints at +0x4b8,
// r_ProjectPoints on crossing triangles at +0x668 and r_ProjectPointsNoAssert on
// the indexed batch at +0xa88. The latter uses the global matrix at view +0x15c.
// TCoord_NoTranslate leaves the grid texture coordinates alone.
class TCoord_NoTranslate
{
public:
    template<class V> static void HandleTCoords(V *) {}
};

template<class V, class TC>
inline void r_ProjectPointsNoAssert2(V *pVerts, int nVerts, TC *coords)
{
    DMatrix *pMat = &g_ViewParams.m_DeviceTimesProjection;
    while(nVerts)
    {
        --nVerts;
        pVerts->rhw = MatVMul_InPlace_H(pMat, &pVerts->m_Vec);
        TC::HandleTCoords(pVerts);
        ++pVerts;
    }
}

template<class V>
inline void r_ProjectPointsNoAssert(V *pVerts, int nVerts)
{
    r_ProjectPointsNoAssert2(pVerts, nVerts, (TCoord_NoTranslate *)NULL);
}

template<class V>
inline void r_ProjectPoint(V *pVert)
{
    ProjectVertexToScreen(pVert, &g_ViewParams);
}

template<class V, class TC>
inline void r_ProjectPoints3(V *pVerts, int nVerts, TC *coords)
{
    while(nVerts)
    {
        --nVerts;
        r_ProjectPoint(pVerts);
        TC::HandleTCoords(pVerts);
        ++pVerts;
    }
}

template<class V>
inline void r_ProjectPoints(V *pVerts, int nVerts)
{
    r_ProjectPoints3(pVerts, nVerts, (TCoord_NoTranslate *)NULL);
}

#endif
#ifdef RENDERER_SOFT
// Mac SW-Renderer r_SetupVertexPosU / r_SetupVertexPos take unsigned
// and signed byte samples respectively.
#define PolyGrid_SetupVertexUnsigned r_SetupVertexPosU
#define PolyGrid_SetupVertexSigned r_SetupVertexPos
typedef uint8 GridUnsignedSample;
typedef char GridSignedSample;
#else
typedef uint32 GridUnsignedSample;
typedef int GridSignedSample;
#endif
static void PolyGrid_SetupVertexUnsigned(PolyGridView *pGrid, TLVertex *pVert, float x, float z, GridUnsignedSample value);
static void PolyGrid_SetupVertexSigned(PolyGridView *pGrid, TLVertex *pVert, float x, float z, GridSignedSample value);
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
#ifndef D3D_SDK242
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
#endif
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
#ifdef D3D_SDK242
    int nClip, nIndices;
    uint8 result;
#else
    int nClip, result, nIndices;
#endif
    float fV;
    WORD *pRow, *pTri, *pOutIndex;
    uint32 nRowTris, nRowIndices;

    if(!pGrid->m_pData)
        return;

    // Keep the X/Y/Z half-extent initialization order.
    uint32 width=pGrid->m_Width, height=pGrid->m_Height;
    vHalf.x = (float)width * 0.5f * pGrid->m_Scale.x;
    vHalf.y = 128.0f * pGrid->m_Scale.y;
    vHalf.z = (float)height * 0.5f * pGrid->m_Scale.z;
    if(!d3d_GetSphereClipFlags(&pGrid->m_Pos, VEC_MAG(vHalf) + 1.0f, pParams->m_ClipPlanes, &clipFlags))
        return;

    if(!pGrid->m_pSprite || !pGrid->m_SpriteTracker.m_pCurFrame || !pGrid->m_SpriteTracker.m_pCurFrame->m_pTex ||
#ifdef RENDERER_SOFT
        !d3d_SetTexture(pGrid->m_SpriteTracker.m_pCurFrame->m_pTex, 0, 0))
        d3d_DisableTexture();
#elif defined(D3D_SDK242)
        !r_BindSpriteTexture(pGrid->m_SpriteTracker.m_pCurFrame->m_pTex))
        r_DisableTexture();
#else
        !d3d_BindWorldTexture(pGrid->m_SpriteTracker.m_pCurFrame->m_pTex, g_NormalTextureStage))
        d3d_DisableTexture();
#endif

#ifdef RENDERER_SOFT
    // 0x1b37d..0x1b464: raw pan, reciprocal texture scales, no second pass.
    g_PolyGridUOffset = pGrid->m_xPan;
    g_PolyGridVOffset = pGrid->m_yPan;
    g_PolyGridUScale = (g_GridTextureScale[1] / pGrid->m_xScale) * pGrid->m_Scale.x;
    g_PolyGridVScale = (g_GridTextureScale[0] / pGrid->m_yScale) * pGrid->m_Scale.z;
    g_PolyGridAlphaScale = (float)pGrid->m_ColorA * (1.0f / 255.0f);
    pGrid->m_Flags |= FLAG_INTERNAL1;
    bClip = OURS_GridNeedsClip(clipFlags);
#else
    bEnvMap = 0;
#ifdef D3D_SDK242
    // Shogo Linux glx.ren r_DrawPolyGrid +0x271..+0x32b. First apply the reciprocal
    // texture scales and object scales, then correct for the intervals between samples.
    g_PolyGridUOffset = g_NormalTextureUScale * pGrid->m_xPan;
    g_PolyGridVOffset = g_NormalTextureVScale * pGrid->m_yPan;
    g_PolyGridUScale = (1.0f / pGrid->m_xScale * g_NormalTextureUScale) * pGrid->m_Scale.x;
    g_PolyGridVScale = (1.0f / pGrid->m_yScale * g_NormalTextureVScale) * pGrid->m_Scale.z;
    g_PolyGridUScale *= ((float)pGrid->m_Width / (float)(pGrid->m_Width - 1));
    g_PolyGridVScale *= ((float)pGrid->m_Height / (float)(pGrid->m_Height - 1));
    g_PolyGridAlphaScale = (float)pGrid->m_ColorA / 255.0f;
    pGrid->m_Flags |= FLAG_INTERNAL1;
    bClip = !!(clipFlags & ALL_CLIP_FLAGS);
#else
    // The stage-0 UV scale through a row pointer (the global is loaded before the grid terms, 0x2a4f7..); bClip here:
    // computed right after the UV statics it reorders their .bss layout (native UO..alpha).
    float *pUVScale = g_TextureUVScale[0];
    g_PolyGridUOffset = pUVScale[0] * pGrid->m_xPan;
    g_PolyGridVOffset = pUVScale[1] * pGrid->m_yPan;
    g_PolyGridUScale = (pUVScale[0] / pGrid->m_xScale) * pGrid->m_Scale.x * ((float)pGrid->m_Width / (float)(pGrid->m_Width - 1));
    g_PolyGridVScale = (pUVScale[1] / pGrid->m_yScale) * pGrid->m_Scale.z * ((float)pGrid->m_Height / (float)(pGrid->m_Height - 1));
    g_PolyGridAlphaScale = (float)pGrid->m_ColorA * (1.0f / 255.0f);
    pGrid->m_Flags |= FLAG_INTERNAL1;
    bClip = OURS_GridNeedsClip(clipFlags);
#endif

#endif
    vScale.x = pGrid->m_Scale.x * (float)(pGrid->m_Width + 1) / (float)pGrid->m_Width;
    vScale.y = pGrid->m_Scale.y;
    vScale.z = pGrid->m_Scale.z * (float)(pGrid->m_Height + 1) / (float)pGrid->m_Height;
    d3d_SetupTransformation(&pGrid->m_Pos, pGrid->m_Rotation, &vScale, &mObject);
    Mat_Identity(&mCenter);
    mCenter.m[0][3] = -((float)(pGrid->m_Width - 1) * 0.5f);
    mCenter.m[2][3] = -((float)(pGrid->m_Height - 1) * 0.5f);
    if(pGrid->m_Flags & FLAG_UNSIGNED)
        mCenter.m[1][3] = -128.0f;
    MatMul(&mTemp, &pParams->m_mView, &mObject);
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

#ifndef RENDERER_SOFT
#ifdef D3D_SDK242
    for(;;)
    {
#else
DrawPass:
#endif
    if(!(pGrid->m_Flags & FLAG_ENVIRONMENTMAPONLY) || bEnvMap)
#endif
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

#ifndef RENDERER_SOFT
        if(bEnvMap)
            PolyGrid_SetupEnvMapUVs(pGrid);
#endif

#ifdef RENDERER_SOFT
        // 1b734..1bc71 handles the unclipped grid first, then exits.
        if(!bForceClip && !bClip)
        {
            MatMul(&mTemp2, &pParams->m_FullTransform, &mObject);
            MatMul(&mFinal, &mTemp2, &mCenter);
            pVert = pVerts;
            for(i = nVerts; i--; )
            {
                pVert->rhw = MatVMul_InPlace_H(&mFinal, &pVert->m_Vec);
                ++pVert;
            }
            if(pGrid->m_nIndices)
                r_DrawIndexedTris(pVerts, pGrid->m_pIndices, pGrid->m_nIndices);
            return;
        }
#else
        if(bForceClip || bClip)
#endif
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

#ifdef D3D_SDK242
            r_TransformPoints(pVerts, nVerts, &mGrid);
#else
            d3d_TransformSpriteVerts(pVerts, nVerts, &mGrid);
#endif

            // Row counts kept in locals (computed before the row loop, 0x2ae9c): with them the grid pointer leaves its
            // register for the whole pass loop, as native.
            nRowIndices = (pGrid->m_Width*3-3)*2;
            nRowTris = (pGrid->m_Width-1)*2;
            pRow = pGrid->m_pIndices;
            pOutIndex = g_pPolyGridIndices;
#ifdef D3D_SDK242
            for(y=pGrid->m_Height-1; y--;)
            {
                pTri = pRow;
                for(x=nRowTris; x--;)
                {
                    result = r_GetTriClipStatus(clipFlags, &triFlags,
                        &pVerts[pTri[0]].m_Vec, &pVerts[pTri[1]].m_Vec, &pVerts[pTri[2]].m_Vec);
                    if(result == 0)
                    {
                        pOutIndex[0] = pTri[0];
                        pOutIndex[1] = pTri[1];
                        pOutIndex[2] = pTri[2];
                        pOutIndex += 3;
                    }
                    else if(result != 1)
                    {
                        clipVerts[0] = pVerts[pTri[0]];
                        clipVerts[1] = pVerts[pTri[1]];
                        clipVerts[2] = pVerts[pTri[2]];
#else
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
#endif
                        pClip = clipVerts;
                        nClip = 3;
                        if(d3d_ClipPolygon(triFlags, &pClip, &nClip))
                        {
#ifdef D3D_SDK242
                            r_ProjectPoints(pClip, nClip);
#else
                            uint32 j=(uint32)nClip; TLVertex *pProj=pClip; while(j) { --j; ProjectVertexToScreen(pProj,&g_ViewParams); ++pProj; }
#endif
#ifdef RENDERER_SOFT
                            // 0x1d1b8..0x1d32e: sum fan areas and reverse a clockwise polygon.
                            float area = 0.0f;
                            int k;
                            for(k=0; k<nClip-2; ++k)
                                area += r_CalcDoubleArea(&pClip[0].m_Vec, &pClip[k+1].m_Vec, &pClip[k+2].m_Vec);
                            if(area < 0.0f)
                            {
                                static TLVertex reversed[20]; // 0x5bf4c..0x5c1cb
                                for(k=0; k<nClip; ++k)
                                    reversed[nClip-1-k] = pClip[k];
                                r_RasterizePoly(reversed, nClip, 0, 255, 1, r_DrawTRW);
                            }
                            else
                                r_RasterizePoly(pClip, nClip, 0, 255, 1, r_DrawTRW);
#else
                            g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, D3DFVF_TLVERTEX, pClip, nClip, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
#endif
                        }
                    }
                    pTri += 3;
                }
                pRow += nRowIndices;
            }

            nIndices = pOutIndex - g_pPolyGridIndices;
            if(nIndices > 0)
            {
#ifdef D3D_SDK242
                r_ProjectPointsNoAssert(pVerts, nVerts);
#else
                OURS_GridGlobalStage(pVerts,nVerts);
#endif
#ifdef RENDERER_SOFT
                r_DrawIndexedTris(pVerts, g_pPolyGridIndices, nIndices);
#else
                g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, pVerts, nVerts,
                    g_pPolyGridIndices, nIndices, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
#endif
            }
        }
#ifndef RENDERER_SOFT
        else
        {
#ifdef D3D_SDK242
            MatMul(&mTemp2, &pParams->m_FullTransform, &mObject);
            MatMul(&mFinal, &mTemp2, &mCenter);
            pVert = pVerts;
            for(i = nVerts; i--; )
            {
                pVert->rhw = MatVMul_InPlace_H(&mFinal, &pVert->m_Vec);
                ++pVert;
            }
#else
            DMatrix *tempMatrix=&mTemp2;
            DVector finalTemp; DVector *tempPtr=&finalTemp;
            MatMul(tempMatrix, &pParams->m_FullTransform, &mObject);
            MatMul(&mFinal, tempMatrix, &mCenter);
            pVert=pVerts; for(i=nVerts;i;--i) {pVert->rhw = OURS_ProjectGridWithTemp(&mFinal, &pVert->m_Vec,*tempPtr); ++pVert;}
#endif
            if(pGrid->m_nIndices)
                g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, pVerts, nVerts,
                    pGrid->m_pIndices, pGrid->m_nIndices, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
        }
#endif
    }

#ifndef RENDERER_SOFT
#ifdef D3D_SDK242
        if(!pGrid->m_pEnvMap || bEnvMap || !r_BindSpriteTexture(pGrid->m_pEnvMap))
            break;
        bEnvMap = 1;
    }
#else
    if(pGrid->m_pEnvMap && !bEnvMap)
    {
        if(d3d_BindWorldTexture(pGrid->m_pEnvMap, g_NormalTextureStage))
        {
            bEnvMap = 1;
            goto DrawPass;
        }
    }
#endif
#endif
}

// B2 0x2c850 (unsigned data) / 0x2c990 (signed: colour index biased by 128): one grid vertex from its column x, row z
// and height sample. -Qip static helpers: grid, vertex and sample in eax/edx/ecx, the column in st0 (the first float
// argument), the row on the stack; that argument order is fixed by those slots. The specular word is not written.
static void PolyGrid_SetupVertexUnsigned(PolyGridView *pGrid, TLVertex *pVert, float x, float z, GridUnsignedSample value)
{
    pVert->m_Vec.x = x;
    pVert->m_Vec.y = (float)value;
    pVert->m_Vec.z = z;
#ifdef RENDERER_SOFT
    pVert->rgb.r = (uint8)pGrid->m_ColorTable[value].r;
    pVert->rgb.g = (uint8)pGrid->m_ColorTable[value].g;
    pVert->rgb.b = (uint8)pGrid->m_ColorTable[value].b;
#else
    pVert->rgb.r = g_LightScaleMaps[0][(uint8)pGrid->m_ColorTable[value].r];
    pVert->rgb.g = g_LightScaleMaps[1][(uint8)pGrid->m_ColorTable[value].g];
    pVert->rgb.b = g_LightScaleMaps[2][(uint8)pGrid->m_ColorTable[value].b];
#endif
    pVert->rgb.a = (uint8)(g_PolyGridAlphaScale * pGrid->m_ColorTable[value].a);
    pVert->tu = (x + g_PolyGridUOffset) * g_PolyGridUScale;
    pVert->tv = (z + g_PolyGridVOffset) * g_PolyGridVScale;
}

static void PolyGrid_SetupVertexSigned(PolyGridView *pGrid, TLVertex *pVert, float x, float z, GridSignedSample value)
{
    pVert->m_Vec.x = x;
    pVert->m_Vec.y = (float)value;
    pVert->m_Vec.z = z;
#ifdef RENDERER_SOFT
    pVert->rgb.r = (uint8)pGrid->m_ColorTable[value+128].r;
    pVert->rgb.g = (uint8)pGrid->m_ColorTable[value+128].g;
    pVert->rgb.b = (uint8)pGrid->m_ColorTable[value+128].b;
#else
    pVert->rgb.r = g_LightScaleMaps[0][(uint8)pGrid->m_ColorTable[value+128].r];
    pVert->rgb.g = g_LightScaleMaps[1][(uint8)pGrid->m_ColorTable[value+128].g];
    pVert->rgb.b = g_LightScaleMaps[2][(uint8)pGrid->m_ColorTable[value+128].b];
#endif
    pVert->rgb.a = (uint8)(g_PolyGridAlphaScale * pGrid->m_ColorTable[value+128].a);
    pVert->tu = (x + g_PolyGridUOffset) * g_PolyGridUScale;
    pVert->tv = (z + g_PolyGridVOffset) * g_PolyGridVScale;
}

#ifndef RENDERER_SOFT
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

#else
// Soft 0x1d660. Signed double area for winding in screen space.
float r_CalcDoubleArea(DVector *a, DVector *b, DVector *c)
{
    return a->x*b->y - b->x*a->y + a->y*c->x - a->x*c->y + c->y*b->x - c->x*b->y;
}

#define d3d_DrawSolidPolyGrids r_DrawSolidPolyGrids
#define d3d_DrawTranslucentPolyGrids r_DrawTranslucentPolyGrids
#endif
// Polygrid queue drivers, d3d.ren 2.1 0x2a2f0 and 0x2cc90.
#include "r_slots.h"
#define ASSERT(exp)
#include "struct_bank.h"
struct PolyGrid_t;
struct OursPolyGridLink { DLink link; PolyGrid_t *object; };

static void ours_DrawPolyGridList(DLink *head)
{
    DLink *link, *next;
    OursPolyGridLink *entry;

    for(link=head->m_pNext; link!=head; link=next)
    {
        entry=(OursPolyGridLink *)link->m_pData;
        next=link->m_pNext;
        r_DrawPolyGrid(entry->object,&g_ViewParams,0);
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
void r_InitPolyGridDraw()
{
    g_pPolyGridVertices = 0;
    g_PolyGridVertexCapacity = 0;
    g_pPolyGridIndices = 0;
    g_PolyGridIndexCapacity = 0;
}
void r_TermPolyGridDraw()
{
    dfree(g_pPolyGridVertices);
    dfree(g_pPolyGridIndices);
    g_pPolyGridVertices = 0;
    g_PolyGridVertexCapacity = 0;
    g_pPolyGridIndices = 0;
    g_PolyGridIndexCapacity = 0;
}
