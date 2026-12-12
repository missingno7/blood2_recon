// Ordinary source recovery proposal for Blood II 2.1 d3d.ren RVA 0x95a0.
// The API label is OURS. The body is BINARY_DECOMPILED; semantic role is
// call-linked as one queued panning-sky polygon (0x9430 -> 0x95a0).
#include "r_slots.h"
#include "ours_lt1_view_params.h"
#include "ours_d3d_texture_queue.h"
#include "matrix_ops.h"
#include "renderer_jupiter/3d_ops.h"
#define ASSERT(exp)
#include "struct_bank.h"
#include <stddef.h>
#include <string.h>

struct SharedTexture;
struct WorldPoly;
struct Surface
{
    uint8 unknown00[0x48];
    SharedTexture *texture;
};
struct SPolyVertex
{
    DVector *position;
    float u, v, lmU, lmV;
    uint8 BGRA[4];
};
struct WorldPoly
{
    uint8 unknown00[0x10];
    Surface *surface; // +0x10
    uint8 unknown14[0x2c];
    WORD m_nVertices;
    WORD m_nExtraVertices;
    SPolyVertex m_Vertices[1];
};
struct SharedTexture
{
    uint32 unknown00;
    void *engineData;
    void *renderData;
    uint8 unknown0c[0x0c];
    TextureQ *queuedPolies[2]; // SharedTexture +0x18, one queue head per queue slot (OUR label)
};
struct PolyQ
{
    WorldPoly *poly;       // +0
    uint32 firstVertex;    // +4
    uint32 vertexCount;    // +8
    uint32 wasClipped;     // +0x0c
    uint32 clipMask;       // +0x10
    PolyQ *next;           // +0x14
};

typedef char OursSPolyVertex24[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char OursWorldPolyVertexOffset[(offsetof(WorldPoly,m_Vertices)==0x44)?1:-1];
typedef char OursPlainVertex32[(sizeof(TLVertex)==0x20)?1:-1];
typedef char OursSurfaceTexture48[(offsetof(Surface,texture)==0x48)?1:-1];
typedef char OursSharedTextureQueue18[(offsetof(SharedTexture,queuedPolies)==0x18)?1:-1];
typedef char OursTextureQueue12[(sizeof(TextureQ)==0x0c)?1:-1];
typedef char OursPolyQueue18[(sizeof(PolyQ)==0x18)?1:-1];
typedef char OursPolyQueueMaskOffset[(offsetof(PolyQ,clipMask)==0x10)?1:-1];
typedef char OursPolyQueueNextOffset[(offsetof(PolyQ,next)==0x14)?1:-1];

extern uint32 g_ClipMask;
extern uint8 g_LightScaleMaps[3][256];
extern uint8 g_FrameByte_52a14;
#ifdef D3D_SDK242
// OURS. The SDK queue flush writes two offsets and two scales at 0x482d4..0x482e3.
// Its polygon loop hoists all four values. The shared world-stage globals remain separate.
struct OursPanningUV { float offset[2], scale[2]; };
static OursPanningUV s_Pan;
#define g_PanningSkyUOffset s_Pan.offset[0]
#define g_PanningSkyVOffset s_Pan.offset[1]
#define g_PanningSkyUScale s_Pan.scale[0]
#define g_PanningSkyVScale s_Pan.scale[1]
#else
extern float g_PanningSkyUScale, g_PanningSkyVScale;
extern float g_PanningSkyUOffset, g_PanningSkyVOffset;
#endif
extern TLVertex *g_pClipVerts;
extern IDirect3DDevice3 *g_pD3DDevice;
extern int g_nWorldPoliesDrawn;
extern int g_VertexQCount;
extern int g_nTLVertexBuffer;
extern TLVertex *g_pTLVertexBuffer;
extern StructBank g_TextureQBank;  // B2 +0x52ffc
extern StructBank g_ObjectQueueBank; // B2 +0x53018
PolyQ *g_PanningSkyQueueHead; // OURS view of B2 +0x522e0.
struct PanningSkyInfo { SharedTexture *cloud; float offsetX, offsetZ, scaleX, scaleZ; };
extern PanningSkyInfo *g_pPanningSkyInfo;
extern int g_NormalTextureStage;
extern void r_UpdatePanningSkyUV();
#ifndef D3D_SDK242
// B2 0x9430 expands the whole stage bind inline (the steps of d3d_BindWorldTexture 0xae40), as the cached world body
// 0xe2b0 does (d3d_world_cached.cpp); ours: the same local inline helpers, with this unit's RTexture view.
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
extern RTexture *g_pBoundTextures[2];
extern float g_TextureUVScale[2][2];
extern RTexture *d3d_LoadTexture(SharedTexture *, uint32, uint32);
extern WORD g_CurFrameCode;
extern DLink g_Textures;
extern int g_nTextureChanges;
extern RenderStruct *g_pStruct;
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
    // The list head is tested before the lookup (native: an empty list goes straight to the load path).
    RTexture *pTexture, *pHead=(RTexture *)pShared->renderData;
    if(pHead && (pTexture=r_FindStageTexture(pHead,stage)))
    {
        if(g_pBoundTextures[stage]==pTexture)
            return 1;
    }
    else
    {
        pTexture=(RTexture *)pShared->renderData;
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
#define r_BindPanningCloud(pShared, stage)	r_BindCachedTexture(pShared, stage)
#else
// SDK 24.2a 0xb9a0 expands its cloud bind inline too: the B2 bind's shape (a texture already present is tested
// against the bound one; a freshly loaded one is not) on the SDK texture node (one node per SharedTexture, its RTexture
// at +0x18), setting the normal-stage scale pair. The unit's out-of-line d3d_BindWorldTexture (d3d_world_dispatch.cpp)
// also has the lightmap-stage branch; this one does not. Native reads the texture fields through the node and the
// stage once at the merge, keeping it in a register across the list update. Views and names (r_BindSDKCloud) are ours.
struct RTexture
{
    float m_UScale, m_VScale;
    LPDIRECT3DTEXTURE2 m_pD3DTexture;
    IDirectDrawSurface4 *m_pSurface;
    uint32 m_MemoryBytes;
    WORD m_FrameCode;
    void *m_pData;
};
struct RTextureNode { DLink m_Link; WORD m_Width, m_Height; SharedTexture *m_pSharedTexture; WORD m_bFullbrite, m_b8Bit; RTexture m_Texture; };
extern RTexture *g_pBoundTextures[2];
extern RTextureNode *d3d_LoadTexture(SharedTexture *);
extern WORD g_CurFrameCode;
extern DLink g_Textures;
extern int g_nTextureChanges;
extern RenderStruct *g_pStruct;
extern float g_NormalTextureUScale, g_NormalTextureVScale;

// OURS name. SDK 0xb750 is called by the normal binder at 0x2492f.
// This unit expands the same update at 0xb9a0, including the frame-code
// check, LRU list update, SetTexture and the two scale stores.
inline void d3d_SetCurrentTexture(SharedTexture *pShared, int stage)
{
    RTextureNode *pNode = (RTextureNode *)pShared->renderData;
    RTexture *pTexture = &pNode->m_Texture;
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
}

// OURS name. SDK 0x248f0 is called by both 0x28494 and 0x2aa44. In the billboard
// path the same test and the stage update (callee of 0x2492f) expand inline.
inline int r_BindSDKCloud(SharedTexture *pShared)
{
    if(pShared->renderData)
    {
        if(&((RTextureNode *)pShared->renderData)->m_Texture == g_pBoundTextures[g_NormalTextureStage])
            return 1;
    }
    else if(!d3d_LoadTexture(pShared))
        return 0;
    d3d_SetCurrentTexture(pShared, g_NormalTextureStage);
    return 1;
}

#define r_BindPanningCloud(pShared, stage)	r_BindSDKCloud(pShared)
#endif

#ifdef D3D_SDK242
#include "d3d_worldpoly_verts.h"
#include "d3d_gouraud_lights.h"
// Same SDK camera transform as d3d_worldpoly_singlepass.cpp.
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
#else
extern void d3d_GetPolyVertices(WorldPoly *, SPolyVertex **, int *);
extern void d3d_ApplyGouraudPolyLights(WorldPoly *, TLVertex *, int);
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
#endif
extern int d3d_SetTLVertexBufferSize(int);

// The world-poly transform/clip/project and queue helpers of the dual-pass unit (d3d_world_lightmap_dualpass.cpp),
// fully inlined here (no out-of-line copies of TransformClipProject / r_QueueTexturePoly in this unit). The
// ProjectVertexToScreen copy the body calls is this unit's: B2 keeps it at 0xaaf0, between the body and
// r_QueuePanningSkyPoly.
inline void ProjectVertexToScreen(TLVertex *pVert, ViewParams *pParams)
{
    float reciprocalZ = 1.0f / pVert->m_Vec.z;
    pVert->rhw = reciprocalZ;
    pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_fProjXScale + pVert->m_Vec.z * pParams->m_fProjXOffset) * reciprocalZ;
    pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_fProjYScale + pVert->m_Vec.z * pParams->m_fProjYOffset) * reciprocalZ;
    pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_fProjZScale + pParams->m_fProjZOffset) * reciprocalZ;
}

#ifdef D3D_SDK242
#include "d3d_clipper.h"
// OURS adaptation of the SDK dispatcher in d3d_clipper.h, as in d3d_sky_objects.cpp.
// Keep both results before updating the caller. The count is read first in this spelling.
static inline int ours_ClipPanningPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts)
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
    if(!ours_ClipPanningPolygon(g_ClipMask, ppVertices, pnVertices))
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

inline PolyQ *r_QueueTexturePoly(WorldPoly *pPoly, TextureQ **ppHead, int iQueue)
{
    SharedTexture *pTexture = pPoly->surface->texture;
    TextureQ *pTextureQ = pTexture->queuedPolies[iQueue];
    PolyQ *pPolyQ;

    if(pTextureQ)
        goto HaveQueue;

    pTextureQ = (TextureQ *)sb_Allocate(&g_TextureQBank);
    pTextureQ->m_pTexture = pTexture;
    pTexture->queuedPolies[iQueue] = pTextureQ;
    pTextureQ->m_pPolies = 0;
    pTextureQ->m_pNext = *ppHead;
    *ppHead = pTextureQ;

HaveQueue:
    pPolyQ = (PolyQ *)sb_Allocate(&g_ObjectQueueBank);
    pPolyQ->next = pTextureQ->m_pPolies;
    pTextureQ->m_pPolies = pPolyQ;
    pPolyQ->poly = pPoly;
    return pPolyQ;
}

// Copies count dwords: the repne movsd vertex-queue copy (see d3d_world_lightmap_dualpass.cpp; OURS name).
inline void ours_CopyDwords(void *pDest, void *pSrc, uint32 count)
{
    __asm
    {
        mov ecx, count
        mov edi, pDest
        mov esi, pSrc
        repne movsd
    }
}

#ifndef D3D_SDK242
#include "d3d_clipper.h"
#endif

// SDK 0xbaf0 shares this loop and the existing queue copy (repne movsd at 0xc3f5).
// OURS: one polygon body reached from r_DrawPanningSkyPolies at RVA 0x9430 (static: -Qip register entry, no stub).
static void ours_DrawQueuedPanningSkyPoly(WorldPoly *poly)
{
    TLVertex localVertices[30];
    SPolyVertex *source;
    int count, remaining;
    TLVertex *vertices, *out;
    PolyQ *polyQueue;

    out=localVertices;
    d3d_GetPolyVertices(poly,&source,&count);
    remaining=count;
    while(remaining>0)
    {
        DVector *position;
        float u, v;

        --remaining;
        position=source->position;
        VEC_COPY(out->m_Vec,*position);
        out->rgb.r=g_LightScaleMaps[0][source->BGRA[2]];
        out->rgb.g=g_LightScaleMaps[1][source->BGRA[1]];
        out->rgb.b=g_LightScaleMaps[2][source->BGRA[0]];
        out->rgb.a=g_FrameByte_52a14;
        u=(position->x+g_PanningSkyUOffset)*g_PanningSkyUScale;
        v=(position->z+g_PanningSkyVOffset)*g_PanningSkyVScale;
        out->tu=u;
        out->tv=v;
        ++source;
        ++out;
    }

    vertices=localVertices;
    d3d_ApplyGouraudPolyLights(poly,vertices,count);
    if(TransformClipProject(&vertices,&count,&g_ViewParams,0))
    {
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,(LPVOID)vertices,count,
            D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);

        polyQueue=r_QueueTexturePoly(poly,&g_LMQHead,0);
        polyQueue->firstVertex=g_VertexQCount;
        polyQueue->vertexCount=count;
        if(vertices!=localVertices)
            polyQueue->wasClipped=1;
        else
            polyQueue->wasClipped=0;
        polyQueue->clipMask=g_ClipMask;

        // The vertex queue test compares unsigned (jbe); the original operand types are unknown.
        if((uint32)(g_VertexQCount+count)>(uint32)g_nTLVertexBuffer)
        {
            if(!d3d_SetTLVertexBufferSize(g_nTLVertexBuffer+count+1500))
                return;
        }

        ours_CopyDwords(&g_pTLVertexBuffer[g_VertexQCount],vertices,count*(sizeof(TLVertex)/4));
        g_VertexQCount+=count;
        ++g_nWorldPoliesDrawn;
    }
}
// OURS API label; call-linked to r_DrawPanningSkyPolies at B2 RVA 0x9430.
// The established texture binder and UV updater own their measured cache and
// texture-load paths; the flush still drains queued polys when no cloud binds.
void r_DrawPanningSkyPolies()
{
    PolyQ *current, *next;

    if(g_PanningSkyQueueHead)
    {
        // Native nonempty queue requires the frame panning-info/cloud pointers.
        r_BindPanningCloud(g_pPanningSkyInfo->cloud,g_NormalTextureStage);
#ifdef D3D_SDK242
        // SDK 24.2a also expands the UV update here: the normal-stage scale over the world panning scale, without the
        // B2 helper's null test.
        float uScale=g_NormalTextureUScale/g_pPanningSkyInfo->scaleX;
        float vScale=g_NormalTextureVScale/g_pPanningSkyInfo->scaleZ;
        g_PanningSkyUOffset=g_pPanningSkyInfo->offsetX;
        g_PanningSkyVOffset=g_pPanningSkyInfo->offsetZ;
        g_PanningSkyUScale=uScale;
        g_PanningSkyVScale=vScale;
#else
        r_UpdatePanningSkyUV();
#endif

        current=g_PanningSkyQueueHead;
        while(current)
        {
            next=current->next;
            g_ClipMask=current->clipMask;
            ours_DrawQueuedPanningSkyPoly(current->poly);
            sb_Free(&g_ObjectQueueBank,current);
            current=next;
        }
        g_PanningSkyQueueHead=0;
    }
}

// OURS API label; B2 r_QueuePanningSkyPoly at RVA 0xab60.
void r_QueuePanningSkyPoly(WorldPoly *poly)
{
    PolyQ *entry=(PolyQ *)sb_Allocate(&g_ObjectQueueBank);
    if(entry)
    {
        PolyQ *next=g_PanningSkyQueueHead;
        entry->clipMask=g_ClipMask;
        g_PanningSkyQueueHead=entry;
        entry->poly=poly;
        entry->next=next;
    }
}
