// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: drawsprite.cpp (sibling/descendant evidence); Jupiter TLVertex header seed, licence unclear.
// Sprite drawing adapts the AVP2/Jupiter renderer. Vertex projection uses released AppHeaders MatVMul_InPlace_H.
// r_ProjectSpriteVerts, d3d.ren 2.1 0x2e7b0
// One unit in every renderer. d3d.ren 2.1: 0x2e460..0x32c5a, .data1 0x58f48..; soft.ren 2.1: 0x1dc50..0x21a1f, .data1
// 0x64238... Names: Shogo Linux glx.ren and soft.ren, except where marked OURS.
#include "r_slots.h"
#include "d3d_texture_types.h"
#include "r_object_types.h"
#include "d3d_device.h"
#include "r_lighting.h"
#include "r_object_queues.h"
#include "r_world.h"
#include "r_scene.h"
#include "../software/soft_raster.h"
#include "d3d_clip_state.h"
#include "d3d_texture.h"
#include "r_frame.h"
#include "ours_lt1_view_params.h"
#include "lt1_light_grid.h"
#include "3d_ops.h"
#define ASSERT(exp)		// release build
#include "struct_bank.h"
#include "counter.h"

// OURS: projection pass helper (name ours), software and SDK builds; the B2 form is in the B2 section below.
#include "r_projection.h"

#include "matrix_ops.h"

// OURS (binary-guided; AVP2 and Jupiter descendants): LT1 sprite layouts and
// function boundaries remain provisional. Source ancestry covers the callback,
// state scope, camera-facing and rotatable draw paths, and the per-edge HPOLY
// clip. B2.1 reads support SpriteInstance_t offsets 0x28, 0x38, 0x44, 0x54,
// 0x12c, 0x130, and 0x13c. The 300-vertex workspace is observed at d3d.ren
// 0x2e7f0. Texture cache ownership, light lookup, and fog-alpha semantics remain
// uncertain; the bodies below keep those paths explicit and ordinary C++.
// Object colour bytes +0x30..+0x33 are R, G, B, A (engine LTObject m_ColorR..m_ColorA, strict in
// servermgr_lt1.h); both renderers scale +0x30 by GlobalLightScale.x into the vertex red channel.
struct SpriteObjectColor { uint8 r, g, b, a; };
// OURS: plane expressions/layout adapted from d3d_clip.cpp; this ordinary-source
// expansion follows renderer_jupiter/polyclip.h while keeping the six clipping passes
// in the camera-facing callback's source body, as the B2 call graph suggests.
#ifdef D3D_SDK242
#include "d3d_clip_api.h"
#endif
#define RSP_NEARTEST(v) (!((v).z < g_ViewParams.m_NearZ))
#define RSP_FARTEST(v) (!((v).z > g_ViewParams.m_ClipFarZ))
#define RSP_LEFTTEST(v) (!(-(v).z >= (v).x))
#define RSP_TOPTEST(v) (!((v).y >= (v).z))
#define RSP_RIGHTTEST(v) (!((v).x >= (v).z))
#define RSP_BOTTOMTEST(v) (!(-(v).z >= (v).y))
#define RSP_DONEAR(pt1, pt2) { DVector &vOut = pOut->m_Vec; t = (g_ViewParams.m_NearZ - pt1.z) / (pt2.z - pt1.z); vOut.x = pt1.x + t * (pt2.x - pt1.x); vOut.y = pt1.y + t * (pt2.y - pt1.y); vOut.z = g_ViewParams.m_NearZ; }
#define RSP_DOFAR(pt1, pt2) { DVector &vOut = pOut->m_Vec; t = (g_ViewParams.m_ClipFarZ - pt1.z) / (pt2.z - pt1.z); vOut.x = pt1.x + t * (pt2.x - pt1.x); vOut.y = pt1.y + t * (pt2.y - pt1.y); vOut.z = g_ViewParams.m_ClipFarZ; }
#define RSP_DOLEFT(pt1, pt2) { DVector &vOut = pOut->m_Vec; float z; t = -(pt1.x + pt1.z) / ((pt2.x - pt1.x) + pt2.z - pt1.z); vOut.y = pt1.y + t * (pt2.y - pt1.y); z = pt1.z + t * (pt2.z - pt1.z); vOut.z = z; vOut.x = -z; }
#define RSP_DOTOP(pt1, pt2) { DVector &vOut = pOut->m_Vec; float z; t = -(pt1.y - pt1.z) / ((pt2.y - pt1.y) - pt2.z + pt1.z); vOut.x = pt1.x + t * (pt2.x - pt1.x); z = pt1.z + t * (pt2.z - pt1.z); vOut.z = z; vOut.y = z; }
#define RSP_DORIGHT(pt1, pt2) { DVector &vOut = pOut->m_Vec; float z; t = -(pt1.x - pt1.z) / ((pt2.x - pt1.x) - pt2.z + pt1.z); vOut.y = pt1.y + t * (pt2.y - pt1.y); z = pt1.z + t * (pt2.z - pt1.z); vOut.z = z; vOut.x = z; }
#define RSP_DOBOTTOM(pt1, pt2) { DVector &vOut = pOut->m_Vec; float z; t = -(pt1.y + pt1.z) / ((pt2.y - pt1.y) + pt2.z - pt1.z); vOut.x = pt1.x + t * (pt2.x - pt1.x); z = pt1.z + t * (pt2.z - pt1.z); vOut.z = z; vOut.y = -z; }
#define RSP_CLIP_BLOCK(TEST, DOCLIP) \
{ \
    int bInside[50], *pInside; uint32 nInside = 0; \
    TLVertex *pPrev, *pCur, *pEnd, *pOldOut; int iPrev, iCur; float t; \
    pCur = pVerts; pEnd = pCur + nVerts; pInside = bInside; \
    while(pCur != pEnd) { *pInside = TEST(pCur->m_Vec); nInside += *pInside; ++pInside; ++pCur; } \
    if(nInside == 0) clipped = 0; \
    else if(nInside != nVerts) { \
        pOldOut = pOut; iPrev = nVerts - 1; pPrev = pVerts + iPrev; \
        for(iCur = 0; iCur < nVerts; iCur++) { pCur = pVerts + iCur; \
            if(bInside[iPrev]) *pOut++ = *pPrev; \
            if(bInside[iPrev] != bInside[iCur]) { DOCLIP(pPrev->m_Vec, pCur->m_Vec) \
                TLVertex::ClipExtra(pPrev, pCur, pOut, t); ++pOut; } \
            iPrev = iCur; pPrev = pCur; } \
        nVerts = (int)(pOut - pOldOut); pVerts = pOldOut; pOut += nVerts; } \
}

// SDK 24.2a keeps the six plane clippers as calls; the B2.1 source expands the
// same sequence in the sprite TU. This follows the released Jupiter source pattern.
static inline int r_ClipSpriteFrustum(TLVertex *&pVerts, uint32 &nVerts)
{
#ifdef D3D_SDK242
    TLVertex *pOut = g_pClipVerts;
    int n = (int)nVerts;
    TLVertex *unusedNear, *unusedLeft, *unusedTop, *unusedRight, *unusedBottom, *unusedFar;
    if((g_ClipMask & 1) && !ClipNear((TLVertex *)&unusedNear,pVerts,n,pOut)) return 0;
    if((g_ClipMask & 4) && !ClipLeft((TLVertex *)&unusedLeft,pVerts,n,pOut)) return 0;
    if((g_ClipMask & 8) && !ClipTop((TLVertex *)&unusedTop,pVerts,n,pOut)) return 0;
    if((g_ClipMask & 0x10) && !ClipRight((TLVertex *)&unusedRight,pVerts,n,pOut)) return 0;
    if((g_ClipMask & 0x20) && !ClipBottom((TLVertex *)&unusedBottom,pVerts,n,pOut)) return 0;
    if((g_ClipMask & 2) && !ClipFar((TLVertex *)&unusedFar,pVerts,n,pOut)) return 0;
    nVerts = (uint32)n;
    return 1;
#else
    int clipped = 1;
    TLVertex *pOut = g_pClipVerts;
    if(g_ClipMask & 1) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_NEARTEST, RSP_DONEAR); }
    if(clipped && (g_ClipMask & 4)) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_LEFTTEST, RSP_DOLEFT); }
    if(clipped && (g_ClipMask & 8)) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_TOPTEST, RSP_DOTOP); }
    if(clipped && (g_ClipMask & 0x10)) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_RIGHTTEST, RSP_DORIGHT); }
    if(clipped && (g_ClipMask & 0x20)) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_BOTTOMTEST, RSP_DOBOTTOM); }
    if(clipped && (g_ClipMask & 2)) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_FARTEST, RSP_DOFAR); }
    if(!clipped) return 0;
    return 1;
#endif
}

#ifdef D3D_SDK242
// OURS: SDK 24.2a's engine render-data slot points at the SDK RTextureNode:
// dimensions at +0x0c/+0x0e and the embedded renderer texture at +0x18.
struct SpriteTextureData
{
    uint8 m_Unknown00[0x0c];
    WORD m_Width, m_Height;
    uint8 m_Unknown10[8];
    float m_UScale, m_VScale;
    LPDIRECT3DTEXTURE2 m_pD3DTexture;
};
#else
// OURS: B2.1 RTexture_t dimensions are at +0x28/+0x2a; COM texture at +8.
struct SpriteTextureData
{
    uint8 m_Unknown00[8];
    LPDIRECT3DTEXTURE2 m_pD3DTexture;
    uint8 m_Unknown0c[0x1c];
    WORD m_Width, m_Height;
};
#endif
struct SpriteTexture { uint8 m_Unknown00[8]; SpriteTextureData *m_pRenderData; };
struct SpriteFrame { SpriteTexture *m_pTexture; };
struct SpriteAnimation { uint8 m_Unknown00[0x3c]; };
struct SpriteInstance_t
{
    uint8 m_Unknown00[0x28];
    uint32 m_Flags;
    uint32 m_Flags2;
    SpriteObjectColor m_Color;
    uint32 m_Unknown34;
    DVector m_Position;
    float m_Rotation[4];
    DVector m_Scale;
    uint8 m_Unknown60[0xcc];
    SpriteAnimation *m_pAnimation;
    SpriteFrame *m_pFrame;
    uint8 m_Unknown134[8];
    int m_ClipperPoly;
};
// Names/values follow the released Jupiter ltbasdefs.h assignments. The LT1 B2
// private build headers omit these SDK flag definitions.
#ifndef FLAG_FOGDISABLE
#define FLAG_FOGDISABLE (1u << 7)
#endif
#ifndef FLAG2_ADDITIVE
#define FLAG2_ADDITIVE (1u << 1)
#endif
#ifndef FLAG2_MULTIPLY
#define FLAG2_MULTIPLY (1u << 2)
#endif
#include "r_object_transform.h"


// Provisional renderer-side views of released LT1 world poly records. Offsets
// are corroborated by de_world_lt1.h and d3d_clippoly.cpp; world-model lookup
// is handled best-effort below; handle encoding and exact original BSP selection remain uncertain.
struct SpritePolySurface { uint8 m_Unknown00[0x4c]; DPlane *m_pPlane; };
struct SpritePolyVertex { DVector *m_pPoint; float m_U, m_V, m_LMU, m_LMV; uint8 m_Color[4]; };
struct SpriteWorldPoly
{
    uint8 m_Unknown00[0x10]; SpritePolySurface *m_pSurface;
    uint8 m_Unknown14[0x2c]; WORD m_nVertices, m_nExtraVertices;
    SpritePolyVertex m_Vertices[1];
};
// OURS, binary-guided overlay of LT1 WorldBsp_t::m_Nodes and Node_t::m_pPoly.
struct SpriteWorldNode { uint32 m_Unknown00; SpriteWorldPoly *m_pPoly; uint8 m_Unknown08[0x2c]; };
struct SpriteWorldBsp { uint8 m_Unknown00[0x10]; SpriteWorldNode *m_pNodes; uint32 m_nNodes; };
struct SpriteWorldData { SpriteWorldBsp *m_pWorldBsp, *m_pOriginalBsp; };
struct SpriteMainWorld
{
    uint8 m_Unknown00[4]; SpriteWorldBsp *m_pWorldBsp; uint8 m_Unknown08[0x24]; SpriteLightTable m_LightTable;
    uint8 m_Unknown74[0x2c]; SpriteWorldData **m_WorldModels; uint32 m_nWorldModels;
};
struct WorldBsp_t;
struct MainWorld;
struct LMSceneDesc;
struct LTObject;

#ifdef D3D_SDK242
// OURS SDK reconstruction. 0x2a9d0 and 0x2c590 share the retail object, lighting,
// fog, sphere and draw paths below. The SDK texture layout and light-grid access
// follow d3d_sky_objects.cpp. Both pass through the SDK stage cache and use
// the dimensions at +0xc/+0xe of the node reached via RTexture_t+0x18.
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

#endif

// Both SDK software bodies expand the same helpers as SDK D3D.
#if defined(D3D_SDK242) || defined(SOFT_SDK242)
inline int d3d_GetSphereClipFlags(DVector *pPos, float fRadius, DPlane *pPlanes, DDWORD *pFlags)
{
	int i;
	float dot;
	DPlane *pPlane;

	*pFlags = 0x3f;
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
inline void r_TransformFlatClipVertex(TLVertex *pVert, ViewParams *pParams)
{
    DMatrix *pMat = &pParams->m_mView;
    DVector *pSrc = &pVert->m_Vec;
    float x, y, z;

    x = pMat->m[0][0]*pSrc->x + pMat->m[0][1]*pSrc->y + pMat->m[0][2]*pSrc->z + pMat->m[0][3];
    y = pMat->m[1][0]*pSrc->x + pMat->m[1][1]*pSrc->y + pMat->m[1][2]*pSrc->z + pMat->m[1][3];
    z = pMat->m[2][0]*pSrc->x + pMat->m[2][1]*pSrc->y + pMat->m[2][2]*pSrc->z + pMat->m[2][3];
    pSrc->x = x;
    pSrc->y = y;
    pSrc->z = z;
}
#endif
#ifdef D3D_SDK242
inline void ProjectVertexToScreen(TLVertex *pVert, ViewParams *pParams)
{
    float reciprocalZ = 1.0f / pVert->m_Vec.z;
    pVert->rhw = reciprocalZ;
    pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_fProjXScale + pVert->m_Vec.z * pParams->m_fProjXOffset) * reciprocalZ;
    pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_fProjYScale + pVert->m_Vec.z * pParams->m_fProjYOffset) * reciprocalZ;
    pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_fProjZScale + pParams->m_fProjZOffset) * reciprocalZ;
}
#endif
#if defined(D3D_SDK242) || defined(RENDERER_SOFT)
// Shogo Mac SW-Renderer 0x10cb4 -> 0x10d24 -> 0x10ef0. As in the SDK model path,
// the final Z and reciprocal W use the bias. Local names are OURS.
class TCoord_NoTranslate
{
public:
    template<class V> static void HandleTCoords(V *) {}
};
template<class V, class TC>
inline void r_ProjectWithBias2(V *dest, DVector *source, float bias, TC *coords)
{
    float w, z;
    DVector v;
    w = 1.0f / (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[3][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[3][1] +
        source->z * g_ViewParams.m_DeviceTimesProjection.m[3][2] +
        g_ViewParams.m_DeviceTimesProjection.m[3][3]);
    v.x = w * (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[0][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[0][1] +
        source->z * g_ViewParams.m_DeviceTimesProjection.m[0][2] +
        g_ViewParams.m_DeviceTimesProjection.m[0][3]);
    v.y = w * (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[1][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[1][1] +
        source->z * g_ViewParams.m_DeviceTimesProjection.m[1][2] +
        g_ViewParams.m_DeviceTimesProjection.m[1][3]);
    z = source->z + bias;
    w = 1.0f / (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[3][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[3][1] +
        z * g_ViewParams.m_DeviceTimesProjection.m[3][2] +
        g_ViewParams.m_DeviceTimesProjection.m[3][3]);
    v.z = w * (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[2][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[2][1] +
        z * g_ViewParams.m_DeviceTimesProjection.m[2][2] +
        g_ViewParams.m_DeviceTimesProjection.m[2][3]);
    dest->rhw = w;
    VEC_COPY(dest->m_Vec, v);
    TC::HandleTCoords(dest);
}

template<class V>
void r_ProjectWithBias(V *dest, DVector *source, float bias)
{
    r_ProjectWithBias2(dest, source, bias, (TCoord_NoTranslate*)NULL);
}

#endif
#ifdef D3D_SDK242
// Same SDK dispatcher as the model path, using the TLVertex accessor (Shogo Mac
// GetClipVerts__8TLVertexFv and the shared d3d_clipper.h template).
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts)
{
	TLVertex *pVerts, *pOut;
	int nVerts;
	TLVertex *pUnusedNear, *pUnusedLeft, *pUnusedTop, *pUnusedRight, *pUnusedBottom, *pUnusedFar;

	pOut = TLVertex::GetClipVerts();
	pVerts = *ppVerts;
	nVerts = *pnVerts;

	if((flags & 1) && !ClipNear((TLVertex*)&pUnusedNear, pVerts, nVerts, pOut))
		return 0;
	if((flags & 4) && !ClipLeft((TLVertex*)&pUnusedLeft, pVerts, nVerts, pOut))
		return 0;
	if((flags & 8) && !ClipTop((TLVertex*)&pUnusedTop, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x10) && !ClipRight((TLVertex*)&pUnusedRight, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x20) && !ClipBottom((TLVertex*)&pUnusedBottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & 2) && !ClipFar((TLVertex*)&pUnusedFar, pVerts, nVerts, pOut))
		return 0;

	*ppVerts = pVerts;
	*pnVerts = nVerts;
	return 1;
}

#include "lt1_light_grid_sample.h"
#elif !defined(RENDERER_SOFT)
// ---------------------------------------------------------------------------------------------------------------
// B2 2.1 (d3d.ren 0x2e460..0x32c5a): one unit holds the colour helper, the bias/projection helpers, the rotatable
// body, the list pass and the billboard body r_DrawSprite. The world-poly transform/clip/project helper, the shared
// clippers (d3d_clipper.h), the stage texture bind and the light-grid sample are expanded inline.
// ---------------------------------------------------------------------------------------------------------------
extern int d3d_GetSphereClipFlags(DVector *pPos, float radius, DPlane *pPlanes, DDWORD *pFlags);
#include "r_object_transform.h"
#include "r_clip_transform.h"

// OURS partial view of the B2 RTexture_t (as in the world units): a bound stage copy's m_pData is the base texture.

// The stage texture bind of the B2 draw passes (the steps of d3d_BindWorldTexture 0xae40 and its make-current core
// 0x8f60; same helpers as d3d_world_cached.cpp). The rotatable body calls the out-of-line copy 0xae40.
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


#ifdef RENDERER_SOFT
#include "r_sprite_mip.h"
#include "r_console_vars.h"
#include "soft_spans.h"
#include "r_clip_transform.h"

int d3d_SetTexture(SharedTexture *, int, int);
int d3d_GetSphereClipFlags(DVector *, float, DPlane *, DDWORD *);
void r_DrawTRWC(EdgeCoord_t *, int, int, WORD, uint8, int, ScanInfo_t *);

#endif

#include "r_sprite_color.h"
#include "r_sprite_transform.h"

#ifdef RENDERER_SOFT
// Mac 15f4c, 15fac and 1606c. No coordinate translation for sprites.
template<class V>
inline void r_ProjectPoint(V *pVert)
{
    ProjectVertexToScreen(pVert, &g_ViewParams);
}

template<class V, class TC>
inline void r_ProjectPoints3(V *pVert, int nVerts, TC *coords)
{
    while(nVerts)
    {
        --nVerts;
        r_ProjectPoint(pVert);
        TC::HandleTCoords(pVert);
        ++pVert;
    }
}

template<class V>
inline void r_ProjectPoints(V *pVert, int nVerts)
{
    r_ProjectPoints3(pVert, nVerts, (TCoord_NoTranslate *)NULL);
}

// Mac 16308 returns zero. The scratch array is still constructed in retail.
inline int r_ClipSprite(SpriteInstance_t *, uint32, TLVertex **, int *, TLVertex *)
{
    return 0;
}

inline WORD r_PointerColor(void *p)
{
    return (WORD)((uint32)p & 0xFFFF);
}

inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);
#elif defined(D3D_SDK242)
inline void r_ProjectSpriteVertex(TLVertex *pVert)
{
    ProjectVertexToScreen(pVert, &g_ViewParams);
}

// B2 0x2e7b0 (inline, plain stack call from r_DrawSprite): project camera-space vertices; the trailing argument is
// not read (native passes 0).
inline void r_ProjectSpriteVerts(TLVertex *pVerts, int nVerts, int unused)
{
    if(nVerts)
    {
        do
        {
            --nVerts;
            r_ProjectSpriteVertex(pVerts);
            ++pVerts;
        }
        while(nVerts);
    }
}
#else
// The camera-facing body is defined right after the colour helper: the bias/projection copies it leaves out of line
// are compiled right after their owning routine, which puts the bias packet after the colour packet (0x10058f50).
inline void OURS_D3D_BiasProjectSpriteVertex(TLVertex *pDest, DVector *pSrc, float fBias, int unused);
inline void r_ProjectSpriteVerts(TLVertex *pVerts, int nVerts, int unused);
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);

#endif
// Mac software sprites write texel coordinates directly. The D3D
// counterpart uses normalized coordinates and stores a fog colour.
#ifdef RENDERER_SOFT
#define ours_SetSpriteAttributes(v, uCoord, vCoord) \
    { (v).tu = (uCoord); (v).tv = (vCoord); (v).color = color; }
#else
#define ours_SetSpriteAttributes(v, uCoord, vCoord) \
    { (v).SetTCoordsRaw(uCoord, vCoord); (v).color = color; (v).specular.color = fogColor.color; }
#endif

// Shogo Linux glx.ren has this body with the view as first argument, the Mac software renderer without it. B2 D3D
// 0x30870..0x32c31 (inline, expanded into r_DrawSprite): a camera-facing sprite, the sibling of the rotatable body with
// the same arguments. The quad is built around the camera-space position (texture size times the
// FOV scale and the object's scale; glow sprites shrink near the camera), lit and fogged, frustum-clipped in camera
// space and projected (with a depth bias for FLAG_SPRITEBIAS). Expanded inline, its call sites are decided in source
// order: the bind, the colour (with the light-grid sample) and the clip expansion fit the budget, after which the
// bias/projection helpers are called out of line.
#ifdef RENDERER_SOFT
static inline void r_DrawSpriteObjectParams(SpriteInstance_t *pInstance, DVector *pPos, float fScaleX, float fScaleY, SpriteTexture *pTexture)
{
    ViewParams *pParams = &g_ViewParams;
#else
static inline void r_DrawSpriteObjectParams(ViewParams *pParams, SpriteInstance_t *pInstance, DVector *pPos, float fScaleX, float fScaleY, SpriteTexture *pTexture)
{
#endif
    TLVertex verts[4];
    TLVertex *pVerts;
    int nVerts;
#ifndef RENDERER_SOFT
#ifdef D3D_SDK242
    RTextureNode *pRTexture;
#else
    RTexture_t *pRTexture;
#endif
#endif
    DVector vCameraPos;
#ifndef RENDERER_SOFT
    RGBColor fogColor;
#endif
    uint32 color;
    float width, height, halfX, halfY, uMin, vMin, uMax, vMax, factor, bias;
    int i;

    MatVMul(&vCameraPos, &pParams->m_mView, pPos);
#ifndef RENDERER_SOFT
    r_GetSpecularFromPoint((const float *)pPos, (uint8 *)&fogColor);
#endif
    if(vCameraPos.z <= 7.0f)
        return;

#ifdef RENDERER_SOFT
    if(!d3d_SetTexture((SharedTexture *)pTexture, 3, r_GetSpriteMipmap(VEC_MAG(vCameraPos))))
        return;

    width = (float)g_pCurTexture->m_pTexture->m_Mips[0].m_Width;
    height = (float)g_pCurTexture->m_pTexture->m_Mips[0].m_Height;
    uMin = vMin = 2.0f;
    uMax = width - 2.0f;
    vMax = height - 2.0f;
    halfX = width * fScaleX;
    halfY = height * fScaleY;
#else
#ifdef D3D_SDK242
    if(!r_BindSpriteTexture((SharedTexture *)pTexture))
        return;

    pRTexture = (RTextureNode *)g_pBoundTextures[g_NormalTextureStage]->m_pData;
#else
    if(!d3d_BindWorldTexture((SharedTexture *)pTexture, g_NormalTextureStage))
        return;

    pRTexture = (RTexture_t *)g_pBoundTextures[g_NormalTextureStage]->m_pData;
#endif
    width = (float)pRTexture->m_Width;
    height = (float)pRTexture->m_Height;
#ifdef D3D_SDK242
    uMin = g_NormalTextureUScale * 2.0f;
    uMax = (width - 2.0f) * g_NormalTextureUScale;
    vMin = g_NormalTextureVScale * 2.0f;
    vMax = (height - 2.0f) * g_NormalTextureVScale;
#else
    uMin = g_TextureUVScale[0][0] * 2.0f;
    uMax = (width - 2.0f) * g_TextureUVScale[0][0];
    vMin = g_TextureUVScale[0][1] * 2.0f;
    vMax = (height - 2.0f) * g_TextureUVScale[0][1];
#endif
    halfX = width * fScaleX * pParams->m_fFovXScale;
    halfY = height * fScaleY * pParams->m_fFovYScale;

#endif
    if(pInstance->m_Flags & FLAG_GLOWSPRITE)
    {
        factor = (vCameraPos.z - 10.0f) * 0.0020408162f;
        factor = DCLAMP(factor, 0.0f, 1.0f);
        factor = factor * 1.9f + 0.1f;
        halfX *= factor;
        halfY *= factor;
    }

    r_GetSpriteColor(pInstance, (TLRGB *)&color, &vCameraPos);

    // Shogo Mac software r_DrawSpriteObjectParams stores the position components, texel coordinates
    // and colour in that order. The D3D version uses SetTCoordsRaw, colour and
    // specular as a 32-bit copy. Binary evidence (B2 d3d.ren 0x316d8..0x31893): the texture-coordinate stores through the
    // member's `this` are scheduled first and keep the camera position re-read per corner, while the direct component,
    // colour and specular stores do not hold back the clip dispatcher's g_ClipMask/g_pClipVerts loads. Init and a
    // whole-RGBColor specular copy (the earlier forms) both pin those loads behind the fill. OURS: the specular spelling
    // through the union member.
    VEC_SET(verts[0].m_Vec, vCameraPos.x - halfX, vCameraPos.y + halfY, vCameraPos.z);
    ours_SetSpriteAttributes(verts[0], uMin, vMin);

    VEC_SET(verts[1].m_Vec, vCameraPos.x + halfX, vCameraPos.y + halfY, vCameraPos.z);
    ours_SetSpriteAttributes(verts[1], uMax, vMin);

    VEC_SET(verts[2].m_Vec, vCameraPos.x + halfX, vCameraPos.y - halfY, vCameraPos.z);
    ours_SetSpriteAttributes(verts[2], uMax, vMax);

    VEC_SET(verts[3].m_Vec, vCameraPos.x - halfX, vCameraPos.y - halfY, vCameraPos.z);
    ours_SetSpriteAttributes(verts[3], uMin, vMax);

    pVerts = verts;
    nVerts = 4;
    if(d3d_ClipPolygon(g_ClipMask, &pVerts, &nVerts))
    {
        if(pInstance->m_Flags & FLAG_SPRITEBIAS)
        {
            bias = -20.0f;
            if(vCameraPos.z + bias < 7.0f)
                bias = 7.0f - vCameraPos.z;
            for(i = 0; i < nVerts; i++)
#if defined(D3D_SDK242) || defined(RENDERER_SOFT)
                r_ProjectWithBias(&pVerts[i], &pVerts[i].m_Vec, bias);
#else
                OURS_D3D_BiasProjectSpriteVertex(&pVerts[i], &pVerts[i].m_Vec, bias, 0);
#endif
        }
        else
        {
#ifdef RENDERER_SOFT
            r_ProjectPoints(pVerts, nVerts);
#else
            r_ProjectSpriteVerts(pVerts, nVerts, 0);
#endif
        }

#ifdef RENDERER_SOFT
        if(g_CV_DrawFlat || !g_pCurTexture)
            r_RasterizePoly(pVerts, nVerts, r_PointerColor(pInstance), pInstance->m_Color.a, 1, r_DrawFRW);
        else
            r_RasterizePoly(pVerts, nVerts, r_PointerColor(pInstance), pInstance->m_Color.a, 1, r_DrawTRWC);
#else
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, D3DFVF_TLVERTEX, pVerts, nVerts,
            D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
#endif
    }
}
#ifndef D3D_SDK242

#ifdef RENDERER_SOFT
#include "lt1_project_vertex.h"
#else
// B2 0x2e6d0 (inline: r_DrawSprite calls its out-of-line copy with a plain stack call). Depth-biased projection of one
// camera-space vertex; the trailing argument is not read (native passes 0).
inline void OURS_D3D_BiasProjectSpriteVertex(TLVertex *pDest, DVector *pSrc, float fBias, int unused)
{
    DMatrix *pMatrix = &g_ViewParams.m_DeviceTimesProjection;
    float zBiased = pSrc->z + fBias;
    float wBiased = 1.0f / (pMatrix->m[3][0] * pSrc->x + pMatrix->m[3][1] * pSrc->y + pMatrix->m[3][2] * zBiased + pMatrix->m[3][3]);
    float w = 1.0f / (pMatrix->m[3][0] * pSrc->x + pMatrix->m[3][1] * pSrc->y + pMatrix->m[3][2] * pSrc->z + pMatrix->m[3][3]);
    DVector vProjected(
        (pMatrix->m[0][0] * pSrc->x + pMatrix->m[0][1] * pSrc->y + pMatrix->m[0][2] * pSrc->z + pMatrix->m[0][3]) * w,
        (pMatrix->m[1][0] * pSrc->x + pMatrix->m[1][1] * pSrc->y + pMatrix->m[1][2] * pSrc->z + pMatrix->m[1][3]) * w,
        (pMatrix->m[2][0] * pSrc->x + pMatrix->m[2][1] * pSrc->y + pMatrix->m[2][2] * zBiased + pMatrix->m[2][3]) * wBiased);
    pDest->m_Vec.z = vProjected.z;
    pDest->rhw = wBiased;
    pDest->m_Vec.x = vProjected.x;
    pDest->m_Vec.y = vProjected.y;
}

#include "lt1_project_vertex.h"

// OURS: inferred active-view helper, analogous to the bias projection wrapper in d3d_model_draw.cpp.
// B2 0x2e7b0 calls the shared projection at 0xaaf0. ICL expands this helper in the vertex loop,
// but sees the projection call outside a loop here. The TransformClipProject expansion below also
// calls the shared projection. Its discarded copy leaves the reciprocal at 0x10058f98.
inline void r_ProjectSpriteVertex(TLVertex *pVert)
{
    ProjectVertexToScreen(pVert, &g_ViewParams);
}

// B2 0x2e7b0 (inline, plain stack call from r_DrawSprite): project camera-space vertices; the trailing argument is
// not read (native passes 0).
inline void r_ProjectSpriteVerts(TLVertex *pVerts, int nVerts, int unused)
{
    if(nVerts)
    {
        do
        {
            --nVerts;
            r_ProjectSpriteVertex(pVerts);
            ++pVerts;
        }
        while(nVerts);
    }
}

#endif
// The shared clippers and their dispatcher (d3d_clipper.h), expanded inline in both draw bodies.
#include "d3d_clipper.h"

// The light-grid sample, expanded inline in r_DrawSprite. Included after the clippers: its discarded copy's packet
// follows theirs (0x10058f7c).
#include "lt1_light_grid_sample.h"
#endif

// The world-poly transform/clip/project helper (as in d3d_world_cached.cpp), inlined into the rotatable body: native
// 0x2f0fd.. (flat-clip transform loop, d3d_ClipPolygon expansion, projection loop) and 0x30430.. (no clip flags: the
// in-place homogeneous transform).
// Shogo Mac r_FullSetupPoly3 (0x15bb74) branches from 0x15bc00 to the common
// success return at 0x15bc9c. Clipping failure skips it at 0x15bc50.
inline int TransformClipProject(TLVertex **ppVertices, int *pnVertices, ViewParams *pParams, int unused)
{
    TLVertex *pVert;
    int i;

    if(!g_ClipMask)
    {
        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            pVert->rhw = MatVMul_InPlace_H(&pParams->m_FullTransform, &pVert->m_Vec);
            ++pVert;
        }
    }
    else
    {
        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            r_TransformFlatClipVertex(pVert, pParams);
            ++pVert;
        }

        if(!d3d_ClipPolygon(g_ClipMask, ppVertices, pnVertices))
            return 0;

        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            ProjectVertexToScreen(pVert, pParams);
            ++pVert;
        }
    }
    return 1;
}

// Linux 0x4c6d8 / 0x4c6e8: the corner orders of a rotatable sprite (B2 .data 0x1004ea70 / 0x1004ea80). Seen from behind, the
// reversed order keeps the fan's winding.
#ifdef SOFT_SDK242
// SDK 0x1c465 and 0x1c473 address these arrays in Linux order at
// 0x33ac0 and 0x33ad0. External linkage here is inferred. ICL 2.4
// emits the static pair in order of use, as seen in retail instead.
int g_ForwardIndices[4] = {0, 1, 2, 3};
int g_BackwardIndices[4] = {3, 2, 1, 0};
#else
static int g_BackwardIndices[4] = {3, 2, 1, 0};
static int g_ForwardIndices[4] = {0, 1, 2, 3};
#endif

#ifndef RENDERER_SOFT
// The sprite's world-polygon clip (LT1 form of the Jupiter d3d_ClipSprite; native 0x2ebb2..0x2f0f7, inline): the quad
// is clipped against the planes through the edges of the polygon the sprite is attached to (HPOLY: world-model index
// in the high word, 0xffff for the main world BSP; node index in the low word), with polyclip.h. Nothing is drawn
// when the camera is behind that polygon. The edge plane is a DPlane local (native keeps its distance in memory
// after the normal and tests DIST_TO_PLANE).
#define PLANETEST(pt) (DIST_TO_PLANE(pt, edgePlane) > 0.0f)
#define DOPLANECLIP(pt1, pt2) \
    { \
        d1 = DIST_TO_PLANE(pt1, edgePlane); \
        d2 = DIST_TO_PLANE(pt2, edgePlane); \
        t = -d1 / (d2 - d1); \
        pOut->m_Vec.x = pt1.x + ((pt2.x - pt1.x) * t); \
        pOut->m_Vec.y = pt1.y + ((pt2.y - pt1.y) * t); \
        pOut->m_Vec.z = pt1.z + ((pt2.z - pt1.z) * t); \
    }

inline int d3d_ClipSprite(uint32 hPoly, TLVertex **ppPoints, int *pnPoints, TLVertex *pOut)
{
    SpriteWorldBsp *pBsp;
    SpriteWorldPoly *pPoly;
    SpritePolyVertex *pPrevPoint, *pCurPoint, *pEndPoint;
    DVector vecTo;
    DPlane edgePlane;
    float d1, d2;
    TLVertex *pVerts;
    int nVerts;
    uint32 iWorld, iPoly;

    if(!g_pMainWorld)
        return 0;
    iPoly = hPoly & 0xffff;
    iWorld = hPoly >> 16;
    if(iWorld == 0xffff)
        pBsp = ((SpriteMainWorld *)g_pMainWorld)->m_pWorldBsp;
    else
    {
        if(iWorld >= ((SpriteMainWorld *)g_pMainWorld)->m_nWorldModels)
            return 0;
        pBsp = ((SpriteMainWorld *)g_pMainWorld)->m_WorldModels[iWorld]->m_pWorldBsp;
    }
    if(iPoly >= pBsp->m_nNodes)
        return 0;
    pPoly = pBsp->m_pNodes[iPoly].m_pPoly;
    if(!pPoly)
        return 0;

    if(DIST_TO_PLANE(g_ViewParams.m_Pos, *pPoly->m_pSurface->m_pPlane) <= 0.01f)
        return 0;

    pVerts = *ppPoints;
    nVerts = *pnPoints;
    pEndPoint = &pPoly->m_Vertices[pPoly->m_nVertices];
    pPrevPoint = pEndPoint - 1;
    for(pCurPoint = pPoly->m_Vertices; pCurPoint != pEndPoint; pCurPoint++)
    {
        VEC_SUB(vecTo, *pCurPoint->m_pPoint, *pPrevPoint->m_pPoint);
        VEC_CROSS(edgePlane.m_Normal, vecTo, pPoly->m_pSurface->m_pPlane->m_Normal);
        VEC_NORM(edgePlane.m_Normal);
        edgePlane.m_Dist = VEC_DOT(edgePlane.m_Normal, *pCurPoint->m_pPoint);

        ++g_nClipTests;
        {
            #define T TLVertex
            #define CLIPTEST PLANETEST
            #define DOCLIP DOPLANECLIP
            #include "polyclip.h"
            #undef CLIPTEST
            #undef DOCLIP
            #undef T
        }

        pPrevPoint = pCurPoint;
    }

    *ppPoints = pVerts;
    *pnPoints = nVerts;
    return 1;
}

#endif
// B2 0x2e7f0 (static: -Qip register arguments, no stub): a sprite drawn in its own plane. The texture-sized quad is
// transformed by the object's rotation and scale, clipped to its world polygon if it has one, then transformed,
// frustum-clipped and projected like a world polygon. The scale arguments are not read.
#ifdef RENDERER_SOFT
static void r_DrawRotateableSprite(SpriteInstance_t *pInstance, DVector *pPos, float fScaleX, float fScaleY, SpriteTexture *pTexture)
{
#else
static void r_DrawRotateableSprite(ViewParams *pParams, SpriteInstance_t *pInstance, DVector *pPos, float fScaleX, float fScaleY, SpriteTexture *pTexture)
{
#endif
    TLVertex verts[4];
    TLVertex clippedVerts[300];
    TLVertex *pVerts, *pVert;
    int nVerts;
    DMatrix mat;
    DVector forward, toCamera, vCameraPos;
    float width, height, uMin, vMin, uMax, vMax;
    int *pOrder;
    uint32 color;
#ifdef RENDERER_SOFT
    if(d3d_SetTexture((SharedTexture *)pTexture, 3,
        r_GetSpriteMipmap(VEC_DIST(g_ViewParams.m_Pos, pInstance->m_Position))))
    {
        width = (float)g_pCurTexture->m_pTexture->m_Mips[0].m_Width;
        height = (float)g_pCurTexture->m_pTexture->m_Mips[0].m_Height;
    }
    else
    {
        width = height = 64.0f;
    }
    uMin = vMin = 2.0f;
    uMax = width - 2.0f;
    vMax = height - 2.0f;
#else
    RGBColor fogColor;
#ifdef D3D_SDK242
    RTextureNode *pRTexture;
#else
    RTexture_t *pRTexture;
#endif

#ifdef D3D_SDK242
    if(!r_BindSpriteTexture((SharedTexture *)pTexture))
        return;

    pRTexture = (RTextureNode *)g_pBoundTextures[g_NormalTextureStage]->m_pData;
#else
    if(!d3d_BindWorldTexture((SharedTexture *)pTexture, g_NormalTextureStage))
        return;

    pRTexture = (RTexture_t *)g_pBoundTextures[g_NormalTextureStage]->m_pData;
#endif
    width = (float)pRTexture->m_Width;
    height = (float)pRTexture->m_Height;

    r_GetSpecularFromPoint((const float *)&pInstance->m_Position, (uint8 *)&fogColor);

#ifdef D3D_SDK242
    uMin = 2.0f * g_NormalTextureUScale;
    uMax = (width - 2.0f) * g_NormalTextureUScale;
    vMin = 2.0f * g_NormalTextureVScale;
    vMax = (height - 2.0f) * g_NormalTextureVScale;
#else
    uMin = 2.0f * g_TextureUVScale[0][0];
    uMax = (width - 2.0f) * g_TextureUVScale[0][0];
    vMin = 2.0f * g_TextureUVScale[0][1];
    vMax = (height - 2.0f) * g_TextureUVScale[0][1];
#endif

#endif
    d3d_SetupTransformation(&pInstance->m_Position, pInstance->m_Rotation, &pInstance->m_Scale, &mat);
    VEC_SET(forward, 0.0f, 0.0f, -1.0f);
    MatVMul_InPlace_3x3(&mat, &forward);
#ifdef RENDERER_SOFT
    VEC_SUB(toCamera, g_ViewParams.m_Pos, pInstance->m_Position);
#else
    VEC_SUB(toCamera, pParams->m_Pos, *pPos);
#endif
    pOrder = VEC_DOT(toCamera, forward) < 0.0f ? g_BackwardIndices : g_ForwardIndices;

#ifdef RENDERER_SOFT
    MatVMul(&vCameraPos, &g_ViewParams.m_mView, &pInstance->m_Position);
#else
    MatVMul(&vCameraPos, &pParams->m_mView, &pInstance->m_Position);
#endif
    r_GetSpriteColor(pInstance, (TLRGB *)&color, &vCameraPos);

#if defined(D3D_SDK242) || defined(RENDERER_SOFT)
    pVert = &verts[pOrder[0]];
    VEC_SET(pVert->m_Vec, -width, height, 0.0f);
    ours_SetSpriteAttributes(*pVert, uMin, vMin);

    pVert = &verts[pOrder[1]];
    VEC_SET(pVert->m_Vec, width, height, 0.0f);
    ours_SetSpriteAttributes(*pVert, uMax, vMin);

    pVert = &verts[pOrder[2]];
    VEC_SET(pVert->m_Vec, width, -height, 0.0f);
    ours_SetSpriteAttributes(*pVert, uMax, vMax);

    pVert = &verts[pOrder[3]];
    VEC_SET(pVert->m_Vec, -width, -height, 0.0f);
    ours_SetSpriteAttributes(*pVert, uMin, vMax);

#else
    pVert = &verts[pOrder[0]];
    pVert->m_Vec.Init(-width, height, 0.0f);
    pVert->color = color;
    pVert->specular = fogColor;
    pVert->tu = uMin;
    pVert->tv = vMin;

    pVert = &verts[pOrder[1]];
    pVert->m_Vec.Init(width, height, 0.0f);
    pVert->color = color;
    pVert->specular = fogColor;
    pVert->tu = uMax;
    pVert->tv = vMin;

    pVert = &verts[pOrder[2]];
    pVert->m_Vec.Init(width, -height, 0.0f);
    pVert->color = color;
    pVert->specular = fogColor;
    pVert->tu = uMax;
    pVert->tv = vMax;

    pVert = &verts[pOrder[3]];
    pVert->m_Vec.Init(-width, -height, 0.0f);
    pVert->color = color;
    pVert->specular = fogColor;
    pVert->tu = uMin;
    pVert->tv = vMax;

#endif
    r_TransformPoints(verts, 4, &mat);

    pVerts = verts;
    nVerts = 4;
    if(pInstance->m_ClipperPoly != INVALID_HPOLY)
    {
#ifdef RENDERER_SOFT
        if(!r_ClipSprite(pInstance, pInstance->m_ClipperPoly, &pVerts, &nVerts, clippedVerts))
            return;
#else
        if(!d3d_ClipSprite(pInstance->m_ClipperPoly, &pVerts, &nVerts, clippedVerts))
            return;
#endif
    }

    if(TransformClipProject(&pVerts, &nVerts, &g_ViewParams, 0))
    {
#ifdef RENDERER_SOFT
        if(g_CV_DrawFlat || !g_pCurTexture)
            r_RasterizePoly(pVerts, nVerts, r_PointerColor(pInstance), pInstance->m_Color.a, 1, r_DrawFRW);
        else
            r_RasterizePoly(pVerts, nVerts, r_PointerColor(pInstance), pInstance->m_Color.a, 1, r_DrawTRWC);
#else
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, D3DFVF_TLVERTEX, pVerts, nVerts,
            D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
#endif
    }
}

#ifndef RENDERER_SOFT
// OURS: queue pass name and scene tick field are assigned from B2/SDK caller evidence.
static void d3d_DrawSpriteList(DLink *pList)
{
    DLink *pCur, *pNext;
    ObjectLink *pLink;
    Counter counter(0);
    cnt_StartCounter(&counter);
    for(pCur=pList->m_pNext; pCur!=pList; pCur=pNext)
    {
        pLink=(ObjectLink *)pCur->m_pData;
        pNext=pCur->m_pNext;
        r_DrawSprite(&g_ViewParams,(SpriteInstance_t *)pLink->m_pObject);
        sb_Free(&g_ObjectBank,pLink);
    }
    dl_TieOff(pList);
    *g_pSceneDesc->m_pTicks_RenderSprites+=cnt_EndCounter(&counter);
}

void d3d_DrawSprites()
{
    if(g_SpriteList.m_pNext==&g_SpriteList && g_NoZSpriteList.m_pNext==&g_NoZSpriteList)
        return;
    d3d_DrawSpriteList(&g_SpriteList);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE,FALSE);
    d3d_DrawSpriteList(&g_NoZSpriteList);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE,g_bZBufferEnable);
}

#endif
// B2 0x307b8 (stub 0x307b0: d3d_DrawSprites calls it in-unit): one sprite: frustum flags from its bounding sphere,
// then the rotatable or the camera-facing body.
#ifdef RENDERER_SOFT
static void r_DrawSprite(SpriteInstance_t *pInstance)
{
    ViewParams *pParams = &g_ViewParams;
#else
void r_DrawSprite(ViewParams *pParams, SpriteInstance_t *pInstance)
{
#endif
    SpriteFrame *pFrame;
    SpriteAnimation *pAnim;
    float radius;

    pFrame = pInstance->m_pFrame;
    pAnim = pInstance->m_pAnimation;
    if(pAnim && pFrame && pFrame->m_pTexture)
    {
        radius = DMAX(pInstance->m_Scale.x, pInstance->m_Scale.y) * 362.038666f;
        if(d3d_GetSphereClipFlags(&pInstance->m_Position, radius, pParams->m_ClipPlanes, (DDWORD *)&g_ClipMask))
        {
#ifdef RENDERER_SOFT
            if(pInstance->m_Flags & FLAG_ROTATEABLESPRITE)
                r_DrawRotateableSprite(pInstance, &pInstance->m_Position, pInstance->m_Scale.x,
                    pInstance->m_Scale.y, pFrame->m_pTexture);
            else
                r_DrawSpriteObjectParams(pInstance, &pInstance->m_Position, pInstance->m_Scale.x,
                    pInstance->m_Scale.y, pFrame->m_pTexture);
#else
            if(pInstance->m_Flags & FLAG_ROTATEABLESPRITE)
                r_DrawRotateableSprite(pParams, pInstance, &pInstance->m_Position, pInstance->m_Scale.x,
                    pInstance->m_Scale.y, pFrame->m_pTexture);
            else
                r_DrawSpriteObjectParams(pParams, pInstance, &pInstance->m_Position, pInstance->m_Scale.x,
                    pInstance->m_Scale.y, pFrame->m_pTexture);
#endif
        }
    }
}

#undef ours_SetSpriteAttributes
#undef RSP_CLIP_BLOCK
#undef RSP_NEARTEST
#undef RSP_FARTEST
#undef RSP_LEFTTEST
#undef RSP_TOPTEST
#undef RSP_RIGHTTEST
#undef RSP_BOTTOMTEST
#undef RSP_DONEAR
#undef RSP_DOFAR
#undef RSP_DOLEFT
#undef RSP_DOTOP
#undef RSP_DORIGHT
#undef RSP_DOBOTTOM

#ifdef RENDERER_SOFT
// OURS: names follow the protected handler driver; list identity follows B2/SDK static callers.
struct LTObject;
// OURS: unnamed dword at soft.ren 0x1005c1e8, written by both sprite passes; role provisional.
uint32 g_OURS_SoftSpritePassMode;
void r_DrawSolidSprites()
{
    g_OURS_SoftSpritePassMode=1;
    DLink *pCur, *pNext;
    ObjectLink *pLink;
    Counter counter(0);
    cnt_StartCounter(&counter);
    for(pCur=g_ChromaKeySpriteList.m_pNext; pCur!=&g_ChromaKeySpriteList; pCur=pNext)
    {
        pLink=(ObjectLink *)pCur->m_pData;
        pNext=pCur->m_pNext;
        r_DrawSprite((SpriteInstance_t *)pLink->m_pObject);
        sb_Free(&g_ObjectBank,pLink);
    }
    dl_TieOff(&g_ChromaKeySpriteList);
    {
        uint32 elapsed=cnt_EndCounter(&counter);
        uint32 *pTicks=g_pSceneDesc->m_pTicks_RenderSprites;
        *pTicks+=elapsed;
    }
}
void r_DrawTranslucentSprites()
{
    g_OURS_SoftSpritePassMode=0;
    DLink *pCur, *pNext;
    ObjectLink *pLink;
    Counter counter(0);
    cnt_StartCounter(&counter);
    for(pCur=g_SpriteList.m_pNext; pCur!=&g_SpriteList; pCur=pNext)
    {
        pLink=(ObjectLink *)pCur->m_pData;
        pNext=pCur->m_pNext;
        r_DrawSprite((SpriteInstance_t *)pLink->m_pObject);
        sb_Free(&g_ObjectBank,pLink);
    }
    dl_TieOff(&g_SpriteList);
    {
        uint32 elapsed=cnt_EndCounter(&counter);
        uint32 *pTicks=g_pSceneDesc->m_pTicks_RenderSprites;
        *pTicks+=elapsed;
    }
}
#endif
