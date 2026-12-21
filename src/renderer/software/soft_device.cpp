// Blood II reconstruction -- LT1 software renderer: device-state slots (DeleteContext, GetInfoFlags, Start3D, End3D,
// IsIn3D, StartOptimized2D, EndOptimized2D, IsInOptimized2D, SetSoftSky, CreateContext). soft.ren 2.1 0x14280-0x146f6,
// LithTech SDK 24.2a 0x147b0-0x14c19. RESIDUE: CreateContext (vertex intensities of the world BSPs, the six sky box
// polygons) is UNPROVEN: the intensity loops and the frame match, the sky loop keeps a vertex counter where the
// binary iterates on the vertex pointer (docs/seed_pass/renderer_phase3.md).
// OURS: written from the binary (the software renderer keeps no Direct3D device: 3D and optimized 2D are flags, the
// context is a plain allocation, the sky is six texture pointers). DeleteContext, StartOptimized2D and EndOptimized2D
// are the shapes of the compiler pin (recon/renderer_pin/soft_slots.c); the start/end tests are `if(flag) return 0;`
// (Intel stores the tested value back on that path: soft.ren 0x142b9). Names: the RenderStruct slots (d3d_ prefix as
// in the D3D renderer, whose units soft.ren shares).
#include "r_slots.h"

struct SharedTexture;

// The world as the renderer sees it (docs/seed_pass/renderer.md A07; only the members CreateContext uses are typed,
// names ours).
struct SPolyVertex					// 0x18 bytes
{
	void		*m_pVertex;			// +0x00
	float		m_Unknown04[4];		// +0x04 (+0x04/+0x08 cleared for the sky polygons)
	uint8		m_B, m_G, m_R, m_A;	// +0x14 the vertex colour (B, G, R in memory)
};

struct WorldPoly
{
	uint32		m_Unknown00[4];
	struct Surface	*m_pSurface;	// +0x10
	uint32		m_Unknown14[11];
	WORD		m_nVertices;		// +0x40
	WORD		m_Unknown42;
	SPolyVertex	m_Vertices[1];		// +0x44 (allocated with the polygon)
};

struct WorldVertex					// 16 bytes (the position and one more dword, not used here)
{
	DVector		m_Vec;
	uint32		m_Unknown0c;
};

struct Plane						// 16 bytes
{
	DVector		m_Normal;
	float		m_Dist;
};

struct Surface						// 92 bytes
{
	uint32		m_Unknown00[19];
	Plane		*m_pPlane;			// +0x4c
	uint32		m_Unknown50[3];
};

struct WorldBsp
{
	uint32		m_Unknown00[19];
	WorldPoly	**m_Polies;			// +0x4c
	uint32		m_nPolies;			// +0x50
};

struct WorldData
{
	WorldBsp	*m_pWorldBsp;		// +0x00
};

struct MainWorld
{
	uint32		m_Unknown00;
	WorldBsp	*m_pWorldBsp;		// +0x04
	uint32		m_Unknown08[38];
	WorldData	**m_WorldModels;	// +0xa0
	uint32		m_nWorldModels;		// +0xa4
};

struct RenderContextInit
{
	MainWorld	*m_pMainWorld;
};

// The software renderer's context (0x430 bytes; LithTech SDK 24.2a: 0x434 with a member at +0x10 that CreateContext
// sets to 1, as in d3d.ren): the six polygons of the sky box with their surfaces, planes and vertices.
struct RenderContext
{
	uint32		m_Unknown00[2];
	MainWorld	*m_pMainWorld;		// +0x08
	WORD		m_CurFrameCode;		// +0x0c
#ifdef D3D_SDK242
	int			m_Unknown10;		// SDK 24.2a only
#endif
	WorldPoly	*m_SkyPolies[6];	// +0x10
	Surface		m_SkySurfaces[6];	// +0x28
	Plane		m_SkyPlanes[6];		// +0x250
	WorldVertex	m_SkyVertices[24];	// +0x2b0 (4 per polygon)
};

extern SharedTexture	*g_pSoftSkyTextures[6];		// soft.ren 0x10040020 (ours)

void d3d_DeleteContext(RenderContext *pContext)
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
// brightness (ours: the weights 0.2968 / 0.585 / 0.109 as in the binary; inlined into CreateContext for the main BSP
// and every world model).
static void d3d_SetVertexIntensities(WorldBsp *pBsp)
{
	uint32 i, j;
	WorldPoly *pPoly;
	SPolyVertex *pVert;
	uint32 r, g, b;

	for(i=0; i < pBsp->m_nPolies; i++)
	{
		pPoly = pBsp->m_Polies[i];
		for(j=0; j < pPoly->m_nVertices; j++)
		{
			pVert = &pPoly->m_Vertices[j];
			r = pVert->m_R;
			g = pVert->m_G;
			b = pVert->m_B;
			pVert->m_R = (uint8)(uint32)(r*0.2968 + g*0.585 + b*0.109);
		}
	}
}

RenderContext* d3d_CreateContext(RenderContextInit *pInit)
{
	RenderContext *pContext;
	SPolyVertex *pVert;
	WorldVertex *pSkyVert;
	uint32 i, j;

	pContext = (RenderContext*)dalloc_z(sizeof(RenderContext));
	if(!pContext)
		return 0;

	d3d_SetVertexIntensities(pInit->m_pMainWorld->m_pWorldBsp);
	for(i=0; i < pInit->m_pMainWorld->m_nWorldModels; i++)
		d3d_SetVertexIntensities(pInit->m_pMainWorld->m_WorldModels[i]->m_pWorldBsp);

	pContext->m_pMainWorld = pInit->m_pMainWorld;
	pContext->m_CurFrameCode = 0xFFFF;
#ifdef D3D_SDK242
	pContext->m_Unknown10 = 1;
#endif

	// The sky box polygons.
	pSkyVert = pContext->m_SkyVertices;
	for(i=0; i < 6; i++)
	{
		pContext->m_SkyPolies[i] = (WorldPoly*)dalloc_z(sizeof(WorldPoly) + sizeof(SPolyVertex)*3);
		if(pContext->m_SkyPolies[i])
		{
			pContext->m_SkyPolies[i]->m_nVertices = 4;
			pVert = pContext->m_SkyPolies[i]->m_Vertices;
			for(j=0; j < 4; j++)
			{
				pVert->m_pVertex = pSkyVert++;
				pVert->m_R = pVert->m_G = pVert->m_B = 255;
				pVert->m_Unknown04[1] = 0.0f;
				pVert->m_Unknown04[0] = 0.0f;
				pVert++;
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
