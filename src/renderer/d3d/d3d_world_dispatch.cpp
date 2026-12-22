// Single-pass world queue: r_QueueLMSinglePass groups polygons by texture, r_DrawLMPolies draws them (lit, fullbright
// and panning-sky ones deferred to their own passes) and r_Set/UnsetSinglePassLMStates set the two texture stages.
// d3d.ren 2.1 0x3da30, 0x3dfe0, 0x3e0a0, 0x3e190 (2.0 alike); SDK 24.2a 0x33aa0, 0x33b60, 0x33c90, its dispatcher
// (0x32e00) is in d3d_worldpoly_singlepass.cpp. Also r_InitSkyPanInfo (0xabc0). Helper names are OURS.
// Shogo Mac build: lm_singlepass.cpp (by code order).
#include "r_common.h"
#include "d3d_lightmap_vertex.h"
#include "d3d_panning_sky.h"
#include "d3d_polygon_queue.h"
#include "d3d_texture_types.h"
#include "r_world_geometry.h"
#include "r_console_vars.h"
#include "r_object_queues.h"
#include "r_world.h"
#include "d3d_clip_state.h"
#include "d3d_texture.h"
#include "r_frame.h"
#include "ours_d3d_texture_queue.h"
#define ASSERT(exp)
#include "struct_bank.h"
#include "dlink.h"


LMVertex *g_pLMClipVerts; // B2 +54f10, points into dispatcher scratch.
#ifdef D3D_SDK242
// OURS labels: SDK normal-stage scales, V at49548 and U at4954c.
float g_NormalTextureUScale,g_NormalTextureVScale;
#else
extern int r_IsFullbriteTexture(SharedTexture *,uint32);
extern int r_DrawLMPoly(WorldPoly_t *);
extern int r_DrawSPMTFullbrite(WorldPoly_t *);
extern int r_DrawSPMTPanningSkyPoly(WorldPoly_t *);
#endif
struct PolyQ_t;
float g_SkyPanScale[2],g_SkyPanOffsets[2];
// OURS role label, B2 +abc0: texture scale divided by world panning scale.
void r_InitSkyPanInfo()
{
    if (g_pPanningSkyInfo) {
#ifdef D3D_SDK242
        g_SkyPanScale[0]=g_LightmapUVScale[0]/g_pPanningSkyInfo->m_ScaleX;
        g_SkyPanScale[1]=g_LightmapUVScale[1]/g_pPanningSkyInfo->m_ScaleZ;
#else
        g_SkyPanScale[0]=g_TMul[g_LightmapTextureStage][0]/g_pPanningSkyInfo->m_ScaleX;
        g_SkyPanScale[1]=g_TMul[g_LightmapTextureStage][1]/g_pPanningSkyInfo->m_ScaleZ;
#endif
        g_SkyPanOffsets[0]=g_pPanningSkyInfo->m_OffsetX;
        g_SkyPanOffsets[1]=g_pPanningSkyInfo->m_OffsetZ;
    }
}

#ifdef D3D_SDK242
int d3d_BindWorldTexture(SharedTexture *shared,int stage)
{
    RTextureNode *node=shared->m_pRenderData;
    if (!node) node=r_InternalSetTexture(shared);
    if (!node) return 0;
    RTexture_t *tex=&node->m_Tex;
    if (g_CurTex[stage]==tex) return 1;
    DLink *link=&node->m_Link;
    g_CurTex[stage]=tex;
    if (tex->m_FrameCode!=g_CurFrameCode) {
        dl_Remove(link); dl_Insert(g_Textures.m_pPrev,link);
        g_pStruct->m_SceneMemory[0]+=tex->m_MemoryUse;
        tex->m_FrameCode=g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(stage,tex->m_pD3DTexture);
    if (stage==g_LightmapTextureStage) {
        g_LightmapUVScale[0]=tex->m_UScale; g_LightmapUVScale[1]=tex->m_VScale;
    } else {
        g_NormalTextureUScale=tex->m_UScale; g_NormalTextureVScale=tex->m_VScale;
    }
    ++g_nTextureChanges;
    return 1;
}
#endif

#ifndef D3D_SDK242
static int IsWorldTextureFullbrite(SharedTexture *shared)
{
    return r_IsFullbriteTexture(shared,g_NormalTextureStage);
}
#endif

void r_QueueLMSinglePass(WorldPoly_t *poly)
{
    // Same shape as the strict r_QueueGouraudPoly (0x22a20), on SharedTexture queue slot +0x18;
    // neither allocation is checked.
    SharedTexture *texture=poly->m_pSurface->m_pTexture;
    TextureQ_t *q=texture->m_pQueues[0];
    if (!q)
    {
        q=(TextureQ_t *)sb_Allocate(&g_TextureQBank);
        q->m_pTexture=texture;
        texture->m_pQueues[0]=q;
        q->m_pPolies=0;
        q->m_pNext=g_LMQHead;
        g_LMQHead=q;
    }
    PolyQ_t *p=(PolyQ_t *)sb_Allocate(&g_PolyQBank);
    p->m_pNext=q->m_pPolies;
    q->m_pPolies=p;
    p->m_pPoly=poly;
    p->m_ClipMask=g_ClipMask;
}

void r_SetSinglePassLMStates()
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
inline RTexture_t *r_FindStageTexture(RTexture_t *pList, int stage)
{
    RTexture_t *pCur;
    for(pCur=pList;pCur;pCur=pCur->m_pNext)
        if(pCur->m_Stage==(BYTE)stage)
            return pCur;
    return 0;
}
inline void r_SetCurrentTexture(RTexture_t *tex)
{
    g_CurTex[tex->m_Stage]=tex;
    if (tex->m_FrameCode!=g_CurFrameCode) {
        dl_Remove(&tex->m_Link); dl_Insert(g_Textures.m_pPrev,&tex->m_Link);
        g_pStruct->m_SceneMemory[0]+=tex->m_MemoryUse;
        tex->m_FrameCode=g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(tex->m_Stage,tex->m_pD3DTexture);
    float uScale=tex->m_UScale, vScale=tex->m_VScale;
    float *pUVScale=g_TMul[tex->m_Stage];
    pUVScale[0]=uScale;
    pUVScale[1]=vScale;
    ++g_nTextureChanges;
}
inline int r_BindCachedTexture(SharedTexture *shared, int stage)
{
    RTexture_t *tex, *head=shared->m_pRenderData;
    if (head && (tex=r_FindStageTexture(head,stage))) {
        if (g_CurTex[stage]==tex) return 1;
    } else {
        tex=shared->m_pRenderData;
        if (tex) {
            RTexture_t *added=r_InternalSetTexture(shared,stage,1);
            if (!added) return 0;
            added->m_pNext=tex->m_pNext; tex->m_pNext=added; tex=added;
        } else {
            tex=r_InternalSetTexture(shared,stage,0);
            if (!tex) return 0;
        }
    }
    r_SetCurrentTexture(tex);
    return 1;
}
// OURS: native compares the panning list's address with -1 after the SURF_PANNINGSKY test, so the
// destination list is selected first (-1 meaning "draw now"). Each loop takes the list address in its
// initialiser, ahead of the loop's entry test.
inline PolyQ_t **r_SelectDeferList(PolyQ_t *p, PolyQ_t **ppPanning)
{
    if (p->m_pPoly->m_pSurface->m_Flags & SURF_PANNINGSKY) return ppPanning;
    return (PolyQ_t **)-1;
}

void r_DrawLMPolies()
{
    LMVertex scratch[512];
    PolyQ_t *panning, *p, *pn, **ppList, **ppPanning;
    TextureQ_t *fullbrites, *q, *next;
    DWORD oldOp;
    int keep;

    g_pLMClipVerts=scratch;
    fullbrites=0;
    panning=0;
    q=g_LMQHead;
    while (q) {
        next=q->m_pNext;
        if (q->m_pPolies) {
            if (IsWorldTextureFullbrite(q->m_pPolies->m_pPoly->m_pSurface->m_pTexture)) {
                // Fullbright texture: keep its queue for the fullbright pass if anything was drawn or deferred.
                keep=0;
                for (p=q->m_pPolies, ppPanning=&panning; p; p=pn) {
                    pn=p->m_pNext;
                    ppList=r_SelectDeferList(p,ppPanning);
                    if (ppList!=(PolyQ_t **)-1) {
                        PolyQ_t *copy;
                        if (copy=(PolyQ_t *)sb_Allocate(&g_PolyQBank)) {
                            keep|=1;
                            copy->m_pPoly=p->m_pPoly; copy->m_ClipMask=p->m_ClipMask; copy->m_pNext=*ppList; *ppList=copy;
                        }
                    } else {
                        g_ClipMask=p->m_ClipMask;
                        keep|=r_DrawLMPoly(p->m_pPoly);
                    }
                }
                if (keep) {
                    q->m_pNext=fullbrites; fullbrites=q;
                    q->m_pTexture->m_pQueues[0]=0;
                    q=next;
                    continue;
                }
                r_FreePolyList(q->m_pPolies);
            } else {
                for (p=q->m_pPolies, ppPanning=&panning; p; p=pn) {
                    pn=p->m_pNext;
                    ppList=r_SelectDeferList(p,ppPanning);
                    if (ppList!=(PolyQ_t **)-1) {
                        PolyQ_t *copy;
                        if (copy=(PolyQ_t *)sb_Allocate(&g_PolyQBank)) {
                            copy->m_pPoly=p->m_pPoly; copy->m_ClipMask=p->m_ClipMask; copy->m_pNext=*ppList; *ppList=copy;
                        }
                    } else {
                        g_ClipMask=p->m_ClipMask;
                        r_DrawLMPoly(p->m_pPoly);
                    }
                    sb_Free(&g_PolyQBank,p);
                }
            }
        }
        q->m_pTexture->m_pQueues[0]=0;
        sb_Free(&g_TextureQBank,q);
        q=next;
    }
    if (panning) {
        if (g_pPanningSkyInfo && g_pPanningSkyInfo->m_pCloudMap)
            r_BindCachedTexture(g_pPanningSkyInfo->m_pCloudMap,g_LightmapTextureStage);
        r_InitSkyPanInfo();
        for (p=panning; p; p=pn) {
            pn=p->m_pNext; g_ClipMask=p->m_ClipMask;
            r_DrawSPMTPanningSkyPoly(p->m_pPoly);
            sb_Free(&g_PolyQBank,p);
        }
    }
    if (fullbrites) {
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE,TRUE);
        g_pD3DDevice->GetTextureStageState(1,D3DTSS_COLOROP,&oldOp);
        g_pD3DDevice->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
        for (q=fullbrites; q; q=next) {
            next=q->m_pNext;
            if (q->m_pPolies) {
                SharedTexture *texture=q->m_pPolies->m_pPoly->m_pSurface->m_pTexture;
                if (texture) {
                    r_BindCachedTexture(texture,g_NormalTextureStage);
                    for (p=q->m_pPolies; p; p=pn) {
                        pn=p->m_pNext; g_ClipMask=p->m_ClipMask;
                        r_DrawSPMTFullbrite(p->m_pPoly);
                        sb_Free(&g_PolyQBank,p);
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
#endif
