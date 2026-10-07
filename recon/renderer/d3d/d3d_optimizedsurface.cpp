// Blood II reconstruction -- LT1 Direct3D renderer: optimized (3D-blitted) surfaces and the optimized 2D mode
// (RenderStruct slots DeoptimizeSurface, StartOptimized2D, EndOptimized2D, IsInOptimized2D; d3d_DestroyTiles, called by
// the surface unit). d3d.ren 2.1 0x1ded0-0x1e987 (OptimizeSurface 0x1e3a0, the tile builder 0x1df40 and
// BlitToScreen3D 0x1e990 are not reconstructed yet).
// OURS: written from the binary; the slot names are the Talon/Jupiter ones (sys/d3d/d3d_optimizedsurface.cpp, whose
// LT2 form draws through Direct3D7 textures: SIBLING_SOURCE_GUIDED for the shape only). LT1: an RSurface's optimized copy
// is a grid of tiles, each holding a DirectDraw surface and its IDirect3DTexture2 interface; optimized 2D turns off the
// Z buffer, switches the texture filters to point sampling when the filtering variables allow it and enables alpha
// blending (IDirect3DDevice3 render states / texture stage states).
#include "r_slots.h"

// The optimized copy of an RSurface (RSurface::m_pTiles, +0x84; layout ours from DestroyTiles).
struct OptTile
{
	uint32				m_Unknown00[6];
	IUnknown			*m_pSurface;		// +0x18
	IUnknown			*m_pTexture;		// +0x1c
};

struct OptTiles
{
	uint32				m_nTilesX;			// +0x00
	uint32				m_nTilesY;			// +0x04
	OptTile				m_Tiles[1];			// +0x08
};

extern int		g_bNoBilinear;			// 0x10052c5c (ours)
extern int		g_CV_Bilinear;			// 0x10052b54 (ours: the "Bilinear" console variable)

void d3d_SetTextureStates2D();			// 0x10016750 (ours)

void d3d_DestroyTiles(RSurface *pSurface)
{
	uint32 i, nTiles;
	OptTile *pTile;

	if(pSurface->m_pTiles)
	{
		nTiles = ((OptTiles*)pSurface->m_pTiles)->m_nTilesX * ((OptTiles*)pSurface->m_pTiles)->m_nTilesY;
		for(i=0; i < nTiles; i++)
		{
			pTile = &((OptTiles*)pSurface->m_pTiles)->m_Tiles[i];

			if(pTile->m_pSurface)
				pTile->m_pSurface->Release();

			if(pTile->m_pTexture)
				pTile->m_pTexture->Release();
		}

		dfree(pSurface->m_pTiles);
		pSurface->m_pTiles = 0;
	}
}

void d3d_DeoptimizeSurface(RSurface *pSurface)
{
	if(pSurface)
					d3d_DestroyTiles(pSurface);
		}

int d3d_StartOptimized2D()
{
	if(!g_pD3DDevice || !g_bIn3D)
		return 0;

	if(g_bInOptimized2D)
		return 1;

	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, FALSE);
	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);

	if(!g_bNoBilinear && g_CV_Bilinear)
	{
		g_pD3DDevice->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
		g_pD3DDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
		g_pD3DDevice->SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTFP_POINT);
	}

	d3d_SetTextureStates2D();
	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
	g_bInOptimized2D = 1;
	return 1;
}

void d3d_EndOptimized2D()
{
	if(!g_pD3DDevice || !g_bIn3D)
		return;

	if(!g_bInOptimized2D)
		return;

	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, TRUE);
	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);

	if(!g_bNoBilinear && g_CV_Bilinear)
	{
		g_pD3DDevice->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
		g_pD3DDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
		g_pD3DDevice->SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTFP_POINT);
	}

	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
	g_bInOptimized2D = 0;
}

DBOOL d3d_IsInOptimized2D()
{
	return g_bInOptimized2D;
}
