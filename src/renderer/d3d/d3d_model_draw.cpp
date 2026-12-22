// Model triangle drawing (B2 d3d.ren 0x1000..0x6d0f, one ICL -O2 -Qip unit): the triangle templates
// r_DrawModelTrisBiased and r_DrawModelTrisClipped, the six DoClip instances, r_ProjectWithBias2, the UV and specular
// callbacks, GetColorShift and r_DrawTheModelTris. Names are those of Shogo glx.ren; Blood II passes the same UV
// callback in both slots. The retail builds use the clipper and projection templates here, the SDK builds the plain
// copies of d3d_clip.cpp.
#ifdef RENDERER_D3D
#include <stddef.h>
#include "ours_lt1_view_params.h"
#include "r_slots.h"
#include "r_console_vars.h"
#include "r_model.h"
#include "d3d_clip_state.h"
#include "matrix_ops.h"
#include "3d_ops.h"
#else
#include "r_common.h"
#include "basetypes_de.h"
#include "3d_ops.h"
#endif

// B2 0x5210. Maps one 0..255 colour channel of a tinted model to the right shift that approximates it.
uint8 GetColorShift(uint8 value)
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

// Shogo name.
struct UVPair_t
{
    float u, v;
};

#ifdef D3D_SDK242
// OURS policy names: the SDK build passes the UV source (transformed vertex or face) and the specular step as
// template objects instead of callbacks (SDK 0x1040; Shogo Mac 0x14d36c.. has the two UV setters).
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
// The UV and specular callbacks (Shogo names): destination vertex, source vertex, UV pair of the face.
typedef void (__fastcall *GetTCoordsFn)(TLVertex *pOut, TLVertex *pIn, UVPair_t *pUV);
typedef void (__fastcall *GetSpecularFn)(TLVertex *pOut, TLVertex *pIn);

// B2 0x51d0: UVs from the face.
void __fastcall Normal_GetTCoords(TLVertex *pOut, TLVertex *pIn, UVPair_t *pUV)
{
 float u=pUV->u;
 float v=pUV->v;
 pOut->tu=u;
 pOut->tv=v;
}

// B2 0x51f0: UVs from the source vertex (environment mapping).
void __fastcall Env_GetTCoords(TLVertex *pOut, TLVertex *pIn, UVPair_t *pUV)
{
 float u=pIn->tu;
 float v=pIn->tv;
 pOut->tu=u;
 pOut->tv=v;
}

// The variants for the second callback slot (clipped, camera-space vertices). Each call passes both.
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

// B2 0x5200. Models have no specular colour. Kept in the SDK build too, where the model core takes its address.
void __fastcall Null_GetSpecular(TLVertex *pDest, TLVertex *pSource)
{
}

struct Model;
class DObject;

// OURS: per-triangle UV triple (3 UVPair_t, 0x18 bytes).
struct OursModelTriUVs
{
    UVPair_t m_UVs[3];
};

typedef char OursAssert_ModelTLVertexSize[(sizeof(TLVertex) == 32) ? 1 : -1];

typedef char OursAssert_ModelViewMatrix[(offsetof(ViewParams_t, m_DeviceTimesProjection) == 0x15c) ? 1 : -1];


extern uint32 g_bDrawModelIndexed;                      // B2 +0x52400 (glx: g_bDrawModelIndexed)
uint32 g_DrawIndexedIndicesSize;                    // B2 +0x52398 (glx: g_DrawIndexedIndicesSize)
WORD *g_DrawIndexedIndices;                       // B2 +0x5239c (glx: g_DrawIndexedIndices)
#ifdef D3D_SDK242
// SDK +0x48340: a per-model triangle count, used by the shadow geometry.
#define MODEL_TRIANGLE_TOTAL ours_ModelTriangleAccumulator
#else
#define MODEL_TRIANGLE_TOTAL g_nModelTrisDrawn
#endif

// LT1 plane tests; restated because d3d_clipper.h offers them only together with the clipper bodies.
#include "d3d_clip_planes.h"


#ifdef D3D_SDK242
// SDK image (ICL 2.4). Six external clippers beginning at 0x97b0.
#include "d3d_clip_api.h"

// SDK 0x1150 and 0x2bb0 inline the projection: x and y are projected before z is biased, and the whole vector is
// copied from a temporary (the template of drawsprite.cpp, as Shogo Mac 0x10d24).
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
// The retail clipper templates; the projection template and its wrapper have Shogo Mac names.
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);

// Shogo Mac: the texture coordinate policy of r_ProjectWithBias2. Never used here, so only declared.
class TCoord_NoTranslate;

template<class T, class TC>
void r_ProjectWithBias2(T *pDest, DVector *pSrc, float fBias, TC *pTCoords);

// Shogo Mac r_ProjectWithBias: the wrapper the model templates call. It keeps the projection out of line, because
// ICL inlines into loops and this way sees only the wrapper there.
template<class V>
inline void r_ProjectWithBias(V *pOut, DVector *pIn, float bias)
{
	r_ProjectWithBias2<V, TCoord_NoTranslate>(pOut, pIn, bias, NULL);
}
#endif

#define MODEL_MAX_VERTS 1500

// Genuine LT 3d_ops.h triangle classification (TEST_TRICLIP / r_GetTriClipStatus), with the LT1 plane tests above.
// 0 = fully inside, 1 = fully outside, 2 = clipped (outClipMask = remaining planes).

// OURS type name: the SDK code compares a byte.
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

// OURS: facing test of a camera-space triangle (x/z, y/z winding). The locals belong to the function and both sites
// share them.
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

// Shogo r_MaskVertColors: darkens the colour channels of the vertices by the tint of the model.
template<class V>
inline void r_MaskVertColors(V *pVerts, uint32 nVerts)
{
	uint32 rShift, gShift, bShift;

	rShift = GetColorShift(g_pInstance->m_ColorR);
	gShift = GetColorShift(g_pInstance->m_ColorG);
	bShift = GetColorShift(g_pInstance->m_ColorB);
	while(nVerts)
	{
		pVerts->rgb.r >>= rShift;
		pVerts->rgb.g >>= gShift;
		pVerts->rgb.b >>= bShift;
		++pVerts;
		--nVerts;
	}
}

// OURS macro: draws the batch, then the decal or tint pass. `count` is an expression evaluated at each use, as the
// code does. The SDK build counts 1,500 vertices for a partly full batch that would overflow with the next fan.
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
		else if(g_bTintModel) \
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

// OURS macros: the setup of one triangle corner. The inside corners keep the source vertex in pSrc, the clipped
// ones re-read pVerts[i].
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

// A corner of the unclipped route: position, rhw and colour are copied from the transformed vertex.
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
// The SDK policy instances: the environment and face versions differ only in the UV source (0x1150/0x4650 and
// 0x2bb0/0x5df0).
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
	ModelTri *pTri; \
	UVPair_t *pUVs; \
	V **pPseudoIndices; \
	uint32 nTris, newClipMask; \
	OursModelClassification status; \
	float rhw[3]; \
	DVector pt, vec1, vec2; \
	int nClipVerts, i; \
	V *pSrc; \
	Model *pModel; \
	verts = vertBuffer; \
	pVert = verts; \
	pEndVert = &verts[MODEL_MAX_VERTS]; \
	pModel = g_pModel; \
	pPseudoIndices = (V**)g_PseudoIndices; \
	pTri = &pModel->m_pTris[g_LodNum * 2]; \
	pUVs = &pModel->m_pTriUVs[g_LodNum * 6]; \
	nTris = pModel->m_nTris - g_LodNum * 2; \
	while(nTris--) \
	{ \
		if((signed char)g_VisibleNodes[pTri->m_iNode]) \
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
{
	MODEL_DRAW_CLIPPED(SETUP_BIASED_VERT, MODEL_PROJECT_BIASED_FAN)
}

template<class S, class V>
void r_DrawModelTrisBiased(int bDecal, OursModelNormal &coords, S &specular, V &dummy)
{
	MODEL_DRAW_CLIPPED(SETUP_BIASED_VERT, MODEL_PROJECT_BIASED_FAN)
}

template<class S, class V>
void ours_DrawClippedEnvTris(int bDecal, OursModelEnv &coords, S &specular, V &dummy)
{
	MODEL_DRAW_CLIPPED(SETUP_PROJECTED_VERT, MODEL_PROJECT_FAN)
}

template<class S, class V>
void r_DrawModelTrisClipped(int bDecal, OursModelNormal &coords, S &specular, V &dummy)
{
	MODEL_DRAW_CLIPPED(SETUP_PROJECTED_VERT, MODEL_PROJECT_FAN)
}
#else
// Shogo r_DrawModelTrisBiased: draws the triangles with a 7.0 depth bias (FLAG_REALLYCLOSE).
template<class V>
void r_DrawModelTrisBiased(int bDecal, void (__fastcall *fnTCoords)(V *, V *, UVPair_t *),
	void (__fastcall *fnTCoordsRaw)(V *, V *, UVPair_t *), void (__fastcall *fnSpecular)(V *, V *), V &dummy)
{
	D3DTLVERTEX vertBuffer[MODEL_MAX_VERTS];	// OURS: plain D3D vertices (B2 constructs no TLVertex array here)
	V *verts, *pVert, *pEndVert;
	V *pVerts[3], *pClipVerts;
	ModelTri *pTri;
	UVPair_t *pUVs;
	V **pPseudoIndices;
	uint32 nTris, newClipMask, status;
	float rhw[3];
	DVector pt, vec1, vec2;
	int nClipVerts, i;
	V *pSrc;
	Model *pModel;

	verts = (V*)vertBuffer;
	pVert = verts;
	pEndVert = &verts[MODEL_MAX_VERTS];
	pModel = g_pModel;
	pPseudoIndices = (V**)g_PseudoIndices;
	pTri = &pModel->m_pTris[g_LodNum * 2];
	pUVs = &pModel->m_pTriUVs[g_LodNum * 6];
	nTris = pModel->m_nTris - g_LodNum * 2;

	while(nTris--)
	{
		if((signed char)g_VisibleNodes[pTri->m_iNode])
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

// Shogo r_DrawModelTrisClipped: clips the triangles that cross a frustum plane.
template<class V>
void r_DrawModelTrisClipped(int bDecal, void (__fastcall *fnTCoords)(V *, V *, UVPair_t *),
	void (__fastcall *fnTCoordsRaw)(V *, V *, UVPair_t *), void (__fastcall *fnSpecular)(V *, V *), V &dummy)
{
	D3DTLVERTEX vertBuffer[MODEL_MAX_VERTS];	// OURS: plain D3D vertices (B2 constructs no TLVertex array here)
	V *verts, *pVert, *pEndVert;
	V *pVerts[3], *pClipVerts;
	ModelTri *pTri;
	UVPair_t *pUVs;
	V **pPseudoIndices;
	uint32 nTris, newClipMask, status;
	float rhw[3];
	DVector pt, vec1, vec2;
	int nClipVerts, i;
	V *pSrc;
	Model *pModel;

	verts = (V*)vertBuffer;
	pVert = verts;
	pEndVert = &verts[MODEL_MAX_VERTS];
	pModel = g_pModel;
	pPseudoIndices = (V**)g_PseudoIndices;
	pTri = &pModel->m_pTris[g_LodNum * 2];
	pUVs = &pModel->m_pTriUVs[g_LodNum * 6];
	nTris = pModel->m_nTris - g_LodNum * 2;

	while(nTris--)
	{
		if((signed char)g_VisibleNodes[pTri->m_iNode])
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


// OURS: the vertex count of the indexed route. The model is read through g_pModel at each use.
#define MODEL_INDEXED_NVERTS() (g_LodNum + (g_pModel->m_nBaseVerts - g_pModel->m_pLODVertStarts[g_LodNum]))

// Shogo r_DrawModelTrisUnclippedIndexed. Returns 0 when the index buffer cannot be allocated.
// The order of the pointer setup is needed for the match.
#ifdef D3D_SDK242
template<class TC, class S, class V>
int r_DrawModelTrisUnclippedIndexed(int bDecal, TC &coords, S &specular, V &dummy)
#else
template<class V>
inline int r_DrawModelTrisUnclippedIndexed(int bDecal, V &dummy)
#endif
{
	uint32 nIndices = 3 * g_pModel->m_nTris;
	uint32 newSize;
	ModelTri *pTri;
	uint32 nTris;
	WORD *pIndex;
	V *pBase;					// OURS name: g_TransformedVerts (glx.ren)
	uint8 *pVisible;			// OURS name: g_VisibleNodes (glx.ren)
	V **pPseudoIndices;
#ifdef D3D_SDK242
// The SDK code recomputes the count at each draw and does not count triangles.
#define MODEL_INDEX_COUNT (pIndex - g_DrawIndexedIndices)
#else
	int nDrawIndices;
#define MODEL_INDEX_COUNT nDrawIndices
#endif

	if(nIndices > g_DrawIndexedIndicesSize)
	{
		newSize = nIndices + 1000;
		dfree(g_DrawIndexedIndices);
		g_DrawIndexedIndices = (WORD*)dalloc(newSize * sizeof(WORD));
		if(!g_DrawIndexedIndices)
		{
			g_DrawIndexedIndicesSize = 0;
			return 0;
		}
		g_DrawIndexedIndicesSize = newSize;
	}

	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_CULLMODE, D3DCULL_CCW);

#ifdef D3D_SDK242
	// SDK +0x89 loads visibility before the index buffer at +0x92.
	pVisible = g_VisibleNodes;
#endif
	pIndex = g_DrawIndexedIndices;
	pTri = g_pModel->m_pTris + g_LodNum * 2;
	nTris = g_pModel->m_nTris - g_LodNum * 2;
#ifdef D3D_SDK242
	pBase = (V*)g_TransformedVerts;
#else
	pVisible = g_VisibleNodes;
#endif
	pPseudoIndices = (V**)g_PseudoIndices;
#ifndef D3D_SDK242
	pBase = (V*)g_TransformedVerts;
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

	if(pIndex != g_DrawIndexedIndices)
	{
#ifndef D3D_SDK242
		nDrawIndices = pIndex - g_DrawIndexedIndices;
		g_nModelTrisDrawn += nDrawIndices / 3;
#endif
		g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, TLVERTEX_FORMAT, pBase, MODEL_INDEXED_NVERTS(),
			g_DrawIndexedIndices, MODEL_INDEX_COUNT, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
		if(bDecal)
		{
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_DECAL);
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
			if(g_CV_FogEnable)
				g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE, FALSE);
			g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, TLVERTEX_FORMAT, pBase,
				MODEL_INDEXED_NVERTS(), g_DrawIndexedIndices, MODEL_INDEX_COUNT,
				D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_MODULATEALPHA);
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
			if(g_CV_FogEnable)
				g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE, TRUE);
		}
		else if(g_bTintModel)
		{
			r_MaskVertColors(pBase, MODEL_INDEXED_NVERTS());
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
			g_pD3DDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, TLVERTEX_FORMAT, pBase,
				MODEL_INDEXED_NVERTS(), g_DrawIndexedIndices, MODEL_INDEX_COUNT,
				D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
			g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
		}
	}
	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
	return 1;
}

// Shogo r_DrawModelTrisUnclipped: the indexed route when indexed drawing is on and possible, else a streamed batch.
// It must stay a non-inline template: its out-of-line instance (dropped by the linker) puts the 0.7 into the pool.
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
	if(g_bDrawModelIndexed && r_DrawModelTrisUnclippedIndexed(bDecal, coords, specular, dummy))
#else
	if(g_bDrawModelIndexed && r_DrawModelTrisUnclippedIndexed(bDecal, dummy))
#endif
		return;

	{
		D3DTLVERTEX vertBuffer[MODEL_MAX_VERTS];	// OURS: plain D3D vertices
		V *verts, *pVert, *pEndVert;
		V *pVerts[3];
		V **pPseudoIndices;
		ModelTri *pTri;
		UVPair_t *pUVs;
		uint32 nTris;
		Model *pModel;

#ifdef D3D_SDK242
		// glx.ren r_DrawModelTrisUnclipped +0x5a..+0xa3 reads both tables before the batch.
		pModel = g_pModel;
		pPseudoIndices = (V**)g_PseudoIndices;
		verts = (V*)vertBuffer;
		pVert = verts;
		pEndVert = &verts[MODEL_MAX_VERTS];
		pTri = &pModel->m_pTris[g_LodNum * 2];
		pUVs = &pModel->m_pTriUVs[g_LodNum * 6];
		nTris = pModel->m_nTris - g_LodNum * 2;
#else
		verts = (V*)vertBuffer;
		pVert = verts;
		pEndVert = &verts[MODEL_MAX_VERTS];
		pModel = g_pModel;
		pTri = &pModel->m_pTris[g_LodNum * 2];
		pUVs = &pModel->m_pTriUVs[g_LodNum * 6];
		nTris = pModel->m_nTris - g_LodNum * 2;
		pPseudoIndices = (V**)g_PseudoIndices;
#endif

		// This path submits the accumulated vertex count when the batch fills.
		while(nTris--)
		{
			if((signed char)g_VisibleNodes[pTri->m_iNode])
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
// B2 0x50f0 (Shogo Mac name). The same body as the plain function in d3d_clip.cpp. Its place before
// r_DrawTheModelTris gives the instance order of the image.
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

// B2 0x5250. Draws the triangles of the current model with the near-bias, clipped or unclipped route.
// bDecal: add a decal pass (fullbright textures). bEnvMap: take the UVs from the environment mapping.
// The third argument is not read.
void r_DrawTheModelTris(int bDecal, int bEnvMap, int unusedThird)
{
#ifdef D3D_SDK242
	TLVertex dummy;
	OursModelNoSpecular specular;
	OursModelEnv env;
	OursModelNormal normal;

	if(g_ModelHookData.m_ObjectFlags & 0x40)
	{
		if(bEnvMap)
			ours_DrawBiasedEnvTris(bDecal, env, specular, dummy);
		else
			r_DrawModelTrisBiased(bDecal, normal, specular, dummy);
	}
	else if(g_ClipMask & 0x3f)
	{
		if(bEnvMap)
			ours_DrawClippedEnvTris(bDecal, env, specular, dummy);
		else
			r_DrawModelTrisClipped(bDecal, normal, specular, dummy);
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

	if(g_ModelHookData.m_ObjectFlags & 0x40)
	{
		if(bEnvMap)
			r_DrawModelTrisBiased(bDecal, Env_GetTCoords, Env_GetTCoordsRaw, Null_GetSpecular, dummy);
		else
			r_DrawModelTrisBiased(bDecal, Normal_GetTCoords, Normal_GetTCoordsRaw, Null_GetSpecular, dummy);
	}
	else if(g_ClipMask & 0x3f)
	{
		if(bEnvMap)
			r_DrawModelTrisClipped(bDecal, Env_GetTCoords, Env_GetTCoordsRaw, Null_GetSpecular, dummy);
		else
			r_DrawModelTrisClipped(bDecal, Normal_GetTCoords, Normal_GetTCoordsRaw, Null_GetSpecular, dummy);
	}
	else
	{
		if(bEnvMap)
			r_DrawModelTrisUnclipped(bDecal, Env_GetTCoords, Env_GetTCoordsRaw, Null_GetSpecular, dummy);
		else
			r_DrawModelTrisUnclipped(bDecal, Normal_GetTCoords, Normal_GetTCoordsRaw, Null_GetSpecular, dummy);
	}
#endif
}

#ifndef D3D_SDK242


// The six plane classes: Test and Clip of one frustum plane. The clippers receive the empty object and ignore it.
// Each Clip is the intersection of d3d_clipper.h; Blood II does not guard the divisor.
class NearZClip
{
public:
	static int Test(DVector &pt) { return NEARTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float t = (g_ViewParams.m_NearZ - pt1.z) / (pt2.z - pt1.z);
		out.x = pt1.x + t * (pt2.x - pt1.x);
		out.y = pt1.y + t * (pt2.y - pt1.y);
		out.z = g_ViewParams.m_NearZ;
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
		float t = (g_ViewParams.m_ClipFarZ - pt1.z) / (pt2.z - pt1.z);
		out.x = pt1.x + t * (pt2.x - pt1.x);
		out.y = pt1.y + t * (pt2.y - pt1.y);
		out.z = g_ViewParams.m_ClipFarZ;
		return t;
	}
};

// Clips a polygon against one plane: classify the vertices, then rebuild it from the inside vertices and the
// intersections (V::ClipExtra interpolates the other vertex members). Returns 0 when nothing is left.
// B2 0x40a0, 0x4350, 0x4610, 0x48c0, 0x4b70, 0x4e30.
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

// Clips against the planes of flags. It must stay a plain inline function defined here: that puts the six DoClip
// instances behind the templates, as in the image.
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
