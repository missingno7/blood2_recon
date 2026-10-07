// BINARY_DECOMPILED: LT1 dual-texture world queues and pass dispatcher.
// Bodies 3da30,3dfe0,3e0a0,3e190; B2.0 corroborates B2.1 control flow.
// SDK queue/states are corroborated at 33aa0/33b60/33c90. The SDK dispatcher
// has older inlined polygon code: this B2 dispatcher is compiled there, UNPROVEN.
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
extern RTexture *d3d_LoadTexture(SharedTexture *,uint32,int);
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

RTexture *d3d_BindWorldTexture(SharedTexture *shared,int stage)
{
    if (!shared) return 0;
#ifdef D3D_SDK242
    RTextureNode *node=shared->renderData;
    if (!node) node=d3d_LoadTexture(shared);
    if (!node) return 0;
    RTexture *tex=&node->tex;
    if (g_pBoundTextures[stage]==tex) return tex;
    DLink *link=&node->link;
#else
    RTexture *tex=shared->renderData;
    while (tex && tex->stage!=(BYTE)stage) tex=tex->next;
    if (!tex) {
        RTexture *head=shared->renderData;
        tex=d3d_LoadTexture(shared,stage,head!=0);
        if (!tex) return 0;
        if (head) { tex->next=head->next; head->next=tex; }
    } else if (g_pBoundTextures[stage]==tex) return tex;
    stage=tex->stage;
    DLink *link=&tex->link;
#endif
    g_pBoundTextures[stage]=tex;
    if (tex->frame!=g_CurFrameCode) {
        dl_Remove(link); dl_Insert(g_Textures.m_pPrev,link);
        g_pStruct->m_Unknown40[0]+=tex->memory;
        tex->frame=g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(stage,tex->texture);
#ifdef D3D_SDK242
    if (stage==g_LightmapTextureStage) {
        g_LightmapUVScale[0]=tex->uScale; g_LightmapUVScale[1]=tex->vScale;
    } else {
        g_NormalTextureUScale=tex->uScale; g_NormalTextureVScale=tex->vScale;
    }
#else
    g_TextureUVScale[stage][0]=tex->uScale;
    g_TextureUVScale[stage][1]=tex->vScale;
#endif
    ++g_nTextureChanges;
    return tex;
}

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
    SharedTexture *texture=poly->surface->texture;
    TextureQ *q=texture->queue;
    if (!q) {
        q=(TextureQ *)sb_Allocate(&g_TextureQBank);
        // The oracle does not check allocation failure here.
        q->texture=texture; texture->queue=q; q->polys=0;
        q->next=(TextureQ *)g_LMQHead; g_LMQHead=(PolyQ *)q;
    }
    PolyQ *p=(PolyQ *)sb_Allocate(&g_ObjectQueueBank);
    if (p) { p->poly=poly; p->clip=g_ClipMask; p->next=q->polys; q->polys=p; }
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
