// RECONSTRUCTED SOURCE -- NOT original Monolith source. OURS unit name (lane opus-fallback, unit A).
// B2 d3d.ren 0x1000..0x6d0f is one ICL 3.0 -O2 -Qip unit (one .data1 pool 0x57000..0x5704f in code order): the LT1
// model-triangle templates r_DrawModelTrisBiased<TLVertex> (0x1000) and r_DrawModelTrisClipped<TLVertex> (0x26d0),
// the DoClip<C,TLVertex> instances (0x40a0..0x4e30), ICL's TLVertex vector-constructor iterator (0x50e0), the
// r_ProjectWithBias<TLVertex> copy (0x50f0), the UV/specular callbacks (0x51d0, 0x51f0, 0x5200), GetColorShift
// (0x5210, -Qip stub + register entry 0x5214) and r_DrawTheModelTris (0x5250). Genuine names: Shogo Linux glx.ren
// symbol table (GCC 2.95): r_DrawTheModelTris(int,int,int) calls r_DrawModelTrisBiased / r_DrawModelTrisClipped
// <TLVertex>(int, GetTCoords, GetTCoordsRaw, GetSpecular, TLVertex&) twice each with (Env_GetTCoords, ...,
// Null_GetSpecular) or (Normal_GetTCoords, ...) and r_DrawModelTrisUnclipped once; B2 passes the same UV callback in
// both slots. This unit holds the templates, the callbacks, the colour shift and the triangle submission; the clipper
// instances and the r_ProjectWithBias copy stay in d3d_clip.cpp under their OURS labels until their template
// identities (DoClip<NearZClip,TLVertex> ..., r_ProjectWithBias<TLVertex>) can be corrected together with every
// d3d_clipper.h consumer. The SDK software build compiles only the colour shift here (not linked there).
#ifdef RENDERER_D3D
#include <stddef.h>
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

// B2 0x5200 (glx.ren: Null_GetSpecular). OURS label kept: d3d_model_core.cpp / d3d_model_shadow_helpers.cpp take its
// address under this name. The oracle body is empty.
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

// TU-local partial view. The 0x15c offset is the measured device-times-projection matrix in the shared ViewParams.
struct ViewParams
{
    uint8 unknown000[0x15c];
    DMatrix m_DeviceTimesProjection;
};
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
extern ViewParams g_ViewParams;                    // B2 +0x5255c
extern int g_CV_FogEnable;                         // B2 +0x52bd8
extern int g_nModelTrisDrawn;                      // B2 +0x52a04

// LT1 plane tests and the six shared clippers (d3d_clipper.h forms; the clippers are the out-of-line DoClip
// instances 0x40a0..0x4e30 in d3d_clip.cpp, called here). OURS packaging: the tests are restated because the header
// offers them only together with the clipper bodies.
#define NEARTEST(v)		(!((v).z < g_NearZ))
#define FARTEST(v)		(!((v).z > g_FarZ))
#define LEFTTEST(v)		(!(-(v).z >= (v).x))
#define TOPTEST(v)		(!((v).y >= (v).z))
#define RIGHTTEST(v)	(!((v).x >= (v).z))
#define BOTTOMTEST(v)	(!(-(v).z >= (v).y))

extern float g_NearZ, g_FarZ;                      // B2 +0x525e4/+0x525ec
extern TLVertex *g_pClipVerts;                     // B2 +0x52558
int ClipNear(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipLeft(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipTop(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipRight(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipBottom(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipFar(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);

// B2 0x50f0, r_ProjectWithBias2<TLVertex,TCoord_NoTranslate> in d3d_clip.cpp (genuine name: Shogo Mac symbol; written
// there as a plain function). B2 passes no texture-coordinate translator (fourth dword 0).
class TCoord_NoTranslate;
extern void r_ProjectWithBias2(TLVertex *pDest, DVector *pSrc, float fBias, TCoord_NoTranslate *pTCoords);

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

inline int r_GetTriClipStatus(uint32 clipMask, uint32 *outClipMask, DVector *pV1, DVector *pV2, DVector *pV3)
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
#define FLUSH_MODEL_VERTS(count) \
	{ \
		g_nModelTrisDrawn += (count) / 3; \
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

// OURS: per-vertex setup, written out for each triangle corner as B2 does (no loop). The fully-inside corners keep the
// source vertex in a scalar across the callbacks (B2 spills and reloads it; the clipped corners re-read pVerts[i]).
#define SETUP_PROJECTED_VERT(i) \
	pSrc = pVerts[i]; \
	pVert->rhw = MatVMul_H(&pVert->m_Vec, &g_ViewParams.m_DeviceTimesProjection, &pSrc->m_Vec); \
	pVert->color = pSrc->color; \
	fnTCoords(pVert, pSrc, &pUVs[i]); \
	fnSpecular(pVert, pSrc); \
	++pVert;

#define SETUP_BIASED_VERT(i) \
	pSrc = pVerts[i]; \
	r_ProjectWithBias2(pVert, &pSrc->m_Vec, 7.0f, NULL); \
	pVert->color = pSrc->color; \
	fnTCoords(pVert, pSrc, &pUVs[i]); \
	fnSpecular(pVert, pSrc); \
	++pVert;

// OURS: one corner of the unclipped route (already projected: position, rhw and colour copied).
#define SETUP_UNCLIPPED_VERT(i) \
	pVert[i].m_Vec = pVerts[i]->m_Vec; \
	pVert[i].rhw = pVerts[i]->rhw; \
	pVert[i].color = pVerts[i]->color; \
	fnTCoords(&pVert[i], pVerts[i], &pUVs[i]); \
	fnSpecular(&pVert[i], pVerts[i]);

#define SETUP_CLIP_VERT(i) \
	pVert[i].m_Vec = pVerts[i]->m_Vec; \
	pVert[i].color = pVerts[i]->color; \
	fnTCoordsRaw(&pVert[i], pVerts[i], &pUVs[i]); \
	fnSpecular(&pVert[i], pVerts[i]);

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
							r_ProjectWithBias2(pProj, &vTemp, 7.0f, NULL);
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
// shared r_MaskVertColors; the decal pass restores the texture blend to MODULATEALPHA. POOL-SAFE VARIANT: here the
// vertex base is assigned before the visibility and pseudo-index tables, which leaves exactly two spill homes around
// the colour-mask loop swapped (8 bytes); assigned last (candidates/sonnet-meshsubmit/d3d_model_draw.cpp) the body is
// byte-equal to B2, but a byte-equal 0x5250 binds this object's .data1 pool at 0x57030 while the accepted
// r_DrawModelTrisClipped binds it at 0x57000 (see REPORT.txt).
template<class V>
inline int r_DrawModelTrisUnclippedIndexed(int bDecal, V &dummy)
{
	uint32 nIndices = 3 * MESH_MODEL()->faceCountA0;
	uint32 newSize;
	OursModelTri *pTri;
	uint32 nTris;
	WORD *pIndex;
	V *pBase;					// OURS name: g_TransformedVerts (glx.ren)
	uint8 *pVisible;			// OURS name: g_VisibleNodes (glx.ren)
	V **pPseudoIndices;
	int nDrawIndices;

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

	pIndex = ours_ModelIndexBuffer;
	pTri = MESH_MODEL()->facesA4 + ours_ModelFrame * 2;
	nTris = MESH_MODEL()->faceCountA0 - ours_ModelFrame * 2;
	pBase = (V*)ours_ModelBuffer94A;
	pVisible = ours_ModelNodeVisibility;
	pPseudoIndices = (V**)ours_ModelBuffer94B;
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
		nDrawIndices = pIndex - ours_ModelIndexBuffer;
		g_nModelTrisDrawn += nDrawIndices / 3;
		g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, TLVERTEX_FORMAT, pBase, MODEL_INDEXED_NVERTS(),
			ours_ModelIndexBuffer, nDrawIndices, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
		if(bDecal)
		{
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_DECAL);
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
			if(g_CV_FogEnable)
				g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE, FALSE);
			g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, TLVERTEX_FORMAT, pBase,
				MODEL_INDEXED_NVERTS(), ours_ModelIndexBuffer, nDrawIndices,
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
				MODEL_INDEXED_NVERTS(), ours_ModelIndexBuffer, nDrawIndices,
				D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
		}
	}
	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
	return 1;
}

// Unclipped submission (glx.ren r_DrawModelTrisUnclipped<TLVertex>, inlined twice into B2 0x5250): the indexed route
// when indexed drawing is on and its index buffer is available, else the streamed route below.
template<class V>
inline void r_DrawModelTrisUnclipped(int bDecal, void (__fastcall *fnTCoords)(V *, V *, UVPair_t *),
	void (__fastcall *fnTCoordsRaw)(V *, V *, UVPair_t *), void (__fastcall *fnSpecular)(V *, V *), V &dummy)
{

	if(ours_ModelMode && r_DrawModelTrisUnclippedIndexed(bDecal, dummy))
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

		verts = (V*)vertBuffer;
		pVert = verts;
		pEndVert = &verts[MODEL_MAX_VERTS];
		pModel = (OursMeshModelData*)ours_ModelCurrentData;
		pTri = &pModel->facesA4[ours_ModelFrame * 2];
		pUVs = &((UVPair_t*)pModel->uvsA8)[ours_ModelFrame * 6];
		nTris = pModel->faceCountA0 - ours_ModelFrame * 2;
		pPseudoIndices = (V**)ours_ModelBuffer94B;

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

			++pTri;
			pUVs += 3;
		}

		if(pVert != verts)
			FLUSH_MODEL_VERTS(pVert - verts)
	}
}

// B2 0x5250 (glx.ren r_DrawTheModelTris(int, int, int)). OURS label kept: d3d_model_backend.cpp calls it under this
// name (identity rename pending with that caller). Formal 0: decal second pass; formal 1: environment-mapped UVs;
// formal 2 is not read by this body.
void ours_ModelMeshSubmit_05250(uint32 bDecal, uint32 bEnvMap, uint32 unusedThird)
{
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
}

#endif
