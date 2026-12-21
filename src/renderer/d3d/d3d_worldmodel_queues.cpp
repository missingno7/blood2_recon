// BINARY_DECOMPILED, written-unproven LT1 D3D world-model queue/tree unit.
// OURS: merged caller/callee context follows the measured native private
// EAX root argument; no invented register convention is declared.
// OURS: file, private views and helper names. Native B2.1 0x32d40..0x35fb3: the translucent list 0x32d40, its
// tree 0x337a0, d3d_DrawSolidWorldModels 0x35110 and the wrapper 0x35fa0 (SDK 24.2a 0x2dbb0, 0x2e720, 0x2f2d0,
// 0x301b0, same order). The solid drawer lies between the tree and the wrapper and only matches at this unit's -O2.
// This is recovered ordinary source, not original Monolith source.
#include "r_slots.h"
#include "ours_lt1_view_params.h"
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
typedef char OursAssert_World[(offsetof(OursQueueWorldModel,world)==0x128)?1:-1];
typedef char OursAssert_Transform[(offsetof(OursQueueWorldModel,transform)==0x12c)?1:-1];
typedef char OursAssert_Full[(offsetof(ViewParams,m_FullTransform)==0x1dc)?1:-1];
typedef char OursAssert_Pos[(offsetof(ViewParams,m_Pos)==0x3b4)?1:-1];
typedef char OursAssert_BackTransform[(offsetof(OursQueueWorldModel,backTransform)==0x16c)?1:-1];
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


// SDK texture data is embedded in the node below, as in the panning-sky unit.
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
extern TLVertex *g_pClipVerts;             // B2.1 0x10052558
extern LPDIRECT3DDEVICE3 g_pD3DDevice;
#ifdef D3D_SDK242
// SDK 24.2a: the tree expands the world bind and the texture unbind inline (0x2f020..0x2f1cf), the SDK form of the bind
// d3d_panning_sky.cpp also expands (one texture node per SharedTexture, the RTexture at +0x18, the normal-stage scale
// pair). Views and names are ours.
struct SharedTexture { uint32 m_Unknown00; void *m_pEngineData; void *m_pRenderData; };
struct RTextureNode { DLink m_Link; WORD m_Width, m_Height; SharedTexture *m_pSharedTexture; WORD m_bFullbrite, m_b8Bit; RTexture m_Texture; };
extern RTextureNode *d3d_LoadTexture(SharedTexture *);
extern WORD g_CurFrameCode;
extern DLink g_Textures;
extern int g_nTextureChanges;
extern RenderStruct *g_pStruct;
extern float g_NormalTextureUScale, g_NormalTextureVScale;
inline void d3d_SetCurrentTexture(SharedTexture *pShared, int stage)
{
    RTextureNode *pNode = (RTextureNode *)pShared->m_pRenderData;
    RTexture *pTexture = &pNode->m_Texture;
    g_pBoundTextures[stage]=pTexture;
    if(pNode->m_Texture.m_FrameCode!=g_CurFrameCode)
    {
        dl_Remove(&pNode->m_Link);
        dl_Insert(g_Textures.m_pPrev,&pNode->m_Link);
        g_pStruct->m_Unknown40[0]+=pNode->m_Texture.m_MemoryUse;
        pNode->m_Texture.m_FrameCode=g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(stage,pNode->m_Texture.m_pD3DTexture);
    g_NormalTextureUScale=pNode->m_Texture.m_UScale;
    g_NormalTextureVScale=pNode->m_Texture.m_VScale;
    ++g_nTextureChanges;
}

// OURS name. SDK 0x248f0 is called by both 0x28494 and 0x2aa44. In the billboard
// path the same test and the stage update (callee of 0x2492f) expand inline.
inline int r_BindSDKTexture(SharedTexture *pShared)
{
    if(pShared->m_pRenderData)
    {
        if(&((RTextureNode *)pShared->m_pRenderData)->m_Texture == g_pBoundTextures[g_NormalTextureStage])
            return 1;
    }
    else if(!d3d_LoadTexture(pShared))
        return 0;
    d3d_SetCurrentTexture(pShared, g_NormalTextureStage);
    return 1;
}

inline void r_UnbindSDKTexture()
{
    if(g_pBoundTextures[g_NormalTextureStage])
    {
        g_pD3DDevice->SetTexture(0, 0);
        g_pBoundTextures[g_NormalTextureStage] = 0;
    }
}
#define d3d_BindWorldTexture(pShared, stage)	r_BindSDKTexture(pShared)
#define d3d_DisableTexture	r_UnbindSDKTexture
#else
extern int d3d_BindWorldTexture(SharedTexture *, int);
extern void d3d_DisableTexture();
#endif
extern void r_ReallyDrawFlatPoly(WorldPoly *);
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
#ifndef D3D_SDK242
extern float g_TextureUVScale[2][2];       // B2.1 normal-stage scale at 0x10053550
#endif

// The shared clippers and d3d_ClipPolygon: B2 inlines the dispatcher with all six clippers into the tree; the SDK image
// calls the clippers.
#ifdef D3D_SDK242
inline void r_TransformFlatClipVertex(TLVertex *pVert, ViewParams *pParams)
{
    DMatrix *pMat = &pParams->m_mView;
    DVector *pSrc = &pVert->m_Vec;
    float x, y, z;

    x = pMat->m[0][0]*pSrc->x + pMat->m[0][1]*pSrc->y + pMat->m[0][2]*pSrc->z + pMat->m[0][3];
    y = pMat->m[1][0]*pSrc->x + pMat->m[1][1]*pSrc->y + pMat->m[1][2]*pSrc->z + pMat->m[1][3];
    z = pMat->m[2][0]*pSrc->x + pMat->m[2][1]*pSrc->y + pMat->m[2][2]*pSrc->z + pMat->m[2][3];
    pSrc->x = x;
    pSrc->y = y;
    pSrc->z = z;
}
#include "lt1_project_vertex.h"
#endif
// Shared external inline functions of the world units (see the headers).
#include "d3d_worldpoly_verts.h"
#include "d3d_gouraud_lights.h"
// The world-poly transform/clip/project helper (d3d_world_lightmap_dualpass.cpp), inlined here.
#ifdef D3D_SDK242
#include "d3d_clipper.h"

// OURS name. Same output snapshot as the SDK panning-sky dispatcher. The tree
// at 0x2e720+0x865 loads both results before writing either output.
inline int ours_ClipWorldModelPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts)
{
	TLVertex *pVerts, *pOut;
	int nVerts;
	TLVertex *pUnusedNear, *pUnusedLeft, *pUnusedTop, *pUnusedRight, *pUnusedBottom, *pUnusedFar;

	pOut = g_pClipVerts;
	pVerts = *ppVerts;
	nVerts = *pnVerts;

	if((flags & 1) && !ClipNear((TLVertex*)&pUnusedNear, pVerts, nVerts, pOut))
		return 0;
	if((flags & 4) && !ClipLeft((TLVertex*)&pUnusedLeft, pVerts, nVerts, pOut))
		return 0;
	if((flags & 8) && !ClipTop((TLVertex*)&pUnusedTop, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x10) && !ClipRight((TLVertex*)&pUnusedRight, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x20) && !ClipBottom((TLVertex*)&pUnusedBottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & 2) && !ClipFar((TLVertex*)&pUnusedFar, pVerts, nVerts, pOut))
		return 0;

	int count = nVerts;
	TLVertex *result = pVerts;
	*ppVerts = result;
	*pnVerts = count;
	return 1;
}

// OURS name. This SDK path always sets all six flags before transforming
// the vertices. The two outputs remain addressable through projection.
inline int ours_SetupClippedWorldModelPoly(TLVertex **ppVertices, int *pnVertices, ViewParams *pParams)
#else
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);
inline int TransformClipProject(TLVertex **ppVertices, int *pnVertices, ViewParams *pParams, int unused)
#endif
{
    TLVertex *pVert;
    int i;

#ifndef D3D_SDK242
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
#endif

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        r_TransformFlatClipVertex(pVert, pParams);
        ++pVert;
    }

#ifdef D3D_SDK242
    if(!ours_ClipWorldModelPolygon(g_ClipMask, ppVertices, pnVertices))
#else
    if(!d3d_ClipPolygon(g_ClipMask, ppVertices, pnVertices))
#endif
        return 0;

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        ProjectVertexToScreen(pVert, pParams);
        ++pVert;
    }
    return 1;
}
#ifndef D3D_SDK242
#include "d3d_clipper.h"
#endif

// OURS name: one translucent world-model polygon, expanded inline in the tree walk (B2). Native inlines the vertex
// fetch (d3d_GetPolyVertices, its out-parameters memory-homed), the lights (d3d_ApplyGouraudPolyLights, light position
// copied to memory) and TransformClipProject with the whole clipper chain. ICL decides a routine's own call sites
// latest-block first, so written in the walk the clip expansion is charged first and the 2000-statement budget then
// refuses the fetch and the lights (traced); inside an inlined function's clone the sites are decided in source order
// and all three fit, as in the image. The vertex storage is this function's (native frame: it lies below the walk's
// node stack, the clippers' arrays above); plain D3DTLVERTEX storage viewed as TLVertex, as the image has no
// array-constructor call. The copy and UV-scale loops use the forms of the other world passes (u/v locals).
inline void r_DrawTranslucentWorldPoly(WorldPoly *pPoly)
{
#ifdef D3D_SDK242
    // Shogo Mac r_DrawWMPoly constructs 40 TLVertex instances at 0x157f6c.
    TLVertex localVertices[40];
#else
    D3DTLVERTEX localVertexData[40];
    TLVertex *localVertices = (TLVertex *)localVertexData;
#endif
    SPolyVertex *pSource;
    TLVertex *pDest, *pCur, *pVertices;
    int nVertices, i;
    uint32 n;

    pDest = localVertices;
    d3d_GetPolyVertices(pPoly, &pSource, &nVertices);
    for(n = nVertices; n > 0; n--)
    {
        pDest->m_Vec = *pSource->m_pPosition;
        pDest->rgb.r = g_LightScaleMaps[0][pSource->m_BGRA[2]];
        pDest->rgb.g = g_LightScaleMaps[1][pSource->m_BGRA[1]];
        pDest->rgb.b = g_LightScaleMaps[2][pSource->m_BGRA[0]];
        pDest->rgb.a = g_FrameByte_52a14;
#ifdef D3D_SDK242
        pDest->SetTCoordsRaw(pSource->m_U, pSource->m_V);
#else
        {
            float u = pSource->m_U, v = pSource->m_V;
            pDest->tu = u;
            pDest->tv = v;
        }
#endif
        pSource++;
        pDest++;
    }

    pVertices = localVertices;
    d3d_ApplyGouraudPolyLights(pPoly, pVertices, nVertices);
    g_ClipMask = 0x3f;
#ifdef D3D_SDK242
    if(ours_SetupClippedWorldModelPoly(&pVertices, &nVertices, &g_ViewParams))
#else
    if(TransformClipProject(&pVertices, &nVertices, &g_ViewParams, 0))
#endif
    {
        if(pPoly->m_pSurface->m_pTexture)
        {
            if(!d3d_BindWorldTexture(pPoly->m_pSurface->m_pTexture, g_NormalTextureStage))
            {
                r_ReallyDrawFlatPoly(pPoly);
                return;
            }
        }
        else
            d3d_DisableTexture();

        pCur = pVertices;
        i = nVertices;
        while(i--)
        {
#ifdef D3D_SDK242
            pCur->SetTCoords(pCur->TU() * g_NormalTextureUScale, pCur->TV() * g_NormalTextureVScale);
#else
            float u, v;

            v = pCur->tv;
            v *= g_TextureUVScale[0][1];
            u = pCur->tu * g_TextureUVScale[0][0];
            pCur->tv = v;
            pCur->tu = u;
#endif
            ++pCur;
        }
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, (DWORD)0x1c4, (LPVOID)pVertices, nVertices,
            D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
    }
}

// OURS role label for B2.1 d3d.ren 0x337a0. The sole caller supplies the original WorldBsp root at Node+0x44;
// the walk is the solid drawer's (a node-pointer stack, sentinel nodes with low flag bits set). Each visible poly is
// staged from its vertex list (the FixTJunc extra set when on), lit by the touching dynamic lights, clipped through
// d3d_ClipPolygon, projected and drawn as a fan with the frame alpha. The caller supplies the mask in a register.
// ICL propagates its value. The SDK list passes 0x3f in edx at 0x2dbb0+0x9df.
// Shogo Mac r_RecurseAndDrawWM (0x158b74) writes the mask before initializing the node stack
// and draws a visible node through r_DrawWMPoly (0x157f34).
static void ours_DrawTranslucentWorldModelTree(Node *pNode, int clipMask)
{
    Node *nodeStack[1000];
    Node **pStack;

#ifdef D3D_SDK242
    g_ClipMask = clipMask;
    pStack = nodeStack;
#else
    (void)clipMask;
    pStack = nodeStack;
    g_ClipMask = 0x3f;
#endif
    for(;;)
    {
        while(pNode->m_Flags & 3)
        {
            if(pStack == nodeStack)
                return;
            pNode = *--pStack;
        }

#ifdef D3D_SDK242
        if(pNode->m_pPoly && !(pNode->m_pPoly->m_pSurface->m_Flags & 4))
            r_DrawTranslucentWorldPoly(pNode->m_pPoly);
#else
        WorldPoly *pPoly = pNode->m_pPoly;
        if(pPoly && !(pPoly->m_pSurface->m_Flags & 4))
            r_DrawTranslucentWorldPoly(pPoly);
#endif

        if(!(pNode->m_Sides[0]->m_Flags & 3))
            *pStack++ = pNode->m_Sides[0];
        pNode = pNode->m_Sides[1];
    }
}

// OURS helper for the two retail callers.
#ifndef D3D_SDK242
static void ours_RestoreViewTransforms(DMatrix *pView, DMatrix *pFullTransform)
{
    g_ViewParams.m_mView = *pView;
    g_ViewParams.m_FullTransform = *pFullTransform;
}
#else
// OURS name and inferred per-object boundary, analogous to Shogo r_DrawSolidWorldModel.
// SDK 0x2dbb0 saves the view at esp+0x40 and full transform at esp, then passes
// the original BSP root and all six clip flags to the tree at 0x2e5c5.
static inline void ours_DrawTranslucentWorldModel(OursQueueWorldModel *object)
{
    ViewParams *pParams = &g_ViewParams;
    g_FrameByte_52a14 = object->alpha;
    DMatrix savedView = pParams->m_mView;
    DMatrix savedFull = pParams->m_FullTransform;
    // MatMul's destination must not alias its inputs. Saved view is required
    // independently for restoring the camera after each instance.
    MatMul(&pParams->m_mView, &savedView, &object->transform);
    MatMul(&pParams->m_FullTransform,
           &pParams->m_DeviceTimesProjection, &pParams->m_mView);
    ours_DrawTranslucentWorldModelTree(object->world->original->root, 0x3f);
    pParams->m_mView = savedView;
    pParams->m_FullTransform = savedFull;
}
#endif

// Genuine identity: Shogo glx.ren r_DrawWorldModelList(DLink *, WorldDrawMode), STB_LOCAL (0x2b43c), and
// Shogo Mac r_DrawWorldModelList__FP5DLink13WorldDrawMode (0x158c64). The existing OURS symbol and int mode ABI
// are retained here; the original B2 function/type spelling is not independently recovered. Native wrapper 0x35fa0
// passes the list head (eax) and 1 (edx); -Qip propagates both into this single-caller body. The mode is unread.
// Mac corroborates next-link caching, alpha, view/full saves, both products, r_RecurseAndDrawWM(root,0x3f),
// view/full restores, bank free and final dl_TieOff. Retail's second product is spelled directly in the released
// MatMul equation order below: this reproduces its CSE split and complete native code; the original call/macro
// boundary remains uncertain.
static void ours_DrawTranslucentWorldModelsList(DLink *pList, int unused)
{
#ifndef D3D_SDK242
    (void)unused;
    ViewParams *pParams = &g_ViewParams;
    DLink *link, *next;
    OursWorldModelLink *entry;
    OursQueueWorldModel *object;
    DMatrix savedView, savedFull;
    link = pList->m_pNext;
    while(link != pList)
    {
        next = link->m_pNext;
        entry = (OursWorldModelLink *)link->m_pData;
        object = entry->object;
        g_FrameByte_52a14 = object->alpha;
        savedView = pParams->m_mView;
        savedFull = pParams->m_FullTransform;
        // MatMul's destination must not alias its inputs. Saved view is required
        // independently for restoring the camera after each instance.
        MatMul(&pParams->m_mView, &savedView, &object->transform);
        // OURS: direct spelling of the released MatMul equations; original call/macro spelling unproven.
        (pParams->m_FullTransform).m[0][0] = (pParams->m_DeviceTimesProjection).m[0][0]*(pParams->m_mView).m[0][0] + (pParams->m_DeviceTimesProjection).m[0][1]*(pParams->m_mView).m[1][0] + (pParams->m_DeviceTimesProjection).m[0][2]*(pParams->m_mView).m[2][0] + (pParams->m_DeviceTimesProjection).m[0][3]*(pParams->m_mView).m[3][0];
        (pParams->m_FullTransform).m[1][0] = (pParams->m_DeviceTimesProjection).m[1][0]*(pParams->m_mView).m[0][0] + (pParams->m_DeviceTimesProjection).m[1][1]*(pParams->m_mView).m[1][0] + (pParams->m_DeviceTimesProjection).m[1][2]*(pParams->m_mView).m[2][0] + (pParams->m_DeviceTimesProjection).m[1][3]*(pParams->m_mView).m[3][0];
        (pParams->m_FullTransform).m[2][0] = (pParams->m_DeviceTimesProjection).m[2][0]*(pParams->m_mView).m[0][0] + (pParams->m_DeviceTimesProjection).m[2][1]*(pParams->m_mView).m[1][0] + (pParams->m_DeviceTimesProjection).m[2][2]*(pParams->m_mView).m[2][0] + (pParams->m_DeviceTimesProjection).m[2][3]*(pParams->m_mView).m[3][0];
        (pParams->m_FullTransform).m[3][0] = (pParams->m_DeviceTimesProjection).m[3][0]*(pParams->m_mView).m[0][0] + (pParams->m_DeviceTimesProjection).m[3][1]*(pParams->m_mView).m[1][0] + (pParams->m_DeviceTimesProjection).m[3][2]*(pParams->m_mView).m[2][0] + (pParams->m_DeviceTimesProjection).m[3][3]*(pParams->m_mView).m[3][0];
        
        (pParams->m_FullTransform).m[0][1] = (pParams->m_DeviceTimesProjection).m[0][0]*(pParams->m_mView).m[0][1] + (pParams->m_DeviceTimesProjection).m[0][1]*(pParams->m_mView).m[1][1] + (pParams->m_DeviceTimesProjection).m[0][2]*(pParams->m_mView).m[2][1] + (pParams->m_DeviceTimesProjection).m[0][3]*(pParams->m_mView).m[3][1];
        (pParams->m_FullTransform).m[1][1] = (pParams->m_DeviceTimesProjection).m[1][0]*(pParams->m_mView).m[0][1] + (pParams->m_DeviceTimesProjection).m[1][1]*(pParams->m_mView).m[1][1] + (pParams->m_DeviceTimesProjection).m[1][2]*(pParams->m_mView).m[2][1] + (pParams->m_DeviceTimesProjection).m[1][3]*(pParams->m_mView).m[3][1];
        (pParams->m_FullTransform).m[2][1] = (pParams->m_DeviceTimesProjection).m[2][0]*(pParams->m_mView).m[0][1] + (pParams->m_DeviceTimesProjection).m[2][1]*(pParams->m_mView).m[1][1] + (pParams->m_DeviceTimesProjection).m[2][2]*(pParams->m_mView).m[2][1] + (pParams->m_DeviceTimesProjection).m[2][3]*(pParams->m_mView).m[3][1];
        (pParams->m_FullTransform).m[3][1] = (pParams->m_DeviceTimesProjection).m[3][0]*(pParams->m_mView).m[0][1] + (pParams->m_DeviceTimesProjection).m[3][1]*(pParams->m_mView).m[1][1] + (pParams->m_DeviceTimesProjection).m[3][2]*(pParams->m_mView).m[2][1] + (pParams->m_DeviceTimesProjection).m[3][3]*(pParams->m_mView).m[3][1];
        
        (pParams->m_FullTransform).m[0][2] = (pParams->m_DeviceTimesProjection).m[0][0]*(pParams->m_mView).m[0][2] + (pParams->m_DeviceTimesProjection).m[0][1]*(pParams->m_mView).m[1][2] + (pParams->m_DeviceTimesProjection).m[0][2]*(pParams->m_mView).m[2][2] + (pParams->m_DeviceTimesProjection).m[0][3]*(pParams->m_mView).m[3][2];
        (pParams->m_FullTransform).m[1][2] = (pParams->m_DeviceTimesProjection).m[1][0]*(pParams->m_mView).m[0][2] + (pParams->m_DeviceTimesProjection).m[1][1]*(pParams->m_mView).m[1][2] + (pParams->m_DeviceTimesProjection).m[1][2]*(pParams->m_mView).m[2][2] + (pParams->m_DeviceTimesProjection).m[1][3]*(pParams->m_mView).m[3][2];
        (pParams->m_FullTransform).m[2][2] = (pParams->m_DeviceTimesProjection).m[2][0]*(pParams->m_mView).m[0][2] + (pParams->m_DeviceTimesProjection).m[2][1]*(pParams->m_mView).m[1][2] + (pParams->m_DeviceTimesProjection).m[2][2]*(pParams->m_mView).m[2][2] + (pParams->m_DeviceTimesProjection).m[2][3]*(pParams->m_mView).m[3][2];
        (pParams->m_FullTransform).m[3][2] = (pParams->m_DeviceTimesProjection).m[3][0]*(pParams->m_mView).m[0][2] + (pParams->m_DeviceTimesProjection).m[3][1]*(pParams->m_mView).m[1][2] + (pParams->m_DeviceTimesProjection).m[3][2]*(pParams->m_mView).m[2][2] + (pParams->m_DeviceTimesProjection).m[3][3]*(pParams->m_mView).m[3][2];
        
        (pParams->m_FullTransform).m[0][3] = (pParams->m_DeviceTimesProjection).m[0][0]*(pParams->m_mView).m[0][3] + (pParams->m_DeviceTimesProjection).m[0][1]*(pParams->m_mView).m[1][3] + (pParams->m_DeviceTimesProjection).m[0][2]*(pParams->m_mView).m[2][3] + (pParams->m_DeviceTimesProjection).m[0][3]*(pParams->m_mView).m[3][3];
        (pParams->m_FullTransform).m[1][3] = (pParams->m_DeviceTimesProjection).m[1][0]*(pParams->m_mView).m[0][3] + (pParams->m_DeviceTimesProjection).m[1][1]*(pParams->m_mView).m[1][3] + (pParams->m_DeviceTimesProjection).m[1][2]*(pParams->m_mView).m[2][3] + (pParams->m_DeviceTimesProjection).m[1][3]*(pParams->m_mView).m[3][3];
        (pParams->m_FullTransform).m[2][3] = (pParams->m_DeviceTimesProjection).m[2][0]*(pParams->m_mView).m[0][3] + (pParams->m_DeviceTimesProjection).m[2][1]*(pParams->m_mView).m[1][3] + (pParams->m_DeviceTimesProjection).m[2][2]*(pParams->m_mView).m[2][3] + (pParams->m_DeviceTimesProjection).m[2][3]*(pParams->m_mView).m[3][3];
        (pParams->m_FullTransform).m[3][3] = (pParams->m_DeviceTimesProjection).m[3][0]*(pParams->m_mView).m[0][3] + (pParams->m_DeviceTimesProjection).m[3][1]*(pParams->m_mView).m[1][3] + (pParams->m_DeviceTimesProjection).m[3][2]*(pParams->m_mView).m[2][3] + (pParams->m_DeviceTimesProjection).m[3][3]*(pParams->m_mView).m[3][3];
        ours_DrawTranslucentWorldModelTree(object->world->original->root, 0x3f);
        ours_RestoreViewTransforms(&savedView, &savedFull);
        sb_Free(&g_ObjectBank, entry);
        link = next;
    }
    dl_TieOff(pList);
#else
    (void)unused;
    DLink *link = pList->m_pNext;
    while(link != pList)
    {
        DLink *next = link->m_pNext;
        OursWorldModelLink *entry = (OursWorldModelLink *)link->m_pData;
        OursQueueWorldModel *object = entry->object;
        ours_DrawTranslucentWorldModel(object);
        sb_Free(&g_ObjectBank, entry);
        link = next;
    }
    dl_TieOff(pList);
#endif
}

typedef void (*PolyFn)(WorldPoly *pPoly);
extern PolyFn g_GouraudFn, g_FlatFn, g_LightmapFn, g_PanningSkyFn;
extern int g_nWorldPoliesProcessed;
void r_StartDrawWorld(int mode);
void r_EndDrawWorld(int mode);

#ifdef D3D_SDK242
// Shogo Mac 0x158f58 and glx.ren 0x2be60. The caller supplies the BSP and model-space
// viewpoint. The SDK routing copy only contributes the plane tolerance at 0x1004ef98.
void r_RecurseAndRouteWorldPolies(OursQueueBsp *pBsp, DVector *pViewPos, uint32 clipMask)
{
    Node *nodeStack[1000];
    Node **pStack;
    Node *pNode;
    g_ClipMask = clipMask;
#else
// Draws a solid world model's BSP from the view position (in the model's space): every node whose plane faces
// the viewer draws its poly through the poly routing of the world draw. An ordinary external function, inlined into
// its single caller: its own out-of-line copy is still compiled (and dropped at link), which is what leaves its
// constant packet (1.0 of MatVMul_H, the 0.0001 plane threshold; .data1 0x10059028) between the tree's and the
// solid drawer's in the image. It computes the view position itself (MatVMul_H, the address kept in a register as
// in native) and sets the clip mask between fetching the original BSP and reading its root.
void ours_DrawSolidWorldModelTree(OursQueueWorldModel *pWorldModel)
{
    Node *nodeStack[1000];
    Node **pStack;
    Node *pNode;
    OursQueueBsp *pBsp;
    DVector vViewPos, *pViewPos = &vViewPos;

    MatVMul_H(&vViewPos, &pWorldModel->backTransform, &g_ViewParams.m_Pos);
    pBsp = pWorldModel->world->original;
    g_ClipMask = 0x3f;
#endif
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
#ifdef D3D_SDK242
// SDK operations follow Shogo Mac r_DrawSolidWorldModel at 0x159184.
static inline void d3d_DrawSolidWorldModel(OursQueueWorldModel *pWorldModel)
{
    ViewParams *pParams=&g_ViewParams;
    DMatrix mSavedView, mSavedFullTransform;
    DVector vViewPos;
    mSavedView = pParams->m_mView;
    mSavedFullTransform = pParams->m_FullTransform;
    MatMul(&pParams->m_mView, &mSavedView, &pWorldModel->transform);
    MatMul(&pParams->m_FullTransform, &pParams->m_DeviceTimesProjection, &pParams->m_mView);

    r_StartDrawWorld(0);
    MatVMul_H(&vViewPos, &pWorldModel->backTransform, &pParams->m_Pos);
    r_RecurseAndRouteWorldPolies(pWorldModel->world->original, &vViewPos, 0x3f);
    r_EndDrawWorld(0);

    pParams->m_mView = mSavedView;
    pParams->m_FullTransform = mSavedFullTransform;
}
#endif

void d3d_DrawSolidWorldModels()
{
    DLink *pLink, *pNext;
    OursWorldModelLink *pEntry;
    OursQueueWorldModel *pWorldModel;
#ifndef D3D_SDK242
    ViewParams *pParams = &g_ViewParams;
    DMatrix mSavedView, mSavedFullTransform;
#endif

    pLink = g_SolidWorldModelList.m_pNext;
    while(pLink != &g_SolidWorldModelList)
    {
        pEntry = (OursWorldModelLink *)pLink->m_pData;
        pNext = pLink->m_pNext;
        pWorldModel = pEntry->object;

#ifdef D3D_SDK242
        d3d_DrawSolidWorldModel(pWorldModel);
#else
        mSavedView = pParams->m_mView;
        mSavedFullTransform = pParams->m_FullTransform;
        MatMul(&pParams->m_mView, &mSavedView, &pWorldModel->transform);
        MatMul(&pParams->m_FullTransform, &pParams->m_DeviceTimesProjection, &pParams->m_mView);

        r_StartDrawWorld(0);
        ours_DrawSolidWorldModelTree(pWorldModel);
        r_EndDrawWorld(0);

        ours_RestoreViewTransforms(&mSavedView, &mSavedFullTransform);
#endif
        sb_Free(&g_ObjectBank, pEntry);
        pLink = pNext;
    }

    dl_TieOff(&g_SolidWorldModelList);
}

void d3d_DrawTranslucentWorldModels()
{
    ours_DrawTranslucentWorldModelsList(&g_TranslucentWorldModelList, 1);
}

