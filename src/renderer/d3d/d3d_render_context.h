#ifndef D3D_RENDER_CONTEXT_H
#define D3D_RENDER_CONTEXT_H

#include "r_common.h"
#ifdef RENDERER_SOFT
#include "r_world_bsp.h"
#include "r_world_geometry.h"
#endif

struct LMPage_t;
struct MainWorld;

struct RenderContextInit_t
{
	MainWorld	*m_pMainWorld;
};

// One per world (CreateContext): the world's lightmap pages and the frame code of its visibility stamps.
struct RenderContext_t
{
#ifdef RENDERER_SOFT
	uint32		m_Unknown00[2];			// +0x00
#else
	LMPage_t	*m_pLightmapPages;		// +0x00
	uint32		m_nLightmapPages;		// +0x04
#endif
	MainWorld	*m_pMainWorld;			// +0x08
	WORD		m_CurFrameCode;			// +0x0c
#if defined(D3D_SDK242) || defined(SOFT_SDK242)
	int			m_PositionPending;		// OURS: SDK clears it after setting the camera position.
#endif
#ifdef RENDERER_SOFT
	WorldPoly_t	*m_SkyPolies[6];		// Six faces of the sky box.
	Surface		m_SkySurfaces[6];
	DPlane		m_SkyPlanes[6];
	WorldPoint_t	m_SkyVertices[24];		// Four per face.
#elif defined(D3D_SDK242)
	BYTE		m_Unknown14[0x434 - 0x14];
#else
	BYTE		m_Unknown0e[0x430 - 0x0e];
#endif
};

#endif
