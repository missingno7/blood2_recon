// Ordinary source recovery proposal for Blood II 2.1 d3d.ren RVA 0x95a0.
// The API label is OURS. The body is BINARY_DECOMPILED; semantic role is
// call-linked as one queued panning-sky polygon (0x9430 -> 0x95a0).
#include "r_slots.h"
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
    WORD vertexCount;
    WORD extraVertexCount;
    SPolyVertex vertices[1];
};
struct TextureQ;
struct SharedTexture
{
    uint32 unknown00;
    void *engineData;
    void *renderData;
    uint8 unknown0c[0x0c];
    TextureQ *queuedPolies; // SharedTexture +0x18 (OUR label)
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
struct TextureQ
{
    SharedTexture *texture; // +0
    PolyQ *polies;          // +4
    TextureQ *next;         // +8
};
struct ViewParams;

typedef char OursSPolyVertex24[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char OursWorldPolyVertexOffset[(offsetof(WorldPoly,vertices)==0x44)?1:-1];
typedef char OursPlainVertex32[(sizeof(TLVertex)==0x20)?1:-1];
typedef char OursSurfaceTexture48[(offsetof(Surface,texture)==0x48)?1:-1];
typedef char OursSharedTextureQueue18[(offsetof(SharedTexture,queuedPolies)==0x18)?1:-1];
typedef char OursTextureQueue12[(sizeof(TextureQ)==0x0c)?1:-1];
typedef char OursPolyQueue18[(sizeof(PolyQ)==0x18)?1:-1];
typedef char OursPolyQueueMaskOffset[(offsetof(PolyQ,clipMask)==0x10)?1:-1];
typedef char OursPolyQueueNextOffset[(offsetof(PolyQ,next)==0x14)?1:-1];

extern uint32 g_ClipMask;
extern ViewParams g_ViewParams;
extern uint8 g_LightScaleMaps[3][256];
extern uint8 g_FrameByte_52a14;
extern float g_PanningSkyUScale, g_PanningSkyVScale;
extern float g_PanningSkyUOffset, g_PanningSkyVOffset;
extern TLVertex *g_pClipVerts;
extern IDirect3DDevice3 *g_pD3DDevice;
extern int g_nWorldPoliesDrawn;
extern int g_VertexQCount;
extern int g_nTLVertexBuffer;
extern TLVertex *g_pTLVertexBuffer;
extern PolyQ *g_LMQHead; // B2 +0x52ff8 is stored as a TextureQ chain here.
extern StructBank g_TextureQBank;  // B2 +0x52ffc
extern StructBank g_ObjectQueueBank; // B2 +0x53018
PolyQ *g_PanningSkyQueueHead; // OURS view of B2 +0x522e0.
struct PanningSkyInfo { SharedTexture *cloud; };
extern PanningSkyInfo *g_pPanningSkyInfo;
extern int g_NormalTextureStage;
extern void r_UpdatePanningSkyUV();
struct RTexture;
extern RTexture *d3d_BindWorldTexture(SharedTexture *,int);

extern void d3d_GetPolyVertices(WorldPoly *, SPolyVertex **, int *);
extern void d3d_ApplyGouraudPolyLights(WorldPoly *, TLVertex *, int);
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
extern int d3d_ClipPolygon(uint32, TLVertex **, int *);
extern int d3d_SetTLVertexBufferSize(int);

#ifdef D3D_SDK242
extern int ClipNear(TLVertex *,TLVertex *&,int &,TLVertex *&);
extern int ClipLeft(TLVertex *,TLVertex *&,int &,TLVertex *&);
extern int ClipTop(TLVertex *,TLVertex *&,int &,TLVertex *&);
extern int ClipRight(TLVertex *,TLVertex *&,int &,TLVertex *&);
extern int ClipBottom(TLVertex *,TLVertex *&,int &,TLVertex *&);
extern int ClipFar(TLVertex *,TLVertex *&,int &,TLVertex *&);
#endif
static int r_ClipPanningVertices(uint32 flags,TLVertex **ppVerts,int *pnVerts)
{
#ifdef D3D_SDK242
    TLVertex *vertices=*ppVerts,*out=g_pClipVerts;
    int count=*pnVerts;
    // Existing clippers never read their first formal.
    if((flags&1) && !ClipNear(0,vertices,count,out)) return 0;
    if((flags&4) && !ClipLeft(0,vertices,count,out)) return 0;
    if((flags&8) && !ClipTop(0,vertices,count,out)) return 0;
    if((flags&16) && !ClipRight(0,vertices,count,out)) return 0;
    if((flags&32) && !ClipBottom(0,vertices,count,out)) return 0;
    if((flags&2) && !ClipFar(0,vertices,count,out)) return 0;
    *ppVerts=vertices;*pnVerts=count;
    return 1;
#else
    return d3d_ClipPolygon(flags,ppVerts,pnVerts);
#endif
}

// OURS: one polygon body reached from r_DrawPanningSkyPolies at RVA 0x9430.
void ours_DrawQueuedPanningSkyPoly(WorldPoly *poly)
{
    // The native 0x50e0 scalar-array constructor only returns ECX in EAX;
    // leaving this automatic array uninitialized preserves those untouched fields.
    TLVertex localVertices[30];
    TLVertex *vertices=localVertices;
    SPolyVertex *source;
    int count, i;
    Surface *surface;
    SharedTexture *shared;
    TextureQ *textureQueue;
    PolyQ *polyQueue;

    d3d_GetPolyVertices(poly,&source,&count);
    for(i=0;i<count;++i,++source,++vertices)
    {
        DVector *position=source->position;
        vertices->m_Vec=*position;
        vertices->rgb.b=g_LightScaleMaps[2][source->BGRA[0]];
        vertices->rgb.g=g_LightScaleMaps[1][source->BGRA[1]];
        vertices->rgb.r=g_LightScaleMaps[0][source->BGRA[2]];
        vertices->rgb.a=g_FrameByte_52a14;
        vertices->tu=(position->x+g_PanningSkyUOffset)*g_PanningSkyUScale;
        vertices->tv=(position->z+g_PanningSkyVOffset)*g_PanningSkyVScale;
    }
    vertices=localVertices;

    d3d_ApplyGouraudPolyLights(poly,vertices,count);
    if(g_ClipMask)
    {
        for(i=0;i<count;++i)
            r_TransformFlatClipVertex(&vertices[i],&g_ViewParams);
        if(!r_ClipPanningVertices(g_ClipMask,&vertices,&count))
            return;
        for(i=0;i<count;++i)
            ProjectVertexToScreen(&vertices[i],&g_ViewParams);
    }
    else
    {
        DMatrix *fullTransform=(DMatrix *)((uint8 *)&g_ViewParams+0x1dc);
        for(i=0;i<count;++i)
            vertices[i].rhw=MatVMul_InPlace_H(fullTransform,&vertices[i].m_Vec);
    }

    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
        (LPVOID)vertices,count,
        D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);

    // Native post-draw list bookkeeping retains the SharedTexture's per-frame
    // TextureQ and inserts this WorldPoly's range in its head-linked list.
    surface=poly->surface;
    shared=surface->texture;
    textureQueue=shared->queuedPolies;
    if(!textureQueue)
    {
        textureQueue=(TextureQ *)sb_Allocate(&g_TextureQBank);
        textureQueue->texture=shared;
        shared->queuedPolies=textureQueue;
        textureQueue->polies=0;
        textureQueue->next=(TextureQ *)g_LMQHead;
        g_LMQHead=(PolyQ *)textureQueue;
    }
    polyQueue=(PolyQ *)sb_Allocate(&g_ObjectQueueBank);
    polyQueue->next=textureQueue->polies;
    textureQueue->polies=polyQueue;
    polyQueue->poly=poly;
    polyQueue->firstVertex=(uint32)g_VertexQCount;
    polyQueue->vertexCount=(uint32)count;
    polyQueue->wasClipped=(vertices!=localVertices)?1:0;
    polyQueue->clipMask=g_ClipMask;

    if(g_VertexQCount+count>g_nTLVertexBuffer)
    {
        if(!d3d_SetTLVertexBufferSize(g_nTLVertexBuffer+count+0x5dc))
            return;
    }
    memcpy(g_pTLVertexBuffer+g_VertexQCount,vertices,(size_t)count*sizeof(TLVertex));
    g_VertexQCount+=count;
    ++g_nWorldPoliesDrawn;
}

// OURS API label; call-linked to r_DrawPanningSkyPolies at B2 RVA 0x9430.
// The established texture binder and UV updater own their measured cache and
// texture-load paths; the flush still drains queued polys when no cloud binds.
void r_DrawPanningSkyPolies()
{
    PolyQ *current=g_PanningSkyQueueHead;
    if(!current)
        return;

    // Native nonempty queue requires the frame panning-info/cloud pointers.
    d3d_BindWorldTexture(g_pPanningSkyInfo->cloud,g_NormalTextureStage);
    r_UpdatePanningSkyUV();

    while(current)
    {
        PolyQ *next=current->next;
        g_ClipMask=current->clipMask;
        ours_DrawQueuedPanningSkyPoly(current->poly);
        sb_Free(&g_ObjectQueueBank,current);
        current=next;
    }
    g_PanningSkyQueueHead=0;
}

// OURS API label; B2 r_QueuePanningSkyPoly at RVA 0xab60.
void r_QueuePanningSkyPoly(WorldPoly *poly)
{
    PolyQ *entry=(PolyQ *)sb_Allocate(&g_ObjectQueueBank);
    if(!entry)
        return;

    entry->poly=poly;
    entry->clipMask=g_ClipMask;
    entry->next=g_PanningSkyQueueHead;
    g_PanningSkyQueueHead=entry;
}
