// Shutdown, world context and state functions of the software renderer.
// File name OURS. Shogo Mac puts these functions before the end of soft_draw.cpp.

#include "r_slots.h"
#include "r_world_bsp.h"
#include "r_world_geometry.h"
#include "d3d_render_context.h"
#include <stdlib.h>
#include "soft_scanline.h"
#include "r_object_queues.h"
#include "StdLithDefs.h"
#include "struct_bank.h"

int g_ZPitch;
uint32 *g_ZBuffer;
int g_bIn3D, g_bInOptimized2D;
SharedTexture *g_SoftSkyTextures[6];

extern StructBank g_SLEdgeStructBank, g_SLPolygonStructBank;
void d3d_FreePaletteTables();
void r_DrawCommonTerm();
void r_TermTagNodes();

void r_InternalTermExtra()
{
    if(g_ZBuffer)
    {
        free(g_ZBuffer);
        g_ZBuffer = 0;
    }
    g_ZPitch = 0;
    d3d_FreePaletteTables();
}

void r_TermExtra()
{
    r_TermObjectModules();
    r_DrawCommonTerm();
    r_TermTagNodes();
    if(g_pEdgeTable)
    {
        g_pEdgeTable->Term();
        delete g_pEdgeTable;
        g_pEdgeTable = 0;
    }
    sb_Term(&g_DLinkBank);
    sb_Term(&g_SLEdgeStructBank);
    sb_Term(&g_SLPolygonStructBank);
}

void d3d_DeleteContext(RenderContext_t *pContext)
{
	if(pContext)
		dfree(pContext);
}

int d3d_GetInfoFlags()
{
	return 0;
}

int d3d_Start3D()
{
	if(g_bIn3D)
		return 0;

	g_bIn3D = 1;
	return 1;
}

int d3d_End3D()
{
	if(!g_bIn3D)
		return 0;

	g_bIn3D = 0;
	return 1;
}

DBOOL d3d_IsIn3D()
{
	return g_bIn3D;
}

int d3d_StartOptimized2D()
{
	g_bInOptimized2D = 1;
	return 1;
}

void d3d_EndOptimized2D()
{
	g_bInOptimized2D = 0;
}

DBOOL d3d_IsInOptimized2D()
{
	return g_bInOptimized2D;
}

void d3d_SetSoftSky(SharedTexture **ppTextures)
{
	memcpy(g_SoftSkyTextures, ppTextures, sizeof(g_SoftSkyTextures));
}

// The software renderer draws the world with one intensity per vertex: the red channel gets the vertex colour's
// brightness with the native weights 0.2968 / 0.585 / 0.109. Shogo calls this helper r_ConvertBSPLight.
// Retail inlines it into CreateContext for the main BSP and every world model.
void r_ConvertBSPLight(WorldBsp_t *pBsp)
{
	uint32 i, j;
	WorldPoly_t *pPoly;
	SPolyVertex *pVert;
	uint32 r, g, b;

	for(i=0; i < pBsp->m_nPolies; i++)
	{
		pPoly = pBsp->m_Polies[i];
		for(j=0; j < pPoly->m_nVertices; j++)
		{
			pVert = &pPoly->m_Vertices[j];
			r = pVert->ours_Color.r;
			g = pVert->ours_Color.g;
			b = pVert->ours_Color.b;
			pVert->ours_Color.r = (uint8)(uint32)((r*0.2968 + g*0.585) + b*0.109);
		}
	}
}

RenderContext_t* d3d_CreateContext(RenderContextInit_t *pInit)
{
	RenderContext_t *pContext;
	SPolyVertex *pVert;
	WorldPoint_t *pSkyVert;
	uint32 i, j;

	pContext = (RenderContext_t*)dalloc_z(sizeof(RenderContext_t));
	if(!pContext)
		return 0;

	r_ConvertBSPLight(pInit->m_pMainWorld->m_pWorldBsp);
	for(i=0; i < pInit->m_pMainWorld->m_nWorldModels; i++)
		r_ConvertBSPLight(pInit->m_pMainWorld->m_WorldModels[i]->m_pWorldBsp);

	pContext->m_pMainWorld = pInit->m_pMainWorld;
	pContext->m_CurFrameCode = 0xFFFF;
#ifdef D3D_SDK242
	pContext->m_PositionPending = 1;
#endif

	// The sky box polygons.
	pSkyVert = pContext->m_SkyVertices;
	for(i=0; i < 6; i++)
	{
		pContext->m_SkyPolies[i] = (WorldPoly_t*)dalloc_z(sizeof(WorldPoly_t) + sizeof(SPolyVertex)*3);
		if(pContext->m_SkyPolies[i])
		{
			pContext->m_SkyPolies[i]->m_nVertices = 4;
			WorldPoly_t *pPoly = pContext->m_SkyPolies[i];
			for(j=0; j < 4; j++)
			{
				pVert = &pPoly->m_Vertices[j];
				pVert->m_pPoint = &pSkyVert++->m_Vec;
				pVert->ours_Color.r = pVert->ours_Color.g = pVert->ours_Color.b = 255;
				pVert->m_V = 0.0f;
				pVert->m_U = 0.0f;
			}

			pContext->m_SkyPolies[i]->m_pSurface = &pContext->m_SkySurfaces[i];
			pContext->m_SkySurfaces[i].m_pPlane = &pContext->m_SkyPlanes[i];
		}
	}

	pContext->m_SkyPlanes[0].m_Normal.Init(1.0f, 0.0f, 0.0f);
	pContext->m_SkyPlanes[1].m_Normal.Init(-1.0f, 0.0f, 0.0f);
	pContext->m_SkyPlanes[2].m_Normal.Init(0.0f, 1.0f, 0.0f);
	pContext->m_SkyPlanes[3].m_Normal.Init(0.0f, -1.0f, 0.0f);
	pContext->m_SkyPlanes[4].m_Normal.Init(0.0f, 0.0f, 1.0f);
	pContext->m_SkyPlanes[5].m_Normal.Init(0.0f, 0.0f, -1.0f);
	return pContext;
}
