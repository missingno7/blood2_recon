// RECONSTRUCTED SOURCE -- NOT original Monolith source. LT1 D3D sky-object unit: the sky objects pass and its world
// polygon callee. File, helper and private field names OURS.
// Sky world polygons, d3d.ren 2.1 0x1a440. Sky objects, d3d.ren 2.1 0x1b9c0.
#include "r_slots.h"
#include "d3d_texture_types.h"
#include "r_scene.h"
#include "r_world_geometry.h"
#include "d3d_clip_state.h"
#include "d3d_device.h"
#include "r_console_vars.h"
#include "r_lighting.h"
#include "r_object_queues.h"
#include "r_world.h"
#include "d3d_texture.h"
#include "r_frame.h"
#include "ours_lt1_view_params.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include <stddef.h>

struct SharedTexture;
struct Surface;
#ifdef D3D_SDK242
#include "dlink.h"
#else
#include "dlink.h"
#endif

typedef char SkyPolyVerticesOffset[(offsetof(WorldPoly_t,m_Vertices)==0x44)?1:-1];
typedef char SkyPolyVertexSize[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char SkyViewMatrixOffset[(offsetof(ViewParams,m_mView)==0x11c)?1:-1];
typedef char SkyProjectionOffset[(offsetof(ViewParams,m_fProjXScale)==0x21c)?1:-1];
typedef char SkyViewPositionOffset[(offsetof(ViewParams,m_Pos)==0x3b4)?1:-1];

#ifndef RENDERER_SOFT
extern int g_CV_ShowSkySplits;
#include "d3d_worldpoly_verts.h"

#ifndef D3D_SDK242
// The B2 world passes expand the texture bind inline (the steps of d3d_BindWorldTexture 0xae40 and its make-current
// core 0x8f60: two d3d_LoadTexture calls and the SetTexture calls appear in the body). The image calls the TLVertex
// array constructor 0x50e0 out of line here, which is what ICL's inline budget does once this bind and the
// d3d_ClipPolygon expansion are inlined. Same helpers as d3d_world_cached.cpp (OURS names).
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
#define r_BindSkyTexture(pShared) r_BindCachedTexture(pShared,g_NormalTextureStage)
#else
// OURS SDK normal-stage bind, as in d3d_panning_sky.cpp.
inline int r_BindSkyTexture(SharedTexture *pShared)
{
    RTextureNode *pNode;
    RTexture_t *pTexture;
    if(pShared->m_pRenderData)
    {
        pNode=(RTextureNode *)pShared->m_pRenderData;
        pTexture=&pNode->m_Tex;
        if(g_pBoundTextures[g_NormalTextureStage]==pTexture)
            return 1;
    }
    else
    {
        if(!d3d_LoadTexture(pShared))
            return 0;
        pNode=(RTextureNode *)pShared->m_pRenderData;
        pTexture=&pNode->m_Tex;
    }
    int stage=g_NormalTextureStage;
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
#endif

#include "d3d_gouraud_lights.h"

#include "d3d_clipper.h"

// The camera transform of a clipped vertex (r_TransformFlatClipVertex, d3d_world_lightmap_dualpass.cpp; its kept copy is
// 0x3b010), expanded inline here with the sky view.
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

// The texture unbind of the world passes (d3d_DisableTexture, d3d_drawstate.cpp; B2 keeps unit-local copies, see
// d3d_draw.cpp), expanded inline at both of its sites here.
inline void r_DisableSkyTexture()
{
    if(g_pBoundTextures[g_NormalTextureStage])
    {
        g_pD3DDevice->SetTexture(0, 0);
        g_pBoundTextures[g_NormalTextureStage] = 0;
    }
}

#ifndef D3D_SDK242
// OURS: sky-unit spelling of the shared d3d_clipper.h dispatcher. The original helper name and exact source
// packaging are not recovered. Its plane order, tests and live state are the shared binary-guided implementation;
// the live pointer aliases at the result copies reproduce this unit's native pOut/pVerts/nVerts packet order.
// Applying this spelling globally changes protected copies in other units, so the shared header stays unchanged.
inline int r_ClipSkyPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts)
{
	TLVertex *pVerts, *pOut;
	int nVerts;
	NearZClip nearZ; LeftClip left; TopClip top; RightClip right; BottomClip bottom; FarZClip farZ;

	pOut = g_pClipVerts;
	pVerts = *ppVerts;
	nVerts = *pnVerts;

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

	TLVertex **pVertexResult=&pVerts;
	int *pCountResult=&nVerts;
	*ppVerts = *pVertexResult;
	*pnVerts = *pCountResult;
	return 1;
}

#endif

// B2 0x1a440 (stub) / 0x1a448 (register body): one world polygon of a sky world model. Build the vertices through the
// instance transform with the light-scale-map colours, apply the polygon's dynamic lights, move them into sky view
// space, clip against all six planes, bind (or unbind) the texture, project with the stage-0 UV scale and draw a fan.
// Keep the post-decrement transform loop and guarded projection loop to preserve the native call sequence.
void r_DrawSkyPoly(WorldPoly_t *pPoly, DMatrix *pInstanceTransform)
{
    TLVertex localVertices[40];
    TLVertex *vertices, *pVert;
    SPolyVertex *source;
    Surface *surface;
    int count, i;
    unsigned int n;

    pVert=localVertices;
    d3d_GetPolyVertices(pPoly,&source,&count);
    for(n=count; n>0; --n)
    {
        MatVMul_H(&pVert->m_Vec,pInstanceTransform,source->m_pPoint);
        pVert->rgb.r=g_LightScaleMaps[0][source->m_Color[2]];
        pVert->rgb.g=g_LightScaleMaps[1][source->m_Color[1]];
        pVert->rgb.b=g_LightScaleMaps[2][source->m_Color[0]];
        pVert->rgb.a=g_GlobalAlpha;
        {
            float u=source->m_U, v=source->m_V;
            pVert->tu=u;
            pVert->tv=v;
        }
        ++pVert;
        ++source;
    }
    vertices=localVertices;
    d3d_ApplyGouraudPolyLights(pPoly,vertices,count);

    pVert=vertices;
    i=count;
    while(i--)
    {
        r_TransformFlatClipVertex(pVert,&g_SkyViewParams);
        ++pVert;
    }

    // All six planes (mask 0x3f: near 1, far 2, left 4, top 8, right 0x10, bottom 0x20).
#ifdef D3D_SDK242
    if(!d3d_ClipPolygon(0x3f,&vertices,&count))
#else
    if(!r_ClipSkyPolygon(0x3f,&vertices,&count))
#endif
        return;

    if(g_CV_ShowSkySplits || !pPoly->m_pSurface->m_pTexture)
        r_DisableSkyTexture();
    else if(!r_BindSkyTexture(pPoly->m_pSurface->m_pTexture))
        r_DisableSkyTexture();

    pVert=vertices;
    n=count;
    if(n)
    {
        do
        {
            float reciprocalZ=1.0f/pVert->m_Vec.z;
            pVert->rhw=reciprocalZ;
            pVert->m_Vec.x=(pVert->m_Vec.x*g_SkyViewParams.m_fProjXScale+pVert->m_Vec.z*g_SkyViewParams.m_fProjXOffset)*reciprocalZ;
            pVert->m_Vec.y=(pVert->m_Vec.y*g_SkyViewParams.m_fProjYScale+pVert->m_Vec.z*g_SkyViewParams.m_fProjYOffset)*reciprocalZ;
            pVert->m_Vec.z=(pVert->m_Vec.z*g_SkyViewParams.m_fProjZScale+g_SkyViewParams.m_fProjZOffset)*reciprocalZ;
            {
                float u, v;
                v=pVert->tv;
#ifdef D3D_SDK242
                v*=g_NormalTextureVScale;
                u=pVert->tu*g_NormalTextureUScale;
#else
                v*=g_TextureUVScale[0][1];
                u=pVert->tu*g_TextureUVScale[0][0];
#endif
                pVert->tv=v;
                pVert->tu=u;
            }
            ++pVert;
        } while(--n);
    }
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,D3DFVF_TLVERTEX, vertices,count,D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
}

#endif
struct SpriteInstance_t;
struct PolyGrid_t;
struct OursSkyNode
{
    uint32 flags;
    WorldPoly_t *poly;
    DPlane *plane;
    uint8 unknown0c[0x20];
    OursSkyNode *sides[2];
};
struct OursSkyBsp
{
    uint8 unknown00[0x44];
    OursSkyNode *root;
    uint32 unknown48;
    WorldPoly_t **polies;
    uint32 count;
};
struct OursSkyWorldData { OursSkyBsp *current, *original; };
struct OursSkyObject
{
    uint8 unknown00[0x28];
    uint32 flags;
    uint32 unknown2c;
    uint8 color[4];
    uint8 unknown34[0x3a];
    signed char type;
    uint8 unknown6f[0xb9];
    OursSkyWorldData *world;
    DMatrix transform;
};
typedef char OursAssert_SkySides[(offsetof(OursSkyNode,sides)==0x2c)?1:-1];
typedef char OursAssert_SkyType[(offsetof(OursSkyObject,type)==0x6e)?1:-1];
typedef char OursAssert_SkyWorld[(offsetof(OursSkyObject,world)==0x128)?1:-1];
// Runtime console names and float links measured from the RConVar table.
extern float g_CV_SkyFogNearZ; // B2 +52bd0
extern float g_CV_SkyFogFarZ;  // B2 +52bcc

// Surface flags (the spelling of clientde_impl.cpp / d3d_objectqueues.cpp): invisible, and the flag that makes a world
// model translucent. Object types and FLAG_VISIBLE are basetypes_de.h's.
#define SURF_TRANSLUCENT	(1<<3)

// OURS name: back-to-front walk of a sky world model's BSP (an explicit node stack of 500 entries; leaves carry flag
// bits 3), drawing the front-facing visible polygons through the instance transform. Expanded inline in
// r_DrawSkyObjects; the poly call sits in this clone, which is why r_DrawSkyPoly compiles before its caller
// (measured ICL rule: a callee called from a loop of the caller itself compiles after it).
inline void r_DrawSkyWorldModel(OursSkyObject *pObject)
{
    OursSkyBsp *pBsp;
    OursSkyNode *stack[500], **pStack;
    OursSkyNode *pNode;
    int side;

#ifdef RENDERER_SOFT
    pBsp = pObject->world->current;
#else
    pBsp = pObject->world->original;
#endif
    if(pBsp->count > 0)
    {
        pStack = stack;
        pNode = pBsp->root;
        for(;;)
        {
#ifdef RENDERER_SOFT
            if(pNode->flags & 3)
#else
            while(pNode->flags & 3)
#endif
            {
                if(pStack == stack)
                    return;
                pNode = *--pStack;
#ifdef RENDERER_SOFT
                continue;
#endif
            }

            if(pNode->plane->m_Normal.Dot(g_SkyViewParams.m_Pos) - pNode->plane->m_Dist > 0.0f)
            {
                side = 1;
#ifndef RENDERER_SOFT
                if(!(pNode->poly->m_pSurface->m_Flags & SURF_INVISIBLE))
                    r_DrawSkyPoly(pNode->poly, &pObject->transform);
#endif
            }
            else
            {
                side = 0;
            }

#ifdef RENDERER_SOFT
            // The software walk visits the other side first and emits no polygons.
            *pStack++ = pNode->sides[!side];
            pNode = pNode->sides[side];
#else
            *pStack++ = pNode->sides[side];
            pNode = pNode->sides[!side];
#endif
        }
    }
}

#ifdef RENDERER_SOFT
struct FrameRenderContext;
extern FrameRenderContext *g_pContext;
extern SharedTexture *g_pSoftSkyTextures[6];
#include "../software/soft_raster.h"
#include "../software/soft_scanline.h"

int d3d_SetTexture(SharedTexture *, int, int);
struct SkyContext
{
    uint8 unknown00[0x10];
#ifdef SOFT_SDK242
    int ours_PositionPending; // SDK context, same extra word as soft_device.cpp
#endif
    WorldPoly_t *faces[6];
    Surface surfaces[6];
    LightmapPlane planes[6];
};

// The axis pairs at soft.ren 37ab0 are Shogo's g_Other.
int g_Other[3][2] = { {1,2}, {0,2}, {1,0} };

static inline void r_SetVec(DVector *point, int axis, DVector *center,
                                float dist, float x, float y)
{
    float *out=(float *)point;
    float *pos=(float *)center;
    out[axis]=pos[axis]+dist;
    out[g_Other[axis][0]]=pos[g_Other[axis][0]]+x;
    out[g_Other[axis][1]]=pos[g_Other[axis][1]]+y;
}

void r_DrawSoftSkyBox()
{
    DVector center;
    // Mac 0x14754..0x14790 constructs center, stores the six winding
    // flags in face order, then copies the three view coordinates.
    int forward[6];
    forward[0]=1;
    forward[1]=0;
    forward[2]=0;
    forward[3]=1;
    forward[4]=0;
    forward[5]=1;
    const float ours_Size=50.0f;
    SkyContext *context=(SkyContext *)g_pContext;
    VEC_COPY(center, g_SkyViewParams.m_Pos);
    for(int i=0; i<6; i++)
    {
        float sign=(i&1) ? -1.0f : 1.0f;
        int axis=i>>1;
        if(!g_pSoftSkyTextures[i] || !d3d_SetTexture(g_pSoftSkyTextures[i],0,0)) continue;
        context->surfaces[i].m_pTexture=g_pSoftSkyTextures[i];
        context->planes[i].m_Distance=center.x-ours_Size*sign;
        SPolyVertex *v=context->faces[i]->m_Vertices;
        float dist=-ours_Size*sign;
        if(forward[i])
        {
            r_SetVec(v[0].m_pPoint,axis,&center,dist, ours_Size, ours_Size);
            r_SetVec(v[1].m_pPoint,axis,&center,dist,-ours_Size, ours_Size);
            r_SetVec(v[2].m_pPoint,axis,&center,dist,-ours_Size,-ours_Size);
            r_SetVec(v[3].m_pPoint,axis,&center,dist, ours_Size,-ours_Size);
        }
        else
        {
            r_SetVec(v[3].m_pPoint,axis,&center,dist, ours_Size, ours_Size);
            r_SetVec(v[2].m_pPoint,axis,&center,dist,-ours_Size, ours_Size);
            r_SetVec(v[1].m_pPoint,axis,&center,dist,-ours_Size,-ours_Size);
            r_SetVec(v[0].m_pPoint,axis,&center,dist, ours_Size,-ours_Size);
        }
        float w=(float)g_pCurTexture->m_pTexture->m_Mips[0].m_Width;
        float h=(float)g_pCurTexture->m_pTexture->m_Mips[0].m_Height;
        v[0].m_U=w; v[0].m_V=0.0f;
        v[1].m_U=w; v[1].m_V=h;
        v[2].m_U=0.0f; v[2].m_V=h;
        v[3].m_U=0.0f; v[3].m_V=0.0f;
        if(i==3)
        {
            v[3].m_U=w; v[3].m_V=0.0f;
            v[0].m_U=w; v[0].m_V=h;
            v[1].m_U=0.0f; v[1].m_V=h;
            v[2].m_U=0.0f; v[2].m_V=0.0f;
        }
        g_pEdgeTable->AddPolygon(context->faces[i],&g_SkyViewParams,0);
    }
}


// Soft 1da90. Prefer the sky box if all six faces are available in
// the context and at least one sky texture has been supplied.
static inline int r_ShouldDrawSoftSkyBox()
{
    if(!g_pContext) return 0;
    int missing=0;
    for(int i=0; i<6; i++)
    {
        if(!((SkyContext *)g_pContext)->faces[i]) return 0;
        if(!g_pSoftSkyTextures[i]) ++missing;
    }
    if(missing==6) return 0;
    return 1;
}

void r_DrawSkyObjects()
{
    if(r_ShouldDrawSoftSkyBox())
        r_DrawSoftSkyBox();
    else
    {
        for(int i=g_pSceneDesc->m_nSkyObjects-1; i>=0; --i)
        {
            OursSkyObject *object=(OursSkyObject *)g_pSceneDesc->m_pSkyObjects[i];
            if((object->flags & FLAG_VISIBLE) && object->type==OT_WORLDMODEL)
                r_DrawSkyWorldModel(object);
        }
    }
}
#else
// OURS name: a sky world model is drawn translucent when its first polygon's surface is.
inline int r_IsSkyWorldModelTranslucent(OursSkyBsp *pBsp)
{
    if(pBsp->count > 0)
        return (pBsp->polies[0]->m_pSurface->m_Flags & SURF_TRANSLUCENT) != 0;
    return 0;
}

// B2 0x1b9c0: the sky objects in SceneDesc_t order with the sky fog range, no Z and stage 1 disabled.
void r_DrawSkyObjects()
{
#ifndef D3D_SDK242
    DWORD oldColorOp;
    int i, translucent = 0;
#else
    int i;
    uint8 translucent = 0; // OURS: SDK 24.2a stores this local as a byte.
#endif
    OursSkyObject *pObject;

    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, FALSE);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLESTART, *(DWORD *)&g_CV_SkyFogNearZ);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLEEND, *(DWORD *)&g_CV_SkyFogFarZ);
#ifndef D3D_SDK242
    g_pD3DDevice->GetTextureStageState(1, D3DTSS_COLOROP, &oldColorOp);
    g_pD3DDevice->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
#endif

    for(i=0; i < g_pSceneDesc->m_nSkyObjects; i++)
    {
        pObject = (OursSkyObject *)g_pSceneDesc->m_pSkyObjects[i];
        if(!(pObject->flags & FLAG_VISIBLE))
            continue;

        if(pObject->type == OT_WORLDMODEL)
        {
            if(r_IsSkyWorldModelTranslucent(pObject->world->current))
            {
                if(!translucent)
                {
                    d3d_SetTranslucentObjectStates();
                    translucent = 1;
                }
            }
            else
            {
                if(translucent)
                {
                    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
                    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE);
                    d3d_UnsetTranslucentObjectStates(0);
                    translucent = 0;
                }
            }

            r_DrawSkyWorldModel(pObject);
        }
        else if(pObject->type == OT_POLYGRID)
        {
            if(pObject->color[3] != 255)
            {
                if(!translucent)
                {
                    d3d_SetTranslucentObjectStates();
                    translucent = 1;
                }
            }
            else
            {
                if(translucent)
                {
                    d3d_UnsetTranslucentObjectStates(0);
                    translucent = 0;
                }
            }
            r_DrawPolyGrid((PolyGrid_t *)pObject, &g_SkyViewParams, 1);
        }
        else if(pObject->type == OT_SPRITE)
        {
            if(!translucent)
            {
                d3d_SetTranslucentObjectStates();
                translucent = 1;
            }
            r_DrawSprite(&g_SkyViewParams, (SpriteInstance_t *)pObject);
        }
    }

    if(translucent)
        d3d_UnsetTranslucentObjectStates(0);

    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, g_bZBufferEnable);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLESTART, *(DWORD *)&g_CV_FogNearZ);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLEEND, *(DWORD *)&g_CV_FogFarZ);
#ifndef D3D_SDK242
    g_pD3DDevice->SetTextureStageState(1, D3DTSS_COLOROP, oldColorOp);
#endif
}

#endif
