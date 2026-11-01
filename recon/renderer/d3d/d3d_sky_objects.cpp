// RECONSTRUCTED SOURCE -- NOT original Monolith source. LT1 D3D sky-object unit: the sky objects pass and its world
// polygon callee. File, helper and private field names OURS.
//
// Unit (d3d.ren 2.1, one ICL 3.0 -O1 -Qip object, recovered 2026-10-13; formerly d3d_sky_objects.cpp and
// d3d_sky_world.cpp): code 0x1a440..0x1bce6 = ours_DrawSkyWorldPoly (stub 0x1a440, register body 0x1a448; -Qip gives
// it register arguments because its one caller is in this unit), the MatVMul_H copy 0x1b940 and ours_DrawSkyObjects
// 0x1b9c0. The SDK 24.2a image has the same pair (stub 0x19cf0, objects 0x1a4f0).
// Evidence for the organization (all measured on the image and on ICL traces):
//  - Compile order poly, MatVMul_H, objects: ICL compiles a callee called from a loop of its caller after the caller,
//    but before it when the loop is inside an inlined helper (r_DrawSkyWorldModel below); MatVMul_H, refused in the
//    poly's vertex loop, compiles right after the poly.
//  - .data1 0x10057de0..0x10057e2f in compile order: the d3d_ApplyGouraudPolyLights copy's packet (an external inline
//    function refused at the poly's call site, compiled at its definition and discarded at link), the six clipper
//    copies (d3d_clipper.h), the poly (0.0 of the inlined clippers, 1.0 of the projection), MatVMul_H (1.0) and the
//    objects pass (0.0). Native has four more bytes between the clipper packets and the poly than this source
//    (unexplained; the routines linked from this unit bind at one base either way).
// Status: ours_DrawSkyObjects is reconstructed from the B2 body (instruction-equal in scratch); ours_DrawSkyWorldPoly
// B2 has a byte-equal scratch candidate (see there); the SDK branches are the earlier written-unproven forms.
#include "r_slots.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include <stddef.h>

struct SharedTexture;
struct SPolyVertex
{
    DVector *m_pPos;
    float U, V, LMU, LMV;
    uint8 BGRA[4];
};
struct Surface;
struct WorldPoly
{
    uint32 m_Unknown00[4];
    Surface *m_pSurface;                // +0x10
    uint32 m_Unknown14[11];
    WORD m_nVertices;
    WORD m_nExtraVertices;
    SPolyVertex m_Vertices[1];
};
struct Surface
{
    uint8 m_Unknown00[0x48];
    SharedTexture *m_pTexture;          // +0x48
    void *m_pPlane;                     // +0x4c
    uint32 m_Flags;                     // +0x50
};
struct FramePackedColor { uint8 b, g, r, a; };
#ifdef D3D_SDK242
struct RTexture { float m_UScale, m_VScale; };
#else
#include "dlink.h"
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
#endif
struct ViewParams
{
    uint8 m_Unknown00[0x11c];
    DMatrix m_View;
    uint8 m_Unknown15c[0xc0];
    float m_Projection[6];
    uint8 m_Unknown234[0x180];
    DVector m_Pos;
};

typedef char SkyPolyVerticesOffset[(offsetof(WorldPoly,m_Vertices)==0x44)?1:-1];
typedef char SkyPolyVertexSize[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char SkyViewMatrixOffset[(offsetof(ViewParams,m_View)==0x11c)?1:-1];
typedef char SkyProjectionOffset[(offsetof(ViewParams,m_Projection)==0x21c)?1:-1];
typedef char SkyViewPositionOffset[(offsetof(ViewParams,m_Pos)==0x3b4)?1:-1];

extern float g_NearZ, g_FarZ;
extern int g_nClipTests;
extern TLVertex *g_pClipVerts;
extern int g_CV_ShowSkySplits;
extern int g_NormalTextureStage;
extern RTexture *g_pBoundTextures[2];
extern LPDIRECT3DDEVICE3 g_pD3DDevice;
extern uint8 g_LightScaleMaps[3][256];
extern uint8 g_FrameByte_52a14;
extern ViewParams g_SkyViewParams;
#ifndef D3D_SDK242
// Shared external inline functions (OURS header names; see the headers for the evidence). Their copies compile here in
// definition order and are discarded at link: the image keeps the panning-sky unit's copies (0x8f20, 0x9000).
#include "d3d_worldpoly_verts.h"
#else
extern void d3d_GetPolyVertices(WorldPoly *, SPolyVertex **, int *);
extern void d3d_ApplyGouraudPolyLights(WorldPoly *, TLVertex *, int);
#endif
#ifdef D3D_SDK242
extern float g_NormalTextureUScale; // SDK +4954c, normal-stage U
extern float g_NormalTextureVScale; // SDK +49548, normal-stage V
#else
extern float g_TextureUVScale[2][2];
#endif

#ifndef D3D_SDK242
// The B2 world passes expand the texture bind inline (the steps of d3d_BindWorldTexture 0xae40 and its make-current
// core 0x8f60: two d3d_LoadTexture calls and the SetTexture calls appear in the body). The image calls the TLVertex
// array constructor 0x50e0 out of line here, which is what ICL's inline budget does once this bind and the
// d3d_ClipPolygon expansion are inlined. Same helpers as d3d_world_cached.cpp (OURS names).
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
inline int r_BindCachedTexture(SharedTexture *pShared, int stage)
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
#define r_BindSkyTexture(pShared, stage)	r_BindCachedTexture(pShared, stage)
#else
extern int d3d_BindWorldTexture(SharedTexture *, int);
#define r_BindSkyTexture(pShared, stage)	d3d_BindWorldTexture(pShared, stage)
#endif

#ifndef D3D_SDK242
#include "d3d_gouraud_lights.h"
#endif

#include "d3d_clipper.h"

#ifndef D3D_SDK242
// The camera transform of a clipped vertex (r_TransformFlatClipVertex, d3d_world_lightmap_dualpass.cpp; its kept copy is
// 0x3b010), expanded inline here with the sky view.
inline void r_TransformFlatClipVertex(TLVertex *pVert, ViewParams *pParams)
{
    DMatrix *pMat = &pParams->m_View;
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

// OURS: sky-unit spelling of the shared d3d_clipper.h dispatcher. The original helper name and exact source
// packaging are not recovered. Its plane order, tests and live state are the shared binary-guided implementation;
// the live pointer aliases at the result copies reproduce this unit's native pOut/pVerts/nVerts packet order.
// Applying this spelling globally changes protected copies in other units, so the shared header stays unchanged.
inline int r_ClipSkyPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts)
{
	TLVertex *pVerts, *pOut;
	int nVerts;
	#ifdef D3D_SDK242
	TLVertex *pUnusedNear, *pUnusedLeft, *pUnusedTop, *pUnusedRight, *pUnusedBottom, *pUnusedFar;
#else
	NearZClip nearZ; LeftClip left; TopClip top; RightClip right; BottomClip bottom; FarZClip farZ;
#endif

	pOut = g_pClipVerts;
	pVerts = *ppVerts;
	nVerts = *pnVerts;

#ifdef D3D_SDK242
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
	TLVertex **pVertexResult=&pVerts;
	int *pCountResult=&nVerts;
	*ppVerts = *pVertexResult;
	*pnVerts = *pCountResult;
	return 1;
}

// B2 0x1a440 (stub) / 0x1a448 (register body): one world polygon of a sky world model. Build the vertices through the
// instance transform with the light-scale-map colours, apply the polygon's dynamic lights, move them into sky view
// space, clip against all six planes, bind (or unbind) the texture, project with the stage-0 UV scale and draw a fan.
// OURS source-form refinement: full 5,376-byte stub-plus-body comparison is byte-equal in scratch. The transform
// loop's post-decrement test restores the count-load/stack-cleanup schedule; guarded do/while projection restores
// the native count register and zero test. Strict target/data/call binding proof belongs to the renderer search.
void ours_DrawSkyWorldPoly(WorldPoly *pPoly, DMatrix *pInstanceTransform)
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
        MatVMul_H(&pVert->m_Vec,pInstanceTransform,source->m_pPos);
        pVert->rgb.r=g_LightScaleMaps[0][source->BGRA[2]];
        pVert->rgb.g=g_LightScaleMaps[1][source->BGRA[1]];
        pVert->rgb.b=g_LightScaleMaps[2][source->BGRA[0]];
        pVert->rgb.a=g_FrameByte_52a14;
        {
            float u=source->U, v=source->V;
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
    if(!r_ClipSkyPolygon(0x3f,&vertices,&count))
        return;

    if(g_CV_ShowSkySplits || !pPoly->m_pSurface->m_pTexture)
        r_DisableSkyTexture();
    else if(!r_BindCachedTexture(pPoly->m_pSurface->m_pTexture,g_NormalTextureStage))
        r_DisableSkyTexture();

    pVert=vertices;
    n=count;
    if(n)
    {
        do
        {
            float reciprocalZ=1.0f/pVert->m_Vec.z;
            pVert->rhw=reciprocalZ;
            pVert->m_Vec.x=(pVert->m_Vec.x*g_SkyViewParams.m_Projection[0]+pVert->m_Vec.z*g_SkyViewParams.m_Projection[1])*reciprocalZ;
            pVert->m_Vec.y=(pVert->m_Vec.y*g_SkyViewParams.m_Projection[2]+pVert->m_Vec.z*g_SkyViewParams.m_Projection[3])*reciprocalZ;
            pVert->m_Vec.z=(pVert->m_Vec.z*g_SkyViewParams.m_Projection[4]+g_SkyViewParams.m_Projection[5])*reciprocalZ;
            {
                float u, v;
                v=pVert->tv;
                v*=g_TextureUVScale[0][1];
                u=pVert->tu*g_TextureUVScale[0][0];
                pVert->tv=v;
                pVert->tu=u;
            }
            ++pVert;
        } while(--n);
    }
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,(LPVOID)vertices,count,(DWORD)0x1c);
}
#else
// SDK 24.2a (stub 0x19cf0, body 0x19cf8): the earlier written-unproven form.
void ours_DrawSkyWorldPoly(WorldPoly *pPoly, DMatrix *pInstanceTransform)
{
    TLVertex localVertices[40];
    TLVertex *vertices=localVertices;
    SPolyVertex *source;
    Surface *surface;
    int textureBound=0;
    int count, i;
    int stage=g_NormalTextureStage;
    float textureUScale, textureVScale;

    d3d_GetPolyVertices(pPoly,&source,&count);
    for(i=0;i<count;++i,++source,++vertices)
    {
        MatVMul_H(&vertices->m_Vec,pInstanceTransform,source->m_pPos);
        vertices->rgb.b=g_LightScaleMaps[2][source->BGRA[0]];
        vertices->rgb.g=g_LightScaleMaps[1][source->BGRA[1]];
        vertices->rgb.r=g_LightScaleMaps[0][source->BGRA[2]];
        vertices->rgb.a=g_FrameByte_52a14;
        vertices->tu=source->U;
        vertices->tv=source->V;
    }

    vertices=localVertices;
    d3d_ApplyGouraudPolyLights(pPoly,vertices,count);

    for(i=0;i<count;++i)
    {
        DVector transformed;
        MatVMul(&transformed,&g_SkyViewParams.m_View,&vertices[i].m_Vec);
        vertices[i].m_Vec=transformed;
    }

    // Native takes the common epilogue before its first clip-test increment for an empty stream.
    if(count==0) return;

    // All six planes (mask 0x3f: near 1, far 2, left 4, top 8, right 0x10, bottom 0x20), always clipped.
    if(!d3d_ClipPolygon(0x3f,&vertices,&count)) return;

    surface=*(Surface **)((uint8 *)pPoly+0x10);
    if(!g_CV_ShowSkySplits && surface->m_pTexture)
        textureBound=r_BindSkyTexture(surface->m_pTexture,stage);

    if(!textureBound && g_pBoundTextures[stage])
    {
        g_pD3DDevice->SetTexture(stage,0);
        g_pBoundTextures[stage]=0;
    }

    // SDK reads separate normal-stage scales after either bind path.
    // Native stores node+18 U to4954c and node+1c V to49548.
    textureUScale=g_NormalTextureUScale;
    textureVScale=g_NormalTextureVScale;

    for(i=0;i<count;++i)
    {
        float x=vertices[i].m_Vec.x;
        float y=vertices[i].m_Vec.y;
        float z=vertices[i].m_Vec.z;
        float reciprocalZ=1.0f/z;
        vertices[i].rhw=reciprocalZ;
        vertices[i].m_Vec.x=(x*g_SkyViewParams.m_Projection[0]+z*g_SkyViewParams.m_Projection[1])*reciprocalZ;
        vertices[i].m_Vec.y=(y*g_SkyViewParams.m_Projection[2]+z*g_SkyViewParams.m_Projection[3])*reciprocalZ;
        vertices[i].m_Vec.z=(z*g_SkyViewParams.m_Projection[4]+g_SkyViewParams.m_Projection[5])*reciprocalZ;
        vertices[i].tu*=textureUScale;
        vertices[i].tv*=textureVScale;
    }

    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
        (LPVOID)vertices,count,(DWORD)0x1c);
}
#endif

struct SpriteInstance;
struct SpriteViewParams;
struct PolyGrid_t;
struct OursSkyNode
{
    uint32 flags;
    WorldPoly *poly;
    DPlane *plane;
    uint8 unknown0c[0x20];
    OursSkyNode *sides[2];
};
struct OursSkyBsp
{
    uint8 unknown00[0x44];
    OursSkyNode *root;
    uint32 unknown48;
    WorldPoly **polies;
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
struct LMSceneDesc
{
    uint8 unknown00[0xa0];
    OursSkyObject **skyObjects;
    int skyObjectCount;
};
typedef char OursAssert_SkySides[(offsetof(OursSkyNode,sides)==0x2c)?1:-1];
typedef char OursAssert_SkyType[(offsetof(OursSkyObject,type)==0x6e)?1:-1];
typedef char OursAssert_SkyWorld[(offsetof(OursSkyObject,world)==0x128)?1:-1];
extern LMSceneDesc *g_pSceneDesc;
extern int g_bZBufferEnable;
// Runtime console names and float links measured from the RConVar table.
extern float g_CV_SkyFogNearZ; // B2 +52bd0
extern float g_CV_SkyFogFarZ;  // B2 +52bcc
extern float g_CV_FogNearZ;    // B2 +52bd4
extern float g_CV_FogFarZ;     // B2 +4e130
extern void d3d_SetTranslucentObjectStates();
extern void d3d_UnsetTranslucentObjectStates(int);
extern void r_DrawSprite(SpriteViewParams *,SpriteInstance *);
extern void r_DrawPolyGrid(PolyGrid_t *,ViewParams *,int);

// Surface flags (the spelling of clientde_impl.cpp / d3d_objectqueues.cpp): invisible, and the flag that makes a world
// model translucent. Object types and FLAG_VISIBLE are basetypes_de.h's.
#define SURF_INVISIBLE		(1<<2)
#define SURF_TRANSLUCENT	(1<<3)

// OURS name: back-to-front walk of a sky world model's BSP (an explicit node stack of 500 entries; leaves carry flag
// bits 3), drawing the front-facing visible polygons through the instance transform. Expanded inline in
// ours_DrawSkyObjects; the poly call sits in this clone, which is why ours_DrawSkyWorldPoly compiles before its caller
// (measured ICL rule: a callee called from a loop of the caller itself compiles after it).
inline void r_DrawSkyWorldModel(OursSkyObject *pObject)
{
    OursSkyBsp *pBsp;
    OursSkyNode *stack[500], **pStack;
    OursSkyNode *pNode;
    int side;

    pBsp = pObject->world->original;
    if(pBsp->count > 0)
    {
        pStack = stack;
        pNode = pBsp->root;
        for(;;)
        {
            while(pNode->flags & 3)
            {
                if(pStack == stack)
                    return;
                pNode = *--pStack;
            }

            if(pNode->plane->m_Normal.Dot(g_SkyViewParams.m_Pos) - pNode->plane->m_Dist > 0.0f)
            {
                side = 1;
                if(!(pNode->poly->m_pSurface->m_Flags & SURF_INVISIBLE))
                    ours_DrawSkyWorldPoly(pNode->poly, &pObject->transform);
            }
            else
            {
                side = 0;
            }

            *pStack++ = pNode->sides[side];
            pNode = pNode->sides[!side];
        }
    }
}

// OURS name: a sky world model is drawn translucent when its first polygon's surface is.
inline int r_IsSkyWorldModelTranslucent(OursSkyBsp *pBsp)
{
    if(pBsp->count > 0)
        return (pBsp->polies[0]->m_pSurface->m_Flags & SURF_TRANSLUCENT) != 0;
    return 0;
}

// B2 0x1b9c0: the sky objects in SceneDesc order with the sky fog range, no Z and stage 1 disabled.
void ours_DrawSkyObjects()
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

    for(i=0; i < g_pSceneDesc->skyObjectCount; i++)
    {
        pObject = g_pSceneDesc->skyObjects[i];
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
            r_DrawSprite((SpriteViewParams *)&g_SkyViewParams, (SpriteInstance *)pObject);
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
