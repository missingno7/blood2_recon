// BINARY_DECOMPILED, written-unproven LT1 D3D world-model queue/tree unit.
// OURS: merged caller/callee context follows the measured native private
// EAX root argument; no invented register convention is declared.
// OURS: file, private views and helper names. Native B2.1 0x32d40..0x35fb3: the translucent list 0x32d40, its
// tree 0x337a0, d3d_DrawSolidWorldModels 0x35110 and the wrapper 0x35fa0 (SDK 24.2a 0x2dbb0, 0x2e720, 0x2f2d0,
// 0x301b0, same order). The solid drawer lies between the tree and the wrapper and only matches at this unit's -O2.
// This is recovered ordinary source, not original Monolith source.
#include "r_slots.h"
#include "matrix_ops.h"
#include "3d_ops.h"
#include <math.h>
#include <stddef.h>
#define ASSERT(exp)
#include "struct_bank.h"

struct Node;
struct OursQueueBsp { uint8 unknown00[0x44]; Node *root; };
struct OursQueueWorldData { OursQueueBsp *current, *original; };
struct OursQueueWorldModel
{
    uint8 unknown00[0x33];
    uint8 alpha;
    uint8 unknown34[0xf4];
    OursQueueWorldData *world;
    DMatrix transform;
    DMatrix backTransform;
};
struct OursWorldModelLink { DLink link; OursQueueWorldModel *object; };
// Partial global view: only measured matrix members are accessed here.
struct ViewParams
{
    uint8 unknown00[0x11c];
    DMatrix m_mView;
    DMatrix m_DeviceTimesProjection;
    uint8 unknown19c[0x40];
    DMatrix m_FullTransform;
    uint8 unknown21c[0x198];
    DVector m_Pos;                  // +0x3b4 the view position
};
typedef char OursAssert_World[(offsetof(OursQueueWorldModel,world)==0x128)?1:-1];
typedef char OursAssert_Transform[(offsetof(OursQueueWorldModel,transform)==0x12c)?1:-1];
typedef char OursAssert_Full[(offsetof(ViewParams,m_FullTransform)==0x1dc)?1:-1];
typedef char OursAssert_Pos[(offsetof(ViewParams,m_Pos)==0x3b4)?1:-1];
typedef char OursAssert_BackTransform[(offsetof(OursQueueWorldModel,backTransform)==0x16c)?1:-1];
extern ViewParams g_ViewParams;
extern DLink g_TranslucentWorldModelList;
extern DLink g_SolidWorldModelList;
extern StructBank g_ObjectBank;
extern uint8 g_FrameByte_52a14;
struct SharedTexture;
struct WorldModelSurfaceView;
struct WorldPoly;
struct LightLink;

struct Node
{
    uint32 m_Flags;                 // +0
    WorldPoly *m_pPoly;             // +4
    struct PlaneView *m_pPlane;     // +8 the splitting plane
    uint8 m_Unknown0c[0x20];
    Node *m_Sides[2];               // +0x2c, +0x30
};

struct SPolyVertex
{
    DVector *m_pPosition;           // +0
    float m_U, m_V;                 // +4, +8
    float m_LMU, m_LMV;             // +0xc, +0x10
    uint8 m_BGRA[4];                // +0x14
};

struct WorldPoly
{
    uint8 m_Unknown00[0x10];
    WorldModelSurfaceView *m_pSurface; // +0x10
    uint8 m_Unknown14[4];
    LightLink *m_pLightLinks;       // +0x18
    uint8 m_Unknown1c[0x24];
    WORD m_nVertices;               // +0x40
    WORD m_nExtraVertices;          // +0x42
    SPolyVertex m_Vertices[1];      // +0x44
};

struct WorldModelSurfaceView
{
    DVector m_VectorO;              // +0x00
    DVector m_VectorP;              // +0x0c
    DVector m_VectorQ;              // +0x18
    uint8 m_LightmapVectors[0x24];  // +0x24..+0x47
    SharedTexture *m_pTexture;      // +0x48
    struct PlaneView *m_pPlane;     // +0x4c
    uint32 m_Flags;                 // +0x50
};

struct PlaneView
{
    DVector m_Normal;
    float m_Distance;
};

struct LightLink
{
    LightLink *m_pNext;             // +0
    void *m_pLight;                 // +4
};

struct DynamicLightView
{
    uint8 m_Unknown00[0x30];
    uint8 m_Red, m_Green, m_Blue;   // +0x30..+0x32
    uint8 m_Unknown33[5];
    DVector m_Position;             // +0x38
    uint8 m_Unknown44[0xe4];
    float m_Radius;                 // +0x128
};


// Match the authoritative layouts in d3d_texture.cpp / d3d_world_gouraud.cpp;
// this proposal reads the first two floats on the SDK branch only.
struct RTexture
{
    float m_UScale, m_VScale;
    LPDIRECT3DTEXTURE2 m_pD3DTexture;
    IDirectDrawSurface4 *m_pSurface;
    uint32 m_MemoryUse;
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
struct FramePackedColor { uint8 b, g, r, a; };

typedef char NodeSizeCheck[(sizeof(Node)==0x34)?1:-1];
typedef char WorldPolyVerticesCheck[(offsetof(WorldPoly,m_Vertices)==0x44)?1:-1];
typedef char SPolyVertexSizeCheck[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char TLVertexSizeCheck[(sizeof(TLVertex)==0x20)?1:-1];

extern uint32 g_ClipMask;                  // B2.1 0x10052554
extern int g_nClipTests;                   // B2.1 0x100529f8
extern int g_nLightTests;                  // B2.1 0x100529fc
extern int g_CV_FixTJunc;                  // B2.1 0x10052c58
extern int g_NormalTextureStage;           // B2.1 0x1005307c
extern RTexture *g_pBoundTextures[2];
extern int g_CV_FogEnable;
extern uint8 g_LightScaleMaps[3][256];      // B2.1 0x10052cf0
extern uint8 g_FrameByte_52a14;            // B2.1 0x10052a14
extern ViewParams g_ViewParams;            // transform context
extern TLVertex *g_pClipVerts;             // B2.1 0x10052558
extern LPDIRECT3DDEVICE3 g_pD3DDevice;
extern int d3d_BindWorldTexture(SharedTexture *, int);
extern void d3d_DisableTexture();
extern void r_ReallyDrawFlatPoly(WorldPoly *);
extern void d3d_GetPolyVertices(WorldPoly *, SPolyVertex **, int *);
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
extern int d3d_ClipPolygon(uint32, TLVertex **, int *);
#ifndef D3D_SDK242
extern float g_TextureUVScale[2][2];       // B2.1 normal-stage scale at 0x10053550
#endif

// OURS: per-image clipping context. B2 embeds six released-polyclip-style
// passes in this walk; SDK calls the existing six external plane routines.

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

#define RWM_CLIP_BLOCK(TEST, INTERSECT) \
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
	goto next_node;  \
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

static int r_ClampWorldModelLight(int c)
{
    if(c < 0) return 0;
    if(c > 255) return 255;
    return c;
}

// The light loop is inlined in the target (0x3394c..0x33c56). Native forms each
// light's contribution as c - (255 - c) in floating point (fsubr 255.0 / fsubp at
// 0x339e8..0x33a07), the LT1 light-colour convention of the strict
// d3d_CalcLightAdd; colours below 128 darken. The contribution conversion truncates. Field labels are OURS.
static void r_ApplyWorldModelLights(WorldPoly *pPoly, TLVertex *pVertices)
{
    LightLink *pLink=pPoly->m_pLightLinks;
    for(;pLink;pLink=pLink->m_pNext)
    {
        DynamicLightView *pLight=(DynamicLightView *)pLink->m_pLight;
        PlaneView *pPlane;
        float lightX, lightY, lightZ;
        float red, green, blue;
        float invRadius, radiusSquared;
        float signedDistance;
        int i;

        ++g_nLightTests;
        lightX=pLight->m_Position.x;
        lightY=pLight->m_Position.y;
        lightZ=pLight->m_Position.z;
        pPlane=pPoly->m_pSurface->m_pPlane;
        signedDistance=lightX*pPlane->m_Normal.x + lightY*pPlane->m_Normal.y +
            lightZ*pPlane->m_Normal.z - pPlane->m_Distance;
        red=(float)pLight->m_Red - (255.0f - (float)pLight->m_Red);
        green=(float)pLight->m_Green - (255.0f - (float)pLight->m_Green);
        blue=(float)pLight->m_Blue - (255.0f - (float)pLight->m_Blue);
        if(signedDistance < 0.0f) signedDistance=-signedDistance;
        if(signedDistance >= pLight->m_Radius) continue;

        invRadius=1.0f/pLight->m_Radius;
        radiusSquared=pLight->m_Radius*pLight->m_Radius;
        // The target uses the base vertex count here even when FixTJunc chose
        // the separate extra-vertex stream for staging.
        for(i=0;i<pPoly->m_nVertices;++i)
        {
            TLVertex *pVertex=&pVertices[i];
            float dx=pVertex->m_Vec.x-lightX;
            float dy=pVertex->m_Vec.y-lightY;
            float dz=pVertex->m_Vec.z-lightZ;
            float distanceSquared=dx*dx+dy*dy+dz*dz;
            if(distanceSquared < radiusSquared)
            {
                float amount=1.0f-sqrt(distanceSquared)*invRadius;
                pVertex->rgb.r=(uint8)r_ClampWorldModelLight(
                    (int)pVertex->rgb.r+(int)(amount*red));
                pVertex->rgb.g=(uint8)r_ClampWorldModelLight(
                    (int)pVertex->rgb.g+(int)(amount*green));
                pVertex->rgb.b=(uint8)r_ClampWorldModelLight(
                    (int)pVertex->rgb.b+(int)(amount*blue));
            }
        }
    }
}

// OURS role label for B2.1 d3d.ren 0x337a0. The sole caller supplies the
// original WorldBsp root at Node+0x44. The native walk uses sentinel nodes
// whose low flag bits are set; no additional null/bounds behavior is inferred.
static void ours_DrawTranslucentWorldModelTree(Node *pNode)
{
    Node *pending[1000];
    int pendingCount=0;
    TLVertex localVertices[40];

    g_ClipMask=0x3f;
    for(;;)
    {
        while(pNode->m_Flags&3)
        {
            if(pendingCount==0) return;
            pNode=pending[--pendingCount];
        }

        WorldPoly *pPoly=pNode->m_pPoly;
        if(pPoly && !(pPoly->m_pSurface->m_Flags&4))
        {
            SPolyVertex *pSource;
            int nVertices, i;
            TLVertex *pVertices=localVertices;
            d3d_GetPolyVertices(pPoly,&pSource,&nVertices);
            for(i=0;i<nVertices;++i)
            {
                TLVertex *pVertex=&localVertices[i];
                SPolyVertex *pSrc=&pSource[i];
                pVertex->m_Vec=*pSrc->m_pPosition;
                pVertex->rgb.b=g_LightScaleMaps[2][pSrc->m_BGRA[0]];
                pVertex->rgb.g=g_LightScaleMaps[1][pSrc->m_BGRA[1]];
                pVertex->rgb.r=g_LightScaleMaps[0][pSrc->m_BGRA[2]];
                pVertex->rgb.a=g_FrameByte_52a14;
                pVertex->tu=pSrc->m_U;
                pVertex->tv=pSrc->m_V;
            }

            r_ApplyWorldModelLights(pPoly,pVertices);
            g_ClipMask=0x3f;
            for(i=0;i<nVertices;++i)
                r_TransformFlatClipVertex(&pVertices[i],&g_ViewParams);
            TLVertex *pVerts=pVertices, *pOut=g_pClipVerts;
            int nVerts=nVertices;
#ifdef D3D_SDK242
            if((g_ClipMask&1) && !ClipNear(0,pVerts,nVerts,pOut)) goto next_node;
            if((g_ClipMask&4) && !ClipLeft(0,pVerts,nVerts,pOut)) goto next_node;
            if((g_ClipMask&8) && !ClipTop(0,pVerts,nVerts,pOut)) goto next_node;
            if((g_ClipMask&0x10) && !ClipRight(0,pVerts,nVerts,pOut)) goto next_node;
            if((g_ClipMask&0x20) && !ClipBottom(0,pVerts,nVerts,pOut)) goto next_node;
            if((g_ClipMask&2) && !ClipFar(0,pVerts,nVerts,pOut)) goto next_node;
#else
            if(g_ClipMask&1) RWM_CLIP_BLOCK(NEARTEST,DONEARCLIP);
            if(g_ClipMask&4) RWM_CLIP_BLOCK(LEFTTEST,DOLEFTCLIP);
            if(g_ClipMask&8) RWM_CLIP_BLOCK(TOPTEST,DOTOPCLIP);
            if(g_ClipMask&0x10) RWM_CLIP_BLOCK(RIGHTTEST,DORIGHTCLIP);
            if(g_ClipMask&0x20) RWM_CLIP_BLOCK(BOTTOMTEST,DOBOTTOMCLIP);
            if(g_ClipMask&2) RWM_CLIP_BLOCK(FARTEST,DOFARCLIP);
#endif
            pVertices=pVerts;
            nVertices=nVerts;
            {
                for(i=0;i<nVertices;++i)
                    ProjectVertexToScreen(&pVertices[i],&g_ViewParams);

                WorldModelSurfaceView *pSurface=pPoly->m_pSurface;
                int textureBound=0;
                if(!pSurface->m_pTexture)
                    d3d_DisableTexture();
                else
                {
                    textureBound=d3d_BindWorldTexture(pSurface->m_pTexture,
                        g_NormalTextureStage);
                    if(!textureBound)
                    {
                        r_ReallyDrawFlatPoly(pPoly);
                        goto next_node;
                    }
                }

                for(i=0;i<nVertices;++i)
                {
#ifdef D3D_SDK242
                    if(textureBound)
                    {
                        RTexture *pTexture=g_pBoundTextures[g_NormalTextureStage];
                        pVertices[i].tu*=pTexture->m_UScale;
                        pVertices[i].tv*=pTexture->m_VScale;
                    }
#else
                    pVertices[i].tu*=g_TextureUVScale[0][0];
                    pVertices[i].tv*=g_TextureUVScale[0][1];
#endif
                }
                g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
                    (LPVOID)pVertices,nVertices,
                    D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
            }
        }

next_node:
        // The first child is pushed only when its low two flag bits are clear;
        // the second child is then visited immediately. This yields the native
        // depth-first order and mirrors its 1000-pointer stack without a new cap.
        Node *pFirst=pNode->m_Sides[0];
        if(!(pFirst->m_Flags&3))
            pending[pendingCount++]=pFirst;
        pNode=pNode->m_Sides[1];
    }
}



// Puts the camera transforms back after a world model. OURS helper: both world-model drawers save the view and
// full transforms in order before their MatMuls and restore them in order, which ICL only does for saved matrices
// whose address is taken; a restore through their addresses gives that in both callers.
static void ours_RestoreViewTransforms(DMatrix *pView, DMatrix *pFullTransform)
{
    g_ViewParams.m_mView = *pView;
    g_ViewParams.m_FullTransform = *pFullTransform;
}

// Native wrapper 0x35fa0 passes the list head (eax) and 1 (edx); -Qip propagates both into
// this single-caller body, which then reads the sentinel directly. The second argument is not read.
// Static: native has no external stack-argument entry. The alpha store precedes the matrix saves.
static void ours_DrawTranslucentWorldModelsList(DLink *pList, int unused)
{
    (void)unused;
    ViewParams *pParams = &g_ViewParams;
    DLink *link = pList->m_pNext;
    while(link != pList)
    {
        DLink *next = link->m_pNext;
        OursWorldModelLink *entry = (OursWorldModelLink *)link->m_pData;
        OursQueueWorldModel *object = entry->object;
        g_FrameByte_52a14 = object->alpha;
        DMatrix savedView = pParams->m_mView;
        DMatrix savedFull = pParams->m_FullTransform;
        // MatMul's destination must not alias its inputs. Saved view is required
        // independently for restoring the camera after each instance.
        MatMul(&pParams->m_mView, &savedView, &object->transform);
        MatMul(&pParams->m_FullTransform,
               &pParams->m_DeviceTimesProjection, &pParams->m_mView);
        ours_DrawTranslucentWorldModelTree(object->world->original->root);
        ours_RestoreViewTransforms(&savedView, &savedFull);
        sb_Free(&g_ObjectBank, entry);
        link = next;
    }
    dl_TieOff(pList);
}

typedef void (*PolyFn)(WorldPoly *pPoly);
extern PolyFn g_GouraudFn, g_FlatFn, g_LightmapFn, g_PanningSkyFn;
extern int g_nWorldPoliesProcessed;
void r_StartDrawWorld(int mode);
void r_EndDrawWorld(int mode);

// Draws a solid world model's BSP from the view position (in the model's space): every node whose plane faces
// the viewer draws its poly through the poly routing of the world draw. Inlined into its single caller; the
// view position stays a pointer (native keeps it in edi).
static void ours_DrawSolidWorldModelTree(OursQueueBsp *pBsp, DVector *pViewPos)
{
    Node *nodeStack[1000];
    Node **pStack;
    Node *pNode;

    g_ClipMask = 0x3f;
    pNode = pBsp->root;
    pStack = nodeStack;
    for(;;)
    {
        while(pNode->m_Flags & 3)
        {
            if(pStack == nodeStack)
                return;
            pNode = *--pStack;
        }

        PlaneView *pPlane = pNode->m_pPlane;
        if(pPlane->m_Normal.x * pViewPos->x + pPlane->m_Normal.y * pViewPos->y +
            pPlane->m_Normal.z * pViewPos->z - pPlane->m_Distance > 0.0001f && pNode->m_pPoly)
        {
            WorldPoly *pPoly = pNode->m_pPoly;
            ++g_nWorldPoliesProcessed;

            // 0x04 is SURF_INVISIBLE in the engine object API.
            uint32 flags = pPoly->m_pSurface->m_Flags;
            if(!(flags & 4))
            {
                if(pPoly->m_pSurface->m_pTexture)
                {
                    if(flags & 0x80)
                        g_LightmapFn(pPoly);
                    else if(flags & 0x8000)
                        g_PanningSkyFn(pPoly);
                    else
                        g_GouraudFn(pPoly);
                }
                else
                    g_FlatFn(pPoly);
            }
        }

        if(!(pNode->m_Sides[0]->m_Flags & 3))
            *pStack++ = pNode->m_Sides[0];
        pNode = pNode->m_Sides[1];
    }
}

// B2 d3d.ren 0x35110 (SDK 0x2f2d0): the queued solid world models, each drawn with its transform composed into
// the view (Talon d3d_DrawSolidWorldModel order, through a ViewParams pointer) and the view restored afterwards.
void d3d_DrawSolidWorldModels()
{
    DLink *pLink, *pNext;
    OursWorldModelLink *pEntry;
    OursQueueWorldModel *pWorldModel;
    ViewParams *pParams = &g_ViewParams;
    DMatrix mSavedView, mSavedFullTransform;
    DVector vViewPos;

    pLink = g_SolidWorldModelList.m_pNext;
    while(pLink != &g_SolidWorldModelList)
    {
        pEntry = (OursWorldModelLink *)pLink->m_pData;
        pNext = pLink->m_pNext;
        pWorldModel = pEntry->object;

        mSavedView = pParams->m_mView;
        mSavedFullTransform = pParams->m_FullTransform;
        MatMul(&pParams->m_mView, &mSavedView, &pWorldModel->transform);
        MatMul(&pParams->m_FullTransform, &pParams->m_DeviceTimesProjection, &pParams->m_mView);

        r_StartDrawWorld(0);
        MatVMul_H(&vViewPos, &pWorldModel->backTransform, &pParams->m_Pos);
        ours_DrawSolidWorldModelTree(pWorldModel->world->original, &vViewPos);
        r_EndDrawWorld(0);

        ours_RestoreViewTransforms(&mSavedView, &mSavedFullTransform);
        sb_Free(&g_ObjectBank, pEntry);
        pLink = pNext;
    }

    dl_TieOff(&g_SolidWorldModelList);
}

void d3d_DrawTranslucentWorldModels()
{
    ours_DrawTranslucentWorldModelsList(&g_TranslucentWorldModelList, 1);
}

#ifndef D3D_SDK242
#undef RWM_CLIP_BLOCK
#endif
