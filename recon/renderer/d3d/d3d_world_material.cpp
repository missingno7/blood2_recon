// Recovered ordinary source (written-unproven) for d3d.ren 2.1 bodies 0x3b0a0 and 0x3c3f0.
// Function and descriptive field labels are OURS. Binary evidence: world_3b0a0.asm,
// world_3c3f0.asm; clipping planes corroborate d3d_clip.cpp. Names and TU boundary are OURS; algorithms measured from the oracle.
#include "r_slots.h"
#include "matrix_ops.h"
#include "renderer_jupiter/3d_ops.h"
#include "d3d_clipper.h"	// shared inline clippers and d3d_ClipPolygon (inlined into 0x3b0a0)
#include <stddef.h>

// Partial layouts used by these functions; sizes and offsets follow the LT1 ABI
// and the instructions at 0x3b0a0/0x3c3f0. These labels are descriptive.
struct ViewParams { uint8 m_Unknown[0x1dc]; DMatrix m_FullTransform; uint8 m_Unknown21c[0x10]; };	// +0x1dc world-to-screen transform (the 0x22c-byte view kept)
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
    SharedTexture *texture;
    void *plane;
    uint32 flags;
};
struct WorldLMVertex
{
    DVector pos;
    float rhw;
    uint32 diffuse;
    float u, v, lmu, lmv;
};
struct FramePackedColor { uint8 b, g, r, a; };
struct RTexture
{
    float m_UScale, m_VScale;
    LPDIRECT3DTEXTURE2 m_pD3DTexture;
    IDirectDrawSurface4 *m_pSurface;
    uint32 m_MemoryUse;
    WORD m_FrameCode;
    void *m_pData;
#ifdef D3D_SDK242
    // SDK 24.2a texture node embeds this RTexture at node +0x18.
#else
    DLink m_Link;
    WORD m_Width, m_Height;
    SharedTexture *m_pSharedTexture;
    uint8 m_bFullbrite, m_Stage;
    WORD m_b8Bit;
    uint32 m_Flags;
    RTexture *m_pNext;
#endif
};


// Compile-time LT1/FVF interface constraints, not native code-generation claims.
typedef char MaterialSourceVertexSize[sizeof(SPolyVertex)==0x18 ? 1 : -1];
typedef char MaterialPolyVertexOffset[offsetof(WorldPoly,m_Vertices)==0x44 ? 1 : -1];
typedef char MaterialLightVertexSize[sizeof(WorldLMVertex)==0x24 ? 1 : -1];
typedef char MaterialPlainVertexSize[sizeof(TLVertex)==0x20 ? 1 : -1];

extern uint32 g_ClipMask;
extern int g_nClipTests;
extern int g_NormalTextureStage;
extern int g_CV_FogEnable;
extern float g_NearZ, g_FarZ;
extern TLVertex *g_pClipVerts;
extern WorldLMVertex *g_pWorldLMClipVerts;
extern ViewParams g_ViewParams;
extern IDirect3DDevice3 *g_pD3DDevice;
extern RenderStruct *g_pStruct;
extern uint8 g_LightScaleMaps[3][256];
extern FramePackedColor g_FrameLightColorPacked;
extern uint8 g_FrameByte_52a14;
extern float g_PanningSkyUScale, g_PanningSkyVScale;
extern float g_PanningSkyUOffset, g_PanningSkyVOffset;
extern RTexture *g_pBoundTextures[2];
#ifndef D3D_SDK242
extern float g_TextureUVScale[2][2];
#endif
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
#ifndef D3D_SDK242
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
#define r_BindPanningTexture(pShared, stage)	r_BindCachedTexture(pShared, stage)
#else
extern int d3d_BindWorldTexture(SharedTexture *, int);
#define r_BindPanningTexture(pShared, stage)	d3d_BindWorldTexture(pShared, stage)
#endif
extern void d3d_ApplyWorldPolyLights(WorldPoly *, WorldLMVertex *);

enum WorldClipPlane
{
    WORLD_CLIP_NEAR, WORLD_CLIP_LEFT, WORLD_CLIP_TOP,
    WORLD_CLIP_RIGHT, WORLD_CLIP_BOTTOM, WORLD_CLIP_FAR
};

static int r_WorldClipInside(const DVector &v, WorldClipPlane plane)
{
    switch(plane)
    {
    case WORLD_CLIP_NEAR:   return !(v.z < g_NearZ);
    case WORLD_CLIP_LEFT:   return !(-v.z >= v.x);
    case WORLD_CLIP_TOP:    return !(v.y >= v.z);
    case WORLD_CLIP_RIGHT:  return !(v.x >= v.z);
    case WORLD_CLIP_BOTTOM: return !(-v.z >= v.y);
    default:                return !(v.z > g_FarZ);
    }
}

static DVector &r_WorldPosition(TLVertex &v) { return v.m_Vec; }
static DVector &r_WorldPosition(WorldLMVertex &v) { return v.pos; }

static float r_WorldClipParameter(const DVector &a, const DVector &b, WorldClipPlane plane)
{
    switch(plane)
    {
    case WORLD_CLIP_NEAR:   return (g_NearZ-a.z)/(b.z-a.z);
    case WORLD_CLIP_LEFT:   return -(a.x+a.z)/((b.x-a.x)+b.z-a.z);
    case WORLD_CLIP_TOP:    return -(a.y-a.z)/((b.y-a.y)-b.z+a.z);
    case WORLD_CLIP_RIGHT:  return -(a.x-a.z)/((b.x-a.x)-b.z+a.z);
    case WORLD_CLIP_BOTTOM: return -(a.y+a.z)/((b.y-a.y)+b.z-a.z);
    default:                return (g_FarZ-a.z)/(b.z-a.z);
    }
}

static void r_SetWorldClipPosition(DVector &out, const DVector &a, const DVector &b,
    WorldClipPlane plane, float t)
{
    out.x = a.x+t*(b.x-a.x);
    out.y = a.y+t*(b.y-a.y);
    out.z = a.z+t*(b.z-a.z);
    switch(plane)
    {
    case WORLD_CLIP_NEAR:   out.z=g_NearZ; break;
    case WORLD_CLIP_LEFT:   out.x=-out.z; break;
    case WORLD_CLIP_TOP:    out.y=out.z; break;
    case WORLD_CLIP_RIGHT:  out.x=out.z; break;
    case WORLD_CLIP_BOTTOM: out.y=-out.z; break;
    case WORLD_CLIP_FAR:    out.z=g_FarZ; break;
    }
}

// The fullbrite record's specular DWORD at +0x14 is not written by the target.
static void r_InterpolateFullbrite(TLVertex &out, const TLVertex &a,
    const TLVertex &b, float t)
{
    int i;
    uint8 *dst=(uint8 *)&out;
    const uint8 *pa=(const uint8 *)&a, *pb=(const uint8 *)&b;
    for(i=0; i<4; ++i)
        dst[0x10+i]=(uint8)RoundFloatToInt((float)pa[0x10+i] +
            t*((int)pb[0x10+i]-(int)pa[0x10+i]));
    out.tu=a.tu+t*(b.tu-a.tu);
    out.tv=a.tv+t*(b.tv-a.tv);
}

// The target temporarily selects truncate mode for each packed-channel edge value.
static void r_InterpolatePanning(WorldLMVertex &out, const WorldLMVertex &a,
    const WorldLMVertex &b, float t)
{
    int i;
    uint8 *dst=(uint8 *)&out+0x10;
    const uint8 *pa=(const uint8 *)&a+0x10, *pb=(const uint8 *)&b+0x10;
    for(i=0; i<4; ++i)
        dst[i]=(uint8)(int)((float)pa[i]+t*((int)pb[i]-(int)pa[i]));
    out.u=a.u+t*(b.u-a.u);
    out.v=a.v+t*(b.v-a.v);
    out.lmu=a.lmu+t*(b.lmu-a.lmu);
    out.lmv=a.lmv+t*(b.lmv-a.lmv);
}

static void r_IntersectFullbrite(TLVertex &out, const TLVertex &a,
    const TLVertex &b, WorldClipPlane plane)
{
    float t=r_WorldClipParameter(a.m_Vec,b.m_Vec,plane);
    r_SetWorldClipPosition(out.m_Vec,a.m_Vec,b.m_Vec,plane,t);
    r_InterpolateFullbrite(out,a,b,t);
    // Projection fills RHW; specular at +0x14 stays untouched.
}
static void r_IntersectPanning(WorldLMVertex &out, const WorldLMVertex &a,
    const WorldLMVertex &b, WorldClipPlane plane)
{
    float t=r_WorldClipParameter(a.pos,b.pos,plane);
    r_SetWorldClipPosition(out.pos,a.pos,b.pos,plane,t);
    r_InterpolatePanning(out,a,b,t);
}

template<class V, class Intersect>
static int r_ClipWorldList(V *&vertices, int &count, V *&output,
    WorldClipPlane plane, Intersect intersect)
{
    int i;
    ++g_nClipTests;
    int inside[50]; // Native per-plane classification table; capacity also in polyclip.h.
    int insideCount=0;
    for(i=0; i<count; ++i)
    {
        inside[i]=r_WorldClipInside(r_WorldPosition(vertices[i]),plane);
        insideCount+=inside[i];
    }
    if(insideCount==0) return 0;
    if(insideCount==count) return 1;

    V *firstOutput=output;
    for(i=0; i<count; ++i)
    {
        int previous=(i==0)?count-1:i-1;
        V &prev=vertices[previous];
        V &cur=vertices[i];
        int prevInside=inside[previous];
        int curInside=inside[i];
        if(prevInside) *output++=prev;
        if(prevInside!=curInside) intersect(*output++,prev,cur,plane);
    }
    vertices=firstOutput;
    count=(int)(output-firstOutput);
    // polyclip.h and the target skip a further N-record arena span.
    output+=count;
    return 1;
}

static int r_ClipFullbrite(TLVertex *&v, int &n, TLVertex *&out)
{
    if((g_ClipMask&0x01) && !r_ClipWorldList(v,n,out,WORLD_CLIP_NEAR,r_IntersectFullbrite)) return 0;
    if((g_ClipMask&0x04) && !r_ClipWorldList(v,n,out,WORLD_CLIP_LEFT,r_IntersectFullbrite)) return 0;
    if((g_ClipMask&0x08) && !r_ClipWorldList(v,n,out,WORLD_CLIP_TOP,r_IntersectFullbrite)) return 0;
    if((g_ClipMask&0x10) && !r_ClipWorldList(v,n,out,WORLD_CLIP_RIGHT,r_IntersectFullbrite)) return 0;
    if((g_ClipMask&0x20) && !r_ClipWorldList(v,n,out,WORLD_CLIP_BOTTOM,r_IntersectFullbrite)) return 0;
    if((g_ClipMask&0x02) && !r_ClipWorldList(v,n,out,WORLD_CLIP_FAR,r_IntersectFullbrite)) return 0;
    return 1;
}
static int r_ClipPanning(WorldLMVertex *&v, int &n, WorldLMVertex *&out)
{
    if((g_ClipMask&0x01) && !r_ClipWorldList(v,n,out,WORLD_CLIP_NEAR,r_IntersectPanning)) return 0;
    if((g_ClipMask&0x04) && !r_ClipWorldList(v,n,out,WORLD_CLIP_LEFT,r_IntersectPanning)) return 0;
    if((g_ClipMask&0x08) && !r_ClipWorldList(v,n,out,WORLD_CLIP_TOP,r_IntersectPanning)) return 0;
    if((g_ClipMask&0x10) && !r_ClipWorldList(v,n,out,WORLD_CLIP_RIGHT,r_IntersectPanning)) return 0;
    if((g_ClipMask&0x20) && !r_ClipWorldList(v,n,out,WORLD_CLIP_BOTTOM,r_IntersectPanning)) return 0;
    if((g_ClipMask&0x02) && !r_ClipWorldList(v,n,out,WORLD_CLIP_FAR,r_IntersectPanning)) return 0;
    return 1;
}

#ifdef D3D_SDK242
#define MAT_USCALE uScale
#define MAT_VSCALE vScale
#else
#define MAT_USCALE g_TextureUVScale[0][0]
#define MAT_VSCALE g_TextureUVScale[0][1]
#endif
#ifndef D3D_SDK242
// The world-poly transform/clip/project helper of the dual-pass unit (d3d_world_lightmap_dualpass.cpp), inlined here.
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

    if(!d3d_ClipPolygon(g_ClipMask, ppVertices, pnVertices))
        return 0;

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        ProjectVertexToScreen(pVert, pParams);
        ++pVert;
    }
    return 1;
}
#endif
// OURS role label for 0x3b0a0: fullbrite/base pass, FVF 0x1c4, triangle fan. The clip path is the shared
// inline d3d_ClipPolygon (d3d_clipper.h) with its six clippers, as in the native body.
int r_DrawFullbriteBasePoly(WorldPoly *pPoly)
{
    TLVertex localVertices[64]; // 0x50e0 is a no-op constructor in the image.
    TLVertex *vertices, *pCur;
    int count, i;
    SPolyVertex *source;
    unsigned int n;
    DVector *position;
    float u, v;
#ifdef D3D_SDK242
    RTexture *bound=g_pBoundTextures[g_NormalTextureStage];
    float uScale=bound->m_UScale, vScale=bound->m_VScale;
#endif

    pCur=localVertices;
    source=pPoly->m_Vertices;
    for(n=pPoly->m_nVertices; n>0; --n)
    {
        position=source->m_pPos;
        pCur->m_Vec.x=position->x;
        pCur->m_Vec.y=position->y;
        pCur->m_Vec.z=position->z;
        pCur->color=*(uint32 *)&g_FrameLightColorPacked;
        u=source->U*MAT_USCALE;
        v=MAT_VSCALE*source->V;
        pCur->tu=u;
        pCur->tv=v;
        // RHW is filled by projection; the +0x14 specular field stays untouched.
        ++pCur;
        ++source;
    }
#ifndef D3D_SDK242
    vertices=localVertices;
    count=pPoly->m_nVertices;
    if(!TransformClipProject(&vertices,&count,&g_ViewParams,0))
        return 0;
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
        (LPVOID)vertices,count,D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
    return 1;
#else
    vertices=localVertices;
    count=pPoly->m_nVertices;
    if(!g_ClipMask)
    {
        pCur=vertices;
        for(i=count; i; --i)
        {
            pCur->rhw=MatVMul_InPlace_H(&g_ViewParams.m_FullTransform,&pCur->m_Vec);
            ++pCur;
        }
    }
    else
    {
        pCur=vertices;
        for(i=count; i; --i)
        {
            r_TransformFlatClipVertex(pCur,&g_ViewParams);
            ++pCur;
        }
        if(!d3d_ClipPolygon(g_ClipMask,&vertices,&count))
            return 0;
        pCur=vertices;
        for(i=count; i; --i)
        {
            ProjectVertexToScreen(pCur,&g_ViewParams);
            ++pCur;
        }
    }
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
        (LPVOID)vertices,count,D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
    return 1;
#endif
}

// OURS role label for 0x3c3f0: single-pass panning/lightmapped pass,
// FVF 0x244, triangle fan. The B2 body prints the four UV transform values.
int r_DrawSinglePassPanningPoly(WorldPoly *pPoly)
{
    int i;
    WorldLMVertex localVertices[64]; // 0x50e0 is a no-op constructor in the image.
    int count=pPoly->m_nVertices;
    WorldLMVertex *vertices=localVertices;
    SPolyVertex *source=pPoly->m_Vertices;
    for(i=0; i<count; ++i,++source,++vertices)
    {
        DVector *position=source->m_pPos;
        vertices->pos=*position;
        // Input and output colors are BGRA. The three tables are R,G,B indexed,
        // while output byte order is B,G,R,A (instruction sequence 0x3c448-0x3c475).
        uint8 *diffuse=(uint8 *)&vertices->diffuse;
        diffuse[0]=g_LightScaleMaps[2][source->BGRA[0]];
        diffuse[1]=g_LightScaleMaps[1][source->BGRA[1]];
        diffuse[2]=g_LightScaleMaps[0][source->BGRA[2]];
        diffuse[3]=g_FrameByte_52a14;
        vertices->u=source->U;
        vertices->v=source->V;
        vertices->lmu=(position->x+g_PanningSkyUOffset)*g_PanningSkyUScale;
        vertices->lmv=(position->z+g_PanningSkyVOffset)*g_PanningSkyVScale;
    }
    vertices=localVertices;
    g_pStruct->CPrint("X: %.3f, Y: %.3f, SX: %.7f, SY: %.7f",
        g_PanningSkyUOffset,g_PanningSkyVOffset,g_PanningSkyUScale,g_PanningSkyVScale);
    d3d_ApplyWorldPolyLights(pPoly,vertices);

    if(g_ClipMask)
    {
        for(i=0; i<count; ++i)
            r_TransformFlatClipVertex((TLVertex *)&vertices[i],&g_ViewParams);
        WorldLMVertex *clipOutput=g_pWorldLMClipVerts;
        if(!r_ClipPanning(vertices,count,clipOutput)) return 0;
        for(i=0; i<count; ++i)
            ProjectVertexToScreen((TLVertex *)&vertices[i],&g_ViewParams);
    }
    else
    {
        for(i=0; i<count; ++i)
            vertices[i].rhw=MatVMul_InPlace_H(&g_ViewParams.m_FullTransform,&vertices[i].pos);
    }

    Surface *surface=*(Surface **)((uint8 *)pPoly+0x10);
    r_BindPanningTexture(surface->texture,g_NormalTextureStage);
#ifdef D3D_SDK242
    float uScale=g_pBoundTextures[g_NormalTextureStage]->m_UScale;
    float vScale=g_pBoundTextures[g_NormalTextureStage]->m_VScale;
#else
    // The B2 path uses the current scales even when loading a texture fails.
    float uScale=g_TextureUVScale[0][0], vScale=g_TextureUVScale[0][1];
#endif
    for(i=0; i<count; ++i)
    {
        vertices[i].u*=uScale;
        vertices[i].v*=vScale;
    }
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x244,
        (LPVOID)vertices,count,D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
    return 1;
}
