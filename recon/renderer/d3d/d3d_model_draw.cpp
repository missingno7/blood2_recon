// RECONSTRUCTED SOURCE -- NOT original Monolith source. OURS unit name (lane opus-fallback, unit A).
// B2 d3d.ren 0x1000..0x6d0f is one ICL 3.0 -O2 -Qip unit (one .data1 pool 0x57000..0x5704f in code order): the LT1
// model-triangle templates r_DrawModelTrisBiased<TLVertex> (0x1000) and r_DrawModelTrisClipped<TLVertex> (0x26d0),
// the DoClip<C,TLVertex> instances (0x40a0..0x4e30), ICL's TLVertex vector-constructor iterator (0x50e0), the
// r_ProjectWithBias2<TLVertex,TCoord_NoTranslate> copy (0x50f0), the UV/specular callbacks (0x51d0, 0x51f0, 0x5200), GetColorShift
// (0x5210, -Qip stub + register entry 0x5214) and r_DrawTheModelTris (0x5250). Genuine names: Shogo Linux glx.ren
// symbol table (GCC 2.95): r_DrawTheModelTris(int,int,int) calls r_DrawModelTrisBiased / r_DrawModelTrisClipped
// <TLVertex>(int, GetTCoords, GetTCoordsRaw, GetSpecular, TLVertex&) twice each with (Env_GetTCoords, ...,
// Null_GetSpecular) or (Normal_GetTCoords, ...) and r_DrawModelTrisUnclipped once; B2 passes the same UV callback in
// both slots. This unit holds the templates, the callbacks, the colour shift and the triangle submission. The retail
// build (not D3D_SDK242) also holds the object's native instance sequence, in the order of the image: Biased, Clipped,
// the out-of-line copy of r_DrawModelTrisUnclipped<TLVertex> (nothing calls it and the image does not have it; its 0.7
// is the pool entry at 0x5701c), the six DoClip<C,TLVertex> instances (0x40a0..0x4e30), the
// r_ProjectWithBias2<TLVertex,TCoord_NoTranslate> instance (0x50f0), the out-of-line Indexed copy (likewise absent from
// the image), the shift, the callbacks and r_DrawTheModelTris (lane sonnet-meshsubmit, unit-A package). d3d_clip.cpp
// retains the plain clippers and projection for SDK only. Retail clipper locators belong to this unit under
// the DoClip symbols (lane sol-twins). The biased calls at 0x1501, 0x1567, 0x15d6 and 0x1f43 all reach 0x50f0.
// Both projection literals use this object's .data1+0x48 (0x57048). The sprite twin at 0x2e6d0 uses a different pool.
// SDK D3D 24.2a uses paired template instances with UV and specular policies. The six calls at 0x1040 and
// the two indexed calls at 0x7632 and 0x7df2 identify the eight entries. SDK software compiles only the colour
// shift here (not linked there).
#ifdef RENDERER_D3D
#include <stddef.h>
#include "ours_lt1_view_params.h"
#include "r_slots.h"
#include "matrix_ops.h"
#include "renderer_jupiter/3d_ops.h"
#else
#include "r_common.h"
#include "basetypes_de.h"
#include "3d_ops.h"
#endif

// B2 0x5210 (glx.ren: GetColorShift(unsigned char), global). OURS label kept (identity rename pending); maps one
// 0..255 object colour channel (ModelInstance +0x30..+0x32) to a right shift for the model-tint paths; callers keep the
// low byte.
uint8 ours_ColorChannelShift(int value)
{
    if(value >= 0xfd)
        return 0;
    if(value >= 0x7e)
        return 1;
    if(value >= 0x3e)
        return 2;
    if(value >= 0x1e)
        return 3;
    return 7;
}

#ifdef RENDERER_D3D

// Genuine type name (glx.ren mangling UVPair_t); layout from the B2 reads (two floats, 8 bytes).
struct UVPair_t
{
    float u, v;
};

#ifdef D3D_SDK242
// OURS policy names. SDK 0x1040 passes three references after bDecal.
// The first reference switches between two distinct stack objects, the next is shared,
// and the last is a TLVertex. The paired bodies copy UVs from the transformed
// vertex or the face. Neither writes specular. No callback address is passed.
// Shogo Mac 0x14d36c/0x14d3f0 and 0x14d488/0x14d528 distinguish the two
// setters. The environment paths read TV and TU. SDK policy names are OURS.
struct OursModelEnv
{
	void GetTCoords(TLVertex *out, TLVertex *in, UVPair_t *)
	{
		out->SetTCoords(in->TU(), in->TV());
	}
	void GetTCoordsRaw(TLVertex *out, TLVertex *in, UVPair_t *)
	{
		out->SetTCoordsRaw(in->TU(), in->TV());
	}
};
struct OursModelNormal
{
	void GetTCoords(TLVertex *out, TLVertex *, UVPair_t *uv)
	{
		out->SetTCoords(uv->u, uv->v);
	}
	void GetTCoordsRaw(TLVertex *out, TLVertex *, UVPair_t *uv)
	{
		out->SetTCoordsRaw(uv->u, uv->v);
	}
};
struct OursModelNoSpecular
{
	void GetSpecular(TLVertex *, TLVertex *) {}
};
#else
// The UV and specular callbacks (genuine names from the glx.ren static functions of the same unit). B2 calls them with
// the destination in ECX, the source in EDX and the UV pair on the stack (0x51d0 / 0x51f0 ret 4, 0x5200 ret).
typedef void (__fastcall *GetTCoordsFn)(TLVertex *pOut, TLVertex *pIn, UVPair_t *pUV);
typedef void (__fastcall *GetSpecularFn)(TLVertex *pOut, TLVertex *pIn);

// B2 0x51d0: UVs from the face's pair.
void __fastcall Normal_GetTCoords(TLVertex *pOut, TLVertex *pIn, UVPair_t *pUV)
{
 float u=pUV->u;
 float v=pUV->v;
 pOut->tu=u;
 pOut->tv=v;
}

// B2 0x51f0: UVs from the source vertex (environment-mapped models; the pair is unread).
void __fastcall Env_GetTCoords(TLVertex *pOut, TLVertex *pIn, UVPair_t *pUV)
{
 float u=pIn->tu;
 float v=pIn->tv;
 pOut->tu=u;
 pOut->tv=v;
}

// glx.ren Normal_GetTCoordsRaw / Env_GetTCoordsRaw (genuine names, Shogo Linux symbol table: the camera-space variants
// passed in the second callback slot). OURS inference, not a recovered B2 symbol: B2's r_DrawTheModelTris stores the
// two callback addresses of every call as two separate immediates (ICL merges one symbol passed twice into a register
// copy), while the image holds a single body per pair. That is the shape of two identical COMDAT functions folded by
// the linker (identical-COMDAT folding, recorded for the project's LINK in docs/toolchain.md); the bodies here are the
// UV copies above, byte-equal to them. Only the dispatch below uses these two symbols.
void __fastcall Normal_GetTCoordsRaw(TLVertex *pOut, TLVertex *pIn, UVPair_t *pUV)
{
 float u=pUV->u;
 float v=pUV->v;
 pOut->tu=u;
 pOut->tv=v;
}

void __fastcall Env_GetTCoordsRaw(TLVertex *pOut, TLVertex *pIn, UVPair_t *pUV)
{
 float u=pIn->tu;
 float v=pIn->tv;
 pOut->tu=u;
 pOut->tv=v;
}

#endif

// B2 0x5200 (glx.ren: Null_GetSpecular). OURS label kept: d3d_model_core.cpp / d3d_model_shadow_helpers.cpp take its
// address under this name. The oracle body is empty. Keep the definition in the SDK
// too, as the reconstructed SDK model core still takes its address.
void __fastcall d3d_CopyNoExtra(TLVertex *pDest, TLVertex *pSource)
{
}

struct OursModelData;
struct LTObject;

// OURS: model triangle view (10 bytes; vertex indices +0/+2/+4, visibility-node index +9).
struct OursModelTri
{
    WORD m_Indices[3];
    uint8 unknown06[3];
    uint8 m_iNode;
};

// OURS: per-triangle UV triple (3 UVPair_t, 0x18 bytes).
struct OursModelTriUVs
{
    UVPair_t m_UVs[3];
};

typedef char OursAssert_ModelTriSize[(sizeof(OursModelTri) == 10) ? 1 : -1];
typedef char OursAssert_ModelTLVertexSize[(sizeof(TLVertex) == 32) ? 1 : -1];

typedef char OursAssert_ModelViewMatrix[(offsetof(ViewParams, m_DeviceTimesProjection) == 0x15c) ? 1 : -1];

// OURS: ModelData fields of the indexed submission. Other members are deliberately opaque.
struct OursMeshModelData
{
    uint8 unknown00[0x9c];
    uint32 field9c;                  // +0x9c, draw-range computation input
    uint32 faceCountA0;              // +0xa0
    OursModelTri *facesA4;           // +0xa4
    OursModelTriUVs *uvsA8;          // +0xa8
    uint8 unknownAC[0x18];
    WORD *wordTableC4;               // +0xc4, per-frame WORD offsets
};
typedef char OursAssert_MeshFaceCountA0[(offsetof(OursMeshModelData, faceCountA0) == 0xa0) ? 1 : -1];
typedef char OursAssert_MeshWordTableC4[(offsetof(OursMeshModelData, wordTableC4) == 0xc4) ? 1 : -1];

extern OursModelData *ours_ModelCurrentData;       // B2 +0x5241c, model-core global
extern LTObject *ours_ModelCurrentObject;          // B2 +0x52418, model-core global
extern int ours_ModelFrame;                     // B2 +0x52410 (glx: g_LodNum)
extern uint32 ours_ModelMode;                      // B2 +0x52400 (glx: g_bDrawModelIndexed)
extern uint32 ours_ModelClipScale;                 // B2 +0x4e0c8 (glx: g_ModelHookData flags, +8 of the hook data)
extern uint32 ours_ModelOpaquePath;                // B2 +0x523fc (glx: g_bTintModel)
extern void *ours_ModelBuffer94A;                  // B2 +0x52394, transformed vertices (glx: g_TransformedVerts)
extern void *ours_ModelBuffer94B;                  // B2 +0x52374 (glx: g_PseudoIndices)
extern uint8 *ours_ModelNodeVisibility;            // B2 +0x523a4 (glx: g_VisibleNodes; signed byte values)
uint32 ours_ModelIndexCapacity;                    // B2 +0x52398 (glx: g_DrawIndexedIndicesSize)
WORD *ours_ModelIndexBuffer;                       // B2 +0x5239c (glx: g_DrawIndexedIndices)
extern uint32 g_ClipMask;                          // B2 +0x52554
extern int g_CV_FogEnable;                         // B2 +0x52bd8
#ifdef D3D_SDK242
// SDK +0x48340, the per-model total used by shadow geometry.
extern int ours_ModelTriangleAccumulator;
#define MODEL_TRIANGLE_TOTAL ours_ModelTriangleAccumulator
#else
extern int g_nModelTrisDrawn;                      // B2 +0x52a04
#define MODEL_TRIANGLE_TOTAL g_nModelTrisDrawn
#endif

// LT1 plane tests (d3d_clipper.h forms). OURS packaging: the tests are restated because the header offers them only
// together with the clipper bodies.
#define NEARTEST(v)		(!((v).z < g_NearZ))
#define FARTEST(v)		(!((v).z > g_FarZ))
#define LEFTTEST(v)		(!(-(v).z >= (v).x))
#define TOPTEST(v)		(!((v).y >= (v).z))
#define RIGHTTEST(v)	(!((v).x >= (v).z))
#define BOTTOMTEST(v)	(!(-(v).z >= (v).y))

extern float g_NearZ, g_FarZ;                      // B2 +0x525e4/+0x525ec
extern TLVertex *g_pClipVerts;                     // B2 +0x52558

#ifdef D3D_SDK242
// SDK image (ICL 2.4). Six external clippers beginning at 0x97b0.
int ClipNear(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipLeft(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipTop(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipRight(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipBottom(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipFar(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);

// SDK 0x1150 and 0x2bb0 inline the projection. Like glx.ren r_DrawModelTrisBiased
// +0x4aa..+0x5e9, project X and Y before biasing Z. Copy the complete vector from
// the temporary after storing the adjusted rhw. The three repeated global row loads
// also occur in the SDK shadow projection. Shogo Mac SW-Renderer 0x10d24 uses
// the same temporary and copy sequence at 0x10e30..0x10e4c. Local names are OURS.
// Same SDK projection template as drawsprite.cpp. Shogo Mac 0x151fdc calls
// the second template, which copies XYZ then calls HandleTCoords at 0x15216c.
class TCoord_NoTranslate
{
public:
    template<class V> static void HandleTCoords(V *) {}
};
template<class V, class TC>
inline void r_ProjectWithBias2(V *dest, DVector *source, float bias, TC *coords)
{
    float w, z;
    DVector v;
    w = 1.0f / (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[3][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[3][1] +
        source->z * g_ViewParams.m_DeviceTimesProjection.m[3][2] +
        g_ViewParams.m_DeviceTimesProjection.m[3][3]);
    v.x = w * (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[0][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[0][1] +
        source->z * g_ViewParams.m_DeviceTimesProjection.m[0][2] +
        g_ViewParams.m_DeviceTimesProjection.m[0][3]);
    v.y = w * (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[1][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[1][1] +
        source->z * g_ViewParams.m_DeviceTimesProjection.m[1][2] +
        g_ViewParams.m_DeviceTimesProjection.m[1][3]);
    z = source->z + bias;
    w = 1.0f / (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[3][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[3][1] +
        z * g_ViewParams.m_DeviceTimesProjection.m[3][2] +
        g_ViewParams.m_DeviceTimesProjection.m[3][3]);
    v.z = w * (
        source->x * g_ViewParams.m_DeviceTimesProjection.m[2][0] +
        source->y * g_ViewParams.m_DeviceTimesProjection.m[2][1] +
        z * g_ViewParams.m_DeviceTimesProjection.m[2][2] +
        g_ViewParams.m_DeviceTimesProjection.m[2][3]);
    dest->rhw = w;
    VEC_COPY(dest->m_Vec, v);
    TC::HandleTCoords(dest);
}

template<class V>
void r_ProjectWithBias(V *dest, DVector *source, float bias)
{
    r_ProjectWithBias2(dest, source, bias, (TCoord_NoTranslate*)NULL);
}

// The d3d_clipper.h d3d_ClipPolygon sequence (genuine r_ClipPoly shape), inline here.
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts)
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

	*ppVerts = pVerts;
	*pnVerts = nVerts;
	return 1;
}

#else
// Retail (ICL 3.0) unit A: the six clippers are the native template instances DoClip<C,TLVertex> and the projection is the
// instance r_ProjectWithBias2<TLVertex,TCoord_NoTranslate>, called through the one-line wrapper r_ProjectWithBias<TLVertex>
// (lane sonnet-meshsubmit; measured against B2: the instances, both model templates and r_DrawTheModelTris byte-equal,
// the object's .data1 pool equal to 0x57000..0x5704f). Genuine names: the Sudden Attack 3d_ops.h (the later engine revision,
// assets/external/gh_suddenattack/code/Johnson_Engine/Tools/shared/engine/3d_ops.h: template DoClip<C,V>, the plane
// classes NearZClip, LeftClip, TopClip, RightClip, BottomClip, FarZClip, r_ClipPoly with the order near, left, top,
// right, bottom, far) and the Shogo Mac symbols r_ProjectWithBias<TLVertex> (a 36-byte wrapper) and
// r_ProjectWithBias2<TLVertex,TCoord_NoTranslate>. The definitions of the clip classes, DoClip and d3d_ClipPolygon follow
// r_DrawTheModelTris (OURS packaging, see there).
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);

// Shogo Mac SW-Renderer: TCoord_NoTranslate is the texture-coordinate policy of r_ProjectWithBias2 (its
// HandleTCoords<TLVertex> is an empty 4-byte method there). B2 passes no translator (the fourth dword is 0) and 0x50f0
// never reads it, so the type is only named here (measured: defining the empty method changes nothing).
class TCoord_NoTranslate;

template<class T, class TC>
void r_ProjectWithBias2(T *pDest, DVector *pSrc, float fBias, TC *pTCoords);

// Shogo Mac r_ProjectWithBias<TLVertex>: the thin wrapper the model templates call. It keeps the projection out of line:
// ICL -Qip inlines a callee that is not declared inline only at call sites inside a loop, or when the callee itself has
// a loop or at most 15 statements and expressions (mcpcom -mIPOPT_trace=3; ICL-INL-01/02), and the call inside this
// wrapper is analysed in the wrapper, not in the template's loops. Calling the template instance from the loops
// directly inlines it into the biased template (measured: 0x1000 grows from 5,840 to 7,008 bytes).
template<class V>
inline void r_ProjectWithBias(V *pOut, DVector *pIn, float bias)
{
	r_ProjectWithBias2<V, TCoord_NoTranslate>(pOut, pIn, bias, NULL);
}
#endif

#define MODEL_MAX_VERTS 1500

// Genuine LT 3d_ops.h triangle classification (TEST_TRICLIP / r_GetTriClipStatus), with the LT1 plane tests above.
// 0 = fully inside, 1 = fully outside, 2 = clipped (outClipMask = remaining planes).
#define TEST_TRICLIP(the_Test, newMask) {												\
		added = (int)the_Test((*pV1)) + (int)the_Test((*pV2)) + (int)the_Test((*pV3));	\
		if(added == 0) {																\
			return 1; }																	\
		else if(added != 3) {															\
			*outClipMask = (newMask) & clipMask;										\
			return 2; } }

// OURS type name. SDK 0x2bb0+0xe02 and 0x5df0+0xc02 compare AL.
#ifdef D3D_SDK242
typedef uint8 OursModelClassification;
#else
typedef int OursModelClassification;
#endif
inline OursModelClassification r_GetTriClipStatus(uint32 clipMask, uint32 *outClipMask, DVector *pV1, DVector *pV2, DVector *pV3)
{
	int added;

	if(clipMask & 1)
		TEST_TRICLIP(NEARTEST, 1|4|8|16|32|2)

	if(clipMask & 4)
		TEST_TRICLIP(LEFTTEST, 4|8|16|32|2)

	if(clipMask & 8)
		TEST_TRICLIP(TOPTEST, 8|16|32|2)

	if(clipMask & 16)
		TEST_TRICLIP(RIGHTTEST, 16|32|2)

	if(clipMask & 32)
		TEST_TRICLIP(BOTTOMTEST, 32|2)

	if(clipMask & 2)
		TEST_TRICLIP(FARTEST, 2)

	return 0;
}

// OURS: camera-space facing test of a triangle (projected x/z, y/z winding). The native frame holds one float[3]
// and three DVectors per routine, shared by both sites, so the statements use routine-level locals; the caller
// compares the winding with zero directly.
#define CALC_TRI_FACING(pV0, pV1, pV2) \
	rhw[0] = 1.0f / (pV0)->m_Vec.z; \
	rhw[1] = 1.0f / (pV1)->m_Vec.z; \
	rhw[2] = 1.0f / (pV2)->m_Vec.z; \
	pt.x = (pV0)->m_Vec.x * rhw[0]; \
	pt.y = (pV0)->m_Vec.y * rhw[0]; \
	vec1.x = (pV1)->m_Vec.x * rhw[1] - pt.x; \
	vec1.y = (pV1)->m_Vec.y * rhw[1] - pt.y; \
	vec2.x = (pV2)->m_Vec.x * rhw[2] - pt.x; \
	vec2.y = (pV2)->m_Vec.y * rhw[2] - pt.y;

#define TRI_FACING() (vec1.y * vec2.x - vec1.x * vec2.y)

// Genuine name from glx.ren r_MaskVertColors(TLVertex*, unsigned long) (Shogo Linux: computes the three shifts of the
// current instance colour, then shifts every vertex of the run). Inline here: B2 has no out-of-line copy, evaluates the
// run pointer and count before the GetColorShift calls (inline-argument copies) and calls the shift's register entry
// 0x5214 at every flush site (lane opus-draw2). Loop statement form measured (while + separate decrement); OURS.
template<class V>
inline void r_MaskVertColors(V *pVerts, uint32 nVerts)
{
	uint32 rShift, gShift, bShift;

	rShift = ours_ColorChannelShift(((uint8*)ours_ModelCurrentObject)[0x30]);
	gShift = ours_ColorChannelShift(((uint8*)ours_ModelCurrentObject)[0x31]);
	bShift = ours_ColorChannelShift(((uint8*)ours_ModelCurrentObject)[0x32]);
	while(nVerts)
	{
		pVerts->rgb.r >>= rShift;
		pVerts->rgb.g >>= gShift;
		pVerts->rgb.b >>= bShift;
		++pVerts;
		--nVerts;
	}
}

// OURS (name and macro packaging): the batch flush, written out at each site. B2 re-evaluates the vertex count
// expression at each use (DrawPrimitive, mask run, second pass), so `count` is an expression, not a local; the
// texture blend is restored to MODULATEALPHA (4) after the decal pass at every B2 site.
// SDK fan capacity checks add 500 even on a partial batch. The API still gets the actual count.
// See SDK 0x5df0+0x10d7, 0x4650+0x107c, 0x2bb0+0x1374 and 0x1150+0x133f.
#define FLUSH_MODEL_VERTS(count) FLUSH_MODEL_BATCH(count, count)
#define FLUSH_MODEL_BATCH(count, statCount) \
	{ \
		MODEL_TRIANGLE_TOTAL += (statCount) / 3; \
		g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, TLVERTEX_FORMAT, verts, (count), \
			D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT); \
		if(bDecal) \
		{ \
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_DECAL); \
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE); \
			if(g_CV_FogEnable) \
				g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE, FALSE); \
			g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, TLVERTEX_FORMAT, verts, (count), \
				D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT); \
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_MODULATEALPHA); \
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE); \
			if(g_CV_FogEnable) \
				g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE, TRUE); \
		} \
		else if(ours_ModelOpaquePath) \
		{ \
			r_MaskVertColors(verts, (count)); \
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE); \
			g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, TLVERTEX_FORMAT, verts, (count), \
				D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT); \
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE); \
		} \
		pVert = verts; \
	}

#ifdef D3D_SDK242
#define MODEL_UV coords.GetTCoords
#define MODEL_RAW_UV coords.GetTCoordsRaw
#define MODEL_SPECULAR specular.GetSpecular
#else
#define MODEL_UV fnTCoords
#define MODEL_RAW_UV fnTCoordsRaw
#define MODEL_SPECULAR fnSpecular
#endif

// OURS: per-vertex setup, written out for each triangle corner as B2 does (no loop). The fully-inside corners keep the
// source vertex in a scalar across the callbacks (B2 spills and reloads it; the clipped corners re-read pVerts[i]).
#define SETUP_PROJECTED_VERT(i) \
	pSrc = pVerts[i]; \
	pVert->rhw = MatVMul_H(&pVert->m_Vec, &g_ViewParams.m_DeviceTimesProjection, &pSrc->m_Vec); \
	pVert->color = pSrc->color; \
	MODEL_UV(pVert, pSrc, &pUVs[i]); \
	MODEL_SPECULAR(pVert, pSrc); \
	++pVert;

#define SETUP_BIASED_VERT(i) \
	pSrc = pVerts[i]; \
	r_ProjectWithBias(pVert, &pSrc->m_Vec, 7.0f); \
	pVert->color = pSrc->color; \
	MODEL_UV(pVert, pSrc, &pUVs[i]); \
	MODEL_SPECULAR(pVert, pSrc); \
	++pVert;

// OURS: one corner of the unclipped route (already projected: position, rhw and colour copied).
#define SETUP_UNCLIPPED_VERT(i) \
	pVert[i].m_Vec = pVerts[i]->m_Vec; \
	pVert[i].rhw = pVerts[i]->rhw; \
	pVert[i].color = pVerts[i]->color; \
	MODEL_UV(&pVert[i], pVerts[i], &pUVs[i]); \
	MODEL_SPECULAR(&pVert[i], pVerts[i]);

#define SETUP_CLIP_VERT(i) \
	pVert[i].m_Vec = pVerts[i]->m_Vec; \
	pVert[i].color = pVerts[i]->color; \
	MODEL_RAW_UV(&pVert[i], pVerts[i], &pUVs[i]); \
	MODEL_SPECULAR(&pVert[i], pVerts[i]);

#ifdef D3D_SDK242
// OURS packaging of the SDK policy instances. The environment and face versions
// share the loop, varying only the UV source. Keep the existing fallback names
// for the face-UV entries at 0x2bb0 and 0x5df0. Their environment peers are
// at 0x1150 and 0x4650. Both advance the UV cursor before the triangle cursor.
// Shogo Mac 0x1517ec/0x1517f4 projects the saved point then translates UVs.
// TLVertex::TranslateTCoords is empty for D3D.
#define MODEL_PROJECT_BIASED_FAN() \
	V *pProj, *pProjEnd; \
	DVector vTemp; \
	pProjEnd = &pClipVerts[nClipVerts]; \
	for(pProj=pClipVerts; pProj < pProjEnd; pProj++) \
	{ \
		vTemp = pProj->m_Vec; \
		r_ProjectWithBias(pProj, &vTemp, 7.0f); \
		pProj->TranslateTCoords(); \
	}

#define MODEL_PROJECT_FAN() \
	V *pProj, *pProjEnd; \
	pProjEnd = &pClipVerts[nClipVerts]; \
	for(pProj=pClipVerts; pProj < pProjEnd; pProj++) \
		pProj->rhw = MatVMul_InPlace_H(&g_ViewParams.m_DeviceTimesProjection, &pProj->m_Vec);

#define MODEL_DRAW_CLIPPED(setupCorner, projectFan) \
{ \
	V vertBuffer[MODEL_MAX_VERTS]; \
	V *verts, *pVert, *pEndVert; \
	V *pVerts[3], *pClipVerts; \
	OursModelTri *pTri; \
	UVPair_t *pUVs; \
	V **pPseudoIndices; \
	uint32 nTris, newClipMask; \
	OursModelClassification status; \
	float rhw[3]; \
	DVector pt, vec1, vec2; \
	int nClipVerts, i; \
	V *pSrc; \
	OursMeshModelData *pModel; \
	verts = vertBuffer; \
	pVert = verts; \
	pEndVert = &verts[MODEL_MAX_VERTS]; \
	pModel = (OursMeshModelData*)ours_ModelCurrentData; \
	pPseudoIndices = (V**)ours_ModelBuffer94B; \
	pTri = &pModel->facesA4[ours_ModelFrame * 2]; \
	pUVs = &((UVPair_t*)pModel->uvsA8)[ours_ModelFrame * 6]; \
	nTris = pModel->faceCountA0 - ours_ModelFrame * 2; \
	while(nTris--) \
	{ \
		if((signed char)ours_ModelNodeVisibility[pTri->m_iNode]) \
		{ \
			pVerts[0] = pPseudoIndices[pTri->m_Indices[0]]; \
			pVerts[1] = pPseudoIndices[pTri->m_Indices[1]]; \
			pVerts[2] = pPseudoIndices[pTri->m_Indices[2]]; \
			status = r_GetTriClipStatus(g_ClipMask, &newClipMask, \
				&pVerts[0]->m_Vec, &pVerts[1]->m_Vec, &pVerts[2]->m_Vec); \
			if(status == 0) \
			{ \
				CALC_TRI_FACING(pVerts[0], pVerts[1], pVerts[2]) \
				if(TRI_FACING() > 0.0f) \
				{ \
					setupCorner(0) \
					setupCorner(1) \
					setupCorner(2) \
					if(pVert == pEndVert) \
						FLUSH_MODEL_VERTS(MODEL_MAX_VERTS) \
				} \
			} \
			else if(status == 2) \
			{ \
				SETUP_CLIP_VERT(0) \
				SETUP_CLIP_VERT(1) \
				SETUP_CLIP_VERT(2) \
				pClipVerts = pVert; \
				nClipVerts = 3; \
				if(d3d_ClipPolygon(newClipMask, &pClipVerts, &nClipVerts)) \
				{ \
					CALC_TRI_FACING(&pClipVerts[0], &pClipVerts[1], &pClipVerts[2]) \
					if(TRI_FACING() > 0.0f) \
					{ \
						projectFan() \
						if(pVert + (nClipVerts-2)*3 >= pEndVert) \
							FLUSH_MODEL_BATCH(pVert - verts, MODEL_MAX_VERTS) \
						--nClipVerts; \
						for(i=1; i < nClipVerts; i++) \
						{ \
							*pVert++ = pClipVerts[0]; \
							*pVert++ = pClipVerts[i]; \
							*pVert++ = pClipVerts[i+1]; \
						} \
					} \
				} \
			} \
		} \
		pUVs += 3; \
		++pTri; \
	} \
	if(pVert != verts) \
		FLUSH_MODEL_VERTS(pVert - verts) \
}

template<class S, class V>
void ours_DrawBiasedEnvTris(int bDecal, OursModelEnv &coords, S &specular, V &dummy)
MODEL_DRAW_CLIPPED(SETUP_BIASED_VERT, MODEL_PROJECT_BIASED_FAN)

template<class S, class V>
void ours_ModelFallback_01000(int bDecal, OursModelNormal &coords, S &specular, V &dummy)
MODEL_DRAW_CLIPPED(SETUP_BIASED_VERT, MODEL_PROJECT_BIASED_FAN)

template<class S, class V>
void ours_DrawClippedEnvTris(int bDecal, OursModelEnv &coords, S &specular, V &dummy)
MODEL_DRAW_CLIPPED(SETUP_PROJECTED_VERT, MODEL_PROJECT_FAN)

template<class S, class V>
void ours_ModelFallback_026d0(int bDecal, OursModelNormal &coords, S &specular, V &dummy)
MODEL_DRAW_CLIPPED(SETUP_PROJECTED_VERT, MODEL_PROJECT_FAN)
#else
// B2 0x1000: genuine r_DrawModelTrisBiased<TLVertex> (glx.ren); OURS label kept (the manifest anchor; the delta
// rename op accepts only accepted rows). The models drawn with the 7.0 depth bias (hook flag 0x40).
// Formals: decal second pass, fully-inside UV callback, camera-space (clipped) UV callback, specular callback, and the
// template-type reference (unread). The setup reads the model through the typed ModelData view (field loads, no
// byte-offset additions; lane opus-iclids): with the byte-offset spelling the entry block's recycled operation ids
// put rhw[] below pVerts[] in the frame (ICL id window), B2 has pVerts[] lowest.
template<class V>
void ours_ModelFallback_01000(int bDecal, void (__fastcall *fnTCoords)(V *, V *, UVPair_t *),
	void (__fastcall *fnTCoordsRaw)(V *, V *, UVPair_t *), void (__fastcall *fnSpecular)(V *, V *), V &dummy)
{
	D3DTLVERTEX vertBuffer[MODEL_MAX_VERTS];	// OURS: plain D3D vertices (B2 constructs no TLVertex array here)
	V *verts, *pVert, *pEndVert;
	V *pVerts[3], *pClipVerts;
	OursModelTri *pTri;
	UVPair_t *pUVs;
	V **pPseudoIndices;
	uint32 nTris, newClipMask, status;
	float rhw[3];
	DVector pt, vec1, vec2;
	int nClipVerts, i;
	V *pSrc;
	OursMeshModelData *pModel;

	verts = (V*)vertBuffer;
	pVert = verts;
	pEndVert = &verts[MODEL_MAX_VERTS];
	pModel = (OursMeshModelData*)ours_ModelCurrentData;
	pPseudoIndices = (V**)ours_ModelBuffer94B;
	pTri = &pModel->facesA4[ours_ModelFrame * 2];
	pUVs = &((UVPair_t*)pModel->uvsA8)[ours_ModelFrame * 6];
	nTris = pModel->faceCountA0 - ours_ModelFrame * 2;

	while(nTris--)
	{
		if((signed char)ours_ModelNodeVisibility[pTri->m_iNode])
		{
			pVerts[0] = pPseudoIndices[pTri->m_Indices[0]];
			pVerts[1] = pPseudoIndices[pTri->m_Indices[1]];
			pVerts[2] = pPseudoIndices[pTri->m_Indices[2]];

			status = r_GetTriClipStatus(g_ClipMask, &newClipMask,
				&pVerts[0]->m_Vec, &pVerts[1]->m_Vec, &pVerts[2]->m_Vec);
			if(status == 0)
			{
				CALC_TRI_FACING(pVerts[0], pVerts[1], pVerts[2])
				if(TRI_FACING() > 0.0f)
				{
					SETUP_BIASED_VERT(0)
					SETUP_BIASED_VERT(1)
					SETUP_BIASED_VERT(2)

					if(pVert == pEndVert)
						FLUSH_MODEL_VERTS(MODEL_MAX_VERTS)
				}
			}
			else if(status == 2)
			{
				SETUP_CLIP_VERT(0)
				SETUP_CLIP_VERT(1)
				SETUP_CLIP_VERT(2)

				pClipVerts = pVert;
				nClipVerts = 3;
				if(d3d_ClipPolygon(newClipMask, &pClipVerts, &nClipVerts))
				{
					CALC_TRI_FACING(&pClipVerts[0], &pClipVerts[1], &pClipVerts[2])
					if(TRI_FACING() > 0.0f)
					{
						V *pProj, *pProjEnd;
						DVector vTemp;
						pProjEnd = &pClipVerts[nClipVerts];
						for(pProj=pClipVerts; pProj < pProjEnd; pProj++)
						{
							vTemp = pProj->m_Vec;
							r_ProjectWithBias(pProj, &vTemp, 7.0f);
						}

						if(pVert + (nClipVerts-2)*3 >= pEndVert)
							FLUSH_MODEL_VERTS(pVert - verts)

						--nClipVerts;
						for(i=1; i < nClipVerts; i++)
						{
							*pVert++ = pClipVerts[0];
							*pVert++ = pClipVerts[i];
							*pVert++ = pClipVerts[i+1];
						}
					}
				}
			}
		}

		// UV cursor first (glx.ren forms pUVs+0x18 before pTri+0xa; B2 updates the triangle cursor first in the tail).
		pUVs += 3;
		++pTri;
	}

	if(pVert != verts)
		FLUSH_MODEL_VERTS(pVert - verts)
}

// B2 0x26d0: genuine r_DrawModelTrisClipped<TLVertex> (glx.ren); OURS label kept as above. Models crossing a
// frustum plane. Formals as above. Measured forms (lane opus-draw2, both templates): `while(nTris--)` (glx.ren tests
// the post-decrement, `sub 1; jb`; B2's entry block then matches), the pseudo-index table read first in the setup, and
// the clipped-fan room check as a pointer comparison against pEndVert (B2 scales the count by 32, compares signed).
// Typed ModelData field reads in the setup (lane opus-iclids): they decide the pVerts[]/rhw[] frame order.
template<class V>
void ours_ModelFallback_026d0(int bDecal, void (__fastcall *fnTCoords)(V *, V *, UVPair_t *),
	void (__fastcall *fnTCoordsRaw)(V *, V *, UVPair_t *), void (__fastcall *fnSpecular)(V *, V *), V &dummy)
{
	D3DTLVERTEX vertBuffer[MODEL_MAX_VERTS];	// OURS: plain D3D vertices (B2 constructs no TLVertex array here)
	V *verts, *pVert, *pEndVert;
	V *pVerts[3], *pClipVerts;
	OursModelTri *pTri;
	UVPair_t *pUVs;
	V **pPseudoIndices;
	uint32 nTris, newClipMask, status;
	float rhw[3];
	DVector pt, vec1, vec2;
	int nClipVerts, i;
	V *pSrc;
	OursMeshModelData *pModel;

	verts = (V*)vertBuffer;
	pVert = verts;
	pEndVert = &verts[MODEL_MAX_VERTS];
	pModel = (OursMeshModelData*)ours_ModelCurrentData;
	pPseudoIndices = (V**)ours_ModelBuffer94B;
	pTri = &pModel->facesA4[ours_ModelFrame * 2];
	pUVs = &((UVPair_t*)pModel->uvsA8)[ours_ModelFrame * 6];
	nTris = pModel->faceCountA0 - ours_ModelFrame * 2;

	while(nTris--)
	{
		if((signed char)ours_ModelNodeVisibility[pTri->m_iNode])
		{
			pVerts[0] = pPseudoIndices[pTri->m_Indices[0]];
			pVerts[1] = pPseudoIndices[pTri->m_Indices[1]];
			pVerts[2] = pPseudoIndices[pTri->m_Indices[2]];

			status = r_GetTriClipStatus(g_ClipMask, &newClipMask,
				&pVerts[0]->m_Vec, &pVerts[1]->m_Vec, &pVerts[2]->m_Vec);
			if(status == 0)
			{
				CALC_TRI_FACING(pVerts[0], pVerts[1], pVerts[2])
				if(TRI_FACING() > 0.0f)
				{
					SETUP_PROJECTED_VERT(0)
					SETUP_PROJECTED_VERT(1)
					SETUP_PROJECTED_VERT(2)

					if(pVert == pEndVert)
						FLUSH_MODEL_VERTS(MODEL_MAX_VERTS)
				}
			}
			else if(status == 2)
			{
				SETUP_CLIP_VERT(0)
				SETUP_CLIP_VERT(1)
				SETUP_CLIP_VERT(2)

				pClipVerts = pVert;
				nClipVerts = 3;
				if(d3d_ClipPolygon(newClipMask, &pClipVerts, &nClipVerts))
				{
					CALC_TRI_FACING(&pClipVerts[0], &pClipVerts[1], &pClipVerts[2])
					if(TRI_FACING() > 0.0f)
					{
						V *pProj, *pProjEnd;
						pProjEnd = &pClipVerts[nClipVerts];
						for(pProj=pClipVerts; pProj < pProjEnd; pProj++)
							pProj->rhw = MatVMul_InPlace_H(&g_ViewParams.m_DeviceTimesProjection, &pProj->m_Vec);

						if(pVert + (nClipVerts-2)*3 >= pEndVert)
							FLUSH_MODEL_VERTS(pVert - verts)

						--nClipVerts;
						for(i=1; i < nClipVerts; i++)
						{
							*pVert++ = pClipVerts[0];
							*pVert++ = pClipVerts[i];
							*pVert++ = pClipVerts[i+1];
						}
					}
				}
			}
		}

		++pTri;
		pUVs += 3;
	}

	if(pVert != verts)
		FLUSH_MODEL_VERTS(pVert - verts)
}
#endif

// OURS (name): the model data of the indexed route is read through the global at every use, as glx.ren reads g_pModel
// (B2 reloads it after the index-buffer allocation calls and for each vertex count; a cached local is kept in a
// callee-saved register instead).
#define MESH_MODEL() ((OursMeshModelData*)ours_ModelCurrentData)

// OURS: vertex count of the indexed route (re-evaluated at each use, as B2 re-reads the model fields).
#define MODEL_INDEXED_NVERTS() (ours_ModelFrame + (MESH_MODEL()->field9c - MESH_MODEL()->wordTableC4[ours_ModelFrame]))

// Indexed route (glx.ren r_DrawModelTrisUnclippedIndexed<TLVertex>, returns int; inlined into B2 0x5250).
// OURS: written-unproven statement forms beyond those measured. Measured against B2 0x5250 (lane sonnet-meshsubmit):
// the vertex base, the node-visibility table and the pseudo-index table are locals set before the index loop (B2 keeps
// them in edi/esi/ebp across the loop and passes the base to every DrawIndexedPrimitive); the colour mask is the
// shared r_MaskVertColors; the decal pass restores the texture blend to MODULATEALPHA. The vertex base is assigned last
// (that order fixes the two spill homes around the colour-mask loop). With it r_DrawTheModelTris is byte-equal to B2,
// and its 0.7 pool entry then sits at the native offset 0x4c of the unit's .data1 only together with the native
// instance sequence of the retail build (REPORT.txt, pool bijection); that is why the previous revision, which had no
// such sequence, assigned the base earlier (8 bytes off).
#ifdef D3D_SDK242
template<class TC, class S, class V>
int r_DrawModelTrisUnclippedIndexed(int bDecal, TC &coords, S &specular, V &dummy)
#else
template<class V>
inline int r_DrawModelTrisUnclippedIndexed(int bDecal, V &dummy)
#endif
{
	uint32 nIndices = 3 * MESH_MODEL()->faceCountA0;
	uint32 newSize;
	OursModelTri *pTri;
	uint32 nTris;
	WORD *pIndex;
	V *pBase;					// OURS name: g_TransformedVerts (glx.ren)
	uint8 *pVisible;			// OURS name: g_VisibleNodes (glx.ren)
	V **pPseudoIndices;
#ifdef D3D_SDK242
// SDK indexed paths at 0xae10 and 0xb2a0 recompute this difference at all three draws.
// Neither updates the triangle accumulator.
#define MODEL_INDEX_COUNT (pIndex - ours_ModelIndexBuffer)
#else
	int nDrawIndices;
#define MODEL_INDEX_COUNT nDrawIndices
#endif

	if(nIndices > ours_ModelIndexCapacity)
	{
		newSize = nIndices + 1000;
		dfree(ours_ModelIndexBuffer);
		ours_ModelIndexBuffer = (WORD*)dalloc(newSize * sizeof(WORD));
		if(!ours_ModelIndexBuffer)
		{
			ours_ModelIndexCapacity = 0;
			return 0;
		}
		ours_ModelIndexCapacity = newSize;
	}

	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_CULLMODE, D3DCULL_CCW);

#ifdef D3D_SDK242
	// SDK +0x89 loads visibility before the index buffer at +0x92.
	pVisible = ours_ModelNodeVisibility;
#endif
	pIndex = ours_ModelIndexBuffer;
	pTri = MESH_MODEL()->facesA4 + ours_ModelFrame * 2;
	nTris = MESH_MODEL()->faceCountA0 - ours_ModelFrame * 2;
#ifdef D3D_SDK242
	pBase = (V*)ours_ModelBuffer94A;
#else
	pVisible = ours_ModelNodeVisibility;
#endif
	pPseudoIndices = (V**)ours_ModelBuffer94B;
#ifndef D3D_SDK242
	pBase = (V*)ours_ModelBuffer94A;
#endif
	while(nTris)
	{
		if((signed char)pVisible[pTri->m_iNode])
		{
			pIndex[0] = (WORD)(pPseudoIndices[pTri->m_Indices[0]] - pBase);
			pIndex[1] = (WORD)(pPseudoIndices[pTri->m_Indices[1]] - pBase);
			pIndex[2] = (WORD)(pPseudoIndices[pTri->m_Indices[2]] - pBase);
			pIndex += 3;
		}
		++pTri;
		--nTris;
	}

	if(pIndex != ours_ModelIndexBuffer)
	{
#ifndef D3D_SDK242
		nDrawIndices = pIndex - ours_ModelIndexBuffer;
		g_nModelTrisDrawn += nDrawIndices / 3;
#endif
		g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, TLVERTEX_FORMAT, pBase, MODEL_INDEXED_NVERTS(),
			ours_ModelIndexBuffer, MODEL_INDEX_COUNT, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
		if(bDecal)
		{
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_DECAL);
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
			if(g_CV_FogEnable)
				g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE, FALSE);
			g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, TLVERTEX_FORMAT, pBase,
				MODEL_INDEXED_NVERTS(), ours_ModelIndexBuffer, MODEL_INDEX_COUNT,
				D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_MODULATEALPHA);
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
			if(g_CV_FogEnable)
				g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE, TRUE);
		}
		else if(ours_ModelOpaquePath)
		{
			r_MaskVertColors(pBase, MODEL_INDEXED_NVERTS());
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
			g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, TLVERTEX_FORMAT, pBase,
				MODEL_INDEXED_NVERTS(), ours_ModelIndexBuffer, MODEL_INDEX_COUNT,
				D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
		}
	}
	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
	return 1;
}

// Unclipped submission (glx.ren r_DrawModelTrisUnclipped<TLVertex>, inlined twice into B2 0x5250): the indexed route
// when indexed drawing is on and its index buffer is available, else the streamed route below. Retail: an ordinary
// (not inline) template, so the unit also emits an out-of-line instance that nothing calls (the linker dropped it; its
// 0.7 is the pool entry at 0x5701c of the native unit). The template has a loop, which is what lets ICL inline it at
// the two sites of r_DrawTheModelTris. SDK 0x75f0 / 0x7db0 forward all four arguments to their indexed instances.
#ifdef D3D_SDK242
template<class TC, class S, class V>
void r_DrawModelTrisUnclipped(int bDecal, TC &coords, S &specular, V &dummy)
#else
template<class V>
void r_DrawModelTrisUnclipped(int bDecal, void (__fastcall *fnTCoords)(V *, V *, UVPair_t *),
	void (__fastcall *fnTCoordsRaw)(V *, V *, UVPair_t *), void (__fastcall *fnSpecular)(V *, V *), V &dummy)
#endif
{

#ifdef D3D_SDK242
	if(ours_ModelMode && r_DrawModelTrisUnclippedIndexed(bDecal, coords, specular, dummy))
#else
	if(ours_ModelMode && r_DrawModelTrisUnclippedIndexed(bDecal, dummy))
#endif
		return;

	{
		D3DTLVERTEX vertBuffer[MODEL_MAX_VERTS];	// OURS: plain D3D vertices
		V *verts, *pVert, *pEndVert;
		V *pVerts[3];
		V **pPseudoIndices;
		OursModelTri *pTri;
		UVPair_t *pUVs;
		uint32 nTris;
		OursMeshModelData *pModel;

#ifdef D3D_SDK242
		// glx.ren r_DrawModelTrisUnclipped +0x5a..+0xa3 reads both tables before the batch.
		pModel = (OursMeshModelData*)ours_ModelCurrentData;
		pPseudoIndices = (V**)ours_ModelBuffer94B;
		verts = (V*)vertBuffer;
		pVert = verts;
		pEndVert = &verts[MODEL_MAX_VERTS];
		pTri = &pModel->facesA4[ours_ModelFrame * 2];
		pUVs = &((UVPair_t*)pModel->uvsA8)[ours_ModelFrame * 6];
		nTris = pModel->faceCountA0 - ours_ModelFrame * 2;
#else
		verts = (V*)vertBuffer;
		pVert = verts;
		pEndVert = &verts[MODEL_MAX_VERTS];
		pModel = (OursMeshModelData*)ours_ModelCurrentData;
		pTri = &pModel->facesA4[ours_ModelFrame * 2];
		pUVs = &((UVPair_t*)pModel->uvsA8)[ours_ModelFrame * 6];
		nTris = pModel->faceCountA0 - ours_ModelFrame * 2;
		pPseudoIndices = (V**)ours_ModelBuffer94B;
#endif

		// Measured forms (lane sonnet-meshsubmit): `while(nTris--)` as in the clipped templates (glx.ren tests the
		// post-decrement; B2's entry block then matches), and the batch-full flush counts `pVert - verts` (unlike the
		// clipped templates, B2 does not fold the count to the constant 1500 in this route).
		while(nTris--)
		{
			if((signed char)ours_ModelNodeVisibility[pTri->m_iNode])
			{
				pVerts[0] = pPseudoIndices[pTri->m_Indices[0]];
				pVerts[1] = pPseudoIndices[pTri->m_Indices[1]];
				pVerts[2] = pPseudoIndices[pTri->m_Indices[2]];

				// Native draws only when the projected signed area exceeds the measured 0.7 threshold.
				if((pVerts[1]->m_Vec.x - pVerts[0]->m_Vec.x) * (pVerts[2]->m_Vec.y - pVerts[0]->m_Vec.y) -
					(pVerts[1]->m_Vec.y - pVerts[0]->m_Vec.y) * (pVerts[2]->m_Vec.x - pVerts[0]->m_Vec.x) > 0.7f)
				{
					SETUP_UNCLIPPED_VERT(0)
					SETUP_UNCLIPPED_VERT(1)
					SETUP_UNCLIPPED_VERT(2)
					pVert += 3;

					if(pVert == pEndVert)
						FLUSH_MODEL_VERTS(pVert - verts)
				}
			}

#ifdef D3D_SDK242
			pUVs += 3;
			++pTri;
#else
			++pTri;
			pUVs += 3;
#endif
		}

		if(pVert != verts)
			FLUSH_MODEL_VERTS(pVert - verts)
	}
}

#ifndef D3D_SDK242
// B2 0x50f0: r_ProjectWithBias2<TLVertex,TCoord_NoTranslate> (genuine name: Shogo Mac symbol). OURS: the body is the one
// written in d3d_clip.cpp as a plain function (d3d.ren 2.1 instructions); ICL 3.0 decorates a function-template instance
// like a plain function, so both have the same symbol. Defined here so that the instance belongs to the unit: it is
// requested when the biased template is instantiated at the end of the unit, after the DoClip instances (the position
// of this definition before r_DrawTheModelTris was measured).
template<class T, class TC>
void r_ProjectWithBias2(T *pDest, DVector *pSrc, float fBias, TC *pTCoords)
{
    DMatrix *pMatrix = &g_ViewParams.m_DeviceTimesProjection;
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

// B2 0x5250 (glx.ren r_DrawTheModelTris(int, int, int)). OURS label kept: d3d_model_backend.cpp calls it under this
// name (identity rename pending with that caller). Formal 0: decal second pass; formal 1: environment-mapped UVs;
// formal 2 is not read by this body.
void ours_ModelMeshSubmit_05250(uint32 bDecal, uint32 bEnvMap, uint32 unusedThird)
{
#ifdef D3D_SDK242
	TLVertex dummy;
	OursModelNoSpecular specular;
	OursModelEnv env;
	OursModelNormal normal;

	if(ours_ModelClipScale & 0x40)
	{
		if(bEnvMap)
			ours_DrawBiasedEnvTris(bDecal, env, specular, dummy);
		else
			ours_ModelFallback_01000(bDecal, normal, specular, dummy);
	}
	else if(g_ClipMask & 0x3f)
	{
		if(bEnvMap)
			ours_DrawClippedEnvTris(bDecal, env, specular, dummy);
		else
			ours_ModelFallback_026d0(bDecal, normal, specular, dummy);
	}
	else
	{
		if(bEnvMap)
			r_DrawModelTrisUnclipped(bDecal, env, specular, dummy);
		else
			r_DrawModelTrisUnclipped(bDecal, normal, specular, dummy);
	}
#else
	TLVertex dummy;

	if(ours_ModelClipScale & 0x40)
	{
		if(bEnvMap)
			ours_ModelFallback_01000(bDecal, Env_GetTCoords, Env_GetTCoordsRaw, d3d_CopyNoExtra, dummy);
		else
			ours_ModelFallback_01000(bDecal, Normal_GetTCoords, Normal_GetTCoordsRaw, d3d_CopyNoExtra, dummy);
	}
	else if(g_ClipMask & 0x3f)
	{
		if(bEnvMap)
			ours_ModelFallback_026d0(bDecal, Env_GetTCoords, Env_GetTCoordsRaw, d3d_CopyNoExtra, dummy);
		else
			ours_ModelFallback_026d0(bDecal, Normal_GetTCoords, Normal_GetTCoordsRaw, d3d_CopyNoExtra, dummy);
	}
	else
	{
		if(bEnvMap)
			r_DrawModelTrisUnclipped(bDecal, Env_GetTCoords, Env_GetTCoordsRaw, d3d_CopyNoExtra, dummy);
		else
			r_DrawModelTrisUnclipped(bDecal, Normal_GetTCoords, Normal_GetTCoordsRaw, d3d_CopyNoExtra, dummy);
	}
#endif
}

#ifndef D3D_SDK242

extern int g_nClipTests;                           // B2 +0x529f8 (common_draw.cpp)

// The six plane classes (Sudden Attack 3d_ops.h names and shape: static Test and Clip). B2's clippers take the empty class
// object by reference and never read it (the unread first argument of the earlier ClipNear form). The tests are the LT1
// forms above; each Clip is the d3d_clipper.h intersection of its plane, written from the binary (the later engine
// revision guards the divisor with CLIP_EPSILON and reads the near plane from the view params; B2 does neither).
class NearZClip
{
public:
	static int Test(DVector &pt) { return NEARTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float t = (g_NearZ - pt1.z) / (pt2.z - pt1.z);
		out.x = pt1.x + t * (pt2.x - pt1.x);
		out.y = pt1.y + t * (pt2.y - pt1.y);
		out.z = g_NearZ;
		return t;
	}
};

class LeftClip
{
public:
	static int Test(DVector &pt) { return LEFTTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float z;
		float t = -(pt1.x + pt1.z) / ((pt2.x - pt1.x) + pt2.z - pt1.z);
		out.y = pt1.y + t * (pt2.y - pt1.y);
		z = pt1.z + t * (pt2.z - pt1.z);
		out.z = z;
		out.x = -z;
		return t;
	}
};

class TopClip
{
public:
	static int Test(DVector &pt) { return TOPTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float z;
		float t = -(pt1.y - pt1.z) / ((pt2.y - pt1.y) - pt2.z + pt1.z);
		out.x = pt1.x + t * (pt2.x - pt1.x);
		z = pt1.z + t * (pt2.z - pt1.z);
		out.z = z;
		out.y = z;
		return t;
	}
};

class RightClip
{
public:
	static int Test(DVector &pt) { return RIGHTTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float z;
		float t = -(pt1.x - pt1.z) / ((pt2.x - pt1.x) - pt2.z + pt1.z);
		out.y = pt1.y + t * (pt2.y - pt1.y);
		z = pt1.z + t * (pt2.z - pt1.z);
		out.z = z;
		out.x = z;
		return t;
	}
};

class BottomClip
{
public:
	static int Test(DVector &pt) { return BOTTOMTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float z;
		float t = -(pt1.y + pt1.z) / ((pt2.y - pt1.y) + pt2.z - pt1.z);
		out.x = pt1.x + t * (pt2.x - pt1.x);
		z = pt1.z + t * (pt2.z - pt1.z);
		out.z = z;
		out.y = -z;
		return t;
	}
};

class FarZClip
{
public:
	static int Test(DVector &pt) { return FARTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float t = (g_FarZ - pt1.z) / (pt2.z - pt1.z);
		out.x = pt1.x + t * (pt2.x - pt1.x);
		out.y = pt1.y + t * (pt2.y - pt1.y);
		out.z = g_FarZ;
		return t;
	}
};

// Sudden Attack 3d_ops.h DoClip<C,V> (an ordinary, not inline, template), LT1 form without the buffer-size ASSERT: classify
// the vertices with the plane test, then rebuild the polygon from the inside vertices and the plane intersections
// (V::ClipExtra interpolates the remaining vertex fields). Returns 0 when the polygon is completely outside. The six
// instances are B2 0x40a0, 0x4350, 0x4610, 0x48c0, 0x4b70 and 0x4e30.
template<class C, class V>
int DoClip(C &clipper, V* &pVerts, int &nVerts, V* &pOut)
{
	int bInside[50], *pInside;
	int nInside = 0;
	V *pPrev, *pCur, *pEnd, *pOldOut;
	int iPrev, iCur;
	float t;

	++g_nClipTests;
	pCur = pVerts;
	pEnd = pCur + nVerts;
	pInside = bInside;
	while(pCur != pEnd)
	{
		*pInside = clipper.Test(pCur->m_Vec);
		nInside += *pInside;
		++pInside;
		++pCur;
	}
	if(nInside == 0)
		return 0;
	else if(nInside != nVerts)
	{
		pOldOut = pOut;
		iPrev = nVerts - 1;
		pPrev = pVerts + iPrev;
		for(iCur=0; iCur < nVerts; iCur++)
		{
			pCur = pVerts + iCur;
			if(bInside[iPrev])
				*pOut++ = *pPrev;
			if(bInside[iPrev] != bInside[iCur])
			{
				t = clipper.Clip(pPrev->m_Vec, pCur->m_Vec, pOut->m_Vec);
				V::ClipExtra(pPrev, pCur, pOut, t);
				++pOut;
			}
			iPrev = iCur;
			pPrev = pCur;
		}
		nVerts = pOut - pOldOut;
		pVerts = pOldOut;
		pOut += nVerts;
	}
	return 1;
}

// The d3d_clipper.h d3d_ClipPolygon sequence (genuine r_ClipPoly shape). OURS packaging (measured): a plain inline
// function declared before the templates and defined here, after r_DrawTheModelTris. Its definition is what requests the
// six DoClip instances, so they follow the model templates in the object and precede the projection instance, which is
// the image's order; defined as a template, the projection instance came before them.
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts)
{
	TLVertex *pVerts, *pOut;
	int nVerts;
	NearZClip nearZ; LeftClip left; TopClip top; RightClip right; BottomClip bottom; FarZClip farZ;

	pOut = g_pClipVerts;
	pVerts = *ppVerts;
	nVerts = *pnVerts;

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

	*ppVerts = pVerts;
	*pnVerts = nVerts;
	return 1;
}

#endif

#endif
