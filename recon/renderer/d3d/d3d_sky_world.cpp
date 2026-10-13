// OURS: binary-guided reconstruction of B2 d3d.ren 0x1a448-0x1b93d (5,366 bytes).
// B2.0 is byte-identical over this extent. The SDK 24.2a call-linked comparator is 0x19cf8,
// a materially older implementation; this source follows B2's algorithm and is unproven.
#include "r_slots.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include "d3d_clipper.h"
#include <stddef.h>

struct SharedTexture;
struct SPolyVertex
{
    DVector *m_pPos;
    float U, V, LMU, LMV;
    uint8 BGRA[4];
};
struct WorldPoly
{
    uint32 m_Unknown00[16];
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
extern void d3d_GetPolyVertices(WorldPoly *, SPolyVertex **, int *);
extern void d3d_ApplyGouraudPolyLights(WorldPoly *, TLVertex *, int);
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

#ifdef D3D_SDK242
    // SDK reads separate normal-stage scales after either bind path.
    // Native stores node+18 U to4954c and node+1c V to49548.
    textureUScale=g_NormalTextureUScale;
    textureVScale=g_NormalTextureVScale;
#else
    // B2 projection reads the fixed stage-zero pair53550/53554,
    // even when ShowSkySplits bypasses a texture bind.
    textureUScale=g_TextureUVScale[0][0];
    textureVScale=g_TextureUVScale[0][1];
#endif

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
