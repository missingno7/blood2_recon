// Model triangle drawing (B2 d3d.ren 0x1000..0x8ebf, one ICL -O2 -Qip unit): the triangle templates
// r_DrawModelTrisBiased and r_DrawModelTrisClipped, the six DoClip instances, r_ProjectWithBias2, the UV and specular
// callbacks, GetColorShift, r_DrawTheModelTris and shadows. Names are those of Shogo glx.ren; Blood II passes the same UV
// callback in both slots. Shogo Mac names the file drawmodel.cpp.
#ifdef RENDERER_D3D
#include "r_uv_pair.h"
#include "r_tl_vertex.h"
#include <stddef.h>
#include "ours_lt1_view_params.h"
#include "r_slots.h"
#include "r_console_vars.h"
#include "r_model.h"
#include "d3d_clip_state.h"
#include "matrix_ops.h"
#else
#include "r_common.h"
#include "basetypes_de.h"
#endif
#include "3d_ops.h"

#ifdef RENDERER_D3D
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
#endif

// OURS: per-triangle UV triple (3 UVPair_t, 0x18 bytes).
struct OursModelTriUVs
{
    UVPair_t m_UVs[3];
};

typedef char OursAssert_ModelTLVertexSize[(sizeof(TLVertex) == 32) ? 1 : -1];

typedef char OursAssert_ModelViewMatrix[(offsetof(ViewParams_t, m_DeviceTimesProjection) == 0x15c) ? 1 : -1];

extern uint32 g_bDrawModelIndexed;                      // B2 +0x52400 (glx: g_bDrawModelIndexed)
extern uint32 g_DrawIndexedIndicesSize;
extern WORD *g_DrawIndexedIndices;
#ifdef D3D_SDK242
// The SDK's per-model triangle count (+0x48340), reset at +0x1145d and added to the frame total.
int g_nCurrentModelTris;

#define MODEL_TRIANGLE_TOTAL g_nCurrentModelTris
#else
#define MODEL_TRIANGLE_TOTAL g_nModelTrisDrawn
#endif

// LT1 plane tests; restated because d3d_clipper.h offers them only together with the clipper bodies.
#include "d3d_clip_planes.h"

#ifdef D3D_SDK242
// SDK image (ICL 2.4). Six TLVertex clippers beginning at 0x97b0.
#define D3D_CLIPPER_SDK_TEMPLATES
#include "d3d_clipper.h"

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
	pPseudoIndices = g_PseudoIndices; \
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
	V vertBuffer[MODEL_MAX_VERTS];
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

	verts = vertBuffer;
	pVert = verts;
	pEndVert = &verts[MODEL_MAX_VERTS];
	pModel = g_pModel;
	pPseudoIndices = g_PseudoIndices;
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
	V vertBuffer[MODEL_MAX_VERTS];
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

	verts = vertBuffer;
	pVert = verts;
	pEndVert = &verts[MODEL_MAX_VERTS];
	pModel = g_pModel;
	pPseudoIndices = g_PseudoIndices;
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
	pBase = g_TransformedVerts;
#else
	pVisible = g_VisibleNodes;
#endif
	pPseudoIndices = g_PseudoIndices;
#ifndef D3D_SDK242
	pBase = g_TransformedVerts;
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
		V vertBuffer[MODEL_MAX_VERTS];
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
		pPseudoIndices = g_PseudoIndices;
		verts = vertBuffer;
		pVert = verts;
		pEndVert = &verts[MODEL_MAX_VERTS];
		pTri = &pModel->m_pTris[g_LodNum * 2];
		pUVs = &pModel->m_pTriUVs[g_LodNum * 6];
		nTris = pModel->m_nTris - g_LodNum * 2;
#else
		verts = vertBuffer;
		pVert = verts;
		pEndVert = &verts[MODEL_MAX_VERTS];
		pModel = g_pModel;
		pTri = &pModel->m_pTris[g_LodNum * 2];
		pUVs = &pModel->m_pTriUVs[g_LodNum * 6];
		nTris = pModel->m_nTris - g_LodNum * 2;
		pPseudoIndices = g_PseudoIndices;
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

// The dispatcher follows its callers so the clipper instances follow the model templates.
// The six plane classes: Test and Clip of one frustum plane. The clippers receive the empty object and ignore it.
// Each Clip is the intersection of d3d_clipper.h; Blood II does not guard the divisor.
// Clips a polygon against one plane: classify the vertices, then rebuild it from the inside vertices and the
// intersections (V::ClipExtra interpolates the other vertex members). Returns 0 when nothing is left.
// B2 0x40a0, 0x4350, 0x4610, 0x48c0, 0x4b70, 0x4e30.
#include "d3d_clipper.h"
#endif

// Model shadows, the clipped route (d3d.ren 0x6d10..0x851f, SDK 0x8590..0x97af): projection with a depth bias, the
// plane classifier and r_DrawModelTrisSolidClipped. The SDK build inlines the helpers that the retail build calls.
typedef char OursAssert_ShadowViewSize[(sizeof(ViewParams_t) == 0x3cc) ? 1 : -1];

// B2 0x8520. The shadow projection uses separate reciprocals before and after the depth bias.
inline void ours_ModelShadowProject_08520(DVector *, TLVertex *, float);

// B2 0x8610: tests a triangle against the planes of `active` in the order near, left, top, right, bottom, far.
// Returns 1 when it is outside one plane, 2 when it crosses one (*clipPlanes: the planes still to clip), else 0.

inline OursModelClassification r_GetTriClipStatus(uint32, uint32 *, TLVertex *, TLVertex *, TLVertex *);

static inline void ours_ProjectShadowVertexInPlace(TLVertex *dest, float bias, uint32 alphaDiffuse)
{
    // The matrix is read directly from the global at each use; retail projects x first, SDK y first.
    DVector projected;
    float w;
    w = 1.0f / (
        g_ViewParams.m_DeviceTimesProjection.m[3][0] * dest->m_Vec.x +
        g_ViewParams.m_DeviceTimesProjection.m[3][1] * dest->m_Vec.y +
        g_ViewParams.m_DeviceTimesProjection.m[3][2] * dest->m_Vec.z +
        g_ViewParams.m_DeviceTimesProjection.m[3][3]);
    dest->rhw = w;
    projected.x = (
        g_ViewParams.m_DeviceTimesProjection.m[0][0] * dest->m_Vec.x +
        g_ViewParams.m_DeviceTimesProjection.m[0][1] * dest->m_Vec.y +
        g_ViewParams.m_DeviceTimesProjection.m[0][2] * dest->m_Vec.z +
        g_ViewParams.m_DeviceTimesProjection.m[0][3]) * w;
    projected.y = (
        g_ViewParams.m_DeviceTimesProjection.m[1][0] * dest->m_Vec.x +
        g_ViewParams.m_DeviceTimesProjection.m[1][1] * dest->m_Vec.y +
        g_ViewParams.m_DeviceTimesProjection.m[1][2] * dest->m_Vec.z +
        g_ViewParams.m_DeviceTimesProjection.m[1][3]) * w;
    dest->m_Vec.z += bias;
    w = 1.0f / (
        g_ViewParams.m_DeviceTimesProjection.m[3][0] * dest->m_Vec.x +
        g_ViewParams.m_DeviceTimesProjection.m[3][1] * dest->m_Vec.y +
        g_ViewParams.m_DeviceTimesProjection.m[3][2] * dest->m_Vec.z +
        g_ViewParams.m_DeviceTimesProjection.m[3][3]);
    dest->rhw = w;
    dest->m_Vec.z = (
        g_ViewParams.m_DeviceTimesProjection.m[2][0] * dest->m_Vec.x +
        g_ViewParams.m_DeviceTimesProjection.m[2][1] * dest->m_Vec.y +
        g_ViewParams.m_DeviceTimesProjection.m[2][2] * dest->m_Vec.z +
        g_ViewParams.m_DeviceTimesProjection.m[2][3]) * w;
    dest->m_Vec.x = projected.x;
    dest->m_Vec.y = projected.y;
    dest->color = alphaDiffuse;
}

// OURS macro: winding test of a shadow triangle (vertices in the order 2, 1, 0). It is written out at both sites;
// an inline function is not expanded there.
#define SHADOW_FACING(a, b, c, bFacing) \
{ \
    rz[0] = 1.0f / (a)->m_Vec.z; \
    rz[1] = 1.0f / (b)->m_Vec.z; \
    rz[2] = 1.0f / (c)->m_Vec.z; \
    pt0.x = (a)->m_Vec.x * rz[0]; \
    pt0.y = (a)->m_Vec.y * rz[0]; \
    pt1.x = (b)->m_Vec.x * rz[1] - pt0.x; \
    pt1.y = (b)->m_Vec.y * rz[1] - pt0.y; \
    pt2.x = (c)->m_Vec.x * rz[2] - pt0.x; \
    pt2.y = (c)->m_Vec.y * rz[2] - pt0.y; \
    bFacing = pt1.y * pt2.x - pt1.x * pt2.y > 0.0f; \
}

// B2 0x6d10: the shadow of the current model, its faces clipped against the planes the classifier leaves active and
// drawn as a triangle list from a 1,500-vertex stack batch.
void r_DrawModelTrisSolidClipped(uint32 alphaDiffuse)
{
    TLVertex batch[MODEL_MAX_VERTS];
    TLVertex *pBatch, *pBatchEnd, *pVerts;
    ModelTri *pFace, *pFaceEnd;
    TLVertex **vertexMap;
    TLVertex *v[3];
    uint32 nFaces, clipPlanes;
    int nVerts, i, bFacing;
    // Float steps match; the original precision is not certain.
    float bias, biasStep;
    float rz[3];
    DVector pt0, pt1, pt2;

    vertexMap = g_PseudoIndices;
    pFace = g_pModel->m_pTris + g_LodNum * 2;
    pFaceEnd = g_pModel->m_pTris +
        g_pModel->m_nTris;
    nFaces = pFaceEnd - pFace;
    bias = 0.0f - g_CV_ShadowZRange;
    pBatchEnd = &batch[MODEL_MAX_VERTS];
    pBatch = batch;
    biasStep = g_CV_ShadowZRange / ((nFaces * 3) >> 2);

    for (; nFaces--; ++pFace)
    {
        if((signed char)g_VisibleNodes[pFace->m_iNode])
        {
            v[0] = vertexMap[pFace->m_Indices[2]];
            v[1] = vertexMap[pFace->m_Indices[1]];
            v[2] = vertexMap[pFace->m_Indices[0]];
            OursModelClassification classification = r_GetTriClipStatus(g_ClipMask, &clipPlanes, v[0], v[1], v[2]);
            if (!classification)
            {
                SHADOW_FACING(v[0], v[1], v[2], bFacing);
                if(bFacing)
                {
                    ours_ModelShadowProject_08520(&v[0]->m_Vec, pBatch, (float)bias);
                    pBatch[0].color = alphaDiffuse;
                    ours_ModelShadowProject_08520(&v[1]->m_Vec, pBatch + 1, (float)bias);
                    pBatch[1].color = alphaDiffuse;
                    ours_ModelShadowProject_08520(&v[2]->m_Vec, pBatch + 2, (float)bias);
                    bias += biasStep;
                    pBatch[2].color = alphaDiffuse;
                    pBatch += 3;
                    if(pBatch == pBatchEnd)
                    {
                        MODEL_TRIANGLE_TOTAL += (pBatch - batch) / 3;
                        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, batch, MODEL_MAX_VERTS, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
                        pBatch = batch;
                    }
                }
            }
            else if (classification == 2)
            {
                VEC_COPY(pBatch[0].m_Vec, v[0]->m_Vec);
                VEC_COPY(pBatch[1].m_Vec, v[1]->m_Vec);
                VEC_COPY(pBatch[2].m_Vec, v[2]->m_Vec);
                pVerts = pBatch;
                nVerts = 3;
                if(!d3d_ClipPolygon(clipPlanes, &pVerts, &nVerts))
                    continue;
                SHADOW_FACING(&pVerts[0], &pVerts[1], &pVerts[2], bFacing);
                if(!bFacing)
                    continue;
                {
                    TLVertex *pVert;
                    TLVertex *pPolyEnd = pVerts + nVerts;
                    for(pVert = pVerts; pVert < pPolyEnd; pVert++)
                    {
                        ours_ProjectShadowVertexInPlace(pVert, bias, alphaDiffuse);
                    }
                }
                bias += biasStep;
                if(pBatch + (nVerts - 2) * 3 >= pBatchEnd)
                {
                    MODEL_TRIANGLE_TOTAL += (pBatch - batch) / 3;
                    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, batch, pBatch - batch, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
                    pBatch = batch;
                }
                for(--nVerts, i = 1; i < nVerts; i++)
                {
                    *pBatch++ = pVerts[0];
                    *pBatch++ = pVerts[i];
                    *pBatch++ = pVerts[i + 1];
                }
            }
        }
    }

    if(pBatch != batch)
    {
        MODEL_TRIANGLE_TOTAL += (pBatch - batch) / 3;
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, batch, pBatch - batch, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
    }
}

// B2 0x8520. x and y use the reciprocal w of the point; z gets the bias and is projected with its own w.
inline void ours_ModelShadowProject_08520(DVector *source, TLVertex *dest, float bias)
{
    DMatrix *m = &g_ViewParams.m_DeviceTimesProjection;
    float w, z;
    w = 1.0f / (source->x*m->m[3][0] + source->y*m->m[3][1] + source->z*m->m[3][2] + m->m[3][3]);
    dest->rhw = w;
    dest->m_Vec.x = (m->m[0][0]*source->x + source->y*m->m[0][1] + source->z*m->m[0][2] + m->m[0][3]) * w;
    dest->m_Vec.y = (source->x*m->m[1][0] + source->y*m->m[1][1] + source->z*m->m[1][2] + m->m[1][3]) * w;
    z = bias + source->z;
    w = 1.0f / (m->m[3][0]*source->x + m->m[3][1]*source->y + m->m[3][2]*z + m->m[3][3]);
    dest->rhw = w;
    dest->m_Vec.z = (source->x*m->m[2][0] + source->y*m->m[2][1] + z*m->m[2][2] + m->m[2][3]) * w;
}

#include "r_triangle_clip.h"

// OURS: the same projection from a transformed vertex; the body below expands it three times.
static inline void ours_ShadowNoClipProject(TLVertex *source, TLVertex *dest, float bias)
{
    DMatrix *m = &g_ViewParams.m_DeviceTimesProjection;
    float w, z;
    w = 1.0f / (source->m_Vec.x*m->m[3][0] + source->m_Vec.y*m->m[3][1] + source->m_Vec.z*m->m[3][2] + m->m[3][3]);
    dest->rhw = w;
    dest->m_Vec.x = (m->m[0][0]*source->m_Vec.x + source->m_Vec.y*m->m[0][1] + source->m_Vec.z*m->m[0][2] + m->m[0][3]) * w;
    dest->m_Vec.y = (source->m_Vec.x*m->m[1][0] + source->m_Vec.y*m->m[1][1] + source->m_Vec.z*m->m[1][2] + m->m[1][3]) * w;
    z = bias + source->m_Vec.z;
    w = 1.0f / (m->m[3][0]*source->m_Vec.x + m->m[3][1]*source->m_Vec.y + m->m[3][2]*z + m->m[3][3]);
    dest->rhw = w;
    dest->m_Vec.z = (source->m_Vec.x*m->m[2][0] + source->m_Vec.y*m->m[2][1] + z*m->m[2][2] + m->m[2][3]) * w;
}

// OURS: submits the batch.
static inline void ours_FlushShadowBatch(TLVertex *pStart, TLVertex *pCur)
{
    int count = pCur - pStart;
    MODEL_TRIANGLE_TOTAL += count / 3;
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, pStart, count, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
}

// B2 0x8990. Draws the shadow of the current model without clipping: front faces of visible nodes, projected into a
// 1,500-vertex batch with alphaDiffuse as their colour.
void r_DrawModelTrisSolidUnclipped(uint32 alphaDiffuse)
{
    TLVertex batch[MODEL_MAX_VERTS];
    // The order of these declarations follows Shogo and is needed for the match.
    TLVertex **vertexMap = g_PseudoIndices;
    TLVertex *pEnd = &batch[MODEL_MAX_VERTS];
    TLVertex *pVert = batch;
    ModelTri *pFace = g_pModel->m_pTris + g_LodNum * 2;
    ModelTri *pFaceEnd = g_pModel->m_pTris + g_pModel->m_nTris;
    uint32 nFaces = pFaceEnd - pFace;
    float bias = -g_CV_ShadowZRange;
    float biasStep = g_CV_ShadowZRange / ((nFaces * 3) >> 2);
    TLVertex *pts[3];

    while (nFaces--)
    {
        if ((signed char)g_VisibleNodes[pFace->m_iNode])
        {
            pts[0] = vertexMap[pFace->m_Indices[0]];
            pts[1] = vertexMap[pFace->m_Indices[1]];
            pts[2] = vertexMap[pFace->m_Indices[2]];
            if ((pts[1]->m_Vec.x - pts[0]->m_Vec.x) * (pts[2]->m_Vec.y - pts[0]->m_Vec.y) -
                (pts[1]->m_Vec.y - pts[0]->m_Vec.y) * (pts[2]->m_Vec.x - pts[0]->m_Vec.x) > 0.699999988079071f)
            {
                ours_ShadowNoClipProject(pts[0], &pVert[0], bias);
                pVert[0].color = alphaDiffuse;
                ours_ShadowNoClipProject(pts[1], &pVert[1], bias);
                pVert[1].color = alphaDiffuse;
                ours_ShadowNoClipProject(pts[2], &pVert[2], bias);
                pVert[2].color = alphaDiffuse;
                bias += biasStep;
                pVert += 3;
                if (pVert == pEnd)
                {
                    ours_FlushShadowBatch(batch, pVert);
                    pVert = batch;
                }
            }
        }
        ++pFace;
    }

    if (pVert != batch)
        ours_FlushShadowBatch(batch, pVert);
}

// B2 0x8e90, called by r_TermModelDraw. Resource names are OURS.
IUnknown *g_pModelDrawResource;
uint32 g_ModelDrawResourceState;

void r_TermModelDrawExtra()
{
    if (g_pModelDrawResource)
    {
        g_pModelDrawResource->Release();
        g_pModelDrawResource = 0;
    }
    g_ModelDrawResourceState = 0;
}

#endif
