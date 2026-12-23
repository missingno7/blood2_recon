// Draws billboard and rotatable sprites and clips them to the frustum or a world polygon.
// Related file drawsprite.cpp in Jupiter and AVP2-Reconstructed.
// Shogo Mac groups the software sprite functions in soft_tagnodes.cpp.
// Based on Jupiter and AVP2-Reconstructed. Names follow Shogo unless marked OURS.
// Reconstructed source, not original Monolith source.
#include "r_slots.h"
#include "d3d_texture_types.h"
#include "r_object_types.h"
#include "d3d_device.h"
#include "r_lighting.h"
#include "r_object_queues.h"
#include "r_console_vars.h"
#include "r_world.h"
#include "r_world_bsp.h"
#include "r_world_geometry.h"
#include "r_bsp_node.h"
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

// OURS: projection helper for the software and SDK builds.
#include "r_projection.h"

#include "matrix_ops.h"


#include "r_object.h"
#include "../../engine/effects/sprite_lt1.h"
// OURS: plane tests adapted from d3d_clip.cpp and Jupiter polyclip.h.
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

// SDK 24.2a calls the six plane clippers. Retail expands them in the sprite functions.
static inline int r_ClipSpriteFrustum(TLVertex *&pVerts, uint32 &nVerts)
{
#ifdef D3D_SDK242
    TLVertex *pOut = g_pClipVerts;
    int n = (int)nVerts;
    TLVertex *unusedNear, *unusedLeft, *unusedTop, *unusedRight, *unusedBottom, *unusedFar;
    if((g_ClipMask & (1 << CPLANE_NEAR_INDEX)) && !ClipNear((TLVertex *)&unusedNear,pVerts,n,pOut)) return 0;
    if((g_ClipMask & (1 << CPLANE_LEFT_INDEX)) && !ClipLeft((TLVertex *)&unusedLeft,pVerts,n,pOut)) return 0;
    if((g_ClipMask & (1 << CPLANE_TOP_INDEX)) && !ClipTop((TLVertex *)&unusedTop,pVerts,n,pOut)) return 0;
    if((g_ClipMask & (1 << CPLANE_RIGHT_INDEX)) && !ClipRight((TLVertex *)&unusedRight,pVerts,n,pOut)) return 0;
    if((g_ClipMask & (1 << CPLANE_BOTTOM_INDEX)) && !ClipBottom((TLVertex *)&unusedBottom,pVerts,n,pOut)) return 0;
    if((g_ClipMask & (1 << CPLANE_FAR_INDEX)) && !ClipFar((TLVertex *)&unusedFar,pVerts,n,pOut)) return 0;
    nVerts = (uint32)n;
    return 1;
#else
    int clipped = 1;
    TLVertex *pOut = g_pClipVerts;
    if(g_ClipMask & (1 << CPLANE_NEAR_INDEX)) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_NEARTEST, RSP_DONEAR); }
    if(clipped && (g_ClipMask & (1 << CPLANE_LEFT_INDEX))) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_LEFTTEST, RSP_DOLEFT); }
    if(clipped && (g_ClipMask & (1 << CPLANE_TOP_INDEX))) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_TOPTEST, RSP_DOTOP); }
    if(clipped && (g_ClipMask & (1 << CPLANE_RIGHT_INDEX))) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_RIGHTTEST, RSP_DORIGHT); }
    if(clipped && (g_ClipMask & (1 << CPLANE_BOTTOM_INDEX))) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_BOTTOMTEST, RSP_DOBOTTOM); }
    if(clipped && (g_ClipMask & (1 << CPLANE_FAR_INDEX))) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_FARTEST, RSP_DOFAR); }
    if(!clipped) return 0;
    return 1;
#endif
}

// Renderer view of the sprite object through its clip polygon (objectmgr.cpp).
struct SpriteInstance_t
{
    DObject m_Object;
    SpriteTracker_t m_SpriteTracker;
    HPOLY m_ClipperPoly;
};
// Sprite flag names and values from Jupiter ltbasdefs.h.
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


// The original sprite clipper's BSP selection is uncertain.

#ifdef D3D_SDK242
// SDK texture nodes store the dimensions at +0xc and +0xe.
#include "d3d_cached_texture.h"

#endif

#if defined(D3D_SDK242) || defined(SOFT_SDK242)
#include "r_sphere_clip.h"
#ifdef SOFT_SDK242
inline void r_TransformPoint(TLVertex *pVert, ViewParams_t *pParams)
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
#else
#include "d3d_transform_vertex.h"
#endif
#endif
#ifdef D3D_SDK242
#include "lt1_project_vertex.h"
#endif
#if defined(D3D_SDK242) || defined(RENDERER_SOFT)
// The bias affects final Z and reciprocal W, as in the SDK model path. Local names are OURS.
#include "r_project_bias.h"

#endif
#ifdef D3D_SDK242
// Uses the shared clipping dispatcher and the TLVertex accessor named by Shogo Mac.
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts)
{
	TLVertex *pVerts, *pOut;
	int nVerts;
	TLVertex *pUnusedNear, *pUnusedLeft, *pUnusedTop, *pUnusedRight, *pUnusedBottom, *pUnusedFar;

	pOut = TLVertex::GetClipVerts();
	pVerts = *ppVerts;
	nVerts = *pnVerts;

	if((flags & (1 << CPLANE_NEAR_INDEX)) && !ClipNear((TLVertex*)&pUnusedNear, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_LEFT_INDEX)) && !ClipLeft((TLVertex*)&pUnusedLeft, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_TOP_INDEX)) && !ClipTop((TLVertex*)&pUnusedTop, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_RIGHT_INDEX)) && !ClipRight((TLVertex*)&pUnusedRight, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_BOTTOM_INDEX)) && !ClipBottom((TLVertex*)&pUnusedBottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_FAR_INDEX)) && !ClipFar((TLVertex*)&pUnusedFar, pVerts, nVerts, pOut))
		return 0;

	*ppVerts = pVerts;
	*pnVerts = nVerts;
	return 1;
}

#include "lt1_light_grid_sample.h"
#elif !defined(RENDERER_SOFT)
// ---------------------------------------------------------------------------------------------------------------
// Retail sprite drawing, d3d.ren 2.1 0x2e460-0x32c5a.
// ---------------------------------------------------------------------------------------------------------------
extern int r_GetSphereClipMask(DVector *pPos, float radius, DPlane *pPlanes, DDWORD *pFlags);
#include "r_clip_transform.h"

// d3d.ren 2.1 binds at 0xae40 and makes the texture current at 0x8f60.
#include "d3d_cached_texture.h"

#endif


#ifdef RENDERER_SOFT
#include "r_sprite_mip.h"
#include "soft_spans.h"
#include "r_clip_transform.h"

int d3d_SetTexture(SharedTexture *, int, int);
int r_GetSphereClipMask(DVector *, float, DPlane *, DDWORD *);

#endif

#ifdef RENDERER_SOFT
static DLink g_SolidSprites, g_TranslucentSprites;
static uint32 g_bChromakeyedSprite;
#else
static DLink g_TranslucentSprites, g_NoZSprites;
#endif

#include "r_sprite_color.h"
#if defined(RENDERER_SOFT) || defined(D3D_SDK242)
#include "r_sprite_transform.h"
#else
void r_TransformPoints(TLVertex *pVerts, int nVerts, DMatrix *pMat);
#endif

#ifdef RENDERER_SOFT
// Sprites use these view rotations without translation.
#include "r_project_points.h"

// The retail build still constructs the scratch array used by the Shogo Mac path.
static inline int r_ClipSprite(SpriteInstance_t *, uint32, TLVertex **, int *, TLVertex *)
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
    r_ProjectPoint2(pVert, &g_ViewParams);
}

// Projects camera-space vertices. d3d.ren 2.1 RVA 0x2e7b0. The last argument is unused.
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
// Keep the camera-facing body immediately after the colour helper for the build to match.
inline void OURS_D3D_BiasProjectSpriteVertex(TLVertex *pDest, DVector *pSrc, float fBias, int unused);
inline void r_ProjectSpriteVerts(TLVertex *pVerts, int nVerts, int unused);
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);

#endif
// Mac software sprites write texel coordinates directly. The D3D
// counterpart uses normalized coordinates and stores a fog colour.
#ifdef RENDERER_SOFT
#define ours_SetSpriteAttributes(v, uCoord, vCoord) \
    { (v).tu = (uCoord); (v).tv = (vCoord); (v).color = color.color; }
#else
#define ours_SetSpriteAttributes(v, uCoord, vCoord) \
    { (v).SetTCoordsRaw(uCoord, vCoord); (v).color = color.color; (v).specular.color = fogColor.color; }
#endif

// Camera-facing quad, scaled by the texture, field of view, and object scale. Glow sprites shrink near the camera.
// d3d.ren 2.1 expands this at 0x30870-0x32c31 in r_DrawSprite.
#ifdef RENDERER_SOFT
static inline void r_DrawSpriteObjectParams(SpriteInstance_t *pInstance, DVector *pPos, float fScaleX, float fScaleY, SharedTexture *pTexture)
{
    ViewParams_t *pParams = &g_ViewParams;
#else
static inline void r_DrawSpriteObjectParams(ViewParams_t *pParams, SpriteInstance_t *pInstance, DVector *pPos, float fScaleX, float fScaleY, SharedTexture *pTexture)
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
    RGBColor color;
    float width, height, halfX, halfY, uMin, vMin, uMax, vMax, factor, bias;
    int i;

    MatVMul(&vCameraPos, &pParams->m_mView, pPos);
#ifndef RENDERER_SOFT
    r_GetSpecularFromPoint(pPos, (uint8 *)&fogColor);
#endif
    if(vCameraPos.z <= 7.0f)
        return;

#ifdef RENDERER_SOFT
    if(!d3d_SetTexture(pTexture, 3, r_GetSpriteMipmap(VEC_MAG(vCameraPos))))
        return;

    width = (float)g_pCurrentTexture->m_pTexture->m_Mips[0].m_Width;
    height = (float)g_pCurrentTexture->m_pTexture->m_Mips[0].m_Height;
    uMin = vMin = 2.0f;
    uMax = width - 2.0f;
    vMax = height - 2.0f;
    halfX = width * fScaleX;
    halfY = height * fScaleY;
#else
#ifdef D3D_SDK242
    if(!r_SetTexture(pTexture, g_NormalTextureStage))
        return;

    pRTexture = (RTextureNode *)g_CurTex[g_NormalTextureStage]->m_pData;
#else
    if(!r_SetTexture(pTexture, g_NormalTextureStage))
        return;

    pRTexture = (RTexture_t *)g_CurTex[g_NormalTextureStage]->m_pData;
#endif
    width = (float)pRTexture->m_Width;
    height = (float)pRTexture->m_Height;
#ifdef D3D_SDK242
    uMin = g_NormalTextureUScale * 2.0f;
    uMax = (width - 2.0f) * g_NormalTextureUScale;
    vMin = g_NormalTextureVScale * 2.0f;
    vMax = (height - 2.0f) * g_NormalTextureVScale;
#else
    uMin = g_TMul[0][0] * 2.0f;
    uMax = (width - 2.0f) * g_TMul[0][0];
    vMin = g_TMul[0][1] * 2.0f;
    vMax = (height - 2.0f) * g_TMul[0][1];
#endif
    halfX = width * fScaleX * pParams->m_fFovXScale;
    halfY = height * fScaleY * pParams->m_fFovYScale;

#endif
    if(pInstance->m_Object.m_Flags & FLAG_GLOWSPRITE)
    {
        factor = (vCameraPos.z - 10.0f) * 0.0020408162f;
        factor = DCLAMP(factor, 0.0f, 1.0f);
        factor = factor * 1.9f + 0.1f;
        halfX *= factor;
        halfY *= factor;
    }

    r_GetSpriteColor(&pInstance->m_Object, &color, &vCameraPos);

// OURS: union member spelling for specular colour. Keep these stores in this form to match.
// Shogo software uses texel coordinates. D3D uses normalized coordinates.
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
        if(pInstance->m_Object.m_Flags & FLAG_SPRITEBIAS)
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
        if(g_CV_DrawFlat || !g_pCurrentTexture)
            r_RasterizePoly(pVerts, nVerts, r_PointerColor(pInstance), pInstance->m_Object.m_ColorA, 1, r_DrawFRW);
        else
            r_RasterizePoly(pVerts, nVerts, r_PointerColor(pInstance), pInstance->m_Object.m_ColorA, 1, r_DrawTRWC);
#else
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, D3DFVF_TLVERTEX, pVerts, nVerts,
            D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
#endif
    }
}
#ifndef D3D_SDK242

#ifndef RENDERER_SOFT
// Depth-biased projection. d3d.ren 2.1 RVA 0x2e6d0. The last argument is unused.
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
#endif

#include "lt1_project_vertex.h"

#ifndef RENDERER_SOFT
// OURS: active-view wrapper follows the corresponding model projection.
inline void r_ProjectSpriteVertex(TLVertex *pVert)
{
    r_ProjectPoint2(pVert, &g_ViewParams);
}

// Projects camera-space vertices. d3d.ren 2.1 RVA 0x2e7b0. The last argument is unused.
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

// Keep the light-grid include after the clippers for r_DrawSprite to match.
#include "lt1_light_grid_sample.h"
#endif

// Inlined polygon setup for retail rotatable sprites. Shogo Mac r_FullSetupPoly3 is at 0x15bb74.
#if !defined(D3D_SDK242) && !defined(RENDERER_SOFT)
#include "r_full_setup.h"
#else
inline int r_FullSetupPoly3(TLVertex **ppVertices, int *pnVertices, ViewParams_t *pParams, TCoord_NoTranslate *)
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
            r_TransformPoint(pVert, pParams);
            ++pVert;
        }

        if(!d3d_ClipPolygon(g_ClipMask, ppVertices, pnVertices))
            return 0;

        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            r_ProjectPoint2(pVert, pParams);
            ++pVert;
        }
    }
    return 1;
}
#endif

// Reverse the vertex order when seen from behind to keep the fan's winding.
#ifdef SOFT_SDK242
// The SDK shares these tables. Their original linkage is unknown.
int g_ForwardIndices[4] = {0, 1, 2, 3};
int g_BackwardIndices[4] = {3, 2, 1, 0};
#else
static int g_BackwardIndices[4] = {3, 2, 1, 0};
static int g_ForwardIndices[4] = {0, 1, 2, 3};
#endif

#ifndef RENDERER_SOFT
// Clips to the attached polygon's edges and rejects a camera behind that polygon.
// HPOLY uses the high word for the world model (0xffff for the main BSP) and the low word for the node.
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
    WorldBsp_t *pBsp;
    WorldPoly_t *pPoly;
    SPolyVertex *pPrevPoint, *pCurPoint, *pEndPoint;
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
        pBsp = g_pMainWorld->m_pWorldBsp;
    else
    {
        if(iWorld >= g_pMainWorld->m_nWorldModels)
            return 0;
        pBsp = g_pMainWorld->m_WorldModels[iWorld]->m_pWorldBsp;
    }
    if(iPoly >= pBsp->m_nNodes)
        return 0;
    pPoly = pBsp->m_Nodes[iPoly].m_pPoly;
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
// Draws a sprite in its own plane, clipped to its world polygon when present. d3d.ren 2.1 RVA 0x2e7f0.
// The scale arguments are unused.
#ifdef RENDERER_SOFT
static void r_DrawRotateableSprite(SpriteInstance_t *pInstance, DVector *pPos, float fScaleX, float fScaleY, SharedTexture *pTexture)
{
#else
static void r_DrawRotateableSprite(ViewParams_t *pParams, SpriteInstance_t *pInstance, DVector *pPos, float fScaleX, float fScaleY, SharedTexture *pTexture)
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
    RGBColor color;
#ifdef RENDERER_SOFT
    if(d3d_SetTexture(pTexture, 3,
        r_GetSpriteMipmap(VEC_DIST(g_ViewParams.m_Pos, pInstance->m_Object.m_Pos))))
    {
        width = (float)g_pCurrentTexture->m_pTexture->m_Mips[0].m_Width;
        height = (float)g_pCurrentTexture->m_pTexture->m_Mips[0].m_Height;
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
    if(!r_SetTexture(pTexture, g_NormalTextureStage))
        return;

    pRTexture = (RTextureNode *)g_CurTex[g_NormalTextureStage]->m_pData;
#else
    if(!r_SetTexture(pTexture, g_NormalTextureStage))
        return;

    pRTexture = (RTexture_t *)g_CurTex[g_NormalTextureStage]->m_pData;
#endif
    width = (float)pRTexture->m_Width;
    height = (float)pRTexture->m_Height;

    r_GetSpecularFromPoint(&pInstance->m_Object.m_Pos, (uint8 *)&fogColor);

#ifdef D3D_SDK242
    uMin = 2.0f * g_NormalTextureUScale;
    uMax = (width - 2.0f) * g_NormalTextureUScale;
    vMin = 2.0f * g_NormalTextureVScale;
    vMax = (height - 2.0f) * g_NormalTextureVScale;
#else
    uMin = 2.0f * g_TMul[0][0];
    uMax = (width - 2.0f) * g_TMul[0][0];
    vMin = 2.0f * g_TMul[0][1];
    vMax = (height - 2.0f) * g_TMul[0][1];
#endif

#endif
    d3d_SetupTransformation(&pInstance->m_Object.m_Pos, &pInstance->m_Object.m_Rotation.m_Vec.x, &pInstance->m_Object.m_Scale, &mat);
    VEC_SET(forward, 0.0f, 0.0f, -1.0f);
    MatVMul_InPlace_3x3(&mat, &forward);
#ifdef RENDERER_SOFT
    VEC_SUB(toCamera, g_ViewParams.m_Pos, pInstance->m_Object.m_Pos);
#else
    VEC_SUB(toCamera, pParams->m_Pos, *pPos);
#endif
    pOrder = VEC_DOT(toCamera, forward) < 0.0f ? g_BackwardIndices : g_ForwardIndices;

#ifdef RENDERER_SOFT
    MatVMul(&vCameraPos, &g_ViewParams.m_mView, &pInstance->m_Object.m_Pos);
#else
    MatVMul(&vCameraPos, &pParams->m_mView, &pInstance->m_Object.m_Pos);
#endif
    r_GetSpriteColor(&pInstance->m_Object, &color, &vCameraPos);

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
    pVert->color = color.color;
    pVert->specular = fogColor;
    pVert->tu = uMin;
    pVert->tv = vMin;

    pVert = &verts[pOrder[1]];
    pVert->m_Vec.Init(width, height, 0.0f);
    pVert->color = color.color;
    pVert->specular = fogColor;
    pVert->tu = uMax;
    pVert->tv = vMin;

    pVert = &verts[pOrder[2]];
    pVert->m_Vec.Init(width, -height, 0.0f);
    pVert->color = color.color;
    pVert->specular = fogColor;
    pVert->tu = uMax;
    pVert->tv = vMax;

    pVert = &verts[pOrder[3]];
    pVert->m_Vec.Init(-width, -height, 0.0f);
    pVert->color = color.color;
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

    if(r_FullSetupPoly3(&pVerts, &nVerts, &g_ViewParams, 0))
    {
#ifdef RENDERER_SOFT
        if(g_CV_DrawFlat || !g_pCurrentTexture)
            r_RasterizePoly(pVerts, nVerts, r_PointerColor(pInstance), pInstance->m_Object.m_ColorA, 1, r_DrawFRW);
        else
            r_RasterizePoly(pVerts, nVerts, r_PointerColor(pInstance), pInstance->m_Object.m_ColorA, 1, r_DrawTRWC);
#else
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, D3DFVF_TLVERTEX, pVerts, nVerts,
            D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
#endif
    }
}

void d3d_SpritePreFrame()
{
#ifdef RENDERER_SOFT
	dl_TieOff(&g_TranslucentSprites);
	dl_TieOff(&g_SolidSprites);
#else
	dl_TieOff(&g_NoZSprites);
	dl_TieOff(&g_TranslucentSprites);
#endif
}

void d3d_ProcessSprite(DObject *pObject)
{
	DLink *pList;
	ObjectLink *pLink;

	if(g_CV_DrawSprites)
	{
#ifdef RENDERER_SOFT
		pList = (pObject->m_Flags & FLAG_SPRITECHROMAKEY) ? &g_SolidSprites : &g_TranslucentSprites;
#else
		pList = (pObject->m_Flags & FLAG_SPRITE_NOZ) ? &g_NoZSprites : &g_TranslucentSprites;
#endif

		pLink = (ObjectLink*)sb_Allocate(&g_ObjectDrawBank);
		pLink->m_pObject = pObject;
		pLink->m_Link.m_pData = pLink;
		dl_Insert(pList, &pLink->m_Link);
	}
}

#ifndef RENDERER_SOFT
// OURS: queue pass name and scene tick member name.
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
        sb_Free(&g_ObjectDrawBank,pLink);
    }
    dl_TieOff(pList);
    *g_pSceneDesc->m_pTicks_Render_Sprites+=cnt_EndCounter(&counter);
}

void d3d_DrawSprites()
{
    if(g_TranslucentSprites.m_pNext==&g_TranslucentSprites && g_NoZSprites.m_pNext==&g_NoZSprites)
        return;
    d3d_DrawSpriteList(&g_TranslucentSprites);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE,FALSE);
    d3d_DrawSpriteList(&g_NoZSprites);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE,g_bZBufferEnable);
}

#endif
// Chooses the rotatable or billboard body after the sphere test. d3d.ren 2.1 RVA 0x307b0.
#ifdef RENDERER_SOFT
static void r_DrawSprite(SpriteInstance_t *pInstance)
{
    ViewParams_t *pParams = &g_ViewParams;
#else
void r_DrawSprite(ViewParams_t *pParams, SpriteInstance_t *pInstance)
{
#endif
    SpriteEntry_t *pFrame;
    SpriteAnim_t *pAnim;
    float radius;

    pFrame = pInstance->m_SpriteTracker.m_pCurFrame;
    pAnim = pInstance->m_SpriteTracker.m_pCurAnim;
    if(pAnim && pFrame && pFrame->m_pTex)
    {
        radius = DMAX(pInstance->m_Object.m_Scale.x, pInstance->m_Object.m_Scale.y) * 362.038666f;
        if(r_GetSphereClipMask(&pInstance->m_Object.m_Pos, radius, pParams->m_ClipPlanes, (DDWORD *)&g_ClipMask))
        {
#ifdef RENDERER_SOFT
            if(pInstance->m_Object.m_Flags & FLAG_ROTATEABLESPRITE)
                r_DrawRotateableSprite(pInstance, &pInstance->m_Object.m_Pos, pInstance->m_Object.m_Scale.x,
                    pInstance->m_Object.m_Scale.y, pFrame->m_pTex);
            else
                r_DrawSpriteObjectParams(pInstance, &pInstance->m_Object.m_Pos, pInstance->m_Object.m_Scale.x,
                    pInstance->m_Object.m_Scale.y, pFrame->m_pTex);
#else
            if(pInstance->m_Object.m_Flags & FLAG_ROTATEABLESPRITE)
                r_DrawRotateableSprite(pParams, pInstance, &pInstance->m_Object.m_Pos, pInstance->m_Object.m_Scale.x,
                    pInstance->m_Object.m_Scale.y, pFrame->m_pTex);
            else
                r_DrawSpriteObjectParams(pParams, pInstance, &pInstance->m_Object.m_Pos, pInstance->m_Object.m_Scale.x,
                    pInstance->m_Object.m_Scale.y, pFrame->m_pTex);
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
// OURS: sprite queue handler names.
class DObject;
void r_DrawSolidSprites()
{
    g_bChromakeyedSprite=1;
    DLink *pCur, *pNext;
    ObjectLink *pLink;
    Counter counter(0);
    cnt_StartCounter(&counter);
    for(pCur=g_SolidSprites.m_pNext; pCur!=&g_SolidSprites; pCur=pNext)
    {
        pLink=(ObjectLink *)pCur->m_pData;
        pNext=pCur->m_pNext;
        r_DrawSprite((SpriteInstance_t *)pLink->m_pObject);
        sb_Free(&g_ObjectDrawBank,pLink);
    }
    dl_TieOff(&g_SolidSprites);
    {
        uint32 elapsed=cnt_EndCounter(&counter);
        uint32 *pTicks=g_pSceneDesc->m_pTicks_Render_Sprites;
        *pTicks+=elapsed;
    }
}
void r_DrawTranslucentSprites()
{
    g_bChromakeyedSprite=0;
    DLink *pCur, *pNext;
    ObjectLink *pLink;
    Counter counter(0);
    cnt_StartCounter(&counter);
    for(pCur=g_TranslucentSprites.m_pNext; pCur!=&g_TranslucentSprites; pCur=pNext)
    {
        pLink=(ObjectLink *)pCur->m_pData;
        pNext=pCur->m_pNext;
        r_DrawSprite((SpriteInstance_t *)pLink->m_pObject);
        sb_Free(&g_ObjectDrawBank,pLink);
    }
    dl_TieOff(&g_TranslucentSprites);
    {
        uint32 elapsed=cnt_EndCounter(&counter);
        uint32 *pTicks=g_pSceneDesc->m_pTicks_Render_Sprites;
        *pTicks+=elapsed;
    }
}
#endif
