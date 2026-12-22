#ifndef D3D_RENDER_CONTEXT_H
#define D3D_RENDER_CONTEXT_H

#include "r_common.h"

struct LMPage_t;
struct MainWorld;

struct RenderContextInit_t
{
	MainWorld	*m_pMainWorld;
};

// One per world (CreateContext): the world's lightmap pages and the frame code of its visibility stamps.
struct RenderContext_t
{
	LMPage_t	*m_pLightmapPages;		// +0x00
	uint32		m_nLightmapPages;		// +0x04
	MainWorld	*m_pMainWorld;			// +0x08
	WORD		m_CurFrameCode;			// +0x0c
#ifdef D3D_SDK242
	int			m_Unknown10;			// LithTech SDK 24.2a only: set to 1 by CreateContext (0x434-byte context)
	BYTE		m_Unknown14[0x434 - 0x14];
#else
	BYTE		m_Unknown0e[0x430 - 0x0e];
#endif
};

#endif
