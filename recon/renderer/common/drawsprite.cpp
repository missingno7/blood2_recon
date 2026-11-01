// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: drawsprite.cpp (sibling/descendant evidence); Jupiter TLVertex header seed, licence unclear.
// OURS: r_ProjectSpriteVerts name and loop body; verified with scripts/build_renderer.py at d3d.ren 2.1 0x2e7b0.
// Blood II reconstruction -- LT1 renderer sprite source candidate. Original-source ancestry is AVP2/Jupiter,
// adapted as ordinary C++ to B2.1 D3D/software and compiled under SDK 24.2a. The software list passes
// match strictly in both images; no large sprite draw body is proven by strict matching; all local layouts, function identities, and semantic branches remain labeled OURS/provisional.
// OURS (own file of the seeded unit renderer_jupiter, for its TLVertex): the body is the released AppHeaders
// MatVMul_InPlace_H (matrix_ops.h, inlined by the compiler: the right-deep evaluation of the y row and the double spill
// are that inline's code) in an `if(n) do {} while(--n)` loop (the while(n--) forms set the counter up differently).
// The AVP2 seed drawsprite.cpp FUN_1002eaf0 is the same function (NEAR_CODEGEN_ONLY 0.97). Name ours; the rest of the
// remaining large draw bodies below are best-effort reconstruction.
// Packaging (OURS): the B2 d3d.ren build compiles this file twice. DRAWSPRITE_PART 1 (drawsprite.obj) is the native
// sprite unit (0x2e460..0x32c5a, one -Qip object: compile order and .data1 0x10058f48..): the colour helper, the
// bias/projection helpers, the rotatable body, the list pass and r_DrawSprite (see the B2 section below); 3
// (drawsprite_xform.obj) is d3d_TransformSpriteVerts alone (see there). The software builds and SDK 24.2a leave
// DRAWSPRITE_PART unset and keep the earlier bodies (SDK: the clippers are called, older revision).
#include "r_slots.h"
#include "lt1_light_grid.h"
#include "3d_ops.h"
#define ASSERT(exp)		// release build
#include "struct_bank.h"
#include "counter.h"

#if !defined(DRAWSPRITE_PART) || defined(D3D_SDK242) || DRAWSPRITE_PART == 3
// B2 d3d.ren builds it alone (DRAWSPRITE_PART 3, drawsprite_xform.obj). Its native home is the polygrid unit: 0x2cbd0 lies
// between r_DrawPolyGrid and d3d_DrawTranslucentPolyGrids and its 1.0 constant (0x58ec0) is in that unit's pool, which
// cannot be laid out until r_DrawPolyGrid is reconstructed; it is not in the sprite helper unit (pool 0x58f50 there).
void d3d_TransformSpriteVerts(TLVertex *pVerts, int nVerts, DMatrix *pMat)
{
	if(nVerts)
	{
		do
		{
			MatVMul_InPlace_H(pMat, &pVerts->m_Vec);
			++pVerts;
		}
		while(--nVerts);
	}
}
#endif
#if defined(DRAWSPRITE_PART) && !defined(D3D_SDK242) && DRAWSPRITE_PART != 3
void d3d_TransformSpriteVerts(TLVertex *pVerts, int nVerts, DMatrix *pMat);
#endif

// OURS: projection pass helper (name ours), software and SDK builds; the B2 form is in the B2 section below.
struct ViewParams;
extern ViewParams g_ViewParams;
extern void ProjectVertexToScreen(TLVertex *pVert, ViewParams *pParams);

#if !defined(DRAWSPRITE_PART)
void r_ProjectSpriteVerts(TLVertex *pVerts, int nVerts)
{
    if(nVerts)
    {
        do
        {
            --nVerts;
            ProjectVertexToScreen(pVerts, &g_ViewParams);
            ++pVerts;
        }
        while(nVerts);
    }
}
#endif
#include "matrix_ops.h"

// OURS (binary-guided; AVP2 and Jupiter descendants): LT1 sprite layouts and
// function boundaries remain provisional. Source ancestry covers the callback,
// state scope, camera-facing and rotatable draw paths, and the per-edge HPOLY
// clip. B2.1 reads support SpriteInstance offsets 0x28, 0x38, 0x44, 0x54,
// 0x12c, 0x130, and 0x13c. The 300-vertex workspace is observed at d3d.ren
// 0x2e7f0. Texture cache ownership, light lookup, and fog-alpha semantics remain
// uncertain; the bodies below keep those paths explicit and ordinary C++.
// Object colour bytes +0x30..+0x33 are R, G, B, A (engine LTObject m_ColorR..m_ColorA, strict in
// servermgr_lt1.h); both renderers scale +0x30 by GlobalLightScale.x into the vertex red channel.
struct SpriteObjectColor { uint8 r, g, b, a; };
#ifndef RENDERER_SOFT
// OURS: plane expressions/layout adapted from d3d_clip.cpp; this ordinary-source
// expansion follows renderer_jupiter/polyclip.h while keeping the six clipping passes
// in the camera-facing callback's source body, as the B2 call graph suggests.
extern float g_NearZ, g_FarZ;
extern int g_nClipTests;
extern uint32 g_ClipMask;
extern TLVertex *g_pClipVerts;
#ifdef D3D_SDK242
extern int ClipNear(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipLeft(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipTop(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipRight(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipBottom(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipFar(TLVertex *, TLVertex *&, int &, TLVertex *&);
#endif
#define RSP_NEARTEST(v) (!((v).z < g_NearZ))
#define RSP_FARTEST(v) (!((v).z > g_FarZ))
#define RSP_LEFTTEST(v) (!(-(v).z >= (v).x))
#define RSP_TOPTEST(v) (!((v).y >= (v).z))
#define RSP_RIGHTTEST(v) (!((v).x >= (v).z))
#define RSP_BOTTOMTEST(v) (!(-(v).z >= (v).y))
#define RSP_DONEAR(pt1, pt2) { DVector &vOut = pOut->m_Vec; t = (g_NearZ - pt1.z) / (pt2.z - pt1.z); vOut.x = pt1.x + t * (pt2.x - pt1.x); vOut.y = pt1.y + t * (pt2.y - pt1.y); vOut.z = g_NearZ; }
#define RSP_DOFAR(pt1, pt2) { DVector &vOut = pOut->m_Vec; t = (g_FarZ - pt1.z) / (pt2.z - pt1.z); vOut.x = pt1.x + t * (pt2.x - pt1.x); vOut.y = pt1.y + t * (pt2.y - pt1.y); vOut.z = g_FarZ; }
#define RSP_DOLEFT(pt1, pt2) { DVector &vOut = pOut->m_Vec; float z; t = -(pt1.x + pt1.z) / ((pt2.x - pt1.x) + pt2.z - pt1.z); vOut.y = pt1.y + t * (pt2.y - pt1.y); z = pt1.z + t * (pt2.z - pt1.z); vOut.z = z; vOut.x = -z; }
#define RSP_DOTOP(pt1, pt2) { DVector &vOut = pOut->m_Vec; float z; t = -(pt1.y - pt1.z) / ((pt2.y - pt1.y) - pt2.z + pt1.z); vOut.x = pt1.x + t * (pt2.x - pt1.x); z = pt1.z + t * (pt2.z - pt1.z); vOut.z = z; vOut.y = z; }
#define RSP_DORIGHT(pt1, pt2) { DVector &vOut = pOut->m_Vec; float z; t = -(pt1.x - pt1.z) / ((pt2.x - pt1.x) - pt2.z + pt1.z); vOut.y = pt1.y + t * (pt2.y - pt1.y); z = pt1.z + t * (pt2.z - pt1.z); vOut.z = z; vOut.x = z; }
#define RSP_DOBOTTOM(pt1, pt2) { DVector &vOut = pOut->m_Vec; float z; t = -(pt1.y + pt1.z) / ((pt2.y - pt1.y) + pt2.z - pt1.z); vOut.x = pt1.x + t * (pt2.x - pt1.x); z = pt1.z + t * (pt2.z - pt1.z); vOut.z = z; vOut.y = -z; }
#define RSP_CLIP_BLOCK(TEST, DOCLIP) \
{ \
    int bInside[50], *pInside; uint32 nInside = 0; \
    TLVertex *pPrev, *pCur, *pEnd, *pOldOut; int iPrev, iCur; float t; \
    pCur = pVerts; pEnd = pCur + nVerts; pInside = bInside; \
    while(pCur != pEnd) { *pInside = TEST(pCur->m_Vec); nInside += *pInside; ++pInside; ++pCur; } \
    if(nInside == 0) clipped = 0; \
    else if(nInside != nVerts) { \
        pOldOut = pOut; iPrev = nVerts - 1; pPrev = pVerts + iPrev; \
        for(iCur = 0; iCur < nVerts; iCur++) { pCur = pVerts + iCur; \
            if(bInside[iPrev]) *pOut++ = *pPrev; \
            if(bInside[iPrev] != bInside[iCur]) { DOCLIP(pPrev->m_Vec, pCur->m_Vec) \
                TLVertex::ClipExtra(pPrev, pCur, pOut, t); ++pOut; } \
            iPrev = iCur; pPrev = pCur; } \
        nVerts = (int)(pOut - pOldOut); pVerts = pOldOut; pOut += nVerts; } \
}

// SDK 24.2a keeps the six plane clippers as calls; the B2.1 source expands the
// same sequence in the sprite TU. This follows the released Jupiter source pattern.
static inline int r_ClipSpriteFrustum(TLVertex *&pVerts, uint32 &nVerts)
{
#ifdef D3D_SDK242
    TLVertex *pOut = g_pClipVerts;
    int n = (int)nVerts;
    TLVertex *unusedNear, *unusedLeft, *unusedTop, *unusedRight, *unusedBottom, *unusedFar;
    if((g_ClipMask & 1) && !ClipNear((TLVertex *)&unusedNear,pVerts,n,pOut)) return 0;
    if((g_ClipMask & 4) && !ClipLeft((TLVertex *)&unusedLeft,pVerts,n,pOut)) return 0;
    if((g_ClipMask & 8) && !ClipTop((TLVertex *)&unusedTop,pVerts,n,pOut)) return 0;
    if((g_ClipMask & 0x10) && !ClipRight((TLVertex *)&unusedRight,pVerts,n,pOut)) return 0;
    if((g_ClipMask & 0x20) && !ClipBottom((TLVertex *)&unusedBottom,pVerts,n,pOut)) return 0;
    if((g_ClipMask & 2) && !ClipFar((TLVertex *)&unusedFar,pVerts,n,pOut)) return 0;
    nVerts = (uint32)n;
    return 1;
#else
    int clipped = 1;
    TLVertex *pOut = g_pClipVerts;
    if(g_ClipMask & 1) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_NEARTEST, RSP_DONEAR); }
    if(clipped && (g_ClipMask & 4)) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_LEFTTEST, RSP_DOLEFT); }
    if(clipped && (g_ClipMask & 8)) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_TOPTEST, RSP_DOTOP); }
    if(clipped && (g_ClipMask & 0x10)) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_RIGHTTEST, RSP_DORIGHT); }
    if(clipped && (g_ClipMask & 0x20)) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_BOTTOMTEST, RSP_DOBOTTOM); }
    if(clipped && (g_ClipMask & 2)) { ++g_nClipTests; RSP_CLIP_BLOCK(RSP_FARTEST, RSP_DOFAR); }
    if(!clipped) return 0;
    return 1;
#endif
}

// OURS partial view of the LT1 ViewParams (offsets measured; the world units keep their own views).
struct ViewParams
{
    uint8 m_Unknown000[0x94];
    float m_FovScaleX, m_FovScaleY;         // +0x94
    uint8 m_Unknown09c[0x80];
    DMatrix m_View;                         // +0x11c
    DMatrix m_DeviceTimesProjection;        // +0x15c
    uint8 m_Unknown19c[0x40];
    DMatrix m_FullTransform;                // +0x1dc
    uint8 m_Unknown21c[0xb4];
    DPlane m_ClipPlanes[6];                 // +0x2d0
    uint8 m_Unknown330[0x84];
    DVector m_Position;                     // +0x3b4
    DVector m_SkyPosition;
};
typedef ViewParams SpriteViewParams;
#ifdef D3D_SDK242
// OURS: SDK 24.2a's engine render-data slot points at the SDK RTextureNode:
// dimensions at +0x0c/+0x0e and the embedded renderer texture at +0x18.
struct SpriteTextureData
{
    uint8 m_Unknown00[0x0c];
    WORD m_Width, m_Height;
    uint8 m_Unknown10[8];
    float m_UScale, m_VScale;
    LPDIRECT3DTEXTURE2 m_pD3DTexture;
};
#else
// OURS: B2.1 RTexture dimensions are at +0x28/+0x2a; COM texture at +8.
struct SpriteTextureData
{
    uint8 m_Unknown00[8];
    LPDIRECT3DTEXTURE2 m_pD3DTexture;
    uint8 m_Unknown0c[0x1c];
    WORD m_Width, m_Height;
};
#endif
struct SpriteTexture { uint8 m_Unknown00[8]; SpriteTextureData *m_pRenderData; };
struct SpriteFrame { SpriteTexture *m_pTexture; };
struct SpriteAnimation { uint8 m_Unknown00[0x3c]; };
struct SpriteInstance
{
    uint8 m_Unknown00[0x28];
    uint32 m_Flags;
    uint32 m_Flags2;
    SpriteObjectColor m_Color;
    uint32 m_Unknown34;
    DVector m_Position;
    float m_Rotation[4];
    DVector m_Scale;
    uint8 m_Unknown60[0xcc];
    SpriteAnimation *m_pAnimation;
    SpriteFrame *m_pFrame;
    uint8 m_Unknown134[8];
    int m_ClipperPoly;
};
// Names/values follow the released Jupiter ltbasdefs.h assignments. The LT1 B2
// private build headers omit these SDK flag definitions.
#ifndef FLAG_FOGDISABLE
#define FLAG_FOGDISABLE (1u << 7)
#endif
#ifndef FLAG2_ADDITIVE
#define FLAG2_ADDITIVE (1u << 1)
#endif
#ifndef FLAG2_MULTIPLY
#define FLAG2_MULTIPLY (1u << 2)
#endif
extern int g_NormalTextureStage;
extern int d3d_BindWorldTexture(SharedTexture *pTexture, int stage);
extern void d3d_SetupTransformation(DVector *, float *, DVector *, DMatrix *);
#ifdef D3D_SDK242
extern float g_NormalTextureUScale, g_NormalTextureVScale;
#else
extern float g_TextureUVScale[2][2];
#endif

#ifdef D3D_SDK242
// OURS, from the native half-texel endpoints: UV bounds use the active texture
// surface size and scale. B2.1's draw bodies read table slot 0 directly; SDK
// 24.2a keeps the normal-stage pair in dedicated globals.
static void r_SpriteUVBounds(float width, float height,
                             float *uMin, float *vMin,
                             float *uMax, float *vMax)
{
    float uScale, vScale;
#ifdef D3D_SDK242
    uScale = g_NormalTextureUScale;
    vScale = g_NormalTextureVScale;
#else
    uScale = g_TextureUVScale[0][0];
    vScale = g_TextureUVScale[0][1];
#endif
    *uMin = 0.5f * uScale;
    *vMin = 0.5f * vScale;
    *uMax = (width - 0.5f) * uScale;
    *vMax = (height - 0.5f) * vScale;
}

static void r_SpriteRecordLoadedUVScale(void *pLoadedTexture)
{
#ifdef D3D_SDK242
    SpriteTextureData *pNode = (SpriteTextureData *)pLoadedTexture;
    g_NormalTextureUScale = pNode->m_UScale;
    g_NormalTextureVScale = pNode->m_VScale;
#else
    float *pScale = (float *)pLoadedTexture;
    g_TextureUVScale[g_NormalTextureStage][0] = pScale[0];
    g_TextureUVScale[g_NormalTextureStage][1] = pScale[1];
#endif
}

#endif

// Provisional renderer-side views of released LT1 world poly records. Offsets
// are corroborated by de_world_lt1.h and d3d_clippoly.cpp; world-model lookup
// is handled best-effort below; handle encoding and exact original BSP selection remain uncertain.
struct SpritePolySurface { uint8 m_Unknown00[0x4c]; DPlane *m_pPlane; };
struct SpritePolyVertex { DVector *m_pPoint; float m_U, m_V, m_LMU, m_LMV; uint8 m_Color[4]; };
struct SpriteWorldPoly
{
    uint8 m_Unknown00[0x10]; SpritePolySurface *m_pSurface;
    uint8 m_Unknown14[0x2c]; WORD m_nVertices, m_nExtraVertices;
    SpritePolyVertex m_Vertices[1];
};
// OURS, binary-guided overlay of LT1 WorldBsp::m_Nodes and Node::m_pPoly.
struct SpriteWorldNode { uint32 m_Unknown00; SpriteWorldPoly *m_pPoly; uint8 m_Unknown08[0x2c]; };
struct SpriteWorldBsp { uint8 m_Unknown00[0x10]; SpriteWorldNode *m_pNodes; uint32 m_nNodes; };
struct SpriteWorldData { SpriteWorldBsp *m_pWorldBsp, *m_pOriginalBsp; };
struct SpriteMainWorld
{
    uint8 m_Unknown00[4]; SpriteWorldBsp *m_pWorldBsp; uint8 m_Unknown08[0x24]; SpriteLightTable m_LightTable;
    uint8 m_Unknown74[0x2c]; SpriteWorldData **m_WorldModels; uint32 m_nWorldModels;
};
struct WorldBsp;
extern WorldBsp *g_pWorldBsp;
struct MainWorld;
extern MainWorld *g_pMainWorld;
struct LMSceneDesc;
extern LMSceneDesc *g_pSceneDesc;
struct LTObject;
extern void d3d_CalcLightAdd(LTObject *, DVector *);



#ifdef D3D_SDK242
// SDK 24.2a (earlier revision; the B2 forms are in the section below). Lit sprites add the
// light-grid sample and the dynamic-light add to the object colour scaled by the scene's
// GlobalLightScale (0x10052a34..3c), clamped to 0..255; FLAG_NOLIGHT gives the scaled object colour
// unclamped. SceneDesc +0x38 is not read.
extern DVector g_GlobalLightScale;
// B2 0x2e4c0 takes the colour output in EDX and a third register argument (ECX, the caller's
// camera-space position) that the body never reads; OURS keeps it as an unused parameter.
// The FLAG_NOLIGHT case is tested first: native jumps to it out of line (then-part) and its rounding temporaries take
// the lowest frame slots (first defined).
static void r_SpriteColor(SpriteInstance *pInstance, TLRGB *pColor, DVector *pUnused)
{
    DVector add, c;
    SpriteRGB lightRGB;
    pColor->a=pInstance->m_Color.a;
    if(pInstance->m_Flags & FLAG_NOLIGHT)
    {
        pColor->r=(uint8)RoundFloatToInt((float)pInstance->m_Color.r*g_GlobalLightScale.x);
        pColor->g=(uint8)RoundFloatToInt((float)pInstance->m_Color.g*g_GlobalLightScale.y);
        pColor->b=(uint8)RoundFloatToInt((float)pInstance->m_Color.b*g_GlobalLightScale.z);
    }
    else
    {
        w_GetLightVal(&((SpriteMainWorld *)g_pMainWorld)->m_LightTable,&pInstance->m_Position,&lightRGB);
        d3d_CalcLightAdd((LTObject *)pInstance,&add);
        c.x=(float)pInstance->m_Color.r*g_GlobalLightScale.x+(float)lightRGB.r+add.x;
        c.x=c.x<0.0f ? 0.0f : (c.x>255.0f ? 255.0f : c.x);
        c.y=(float)pInstance->m_Color.g*g_GlobalLightScale.y+(float)lightRGB.g+add.y;
        c.y=c.y<0.0f ? 0.0f : (c.y>255.0f ? 255.0f : c.y);
        c.z=(float)pInstance->m_Color.b*g_GlobalLightScale.z+(float)lightRGB.b+add.z;
        c.z=c.z<0.0f ? 0.0f : (c.z>255.0f ? 255.0f : c.z);
        pColor->r=(uint8)RoundFloatToInt(c.x); pColor->g=(uint8)RoundFloatToInt(c.y); pColor->b=(uint8)RoundFloatToInt(c.z);
    }
}

static void r_SpriteDrawFan(TLVertex *pVerts, DWORD nVerts)
{
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, TLVERTEX_FORMAT, pVerts, nVerts, 0);
}

// OURS: B2 depth-bias projection at2e6d0; ABI/role binary-guided.
// Body reuses existing STRICT ProjectVertexWithBias ordinary source.
// Sprite entry itself remains UNPROVEN; no SDK counterpart asserted.
#if !defined(DRAWSPRITE_PART) || DRAWSPRITE_PART == 1
void OURS_D3D_BiasProjectSpriteVertex(TLVertex *pDest, DVector *pSrc, float fBias)
{
    DMatrix *pMatrix = (DMatrix *)((uint8 *)&g_ViewParams + 0x15c);
    float zBiased = pSrc->z + fBias;
    float wBiased = 1.0f / (pMatrix->m[3][0] * pSrc->x + pMatrix->m[3][1] * pSrc->y + pMatrix->m[3][2] * zBiased + pMatrix->m[3][3]);
    float w = 1.0f / (pMatrix->m[3][0] * pSrc->x + pMatrix->m[3][1] * pSrc->y + pMatrix->m[3][2] * pSrc->z + pMatrix->m[3][3]);
    DVector vProjected(
        (pMatrix->m[0][0] * pSrc->x + pMatrix->m[0][1] * pSrc->y + pMatrix->m[0][2] * pSrc->z + pMatrix->m[0][3]) * w,
        (pMatrix->m[1][0] * pSrc->x + pMatrix->m[1][1] * pSrc->y + pMatrix->m[1][2] * pSrc->z + pMatrix->m[1][3]) * w,
        (pMatrix->m[2][0] * pSrc->x + pMatrix->m[2][1] * pSrc->y + pMatrix->m[2][2] * zBiased + pMatrix->m[2][3]) * wBiased);
    pDest->m_Vec.z = vProjected.z;
    pDest->rhw = wBiased;
    pDest->m_Vec.x = vProjected.x;
    pDest->m_Vec.y = vProjected.y;
}
#endif

#if !defined(DRAWSPRITE_PART) || DRAWSPRITE_PART == 1
static inline int r_ClipSprite(SpriteViewParams *pParams, SpriteInstance *pInstance,
                              TLVertex **ppVerts, uint32 *pNVerts, TLVertex *pOut)
{
    uint32 hPoly = (uint32)pInstance->m_ClipperPoly;
    SpriteWorldBsp *pBsp;
    SpriteWorldData *pWorldData;
    SpriteWorldPoly *pPoly;
    DPlane *pPolyPlane;
    SpritePolyVertex *pPrevPoint, *pCurPoint, *pEndPoint;
    TLVertex *pVerts = *ppVerts;
    uint32 nVerts = *pNVerts;
    int i;

    if(hPoly == 0xffffffff)
        return 1;
    if(!g_pMainWorld)
        return 0;
    if((hPoly >> 16) == 0xffff)
        pBsp = ((SpriteMainWorld *)g_pMainWorld)->m_pWorldBsp;
    else
    {
        if((hPoly >> 16) >= ((SpriteMainWorld *)g_pMainWorld)->m_nWorldModels)
            return 0;
        pWorldData = ((SpriteMainWorld *)g_pMainWorld)->m_WorldModels[hPoly >> 16];
        pBsp = pWorldData->m_pWorldBsp;
    }
    if((hPoly & 0xffff) >= pBsp->m_nNodes)
        return 0;
    pPoly = pBsp->m_pNodes[hPoly & 0xffff].m_pPoly;
    if(!pPoly)
        return 0;
    pPolyPlane = pPoly->m_pSurface->m_pPlane;
    if(pPolyPlane->m_Normal.x * pParams->m_Position.x +
       pPolyPlane->m_Normal.y * pParams->m_Position.y +
       pPolyPlane->m_Normal.z * pParams->m_Position.z - pPolyPlane->m_Dist <= 0.01f)
        return 0;

    pEndPoint = pPoly->m_Vertices + pPoly->m_nVertices;
    pPrevPoint = pEndPoint - 1;
    for(pCurPoint = pPoly->m_Vertices; pCurPoint != pEndPoint; ++pCurPoint)
    {
        DVector vecTo = *pCurPoint->m_pPoint - *pPrevPoint->m_pPoint;
        DVector planeNormal = vecTo.Cross(pPolyPlane->m_Normal);
        DVector *pPrev, *pCur;
        int bInside[50], *pIn = bInside;
        int nInside = 0, iPrev, iCur;
        float planeDist, d1, d2, t;
        planeNormal.Norm();
        planeDist = planeNormal.x * pCurPoint->m_pPoint->x +
                    planeNormal.y * pCurPoint->m_pPoint->y +
                    planeNormal.z * pCurPoint->m_pPoint->z;
        for(i = 0; i < (int)nVerts; ++i)
        {
            float d = planeNormal.x * pVerts[i].m_Vec.x + planeNormal.y * pVerts[i].m_Vec.y +
                      planeNormal.z * pVerts[i].m_Vec.z - planeDist;
            *pIn = d > 0.0f;
            nInside += *pIn++;
        }
        if(!nInside)
            return 0;
        if(nInside != (int)nVerts)
        {
            TLVertex *pOldOut = pOut;
            iPrev = (int)nVerts - 1;
            pPrev = &pVerts[iPrev].m_Vec;
            for(iCur = 0; iCur < (int)nVerts; ++iCur)
            {
                TLVertex *pPrevVert = pVerts + iPrev;
                TLVertex *pCurVert = pVerts + iCur;
                pCur = &pCurVert->m_Vec;
                if(bInside[iPrev])
                    *pOut++ = *pPrevVert;
                if(bInside[iPrev] != bInside[iCur])
                {
                    d1 = planeNormal.x * pPrev->x + planeNormal.y * pPrev->y + planeNormal.z * pPrev->z - planeDist;
                    d2 = planeNormal.x * pCur->x + planeNormal.y * pCur->y + planeNormal.z * pCur->z - planeDist;
                    t = -d1 / (d2 - d1);
                    pOut->m_Vec.x = pPrev->x + ((pCur->x - pPrev->x) * t);
                    pOut->m_Vec.y = pPrev->y + ((pCur->y - pPrev->y) * t);
                    pOut->m_Vec.z = pPrev->z + ((pCur->z - pPrev->z) * t);
                    TLVertex::ClipExtra(pPrevVert, pCurVert, pOut, t);
                    ++pOut;
                }
                iPrev = iCur;
                pPrev = pCur;
            }
            nVerts = (uint32)(pOut - pOldOut);
            pVerts = pOldOut;
            pOut += nVerts;
        }
        pPrevPoint = pCurPoint;
    }
    *ppVerts = pVerts;
    *pNVerts = nVerts;
    return 1;
}

void r_DrawRotatableSprite(SpriteViewParams *pParams, SpriteInstance *pInstance, DVector *pPos, float fScaleX, float fScaleY, SpriteTexture *pTexture)
{
    // AVP2/Jupiter whole-helper ancestry: transform four texture-sized corners,
    // clip them against the instance's world polygon into a 300-vertex workspace,
    // project the result and draw a triangle fan. LT1 world-model handle lookup is
    // layout and handle encoding remain provisional; this candidate handles main-world BSP records.
    TLVertex aClipped[300];
    TLVertex aVerts[4], *pVerts;
    DMatrix rotation;
    DVector forward, facing;
    uint32 color, nVerts;
    float width, height, uMin, vMin, uMax, vMax;
    int order[4] = {0, 1, 2, 3};
    int i;
    (void)fScaleX; (void)fScaleY;
    if(!d3d_BindWorldTexture((SharedTexture *)pTexture, g_NormalTextureStage))
        return;
    width = (float)pTexture->m_pRenderData->m_Width;
    height = (float)pTexture->m_pRenderData->m_Height;
    r_SpriteUVBounds(width, height, &uMin, &vMin, &uMax, &vMax);
    d3d_SetupTransformation(pPos, pInstance->m_Rotation, &pInstance->m_Scale, &rotation);
    forward.Init(0.0f, 0.0f, -1.0f);
    MatVMul_3x3(&facing, &rotation, &forward);
    if(facing.x * (pParams->m_Position.x - pPos->x) +
       facing.y * (pParams->m_Position.y - pPos->y) +
       facing.z * (pParams->m_Position.z - pPos->z) < 0.0f)
    { order[0] = 3; order[1] = 2; order[2] = 1; order[3] = 0; }
    r_SpriteColor(pInstance, (TLRGB *)&color, pPos);
    for(i = 0; i < 4; ++i)
    {
        int n = order[i];
        aVerts[n].m_Vec.x = (i == 0 || i == 3) ? width : -width;
        aVerts[n].m_Vec.y = i < 2 ? height : -height;
        aVerts[n].m_Vec.z = 0.0f;
        aVerts[n].color = color;
        aVerts[n].specular.color = 0;
        aVerts[n].tu = (i == 0 || i == 3) ? uMin : uMax;
        aVerts[n].tv = i < 2 ? vMin : vMax;
    }
    d3d_TransformSpriteVerts(aVerts, 4, &rotation);
    pVerts = aVerts; nVerts = 4;
    if(!r_ClipSprite(pParams, pInstance, &pVerts, &nVerts, aClipped))
        return;
    // The flat-clip transform moves the world-space quad into view space before
    // the frustum tests; the SDK plane helpers receive these transformed vertices too.
    extern void r_TransformFlatClipVertex(TLVertex *, struct ViewParams *);
    for(i = 0; i < (int)nVerts; ++i)
        r_TransformFlatClipVertex(pVerts + i, (struct ViewParams *)pParams);
    if(!r_ClipSpriteFrustum(pVerts,nVerts)) return;
    r_ProjectSpriteVerts(pVerts, (int)nVerts);
    r_SpriteDrawFan(pVerts, nVerts);
}
#elif DRAWSPRITE_PART == 2
// The draw-list unit calls these from the helper unit with plain stack calls (B2 0x32b58, 0x32bd0, 0x32c50).
void r_ProjectSpriteVerts(TLVertex *pVerts, int nVerts);
void OURS_D3D_BiasProjectSpriteVertex(TLVertex *pDest, DVector *pSrc, float fBias);
void r_DrawRotatableSprite(SpriteViewParams *pParams, SpriteInstance *pInstance, DVector *pPos, float fScaleX, float fScaleY, SpriteTexture *pTexture);
#endif

#if !defined(DRAWSPRITE_PART) || DRAWSPRITE_PART == 2
#ifdef D3D_SDK242
struct RTextureNode;
extern RTextureNode *d3d_LoadTexture(SharedTexture *);
#else
struct RTexture;
extern RTexture *d3d_LoadTexture(SharedTexture *, uint32, uint32);
#endif

void r_DrawSprite(SpriteViewParams *pParams, SpriteInstance *pInstance)
{
    DWORD fogColor, fogEnable, srcBlend, dstBlend, old[4];
    D3DRENDERSTATETYPE states[4] = {D3DRENDERSTATE_SRCBLEND, D3DRENDERSTATE_DESTBLEND,
                                    D3DRENDERSTATE_FOGENABLE, D3DRENDERSTATE_FOGCOLOR};
    SpriteTexture *pTexture;
    int i;
    float clipRadius;
    extern int d3d_GetSphereClipFlags(DVector *, float, DPlane *, DDWORD *);
    if(!pInstance->m_pAnimation || !pInstance->m_pFrame || !pInstance->m_pFrame->m_pTexture)
        return;
    pTexture = pInstance->m_pFrame->m_pTexture;
    clipRadius = pInstance->m_Scale.x;
    if(clipRadius < pInstance->m_Scale.y)
        clipRadius = pInstance->m_Scale.y;
    clipRadius *= 2.0f;
#ifdef D3D_SDK242
    g_ClipMask = 0x3f;
#else
    if(!d3d_GetSphereClipFlags(&pInstance->m_Position, clipRadius,
                               (DPlane *)((uint8 *)pParams + 0x2d0), (DDWORD *)&g_ClipMask))
        return;
#endif
    g_pD3DDevice->GetRenderState(D3DRENDERSTATE_FOGCOLOR, &fogColor);
    g_pD3DDevice->GetRenderState(D3DRENDERSTATE_FOGENABLE, &fogEnable);
    if(pInstance->m_Flags2 & FLAG2_ADDITIVE)
    { srcBlend=D3DBLEND_ONE; dstBlend=D3DBLEND_ONE; fogColor=0; }
    else if(pInstance->m_Flags2 & FLAG2_MULTIPLY)
    { srcBlend=D3DBLEND_ZERO; dstBlend=D3DBLEND_SRCCOLOR; fogColor=0xffffffff; }
    else
    { srcBlend=D3DBLEND_SRCALPHA; dstBlend=D3DBLEND_INVSRCALPHA; }
    if(pInstance->m_Flags & FLAG_FOGDISABLE) fogEnable=0;
    for(i = 0; i < 4; ++i)
        g_pD3DDevice->GetRenderState(states[i], &old[i]);
    g_pD3DDevice->SetRenderState(states[0], srcBlend);
    g_pD3DDevice->SetRenderState(states[1], dstBlend);
    g_pD3DDevice->SetRenderState(states[2], fogEnable);
    g_pD3DDevice->SetRenderState(states[3], fogColor);
    if(pInstance->m_Flags & FLAG_ROTATEABLESPRITE)
        r_DrawRotatableSprite(pParams, pInstance, &pInstance->m_Position, pInstance->m_Scale.x, pInstance->m_Scale.y, pTexture);
    else
    {
        TLVertex aVerts[4], *pVerts;
        DVector vCam;
        float fHalfX, fHalfY;
        void *pLoadedTexture;
        LPDIRECT3DTEXTURE2 pD3DTexture;
        uint32 color;
        float uMin, vMin, uMax, vMax;
        uint32 nVerts = 4;
        int clipped = 1;
#ifdef D3D_SDK242
        pLoadedTexture=d3d_LoadTexture((SharedTexture *)pTexture);
        if(!pLoadedTexture) goto sprite_restore_states;
        pD3DTexture=*(LPDIRECT3DTEXTURE2 *)((uint8 *)pLoadedTexture+0x20);
#else
        pLoadedTexture=d3d_LoadTexture((SharedTexture *)pTexture,(uint32)g_NormalTextureStage,0);
        if(!pLoadedTexture) goto sprite_restore_states;
        pD3DTexture=*(LPDIRECT3DTEXTURE2 *)((uint8 *)pLoadedTexture+8);
#endif
        r_SpriteRecordLoadedUVScale(pLoadedTexture);
        g_pD3DDevice->SetTexture(g_NormalTextureStage,pD3DTexture);
        MatVMul(&vCam, &pParams->m_View, &pInstance->m_Position);
        if(vCam.z <= 7.0f)
            goto sprite_restore_states;
        fHalfX = (float)pTexture->m_pRenderData->m_Width * pParams->m_FovScaleX * pInstance->m_Scale.x;
        fHalfY = (float)pTexture->m_pRenderData->m_Height * pParams->m_FovScaleY * pInstance->m_Scale.y;
        if(pInstance->m_Flags & FLAG_GLOWSPRITE)
        {
            float factor = (vCam.z - 10.0f) * 0.002040816f;
            if(factor < 0.0f) factor = 0.0f;
            else if(factor > 1.0f) factor = 1.0f;
            factor = 1.9f * factor + 0.1f;
            fHalfX *= factor; fHalfY *= factor;
        }
        r_SpriteColor(pInstance, (TLRGB *)&color, &vCam);
        r_SpriteUVBounds((float)pTexture->m_pRenderData->m_Width,
                         (float)pTexture->m_pRenderData->m_Height,
                         &uMin, &vMin, &uMax, &vMax);
        aVerts[0].m_Vec.Init(vCam.x - fHalfX, vCam.y + fHalfY, vCam.z);
        aVerts[1].m_Vec.Init(vCam.x + fHalfX, vCam.y + fHalfY, vCam.z);
        aVerts[2].m_Vec.Init(vCam.x + fHalfX, vCam.y - fHalfY, vCam.z);
        aVerts[3].m_Vec.Init(vCam.x - fHalfX, vCam.y - fHalfY, vCam.z);
        for(i = 0; i < 4; ++i)
        {
            aVerts[i].color = color;
            aVerts[i].specular.color = 0;
            aVerts[i].tu = (i == 1 || i == 2) ? uMax : uMin;
            aVerts[i].tv = i >= 2 ? vMax : vMin;
        }
        pVerts = aVerts;
        clipped = r_ClipSpriteFrustum(pVerts,nVerts);
        if(clipped)
        {
            if(pInstance->m_Flags & FLAG_SPRITEBIAS)
            {
                float fBias = -20.0f;
                if(fBias + vCam.z < g_NearZ)
                    fBias = g_NearZ - vCam.z;
                for(i = 0; i < (int)nVerts; ++i)
                    OURS_D3D_BiasProjectSpriteVertex(pVerts + i, &pVerts[i].m_Vec, fBias);
            }
            else
                r_ProjectSpriteVerts(pVerts, (int)nVerts);
            r_SpriteDrawFan(pVerts, nVerts);
        }
    }
sprite_restore_states:
    for(i = 3; i >= 0; --i)
        g_pD3DDevice->SetRenderState(states[i], old[i]);
}
// OURS: queue pass name and scene tick field are assigned from B2/SDK caller evidence.
struct LTObject;
struct ObjectLink { DLink m_Link; LTObject *m_pObject; };
extern StructBank g_ObjectBank;
extern DLink g_SpriteList, g_NoZSpriteList;
extern int g_bZBufferEnable;
extern ViewParams g_ViewParams;
static void d3d_DrawSpriteList(DLink *pList)
{
    DLink *pCur, *pNext;
    ObjectLink *pLink;
    Counter counter(0);
    cnt_StartCounter(&counter);
    for(pCur=pList->m_pNext; pCur!=pList; pCur=pNext)
    {
        pLink=(ObjectLink *)pCur->m_pData;
        pNext=pCur->m_pNext;
        r_DrawSprite((SpriteViewParams *)&g_ViewParams,(SpriteInstance *)pLink->m_pObject);
        sb_Free(&g_ObjectBank,pLink);
    }
    dl_TieOff(pList);
    *(*(uint32 **)((uint8 *)g_pSceneDesc+0x0c))+=cnt_EndCounter(&counter);
}

void d3d_DrawSprites()
{
    if(g_SpriteList.m_pNext==&g_SpriteList && g_NoZSpriteList.m_pNext==&g_NoZSpriteList)
        return;
    d3d_DrawSpriteList(&g_SpriteList);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE,FALSE);
    d3d_DrawSpriteList(&g_NoZSpriteList);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE,g_bZBufferEnable);
}
#endif

#elif DRAWSPRITE_PART == 1
// ---------------------------------------------------------------------------------------------------------------
// B2 2.1 (d3d.ren 0x2e460..0x32c5a): one unit holds the colour helper, the bias/projection helpers, the rotatable
// body, the list pass and the billboard body r_DrawSprite. The world-poly transform/clip/project helper, the shared
// clippers (d3d_clipper.h), the stage texture bind and the light-grid sample are expanded inline.
// ---------------------------------------------------------------------------------------------------------------
extern DVector g_GlobalLightScale;
extern int g_NormalTextureStage;
extern float g_TextureUVScale[2][2];
extern IDirect3DDevice3 *g_pD3DDevice;
extern int d3d_GetSphereClipFlags(DVector *pPos, float radius, DPlane *pPlanes, DDWORD *pFlags);
extern void d3d_SetupTransformation(DVector *, float *, DVector *, DMatrix *);
extern void r_TransformFlatClipVertex(TLVertex *pVert, ViewParams *pParams);
extern void ours_SampleModelFogAlpha(const float *position, uint8 *output);
extern void d3d_CalcLightAdd(LTObject *, DVector *);

// OURS partial view of the B2 RTexture (as in the world units): a bound stage copy's m_pData is the base texture.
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
extern RTexture *g_pBoundTextures[2];
extern RTexture *d3d_LoadTexture(SharedTexture *, uint32, uint32);
extern WORD g_CurFrameCode;
extern DLink g_Textures;
extern int g_nTextureChanges;

// The stage texture bind of the B2 draw passes (the steps of d3d_BindWorldTexture 0xae40 and its make-current core
// 0x8f60; same helpers as d3d_world_cached.cpp). The rotatable body calls the out-of-line copy 0xae40.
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
inline int d3d_BindWorldTexture(SharedTexture *pShared, int stage)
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

// B2 0x2e4c0: the sprite colour (static inline: its out-of-line copy takes -Qip register arguments and, compiled with
// the default heuristic only, calls w_GetLightVal; r_DrawSprite expands both). Lit sprites add the light-grid sample
// and the dynamic-light add to the object colour scaled by the scene's GlobalLightScale (0x10052a34..3c), clamped to
// 0..255; FLAG_NOLIGHT gives the scaled object colour unclamped. The third argument (the camera-space position) is
// not read. The FLAG_NOLIGHT case is tested first: native jumps to it out of line (then-part) and its rounding
// temporaries take the lowest frame slots (first defined).
static inline void r_SpriteColor(SpriteInstance *pInstance, TLRGB *pColor, DVector *pUnused)
{
    DVector add, c;
    SpriteRGB lightRGB;
    pColor->a=pInstance->m_Color.a;
    if(pInstance->m_Flags & FLAG_NOLIGHT)
    {
        pColor->r=(uint8)RoundFloatToInt((float)pInstance->m_Color.r*g_GlobalLightScale.x);
        pColor->g=(uint8)RoundFloatToInt((float)pInstance->m_Color.g*g_GlobalLightScale.y);
        pColor->b=(uint8)RoundFloatToInt((float)pInstance->m_Color.b*g_GlobalLightScale.z);
    }
    else
    {
        w_GetLightVal(&((SpriteMainWorld *)g_pMainWorld)->m_LightTable,&pInstance->m_Position,&lightRGB);
        d3d_CalcLightAdd((LTObject *)pInstance,&add);
        c.x=(float)pInstance->m_Color.r*g_GlobalLightScale.x+(float)lightRGB.r+add.x;
        c.x=c.x<0.0f ? 0.0f : (c.x>255.0f ? 255.0f : c.x);
        c.y=(float)pInstance->m_Color.g*g_GlobalLightScale.y+(float)lightRGB.g+add.y;
        c.y=c.y<0.0f ? 0.0f : (c.y>255.0f ? 255.0f : c.y);
        c.z=(float)pInstance->m_Color.b*g_GlobalLightScale.z+(float)lightRGB.b+add.z;
        c.z=c.z<0.0f ? 0.0f : (c.z>255.0f ? 255.0f : c.z);
        pColor->r=(uint8)RoundFloatToInt(c.x); pColor->g=(uint8)RoundFloatToInt(c.y); pColor->b=(uint8)RoundFloatToInt(c.z);
    }
}

// The camera-facing body is defined right after the colour helper: the bias/projection copies it leaves out of line
// are compiled right after their owning routine, which puts the bias packet after the colour packet (0x10058f50).
inline void OURS_D3D_BiasProjectSpriteVertex(TLVertex *pDest, DVector *pSrc, float fBias, int unused);
inline void r_ProjectSpriteVerts(TLVertex *pVerts, int nVerts, int unused);
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);

// OURS name (the Shogo Mac/Linux renderers name this body r_DrawSpriteObjectParams, same six arguments); B2
// 0x30870..0x32c31 (inline, expanded into r_DrawSprite): a camera-facing sprite, the sibling of the rotatable body with
// the same arguments. The quad is built around the camera-space position (texture size times the
// FOV scale and the object's scale; glow sprites shrink near the camera), lit and fogged, frustum-clipped in camera
// space and projected (with a depth bias for FLAG_SPRITEBIAS). Expanded inline, its call sites are decided in source
// order: the bind, the colour (with the light-grid sample) and the clip expansion fit the budget, after which the
// bias/projection helpers are called out of line.
static inline void r_DrawBillboardSprite(ViewParams *pParams, SpriteInstance *pInstance, DVector *pPos, float fScaleX, float fScaleY, SpriteTexture *pTexture)
{
    TLVertex verts[4];
    TLVertex *pVerts;
    int nVerts;
    RTexture *pRTexture;
    DVector vCameraPos;
    RGBColor fogColor;
    uint32 color;
    float width, height, halfX, halfY, uMin, vMin, uMax, vMax, factor, bias;
    int i;

    MatVMul(&vCameraPos, &pParams->m_View, pPos);
    ours_SampleModelFogAlpha((const float *)pPos, (uint8 *)&fogColor);
    if(vCameraPos.z <= 7.0f)
        return;

    if(!d3d_BindWorldTexture((SharedTexture *)pTexture, g_NormalTextureStage))
        return;

    pRTexture = (RTexture *)g_pBoundTextures[g_NormalTextureStage]->m_pData;
    width = (float)pRTexture->m_Width;
    height = (float)pRTexture->m_Height;
    uMin = g_TextureUVScale[0][0] * 2.0f;
    uMax = (width - 2.0f) * g_TextureUVScale[0][0];
    vMin = g_TextureUVScale[0][1] * 2.0f;
    vMax = (height - 2.0f) * g_TextureUVScale[0][1];
    halfX = width * fScaleX * pParams->m_FovScaleX;
    halfY = height * fScaleY * pParams->m_FovScaleY;

    if(pInstance->m_Flags & FLAG_GLOWSPRITE)
    {
        factor = (vCameraPos.z - 10.0f) * 0.0020408162f;
        factor = DCLAMP(factor, 0.0f, 1.0f);
        factor = factor * 1.9f + 0.1f;
        halfX *= factor;
        halfY *= factor;
    }

    r_SpriteColor(pInstance, (TLRGB *)&color, &vCameraPos);

    // Corner fill in the statement order of the Shogo Mac r_DrawSpriteObjectParams (CodeWarrior keeps it literal):
    // position (component stores, no _CVector::Init call), SetTCoordsRaw (a TLVertex member call there), colour,
    // specular as a 32-bit copy. Binary evidence (B2 d3d.ren 0x316d8..0x31893): the texture-coordinate stores through the
    // member's `this` are scheduled first and keep the camera position re-read per corner, while the direct component,
    // colour and specular stores do not hold back the clip dispatcher's g_ClipMask/g_pClipVerts loads. Init and a
    // whole-RGBColor specular copy (the earlier forms) both pin those loads behind the fill. OURS: the specular spelling
    // through the union member.
    VEC_SET(verts[0].m_Vec, vCameraPos.x - halfX, vCameraPos.y + halfY, vCameraPos.z);
    verts[0].SetTCoordsRaw(uMin, vMin);
    verts[0].color = color;
    verts[0].specular.color = fogColor.color;

    VEC_SET(verts[1].m_Vec, vCameraPos.x + halfX, vCameraPos.y + halfY, vCameraPos.z);
    verts[1].SetTCoordsRaw(uMax, vMin);
    verts[1].color = color;
    verts[1].specular.color = fogColor.color;

    VEC_SET(verts[2].m_Vec, vCameraPos.x + halfX, vCameraPos.y - halfY, vCameraPos.z);
    verts[2].SetTCoordsRaw(uMax, vMax);
    verts[2].color = color;
    verts[2].specular.color = fogColor.color;

    VEC_SET(verts[3].m_Vec, vCameraPos.x - halfX, vCameraPos.y - halfY, vCameraPos.z);
    verts[3].SetTCoordsRaw(uMin, vMax);
    verts[3].color = color;
    verts[3].specular.color = fogColor.color;

    pVerts = verts;
    nVerts = 4;
    if(d3d_ClipPolygon(g_ClipMask, &pVerts, &nVerts))
    {
        if(pInstance->m_Flags & FLAG_SPRITEBIAS)
        {
            bias = -20.0f;
            if(vCameraPos.z + bias < 7.0f)
                bias = 7.0f - vCameraPos.z;
            for(i = 0; i < nVerts; i++)
                OURS_D3D_BiasProjectSpriteVertex(&pVerts[i], &pVerts[i].m_Vec, bias, 0);
        }
        else
        {
            r_ProjectSpriteVerts(pVerts, nVerts, 0);
        }

        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, (DWORD)0x1c4, (LPVOID)pVerts, nVerts,
            D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
    }
}

// B2 0x2e6d0 (inline: r_DrawSprite calls its out-of-line copy with a plain stack call). Depth-biased projection of one
// camera-space vertex; the trailing argument is not read (native passes 0).
inline void OURS_D3D_BiasProjectSpriteVertex(TLVertex *pDest, DVector *pSrc, float fBias, int unused)
{
    DMatrix *pMatrix = (DMatrix *)((uint8 *)&g_ViewParams + 0x15c);
    float zBiased = pSrc->z + fBias;
    float wBiased = 1.0f / (pMatrix->m[3][0] * pSrc->x + pMatrix->m[3][1] * pSrc->y + pMatrix->m[3][2] * zBiased + pMatrix->m[3][3]);
    float w = 1.0f / (pMatrix->m[3][0] * pSrc->x + pMatrix->m[3][1] * pSrc->y + pMatrix->m[3][2] * pSrc->z + pMatrix->m[3][3]);
    DVector vProjected(
        (pMatrix->m[0][0] * pSrc->x + pMatrix->m[0][1] * pSrc->y + pMatrix->m[0][2] * pSrc->z + pMatrix->m[0][3]) * w,
        (pMatrix->m[1][0] * pSrc->x + pMatrix->m[1][1] * pSrc->y + pMatrix->m[1][2] * pSrc->z + pMatrix->m[1][3]) * w,
        (pMatrix->m[2][0] * pSrc->x + pMatrix->m[2][1] * pSrc->y + pMatrix->m[2][2] * zBiased + pMatrix->m[2][3]) * wBiased);
    pDest->m_Vec.z = vProjected.z;
    pDest->rhw = wBiased;
    pDest->m_Vec.x = vProjected.x;
    pDest->m_Vec.y = vProjected.y;
}

// B2 0x2e7b0 (inline, plain stack call from r_DrawSprite): project camera-space vertices; the trailing argument is
// not read (native passes 0).
inline void r_ProjectSpriteVerts(TLVertex *pVerts, int nVerts, int unused)
{
    if(nVerts)
    {
        do
        {
            --nVerts;
            ProjectVertexToScreen(pVerts, &g_ViewParams);
            ++pVerts;
        }
        while(nVerts);
    }
}

// The shared clippers and their dispatcher (d3d_clipper.h), expanded inline in both draw bodies.
#include "d3d_clipper.h"

// The light-grid sample, expanded inline in r_DrawSprite. Included after the clippers: its discarded copy's packet
// follows theirs (0x10058f7c).
#include "lt1_light_grid_sample.h"

// The world-poly transform/clip/project helper (as in d3d_world_cached.cpp), inlined into the rotatable body: native
// 0x2f0fd.. (flat-clip transform loop, d3d_ClipPolygon expansion, projection loop) and 0x30430.. (no clip flags: the
// in-place homogeneous transform).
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

// OURS names: the corner orders of a rotatable sprite (B2 .data 0x1004ea70 / 0x1004ea80). Seen from behind, the
// reversed order keeps the fan's winding.
static int g_SpriteBackOrder[4] = {3, 2, 1, 0};
static int g_SpriteFrontOrder[4] = {0, 1, 2, 3};

// The sprite's world-polygon clip (LT1 form of the Jupiter d3d_ClipSprite; native 0x2ebb2..0x2f0f7, inline): the quad
// is clipped against the planes through the edges of the polygon the sprite is attached to (HPOLY: world-model index
// in the high word, 0xffff for the main world BSP; node index in the low word), with polyclip.h. Nothing is drawn
// when the camera is behind that polygon. The edge plane is a DPlane local (native keeps its distance in memory
// after the normal and tests DIST_TO_PLANE).
#define PLANETEST(pt) (DIST_TO_PLANE(pt, edgePlane) > 0.0f)
#define DOPLANECLIP(pt1, pt2) \
    { \
        d1 = DIST_TO_PLANE(pt1, edgePlane); \
        d2 = DIST_TO_PLANE(pt2, edgePlane); \
        t = -d1 / (d2 - d1); \
        pOut->m_Vec.x = pt1.x + ((pt2.x - pt1.x) * t); \
        pOut->m_Vec.y = pt1.y + ((pt2.y - pt1.y) * t); \
        pOut->m_Vec.z = pt1.z + ((pt2.z - pt1.z) * t); \
    }

inline int d3d_ClipSprite(uint32 hPoly, TLVertex **ppPoints, int *pnPoints, TLVertex *pOut)
{
    SpriteWorldBsp *pBsp;
    SpriteWorldPoly *pPoly;
    SpritePolyVertex *pPrevPoint, *pCurPoint, *pEndPoint;
    DVector vecTo;
    DPlane edgePlane;
    float d1, d2;
    TLVertex *pVerts;
    int nVerts;
    uint32 iWorld, iPoly;

    if(!g_pMainWorld)
        return 0;
    iPoly = hPoly & 0xffff;
    iWorld = hPoly >> 16;
    if(iWorld == 0xffff)
        pBsp = ((SpriteMainWorld *)g_pMainWorld)->m_pWorldBsp;
    else
    {
        if(iWorld >= ((SpriteMainWorld *)g_pMainWorld)->m_nWorldModels)
            return 0;
        pBsp = ((SpriteMainWorld *)g_pMainWorld)->m_WorldModels[iWorld]->m_pWorldBsp;
    }
    if(iPoly >= pBsp->m_nNodes)
        return 0;
    pPoly = pBsp->m_pNodes[iPoly].m_pPoly;
    if(!pPoly)
        return 0;

    if(DIST_TO_PLANE(g_ViewParams.m_Position, *pPoly->m_pSurface->m_pPlane) <= 0.01f)
        return 0;

    pVerts = *ppPoints;
    nVerts = *pnPoints;
    pEndPoint = &pPoly->m_Vertices[pPoly->m_nVertices];
    pPrevPoint = pEndPoint - 1;
    for(pCurPoint = pPoly->m_Vertices; pCurPoint != pEndPoint; pCurPoint++)
    {
        VEC_SUB(vecTo, *pCurPoint->m_pPoint, *pPrevPoint->m_pPoint);
        VEC_CROSS(edgePlane.m_Normal, vecTo, pPoly->m_pSurface->m_pPlane->m_Normal);
        VEC_NORM(edgePlane.m_Normal);
        edgePlane.m_Dist = VEC_DOT(edgePlane.m_Normal, *pCurPoint->m_pPoint);

        ++g_nClipTests;
        {
            #define T TLVertex
            #define CLIPTEST PLANETEST
            #define DOCLIP DOPLANECLIP
            #include "polyclip.h"
            #undef CLIPTEST
            #undef DOCLIP
            #undef T
        }

        pPrevPoint = pCurPoint;
    }

    *ppPoints = pVerts;
    *pnPoints = nVerts;
    return 1;
}

// B2 0x2e7f0 (static: -Qip register arguments, no stub): a sprite drawn in its own plane. The texture-sized quad is
// transformed by the object's rotation and scale, clipped to its world polygon if it has one, then transformed,
// frustum-clipped and projected like a world polygon. The scale arguments are not read.
static void r_DrawRotatableSprite(ViewParams *pParams, SpriteInstance *pInstance, DVector *pPos, float fScaleX, float fScaleY, SpriteTexture *pTexture)
{
    TLVertex verts[4];
    TLVertex clippedVerts[300];
    TLVertex *pVerts, *pVert;
    int nVerts;
    DMatrix mat;
    DVector forward, toCamera, vCameraPos;
    float width, height, uMin, vMin, uMax, vMax;
    int *pOrder;
    uint32 color;
    RGBColor fogColor;
    RTexture *pRTexture;

    if(!d3d_BindWorldTexture((SharedTexture *)pTexture, g_NormalTextureStage))
        return;

    pRTexture = (RTexture *)g_pBoundTextures[g_NormalTextureStage]->m_pData;
    width = (float)pRTexture->m_Width;
    height = (float)pRTexture->m_Height;

    ours_SampleModelFogAlpha((const float *)&pInstance->m_Position, (uint8 *)&fogColor);

    uMin = 2.0f * g_TextureUVScale[0][0];
    uMax = (width - 2.0f) * g_TextureUVScale[0][0];
    vMin = 2.0f * g_TextureUVScale[0][1];
    vMax = (height - 2.0f) * g_TextureUVScale[0][1];

    d3d_SetupTransformation(&pInstance->m_Position, pInstance->m_Rotation, &pInstance->m_Scale, &mat);
    VEC_SET(forward, 0.0f, 0.0f, -1.0f);
    MatVMul_InPlace_3x3(&mat, &forward);
    VEC_SUB(toCamera, pParams->m_Position, *pPos);
    pOrder = VEC_DOT(toCamera, forward) < 0.0f ? g_SpriteBackOrder : g_SpriteFrontOrder;

    MatVMul(&vCameraPos, &pParams->m_View, &pInstance->m_Position);
    r_SpriteColor(pInstance, (TLRGB *)&color, &vCameraPos);

    pVert = &verts[pOrder[0]];
    pVert->m_Vec.Init(-width, height, 0.0f);
    pVert->color = color;
    pVert->specular = fogColor;
    pVert->tu = uMin;
    pVert->tv = vMin;

    pVert = &verts[pOrder[1]];
    pVert->m_Vec.Init(width, height, 0.0f);
    pVert->color = color;
    pVert->specular = fogColor;
    pVert->tu = uMax;
    pVert->tv = vMin;

    pVert = &verts[pOrder[2]];
    pVert->m_Vec.Init(width, -height, 0.0f);
    pVert->color = color;
    pVert->specular = fogColor;
    pVert->tu = uMax;
    pVert->tv = vMax;

    pVert = &verts[pOrder[3]];
    pVert->m_Vec.Init(-width, -height, 0.0f);
    pVert->color = color;
    pVert->specular = fogColor;
    pVert->tu = uMin;
    pVert->tv = vMax;

    d3d_TransformSpriteVerts(verts, 4, &mat);

    pVerts = verts;
    nVerts = 4;
    if(pInstance->m_ClipperPoly != INVALID_HPOLY)
    {
        if(!d3d_ClipSprite(pInstance->m_ClipperPoly, &pVerts, &nVerts, clippedVerts))
            return;
    }

    if(TransformClipProject(&pVerts, &nVerts, &g_ViewParams, 0))
    {
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, (DWORD)0x1c4, (LPVOID)pVerts, nVerts,
            D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
    }
}

// OURS: queue pass name and scene tick field are assigned from B2/SDK caller evidence.
struct ObjectLink { DLink m_Link; LTObject *m_pObject; };
extern StructBank g_ObjectBank;
extern DLink g_SpriteList, g_NoZSpriteList;
extern int g_bZBufferEnable;
void r_DrawSprite(ViewParams *pParams, SpriteInstance *pInstance);
static void d3d_DrawSpriteList(DLink *pList)
{
    DLink *pCur, *pNext;
    ObjectLink *pLink;
    Counter counter(0);
    cnt_StartCounter(&counter);
    for(pCur=pList->m_pNext; pCur!=pList; pCur=pNext)
    {
        pLink=(ObjectLink *)pCur->m_pData;
        pNext=pCur->m_pNext;
        r_DrawSprite(&g_ViewParams,(SpriteInstance *)pLink->m_pObject);
        sb_Free(&g_ObjectBank,pLink);
    }
    dl_TieOff(pList);
    *(*(uint32 **)((uint8 *)g_pSceneDesc+0x0c))+=cnt_EndCounter(&counter);
}

void d3d_DrawSprites()
{
    if(g_SpriteList.m_pNext==&g_SpriteList && g_NoZSpriteList.m_pNext==&g_NoZSpriteList)
        return;
    d3d_DrawSpriteList(&g_SpriteList);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE,FALSE);
    d3d_DrawSpriteList(&g_NoZSpriteList);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE,g_bZBufferEnable);
}

// B2 0x307b8 (stub 0x307b0: d3d_DrawSprites calls it in-unit): one sprite: frustum flags from its bounding sphere,
// then the rotatable or the camera-facing body.
void r_DrawSprite(ViewParams *pParams, SpriteInstance *pInstance)
{
    SpriteFrame *pFrame;
    float radius;

    pFrame = pInstance->m_pFrame;
    if(pInstance->m_pAnimation && pFrame && pFrame->m_pTexture)
    {
        radius = DMAX(pInstance->m_Scale.x, pInstance->m_Scale.y) * 362.038666f;
        if(d3d_GetSphereClipFlags(&pInstance->m_Position, radius, pParams->m_ClipPlanes, (DDWORD *)&g_ClipMask))
        {
            if(pInstance->m_Flags & FLAG_ROTATEABLESPRITE)
                r_DrawRotatableSprite(pParams, pInstance, &pInstance->m_Position, pInstance->m_Scale.x,
                    pInstance->m_Scale.y, pFrame->m_pTexture);
            else
                r_DrawBillboardSprite(pParams, pInstance, &pInstance->m_Position, pInstance->m_Scale.x,
                    pInstance->m_Scale.y, pFrame->m_pTexture);
        }
    }
}
#endif

#undef RSP_CLIP_BLOCK
#undef RSP_NEARTEST
#undef RSP_FARTEST
#undef RSP_LEFTTEST
#undef RSP_TOPTEST
#undef RSP_RIGHTTEST
#undef RSP_BOTTOMTEST
#undef RSP_DONEAR
#undef RSP_DOFAR
#undef RSP_DOLEFT
#undef RSP_DOTOP
#undef RSP_DORIGHT
#undef RSP_DOBOTTOM
#else
// OURS: software renderer path, reconstructed as ordinary scan-converted
// textured triangles. The symbol boundaries are B2 soft.ren 0x1f540 and
// 0x1de80; the SDK correspondences 0x1d7b0 and 0x1c1a0 are provisional.
// The software renderer uses its indexed/swizzled texture and 16-bit palette
// surface path; all member labels and screen/depth conventions below remain
// binary-guided hypotheses until per-function convergence resolves them.
struct SpriteViewParams
{
    uint8 m_Unknown000[0x94];
    float m_FovScaleX, m_FovScaleY;
    uint8 m_Unknown09c[0x80];
    DMatrix m_View;
    DMatrix m_DeviceTimesProjection;
    uint8 m_Unknown19c[0x40];
    DMatrix m_InverseView;
    uint8 m_Unknown21c[0x198];
    DVector m_Position;
    DVector m_SkyPosition;
};
struct SpriteTexture { uint8 m_Unknown00[8]; void *m_pRenderData; };
struct SpriteFrame { SpriteTexture *m_pTexture; };
struct SpriteAnimation { uint8 m_Unknown00[0x3c]; };
struct SpriteInstance
{
    uint8 m_Unknown00[0x28];
    uint32 m_Flags, m_Flags2;
    SpriteObjectColor m_Color;
    uint32 m_Unknown34;
    DVector m_Position;
    float m_Rotation[4];
    DVector m_Scale;
    uint8 m_Unknown60[0xcc];
    SpriteAnimation *m_pAnimation;
    SpriteFrame *m_pFrame;
    uint8 m_Unknown134[8];
    int m_ClipperPoly;
};
struct SoftMip { uint32 m_Width, m_Height; uint8 *m_pData; };
struct SoftTexture { DLink m_Link; SharedTexture *m_pShared; void *m_pPalette; SoftMip m_Mips[4]; uint32 m_AlphaRef; int m_nMipmaps; };
struct SoftTextureRef { SoftTexture *m_pTexture; int m_MipLevel; void *m_pData, *m_pData2; };
struct SpritePalette { WORD m_Ramps[32][256]; };
struct SpriteWorldPoly { uint8 m_Unknown00[0x10]; void *m_pSurface; uint8 m_Unknown14[0x2c]; WORD m_nVertices, m_nExtraVertices; };
struct SpriteWorldBsp { uint8 m_Unknown00[0x4c]; SpriteWorldPoly **m_Polies; uint32 m_nPolies; };
struct SpriteWorldData { SpriteWorldBsp *m_pWorldBsp, *m_pOriginalBsp; };
struct SpriteMainWorld
{
    uint8 m_Unknown00[4]; SpriteWorldBsp *m_pWorldBsp; uint8 m_Unknown08[0x24]; SpriteLightTable m_LightTable;
    uint8 m_Unknown74[0x2c]; SpriteWorldData **m_WorldModels; uint32 m_nWorldModels;
};
struct SpritePlane { DVector m_Normal; float m_Dist; };
struct SpriteSurface { uint8 m_Unknown00[0x4c]; SpritePlane *m_pPlane; };
struct SpritePolyVertex { DVector *m_pPoint; float m_U, m_V, m_LMU, m_LMV; uint8 m_Color[4]; };
struct SpriteWorldPolyFull
{
    uint8 m_Unknown00[0x10]; SpriteSurface *m_pSurface;
    uint8 m_Unknown14[0x2c]; WORD m_nVertices, m_nExtraVertices;
    SpritePolyVertex m_Vertices[1];
};
struct MainWorld;
extern MainWorld *g_pMainWorld;
struct LMSceneDesc;
extern LMSceneDesc *g_pSceneDesc;
extern float g_NearZ, g_FarZ;
extern uint32 g_ClipMask;
extern TLVertex *g_pClipVerts;
extern uint8 *g_pScreenBytes;
extern int g_ScreenPitch, g_ScreenPitchWords;
extern uint32 g_dwScreenWidth, g_dwScreenHeight;
extern uint32 *g_pZbuffer;
extern int g_ZBPitchDWords;
extern SoftTextureRef g_CurTexture;
extern SoftTextureRef *g_pCurTexture;
extern uint32 g_WidthShifts[];
class CSWStipple { public: static uint8 *m_pStippleMap[100]; };
extern int d3d_SetTexture(SharedTexture *pTexture, int nUnused, int iMip);
extern void d3d_BindTexture(SharedTexture *pTexture);
extern void d3d_SetupTransformation(DVector *, float *, DVector *, DMatrix *);
struct LTObject;
extern void d3d_CalcLightAdd(LTObject *, DVector *);

static int r_SoftInside(const DVector &v, int plane)
{
    switch(plane)
    {
    case 0: return v.z >= g_NearZ;
    case 1: return v.x + v.z >= 0.0f;
    case 2: return v.z - v.y >= 0.0f;
    case 3: return v.z - v.x >= 0.0f;
    case 4: return v.y + v.z >= 0.0f;
    default: return v.z <= g_FarZ;
    }
}

static float r_SoftDistance(const DVector &v, int plane)
{
    switch(plane)
    {
    case 0: return v.z - g_NearZ;
    case 1: return v.x + v.z;
    case 2: return v.z - v.y;
    case 3: return v.z - v.x;
    case 4: return v.y + v.z;
    default: return g_FarZ - v.z;
    }
}

static int r_SoftClipPlane(TLVertex *&pVerts, uint32 &nVerts, TLVertex *pOut, int plane)
{
    TLVertex *pStart = pOut;
    uint32 i;
    if(!nVerts) return 0;
    for(i=0;i<nVerts;i++)
    {
        TLVertex *pA=&pVerts[i], *pB=&pVerts[(i+1)%nVerts];
        int inA=r_SoftInside(pA->m_Vec,plane), inB=r_SoftInside(pB->m_Vec,plane);
        if(inA) *pOut++=*pA;
        if(inA != inB)
        {
            float dA=r_SoftDistance(pA->m_Vec,plane), dB=r_SoftDistance(pB->m_Vec,plane);
            float t=dA/(dA-dB);
            pOut->m_Vec.x=pA->m_Vec.x+t*(pB->m_Vec.x-pA->m_Vec.x);
            pOut->m_Vec.y=pA->m_Vec.y+t*(pB->m_Vec.y-pA->m_Vec.y);
            pOut->m_Vec.z=pA->m_Vec.z+t*(pB->m_Vec.z-pA->m_Vec.z);
            TLVertex::ClipExtra(pA,pB,pOut,t);
            ++pOut;
        }
    }
    nVerts=(uint32)(pOut-pStart);
    pVerts=pStart;
    return nVerts != 0;
}

static int r_SoftClipFrustum(TLVertex *&pVerts, uint32 &nVerts, TLVertex *pScratch)
{
#ifdef SOFT_SDK242
    // SDK software has the same TLVertex/polyclip reference ABI. The six
    // identities are static role mappings; their allocator context remains unproven.
    extern int ClipNear(TLVertex *, TLVertex *&, int &, TLVertex *&);
    extern int ClipLeft(TLVertex *, TLVertex *&, int &, TLVertex *&);
    extern int ClipTop(TLVertex *, TLVertex *&, int &, TLVertex *&);
    extern int ClipRight(TLVertex *, TLVertex *&, int &, TLVertex *&);
    extern int ClipBottom(TLVertex *, TLVertex *&, int &, TLVertex *&);
    extern int ClipFar(TLVertex *, TLVertex *&, int &, TLVertex *&);
    TLVertex *pOut = g_pClipVerts;
    TLVertex *unusedNear, *unusedLeft, *unusedTop, *unusedRight, *unusedBottom, *unusedFar;
    int n = (int)nVerts;
    if((g_ClipMask & 1) && !ClipNear((TLVertex *)&unusedNear,pVerts,n,pOut)) return 0;
    if((g_ClipMask & 4) && !ClipLeft((TLVertex *)&unusedLeft,pVerts,n,pOut)) return 0;
    if((g_ClipMask & 8) && !ClipTop((TLVertex *)&unusedTop,pVerts,n,pOut)) return 0;
    if((g_ClipMask & 0x10) && !ClipRight((TLVertex *)&unusedRight,pVerts,n,pOut)) return 0;
    if((g_ClipMask & 0x20) && !ClipBottom((TLVertex *)&unusedBottom,pVerts,n,pOut)) return 0;
    if((g_ClipMask & 2) && !ClipFar((TLVertex *)&unusedFar,pVerts,n,pOut)) return 0;
    nVerts = (uint32)n;
    return 1;
#else
    TLVertex *pFirst=pScratch, *pSecond=pScratch+300;
    int plane;
    for(plane=0;plane<6;plane++)
    {
        TLVertex *pOut;
        if((uint32)pVerts >= (uint32)pFirst && (uint32)pVerts < (uint32)pSecond) pOut=pSecond;
        else pOut=pFirst;
        if((g_ClipMask & (plane==0?1:plane==5?2:1<<(plane+1))) &&
           !r_SoftClipPlane(pVerts,nVerts,pOut,plane))
            return 0;
    }
    return 1;
#endif
}

static int r_SoftBindSprite(SpriteTexture *pTexture)
{
    if(!pTexture) return 0;
    d3d_BindTexture((SharedTexture *)pTexture);
    if(!d3d_SetTexture((SharedTexture *)pTexture,0,0) || !g_pCurTexture || !g_CurTexture.m_pTexture)
        return 0;
    return 1;
}

static void r_SoftDrawTriangle(TLVertex *a, TLVertex *b, TLVertex *c, uint32 color, uint8 alpha)
{
    SoftTexture *pTexture=g_CurTexture.m_pTexture;
    SoftMip *pMip;
    SpritePalette *pPalette;
    uint8 *pTexels;
    int mip, minX, minY, maxX, maxY, x, y;
    float ax,ay,bx,by,cx,cy,area;
    uint32 intensity, ramp;
    uint8 *pStipple=0;
    if(!pTexture || !pTexture->m_pPalette || !g_pScreenBytes || !g_dwScreenWidth || !g_dwScreenHeight)
        return;
    mip=g_CurTexture.m_MipLevel;
    if(mip<0 || mip>=pTexture->m_nMipmaps) return;
    pMip=&pTexture->m_Mips[mip];
    pPalette=(SpritePalette *)pTexture->m_pPalette;
    pTexels=pMip->m_pData;
    if(!pTexels || !pMip->m_Width || !pMip->m_Height) return;
    ax=a->m_Vec.x; ay=a->m_Vec.y;
    bx=b->m_Vec.x; by=b->m_Vec.y;
    cx=c->m_Vec.x; cy=c->m_Vec.y;
    area=(bx-ax)*(cy-ay)-(by-ay)*(cx-ax);
    if(area==0.0f) return;
    minX=(int)ax; if((int)bx<minX) minX=(int)bx; if((int)cx<minX) minX=(int)cx;
    maxX=(int)ax; if((int)bx>maxX) maxX=(int)bx; if((int)cx>maxX) maxX=(int)cx;
    minY=(int)ay; if((int)by<minY) minY=(int)by; if((int)cy<minY) minY=(int)cy;
    maxY=(int)ay; if((int)by>maxY) maxY=(int)by; if((int)cy>maxY) maxY=(int)cy;
    if(minX<0) minX=0; if(minY<0) minY=0;
    if(maxX>=(int)g_dwScreenWidth) maxX=(int)g_dwScreenWidth-1;
    if(maxY>=(int)g_dwScreenHeight) maxY=(int)g_dwScreenHeight-1;
    intensity=(((color>>16)&255)+((color>>8)&255)+(color&255))/3;
    ramp=intensity>>3;
    if(alpha<255 && CSWStipple::m_pStippleMap[50])
        pStipple=CSWStipple::m_pStippleMap[((uint32)alpha*100)>>8];
    for(y=minY;y<=maxY;y++) for(x=minX;x<=maxX;x++)
    {
        float px=(float)x+0.5f, py=(float)y+0.5f;
        float wa=((bx-px)*(cy-py)-(by-py)*(cx-px))/area;
        float wb=((cx-px)*(ay-py)-(cy-py)*(ax-px))/area;
        float wc=1.0f-wa-wb;
        float reciprocal, u, v, z;
        uint32 tx,ty,shift,offset,depth;
        uint8 texel;
        uint32 *pDepth;
        if(wa<0.0f || wb<0.0f || wc<0.0f) continue;
        if(pStipple && !(pStipple[y&7] & (0x80>>(x&7)))) continue;
        reciprocal=wa*a->rhw+wb*b->rhw+wc*c->rhw;
        if(reciprocal==0.0f) continue;
        u=(wa*a->tu*a->rhw+wb*b->tu*b->rhw+wc*c->tu*c->rhw)/reciprocal;
        v=(wa*a->tv*a->rhw+wb*b->tv*b->rhw+wc*c->tv*c->rhw)/reciprocal;
        tx=(uint32)(u*(float)pMip->m_Width)&(pMip->m_Width-1);
        ty=(uint32)(v*(float)pMip->m_Height)&(pMip->m_Height-1);
        shift=g_WidthShifts[pMip->m_Width];
        offset=((ty>>2)<<shift)+((tx>>2)<<4)+(tx&3)+((ty&3)<<2);
        texel=pTexels[offset];
        if(texel==0 || texel<pTexture->m_AlphaRef) continue;
        z=wa*a->m_Vec.z+wb*b->m_Vec.z+wc*c->m_Vec.z;
        depth=(uint32)(z*16777215.0f);
        pDepth=g_pZbuffer ? g_pZbuffer+y*g_ZBPitchDWords+x : 0;
        if(pDepth && depth>*pDepth) continue;
        ((WORD *)(g_pScreenBytes+y*g_ScreenPitch))[x]=pPalette->m_Ramps[ramp][texel];
        if(pDepth) *pDepth=depth;
    }
}

static void r_SoftDrawFan(TLVertex *pVerts, uint32 nVerts, uint32 color, uint8 alpha)
{
    uint32 i;
    for(i=2;i<nVerts;i++) r_SoftDrawTriangle(&pVerts[0],&pVerts[i-1],&pVerts[i],color,alpha);
}

static int r_SoftClipWorld(SpriteInstance *pInstance, SpriteViewParams *pParams,
                           TLVertex **ppVerts, uint32 *pNVerts, TLVertex *pScratch)
{
    uint32 h=(uint32)pInstance->m_ClipperPoly, count=*pNVerts;
    SpriteWorldData *pData;
    SpriteWorldBsp *pBsp;
    SpriteWorldPoly *pPoly;
    SpriteWorldPolyFull *pFull;
    SpritePlane *pPlane;
    TLVertex *pVerts=*ppVerts, *pOut=pScratch;
    SpritePolyVertex *pPrev,*pCur,*pEnd;
    if(h==0xffffffff) return 1;
    if(!g_pMainWorld || (h>>16)>=((SpriteMainWorld *)g_pMainWorld)->m_nWorldModels || !((SpriteMainWorld *)g_pMainWorld)->m_WorldModels) return 0;
    pData=((SpriteMainWorld *)g_pMainWorld)->m_WorldModels[h>>16];
    if(!pData || !pData->m_pOriginalBsp) return 0;
    pBsp=pData->m_pOriginalBsp;
    if((h&0xffff)>=pBsp->m_nPolies) return 0;
    pPoly=pBsp->m_Polies[h&0xffff]; pFull=(SpriteWorldPolyFull *)pPoly;
    if(!pFull || !pFull->m_pSurface || !pFull->m_pSurface->m_pPlane) return 0;
    pPlane=pFull->m_pSurface->m_pPlane;
    if(pPlane->m_Normal.Dot(pParams->m_Position)-pPlane->m_Dist<=0.01f) return 0;
    pEnd=pFull->m_Vertices+pFull->m_nVertices; pPrev=pEnd-1;
    for(pCur=pFull->m_Vertices;pCur!=pEnd;++pCur)
    {
        DVector edge=*pCur->m_pPoint-*pPrev->m_pPoint;
        DVector n=edge.Cross(pPlane->m_Normal); n.Norm();
        float dist=n.Dot(*pCur->m_pPoint);
        TLVertex *pStart=pOut;
        uint32 i,inside=0;
        int marks[50];
        for(i=0;i<count;i++) { float d=n.Dot(pVerts[i].m_Vec)-dist; marks[i]=d>0.0f; inside+=marks[i]; }
        if(!inside) return 0;
        if(inside!=count)
        {
            for(i=0;i<count;i++)
            {
                uint32 prev=(i+count-1)%count;
                TLVertex *a=&pVerts[prev],*b=&pVerts[i];
                if(marks[prev]) *pOut++=*a;
                if(marks[prev]!=marks[i])
                {
                    float da=n.Dot(a->m_Vec)-dist, db=n.Dot(b->m_Vec)-dist, t=-da/(db-da);
                    pOut->m_Vec.x=a->m_Vec.x+t*(b->m_Vec.x-a->m_Vec.x);
                    pOut->m_Vec.y=a->m_Vec.y+t*(b->m_Vec.y-a->m_Vec.y);
                    pOut->m_Vec.z=a->m_Vec.z+t*(b->m_Vec.z-a->m_Vec.z);
                    TLVertex::ClipExtra(a,b,pOut,t); ++pOut;
                }
            }
            count=(uint32)(pOut-pStart); pVerts=pStart; pOut+=count;
        }
        pPrev=pCur;
    }
    *ppVerts=pVerts; *pNVerts=count;
    return 1;
}

// B2 soft.ren r_DrawSprite 0x1f540 (colour at 0x1ff43..0x20178) uses the same form as d3d.ren: the
// object colour scaled by the raw GlobalLightScale copy (0x1003b8d4..dc), plus the light-grid
// sample and the dynamic-light add, clamped to 0..255; FLAG_NOLIGHT gives the scaled colour.
extern DVector g_GlobalLightScale;
static uint32 r_SoftSpriteColor(SpriteInstance *pInstance)
{
    TLRGB color;
    color.a=pInstance->m_Color.a;
    if(!(pInstance->m_Flags & FLAG_NOLIGHT))
    {
        SpriteRGB lightRGB; DVector add,c;
        w_GetLightVal(&((SpriteMainWorld *)g_pMainWorld)->m_LightTable,&pInstance->m_Position,&lightRGB);
        d3d_CalcLightAdd((LTObject *)pInstance,&add);
        c.x=(float)pInstance->m_Color.r*g_GlobalLightScale.x+(float)lightRGB.r+add.x;
        if(c.x<0.0f)c.x=0.0f; else if(c.x>255.0f)c.x=255.0f;
        c.y=(float)pInstance->m_Color.g*g_GlobalLightScale.y+(float)lightRGB.g+add.y;
        if(c.y<0.0f)c.y=0.0f; else if(c.y>255.0f)c.y=255.0f;
        c.z=(float)pInstance->m_Color.b*g_GlobalLightScale.z+(float)lightRGB.b+add.z;
        if(c.z<0.0f)c.z=0.0f; else if(c.z>255.0f)c.z=255.0f;
        color.r=(uint8)RoundFloatToInt(c.x); color.g=(uint8)RoundFloatToInt(c.y); color.b=(uint8)RoundFloatToInt(c.z);
    }
    else
    {
        color.r=(uint8)RoundFloatToInt((float)pInstance->m_Color.r*g_GlobalLightScale.x);
        color.g=(uint8)RoundFloatToInt((float)pInstance->m_Color.g*g_GlobalLightScale.y);
        color.b=(uint8)RoundFloatToInt((float)pInstance->m_Color.b*g_GlobalLightScale.z);
    }
    return *(uint32 *)&color;
}

static void r_SoftClipToView(SpriteViewParams *pParams, TLVertex *pVerts, uint32 *pCount, TLVertex *pScratch)
{
    uint32 i;
    for(i=0;i<*pCount;i++) MatVMul(&pVerts[i].m_Vec,&pParams->m_View,&pVerts[i].m_Vec);
    if(r_SoftClipFrustum(pVerts,*pCount,pScratch))
        r_ProjectSpriteVerts(pVerts,(int)*pCount);
    else
        *pCount=0;
}

void r_DrawRotatableSprite(SpriteViewParams *pParams, SpriteInstance *pInstance,
                                      DVector *pPos, float fScaleX, float fScaleY, SpriteTexture *pTexture)
{
    TLVertex verts[4], scratch[600], *pVerts=verts;
    DMatrix rotation;
    DVector forward,facing;
    uint32 color,n=4;
    int order[4]={0,1,2,3};
    int i;
    float width,height;
    (void)fScaleX; (void)fScaleY;
    if(!r_SoftBindSprite(pTexture)) return;
    width=(float)g_CurTexture.m_pTexture->m_Mips[g_CurTexture.m_MipLevel].m_Width;
    height=(float)g_CurTexture.m_pTexture->m_Mips[g_CurTexture.m_MipLevel].m_Height;
    d3d_SetupTransformation(pPos,pInstance->m_Rotation,&pInstance->m_Scale,&rotation);
    forward.Init(0.0f,0.0f,-1.0f); MatVMul_3x3(&facing,&rotation,&forward);
    if(facing.x*(pParams->m_Position.x-pPos->x)+
       facing.y*(pParams->m_Position.y-pPos->y)+
       facing.z*(pParams->m_Position.z-pPos->z)<0.0f)
    { order[0]=3; order[1]=2; order[2]=1; order[3]=0; }
    color=r_SoftSpriteColor(pInstance);
    for(i=0;i<4;i++)
    {
        int nVert=order[i];
        float x=(i==0||i==3)?width:-width, y=i<2?height:-height;
        verts[nVert].m_Vec.Init(x,y,0.0f); verts[nVert].color=color; verts[nVert].specular.color=0;
        verts[nVert].tu=(i==0||i==3)?0.0f:1.0f; verts[nVert].tv=i<2?0.0f:1.0f;
    }
    d3d_TransformSpriteVerts(verts,4,&rotation);
    if(!r_SoftClipWorld(pInstance,pParams,&pVerts,&n,scratch)) return;
    // Transform each world-space result into view space before clipping the frustum.
    extern void r_TransformFlatClipVertex(TLVertex *, struct ViewParams *);
    for(i=0;i<(int)n;i++)
        r_TransformFlatClipVertex(pVerts + i,(struct ViewParams *)pParams);
    if(!r_SoftClipFrustum(pVerts,n,scratch)) return;
    r_ProjectSpriteVerts(pVerts,(int)n);
    r_SoftDrawFan(pVerts,n,color,pInstance->m_Color.a);
}

void r_DrawSprite(SpriteInstance *pInstance)
{
    SpriteViewParams *pParams=(SpriteViewParams *)&g_ViewParams;
    SpriteTexture *pTexture;
    TLVertex verts[4], scratch[600], *pVerts=verts;
    DVector camera;
    float halfX,halfY;
    uint32 color,n=4;
    int i;
    float clipRadius;
    extern int d3d_GetSphereClipFlags(DVector *, float, DPlane *, DDWORD *);
    if(!pInstance->m_pAnimation || !pInstance->m_pFrame || !pInstance->m_pFrame->m_pTexture) return;
    pTexture=pInstance->m_pFrame->m_pTexture;
    clipRadius=pInstance->m_Scale.x;
    if(clipRadius<pInstance->m_Scale.y) clipRadius=pInstance->m_Scale.y;
    clipRadius*=2.0f;
#ifdef D3D_SDK242
    g_ClipMask=0x3f;
#else
    if(!d3d_GetSphereClipFlags(&pInstance->m_Position,clipRadius,
                               (DPlane *)((uint8 *)pParams+0x2d0),(DDWORD *)&g_ClipMask)) return;
#endif
    if(pInstance->m_Flags & FLAG_ROTATEABLESPRITE)
    {
        r_DrawRotatableSprite(pParams,pInstance,&pInstance->m_Position,
                              pInstance->m_Scale.x,pInstance->m_Scale.y,pTexture);
        return;
    }
    if(!d3d_SetTexture((SharedTexture *)pTexture,3,0)) return;
    MatVMul(&camera,&pParams->m_View,&pInstance->m_Position);
    if(camera.z<=7.0f) return;
    halfX=(float)g_CurTexture.m_pTexture->m_Mips[g_CurTexture.m_MipLevel].m_Width*pParams->m_FovScaleX*pInstance->m_Scale.x;
    halfY=(float)g_CurTexture.m_pTexture->m_Mips[g_CurTexture.m_MipLevel].m_Height*pParams->m_FovScaleY*pInstance->m_Scale.y;
    if(pInstance->m_Flags & FLAG_GLOWSPRITE)
    {
        float f=(camera.z-10.0f)*0.002040816f;
        if(f<0.0f) f=0.0f; if(f>1.0f) f=1.0f;
        f=1.9f*f+0.1f; halfX*=f; halfY*=f;
    }
    color=r_SoftSpriteColor(pInstance);
    verts[0].m_Vec.Init(camera.x-halfX,camera.y+halfY,camera.z);
    verts[1].m_Vec.Init(camera.x+halfX,camera.y+halfY,camera.z);
    verts[2].m_Vec.Init(camera.x+halfX,camera.y-halfY,camera.z);
    verts[3].m_Vec.Init(camera.x-halfX,camera.y-halfY,camera.z);
    for(i=0;i<4;i++)
    {
        verts[i].color=color; verts[i].specular.color=0;
        verts[i].tu=(i==1||i==2)?1.0f:0.0f; verts[i].tv=i>=2?1.0f:0.0f;
    }
    pVerts=verts;
    if(!r_SoftClipFrustum(pVerts,n,scratch)) return;
    r_ProjectSpriteVerts(pVerts,(int)n);
    r_SoftDrawFan(pVerts,n,color,pInstance->m_Color.a);
}

// OURS: names follow the protected handler driver; list identity follows B2/SDK static callers.
struct LTObject;
struct ObjectLink { DLink m_Link; LTObject *m_pObject; };
extern StructBank g_ObjectBank;
extern DLink g_ChromaKeySpriteList, g_SpriteList;
extern ViewParams g_ViewParams;
// OURS: unnamed dword at soft.ren 0x1005c1e8, written by both sprite passes; role provisional.
uint32 g_OURS_SoftSpritePassMode;
void d3d_DrawSolidSprites()
{
    g_OURS_SoftSpritePassMode=1;
    DLink *pCur, *pNext;
    ObjectLink *pLink;
    Counter counter(0);
    cnt_StartCounter(&counter);
    for(pCur=g_ChromaKeySpriteList.m_pNext; pCur!=&g_ChromaKeySpriteList; pCur=pNext)
    {
        pLink=(ObjectLink *)pCur->m_pData;
        pNext=pCur->m_pNext;
        r_DrawSprite((SpriteInstance *)pLink->m_pObject);
        sb_Free(&g_ObjectBank,pLink);
    }
    dl_TieOff(&g_ChromaKeySpriteList);
    {
        uint32 elapsed=cnt_EndCounter(&counter);
        uint32 *pTicks=*(uint32 **)((uint8 *)g_pSceneDesc+0x0c);
        *pTicks+=elapsed;
    }
}
void d3d_DrawTranslucentSprites()
{
    g_OURS_SoftSpritePassMode=0;
    DLink *pCur, *pNext;
    ObjectLink *pLink;
    Counter counter(0);
    cnt_StartCounter(&counter);
    for(pCur=g_SpriteList.m_pNext; pCur!=&g_SpriteList; pCur=pNext)
    {
        pLink=(ObjectLink *)pCur->m_pData;
        pNext=pCur->m_pNext;
        r_DrawSprite((SpriteInstance *)pLink->m_pObject);
        sb_Free(&g_ObjectBank,pLink);
    }
    dl_TieOff(&g_SpriteList);
    {
        uint32 elapsed=cnt_EndCounter(&counter);
        uint32 *pTicks=*(uint32 **)((uint8 *)g_pSceneDesc+0x0c);
        *pTicks+=elapsed;
    }
}
#endif
