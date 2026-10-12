// Recovered ordinary source (written-unproven) for the d3d.ren 2.1 single-pass lightmapped world polygon unit:
// d3d_BuildWorldLightmapVertex 0x37760 and d3d_UpdateWorldLightmapUVs 0x37830 (static helpers: register arguments,
// called only from 0x37b60), then r_ReallyDrawSinglePassLMPoly 0x37b60 (13,483 bytes). Native facts: the two helpers'
// constant packets (0x591c0, 0x591c8) precede the body's (0x59238), so they are defined first; they stay out of line
// because the body has already spent its inline budget on the two clip expansions. The body is the fullbrite pass
// (d3d_world_material.cpp) on 0x24-byte lightmapped vertices: build the vertices, transform + clip + project (or the
// unclipped homogeneous transform), bind the lightmap (dynamic page, else the cached one; a clipped polygon whose
// dynamic page was just built is rebuilt from the source vertices with the new lightmap UVs and clipped again), bind
// the texture, scale the stage-0 UVs and draw a fan. Names, views and packaging are OURS; offsets are measured.
// Known residual of the (unproven) body: ICL keeps our first d3d_ClipLMPolygon call out of line, while the native
// expands both clip passes, the texture bind and the colour interpolation inline and leaves only the array
// constructor and the two helpers as calls; probes (hand-expanded passes, a macro dispatcher, helper placement,
// -O2) move which inline candidates fit but have not reproduced the native set.
#include "r_slots.h"
#include "3d_ops.h"
#include "matrix_ops.h"

struct SharedTexture;
struct LMPoly;
struct FramePackedColor { uint8 b, g, r, a; };

// OURS view of ViewParams: the full transform (+0x1dc) and the projection terms (+0x21c..+0x230).
struct ViewParams
{
    uint8 m_Unknown000[0x1dc];
    DMatrix m_FullTransform;            // +0x1dc
    float m_ProjXScale, m_ProjXOffset;  // +0x21c, +0x220
    float m_ProjYScale, m_ProjYOffset;  // +0x224, +0x228
    float m_ProjZScale, m_ProjZOffset;  // +0x22c, +0x230
};

struct LMSurface
{
    uint8 m_Unknown00[0x24];
    DVector m_LMVecs[3];                // +0x24, +0x30, +0x3c
    SharedTexture *m_pTexture;          // +0x48
};
struct SPolyVertex
{
    DVector *m_pPoint;                  // +0x00
    float m_U, m_V;                     // +0x04, +0x08
    float m_LMU, m_LMV;                 // +0x0c, +0x10
    uint8 m_Color[4];                   // +0x14
};
struct WorldPoly
{
    uint8 m_Unknown00[0x10];
    LMSurface *m_pSurface;              // +0x10
    uint32 m_Unknown14;
    void *m_pLightLinks;                // +0x18 (dynamic lights touching the polygon)
    uint32 m_Unknown1c;
    DVector m_LightmapOrigin;           // +0x20
    uint8 m_Unknown2c[0x14];
    WORD m_nVertices;                   // +0x40
    WORD m_nExtraVertices;              // +0x42
    SPolyVertex m_Vertices[1];          // +0x44
};

// The 0x24-byte FVF 0x244 vertex (position, rhw, diffuse, texture UV, lightmap UV) with the clip interpolation of its
// extra fields: UVs linearly, colour bytes truncated (the native sets the x87 rounding to chop for each byte).
struct WorldLMVertex
{
public:
    static void ClipExtra(WorldLMVertex *pPrev, WorldLMVertex *pCur, WorldLMVertex *pOut, float t)
    {
        pOut->m_U = pPrev->m_U + t * (pCur->m_U - pPrev->m_U);
        pOut->m_V = pPrev->m_V + t * (pCur->m_V - pPrev->m_V);
        pOut->m_LMU = pPrev->m_LMU + t * (pCur->m_LMU - pPrev->m_LMU);
        pOut->m_LMV = pPrev->m_LMV + t * (pCur->m_LMV - pPrev->m_LMV);
        pOut->rgb.r = (uint8)(pPrev->rgb.r + t * (pCur->rgb.r - pPrev->rgb.r));
        pOut->rgb.g = (uint8)(pPrev->rgb.g + t * (pCur->rgb.g - pPrev->rgb.g));
        pOut->rgb.b = (uint8)(pPrev->rgb.b + t * (pCur->rgb.b - pPrev->rgb.b));
        pOut->rgb.a = (uint8)(pPrev->rgb.a + t * (pCur->rgb.a - pPrev->rgb.a));
    }

    DVector m_Vec;                      // +0x00
    float rhw;                          // +0x0c
    union
    {
        TLRGB rgb;
        uint32 color;                   // +0x10
    };
    float m_U, m_V;                     // +0x14, +0x18
    float m_LMU, m_LMV;                 // +0x1c, +0x20
};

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

extern ViewParams g_ViewParams;                   // 0x1005255c
extern uint32 g_ClipMask;                         // 0x10052554
extern float g_NearZ, g_FarZ;                     // 0x100525e4, 0x100525ec
extern int g_nClipTests;                          // 0x100529f8
extern int g_nWorldPoliesDrawn;                   // 0x10052a10
extern FramePackedColor g_FrameLightColorPacked;  // 0x10052a18
extern WorldLMVertex *g_pWorldLMClipVerts;        // 0x10054f10
extern LPDIRECT3DDEVICE3 g_pD3DDevice;
extern RenderStruct *g_pStruct;
extern RTexture *g_pBoundTextures[2];             // 0x10053560
extern int g_nTextureChanges;
extern WORD g_CurFrameCode;                       // 0x10052a5c
extern DLink g_Textures;
extern int g_NormalTextureStage;                  // 0x1005307c
#ifdef D3D_SDK242
extern float g_LightmapUVScale[2];
extern float g_NormalTextureUScale, g_NormalTextureVScale;
#define LM_UV_SCALE_U g_LightmapUVScale[0]
#define LM_UV_SCALE_V g_LightmapUVScale[1]
#else
extern float g_TextureUVScale[2][2];              // 0x10053550
#define LM_UV_SCALE_U g_TextureUVScale[1][0]
#define LM_UV_SCALE_V g_TextureUVScale[1][1]
#endif

extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
extern int d3d_BindLightmap(LMPoly *);
extern int r_BindCachedLightmap(WorldPoly *pPoly);  // B2 0xc6c0
extern void r_QueueFlatPoly(WorldPoly *);
#ifndef D3D_SDK242
extern RTexture *d3d_LoadTexture(SharedTexture *, uint32, uint32);
#endif

// The six frustum clippers and the flag dispatcher of d3d_clipper.h on the lightmapped vertex, clipping into the
// world lightmap scratch (g_pWorldLMClipVerts).
#define T WorldLMVertex
#define NEARTEST(v)		(!((v).z < g_NearZ))
#define FARTEST(v)		(!((v).z > g_FarZ))
#define LEFTTEST(v)		(!(-(v).z >= (v).x))
#define TOPTEST(v)		(!((v).y >= (v).z))
#define RIGHTTEST(v)	(!((v).x >= (v).z))
#define BOTTOMTEST(v)	(!(-(v).z >= (v).y))
#define DONEARCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		t = (g_NearZ - pt1.z) / (pt2.z - pt1.z); \
		vOut.x = pt1.x + t * (pt2.x - pt1.x); \
		vOut.y = pt1.y + t * (pt2.y - pt1.y); \
		vOut.z = g_NearZ; \
	}
#define DOFARCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		t = (g_FarZ - pt1.z) / (pt2.z - pt1.z); \
		vOut.x = pt1.x + t * (pt2.x - pt1.x); \
		vOut.y = pt1.y + t * (pt2.y - pt1.y); \
		vOut.z = g_FarZ; \
	}
#define DOLEFTCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		float z; \
		t = -(pt1.x + pt1.z) / ((pt2.x - pt1.x) + pt2.z - pt1.z); \
		vOut.y = pt1.y + t * (pt2.y - pt1.y); \
		z = pt1.z + t * (pt2.z - pt1.z); \
		vOut.z = z; \
		vOut.x = -z; \
	}
#define DOTOPCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		float z; \
		t = -(pt1.y - pt1.z) / ((pt2.y - pt1.y) - pt2.z + pt1.z); \
		vOut.x = pt1.x + t * (pt2.x - pt1.x); \
		z = pt1.z + t * (pt2.z - pt1.z); \
		vOut.z = z; \
		vOut.y = z; \
	}
#define DORIGHTCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		float z; \
		t = -(pt1.x - pt1.z) / ((pt2.x - pt1.x) - pt2.z + pt1.z); \
		vOut.y = pt1.y + t * (pt2.y - pt1.y); \
		z = pt1.z + t * (pt2.z - pt1.z); \
		vOut.z = z; \
		vOut.x = z; \
	}
#define DOBOTTOMCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		float z; \
		t = -(pt1.y + pt1.z) / ((pt2.y - pt1.y) + pt2.z - pt1.z); \
		vOut.x = pt1.x + t * (pt2.x - pt1.x); \
		z = pt1.z + t * (pt2.z - pt1.z); \
		vOut.z = z; \
		vOut.y = -z; \
	}

inline int ClipNear(T *pUnused, T *&pVerts, int &nVerts, T *&pOut)
{
	++g_nClipTests;
	#define CLIPTEST NEARTEST
	#define DOCLIP DONEARCLIP
	#include "polyclip.h"
	#undef CLIPTEST
	#undef DOCLIP
	return 1;
}
inline int ClipLeft(T *pUnused, T *&pVerts, int &nVerts, T *&pOut)
{
	++g_nClipTests;
	#define CLIPTEST LEFTTEST
	#define DOCLIP DOLEFTCLIP
	#include "polyclip.h"
	#undef CLIPTEST
	#undef DOCLIP
	return 1;
}
inline int ClipTop(T *pUnused, T *&pVerts, int &nVerts, T *&pOut)
{
	++g_nClipTests;
	#define CLIPTEST TOPTEST
	#define DOCLIP DOTOPCLIP
	#include "polyclip.h"
	#undef CLIPTEST
	#undef DOCLIP
	return 1;
}
inline int ClipRight(T *pUnused, T *&pVerts, int &nVerts, T *&pOut)
{
	++g_nClipTests;
	#define CLIPTEST RIGHTTEST
	#define DOCLIP DORIGHTCLIP
	#include "polyclip.h"
	#undef CLIPTEST
	#undef DOCLIP
	return 1;
}
inline int ClipBottom(T *pUnused, T *&pVerts, int &nVerts, T *&pOut)
{
	++g_nClipTests;
	#define CLIPTEST BOTTOMTEST
	#define DOCLIP DOBOTTOMCLIP
	#include "polyclip.h"
	#undef CLIPTEST
	#undef DOCLIP
	return 1;
}
inline int ClipFar(T *pUnused, T *&pVerts, int &nVerts, T *&pOut)
{
	++g_nClipTests;
	#define CLIPTEST FARTEST
	#define DOCLIP DOFARCLIP
	#include "polyclip.h"
	#undef CLIPTEST
	#undef DOCLIP
	return 1;
}
#undef T

inline int d3d_ClipLMPolygon(uint32 flags, WorldLMVertex **ppVerts, int *pnVerts)
{
	WorldLMVertex *pVerts, *pOut;
	int nVerts;
	WorldLMVertex *pUnusedNear, *pUnusedLeft, *pUnusedTop, *pUnusedRight, *pUnusedBottom, *pUnusedFar;

	nVerts = *pnVerts;
	pOut = g_pWorldLMClipVerts;
	pVerts = *ppVerts;

	if((flags & 1) && !ClipNear((WorldLMVertex*)&pUnusedNear, pVerts, nVerts, pOut))
		return 0;
	if((flags & 4) && !ClipLeft((WorldLMVertex*)&pUnusedLeft, pVerts, nVerts, pOut))
		return 0;
	if((flags & 8) && !ClipTop((WorldLMVertex*)&pUnusedTop, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x10) && !ClipRight((WorldLMVertex*)&pUnusedRight, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x20) && !ClipBottom((WorldLMVertex*)&pUnusedBottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & 2) && !ClipFar((WorldLMVertex*)&pUnusedFar, pVerts, nVerts, pOut))
		return 0;

	*ppVerts = pVerts;
	*pnVerts = nVerts;
	return 1;
}

// ProjectVertexToScreen (project_screen.cpp) on the lightmapped vertex, expanded inline here.
inline void r_ProjectLMVertex(WorldLMVertex *pVert, ViewParams *pParams)
{
    float reciprocalZ = 1.0f / pVert->m_Vec.z;
    pVert->rhw = reciprocalZ;
    pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_ProjXScale + pVert->m_Vec.z * pParams->m_ProjXOffset) * reciprocalZ;
    pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_ProjYScale + pVert->m_Vec.z * pParams->m_ProjYOffset) * reciprocalZ;
    pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_ProjZScale + pParams->m_ProjZOffset) * reciprocalZ;
}

// B2 0x37760: copy position, frame light colour and texture UVs, and compute the lightmap UVs from the surface's
// lightmap vectors relative to the polygon's lightmap origin.
static void d3d_BuildWorldLightmapVertex(WorldPoly *pPoly, WorldLMVertex *pOut, SPolyVertex *pSource, long count)
{
    for (; count > 0; --count)
    {
        pOut->m_Vec.x = pSource->m_pPoint->x;
        pOut->m_Vec.y = pSource->m_pPoint->y;
        pOut->m_Vec.z = pSource->m_pPoint->z;
        pOut->color = *(uint32 *)&g_FrameLightColorPacked;
        float u = pSource->m_U, v = pSource->m_V;
        pOut->m_U = u;
        pOut->m_V = v;
        float dx = pSource->m_pPoint->x - pPoly->m_LightmapOrigin.x;
        float dy = pSource->m_pPoint->y - pPoly->m_LightmapOrigin.y;
        float dz = pSource->m_pPoint->z - pPoly->m_LightmapOrigin.z;
        pOut->m_LMU = ((dx * pPoly->m_pSurface->m_LMVecs[0].x + dy * pPoly->m_pSurface->m_LMVecs[0].y + dz * pPoly->m_pSurface->m_LMVecs[0].z) * 0.05f + 0.5f) * LM_UV_SCALE_U;
        pOut->m_LMV = ((dx * pPoly->m_pSurface->m_LMVecs[1].x + dy * pPoly->m_pSurface->m_LMVecs[1].y + dz * pPoly->m_pSurface->m_LMVecs[1].z) * 0.05f + 0.5f) * LM_UV_SCALE_V;
        ++pSource;
        ++pOut;
    }
}

// B2 0x37830: the lightmap UVs only (positions, colour and texture UVs are already in place).
static void d3d_UpdateWorldLightmapUVs(WorldPoly *pPoly, WorldLMVertex *pOut, SPolyVertex *pSource, long count)
{
    for (; count > 0; --count)
    {
        DVector *p = pSource->m_pPoint;
        float dx = p->x - pPoly->m_LightmapOrigin.x;
        float dy = p->y - pPoly->m_LightmapOrigin.y;
        float dz = p->z - pPoly->m_LightmapOrigin.z;
        pOut->m_LMU = ((dx * pPoly->m_pSurface->m_LMVecs[0].x + dy * pPoly->m_pSurface->m_LMVecs[0].y + dz * pPoly->m_pSurface->m_LMVecs[0].z) * 0.05f + 0.5f) * LM_UV_SCALE_U;
        pOut->m_LMV = ((dx * pPoly->m_pSurface->m_LMVecs[1].x + dy * pPoly->m_pSurface->m_LMVecs[1].y + dz * pPoly->m_pSurface->m_LMVecs[1].z) * 0.05f + 0.5f) * LM_UV_SCALE_V;
        ++pSource;
        ++pOut;
    }
}

#ifndef D3D_SDK242
// The texture bind of the world passes (d3d_world_cached.cpp, d3d_panning_sky.cpp), expanded inline.
inline RTexture *r_FindStageTexture(SharedTexture *pShared, int stage)
{
    RTexture *pCur;
    for(pCur=pShared->m_pRenderData;pCur;pCur=pCur->m_pNext)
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
    RTexture *pTexture;
    if(pTexture=r_FindStageTexture(pShared,stage))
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
#define r_BindPolyTexture(pShared, stage)	r_BindCachedTexture(pShared, stage)
#define POLY_USCALE g_TextureUVScale[0][0]
#define POLY_VSCALE g_TextureUVScale[0][1]
#else
// SDK 24.2a: the dispatch unit's out-of-line bind and the normal-stage scale globals.
extern int d3d_BindWorldTexture(SharedTexture *, int);
#define r_BindPolyTexture(pShared, stage)	d3d_BindWorldTexture(pShared, stage)
#define POLY_USCALE g_NormalTextureUScale
#define POLY_VSCALE g_NormalTextureVScale
#endif

int r_ReallyDrawSinglePassLMPoly(WorldPoly *pPoly)
{
    WorldLMVertex localVertices[64];
    WorldLMVertex *vertices, *pCur;
    int count, i;
    SPolyVertex *source;
    unsigned int n;
    DVector *position;

    pCur=localVertices;
    source=pPoly->m_Vertices;
    for(n=pPoly->m_nVertices; n>0; --n)
    {
        position=source->m_pPoint;
        pCur->m_Vec.x=position->x;
        pCur->m_Vec.y=position->y;
        pCur->m_Vec.z=position->z;
        pCur->color=*(uint32 *)&g_FrameLightColorPacked;
        pCur->m_U=source->m_U;
        pCur->m_V=source->m_V;
        pCur->m_LMU=source->m_LMU;
        pCur->m_LMV=source->m_LMV;
        ++pCur;
        ++source;
    }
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
            r_TransformFlatClipVertex((TLVertex *)pCur,&g_ViewParams);
            ++pCur;
        }
        if(!d3d_ClipLMPolygon(g_ClipMask,&vertices,&count))
            return 0;
        pCur=vertices;
        for(i=count; i; --i)
        {
            r_ProjectLMVertex(pCur,&g_ViewParams);
            ++pCur;
        }
    }

    if(!pPoly->m_pLightLinks)
    {
        if(!r_BindCachedLightmap(pPoly))
        {
            r_QueueFlatPoly(pPoly);
            return 0;
        }
    }
    else if(!d3d_BindLightmap((LMPoly *)pPoly))
    {
        if(!r_BindCachedLightmap(pPoly))
        {
            r_QueueFlatPoly(pPoly);
            return 0;
        }
    }
    else if(vertices!=localVertices)
    {
        // Clipped: rebuild from the source vertices with the new lightmap UVs and clip again.
        vertices=localVertices;
        count=pPoly->m_nVertices;
        d3d_BuildWorldLightmapVertex(pPoly,localVertices,pPoly->m_Vertices,count);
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
                r_TransformFlatClipVertex((TLVertex *)pCur,&g_ViewParams);
                ++pCur;
            }
            if(!d3d_ClipLMPolygon(g_ClipMask,&vertices,&count))
                return 0;
            pCur=vertices;
            for(i=count; i; --i)
            {
                r_ProjectLMVertex(pCur,&g_ViewParams);
                ++pCur;
            }
        }
    }
    else
    {
        d3d_UpdateWorldLightmapUVs(pPoly,vertices,pPoly->m_Vertices,count);
    }

    r_BindPolyTexture(pPoly->m_pSurface->m_pTexture,g_NormalTextureStage);
    pCur=vertices;
    for(i=count; i; --i)
    {
        pCur->m_U*=POLY_USCALE;
        pCur->m_V*=POLY_VSCALE;
        ++pCur;
    }
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,0x244,(LPVOID)vertices,count,0x1c);
    ++g_nWorldPoliesDrawn;
    return 1;
}
