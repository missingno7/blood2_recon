// BINARY_DECOMPILED: LT1 dual-texture world queues and pass dispatcher.
// Bodies 3da30,3dfe0,3e0a0,3e190; B2.0 corroborates B2.1 control flow.
// SDK queue/states are corroborated at 33aa0/33b60/33c90. The SDK dispatcher
// has older inlined polygon code; the SDK build compiles an older shape there, unmapped, UNPROVEN.
// File boundary, partial views and descriptive helper names are OURS.
#include "r_common.h"
#define ASSERT(exp)
#include "struct_bank.h"
#include "dlink.h"

struct Surface { uint8 pad[0x48]; SharedTexture *texture; void *plane; uint32 flags; };
struct WorldPoly { uint8 pad[0x10]; Surface *surface; };
struct PolyQ { WorldPoly *poly; uint32 unknown[3]; uint32 clip; PolyQ *next; };
struct TextureQ { SharedTexture *texture; PolyQ *polys; TextureQ *next; };
struct RTexture {
    float uScale,vScale; IDirect3DTexture2 *texture; IDirectDrawSurface4 *surface;
    uint32 memory; WORD frame; void *data;
#ifndef D3D_SDK242
    DLink link; WORD width,height; SharedTexture *shared;
    BYTE fullbrite,stage; WORD paletted; uint32 flags; RTexture *next;
#endif
};
#ifdef D3D_SDK242
struct RTextureNode { DLink link; WORD width,height; SharedTexture *shared;
    WORD fullbrite,paletted; RTexture tex; };
#else
typedef RTexture RTextureNode;
#endif
struct SharedTexture { uint32 unknown; void *engineData; RTextureNode *renderData;
    uint8 pad[0xc]; TextureQ *queue; };
struct PanningSkyInfo { SharedTexture *cloud; float offsetX,offsetZ,scaleX,scaleZ; };
struct WorldLMVertex { DVector pos; float rhw; uint32 diffuse; float u,v,lmu,lmv; };

extern IDirect3DDevice3 *g_pD3DDevice;
extern StructBank g_TextureQBank,g_ObjectQueueBank;
// Existing partial declaration is preserved for relocation-symbol identity.
// Native g_LMQHead points to TextureQ, not PolyQ.
extern PolyQ *g_LMQHead;
extern uint32 g_ClipMask;
extern int g_NormalTextureStage,g_LightmapTextureStage,g_nTextureChanges;
extern int g_CV_LightmapsOnly; // OURS label: console switch at B2 +52b58.
extern WORD g_CurFrameCode;
extern DLink g_Textures;
extern RTexture *g_pBoundTextures[2];
extern PanningSkyInfo *g_pPanningSkyInfo;
WorldLMVertex *g_pWorldLMClipVerts; // B2 +54f10, points into dispatcher scratch.
#ifdef D3D_SDK242
extern float g_LightmapUVScale[2];
// OURS labels: SDK normal-stage scales, V at49548 and U at4954c.
float g_NormalTextureUScale,g_NormalTextureVScale;
extern RTextureNode *d3d_LoadTexture(SharedTexture *);
#else
extern float g_TextureUVScale[2][2];
extern int d3d_IsTextureFullbrite(SharedTexture *,uint32);
#endif
extern int r_ReallyDrawSinglePassLMPoly(WorldPoly *);
extern int r_DrawFullbriteBasePoly(WorldPoly *);
extern int r_DrawSinglePassPanningPoly(WorldPoly *);
struct QueuedObject;
extern void d3d_FreeObjectQueue(QueuedObject *);
float g_PanningSkyUScale,g_PanningSkyVScale,g_PanningSkyUOffset,g_PanningSkyVOffset;
// OURS role label, B2 +abc0: texture scale divided by world panning scale.
void r_UpdatePanningSkyUV()
{
    if (g_pPanningSkyInfo) {
#ifdef D3D_SDK242
        g_PanningSkyUScale=g_LightmapUVScale[0]/g_pPanningSkyInfo->scaleX;
        g_PanningSkyVScale=g_LightmapUVScale[1]/g_pPanningSkyInfo->scaleZ;
#else
        g_PanningSkyUScale=g_TextureUVScale[g_LightmapTextureStage][0]/g_pPanningSkyInfo->scaleX;
        g_PanningSkyVScale=g_TextureUVScale[g_LightmapTextureStage][1]/g_pPanningSkyInfo->scaleZ;
#endif
        g_PanningSkyUOffset=g_pPanningSkyInfo->offsetX;
        g_PanningSkyVOffset=g_pPanningSkyInfo->offsetZ;
    }
}

#ifdef D3D_SDK242
int d3d_BindWorldTexture(SharedTexture *shared,int stage)
{
    RTextureNode *node=shared->renderData;
    if (!node) node=d3d_LoadTexture(shared);
    if (!node) return 0;
    RTexture *tex=&node->tex;
    if (g_pBoundTextures[stage]==tex) return 1;
    DLink *link=&node->link;
    g_pBoundTextures[stage]=tex;
    if (tex->frame!=g_CurFrameCode) {
        dl_Remove(link); dl_Insert(g_Textures.m_pPrev,link);
        g_pStruct->m_Unknown40[0]+=tex->memory;
        tex->frame=g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(stage,tex->texture);
    if (stage==g_LightmapTextureStage) {
        g_LightmapUVScale[0]=tex->uScale; g_LightmapUVScale[1]=tex->vScale;
    } else {
        g_NormalTextureUScale=tex->uScale; g_NormalTextureVScale=tex->vScale;
    }
    ++g_nTextureChanges;
    return 1;
}
#endif

static int IsWorldTextureFullbrite(SharedTexture *shared)
{
#ifdef D3D_SDK242
    RTextureNode *node=shared->renderData;
    if (!node) node=d3d_LoadTexture(shared);
    return node ? node->fullbrite : 0;
#else
    return d3d_IsTextureFullbrite(shared,g_NormalTextureStage);
#endif
}

void r_QueueLMSinglePass(WorldPoly *poly)
{
    // Same shape as the strict r_QueueGouraudPoly (0x22a20), on SharedTexture queue slot +0x18;
    // neither allocation is checked.
    SharedTexture *texture=poly->surface->texture;
    TextureQ *q=texture->queue;
    if (!q)
    {
        q=(TextureQ *)sb_Allocate(&g_TextureQBank);
        q->texture=texture;
        texture->queue=q;
        q->polys=0;
        q->next=(TextureQ *)g_LMQHead;
        g_LMQHead=(PolyQ *)q;
    }
    PolyQ *p=(PolyQ *)sb_Allocate(&g_ObjectQueueBank);
    p->next=q->polys;
    q->polys=p;
    p->poly=poly;
    p->clip=g_ClipMask;
}

void d3d_SetLightmapStageStates()
{
#ifdef D3D_SDK242
    // Measured SDK-only calls at 33b63..33b92; B2 moved these to device setup.
    g_pD3DDevice->SetTextureStageState(0,D3DTSS_TEXCOORDINDEX,0);
    g_pD3DDevice->SetTextureStageState(1,D3DTSS_TEXCOORDINDEX,1);
#endif
    g_pD3DDevice->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_MODULATE);
    g_pD3DDevice->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);
    g_pD3DDevice->SetTextureStageState(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE);
    if (g_CV_LightmapsOnly) {
        g_pD3DDevice->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_SELECTARG1);
        g_pD3DDevice->SetTextureStageState(1,D3DTSS_COLORARG1,D3DTA_TEXTURE);
        g_pD3DDevice->SetTextureStageState(1,D3DTSS_COLORARG2,D3DTA_CURRENT);
    } else {
        g_pD3DDevice->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_MODULATE);
        g_pD3DDevice->SetTextureStageState(1,D3DTSS_COLORARG1,D3DTA_TEXTURE);
        g_pD3DDevice->SetTextureStageState(1,D3DTSS_COLORARG2,D3DTA_CURRENT);
    }
}
void r_UnsetSinglePassLMStates()
{
    g_pD3DDevice->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
    g_pD3DDevice->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_MODULATE);
}

#ifndef D3D_SDK242
// B2 0x3da30. Its two stage binds expand the world-texture bind that the cached and panning passes also
// expand (d3d_world_cached.cpp, d3d_panning_sky.cpp); B2's out-of-line d3d_BindWorldTexture (0xae40) is
// its own file, d3d_bind_world_texture.cpp. Helper and local names are OURS.
extern RTexture *d3d_LoadTexture(SharedTexture *,uint32,uint32);
inline RTexture *r_FindStageTexture(RTexture *pList, int stage)
{
    RTexture *pCur;
    for(pCur=pList;pCur;pCur=pCur->next)
        if(pCur->stage==(BYTE)stage)
            return pCur;
    return 0;
}
inline void r_SetCurrentTexture(RTexture *tex)
{
    g_pBoundTextures[tex->stage]=tex;
    if (tex->frame!=g_CurFrameCode) {
        dl_Remove(&tex->link); dl_Insert(g_Textures.m_pPrev,&tex->link);
        g_pStruct->m_Unknown40[0]+=tex->memory;
        tex->frame=g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(tex->stage,tex->texture);
    float uScale=tex->uScale, vScale=tex->vScale;
    float *pUVScale=g_TextureUVScale[tex->stage];
    pUVScale[0]=uScale;
    pUVScale[1]=vScale;
    ++g_nTextureChanges;
}
inline int r_BindCachedTexture(SharedTexture *shared, int stage)
{
    RTexture *tex, *head=shared->renderData;
    if (head && (tex=r_FindStageTexture(head,stage))) {
        if (g_pBoundTextures[stage]==tex) return 1;
    } else {
        tex=shared->renderData;
        if (tex) {
            RTexture *added=d3d_LoadTexture(shared,stage,1);
            if (!added) return 0;
            added->next=tex->next; tex->next=added; tex=added;
        } else {
            tex=d3d_LoadTexture(shared,stage,0);
            if (!tex) return 0;
        }
    }
    r_SetCurrentTexture(tex);
    return 1;
}
// OURS: native compares the panning list's address with -1 after the 0x8000 surface flag test, so the
// destination list is selected first (-1 meaning "draw now"). Each loop takes the list address in its
// initialiser, ahead of the loop's entry test.
inline PolyQ **r_SelectDeferList(PolyQ *p, PolyQ **ppPanning)
{
    if (p->poly->surface->flags & 0x8000) return ppPanning;
    return (PolyQ **)-1;
}

void r_DrawSinglePassLMPolies()
{
    WorldLMVertex scratch[512];
    PolyQ *panning, *p, *pn, **ppList, **ppPanning;
    TextureQ *fullbrites, *q, *next;
    DWORD oldOp;
    int keep;

    g_pWorldLMClipVerts=scratch;
    fullbrites=0;
    panning=0;
    q=(TextureQ *)g_LMQHead;
    while (q) {
        next=q->next;
        if (q->polys) {
            if (IsWorldTextureFullbrite(q->polys->poly->surface->texture)) {
                // Fullbright texture: keep its queue for the fullbright pass if anything was drawn or deferred.
                keep=0;
                for (p=q->polys, ppPanning=&panning; p; p=pn) {
                    pn=p->next;
                    ppList=r_SelectDeferList(p,ppPanning);
                    if (ppList!=(PolyQ **)-1) {
                        PolyQ *copy;
                        if (copy=(PolyQ *)sb_Allocate(&g_ObjectQueueBank)) {
                            keep|=1;
                            copy->poly=p->poly; copy->clip=p->clip; copy->next=*ppList; *ppList=copy;
                        }
                    } else {
                        g_ClipMask=p->clip;
                        keep|=r_ReallyDrawSinglePassLMPoly(p->poly);
                    }
                }
                if (keep) {
                    q->next=fullbrites; fullbrites=q;
                    q->texture->queue=0;
                    q=next;
                    continue;
                }
                d3d_FreeObjectQueue((QueuedObject *)q->polys);
            } else {
                for (p=q->polys, ppPanning=&panning; p; p=pn) {
                    pn=p->next;
                    ppList=r_SelectDeferList(p,ppPanning);
                    if (ppList!=(PolyQ **)-1) {
                        PolyQ *copy;
                        if (copy=(PolyQ *)sb_Allocate(&g_ObjectQueueBank)) {
                            copy->poly=p->poly; copy->clip=p->clip; copy->next=*ppList; *ppList=copy;
                        }
                    } else {
                        g_ClipMask=p->clip;
                        r_ReallyDrawSinglePassLMPoly(p->poly);
                    }
                    sb_Free(&g_ObjectQueueBank,p);
                }
            }
        }
        q->texture->queue=0;
        sb_Free(&g_TextureQBank,q);
        q=next;
    }
    if (panning) {
        if (g_pPanningSkyInfo && g_pPanningSkyInfo->cloud)
            r_BindCachedTexture(g_pPanningSkyInfo->cloud,g_LightmapTextureStage);
        r_UpdatePanningSkyUV();
        for (p=panning; p; p=pn) {
            pn=p->next; g_ClipMask=p->clip;
            r_DrawSinglePassPanningPoly(p->poly);
            sb_Free(&g_ObjectQueueBank,p);
        }
    }
    if (fullbrites) {
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE,TRUE);
        g_pD3DDevice->GetTextureStageState(1,D3DTSS_COLOROP,&oldOp);
        g_pD3DDevice->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
        for (q=fullbrites; q; q=next) {
            next=q->next;
            if (q->polys) {
                SharedTexture *texture=q->polys->poly->surface->texture;
                if (texture) {
                    r_BindCachedTexture(texture,g_NormalTextureStage);
                    for (p=q->polys; p; p=pn) {
                        pn=p->next; g_ClipMask=p->clip;
                        r_DrawFullbriteBasePoly(p->poly);
                        sb_Free(&g_ObjectQueueBank,p);
                    }
                }
            }
            sb_Free(&g_TextureQBank,q);
        }
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE,FALSE);
        g_pD3DDevice->SetTextureStageState(1,D3DTSS_COLOROP,oldOp);
    }
    g_LMQHead=0;
}
#else
// SDK 24.2a: older shape, unmapped there (its dispatcher inlines older polygon code).
static int DeferWorldPoly(PolyQ *p,PolyQ *&head)
{
    PolyQ *copy=(PolyQ *)sb_Allocate(&g_ObjectQueueBank);
    if (!copy) return 0;
    copy->poly=p->poly; copy->clip=p->clip; copy->next=head; head=copy;
    return 1;
}

void r_DrawSinglePassLMPolies()
{
    WorldLMVertex scratch[512];
    g_pWorldLMClipVerts=scratch;
    PolyQ *panning=0;
    TextureQ *fullbrites=0;
    TextureQ *q=(TextureQ *)g_LMQHead;
    while (q) {
        TextureQ *next=q->next;
        int keep=0;
        if (q->polys) {
            int fullbrite=IsWorldTextureFullbrite(q->polys->poly->surface->texture);
            for (PolyQ *p=q->polys;p;) {
                PolyQ *pn=p->next;
                if (p->poly->surface->flags & 0x8000) keep|=DeferWorldPoly(p,panning);
                else { g_ClipMask=p->clip; keep|=r_ReallyDrawSinglePassLMPoly(p->poly); }
                if (!fullbrite) sb_Free(&g_ObjectQueueBank,p);
                p=pn;
            }
            if (fullbrite && !keep) d3d_FreeObjectQueue((QueuedObject *)q->polys);
            if (!fullbrite) keep=0;
        }
        q->texture->queue=0;
        if (keep) { q->next=fullbrites; fullbrites=q; }
        else sb_Free(&g_TextureQBank,q);
        q=next;
    }
    if (panning) {
        if (g_pPanningSkyInfo && g_pPanningSkyInfo->cloud)
            d3d_BindWorldTexture(g_pPanningSkyInfo->cloud,g_LightmapTextureStage);
        r_UpdatePanningSkyUV();
        while (panning) {
            PolyQ *next=panning->next; g_ClipMask=panning->clip;
            r_DrawSinglePassPanningPoly(panning->poly);
            sb_Free(&g_ObjectQueueBank,panning); panning=next;
        }
    }
    if (fullbrites) {
        DWORD oldOp;
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE,TRUE);
        g_pD3DDevice->GetTextureStageState(1,D3DTSS_COLOROP,&oldOp);
        g_pD3DDevice->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
        while (fullbrites) {
            TextureQ *next=fullbrites->next;
            if (fullbrites->polys) {
                SharedTexture *texture=fullbrites->polys->poly->surface->texture;
                if (texture) {
                    d3d_BindWorldTexture(texture,g_NormalTextureStage);
                    PolyQ *p=fullbrites->polys;
                    while (p) {
                        PolyQ *pn=p->next; g_ClipMask=p->clip;
                        r_DrawFullbriteBasePoly(p->poly);
                        sb_Free(&g_ObjectQueueBank,p); p=pn;
                    }
                }
            }
            sb_Free(&g_TextureQBank,fullbrites); fullbrites=next;
        }
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE,FALSE);
        g_pD3DDevice->SetTextureStageState(1,D3DTSS_COLOROP,oldOp);
    }
    g_LMQHead=0;
}
#endif
