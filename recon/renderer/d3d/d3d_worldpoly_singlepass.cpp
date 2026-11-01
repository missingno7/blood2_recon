// Recovered ordinary source for the d3d.ren 2.1 single-pass world polygon unit (B2 code 0x37760..0x3da2f): the static
// lightmap-vertex helpers d3d_BuildWorldLightmapVertex 0x37760 and d3d_UpdateWorldLightmapUVs 0x37830, the out-of-line
// copy of the inline d3d_ApplyWorldPolyLights 0x378d0, r_ReallyDrawSinglePassLMPoly 0x37b60, the r_TransformFlatClipVertex
// copy 0x3b010, r_DrawFullbriteBasePoly 0x3b0a0 and r_DrawSinglePassPanningPoly 0x3c3f0. Names, views and packaging are
// OURS; offsets are measured. The SDK 24.2a build of this file keeps only the single-pass body and its helpers (its
// fullbrite/panning passes stay in d3d_world_material.cpp and its d3d_ApplyWorldPolyLights in d3d_lightmap_pages.cpp):
// its bodies are not located and its own unit layout is unknown.
//
// Unit evidence (B2): the bodies are contiguous in code, and the unit's FP constants are one .data1 block in compile
// order, 0x591c0..0x5925f: the two helpers (0.05, 0.5 each); the lone 1.0f of the out-of-line TransformClipProjectLM
// copy; the TLVertex clipper copies' and the WorldLMVertex clipper copies' packets; d3d_ApplyWorldPolyLights; the
// single-pass body; the fullbrite body; the lone 1.0f of the ProjectVertexToScreen copy; the panning body (and its
// CPrint format). The lightmap page functions before 0x37760 are a separate object (their floats and strings end at
// 0x591bf). ICL compiles a copy refused at a routine's own call site at the copy's definition, and one refused inside
// an inlined clone right after the routine that owns the clone (also the COMDAT section order: the image keeps the
// r_TransformFlatClipVertex copy at 0x3b010, right after the single-pass body); static inline helpers compile at their
// definition. That fixes the order below: the two helpers, then TransformClipProjectLM, the plain TransformClipProject
// and the shared clipper header, then the lightmapped clippers, d3d_ApplyWorldPolyLights, the bodies.
//
// The world passes share one shape (d3d_world_lightmap_dualpass.cpp): build the vertices, transform + clip + project
// through the inline TransformClipProject (or the unclipped homogeneous transform), bind, draw. The lightmapped passes
// use the same helper on the 0x24-byte FVF 0x244 vertex with its own clippers and dispatcher (OURS: TransformClipProjectLM
// with the projection written out, d3d_ClipLMPolygon). The single-pass body expands it twice: ICL refuses a second direct
// call once the helper's entry cost includes its clip expansion, so the first pass is reached through another inline
// function (OURS: ours_TransformClipProjectWorldLM), whose own out-of-line analysis in turn refuses the helper; that is
// what compiles the TransformClipProjectLM copy behind the lone 1.0f at 0x591d0 (measured, mcpcom -mIPOPT_trace=3/8).
// The heavier lightmapped clip expansion this needs is the colour conversion of WorldLMVertex::ClipExtra (see
// ours_TruncFloatToInt). d3d_ClipLMPolygon has no copy in the image (both expansions and the panning pass inline it);
// its dead out-of-line copy is declared not_linked, since its bytes equal the TLVertex dispatcher 0x9290.
#include "r_slots.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include <math.h>
#include <stddef.h>

struct SharedTexture;
struct LMPoly;
struct FramePackedColor { uint8 b, g, r, a; };

// OURS view of ViewParams: the camera transform (+0x11c), the full transform (+0x1dc) and the projection terms
// (+0x21c..+0x230).
struct ViewParams
{
    uint8 m_Unknown000[0x11c];
    DMatrix m_TransformMatrix;          // +0x11c (world to camera)
    uint8 m_Unknown15c[0x80];
    DMatrix m_FullTransform;            // +0x1dc
    float m_ProjXScale, m_ProjXOffset;  // +0x21c, +0x220
    float m_ProjYScale, m_ProjYOffset;  // +0x224, +0x228
    float m_ProjZScale, m_ProjZOffset;  // +0x22c, +0x230
};

struct LightmapPlane
{
    DVector m_Normal;
    float m_Distance;
};
struct Surface
{
    uint8 m_Unknown00[0x24];
    DVector m_LMVecs[3];                // +0x24, +0x30, +0x3c
    SharedTexture *m_pTexture;          // +0x48
    LightmapPlane *m_pPlane;            // +0x4c
    uint32 m_Flags;                     // +0x50
};
struct SPolyVertex
{
    DVector *m_pPoint;                  // +0x00
    float m_U, m_V;                     // +0x04, +0x08
    float m_LMU, m_LMV;                 // +0x0c, +0x10
    uint8 m_Color[4];                   // +0x14 (B, G, R, A)
};
struct LightLink
{
    LightLink *m_pNext;
    void *m_pLight;
};
struct DynamicLight
{
    uint8 m_Unknown00[0x30];
    uint8 m_Color[3];                   // +0x30..+0x32
    uint8 m_Unknown33[5];
    DVector m_Position;                 // +0x38
    uint8 m_Unknown44[0xe4];
    float m_Radius;                     // +0x128
};
struct WorldPoly
{
    uint8 m_Unknown00[0x10];
    Surface *m_pSurface;                // +0x10
    uint32 m_Unknown14;
    LightLink *m_pLightLinks;           // +0x18 (dynamic lights touching the polygon)
    uint32 m_Unknown1c;
    DVector m_LightmapOrigin;           // +0x20
    uint8 m_Unknown2c[0x14];
    WORD m_nVertices;                   // +0x40
    WORD m_nExtraVertices;              // +0x42
    SPolyVertex m_Vertices[1];          // +0x44
};

#ifndef D3D_SDK242
// OURS name and form: the truncating float-to-int conversion of the lightmapped vertex's colour channels (the C cast,
// whose x87 chop sequence the clip expansions show), the counterpart of RoundFloatToInt in TLVertex::ClipExtra.
// Evidence for an inline call here rather than a bare cast is ICL's inline budget, not the code (both compile to the
// same instructions): native's lightmapped clip expansion is heavier than the bare-cast form. With this form, inside
// the TransformClipProjectLM expansions r_TransformFlatClipVertex is refused and called (0x3b010, its copy compiled
// right after the single-pass body, where the image keeps it) while the projection is still inlined, and the
// out-of-line TransformClipProjectLM copy is compiled (its lone 1.0f is the .data1 packet at 0x591d0). The bare cast
// gives neither; costlier forms also refuse the projection (measured, mcpcom -mIPOPT_trace=3/8).
inline int ours_TruncFloatToInt(float f)
{
    return (int)f;
}
#endif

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
#ifndef D3D_SDK242
        pOut->rgb.r = (uint8)ours_TruncFloatToInt(pPrev->rgb.r + t * (pCur->rgb.r - pPrev->rgb.r));
        pOut->rgb.g = (uint8)ours_TruncFloatToInt(pPrev->rgb.g + t * (pCur->rgb.g - pPrev->rgb.g));
        pOut->rgb.b = (uint8)ours_TruncFloatToInt(pPrev->rgb.b + t * (pCur->rgb.b - pPrev->rgb.b));
        pOut->rgb.a = (uint8)ours_TruncFloatToInt(pPrev->rgb.a + t * (pCur->rgb.a - pPrev->rgb.a));
#else
        // SDK 24.2a (reference; its single-pass body is not located): the bare casts, which keep the SDK clipper copies
        // (0x31a40..0x32ac0) and the rest of this unit's SDK object as before; the SDK's own inline costs are unknown.
        pOut->rgb.r = (uint8)(pPrev->rgb.r + t * (pCur->rgb.r - pPrev->rgb.r));
        pOut->rgb.g = (uint8)(pPrev->rgb.g + t * (pCur->rgb.g - pPrev->rgb.g));
        pOut->rgb.b = (uint8)(pPrev->rgb.b + t * (pCur->rgb.b - pPrev->rgb.b));
        pOut->rgb.a = (uint8)(pPrev->rgb.a + t * (pCur->rgb.a - pPrev->rgb.a));
#endif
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
struct SharedTexture { uint32 m_Unknown00; void *m_pEngineData; RTexture *m_pRenderData; };

// Compile-time LT1/FVF interface constraints, not native code-generation claims.
typedef char WorldPolyVertexOffset[offsetof(WorldPoly,m_Vertices)==0x44 ? 1 : -1];
typedef char SourceVertexSize[sizeof(SPolyVertex)==0x18 ? 1 : -1];
typedef char LightmappedVertexSize[sizeof(WorldLMVertex)==0x24 ? 1 : -1];
typedef char PlainVertexSize[sizeof(TLVertex)==0x20 ? 1 : -1];

extern ViewParams g_ViewParams;                   // 0x1005255c
extern uint32 g_ClipMask;                         // 0x10052554
extern float g_NearZ, g_FarZ;                     // 0x100525e4, 0x100525ec
extern int g_nClipTests;                          // 0x100529f8
extern int g_nLightTests;                         // 0x100529fc
extern int g_nWorldPoliesDrawn;                   // 0x10052a10
extern uint8 g_FrameByte_52a14;                   // 0x10052a14 (OURS name: the frame alpha byte)
extern FramePackedColor g_FrameLightColorPacked;  // 0x10052a18
extern uint8 g_LightScaleMaps[3][256];            // 0x10052cf0 (R, G, B)
extern float g_PanningSkyUScale, g_PanningSkyVScale;    // 0x100522e4, 0x100522e8
extern float g_PanningSkyUOffset, g_PanningSkyVOffset;  // 0x100522ec, 0x100522f0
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

extern int d3d_BindLightmap(LMPoly *);
extern int r_BindCachedLightmap(WorldPoly *pPoly);  // B2 0xc6c0
extern void r_QueueFlatPoly(WorldPoly *);
#ifndef D3D_SDK242
extern RTexture *d3d_LoadTexture(SharedTexture *, uint32, uint32);
#endif

#ifndef D3D_SDK242
// The camera transform and the screen projection of a clipped vertex (d3d_world_lightmap_dualpass.cpp); the kept
// out-of-line copies are d3d.ren 0x3b010 and 0xaaf0.
inline void r_TransformFlatClipVertex(TLVertex *pVert, ViewParams *pParams)
{
    DMatrix *pMat = &pParams->m_TransformMatrix;
    DVector *pSrc = &pVert->m_Vec;
    float x, y, z;

    x = pMat->m[0][0]*pSrc->x + pMat->m[0][1]*pSrc->y + pMat->m[0][2]*pSrc->z + pMat->m[0][3];
    y = pMat->m[1][0]*pSrc->x + pMat->m[1][1]*pSrc->y + pMat->m[1][2]*pSrc->z + pMat->m[1][3];
    z = pMat->m[2][0]*pSrc->x + pMat->m[2][1]*pSrc->y + pMat->m[2][2]*pSrc->z + pMat->m[2][3];
    pSrc->x = x;
    pSrc->y = y;
    pSrc->z = z;
}

inline void ProjectVertexToScreen(TLVertex *pVert, ViewParams *pParams)
{
    float reciprocalZ = 1.0f / pVert->m_Vec.z;
    pVert->rhw = reciprocalZ;
    pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_ProjXScale + pVert->m_Vec.z * pParams->m_ProjXOffset) * reciprocalZ;
    pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_ProjYScale + pVert->m_Vec.z * pParams->m_ProjYOffset) * reciprocalZ;
    pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_ProjZScale + pParams->m_ProjZOffset) * reciprocalZ;
}
#else
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
#endif

// B2 0x37760: copy position, frame light colour and texture UVs, and compute the lightmap UVs from the surface's
// lightmap vectors relative to the polygon's lightmap origin.
#ifndef D3D_SDK242
static inline void d3d_BuildWorldLightmapVertex(WorldPoly *pPoly, WorldLMVertex *pOut, SPolyVertex *pSource, long count)
#else
static void d3d_BuildWorldLightmapVertex(WorldPoly *pPoly, WorldLMVertex *pOut, SPolyVertex *pSource, long count)
#endif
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
#ifndef D3D_SDK242
static inline void d3d_UpdateWorldLightmapUVs(WorldPoly *pPoly, WorldLMVertex *pOut, SPolyVertex *pSource, long count)
#else
static void d3d_UpdateWorldLightmapUVs(WorldPoly *pPoly, WorldLMVertex *pOut, SPolyVertex *pSource, long count)
#endif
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
inline int d3d_ClipLMPolygon(uint32 flags, WorldLMVertex **ppVerts, int *pnVerts);
// The world-poly transform/clip/project helper (d3d_world_lightmap_dualpass.cpp) on the lightmapped vertex. OURS name.
inline int TransformClipProjectLM(WorldLMVertex **ppVertices, int *pnVertices, ViewParams *pParams, int unused)
{
    WorldLMVertex *pVert;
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
        r_TransformFlatClipVertex((TLVertex *)pVert, pParams);
        ++pVert;
    }

    if(!d3d_ClipLMPolygon(g_ClipMask, ppVertices, pnVertices))
        return 0;

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        float reciprocalZ = 1.0f / pVert->m_Vec.z;
        pVert->rhw = reciprocalZ;
        pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_ProjXScale + pVert->m_Vec.z * pParams->m_ProjXOffset) * reciprocalZ;
        pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_ProjYScale + pVert->m_Vec.z * pParams->m_ProjYOffset) * reciprocalZ;
        pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_ProjZScale + pParams->m_ProjZOffset) * reciprocalZ;
        ++pVert;
    }
    return 1;
}
#endif

#ifndef D3D_SDK242
// The world-poly transform/clip/project helper of the plain TLVertex passes (d3d_world_lightmap_dualpass.cpp),
// inlined into the fullbrite base body.
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);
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

#include "d3d_clipper.h"	// shared TLVertex frustum clippers and d3d_ClipPolygon dispatcher

// OURS: retail uses the shared genuine DoClip<C,V> template; SDK keeps its strict plain clippers.
// The retail out-of-line instances are compiler-emitted COMDAT copies, not located native bodies: their only
// object caller is the unused dispatcher, and the native world passes contain the complete inline expansions.
#ifdef D3D_SDK242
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

#endif

inline int d3d_ClipLMPolygon(uint32 flags, WorldLMVertex **ppVerts, int *pnVerts)
{
	WorldLMVertex *pVerts, *pOut;
	int nVerts;
#ifdef D3D_SDK242
	WorldLMVertex *pUnusedNear, *pUnusedLeft, *pUnusedTop, *pUnusedRight, *pUnusedBottom, *pUnusedFar;
#else
	NearZClip nearZ; LeftClip left; TopClip top; RightClip right; BottomClip bottom; FarZClip farZ;
#endif

#ifndef D3D_SDK242
	// B2: the TLVertex dispatcher's order (d3d_clipper.h), measured in both 0x37b60 expansions.
	pOut = g_pWorldLMClipVerts;
	pVerts = *ppVerts;
	nVerts = *pnVerts;
#else
	// SDK 24.2a (body not located): the earlier, unproven order. Its out-of-line copy is kept distinct from the
	// SDK TLVertex dispatcher copy (0xb800), whose bytes the B2 order reproduces.
	nVerts = *pnVerts;
	pOut = g_pWorldLMClipVerts;
	pVerts = *ppVerts;
#endif

#ifdef D3D_SDK242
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
#else
	if((flags & 1) && !DoClip(nearZ, pVerts, nVerts, pOut))
		return 0;
	if((flags & 4) && !DoClip(left, pVerts, nVerts, pOut))
		return 0;
	if((flags & 8) && !DoClip(top, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x10) && !DoClip(right, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x20) && !DoClip(bottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & 2) && !DoClip(farZ, pVerts, nVerts, pOut))
		return 0;
#endif

	*ppVerts = pVerts;
	*pnVerts = nVerts;
	return 1;
}

#ifdef D3D_SDK242
// ProjectVertexToScreen (project_screen.cpp) on the lightmapped vertex, expanded inline here.
inline void r_ProjectLMVertex(WorldLMVertex *pVert, ViewParams *pParams)
{
    float reciprocalZ = 1.0f / pVert->m_Vec.z;
    pVert->rhw = reciprocalZ;
    pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_ProjXScale + pVert->m_Vec.z * pParams->m_ProjXOffset) * reciprocalZ;
    pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_ProjYScale + pVert->m_Vec.z * pParams->m_ProjYOffset) * reciprocalZ;
    pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_ProjZScale + pParams->m_ProjZOffset) * reciprocalZ;
}
#endif

#ifndef D3D_SDK242
// The texture bind of the world passes (d3d_world_cached.cpp, d3d_panning_sky.cpp), expanded inline.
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

#ifndef D3D_SDK242
// B2 0x378d0. Applies every linked dynamic light to the diffuse RGB bytes of the lightmapped vertices. Native forms
// each light's contribution as c - (255 - c) in floating point (fsubr 255.0 / fsubp at 0x37967..0x37987), the LT1
// light-colour convention of the strict d3d_CalcLightAdd; colours below 128 darken. The contribution conversion
// truncates. Interface: the one caller (the panning body, 0x3c4ff..0x3c508) pushes the polygon, its vertices and
// their count; the body counts the polygon's own m_nVertices and never reads the third argument.
// Source form (OURS, binary-verified, not original text): statement order of the AVP2 sibling FUN_10019923 (copy
// the light position, colours, light-test count, plane distance); at -O1 the vertex pointer and unsigned countdown
// are explicit, the abs is a ternary and the clamps are if/else-if chains stored after all three.
inline void d3d_ApplyWorldPolyLights(WorldPoly *pPoly, WorldLMVertex *pVertices, int count)
{
    LightLink *pLink = pPoly->m_pLightLinks;
    for (; pLink; pLink = pLink->m_pNext)
    {
        DynamicLight *pLight = (DynamicLight *)pLink->m_pLight;
        LightmapPlane *pPlane;
        DVector lightPos, delta;
        float red, green, blue;
        float invRadius, radiusSquared;
        float planeDistance;
        WorldLMVertex *pVertex;
        uint32 nVertices;

        lightPos.x = pLight->m_Position.x;
        lightPos.y = pLight->m_Position.y;
        lightPos.z = pLight->m_Position.z;
        red = (float)pLight->m_Color[0] - (255.0f - (float)pLight->m_Color[0]);
        green = (float)pLight->m_Color[1] - (255.0f - (float)pLight->m_Color[1]);
        blue = (float)pLight->m_Color[2] - (255.0f - (float)pLight->m_Color[2]);
        ++g_nLightTests;
        pPlane = pPoly->m_pSurface->m_pPlane;
        planeDistance = lightPos.x * pPlane->m_Normal.x + lightPos.y * pPlane->m_Normal.y +
            lightPos.z * pPlane->m_Normal.z - pPlane->m_Distance;
        planeDistance = planeDistance < 0.0f ? -planeDistance : planeDistance;
        if (planeDistance >= pLight->m_Radius)
            continue;

        invRadius = 1.0f / pLight->m_Radius;
        radiusSquared = pLight->m_Radius * pLight->m_Radius;
        pVertex = pVertices;
        for (nVertices = pPoly->m_nVertices; nVertices > 0; --nVertices)
        {
            delta.x = pVertex->m_Vec.x - lightPos.x;
            delta.y = pVertex->m_Vec.y - lightPos.y;
            delta.z = pVertex->m_Vec.z - lightPos.z;
            float distanceSquared = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
            if (distanceSquared < radiusSquared)
            {
                float attenuation = 1.0f - (float)sqrt(distanceSquared) * invRadius;
                int red8 = pVertex->rgb.r + (int)(attenuation * red);
                int green8 = pVertex->rgb.g + (int)(attenuation * green);
                int blue8 = pVertex->rgb.b + (int)(attenuation * blue);
                if (red8 > 255)
                    red8 = 255;
                else if (red8 < 0)
                    red8 = 0;
                if (green8 > 255)
                    green8 = 255;
                else if (green8 < 0)
                    green8 = 0;
                if (blue8 > 255)
                    blue8 = 255;
                else if (blue8 < 0)
                    blue8 = 0;
                pVertex->rgb.r = (uint8)red8;
                pVertex->rgb.g = (uint8)green8;
                pVertex->rgb.b = (uint8)blue8;
            }
            ++pVertex;
        }
    }
}
#endif

#ifndef D3D_SDK242
// OURS: the first pass's inline step (see the header); the rebuild pass calls the helper directly.
inline int ours_TransformClipProjectWorldLM(WorldLMVertex **ppVertices, int *pnVertices)
{
    return TransformClipProjectLM(ppVertices, pnVertices, &g_ViewParams, 0);
}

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
        {
            float u=source->m_U, v=source->m_V;
            pCur->m_U=u;
            pCur->m_V=v;
        }
        pCur->m_LMU=source->m_LMU;
        pCur->m_LMV=source->m_LMV;
        ++pCur;
        ++source;
    }
    vertices=localVertices;
    count=pPoly->m_nVertices;
    if(!ours_TransformClipProjectWorldLM(&vertices,&count))
        return 0;

    if(pPoly->m_pLightLinks)
    {
        if(d3d_BindLightmap((LMPoly *)pPoly))
        {
            if(vertices==localVertices)
            {
                d3d_UpdateWorldLightmapUVs(pPoly,vertices,pPoly->m_Vertices,count);
            }
            else
            {
                // Clipped: rebuild from the source vertices with the new lightmap UVs and clip again.
                vertices=localVertices;
                count=pPoly->m_nVertices;
                d3d_BuildWorldLightmapVertex(pPoly,localVertices,pPoly->m_Vertices,count);
                if(!TransformClipProjectLM(&vertices,&count,&g_ViewParams,0))
                    return 0;
            }
        }
        else if(!r_BindCachedLightmap(pPoly))
        {
            r_QueueFlatPoly(pPoly);
            return 0;
        }
    }
    else if(!r_BindCachedLightmap(pPoly))
    {
        r_QueueFlatPoly(pPoly);
        return 0;
    }

    r_BindPolyTexture(pPoly->m_pSurface->m_pTexture,g_NormalTextureStage);
    {
        WorldLMVertex *pVert=vertices;
        i=count;
        while(i--)
        {
            float u, v;
            v=pVert->m_V;
            v*=POLY_VSCALE;
            u=pVert->m_U*POLY_USCALE;
            pVert->m_V=v;
            pVert->m_U=u;
            ++pVert;
        }
    }
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,0x244,(LPVOID)vertices,count,0x1c);
    ++g_nWorldPoliesDrawn;
    return 1;
}
#else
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
#endif

#ifndef D3D_SDK242
#define MAT_USCALE g_TextureUVScale[0][0]
#define MAT_VSCALE g_TextureUVScale[0][1]
// OURS role label for 0x3b0a0: fullbrite/base pass, FVF 0x1c4, triangle fan, through the plain world-poly
// TransformClipProject (its clip expansion inlines the shared d3d_clipper.h dispatcher and six clippers).
int r_DrawFullbriteBasePoly(WorldPoly *pPoly)
{
    TLVertex localVertices[64]; // 0x50e0 is a no-op constructor in the image.
    TLVertex *vertices, *pCur;
    int count, i;
    SPolyVertex *source;
    unsigned int n;
    DVector *position;
    float u, v;

    pCur=localVertices;
    source=pPoly->m_Vertices;
    for(n=pPoly->m_nVertices; n>0; --n)
    {
        position=source->m_pPoint;
        pCur->m_Vec.x=position->x;
        pCur->m_Vec.y=position->y;
        pCur->m_Vec.z=position->z;
        pCur->color=*(uint32 *)&g_FrameLightColorPacked;
        u=source->m_U*MAT_USCALE;
        v=MAT_VSCALE*source->m_V;
        pCur->tu=u;
        pCur->tv=v;
        // RHW is filled by projection; the +0x14 specular field stays untouched.
        ++pCur;
        ++source;
    }
    vertices=localVertices;
    count=pPoly->m_nVertices;
    if(!TransformClipProject(&vertices,&count,&g_ViewParams,0))
        return 0;
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
        (LPVOID)vertices,count,D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
    return 1;
}

// OURS role label for 0x3c3f0: the single-pass panning pass (FVF 0x244 fan). The vertices take their colour through
// the light scale maps and the panning texture's UVs from the world position (x, z), offset and scaled; the body
// prints the four panning values, applies the dynamic lights (d3d_ApplyWorldPolyLights, which ICL keeps out of line
// here once the clip expansion has spent the budget: its copy is 0x378d0), and then has the single-pass body's
// shape: the lightmapped TransformClipProject, the texture bind, the stage-0 UV scale and the fan (no polygon count).
// Its UV-scale loop counts the clipped count down directly (the single-pass body copies it first).
int r_DrawSinglePassPanningPoly(WorldPoly *pPoly)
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
        pCur->rgb.r=g_LightScaleMaps[0][source->m_Color[2]];
        pCur->rgb.g=g_LightScaleMaps[1][source->m_Color[1]];
        pCur->rgb.b=g_LightScaleMaps[2][source->m_Color[0]];
        pCur->rgb.a=g_FrameByte_52a14;
        {
            float u=source->m_U, v=source->m_V;
            pCur->m_U=u;
            pCur->m_V=v;
        }
        pCur->m_LMU=(position->x+g_PanningSkyUOffset)*g_PanningSkyUScale;
        pCur->m_LMV=(position->z+g_PanningSkyVOffset)*g_PanningSkyVScale;
        ++pCur;
        ++source;
    }
    g_pStruct->CPrint("X: %.3f, Y: %.3f, SX: %.7f, SY: %.7f",
        g_PanningSkyUOffset,g_PanningSkyVOffset,g_PanningSkyUScale,g_PanningSkyVScale);
    vertices=localVertices;
    count=pPoly->m_nVertices;
    d3d_ApplyWorldPolyLights(pPoly,vertices,count);
    if(!TransformClipProjectLM(&vertices,&count,&g_ViewParams,0))
        return 0;

    r_BindPolyTexture(pPoly->m_pSurface->m_pTexture,g_NormalTextureStage);
    pCur=vertices;
    for(i=count; i; --i)
    {
        float u, v;
        v=pCur->m_V;
        v*=POLY_VSCALE;
        u=pCur->m_U*POLY_USCALE;
        pCur->m_V=v;
        pCur->m_U=u;
        ++pCur;
    }
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,0x244,(LPVOID)vertices,count,0x1c);
    return 1;
}
#endif
