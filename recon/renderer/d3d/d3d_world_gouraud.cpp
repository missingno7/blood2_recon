// Recovered ordinary source proposal for Blood II 2.1 d3d.ren RVA 0x22ae4 (5,617 bytes).
// Function and field labels are OURS. The SDK stack entry is 0x21470 and the register entry is 0x21474.
// Caller evidence: r_DrawGouraudPolies dequeues a WorldPoly and installs that item's clip mask.
#include "r_slots.h"
#include "ours_lt1_view_params.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include <math.h>
#include <stddef.h>
#include <string.h>
#define ASSERT(exp)
#include "struct_bank.h"

struct SharedTexture;
struct WorldPoly;
struct SPolyVertex
{
    DVector *m_pPos;
    float U, V, LMU, LMV;
    uint8 BGRA[4];
};
struct WorldPoly
{
    uint8 m_Unknown00[0x40];
    WORD m_nVertices;
    WORD m_nExtraVertices;
    SPolyVertex m_Vertices[1];
};
struct Surface
{
    uint8 m_Unknown00[0x48];
    SharedTexture *m_pTexture;
};
struct FramePackedColor { uint8 b, g, r, a; };
struct RTexture
{
    float m_UScale, m_VScale;
    LPDIRECT3DTEXTURE2 m_pD3DTexture;
    IDirectDrawSurface4 *m_pSurface;
    uint32 m_MemoryBytes;
    WORD m_FrameCode;
    void *m_pData;
#ifndef D3D_SDK242
    DLink m_Link;
    WORD m_Width, m_Height;
    SharedTexture *m_pSharedTexture;
    uint8 m_bFullbrite, m_Stage;
    WORD m_b8Bit;
    uint32 m_Flags;
    RTexture *m_pNext;
#endif
};
#ifdef D3D_SDK242
struct RTextureNode
{
    DLink m_Link;
    WORD m_Width, m_Height;
    SharedTexture *m_pSharedTexture;
    WORD m_bFullbrite, m_b8Bit;
    RTexture m_Texture;
};
struct SharedTexture { uint32 m_Unknown00; void *m_pEngineData; RTextureNode *m_pRenderData; };
#endif

typedef char WorldPolyVertexSize[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char WorldPolyVertexOffset[(offsetof(WorldPoly,m_Vertices)==0x44)?1:-1];
typedef char GouraudTLVertexSize[(sizeof(TLVertex)==0x20)?1:-1];

extern uint32 g_ClipMask;
extern int g_nClipTests;
extern int g_nLightTests;
extern int g_nWorldPoliesDrawn;
extern int g_NormalTextureStage;
extern RTexture *g_pBoundTextures[2];
extern int g_bGouraudFullbrites;
extern int g_CV_FogEnable;
extern float g_NearZ, g_FarZ;
extern TLVertex *g_pClipVerts;
extern LPDIRECT3DDEVICE3 g_pD3DDevice;
extern uint8 g_LightScaleMaps[3][256];
extern FramePackedColor g_FrameLightColorPacked;
extern uint8 g_FrameByte_52a14;
#ifndef D3D_SDK242
extern float g_TextureUVScale[2][2];
struct SharedTexture { uint32 m_Unknown00; void *m_pEngineData; RTexture *m_pRenderData; };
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
#define r_BindGouraudTexture(pShared, stage)	r_BindCachedTexture(pShared, stage)
#else
extern float g_NormalTextureUScale, g_NormalTextureVScale;
// OURS SDK normal-stage bind, as in d3d_panning_sky.cpp.
extern RTextureNode *d3d_LoadTexture(SharedTexture *);
extern WORD g_CurFrameCode;
extern DLink g_Textures;
extern int g_nTextureChanges;
extern RenderStruct *g_pStruct;
inline int r_BindGouraudTextureSDK(SharedTexture *pShared)
{
    RTextureNode *pNode;
    RTexture *pTexture;
    if(pShared->m_pRenderData)
    {
        pNode=(RTextureNode *)pShared->m_pRenderData;
        pTexture=&pNode->m_Texture;
        if(g_pBoundTextures[g_NormalTextureStage]==pTexture)
            return 1;
    }
    else
    {
        if(!d3d_LoadTexture(pShared))
            return 0;
        pNode=(RTextureNode *)pShared->m_pRenderData;
        pTexture=&pNode->m_Texture;
    }
    int stage=g_NormalTextureStage;
    g_pBoundTextures[stage]=pTexture;
    if(pNode->m_Texture.m_FrameCode!=g_CurFrameCode)
    {
        dl_Remove(&pNode->m_Link);
        dl_Insert(g_Textures.m_pPrev,&pNode->m_Link);
        g_pStruct->m_Unknown40[0]+=pNode->m_Texture.m_MemoryBytes;
        pNode->m_Texture.m_FrameCode=g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(stage,pNode->m_Texture.m_pD3DTexture);
    g_NormalTextureUScale=pNode->m_Texture.m_UScale;
    g_NormalTextureVScale=pNode->m_Texture.m_VScale;
    ++g_nTextureChanges;
    return 1;
}
#define r_BindGouraudTexture(pShared, stage) r_BindGouraudTextureSDK(pShared)
#endif
extern void r_ReallyDrawFlatPoly(WorldPoly *);
#ifdef D3D_SDK242
#include "d3d_worldpoly_verts.h"
#include "d3d_gouraud_lights.h"
// Same camera and projection helpers as d3d_world_lightmap_dualpass.cpp.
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

inline void ProjectVertexToScreen(TLVertex *pVert, ViewParams *pParams)
{
    float reciprocalZ = 1.0f / pVert->m_Vec.z;
    pVert->rhw = reciprocalZ;
    pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_fProjXScale + pVert->m_Vec.z * pParams->m_fProjXOffset) * reciprocalZ;
    pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_fProjYScale + pVert->m_Vec.z * pParams->m_fProjYOffset) * reciprocalZ;
    pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_fProjZScale + pParams->m_fProjZOffset) * reciprocalZ;
}
#else
extern void d3d_GetPolyVertices(WorldPoly *, SPolyVertex **, int *);
// OURS: descriptive declaration of the distinct 32-byte Gouraud-light helper at B2 RVA 0x9000.
extern void d3d_ApplyGouraudPolyLights(WorldPoly *, TLVertex *, int);
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
#endif
// The world-poly transform/clip/project helper of the dual-pass unit (d3d_world_lightmap_dualpass.cpp), inlined here.
#ifdef D3D_SDK242
static inline int ours_ClipGouraudPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);
#else
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);
#endif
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

#ifdef D3D_SDK242
    if(!ours_ClipGouraudPolygon(g_ClipMask, ppVertices, pnVertices))
#else
    if(!d3d_ClipPolygon(g_ClipMask, ppVertices, pnVertices))
#endif
        return 0;

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        ProjectVertexToScreen(pVert, pParams);
        ++pVert;
    }
    return 1;
}

#include "d3d_clipper.h"	// OURS: shared frustum clippers and d3d_ClipPolygon dispatcher (see the header)
#ifdef D3D_SDK242
// OURS adaptation of the SDK dispatcher in d3d_clipper.h, as in d3d_panning_sky.cpp.
// Keep both results before updating the caller. The count is read first in this spelling.
static inline int ours_ClipGouraudPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts)
{
	TLVertex *pVerts, *pOut;
	int nVerts;
	TLVertex *pUnusedNear, *pUnusedLeft, *pUnusedTop, *pUnusedRight, *pUnusedBottom, *pUnusedFar;

	pOut = g_pClipVerts;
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

	int count = nVerts;
	TLVertex *result = pVerts;
	*ppVerts = result;
	*pnVerts = count;
	return 1;
}
#endif

// OURS role label: render one queued, vertex-lit world polygon with its normal texture.
void r_DrawTexturedGouraudWorldPoly(WorldPoly *pPoly)
{
    TLVertex localVertices[40]; // Target's no-op array construction count is 0x28.
    TLVertex *vertices, *out;
    SPolyVertex *source;
    int count, i;
    uint32 remaining;
    Surface *surface;

    out=localVertices;
    d3d_GetPolyVertices(pPoly,&source,&count);
    for(remaining=count;remaining>0;--remaining)
    {
        DVector *position=source->m_pPos;
        float u, v;

        VEC_COPY(out->m_Vec,*position);
        out->rgb.r=g_LightScaleMaps[0][source->BGRA[2]];
        out->rgb.g=g_LightScaleMaps[1][source->BGRA[1]];
        out->rgb.b=g_LightScaleMaps[2][source->BGRA[0]];
        out->rgb.a=g_FrameByte_52a14;
        u=source->U;
        v=source->V;
        out->tu=u;
        out->tv=v;
        ++out;
        ++source;
    }
    vertices=localVertices;
    d3d_ApplyGouraudPolyLights(pPoly,vertices,count);

    if(TransformClipProject(&vertices,&count,&g_ViewParams,0))
    {
        surface=*(Surface **)((uint8 *)pPoly+0x10);
        if(!r_BindGouraudTexture(surface->m_pTexture,g_NormalTextureStage))
        {
            r_ReallyDrawFlatPoly(pPoly);
            return;
        }

        {
            TLVertex *pVert=vertices;
            int bFullbrite;

            i=count;
            while(i--)
            {
                float u, v;

                // OURS spelling: B2 loads tv before its scale (tu after its scale); a direct product of the two
                // operands compiles scale-first.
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
                ++pVert;
            }
#ifdef D3D_SDK242
            bFullbrite=((RTextureNode *)g_pBoundTextures[g_NormalTextureStage]->m_pData)->m_bFullbrite;
#else
            bFullbrite=((RTexture *)g_pBoundTextures[g_NormalTextureStage]->m_pData)->m_bFullbrite;
#endif
            if(bFullbrite && g_bGouraudFullbrites)
            {
                g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
                    (LPVOID)vertices,count,
                    D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
                if(g_CV_FogEnable)
                    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE,FALSE);
                pVert=vertices;
#ifdef D3D_SDK242
                for(i=count; i--; )
#else
                for(i=count;i;--i)
#endif
                {
                    pVert->color=0xffffffff;
                    ++pVert;
                }
                g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE,TRUE);
                g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
                    (LPVOID)vertices,count,
                    D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
                g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE,FALSE);
                if(g_CV_FogEnable)
                    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE,TRUE);
            }
            else
            {
                g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
                    (LPVOID)vertices,count,
                    D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
            }
        }
        ++g_nWorldPoliesDrawn;
    }
}

// B2 RVA 0x24160 is a queue-flush wrapper in this existing TU; definition is
// absent there. The queue record labels and this role name are OURS.
struct PolyQ
{
    WorldPoly *m_pPoly;
    uint32 m_Unknown04[3];
    uint32 m_ClipMask;
    PolyQ *m_pNext;
};
struct GouraudQueueGroup
{
    SharedTexture *m_pTexture;
    PolyQ *m_pPolies;
    GouraudQueueGroup *m_pNext;
};
extern PolyQ *g_GouraudQHead; // The runtime value is a texture-group list; preserve the existing declaration type.
extern StructBank g_ObjectQueueBank, g_TextureQBank;
void r_DrawGouraudPolies()
{
    GouraudQueueGroup *pGroup=(GouraudQueueGroup *)g_GouraudQHead;
    while(pGroup)
    {
        GouraudQueueGroup *pNextGroup=pGroup->m_pNext;
        PolyQ *pItem=pGroup->m_pPolies;
        while(pItem)
        {
            PolyQ *pNext=pItem->m_pNext;
            g_ClipMask=pItem->m_ClipMask;
            r_DrawTexturedGouraudWorldPoly(pItem->m_pPoly);
            sb_Free(&g_ObjectQueueBank,pItem);
            pItem=pNext;
        }
        *(void **)((uint8 *)pGroup->m_pTexture+0x1c)=0;
        sb_Free(&g_TextureQBank,pGroup);
        pGroup=pNextGroup;
    }
    g_GouraudQHead=0;
}

// OURS: recovered queue producer B2 +0x22a20/192, SDK +0x213b0/192.
// Both images use the second SharedTexture queue slot (+0x1c), distinct
// from the lightmap/base-texture queue at +0x18. The native release path
// does not guard either bank-allocation failure before writing the entry.
void r_QueueGouraudPoly(WorldPoly *poly)
{
    Surface *surface = *(Surface **)((uint8 *)poly + 0x10);
    SharedTexture *texture = surface->m_pTexture;
    GouraudQueueGroup **cache = (GouraudQueueGroup **)((uint8 *)texture + 0x1c);
    GouraudQueueGroup *group = *cache;
    if (!group)
    {
        group = (GouraudQueueGroup *)sb_Allocate(&g_TextureQBank);
        group->m_pTexture = texture;
        *cache = group;
        group->m_pPolies = 0;
        group->m_pNext = (GouraudQueueGroup *)g_GouraudQHead;
        g_GouraudQHead = (PolyQ *)group;
    }
    PolyQ *entry = (PolyQ *)sb_Allocate(&g_ObjectQueueBank);
    entry->m_pNext = group->m_pPolies;
    group->m_pPolies = entry;
    entry->m_pPoly = poly;
    entry->m_ClipMask = g_ClipMask;
}
