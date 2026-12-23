// The draw unit: the world-poly routing set-up of a draw pass (g_LightmapFn and the others), flat polygons, the
// light-add (screen flash) polygon, Clear, start/end of a world draw, the transform states, d3d_RenderScene (light
// scale tables, cloud map, object processing, world, statistics) and the queue pools.
// d3d.ren 2.1 0x16700..0x1a432; SDK 24.2a 0x18f70, 0x190f0, 0x191c0. Function and global names are those of Shogo's GL
// port of the unit where it has them, otherwise ours. The matrix conversion takes a by-value inline helper as
// AVP2-Reconstructed does, because the image reads the whole source before writing. Flat polygons leave unused vertex
// fields unwritten.
#include "r_slots.h"
#include "d3d_panning_sky.h"
#include "d3d_polygon_queue.h"
#include "r_object.h"
#include "r_object_types.h"
#include "r_scene.h"
#include "r_texture_data.h"
#include "r_tl_vertex.h"
#include "r_world_bsp.h"
#include "d3d_clip_state.h"
#include "d3d_device.h"
#include "d3d_vertex_buffer.h"
#include "r_console_vars.h"
#include "r_frame.h"
#include "r_lighting.h"
#include "r_model.h"
#include "r_object_queues.h"
#include "r_world.h"
#include "d3d_texture.h"
#include "ours_lt1_view_params.h"
#include "ours_d3d_texture_queue.h"
#include <math.h>
#include "counter.h"		// the engine's counter.h (recon/engine/DE/win): Counter
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Free

// (ours: the device is re-read for every call, as in the binary; the d3d_init.cpp macros)
#include "d3d_render_states.h"
#include "d3d_world_draw_mode.h"
#include "de_codes.h"		// CLEARSCREEN_

// A D3D colour as the draw code builds it (bit fields; ours).
// OURS: packed-word view of the existing 4-byte bit-field color (RGBColor-style union).
union TLColor
{
    struct { uint32 b:8, g:8, r:8, a:8; };
    uint32 packed;
};

struct DEPalette_t
{
	uint8		m_Unknown00[0x18];
	uint8		m_Colors[256][4];		// +0x18 (unused, r, g, b)
};

// Console variables (common_stuff's table; names: glx.ren)
extern int		g_CV_LightAddPoly;			// 0x1004e120

// Frame statistics (names: glx.ren)
extern int		g_nTextureUploads;			// 0x10052930
extern int		g_nLitPolies;				// 0x10052ac8
extern int		g_nSkyPolies;				// 0x100529ec
extern int		g_nHardwareTriangles;		// 0x100529e8

// ICL allocates these globals from the bottom up, starting with g_SideAccept at 0x52cd0.
DVector		g_PrevLightScale(5.0f, 5.0f, 5.0f);	// 0x1005305c the light scale the tables were built for
TLVertex *g_VertexQ;
int			g_VertexQCount;					// 0x10053054
int g_VertexQSize;

StructBank	g_SkyClipperBank;				// 0x10053034
DECLARE_STRUCTBANK(g_PolyQBank) // OURS name; native24-byte queued-poly allocator, original Linux g_PolyQBank.
StructBank	g_TextureQBank;					// 0x10052ffc
TextureQ_t		*g_LMQHead;						// 0x10052ff8
TextureQ_t	*g_GouraudQHead;				// 0x10052ff4
PolyQ_t		*g_FlatQHead;					// 0x10052ff0
uint8		g_LightScaleMaps[3][256];		// 0x10052cf0 the global light scale as byte lookup tables (r, g, b)

int			g_bGouraudFullbrites;			// 0x10052cec
PolyFn		g_PanningSkyFn;					// 0x10052ce8
PolyFn		g_LightmapFn;					// 0x10052ce4
PolyFn		g_FlatFn;						// 0x10052ce0
PolyFn		g_GouraudFn;					// 0x10052cdc
int g_nRendersSinceClear;	// 0x10052cd8 (glx.ren name: RenderScene counts the scenes since the last Clear)
static int			g_SideAccept[2];				// 0x10052cd0 which poly sides the BSP walk accepts

extern int			g_bLightSaturateInitted;
extern float		g_CV_OldLightSaturate;
extern int			g_bWarbleScaleInitted;
extern float		g_CurrentWarbleScale;
extern uint32		g_CloudMapSize[2];
extern uint32		g_CloudMapMask[2];
extern SharedTexture	*g_pLastCloudMap;

void	r_QueueGouraudPoly(WorldPoly_t *pPoly);		// 0x10022a20
void	r_QueuePanningSkyPoly(WorldPoly_t *pPoly);	// 0x1000ab60
void	r_DrawLMDualPass(WorldPoly_t *pPoly);			// 0x1000cb80
void	r_QueueLMSinglePass(WorldPoly_t *pPoly);		// 0x1003dfe0
#include "r_world_geometry.h"

#include "3d_ops.h"
#include "matrix_ops.h"

#ifdef D3D_SDK242
#include "d3d_worldpoly_verts.h"
// Same camera and projection helpers as lm_dualpass.cpp.
inline void r_TransformPoint(TLVertex *pVert, ViewParams_t *pParams)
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

#else
#include "d3d_poly_vertices.h"
// OURS: name for the separate B2 vertex-transform helper at 0x3b010.
#include "r_clip_transform.h"
#endif

#include "lt1_project_vertex.h"

// The frustum clippers and the flag dispatcher are the shared d3d_clipper.h bodies: B2 inlines d3d_ClipPolygon
// with all six clippers here (g_nClipTests is incremented six times in 0x17dc0); the SDK calls its external clippers.
#ifdef D3D_SDK242
#include "d3d_clipper.h"
// OURS adaptation of the SDK dispatcher in d3d_clipper.h, as in drawpanningskypoly.cpp.
// Keep both results before updating the caller. The count is read first in this spelling.
static inline int r_ClipFlatPoly(uint32 flags, TLVertex **ppVerts, int *pnVerts)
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

inline int r_FullSetupPoly3(TLVertex **ppVertices, int *pnVertices, ViewParams_t *pParams, int unused)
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
        r_TransformPoint(pVert, pParams);
        ++pVert;
    }

    if(!r_ClipFlatPoly(g_ClipMask, ppVertices, pnVertices))
        return 0;

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        ProjectVertexToScreen(pVert, pParams);
        ++pVert;
    }
    return 1;
}

#else
#include "r_full_setup.h"
#endif

// Draw-state helpers (d3d.ren 2.1 0x16700..0x169d2 and 0x190d0; SDK 24.2a 0x17cf0..0x17f8f, 0x18a00, 0x18b10): texture
// unbind, 2D texture blend states, translucent object states, the TLVertex queue growth and the poly-list release.
void d3d_DisableTexture()
{
	if(g_CurTex[g_NormalTextureStage])
	{
		g_pD3DDevice->SetTexture(0, 0);
		g_CurTex[g_NormalTextureStage] = 0;
	}
}

void d3d_SetTextureStates2D()
{
	if(g_CV_UseDX6Commands)
	{
		SETTSS(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
		SETTSS(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		SETTSS(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
		SETTSS(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
		SETTSS(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		SETTSS(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
	}
	else
	{
		SETRS(D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_MODULATEALPHA);
	}
}

void d3d_SetTranslucentObjectStates()
{
	SETRS(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
	SETRS(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
	SETRS(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
	SETRS(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
}

void d3d_UnsetTranslucentObjectStates(int bChangeZ)
{
	SETRS(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
	if(bChangeZ)
		SETRS(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
}

// Grow the TLVertex scratch buffer to nVertices (the old contents are kept).
int r_SizeVertexQ(int nVertices)
{
	TLVertex *pNew;

	pNew = (TLVertex*)dalloc(nVertices * sizeof(TLVertex));
	if(!pNew)
		return 0;

	memcpy(pNew, g_VertexQ, g_VertexQSize * sizeof(TLVertex));
	if(g_VertexQ)
		dfree(g_VertexQ);

	g_VertexQ = pNew;
	g_VertexQSize = nVertices;
	return 1;
}

// r_QueueFlatPoly (0x169e0) and r_CalcFillInfo (d3d.ren 2.1 0x16a40): the ShowFillInfo mode sums the screen area of
// each polygon's fan (twice for lightmapped ones) into g_TriAreaDrawn, then queues it flat. Queue allocation is not
// checked.
// B2 r_QueueFlatPoly [169e0,16a3f) precedes r_CalcFillInfo in this unit: r_CalcFillInfo calls it
// through its -Qip register entry (0x17d65 -> 0x169e4).
void r_QueueFlatPoly(WorldPoly_t *poly)
{
 PolyQ_t *entry=(PolyQ_t *)sb_Allocate(&g_PolyQBank);
 entry->m_pPoly=poly;
 entry->m_pNext=g_FlatQHead;
 entry->m_ClipMask=g_ClipMask;
 g_FlatQHead=entry;
}

#ifndef D3D_SDK242

float r_CalcDoubleArea(TLVertex *pA, TLVertex *pB, TLVertex *pC);

void r_CalcFillInfo(WorldPoly_t *pPoly)
{
    TLVertex localVertices[30];               // target passes 30 to its local array helper.
    int nVertices = pPoly->m_nVertices;
    TLVertex *pVertices = localVertices, *pOut;
    SPolyVertex *pSource;
    WORD n, i;
    float doubledArea;

    pSource = pPoly->m_Vertices;
    pOut = localVertices;
    // WORD counters (B2 masks them to 16 bits); the doubled area accumulates in a float local (spilled as qword).
    for(n = (WORD)nVertices; n > 0; --n)
    {
        VEC_COPY(pOut->m_Vec, *pSource->m_pPoint);
        ++pSource;
        ++pOut;
    }

    if(r_FullSetupPoly3(&pVertices, &nVertices, &g_ViewParams, 0))
    {
        doubledArea = 0.0f;
        for(i = 0; i < nVertices-2; ++i)
            doubledArea += r_CalcDoubleArea(pVertices, &pVertices[i+1], &pVertices[i+2]);
        // The doubling stays in line in B2 (an early skip; a plain if-block is laid out of line).
        if(!(pPoly->m_pSurface->m_Flags & SURF_LIGHTMAP))
            goto Halve;
        doubledArea += doubledArea;
Halve:
        g_TriAreaDrawn += doubledArea * 0.5f;

        r_QueueFlatPoly(pPoly);
    }
}

// OURS name: twice the signed screen area of a fan triangle (B2 0x17d8c, a global function: its in-unit caller uses
// the -Qip register entry, 0x17d80 is the stack-to-register stub).
float r_CalcDoubleArea(TLVertex *pA, TLVertex *pB, TLVertex *pC)
{
    return pA->m_Vec.x*pB->m_Vec.y - pB->m_Vec.x*pA->m_Vec.y +
           pA->m_Vec.y*pC->m_Vec.x - pA->m_Vec.x*pC->m_Vec.y +
           pC->m_Vec.y*pB->m_Vec.x - pC->m_Vec.x*pB->m_Vec.y;
}

#else
// The target's call at 0x17d16 passes (fan origin, next, next+1) in EAX/EDX/ECX.
// It returns the signed doubled 2D area; winding is preserved.
static double r_CalcDoubleArea(TLVertex *pA, TLVertex *pB, TLVertex *pC)
{
    return (double)pA->m_Vec.x * (double)pB->m_Vec.y - (double)pB->m_Vec.x * (double)pA->m_Vec.y +
           (double)pA->m_Vec.y * (double)pC->m_Vec.x - (double)pA->m_Vec.x * (double)pC->m_Vec.y +
           (double)pC->m_Vec.y * (double)pB->m_Vec.x - (double)pC->m_Vec.x * (double)pB->m_Vec.y;
}

void r_CalcFillInfo(WorldPoly_t *pPoly)
{
    TLVertex localVertices[30];               // target passes 30 to its local array helper.
    TLVertex *pVertices = localVertices;
    TLVertex *pClipOut = g_pClipVerts;
    TLVertex *unusedNear, *unusedLeft, *unusedTop, *unusedRight, *unusedBottom, *unusedFar;
    int nVertices = (int)pPoly->m_nVertices;
    int i;

    for(i=0; i<nVertices; ++i)
        localVertices[i].m_Vec = *pPoly->m_Vertices[i].m_pPoint;

    if(g_ClipMask)
    {
        for(i=0; i<nVertices; ++i)
        {
            MatVMul_InPlace(&g_ViewParams.m_mView, &pVertices[i].m_Vec);
        }

        if((g_ClipMask & 1) && !ClipNear((TLVertex *)&unusedNear,pVertices,nVertices,pClipOut)) return;
        if((g_ClipMask & 4) && !ClipLeft((TLVertex *)&unusedLeft,pVertices,nVertices,pClipOut)) return;
        if((g_ClipMask & 8) && !ClipTop((TLVertex *)&unusedTop,pVertices,nVertices,pClipOut)) return;
        if((g_ClipMask & 0x10) && !ClipRight((TLVertex *)&unusedRight,pVertices,nVertices,pClipOut)) return;
        if((g_ClipMask & 0x20) && !ClipBottom((TLVertex *)&unusedBottom,pVertices,nVertices,pClipOut)) return;
        if((g_ClipMask & 2) && !ClipFar((TLVertex *)&unusedFar,pVertices,nVertices,pClipOut)) return;

        for(i=0; i<nVertices; ++i)
            ProjectVertexToScreen(pVertices+i, &g_ViewParams);
    }
    else
    {
        for(i=0; i<nVertices; ++i)
            pVertices[i].rhw = MatVMul_InPlace_H(&g_ViewParams.m_FullTransform, &pVertices[i].m_Vec);
    }

    {
        double doubledArea = 0.0;
        for(i=0; i<nVertices-2; ++i)
            doubledArea += r_CalcDoubleArea(pVertices,pVertices+i+1,pVertices+i+2);
        if(pPoly->m_pSurface->m_Flags & SURF_LIGHTMAP)
            doubledArea += doubledArea;
        g_TriAreaDrawn = (float)((double)g_TriAreaDrawn + doubledArea * (double)0.5f);
    }

    r_QueueFlatPoly(pPoly);
}
#endif

// Transform/clip/project and draw a flat vertex fan (inlined; its address-taken parameters are the frame
// homes the clip writes back to).
inline void r_FinalDrawPoly(TLVertex *pVerts, int nVerts)
{
    if(r_FullSetupPoly3(&pVerts, &nVerts, &g_ViewParams, 0))
    {
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,D3DFVF_TLVERTEX,pVerts,nVerts,(D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT | D3DDP_DONOTUPDATEEXTENTS));
        ++g_nWorldPoliesDrawn;
    }
}
void r_ReallyDrawFlatPoly(WorldPoly_t *pPoly)
{
    SPolyVertex *pSource;
    int nSource, nRemaining;
    TLVertex vertices[40];
    TLVertex *pCur;
    uint32 color=g_CV_ShowSplits ? (uint32)pPoly : (uint32)pPoly->m_pSurface;
#ifndef D3D_SDK242
    d3d_DisableTexture();
#endif
    r_GetPolyVertices(pPoly, &pSource, &nSource);
    pCur=vertices;
    nRemaining=nSource;
    while(nRemaining>0)
    {
        VEC_COPY(pCur->m_Vec, *pSource->m_pPoint);
        pCur->color=color;
        ++pCur;
        ++pSource;
        --nRemaining;
    }
    g_nHardwareTriangles += nSource-2;
    r_FinalDrawPoly(vertices, nSource);
}

// d3d.ren 2.1 0x190d0: give a queue's entries back to the bank.
void r_FreePolyList(PolyQ_t *pEntry)
{
	PolyQ_t *pNext;

	while(pEntry)
	{
		pNext = pEntry->m_pNext;
		sb_Free(&g_PolyQBank, pEntry);
		pEntry = pNext;
	}
}

void	r_DrawDualLMPolies();							// 0x1000fb40
void	r_DrawLMPolies();					// 0x1003da30
void	r_UnsetSinglePassLMStates();				// 0x1003e190
void	d3d_SetDualPassLMStates();					// 0x1001d170 (empty; folded with d3d_SetSoftSky)
void	d3d_UnsetDualPassLMStates();				// 0x1001d170 (empty; folded with d3d_SetSoftSky)
void	r_SetGouraudStates(WorldDrawMode mode);			// 0x100240e0 (drawgouraudpoly.cpp; glx.ren: r_SetGouraudStates)
void	r_DrawGouraudPolies();						// 0x10024160
void	r_UnsetGouraudStates();					// 0x10024130 (drawgouraudpoly.cpp; glx.ren: r_UnsetGouraudStates)
void	r_InitSaturateTable(float saturate);		// 0x100369d0
void	r_SetupWarbleTable();						// 0x10012a60
void	r_InitLitPolyList();						// 0x100135b0
void	r_ClearLitPolyList();						// 0x100134c0
void	r_InitSkyClipperPolies();					// 0x1002e450
void	r_TermSkyClipperPolies();					// 0x1002cdd0
void	r_TagVisibleLeaves();						// 0x10040720
void	r_DrawCommonTerm();							// 0x10013520

#define CLIP_TABLE_VERTS	300			// (ours) the clipper's output vertices r_InitFrame points g_pClipVerts at

static void r_SetPolyFunctions(WorldDrawMode mode)
{
#ifdef D3D_SDK242
	// SDK 24.2a: the lightmap queue is chosen first, and one-pass mode leaves the panning-sky queue alone.
	if(g_bSinglePassLM)
		g_LightmapFn = r_QueueLMSinglePass;
	else
		g_LightmapFn = r_DrawLMDualPass;
	g_GouraudFn = r_QueueGouraudPoly;
	g_FlatFn = r_QueueFlatPoly;
	g_PanningSkyFn = r_QueuePanningSkyPoly;
#else
	g_GouraudFn = r_QueueGouraudPoly;
	g_FlatFn = r_QueueFlatPoly;
	g_PanningSkyFn = r_QueuePanningSkyPoly;
	if(g_bSinglePassLM)
		g_LightmapFn = g_PanningSkyFn = r_QueueLMSinglePass;
	else
		g_LightmapFn = r_DrawLMDualPass;
#endif

	if(g_CV_ShowFillInfo)
	{
		g_FlatFn = g_GouraudFn = g_LightmapFn = g_PanningSkyFn = r_CalcFillInfo;
	}
	else if(g_CV_DrawFlat)
	{
		g_FlatFn = g_GouraudFn = g_LightmapFn = g_PanningSkyFn = r_QueueFlatPoly;
	}
	else if(!g_CV_LightMap || !g_bLightmapCapable || !g_pWorldBsp->m_bLightmapped)
	{
		g_PanningSkyFn = g_LightmapFn = r_QueueGouraudPoly;
}

	if(mode == WORLDDRAW_BACKSIDE)
		g_PanningSkyFn = g_LightmapFn = r_QueueGouraudPoly;

	if(!g_pPanningSkyInfo->m_pCloudMap)
		g_PanningSkyFn = r_QueueGouraudPoly;
}

#ifdef D3D_SDK242
#define r_DisableTexture	d3d_DisableTexture
#else
static void r_DisableTexture()	// (2.1: a second copy of d3d_DisableTexture, local to the unit)
{
	if(g_CurTex[g_NormalTextureStage])
	{
		g_pD3DDevice->SetTexture(0, 0);
		g_CurTex[g_NormalTextureStage] = 0;
	}
}
#endif

// SIBLING_SYMBOL: Shogo Mac r_DrawFlatPolies calls r_DrawFlatPolyList.
static void r_DrawFlatPolyList(PolyQ_t *pList)
	{
	PolyQ_t *pCur, *pNext;

	for(pCur=pList; pCur; pCur=pNext)
	{
		pNext = pCur->m_pNext;
		g_ClipMask = pCur->m_ClipMask;
		r_ReallyDrawFlatPoly(pCur->m_pPoly);
		sb_Free(&g_PolyQBank, pCur);
}

	}

void r_DrawFlatPolies()
{
	r_DrawFlatPolyList(g_FlatQHead);
	g_FlatQHead = 0;
}

static void r_DrawLightAddPoly(DVector *pAdd)
{
	TLVertex verts[6];
	TLColor color;

	if(!g_CV_LightAddPoly || !g_bLightAddPolyCapable)
		return;

	if(pAdd->x < 0.001f && pAdd->y < 0.001f && pAdd->z < 0.001f)
		return;

	color.r = (uint8)(pAdd->x * 255.0f);
	color.g = (uint8)(pAdd->y * 255.0f);
	color.b = (uint8)(pAdd->z * 255.0f);

	// OURS: per-vertex XY spelling; original source text is unknown.
	verts[0].m_Vec.x = (float)g_ViewParams.m_Rect[0];
	verts[0].m_Vec.y = (float)g_ViewParams.m_Rect[1];
	verts[1].m_Vec.x = (float)g_ViewParams.m_Rect[2];
	verts[1].m_Vec.y = (float)g_ViewParams.m_Rect[1];
	verts[2].m_Vec.x = (float)g_ViewParams.m_Rect[2];
	verts[2].m_Vec.y = (float)g_ViewParams.m_Rect[3];
	verts[3].m_Vec.x = (float)g_ViewParams.m_Rect[0];
	verts[3].m_Vec.y = (float)g_ViewParams.m_Rect[1];
	verts[4].m_Vec.x = (float)g_ViewParams.m_Rect[2];
	verts[4].m_Vec.y = (float)g_ViewParams.m_Rect[3];
	verts[5].m_Vec.x = (float)g_ViewParams.m_Rect[0];
	verts[5].m_Vec.y = (float)g_ViewParams.m_Rect[3];
	verts[5].color = verts[4].color = verts[3].color = verts[2].color = verts[1].color = verts[0].color = color.packed;

	if(g_CurTex[g_NormalTextureStage])
	{
		g_pD3DDevice->SetTexture(0, 0);
		g_CurTex[g_NormalTextureStage] = 0;
}

	if(g_CV_FogEnable)
		SETRS(D3DRENDERSTATE_FOGENABLE, FALSE);

	SETRS(D3DRENDERSTATE_ZENABLE, FALSE);
	SETRS(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
	SETRS(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
	SETRS(D3DRENDERSTATE_SRCBLEND, D3DBLEND_ONE);
	SETRS(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE);
	g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, verts, 6, D3DDP_DONOTCLIP);
	SETRS(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
	SETRS(D3DRENDERSTATE_ZENABLE, g_bZBufferEnable);
	SETRS(D3DRENDERSTATE_ZWRITEENABLE, TRUE);

	if(g_CV_FogEnable)
		SETRS(D3DRENDERSTATE_FOGENABLE, TRUE);
}

inline void Transpose16(D3DMATRIX *out,
	float m00, float m01, float m02, float m03,
	float m10, float m11, float m12, float m13,
	float m20, float m21, float m22, float m23,
	float m30, float m31, float m32, float m33)
{
	out->_11 = m00; out->_12 = m10; out->_13 = m20; out->_14 = m30;
	out->_21 = m01; out->_22 = m11; out->_23 = m21; out->_24 = m31;
	out->_31 = m02; out->_32 = m12; out->_33 = m22; out->_34 = m32;
	out->_41 = m03; out->_42 = m13; out->_43 = m23; out->_44 = m33;
}
void d3d_Clear(LTRect *pRect, uint32 flags)
{
	D3DRECT rect;
	DWORD d3dFlags;

	if(!g_pD3DViewport)
		return;

	rect.x1 = pRect->left;
	rect.y1 = pRect->top;
	rect.x2 = pRect->right;
	rect.y2 = pRect->bottom;

	d3dFlags = 0;
	if(flags & CLEARSCREEN_RENDER)
		d3dFlags = D3DCLEAR_ZBUFFER;
	if(flags & CLEARSCREEN_SCREEN)
		d3dFlags |= D3DCLEAR_TARGET;

	g_pD3DViewport->Clear(1, &rect, d3dFlags);
	g_nRendersSinceClear = 0;
}

void r_StartDrawWorld(WorldDrawMode mode)
{
	r_SetPolyFunctions(mode);

	if(mode == WORLDDRAW_BACKSIDE)
	{
		g_SideAccept[0] = g_SideAccept[1] = TRUE;
	}
	else
	{
		g_SideAccept[0] = FALSE;
		g_SideAccept[1] = TRUE;
	}

	if(g_bGouraudFullbriteCapable)
	{
		if(mode == WORLDDRAW_BACKSIDE)
			g_bGouraudFullbrites = FALSE;
		else
			g_bGouraudFullbrites = TRUE;
	}
	else
	{
		g_bGouraudFullbrites = FALSE;
	}

	if(g_bSinglePassLM)
		r_SetSinglePassLMStates();
	else
		d3d_SetDualPassLMStates();
}

void r_EndDrawWorld(WorldDrawMode mode)
{
	r_DrawPanningSkyPolies();

	if(g_bSinglePassLM)
		r_DrawLMPolies();
	else
		r_DrawDualLMPolies();

	if(g_bSinglePassLM)
		r_UnsetSinglePassLMStates();
	else
		d3d_UnsetDualPassLMStates();

	if(g_GouraudQHead)
	{
		r_SetGouraudStates(mode);
		r_DrawGouraudPolies();
		r_UnsetGouraudStates();
	}

	if(g_FlatQHead)
	{
		r_DisableTexture();
		r_DrawFlatPolies();
	}
}

void d3d_ConvertMatrix(DMatrix *pSrc, D3DMATRIX *pOut)
{
	Transpose16(pOut,
		pSrc->m[0][0], pSrc->m[0][1], pSrc->m[0][2], pSrc->m[0][3],
		pSrc->m[1][0], pSrc->m[1][1], pSrc->m[1][2], pSrc->m[1][3],
		pSrc->m[2][0], pSrc->m[2][1], pSrc->m[2][2], pSrc->m[2][3],
		pSrc->m[3][0], pSrc->m[3][1], pSrc->m[3][2], pSrc->m[3][3]);
}
void d3d_SetD3DTransformStates()
{
	D3DMATRIX mat;

	mat._11 = 1.0f; mat._12 = 0.0f; mat._13 = 0.0f; mat._14 = 0.0f;
	mat._21 = 0.0f; mat._22 = 1.0f; mat._23 = 0.0f; mat._24 = 0.0f;
	mat._31 = 0.0f; mat._32 = 0.0f; mat._33 = 1.0f; mat._34 = 0.0f;
	mat._41 = 0.0f; mat._42 = 0.0f; mat._43 = 0.0f; mat._44 = 1.0f;
	g_pD3DDevice->SetTransform(D3DTRANSFORMSTATE_WORLD, &mat);

	d3d_ConvertMatrix(&g_ViewParams.m_mView, &mat);
	g_pD3DDevice->SetTransform(D3DTRANSFORMSTATE_VIEW, &mat);

	d3d_ConvertMatrix(&g_ViewParams.m_mProjection, &mat);
	g_pD3DDevice->SetTransform(D3DTRANSFORMSTATE_PROJECTION, &mat);
}

// The intensity (grey level) of the cloud map texture of the panning sky, rebuilt when the texture changes.
static void r_UpdateCloudMapIntensity()
{
	SharedTexture *pCloudMap;
	TextureData_t *pData;
	TextureMipData (*pMip)[4];
	uint32 unused, x, y;
	uint8 *pSrcLine, *pDestLine, *pSrc, *pDest;
	DEPalette_t *pPalette;

	if(g_pLastCloudMap == g_pPanningSkyInfo->m_pCloudMap)
		return;

	g_pLastCloudMap = 0;
	if(g_pCloudMapIntensity)
	{
		dfree(g_pCloudMapIntensity);
		g_pCloudMapIntensity = 0;
	}

	pCloudMap = g_pPanningSkyInfo->m_pCloudMap;
	if(!pCloudMap)
		return;

	pData = (TextureData_t*)g_pStruct->GetTexture(pCloudMap, &unused);
	if(!pData)
		return;

	pMip = (TextureMipData (*)[4])&pData->m_Mips;
	g_pCloudMapIntensity = (uint8*)dalloc((*pMip)[0].m_Width * (*pMip)[0].m_Height);
	if(g_pCloudMapIntensity)
		{
		pDestLine = g_pCloudMapIntensity;
		pSrcLine = (*pMip)[0].m_Data;
		y = (*pMip)[0].m_Height;
		while(y--)
			{
			pSrc = pSrcLine;
			pDest = pDestLine;
			x = (*pMip)[0].m_Width;
			while(x--)
			{
				pPalette = pData->m_pPalette;
				*pDest++ = (uint8)(((int)pPalette->m_Colors[*pSrc][1] + (int)pPalette->m_Colors[*pSrc][2] +
					(int)pPalette->m_Colors[*pSrc][3]) / 3);
				pSrc++;
			}

			pDestLine += (*pMip)[0].m_Width;
			pSrcLine += (*pMip)[0].m_Pitch;
	}
}

	g_CloudMapSize[0] = (*pMip)[0].m_Width;
	g_CloudMapSize[1] = (*pMip)[0].m_Height;
	g_CloudMapMask[0] = (*pMip)[0].m_Width - 1;
	g_CloudMapMask[1] = (*pMip)[0].m_Height - 1;
	g_pLastCloudMap = g_pPanningSkyInfo->m_pCloudMap;
	g_pStruct->FreeTexture(g_pPanningSkyInfo->m_pCloudMap);
	}

#define LTDIFF(a, b)	((a) < (b) ? (b) - (a) : (a) - (b))		// (ours)

int d3d_RenderScene(SceneDesc_t *pDesc)
{
	Counter cnt;
	TLVertex clipVerts[CLIP_TABLE_VERTS];
	uint32 i, val, step;
	uint8 *pMap;
	DObject **pCur, **pEnd;
	DObject *pObject;
	int type, j, nObjects;
	DObject **pList;
	void (*fn)(DObject *pObject);

	if(!pDesc || !g_pBackBuffer || !g_pD3DDevice || !g_pDirectDraw || !g_bIn3D)
		return 0;

	if(g_bInOptimized2D)
	{
		AddDebugMessage(0, "Error: tried to render 3D while in optimized 2D mode.");
		return 0;
	}

	if(g_pBackBuffer->IsLost() == DDERR_SURFACELOST)
	{
		if(g_pBackBuffer->Restore() == DD_OK)
	{
			g_pOffscreen->Restore();
			g_pZBuffer->Restore();
			d3d_FreeAllTextures();
		}
	}

	if(!g_bLightSaturateInitted || g_CV_LightSaturate != g_CV_OldLightSaturate)
	{
		r_InitSaturateTable(g_CV_LightSaturate);
		g_bLightSaturateInitted = 1;
		g_CV_OldLightSaturate = g_CV_LightSaturate;
	}

	g_EnvUAdd = g_CV_EnvPanSpeed * pDesc->m_Pos.x + 0.5f;
	g_EnvVAdd = g_CV_EnvPanSpeed * pDesc->m_Pos.z + 0.5f;
	g_EnvUScale = g_EnvVScale = (1.0f / 254.0f) / g_CV_EnvScale;

	if(r_InitFrame(pDesc, clipVerts))
	{
		r_UpdateCloudMapIntensity();

		if(LTDIFF(g_GlobalLightScale.x, g_PrevLightScale.x) > 0.001f ||
			LTDIFF(g_GlobalLightScale.y, g_PrevLightScale.y) > 0.001f ||
			LTDIFF(g_GlobalLightScale.z, g_PrevLightScale.z) > 0.001f)
	{
			pMap = g_LightScaleMaps[0];
			step = (uint32)(g_GlobalLightScale.x * 65536.0f);
			val = 0;
			i=256;
			while(i--)
			{
				*pMap++ = (uint8)(val >> 16);
				val += step;
			}

			pMap = g_LightScaleMaps[1];
			step = (uint32)(g_GlobalLightScale.y * 65536.0f);
			val = 0;
			i=256;
			while(i--)
			{
				*pMap++ = (uint8)(val >> 16);
				val += step;
			}

			pMap = g_LightScaleMaps[2];
			step = (uint32)(g_GlobalLightScale.z * 65536.0f);
			val = 0;
			i=256;
			while(i--)
			{
				*pMap++ = (uint8)(val >> 16);
				val += step;
			}

			g_PrevLightScale = g_GlobalLightScale;
		}

		g_LMQHead = 0;
		g_GouraudQHead = 0;
		g_FlatQHead = 0;
		g_VertexQCount = 0;
		g_pStruct->m_SceneMemory[1] = 0;
		g_pStruct->m_SceneMemory[0] = 0;

		SETRS(D3DRENDERSTATE_FILLMODE, g_CV_Wireframe ? D3DFILL_WIREFRAME : D3DFILL_SOLID);
		d3d_SetD3DTransformStates();
		r_InitObjectQueues();
		r_InitLitPolyList();
		r_InitSkyClipperPolies();
		d3d_ClearTextureUploadStats();

		if(g_CV_DrawEnable)
{
			if(g_pSceneDesc->m_DrawMode == DRAWMODE_OBJECTLIST)
	{
				pList = g_pSceneDesc->m_pObjectList;
				nObjects = g_pSceneDesc->m_ObjectListSize;
				for(j=0; j < nObjects; j++)
				{
					pObject = pList[j];
					if(pObject)
					{
						type = pObject->m_ObjectType;
						if(type >= 0 && type < NUM_OBJECTTYPES)
						{
							fn = g_ObjectHandlers[type].m_ProcessObjectFn;
							if(fn)
								fn(pObject);
	}
}
		}
	}
	else
	{
				r_StartDrawWorld(WORLDDRAW_NORMAL);
				r_TagVisibleLeaves();
				r_EndDrawWorld(WORLDDRAW_NORMAL);
			}

			cnt_StartCounter(&cnt);
			r_FlushObjectQueues();
			*g_pSceneDesc->m_pTicks_Render_Objects += cnt_EndCounter(&cnt);

			r_DrawLightAddPoly(&pDesc->m_GlobalLightAdd);
		}

		r_TermSkyClipperPolies();
		r_ClearLitPolyList();
		d3d_ShowTextureUploadStats();
		SETRS(D3DRENDERSTATE_FILLMODE, D3DFILL_SOLID);

		if(g_CV_ShowTextureCounts)
		{
			AddDebugMessage(0, "Texture changes: %d", g_nTextureChanges);
			AddDebugMessage(0, "Texture uploads: %d", g_nTextureUploads);
		}

		if(g_CV_ShowPolyCounts)
		{
			g_pStruct->CPrint("World Polies Processed: %d", g_nWorldPoliesProcessed);
			g_pStruct->CPrint("World Polies Drawn: %d", g_nWorldPoliesDrawn);
			g_pStruct->CPrint("Num Light Tests: %d", g_nLightTests);
			g_pStruct->CPrint("Num Lit Polies: %d (textured and uploaded: %d)", g_nLitPolies, g_nLightTextureUploads);
			g_pStruct->CPrint("Model triangles drawn: %d", g_nModelTrisDrawn);
			g_pStruct->CPrint("Particles drawn: %d", g_nParticlesDrawn);
			g_pStruct->CPrint("Num Clip Tests: %d", g_nClipTests);
			g_pStruct->CPrint("Visible Leaves: %d", g_nVisibleLeaves);
			g_pStruct->CPrint("Sky Portals: %d", g_nSkyPortals);
			g_pStruct->CPrint("Sky Polies (fragments): %d", g_nSkyPolies);
			g_pStruct->CPrint("Visible lights: %d, rejected: %d", g_nVisibleLights, g_nLightRejections);
			g_pStruct->CPrint("Texture upload saves: %d", g_nTextureUploadSaves);
			g_pStruct->CPrint("Triangles: %d", g_nHardwareTriangles);
		}

		if(g_CV_ShowFillInfo)
		{
			g_pStruct->CPrint("Tri area drawn: %.3f", g_TriAreaDrawn);
			g_pStruct->CPrint("Overdraw: %.3f", g_TriAreaDrawn / (float)((g_ViewParams.m_Rect[2] - g_ViewParams.m_Rect[0]) *
				(g_ViewParams.m_Rect[3] - g_ViewParams.m_Rect[1])));
		}
	}

	if(!g_bWarbleScaleInitted || g_CV_WarbleScale != g_CurrentWarbleScale)
	{
		AddDebugMessage(9, "Rebuilding warble table");
		r_SetupWarbleTable();
		g_bWarbleScaleInitted = 1;
		g_CurrentWarbleScale = g_CV_WarbleScale;
}

	g_ModelWarbleOffset += g_CV_WarbleSpeed * g_pSceneDesc->m_FrameTime;
	g_ModelWarbleBetween = (float)(g_ModelWarbleOffset - floor(g_ModelWarbleOffset));
	g_nRendersSinceClear++;
	return 0;
}

void r_DrawTerm()
{
	r_DrawCommonTerm();
	sb_Term(&g_SkyClipperBank);
	sb_Term(&g_TextureQBank);
	sb_Term(&g_PolyQBank);
	if(g_VertexQ)
	{
		dfree(g_VertexQ);
		g_VertexQ = 0;
	}
}

void r_DrawInit()
{
	r_DrawCommonInit();
	sb_Init(&g_SkyClipperBank, 0x100, 0x10);
	sb_Init(&g_TextureQBank, 0xc, 0x64);
	sb_Init2(&g_PolyQBank, 0x18, 0x80, 0x300);
	g_VertexQ = 0;
}

#ifdef D3D_SDK242
// OURS name and provisional TU with the scene caller. SDK r_InitFrame passes the camera
// position and ignores the result. The target at 0x364f0 returns 1 unconditionally.
// Other callbacks share its bytes. The original source identity is uncertain.
int r_FramePosition(DVector *position)
{
    return 1;
}
#endif

#if defined(RENDERER_D3D) && !defined(D3D_SDK242)
void d3d_NullPreFrameCallback() {}
#endif
