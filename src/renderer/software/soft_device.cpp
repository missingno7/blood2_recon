// The software renderer implements 3D and optimized 2D modes as flags.
// Its world context is a plain allocation and its sky is six texture pointers.
#include "r_slots.h"
#include "r_world_bsp.h"
#include "r_world_geometry.h"

struct SharedTexture;

// The world as the renderer sees it (docs/seed_pass/renderer.md A07; only the members CreateContext uses are typed,
// names ours).


struct WorldVertex					// 16 bytes (the position and one more dword, not used here)
{
	DVector		m_Vec;
	uint32		m_Unknown0c;
};

struct WorldData
{
	WorldBsp_t	*m_pWorldBsp;		// +0x00
};

struct MainWorld
{
	uint32		m_Unknown00;
	WorldBsp_t	*m_pWorldBsp;		// +0x04
	uint32		m_Unknown08[38];
	WorldData	**m_WorldModels;	// +0xa0
	uint32		m_nWorldModels;		// +0xa4
};

struct RenderContextInit_t
{
	MainWorld	*m_pMainWorld;
};

// The software renderer's context (0x430 bytes; LithTech SDK 24.2a: 0x434 with a member at +0x10 that CreateContext
// sets to 1, as in d3d.ren): the six polygons of the sky box with their surfaces, planes and vertices.
struct RenderContext_t
{
	uint32		m_Unknown00[2];
	MainWorld	*m_pMainWorld;		// +0x08
	WORD		m_CurFrameCode;		// +0x0c
#ifdef D3D_SDK242
	int			m_Unknown10;		// SDK 24.2a only
#endif
	WorldPoly_t	*m_SkyPolies[6];	// +0x10
	Surface		m_SkySurfaces[6];	// +0x28
	LightmapPlane		m_SkyPlanes[6];		// +0x250
	WorldVertex	m_SkyVertices[24];	// +0x2b0 (4 per polygon)
};

extern SharedTexture	*g_pSoftSkyTextures[6];		// soft.ren 0x10040020 (ours)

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
	memcpy(g_pSoftSkyTextures, ppTextures, sizeof(g_pSoftSkyTextures));
}

// The software renderer draws the world with one intensity per vertex: the red channel gets the vertex colour's
// brightness with the native weights 0.2968 / 0.585 / 0.109. Shogo calls this helper r_ConvertBSPLight.
// Retail inlines it into CreateContext for the main BSP and every world model.
static void r_ConvertBSPLight(WorldBsp_t *pBsp)
{
	uint32 i, j;
	WorldPoly_t *pPoly;
	SPolyVertex *pVert;
	uint32 r, g, b;

	for(i=0; i < pBsp->m_nPolies; i++)
	{
		pPoly = pBsp->m_ppPolies[i];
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
	WorldVertex *pSkyVert;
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
	pContext->m_Unknown10 = 1;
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
