// Panning sky (cloud-shadow) polygons. r_QueuePanningSkyPoly (0xab60) collects them; r_DrawPanningSkyPolies (0x9430)
// binds the cloud map and draws each with r_DrawPanningSkyPoly (0x95a0): texture coordinates come from the world x/z
// position, offset and scaled by the panning info; the polygon is lit and drawn, then queued on g_LMQHead with a copy of
// its vertices in the vertex queue for the base-texture pass. The panning info is not tested for null when the list is
// non-empty. Shogo Mac build: drawpanningskypoly.cpp (by code order).
#include "r_slots.h"
#include "ours_lt1_view_params.h"
#include "ours_d3d_texture_queue.h"
#include "matrix_ops.h"
#include "3d_ops.h"
#define ASSERT(exp)
#include "struct_bank.h"
#include <stddef.h>
#include <string.h>
#include "r_shared_texture.h"
#include "r_world_geometry.h"
#include "d3d_polygon_queue.h"
#include "d3d_clip_state.h"
#include "r_lighting.h"
#include "r_frame.h"
#include "r_common.h"
#include "r_world.h"
#include "d3d_vertex_buffer.h"
#include "r_object_queues.h"
#include "d3d_panning_sky.h"
#include "d3d_texture.h"
#include "d3d_texture_types.h"

typedef char OursSPolyVertex24[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char OursWorldPolyVertexOffset[(offsetof(WorldPoly_t,m_Vertices)==0x44)?1:-1];
typedef char OursPlainVertex32[(sizeof(TLVertex)==0x20)?1:-1];
typedef char OursSurfaceTexture48[(offsetof(Surface,m_pTexture)==0x48)?1:-1];
typedef char OursSharedTextureQueue18[(offsetof(SharedTexture,m_pQueues)==0x18)?1:-1];
typedef char OursTextureQueue12[(sizeof(TextureQ_t)==0x0c)?1:-1];
typedef char OursPolyQueue18[(sizeof(PolyQ_t)==0x18)?1:-1];
typedef char OursPolyQueueMaskOffset[(offsetof(PolyQ_t,m_ClipMask)==0x10)?1:-1];
typedef char OursPolyQueueNextOffset[(offsetof(PolyQ_t,m_pNext)==0x14)?1:-1];

#ifdef D3D_SDK242
// OURS. The SDK queue flush writes two offsets and two scales at 0x482d4..0x482e3.
// Its polygon loop hoists all four values. The shared world-stage globals remain separate.
struct OursPanningUV { float offset[2], scale[2]; };
static OursPanningUV s_Pan;
#define g_SkyPanOffsets s_Pan.offset
#define g_SkyPanScale s_Pan.scale
#else
float g_SkyPanOffsets[2], g_SkyPanScale[2];
#endif
PolyQ_t *g_PanningSkyPolies; // B2 +0x522e0.
#ifndef D3D_SDK242
void r_InitSkyPanInfo();
#endif
// Every pass that binds a texture expands r_SetTexture (0x9430 here).
#include "d3d_cached_texture.h"

#include "d3d_worldpoly_verts.h"
#include "d3d_gouraud_lights.h"
#ifdef D3D_SDK242
#include "d3d_transform_vertex.h"
#else
#include "r_clip_transform.h"
#endif

// Transform/clip/project and queue helpers, as in lm_dualpass.cpp. This unit's copy of
// r_ProjectPoint2 is at 2.1 0xaaf0.
#include "lt1_project_vertex.h"

#include "r_full_setup.h"

#include "d3d_texture_poly_queue.h"

// Copies count dwords: the repne movsd vertex-queue copy (see lm_dualpass.cpp; OURS name).
inline void DWordCopy(void *pDest, void *pSrc, uint32 count)
{
    __asm
    {
        mov ecx, count
        mov edi, pDest
        mov esi, pSrc
        repne movsd
    }
}

static void r_DrawPanningSkyPoly(WorldPoly_t *poly);

// OURS API label; call-linked to r_DrawPanningSkyPolies at B2 RVA 0x9430.
// The established texture binder and UV updater own their measured cache and
// texture-load paths; the flush still drains queued polys when no cloud binds.
void r_DrawPanningSkyPolies()
{
    PolyQ_t *current, *next;

    if(g_PanningSkyPolies)
    {
        // Native nonempty queue requires the frame panning-info/cloud pointers.
        r_SetTexture(g_pPanningSkyInfo->m_pCloudMap,g_NormalTextureStage);
#ifdef D3D_SDK242
        // SDK 24.2a also expands the UV update here: the normal-stage scale over the world panning scale, without the
        // B2 helper's null test.
        float uScale=g_NormalTextureUScale/g_pPanningSkyInfo->m_ScaleX;
        float vScale=g_NormalTextureVScale/g_pPanningSkyInfo->m_ScaleZ;
        g_SkyPanOffsets[0]=g_pPanningSkyInfo->m_OffsetX;
        g_SkyPanOffsets[1]=g_pPanningSkyInfo->m_OffsetZ;
        g_SkyPanScale[0]=uScale;
        g_SkyPanScale[1]=vScale;
#else
        r_InitSkyPanInfo();
#endif

        current=g_PanningSkyPolies;
        while(current)
        {
            next=current->m_pNext;
            g_ClipMask=current->m_ClipMask;
            r_DrawPanningSkyPoly(current->m_pPoly);
            sb_Free(&g_PolyQBank,current);
            current=next;
        }
        g_PanningSkyPolies=0;
    }
}

// SDK 0xbaf0 shares this loop and the existing queue copy (repne movsd at 0xc3f5).
// OURS: one polygon body reached from r_DrawPanningSkyPolies at RVA 0x9430 (static: -Qip register entry, no stub).
static void r_DrawPanningSkyPoly(WorldPoly_t *poly)
{
    TLVertex localVertices[30];
    SPolyVertex *source;
    int count, remaining;
    TLVertex *vertices, *out;
    PolyQ_t *polyQueue;

    out=localVertices;
    r_GetPolyVertices(poly,&source,&count);
    remaining=count;
    while(remaining>0)
    {
        DVector *position;
        float u, v;

        --remaining;
        position=source->m_pPoint;
        VEC_COPY(out->m_Vec,*position);
        out->rgb.r=g_LightScaleMaps[0][source->m_Color[2]];
        out->rgb.g=g_LightScaleMaps[1][source->m_Color[1]];
        out->rgb.b=g_LightScaleMaps[2][source->m_Color[0]];
        out->rgb.a=g_GlobalAlpha;
        u=(position->x+g_SkyPanOffsets[0])*g_SkyPanScale[0];
        v=(position->z+g_SkyPanOffsets[1])*g_SkyPanScale[1];
        out->tu=u;
        out->tv=v;
        ++source;
        ++out;
    }

    vertices=localVertices;
    r_LightVerts(poly,vertices,count);
    if(r_FullSetupPoly3(&vertices,&count,&g_ViewParams,0))
    {
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,D3DFVF_TLVERTEX, vertices,count,
            D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);

        polyQueue=r_SortIntoTextureLists(poly,&g_LMQHead,0);
        polyQueue->m_FirstTLVertex=g_VertexQCount;
        polyQueue->m_nTLVertices=count;
        if(vertices!=localVertices)
            polyQueue->m_bRebuildFromPoly=1;
        else
            polyQueue->m_bRebuildFromPoly=0;
        polyQueue->m_ClipMask=g_ClipMask;

        // The vertex queue test compares unsigned (jbe); the original operand types are unknown.
        if((uint32)(g_VertexQCount+count)>(uint32)g_VertexQSize)
        {
            if(!r_SizeVertexQ(g_VertexQSize+count+1500))
                return;
        }

        DWordCopy(&g_VertexQ[g_VertexQCount],vertices,count*(sizeof(TLVertex)/4));
        g_VertexQCount+=count;
        ++g_nWorldPoliesDrawn;
    }
}

// OURS API label; B2 r_QueuePanningSkyPoly at RVA 0xab60.
void r_QueuePanningSkyPoly(WorldPoly_t *poly)
{
    PolyQ_t *entry=(PolyQ_t *)sb_Allocate(&g_PolyQBank);
    if(entry)
    {
        PolyQ_t *next=g_PanningSkyPolies;
        entry->m_ClipMask=g_ClipMask;
        g_PanningSkyPolies=entry;
        entry->m_pPoly=poly;
        entry->m_pNext=next;
    }
}

#ifndef D3D_SDK242
// OURS role label, B2 +abc0: texture scale divided by world panning scale.
void r_InitSkyPanInfo()
{
    if (g_pPanningSkyInfo) {
        g_SkyPanScale[0]=g_TMul[g_LightmapTextureStage][0]/g_pPanningSkyInfo->m_ScaleX;
        g_SkyPanScale[1]=g_TMul[g_LightmapTextureStage][1]/g_pPanningSkyInfo->m_ScaleZ;
        g_SkyPanOffsets[0]=g_pPanningSkyInfo->m_OffsetX;
        g_SkyPanOffsets[1]=g_pPanningSkyInfo->m_OffsetZ;
    }
}
#endif
