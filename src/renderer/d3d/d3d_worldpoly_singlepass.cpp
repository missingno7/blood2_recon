// Recovered ordinary source for the d3d.ren 2.1 single-pass world polygon unit (B2 code 0x37760..0x3da2f): the static
// lightmap-vertex helpers d3d_BuildWorldLightmapVertex 0x37760 and d3d_UpdateWorldLightmapUVs 0x37830, the out-of-line
// copy of the inline d3d_ApplyWorldPolyLights 0x378d0, r_ReallyDrawSinglePassLMPoly 0x37b60, the r_TransformFlatClipVertex
// copy 0x3b010, r_DrawFullbriteBasePoly 0x3b0a0 and r_DrawSinglePassPanningPoly 0x3c3f0. Names, views and packaging are
// OURS. The SDK 24.2a queue dispatcher (0x32e00, called from 0x1909f) contains the polygon pass inline.
// The six WorldLMVertex plane clippers immediately precede it at 0x31a40..0x32dff. The SDK pool at
// 0x4f130..0x4f16f holds the transform copy, one lightmap UV helper, the six planes and the dispatcher.
// The SDK helper names and boundaries are inferred. Its queue and stage setup follow in d3d_world_dispatch.cpp.
//
// Unit evidence (B2): the bodies are contiguous in code, and the unit's FP constants are one .data1 block in compile
// order, 0x591c0..0x5925f: the two helpers (0.05, 0.5 each); the lone 1.0f of the out-of-line TransformClipProjectLM
// copy; the TLVertex clipper copies' and the WorldLMVertex clipper copies' packets; d3d_ApplyWorldPolyLights; the
// single-pass body; the fullbrite body; the lone 1.0f of the ProjectVertexToScreen copy; the panning body (and its
// CPrint format). The lightmap page functions before 0x37760 are a separate object (their floats and strings end at
// 0x591bf). ICL compiles a copy refused at a routine's own call site at the copy's definition, and one refused inside
// an inlined clone right after the routine that owns the clone (also the COMDAT section order: the image keeps the
// r_TransformFlatClipVertex copy at 0x3b010, right after the single-pass body); static inline helpers compile at their
// definition. That fixes the order below: the two helpers, then TransformClipProjectLM, the plain TransformClipProject
// and the shared clipper header, then the lightmapped clippers, d3d_ApplyWorldPolyLights, the bodies.
//
// The world passes share one shape (d3d_world_lightmap_dualpass.cpp): build the vertices, transform + clip + project
// through the inline TransformClipProject (or the unclipped homogeneous transform), bind, draw. The lightmapped passes
// use the same helper on the 0x24-byte FVF 0x244 vertex with its own clippers and dispatcher (OURS: TransformClipProjectLM
// with the projection written out, d3d_ClipLMPolygon). The single-pass body expands it twice: ICL refuses a second direct
// call once the helper's entry cost includes its clip expansion, so the first pass is reached through another inline
// function (OURS: ours_TransformClipProjectWorldLM), whose own out-of-line analysis in turn refuses the helper; that is
// what compiles the TransformClipProjectLM copy behind the lone 1.0f at 0x591d0 (measured, mcpcom -mIPOPT_trace=3/8).
// The heavier lightmapped clip expansion this needs is the colour conversion of WorldLMVertex::ClipExtra (see
// ours_TruncFloatToInt). d3d_ClipLMPolygon has no copy in the image (both expansions and the panning pass inline it);
// its out-of-line copy is discarded. The similar dispatcher at 0x9290 loads g_pClipVerts (0x52558)
// and calls the TLVertex planes. The lightmap path instead uses g_pWorldLMClipVerts (0x54f10).
#include "r_slots.h"
#include "d3d_lightmap_vertex.h"
#include "d3d_polygon_queue.h"
#include "d3d_texture_types.h"
#include "r_dynamic_light.h"
#include "r_world_geometry.h"
#include "r_lighting.h"
#include "r_object_queues.h"
#include "r_world.h"
#include "d3d_clip_state.h"
#include "d3d_texture.h"
#include "r_frame.h"
#include "ours_lt1_view_params.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include <math.h>
#include <stddef.h>

struct SharedTexture;
struct LMPoly;

// OURS view of ViewParams: the camera transform (+0x11c), the full transform (+0x1dc) and the projection terms
// (+0x21c..+0x230).


#ifndef D3D_SDK242
// OURS name and form: the truncating float-to-int conversion of the lightmapped vertex's colour channels (the C cast,
// whose x87 chop sequence the clip expansions show), the counterpart of RoundFloatToInt in TLVertex::ClipExtra.
// Evidence for an inline call here rather than a bare cast is ICL's inline budget, not the code (both compile to the
// same instructions): native's lightmapped clip expansion is heavier than the bare-cast form. With this form, inside
// the TransformClipProjectLM expansions r_TransformFlatClipVertex is refused and called (0x3b010, its copy compiled
// right after the single-pass body, where the image keeps it) while the projection is still inlined, and the
// out-of-line TransformClipProjectLM copy is compiled (its lone 1.0f is the .data1 packet at 0x591d0). The bare cast
// gives neither; costlier forms also refuse the projection (measured, mcpcom -mIPOPT_trace=3/8).
inline int ours_TruncFloatToInt(float f)
{
    return (int)f;
}
#endif

#ifdef D3D_SDK242
inline WorldLMVertex *WorldLMVertex::GetClipVerts() { return g_pWorldLMClipVerts; }
#endif
inline void WorldLMVertex::ClipExtra(WorldLMVertex *pPrev, WorldLMVertex *pCur, WorldLMVertex *pOut, float t)
{
    pOut->m_U = pPrev->m_U + t * (pCur->m_U - pPrev->m_U);
    pOut->m_V = pPrev->m_V + t * (pCur->m_V - pPrev->m_V);
    pOut->m_LMU = pPrev->m_LMU + t * (pCur->m_LMU - pPrev->m_LMU);
    pOut->m_LMV = pPrev->m_LMV + t * (pCur->m_LMV - pPrev->m_LMV);
#ifndef D3D_SDK242
    pOut->rgb.r = (uint8)ours_TruncFloatToInt(pPrev->rgb.r + t * (pCur->rgb.r - pPrev->rgb.r));
    pOut->rgb.g = (uint8)ours_TruncFloatToInt(pPrev->rgb.g + t * (pCur->rgb.g - pPrev->rgb.g));
    pOut->rgb.b = (uint8)ours_TruncFloatToInt(pPrev->rgb.b + t * (pCur->rgb.b - pPrev->rgb.b));
    pOut->rgb.a = (uint8)ours_TruncFloatToInt(pPrev->rgb.a + t * (pCur->rgb.a - pPrev->rgb.a));
#else
    // SDK 24.2a uses bare casts in the six out-of-line clippers.
    pOut->rgb.r = (uint8)(pPrev->rgb.r + t * (pCur->rgb.r - pPrev->rgb.r));
    pOut->rgb.g = (uint8)(pPrev->rgb.g + t * (pCur->rgb.g - pPrev->rgb.g));
    pOut->rgb.b = (uint8)(pPrev->rgb.b + t * (pCur->rgb.b - pPrev->rgb.b));
    pOut->rgb.a = (uint8)(pPrev->rgb.a + t * (pCur->rgb.a - pPrev->rgb.a));
#endif
}


#ifdef D3D_SDK242
#include "ours_d3d_texture_queue.h"
#else
#endif

// Compile-time LT1/FVF interface constraints, not native code-generation claims.
typedef char WorldPolyVertexOffset[offsetof(WorldPoly_t,m_Vertices)==0x44 ? 1 : -1];
typedef char SourceVertexSize[sizeof(SPolyVertex)==0x18 ? 1 : -1];
typedef char LightmappedVertexSize[sizeof(WorldLMVertex)==0x24 ? 1 : -1];
typedef char PlainVertexSize[sizeof(TLVertex)==0x20 ? 1 : -1];

#ifdef D3D_SDK242
#define LM_UV_SCALE_U g_LightmapUVScale[1]  // SDK 0x49544, see 0x33403
#define LM_UV_SCALE_V g_LightmapUVScale[0]  // SDK 0x49540, see 0x338e8
#else
#define LM_UV_SCALE_U g_TextureUVScale[1][0]
#define LM_UV_SCALE_V g_TextureUVScale[1][1]
#endif


// The camera transform and the screen projection of a clipped vertex (d3d_world_lightmap_dualpass.cpp); the kept
// out-of-line copies are d3d.ren 0x3b010 and 0xaaf0.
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

#ifndef D3D_SDK242
inline void ProjectVertexToScreen(TLVertex *pVert, ViewParams *pParams)
{
    float reciprocalZ = 1.0f / pVert->m_Vec.z;
    pVert->rhw = reciprocalZ;
    pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_fProjXScale + pVert->m_Vec.z * pParams->m_fProjXOffset) * reciprocalZ;
    pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_fProjYScale + pVert->m_Vec.z * pParams->m_fProjYOffset) * reciprocalZ;
    pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_fProjZScale + pParams->m_fProjZOffset) * reciprocalZ;
}

// B2 0x37760: copy position, frame light colour and texture UVs, and compute the lightmap UVs from the surface's
// lightmap vectors relative to the polygon's lightmap origin.
static inline void d3d_BuildWorldLightmapVertex(WorldPoly_t *pPoly, WorldLMVertex *pOut, SPolyVertex *pSource, long count)
{
    for (; count > 0; --count)
    {
        pOut->m_Vec.x = pSource->m_pPoint->x;
        pOut->m_Vec.y = pSource->m_pPoint->y;
        pOut->m_Vec.z = pSource->m_pPoint->z;
        pOut->color = *(uint32 *)&g_GlobalLightScaleColor;
        float u = pSource->m_U, v = pSource->m_V;
        pOut->m_U = u;
        pOut->m_V = v;
        float dx = pSource->m_pPoint->x - pPoly->m_LightmapOrigin.x;
        float dy = pSource->m_pPoint->y - pPoly->m_LightmapOrigin.y;
        float dz = pSource->m_pPoint->z - pPoly->m_LightmapOrigin.z;
        pOut->m_LMU = ((dx * pPoly->m_pSurface->m_LightmapP.x + dy * pPoly->m_pSurface->m_LightmapP.y + dz * pPoly->m_pSurface->m_LightmapP.z) * 0.05f + 0.5f) * LM_UV_SCALE_U;
        pOut->m_LMV = ((dx * pPoly->m_pSurface->m_LightmapQ.x + dy * pPoly->m_pSurface->m_LightmapQ.y + dz * pPoly->m_pSurface->m_LightmapQ.z) * 0.05f + 0.5f) * LM_UV_SCALE_V;
        ++pSource;
        ++pOut;
    }
}

// B2 0x37830: the lightmap UVs only (positions, colour and texture UVs are already in place).
static inline void d3d_UpdateWorldLightmapUVs(WorldPoly_t *pPoly, WorldLMVertex *pOut, SPolyVertex *pSource, long count)
{
    for (; count > 0; --count)
    {
        DVector *p = pSource->m_pPoint;
        float dx = p->x - pPoly->m_LightmapOrigin.x;
        float dy = p->y - pPoly->m_LightmapOrigin.y;
        float dz = p->z - pPoly->m_LightmapOrigin.z;
        pOut->m_LMU = ((dx * pPoly->m_pSurface->m_LightmapP.x + dy * pPoly->m_pSurface->m_LightmapP.y + dz * pPoly->m_pSurface->m_LightmapP.z) * 0.05f + 0.5f) * LM_UV_SCALE_U;
        pOut->m_LMV = ((dx * pPoly->m_pSurface->m_LightmapQ.x + dy * pPoly->m_pSurface->m_LightmapQ.y + dz * pPoly->m_pSurface->m_LightmapQ.z) * 0.05f + 0.5f) * LM_UV_SCALE_V;
        ++pSource;
        ++pOut;
    }
}

#endif

inline int d3d_ClipLMPolygon(uint32 flags, WorldLMVertex **ppVerts, int *pnVerts);
// The world-poly transform/clip/project helper (d3d_world_lightmap_dualpass.cpp) on the lightmapped vertex. OURS name.
inline int TransformClipProjectLM(WorldLMVertex **ppVertices, int *pnVertices, ViewParams *pParams, int unused)
{
    WorldLMVertex *pVert;
    int i;

    if(!g_ClipMask)
    {
        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            pVert->rhw = MatVMul_InPlace_H(&pParams->m_FullTransform, &pVert->m_Vec);
            ++pVert;
        }
        return 1;
    }

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        r_TransformFlatClipVertex((TLVertex *)pVert, pParams);
        ++pVert;
    }

    if(!d3d_ClipLMPolygon(g_ClipMask, ppVertices, pnVertices))
        return 0;

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        float reciprocalZ = 1.0f / pVert->m_Vec.z;
        pVert->rhw = reciprocalZ;
        pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_fProjXScale + pVert->m_Vec.z * pParams->m_fProjXOffset) * reciprocalZ;
        pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_fProjYScale + pVert->m_Vec.z * pParams->m_fProjYOffset) * reciprocalZ;
        pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_fProjZScale + pParams->m_fProjZOffset) * reciprocalZ;
        ++pVert;
    }
    return 1;
}

#ifdef D3D_SDK242
// OURS SDK helper. Both paths refresh lightmap UVs. Only clipped polygons need their source vertices back.
inline void d3d_BuildWorldLightmapVertex(WorldPoly_t *pPoly, WorldLMVertex *pOut, SPolyVertex *pSource, long count, int rebuild)
{
    for (; count > 0; --count)
    {
        if(rebuild)
        {
            pOut->m_Vec.x = pSource->m_pPoint->x;
            pOut->m_Vec.y = pSource->m_pPoint->y;
            pOut->m_Vec.z = pSource->m_pPoint->z;
            pOut->color = *(uint32 *)&g_GlobalLightScaleColor;
            pOut->m_U = pSource->m_U;
            pOut->m_V = pSource->m_V;
        }
        DVector delta;
        VEC_SUB(delta,*pSource->m_pPoint,pPoly->m_LightmapOrigin);
        pOut->m_LMU = ((delta.x * pPoly->m_pSurface->m_LightmapP.x + delta.y * pPoly->m_pSurface->m_LightmapP.y + delta.z * pPoly->m_pSurface->m_LightmapP.z) * 0.05f + 0.5f) * LM_UV_SCALE_U;
        pOut->m_LMV = ((delta.x * pPoly->m_pSurface->m_LightmapQ.x + delta.y * pPoly->m_pSurface->m_LightmapQ.y + delta.z * pPoly->m_pSurface->m_LightmapQ.z) * 0.05f + 0.5f) * LM_UV_SCALE_V;
        ++pSource;
        ++pOut;
    }
}
#define D3D_CLIPPER_SDK_TEMPLATES
#endif

#ifndef D3D_SDK242
// The world-poly transform/clip/project helper of the plain TLVertex passes (d3d_world_lightmap_dualpass.cpp),
// inlined into the fullbrite base body.
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);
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
        return 1;
    }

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
    return 1;
}
#endif

#include "d3d_clipper.h"	// shared TLVertex frustum clippers and d3d_ClipPolygon dispatcher

// The SDK instantiates the same plane templates on WorldLMVertex as the sky pass does on TLVertex.
// The retail out-of-line instances are compiler-emitted COMDAT copies, not located native bodies: their only
// object caller is the unused dispatcher, and the native world passes contain the complete inline expansions.
inline int d3d_ClipLMPolygon(uint32 flags, WorldLMVertex **ppVerts, int *pnVerts)
{
	WorldLMVertex *pVerts, *pOut;
	int nVerts;
#ifdef D3D_SDK242
	WorldLMVertex *pUnusedNear, *pUnusedLeft, *pUnusedTop, *pUnusedRight, *pUnusedBottom, *pUnusedFar;
#else
	NearZClip nearZ; LeftClip left; TopClip top; RightClip right; BottomClip bottom; FarZClip farZ;
#endif

#ifndef D3D_SDK242
	// B2: the TLVertex dispatcher's order (d3d_clipper.h), measured in both 0x37b60 expansions.
	pOut = g_pWorldLMClipVerts;
	pVerts = *ppVerts;
	nVerts = *pnVerts;
#else
	pOut = WorldLMVertex::GetClipVerts();
	pVerts = *ppVerts;
	nVerts = *pnVerts;
#endif

#ifdef D3D_SDK242
	if((flags & 1) && !ClipNear((WorldLMVertex*)&pUnusedNear, pVerts, nVerts, pOut))
		return 0;
	if((flags & 4) && !ClipLeft((WorldLMVertex*)&pUnusedLeft, pVerts, nVerts, pOut))
		return 0;
	if((flags & 8) && !ClipTop((WorldLMVertex*)&pUnusedTop, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x10) && !ClipRight((WorldLMVertex*)&pUnusedRight, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x20) && !ClipBottom((WorldLMVertex*)&pUnusedBottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & 2) && !ClipFar((WorldLMVertex*)&pUnusedFar, pVerts, nVerts, pOut))
		return 0;
#else
	if((flags & 1) && !DoClip(nearZ, pVerts, nVerts, pOut))
		return 0;
	if((flags & 4) && !DoClip(left, pVerts, nVerts, pOut))
		return 0;
	if((flags & 8) && !DoClip(top, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x10) && !DoClip(right, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x20) && !DoClip(bottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & 2) && !DoClip(farZ, pVerts, nVerts, pOut))
		return 0;
#endif
	// OURS. Save the count before publishing either output. Both SDK expansions require
	// this order for the measured slots. Retail inlines the same operation in all three passes.
	int clippedCount = nVerts;
	*ppVerts = pVerts;
	*pnVerts = clippedCount;
	return 1;
}

#ifndef D3D_SDK242
// The texture bind of the world passes (d3d_world_cached.cpp, d3d_panning_sky.cpp), expanded inline.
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
inline int r_BindCachedTexture(SharedTexture *pShared, int stage)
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
#define r_BindPolyTexture(pShared, stage)	r_BindCachedTexture(pShared, stage)
#define POLY_USCALE g_TextureUVScale[0][0]
#define POLY_VSCALE g_TextureUVScale[0][1]
#else
#define POLY_USCALE g_NormalTextureUScale
#define POLY_VSCALE g_NormalTextureVScale
#endif

#ifndef D3D_SDK242
// B2 0x378d0. Applies every linked dynamic light to the diffuse RGB bytes of the lightmapped vertices. Native forms
// each light's contribution as c - (255 - c) in floating point (fsubr 255.0 / fsubp at 0x37967..0x37987), the LT1
// light-colour convention of the strict r_CalcLightAdd; colours below 128 darken. The contribution conversion
// truncates. Interface: the one caller (the panning body, 0x3c4ff..0x3c508) pushes the polygon, its vertices and
// their count; the body counts the polygon's own m_nVertices and never reads the third argument.
// The order of the light-field reads follows the AVP2 sibling FUN_10019923.
inline void d3d_ApplyWorldPolyLights(WorldPoly_t *pPoly, WorldLMVertex *pVertices, int count)
{
    LightLink *pLink = pPoly->m_pLightLinks;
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
        if (planeDistance >= pLight->m_Radius)
            continue;

        invRadius = 1.0f / pLight->m_Radius;
        radiusSquared = pLight->m_Radius * pLight->m_Radius;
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

#ifndef D3D_SDK242
// OURS: the first pass's inline step (see the header); the rebuild pass calls the helper directly.
inline int ours_TransformClipProjectWorldLM(WorldLMVertex **ppVertices, int *pnVertices)
{
    return TransformClipProjectLM(ppVertices, pnVertices, &g_ViewParams, 0);
}

int r_ReallyDrawSinglePassLMPoly(WorldPoly_t *pPoly)
{
    WorldLMVertex localVertices[64];
    WorldLMVertex *vertices, *pCur;
    int count, i;
    SPolyVertex *source;
    unsigned int n;
    DVector *position;

    pCur=localVertices;
    source=pPoly->m_Vertices;
    for(n=pPoly->m_nVertices; n>0; --n)
    {
        position=source->m_pPoint;
        pCur->m_Vec.x=position->x;
        pCur->m_Vec.y=position->y;
        pCur->m_Vec.z=position->z;
        pCur->color=*(uint32 *)&g_GlobalLightScaleColor;
        {
            float u=source->m_U, v=source->m_V;
            pCur->m_U=u;
            pCur->m_V=v;
        }
        pCur->m_LMU=source->m_LMU;
        pCur->m_LMV=source->m_LMV;
        ++pCur;
        ++source;
    }
    vertices=localVertices;
    count=pPoly->m_nVertices;
    if(!ours_TransformClipProjectWorldLM(&vertices,&count))
        return 0;

    if(pPoly->m_pLightLinks)
    {
        if(d3d_BindLightmap((LMPoly *)pPoly))
        {
            if(vertices==localVertices)
            {
                d3d_UpdateWorldLightmapUVs(pPoly,vertices,pPoly->m_Vertices,count);
            }
            else
            {
                // Clipped: rebuild from the source vertices with the new lightmap UVs and clip again.
                vertices=localVertices;
                count=pPoly->m_nVertices;
                d3d_BuildWorldLightmapVertex(pPoly,localVertices,pPoly->m_Vertices,count);
                if(!TransformClipProjectLM(&vertices,&count,&g_ViewParams,0))
                    return 0;
            }
        }
        else if(!r_BindCachedLightmap(pPoly))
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

    r_BindPolyTexture(pPoly->m_pSurface->m_pTexture,g_NormalTextureStage);
    {
        WorldLMVertex *pVert=vertices;
        i=count;
        while(i--)
        {
            float u, v;
            v=pVert->m_V;
            v*=POLY_VSCALE;
            u=pVert->m_U*POLY_USCALE;
            pVert->m_V=v;
            pVert->m_U=u;
            ++pVert;
        }
    }
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX2, vertices,count,D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
    ++g_nWorldPoliesDrawn;
    return 1;
}
#else
// SDK only. The queue links and normal texture bind are the same as in d3d_world_cached.cpp.
// The cached page layout and bind follow d3d_bsp_segment_query.cpp. Both binds expand at 0x32e00.
#ifndef ASSERT
#define ASSERT(exp)
#endif
#include "struct_bank.h"
struct CachedTextureNode
{
    DLink m_Link;                  // +0x00
    WORD m_Width, m_Height;        // +0x0c
    SharedTexture *m_pShared;      // +0x10
    WORD m_bFullbrite, m_b8Bit;    // +0x14
    RTexture_t m_Tex;                // +0x18
};
// The normal-stage form: per path the node is reread (after a load without the bound test) and the stage read; the
// texture is reached through its node; the UV scale goes to the normal-stage pair (no lightmap-stage branch).
static inline int r_BindNormalTexture(SharedTexture *pShared)
{
    CachedTextureNode *pNode;
    RTexture_t *pTexture;
    int stage;
    if(pShared->m_pRenderData)
    {
        pNode=(CachedTextureNode *)pShared->m_pRenderData;
        stage=g_NormalTextureStage;
        pTexture=&pNode->m_Tex;
        if(pTexture==g_pBoundTextures[stage])
            return 1;
    }
    else
    {
        if(!d3d_LoadTexture(pShared))
            return 0;
        pNode=(CachedTextureNode *)pShared->m_pRenderData;
        stage=g_NormalTextureStage;
        pTexture=&pNode->m_Tex;
    }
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
    return 1;
}
struct CachedLightmapPage
{
    uint32 m_Unknown00[2];
    uint32 m_MemoryUse;          // +0x08
    uint32 m_FrameCode;            // +0x0c
    uint32 m_Unknown10;
    LPDIRECT3DTEXTURE2 m_pTexture; // +0x14
};
static inline int r_BindCachedLightmap(WorldPoly_t *pPoly)
{
    CachedLightmapPage *pPage = *(CachedLightmapPage **)((uint8 *)pPoly + 0x2c);

    if(!pPage)
        return 0;
    if((RTexture_t *)pPage == g_pBoundTextures[g_LightmapTextureStage])
        return 1;

    if(pPage->m_FrameCode != g_CurFrameCode)
    {
        g_pStruct->m_Unknown40[1] += pPage->m_MemoryUse; // RenderStruct +0x44
        pPage->m_FrameCode = g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(g_LightmapTextureStage, pPage->m_pTexture);
    g_pBoundTextures[g_LightmapTextureStage] = (RTexture_t *)pPage;
    return 1;
}

static inline int r_ReallyDrawSinglePassLMPoly(WorldPoly_t *pPoly)
{
    WorldLMVertex localVertices[40];  // SDK 0x32e11, inferred extent to the clip arguments
    WorldLMVertex *vertices, *pCur;
    int count, i;
    SPolyVertex *source;
    unsigned int n;
    DVector *position;

    pCur=localVertices;
    source=pPoly->m_Vertices;
    for(n=pPoly->m_nVertices; n>0; --n)
    {
        position=source->m_pPoint;
        pCur->m_Vec.x=position->x;
        pCur->m_Vec.y=position->y;
        pCur->m_Vec.z=position->z;
        pCur->color=*(uint32 *)&g_GlobalLightScaleColor;
        pCur->m_U=source->m_U;
        pCur->m_V=source->m_V;
        pCur->m_LMU=source->m_LMU;
        pCur->m_LMV=source->m_LMV;
        ++pCur;
        ++source;
    }
    vertices=localVertices;
    count=pPoly->m_nVertices;
    if(!TransformClipProjectLM(&vertices,&count,&g_ViewParams,0))
        return 0;

    if(pPoly->m_pLightLinks)
    {
        if(d3d_BindLightmap((LMPoly *)pPoly))
        {
            if(vertices==localVertices)
            {
                d3d_BuildWorldLightmapVertex(pPoly,vertices,pPoly->m_Vertices,count,0);
            }
            else
            {
                // Clipped: rebuild from the source vertices with the new lightmap UVs and clip again.
                vertices=localVertices;
                count=pPoly->m_nVertices;
                d3d_BuildWorldLightmapVertex(pPoly,localVertices,pPoly->m_Vertices,count,1);
                if(!TransformClipProjectLM(&vertices,&count,&g_ViewParams,0))
                    return 0;
            }
        }
        else if(!r_BindCachedLightmap(pPoly))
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

    if(!r_BindNormalTexture(pPoly->m_pSurface->m_pTexture))
    {
        r_ReallyDrawFlatPoly(pPoly);
        return 0;
    }
    pCur=vertices;
    i=count;
    while(i--)
    {
        pCur->m_U*=POLY_USCALE;
        pCur->m_V*=POLY_VSCALE;
        ++pCur;
    }
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX2, vertices,count,D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
    ++g_nWorldPoliesDrawn;
    return 1;
}

// BINARY_DECOMPILED, SDK 0x32e00..0x33a9f. The scratch array begins at EBP-0x2a48.
// Each queue entry is freed here. The retail deferred fullbrite and panning lists are absent.
void r_DrawSinglePassLMPolies()
{
    WorldLMVertex scratch[300];
    TextureQ *q, *next;
    PolyQ *p, *pn;
    g_pWorldLMClipVerts=scratch;
    for(q=g_LMQHead; q; q=next)
    {
        next=q->m_pNext;
        for(p=q->m_pPolies; p; p=pn)
        {
            pn=p->m_pNext;
            g_ClipMask=p->m_ClipMask;
            r_ReallyDrawSinglePassLMPoly(p->m_pPoly);
            sb_Free(&g_ObjectQueueBank,p);
        }
        q->m_pTexture->m_pQueues[0]=0;
        sb_Free(&g_TextureQBank,q);
    }
    g_LMQHead=0;
}
#endif

#ifndef D3D_SDK242
#define MAT_USCALE g_TextureUVScale[0][0]
#define MAT_VSCALE g_TextureUVScale[0][1]
// OURS role label for 0x3b0a0: fullbrite/base pass, FVF 0x1c4, triangle fan, through the plain world-poly
// TransformClipProject (its clip expansion inlines the shared d3d_clipper.h dispatcher and six clippers).
int r_DrawFullbriteBasePoly(WorldPoly_t *pPoly)
{
    TLVertex localVertices[64]; // 0x50e0 is a no-op constructor in the image.
    TLVertex *vertices, *pCur;
    int count, i;
    SPolyVertex *source;
    unsigned int n;
    DVector *position;
    float u, v;

    pCur=localVertices;
    source=pPoly->m_Vertices;
    for(n=pPoly->m_nVertices; n>0; --n)
    {
        position=source->m_pPoint;
        pCur->m_Vec.x=position->x;
        pCur->m_Vec.y=position->y;
        pCur->m_Vec.z=position->z;
        pCur->color=*(uint32 *)&g_GlobalLightScaleColor;
        u=source->m_U*MAT_USCALE;
        v=MAT_VSCALE*source->m_V;
        pCur->tu=u;
        pCur->tv=v;
        // RHW is filled by projection; the +0x14 specular field stays untouched.
        ++pCur;
        ++source;
    }
    vertices=localVertices;
    count=pPoly->m_nVertices;
    if(!TransformClipProject(&vertices,&count,&g_ViewParams,0))
        return 0;
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,D3DFVF_TLVERTEX,
        (LPVOID)vertices,count,D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
    return 1;
}

// OURS role label for 0x3c3f0: the single-pass panning pass (FVF 0x244 fan). The vertices take their colour through
// the light scale maps and the panning texture's UVs from the world position (x, z), offset and scaled; the body
// prints the four panning values, applies the dynamic lights (d3d_ApplyWorldPolyLights, which ICL keeps out of line
// here once the clip expansion has spent the budget: its copy is 0x378d0), and then has the single-pass body's
// shape: the lightmapped TransformClipProject, the texture bind, the stage-0 UV scale and the fan (no polygon count).
// Its UV-scale loop counts the clipped count down directly (the single-pass body copies it first).
int r_DrawSinglePassPanningPoly(WorldPoly_t *pPoly)
{
    WorldLMVertex localVertices[64];
    WorldLMVertex *vertices, *pCur;
    int count, i;
    SPolyVertex *source;
    unsigned int n;
    DVector *position;

    pCur=localVertices;
    source=pPoly->m_Vertices;
    for(n=pPoly->m_nVertices; n>0; --n)
    {
        position=source->m_pPoint;
        pCur->m_Vec.x=position->x;
        pCur->m_Vec.y=position->y;
        pCur->m_Vec.z=position->z;
        pCur->rgb.r=g_LightScaleMaps[0][source->m_Color[2]];
        pCur->rgb.g=g_LightScaleMaps[1][source->m_Color[1]];
        pCur->rgb.b=g_LightScaleMaps[2][source->m_Color[0]];
        pCur->rgb.a=g_GlobalAlpha;
        {
            float u=source->m_U, v=source->m_V;
            pCur->m_U=u;
            pCur->m_V=v;
        }
        pCur->m_LMU=(position->x+g_PanningSkyUOffset)*g_PanningSkyUScale;
        pCur->m_LMV=(position->z+g_PanningSkyVOffset)*g_PanningSkyVScale;
        ++pCur;
        ++source;
    }
    g_pStruct->CPrint("X: %.3f, Y: %.3f, SX: %.7f, SY: %.7f",
        g_PanningSkyUOffset,g_PanningSkyVOffset,g_PanningSkyUScale,g_PanningSkyVScale);
    vertices=localVertices;
    count=pPoly->m_nVertices;
    d3d_ApplyWorldPolyLights(pPoly,vertices,count);
    if(!TransformClipProjectLM(&vertices,&count,&g_ViewParams,0))
        return 0;

    r_BindPolyTexture(pPoly->m_pSurface->m_pTexture,g_NormalTextureStage);
    pCur=vertices;
    for(i=count; i; --i)
    {
        float u, v;
        v=pCur->m_V;
        v*=POLY_VSCALE;
        u=pCur->m_U*POLY_USCALE;
        pCur->m_V=v;
        pCur->m_U=u;
        ++pCur;
    }
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX2, vertices,count,D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
    return 1;
}
#endif
