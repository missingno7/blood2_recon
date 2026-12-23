// Draws world polygons with a base texture and lightmap in one pass.
// Original file lm_singlepass.cpp is supported by Shogo Mac function order.
// Keep the order and form of the clipping and setup helpers for the renderer to match.
// Reconstructed source, not original Monolith source.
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


#ifndef D3D_SDK242
// OURS: explicit truncation keeps the inlining of the lightmapped clippers as in the original.
inline int TruncFloatToInt(float f)
{
    return (int)f;
}
#endif

#ifdef D3D_SDK242
inline LMVertex *LMVertex::GetClipVerts() { return g_pLMClipVerts; }
#endif
inline void LMVertex::ClipExtra(LMVertex *pPrev, LMVertex *pCur, LMVertex *pOut, float t)
{
    pOut->m_U = pPrev->m_U + t * (pCur->m_U - pPrev->m_U);
    pOut->m_V = pPrev->m_V + t * (pCur->m_V - pPrev->m_V);
    pOut->m_LMU = pPrev->m_LMU + t * (pCur->m_LMU - pPrev->m_LMU);
    pOut->m_LMV = pPrev->m_LMV + t * (pCur->m_LMV - pPrev->m_LMV);
#ifndef D3D_SDK242
    pOut->rgb.r = (uint8)TruncFloatToInt(pPrev->rgb.r + t * (pCur->rgb.r - pPrev->rgb.r));
    pOut->rgb.g = (uint8)TruncFloatToInt(pPrev->rgb.g + t * (pCur->rgb.g - pPrev->rgb.g));
    pOut->rgb.b = (uint8)TruncFloatToInt(pPrev->rgb.b + t * (pCur->rgb.b - pPrev->rgb.b));
    pOut->rgb.a = (uint8)TruncFloatToInt(pPrev->rgb.a + t * (pCur->rgb.a - pPrev->rgb.a));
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
#endif

// LMVertex layout required by the vertex format.
typedef char WorldPolyVertexOffset[offsetof(WorldPoly_t,m_Vertices)==0x44 ? 1 : -1];
typedef char SourceVertexSize[sizeof(SPolyVertex)==0x18 ? 1 : -1];
typedef char LightmappedVertexSize[sizeof(LMVertex)==0x24 ? 1 : -1];
typedef char PlainVertexSize[sizeof(TLVertex)==0x20 ? 1 : -1];

#ifdef D3D_SDK242
#define LM_UV_SCALE_U g_LightmapUVScale[1]  // SDK 0x49544, see 0x33403
#define LM_UV_SCALE_V g_LightmapUVScale[0]  // SDK 0x49540, see 0x338e8
#else
#define LM_UV_SCALE_U g_TMul[1][0]
#define LM_UV_SCALE_V g_TMul[1][1]
#endif


#include "d3d_transform_vertex.h"

#ifndef D3D_SDK242
#include "lt1_project_vertex.h"

// B2 0x37760: copy position, frame light colour and texture UVs, and compute the lightmap UVs from the surface's
// lightmap vectors relative to the polygon's lightmap origin.
static inline void r_SetupLitLMVertices(WorldPoly_t *pPoly, LMVertex *pOut, SPolyVertex *pSource, long count)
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
        float dx = pSource->m_pPoint->x - pPoly->m_LMVec.x;
        float dy = pSource->m_pPoint->y - pPoly->m_LMVec.y;
        float dz = pSource->m_pPoint->z - pPoly->m_LMVec.z;
        pOut->m_LMU = ((dx * pPoly->m_pSurface->m_LightmapP.x + dy * pPoly->m_pSurface->m_LightmapP.y + dz * pPoly->m_pSurface->m_LightmapP.z) * (1.0f / LM_TEXEL_SIZE) + 0.5f) * LM_UV_SCALE_U;
        pOut->m_LMV = ((dx * pPoly->m_pSurface->m_LightmapQ.x + dy * pPoly->m_pSurface->m_LightmapQ.y + dz * pPoly->m_pSurface->m_LightmapQ.z) * (1.0f / LM_TEXEL_SIZE) + 0.5f) * LM_UV_SCALE_V;
        ++pSource;
        ++pOut;
    }
}

// B2 0x37830: the lightmap UVs only (positions, colour and texture UVs are already in place).
static inline void r_SetupLitLMTCoords(WorldPoly_t *pPoly, LMVertex *pOut, SPolyVertex *pSource, long count)
{
    for (; count > 0; --count)
    {
        DVector *p = pSource->m_pPoint;
        float dx = p->x - pPoly->m_LMVec.x;
        float dy = p->y - pPoly->m_LMVec.y;
        float dz = p->z - pPoly->m_LMVec.z;
        pOut->m_LMU = ((dx * pPoly->m_pSurface->m_LightmapP.x + dy * pPoly->m_pSurface->m_LightmapP.y + dz * pPoly->m_pSurface->m_LightmapP.z) * (1.0f / LM_TEXEL_SIZE) + 0.5f) * LM_UV_SCALE_U;
        pOut->m_LMV = ((dx * pPoly->m_pSurface->m_LightmapQ.x + dy * pPoly->m_pSurface->m_LightmapQ.y + dz * pPoly->m_pSurface->m_LightmapQ.z) * (1.0f / LM_TEXEL_SIZE) + 0.5f) * LM_UV_SCALE_V;
        ++pSource;
        ++pOut;
    }
}

#endif

inline int d3d_ClipLMPolygon(uint32 flags, LMVertex **ppVerts, int *pnVerts);
// The world-poly transform/clip/project helper (lm_dualpass.cpp) on the lightmapped vertex. OURS name.
#include "r_texcoord_policy.h"
inline int r_FullSetupPoly3(LMVertex **ppVertices, int *pnVertices, ViewParams_t *pParams, TCoord_NoTranslate *)
{
    LMVertex *pVert;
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
        r_TransformPoint((TLVertex *)pVert, pParams);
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
inline void r_SetupLitLMVertices(WorldPoly_t *pPoly, LMVertex *pOut, SPolyVertex *pSource, long count, int rebuild)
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
        VEC_SUB(delta,*pSource->m_pPoint,pPoly->m_LMVec);
        pOut->m_LMU = ((delta.x * pPoly->m_pSurface->m_LightmapP.x + delta.y * pPoly->m_pSurface->m_LightmapP.y + delta.z * pPoly->m_pSurface->m_LightmapP.z) * (1.0f / LM_TEXEL_SIZE) + 0.5f) * LM_UV_SCALE_U;
        pOut->m_LMV = ((delta.x * pPoly->m_pSurface->m_LightmapQ.x + delta.y * pPoly->m_pSurface->m_LightmapQ.y + delta.z * pPoly->m_pSurface->m_LightmapQ.z) * (1.0f / LM_TEXEL_SIZE) + 0.5f) * LM_UV_SCALE_V;
        ++pSource;
        ++pOut;
    }
}
#define D3D_CLIPPER_SDK_TEMPLATES
#endif

#ifndef D3D_SDK242
#include "r_full_setup.h"
#else
#include "d3d_clipper.h"
#endif

// The SDK applies the sky plane templates to LMVertex. Retail inlines its world-pass clippers.
inline int d3d_ClipLMPolygon(uint32 flags, LMVertex **ppVerts, int *pnVerts)
{
	LMVertex *pVerts, *pOut;
	int nVerts;
#ifdef D3D_SDK242
	LMVertex *pUnusedNear, *pUnusedLeft, *pUnusedTop, *pUnusedRight, *pUnusedBottom, *pUnusedFar;
#else
	NearZClip nearZ; LeftClip left; TopClip top; RightClip right; BottomClip bottom; FarZClip farZ;
#endif

#ifndef D3D_SDK242
// Uses the same plane order as the TLVertex dispatcher.
	pOut = g_pLMClipVerts;
	pVerts = *ppVerts;
	nVerts = *pnVerts;
#else
	pOut = LMVertex::GetClipVerts();
	pVerts = *ppVerts;
	nVerts = *pnVerts;
#endif

#ifdef D3D_SDK242
	if((flags & (1 << CPLANE_NEAR_INDEX)) && !ClipNear((LMVertex*)&pUnusedNear, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_LEFT_INDEX)) && !ClipLeft((LMVertex*)&pUnusedLeft, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_TOP_INDEX)) && !ClipTop((LMVertex*)&pUnusedTop, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_RIGHT_INDEX)) && !ClipRight((LMVertex*)&pUnusedRight, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_BOTTOM_INDEX)) && !ClipBottom((LMVertex*)&pUnusedBottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_FAR_INDEX)) && !ClipFar((LMVertex*)&pUnusedFar, pVerts, nVerts, pOut))
		return 0;
#else
	if((flags & (1 << CPLANE_NEAR_INDEX)) && !DoClip(nearZ, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_LEFT_INDEX)) && !DoClip(left, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_TOP_INDEX)) && !DoClip(top, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_RIGHT_INDEX)) && !DoClip(right, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_BOTTOM_INDEX)) && !DoClip(bottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_FAR_INDEX)) && !DoClip(farZ, pVerts, nVerts, pOut))
		return 0;
#endif
// OURS: keep this output order for both SDK expansions to match.
	int clippedCount = nVerts;
	*ppVerts = pVerts;
	*pnVerts = clippedCount;
	return 1;
}

#include "d3d_cached_texture.h"

#ifndef D3D_SDK242
#define POLY_USCALE g_TMul[0][0]
#define POLY_VSCALE g_TMul[0][1]
#else
#define POLY_USCALE g_NormalTextureUScale
#define POLY_VSCALE g_NormalTextureVScale
#endif

#ifndef D3D_SDK242
// Adds dynamic light to the diffuse colour. Channels below 128 darken the vertex.
// d3d.ren 2.1 RVA 0x378d0. The polygon's vertex count overrides the argument.
inline void r_LightVerts(WorldPoly_t *pPoly, LMVertex *pVertices, int count)
{
    LightLink *pLink = pPoly->m_pLightLinks;
    for (; pLink; pLink = pLink->m_pNext)
    {
        DynamicLight_t *pLight = (DynamicLight_t *)pLink->m_pLight;
        DPlane *pPlane;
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
        planeDistance = VEC_DOT(lightPos, pPlane->m_Normal) - pPlane->m_Dist;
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

#ifndef D3D_SDK242
// OURS: the first pass needs this extra inline step for the renderer to match.
inline int r_FullSetupPoly(LMVertex **ppVertices, int *pnVertices)
{
    return r_FullSetupPoly3(ppVertices, pnVertices, &g_ViewParams, 0);
}

int r_DrawLMPoly(WorldPoly_t *pPoly)
{
    LMVertex localVertices[64];
    LMVertex *vertices, *pCur;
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
    if(!r_FullSetupPoly(&vertices,&count))
        return 0;

    if(pPoly->m_pLightLinks)
    {
        if(r_SetupLitLightmap(pPoly))
        {
            if(vertices==localVertices)
            {
                r_SetupLitLMTCoords(pPoly,vertices,pPoly->m_Vertices,count);
            }
            else
            {
                // Clipped: rebuild from the source vertices with the new lightmap UVs and clip again.
                vertices=localVertices;
                count=pPoly->m_nVertices;
                r_SetupLitLMVertices(pPoly,localVertices,pPoly->m_Vertices,count);
                if(!r_FullSetupPoly3(&vertices,&count,&g_ViewParams,0))
                    return 0;
            }
        }
        else if(!r_SetLightmap(pPoly))
        {
            r_QueueFlatPoly(pPoly);
            return 0;
        }
    }
    else if(!r_SetLightmap(pPoly))
    {
        r_QueueFlatPoly(pPoly);
        return 0;
    }

    r_SetTexture(pPoly->m_pSurface->m_pTexture,g_NormalTextureStage);
    {
        LMVertex *pVert=vertices;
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
// The SDK dispatcher at 0x32e00 expands both the normal texture and the cached lightmap binds.
#ifndef ASSERT
#define ASSERT(exp)
#endif
#include "struct_bank.h"
#include "d3d_cached_lightmap.h"

static inline int r_DrawLMPoly(WorldPoly_t *pPoly)
{
    LMVertex localVertices[40];  // SDK 0x32e11, inferred extent to the clip arguments
    LMVertex *vertices, *pCur;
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
    if(!r_FullSetupPoly3(&vertices,&count,&g_ViewParams,0))
        return 0;

    if(pPoly->m_pLightLinks)
    {
        if(r_SetupLitLightmap(pPoly))
        {
            if(vertices==localVertices)
            {
                r_SetupLitLMVertices(pPoly,vertices,pPoly->m_Vertices,count,0);
            }
            else
            {
                // Clipped: rebuild from the source vertices with the new lightmap UVs and clip again.
                vertices=localVertices;
                count=pPoly->m_nVertices;
                r_SetupLitLMVertices(pPoly,localVertices,pPoly->m_Vertices,count,1);
                if(!r_FullSetupPoly3(&vertices,&count,&g_ViewParams,0))
                    return 0;
            }
        }
        else if(!r_SetLightmap(pPoly))
        {
            r_QueueFlatPoly(pPoly);
            return 0;
        }
    }
    else if(!r_SetLightmap(pPoly))
    {
        r_QueueFlatPoly(pPoly);
        return 0;
    }

    if(!r_SetTexture(pPoly->m_pSurface->m_pTexture, g_NormalTextureStage))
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

// SDK 24.2a queue dispatcher at 0x32e00. Frees each entry here instead of deferring special batches.
void r_DrawLMPolies()
{
    LMVertex scratch[300];
    TextureQ_t *q, *next;
    PolyQ_t *p, *pn;
    g_pLMClipVerts=scratch;
    for(q=g_LMQHead; q; q=next)
    {
        next=q->m_pNext;
        for(p=q->m_pPolies; p; p=pn)
        {
            pn=p->m_pNext;
            g_ClipMask=p->m_ClipMask;
            r_DrawLMPoly(p->m_pPoly);
            sb_Free(&g_PolyQBank,p);
        }
        q->m_pTexture->m_pQueues[0]=0;
        sb_Free(&g_TextureQBank,q);
    }
    g_LMQHead=0;
}
#endif

#ifndef D3D_SDK242
#define MAT_USCALE g_TMul[0][0]
#define MAT_VSCALE g_TMul[0][1]
// OURS: fullbright base pass at d3d.ren 2.1 RVA 0x3b0a0. FVF 0x1c4, triangle fan.
int r_DrawSPMTFullbrite(WorldPoly_t *pPoly)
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
    if(!r_FullSetupPoly3(&vertices,&count,&g_ViewParams,0))
        return 0;
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,D3DFVF_TLVERTEX,
        (LPVOID)vertices,count,D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
    return 1;
}

// d3d.ren 2.1 RVA 0x3c3f0. Uses world X/Z for panning sky lightmap coordinates.
// The retail build prints the pan values for every polygon.
int r_DrawSPMTPanningSkyPoly(WorldPoly_t *pPoly)
{
    LMVertex localVertices[64];
    LMVertex *vertices, *pCur;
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
        pCur->m_LMU=(position->x+g_SkyPanOffsets[0])*g_SkyPanScale[0];
        pCur->m_LMV=(position->z+g_SkyPanOffsets[1])*g_SkyPanScale[1];
        ++pCur;
        ++source;
    }
    g_pStruct->CPrint("X: %.3f, Y: %.3f, SX: %.7f, SY: %.7f",
        g_SkyPanOffsets[0],g_SkyPanOffsets[1],g_SkyPanScale[0],g_SkyPanScale[1]);
    vertices=localVertices;
    count=pPoly->m_nVertices;
    r_LightVerts(pPoly,vertices,count);
    if(!r_FullSetupPoly3(&vertices,&count,&g_ViewParams,0))
        return 0;

    r_SetTexture(pPoly->m_pSurface->m_pTexture,g_NormalTextureStage);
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
