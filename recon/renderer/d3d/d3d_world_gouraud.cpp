// Recovered ordinary source proposal for Blood II 2.1 d3d.ren RVA 0x22ae4 (5,617 bytes).
// Function label and field labels are OURS; algorithm is binary-guided and remains unproven.
// Caller evidence: r_DrawGouraudPolies dequeues a WorldPoly and installs that item's clip mask.
#include "r_slots.h"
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
struct ViewParams { uint8 m_Unknown00[0x22c]; };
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
struct GouraudTextureNode
{
    DLink m_Link;
    WORD m_Width, m_Height;
    SharedTexture *m_pSharedTexture;
    WORD m_bFullbrite, m_b8Bit;
    RTexture m_Texture;
};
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
extern ViewParams g_ViewParams;
extern TLVertex *g_pClipVerts;
extern LPDIRECT3DDEVICE3 g_pD3DDevice;
extern uint8 g_LightScaleMaps[3][256];
extern FramePackedColor g_FrameLightColorPacked;
extern uint8 g_FrameByte_52a14;
extern int d3d_BindWorldTexture(SharedTexture *, int);
#ifndef D3D_SDK242
extern float g_TextureUVScale[2][2];
#endif
extern void r_ReallyDrawFlatPoly(WorldPoly *);
extern void d3d_GetPolyVertices(WorldPoly *, SPolyVertex **, int *);
// OURS: descriptive declaration of the distinct 32-byte Gouraud-light helper at B2 RVA 0x9000.
extern void d3d_ApplyGouraudPolyLights(WorldPoly *, TLVertex *, int);
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);

struct GouraudLightLink { GouraudLightLink *m_pNext; void *m_pLight; };
struct GouraudPlane { DVector m_Normal; float m_Distance; };
struct GouraudSurfaceView
{
    uint8 m_Unknown00[0x48];
    SharedTexture *m_pTexture;
    GouraudPlane *m_pPlane;
};
struct GouraudLight
{
    uint8 m_Unknown00[0x30];
    uint8 m_Red, m_Green, m_Blue;
    uint8 m_Unknown33[5];
    DVector m_Position;
    uint8 m_Unknown44[0xe4];
    float m_Radius;
};

// Binary-guided body for B2 RVA 0x9000. The supplied third argument is not read;
// the loop count comes from WorldPoly +0x40. Field labels are OURS.
// Native forms each light's contribution as c - (255 - c) in floating point
// (fsubr 255.0 / fsubp at 0x9099..0x90b7), the LT1 light-colour convention of the
// strict d3d_CalcLightAdd: colours below 128 darken.
void d3d_ApplyGouraudPolyLights(WorldPoly *pPoly, TLVertex *pVertices, int unusedCount)
{
    GouraudLightLink *pLink = *(GouraudLightLink **)((uint8 *)pPoly + 0x18);
    GouraudPlane *pPlane;
    (void)unusedCount;
    for(; pLink; pLink=pLink->m_pNext)
    {
        GouraudLight *pLight=(GouraudLight *)pLink->m_pLight;
        float lightX, lightY, lightZ;
        float red, green, blue;
        float planeDistance, invRadius, radiusSquared;
        int i;

        ++g_nLightTests;
        lightX=pLight->m_Position.x;
        lightY=pLight->m_Position.y;
        lightZ=pLight->m_Position.z;
        pPlane=(*(GouraudSurfaceView **)((uint8 *)pPoly + 0x10))->m_pPlane;
        planeDistance=lightX*pPlane->m_Normal.x + lightY*pPlane->m_Normal.y +
            lightZ*pPlane->m_Normal.z - pPlane->m_Distance;
        red=(float)pLight->m_Red - (255.0f - (float)pLight->m_Red);
        green=(float)pLight->m_Green - (255.0f - (float)pLight->m_Green);
        blue=(float)pLight->m_Blue - (255.0f - (float)pLight->m_Blue);
        if(planeDistance<0.0f)
            planeDistance=-planeDistance;
        if(planeDistance>=pLight->m_Radius)
            continue;
        invRadius=1.0f/pLight->m_Radius;
        radiusSquared=pLight->m_Radius*pLight->m_Radius;
        for(i=0;i<pPoly->m_nVertices;++i)
        {
            TLVertex *pVertex=(TLVertex *)((uint8 *)pVertices+i*0x20);
            float dx=pVertex->m_Vec.x-lightX;
            float dy=pVertex->m_Vec.y-lightY;
            float dz=pVertex->m_Vec.z-lightZ;
            float distanceSquared=dx*dx+dy*dy+dz*dz;
            if(distanceSquared<radiusSquared)
            {
                float attenuation=1.0f-sqrt(distanceSquared)*invRadius;
                uint8 *color=(uint8 *)&pVertex->color;
                int red8=color[2]+(int)(attenuation*red);
                int green8=color[1]+(int)(attenuation*green);
                int blue8=color[0]+(int)(attenuation*blue);
                color[2]=(uint8)(red8<0?0:(red8>255?255:red8));
                color[1]=(uint8)(green8<0?0:(green8>255?255:green8));
                color[0]=(uint8)(blue8<0?0:(blue8>255?255:blue8));
            }
        }
    }
}

// OURS: seed-derived six-plane clipping context replaces the factorized
// generic helper group. Mixed intersections write only position/UV/diffuse,
// retaining native untouched rhw/specular; SDK uses external plane routines.
#ifdef D3D_SDK242
extern int ClipNear(TLVertex *,TLVertex *&,int &,TLVertex *&);
extern int ClipLeft(TLVertex *,TLVertex *&,int &,TLVertex *&);
extern int ClipTop(TLVertex *,TLVertex *&,int &,TLVertex *&);
extern int ClipRight(TLVertex *,TLVertex *&,int &,TLVertex *&);
extern int ClipBottom(TLVertex *,TLVertex *&,int &,TLVertex *&);
extern int ClipFar(TLVertex *,TLVertex *&,int &,TLVertex *&);
#else
extern float g_NearZ, g_FarZ;
// Inside tests (point in camera space; the frustum planes are x = +-z, y = +-z).
#define NEARTEST(v)		(!((v).z < g_NearZ))
#define FARTEST(v)		(!((v).z > g_FarZ))
#define LEFTTEST(v)		(!(-(v).z >= (v).x))
#define TOPTEST(v)		(!((v).y >= (v).z))
#define RIGHTTEST(v)	(!((v).x >= (v).z))
#define BOTTOMTEST(v)	(!(-(v).z >= (v).y))

// Intersections: t along pt1 -> pt2, written into the output vertex's position.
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

#define R_GOURAUD_CLIP_BLOCK(TEST, INTERSECT) \
{ \
    ++g_nClipTests; \
int bInside[50], *pInside; \
uint32 nInside=0;  \
TLVertex *pPrev, *pCur, *pEnd, *pOldOut;  \
int iPrev, iCur;	 \
float t;  \
 \
pCur = pVerts; \
pEnd = pCur + nVerts; \
pInside = bInside; \
while(pCur != pEnd) \
{ \
	*pInside = TEST(pCur->m_Vec); \
	nInside += *pInside; \
	++pInside; \
	++pCur; \
}  \
  \
if( nInside == 0 )  \
{  \
	return;  \
}  \
else if( nInside != nVerts )  \
{        \
	pOldOut = pOut;  \
 \
	iPrev = nVerts - 1;  \
	pPrev = pVerts + iPrev;  \
	for( iCur=0; iCur < nVerts; iCur++ )  \
	{  \
		pCur = pVerts + iCur;  \
 \
		if( bInside[iPrev] )  \
			*pOut++ = *pPrev;  \
 \
		if( bInside[iPrev] != bInside[iCur] )  \
		{  \
			INTERSECT(pPrev->m_Vec, pCur->m_Vec)  \
 \
			TLVertex::ClipExtra(pPrev, pCur, pOut, t); \
		  \
			++pOut;  \
		}  \
	  \
		iPrev = iCur;  \
		pPrev = pCur;  \
	}  \
 \
	nVerts = pOut - pOldOut;  \
	pVerts = pOldOut;  \
	pOut += nVerts; \
} \
}
#endif


// OURS role label: render one queued, vertex-lit world polygon with its normal texture.
void r_DrawTexturedGouraudWorldPoly(WorldPoly *pPoly)
{
    TLVertex localVertices[40]; // Target's no-op array construction count is 0x28.
    TLVertex *vertices=localVertices;
    SPolyVertex *source;
    int count, i;
    uint8 *color;
    Surface *surface;
    RTexture *texture;
    int textureBound;

    d3d_GetPolyVertices(pPoly,&source,&count);
    for(i=0;i<count;++i,++source,++vertices)
    {
        vertices->m_Vec=*source->m_pPos;
        color=(uint8 *)&vertices->color;
        color[0]=g_LightScaleMaps[2][source->BGRA[0]];
        color[1]=g_LightScaleMaps[1][source->BGRA[1]];
        color[2]=g_LightScaleMaps[0][source->BGRA[2]];
        color[3]=g_FrameByte_52a14;
        vertices->tu=source->U;
        vertices->tv=source->V;
    }
    vertices=localVertices;
    d3d_ApplyGouraudPolyLights(pPoly,vertices,count);

    if(g_ClipMask)
    {
        for(i=0;i<count;++i)
            r_TransformFlatClipVertex(&vertices[i],&g_ViewParams);
        TLVertex *pVerts=vertices, *pOut=g_pClipVerts;
        int nVerts=count;
#ifdef D3D_SDK242
        if((g_ClipMask&1) && !ClipNear(0,pVerts,nVerts,pOut)) return;
        if((g_ClipMask&4) && !ClipLeft(0,pVerts,nVerts,pOut)) return;
        if((g_ClipMask&8) && !ClipTop(0,pVerts,nVerts,pOut)) return;
        if((g_ClipMask&0x10) && !ClipRight(0,pVerts,nVerts,pOut)) return;
        if((g_ClipMask&0x20) && !ClipBottom(0,pVerts,nVerts,pOut)) return;
        if((g_ClipMask&2) && !ClipFar(0,pVerts,nVerts,pOut)) return;
#else
        if(g_ClipMask&1) R_GOURAUD_CLIP_BLOCK(NEARTEST,DONEARCLIP);
        if(g_ClipMask&4) R_GOURAUD_CLIP_BLOCK(LEFTTEST,DOLEFTCLIP);
        if(g_ClipMask&8) R_GOURAUD_CLIP_BLOCK(TOPTEST,DOTOPCLIP);
        if(g_ClipMask&0x10) R_GOURAUD_CLIP_BLOCK(RIGHTTEST,DORIGHTCLIP);
        if(g_ClipMask&0x20) R_GOURAUD_CLIP_BLOCK(BOTTOMTEST,DOBOTTOMCLIP);
        if(g_ClipMask&2) R_GOURAUD_CLIP_BLOCK(FARTEST,DOFARCLIP);
#endif
        vertices=pVerts;
        count=nVerts;
        for(i=0;i<count;++i)
            ProjectVertexToScreen(&vertices[i],&g_ViewParams);
    }
    else
    {
        DMatrix *matrix=(DMatrix *)((uint8 *)&g_ViewParams+0x1dc);
        for(i=0;i<count;++i)
            vertices[i].rhw=MatVMul_InPlace_H(matrix,&vertices[i].m_Vec);
    }

    surface=*(Surface **)((uint8 *)pPoly+0x10);
    textureBound=d3d_BindWorldTexture(surface->m_pTexture,g_NormalTextureStage);
    if(!textureBound)
    {
        r_ReallyDrawFlatPoly(pPoly);
        return;
    }
    texture=g_pBoundTextures[g_NormalTextureStage];
    for(i=0;i<count;++i)
    {
#ifdef D3D_SDK242
        vertices[i].tu*=texture->m_UScale;
        vertices[i].tv*=texture->m_VScale;
#else
        vertices[i].tu*=g_TextureUVScale[0][0];
        vertices[i].tv*=g_TextureUVScale[0][1];
#endif
    }

    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
        (LPVOID)vertices,count,
        D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
    {
        int bFullbrite;
#ifdef D3D_SDK242
        GouraudTextureNode *pNode=(GouraudTextureNode *)texture->m_pData;
        bFullbrite=pNode->m_bFullbrite;
#else
        RTexture *pNode=(RTexture *)texture->m_pData;
        bFullbrite=pNode->m_bFullbrite;
#endif
    if(bFullbrite && g_bGouraudFullbrites)
    {
        if(g_CV_FogEnable)
            g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE,FALSE);
        for(i=0;i<count;++i)
            vertices[i].color=0xffffffff;
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE,TRUE);
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
            (LPVOID)vertices,count,
            D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE,FALSE);
        if(g_CV_FogEnable)
            g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE,TRUE);
    }
    }
    ++g_nWorldPoliesDrawn;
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

#ifndef D3D_SDK242
#undef R_GOURAUD_CLIP_BLOCK
#endif
