// Blood II reconstruction -- shared declarations of the LT1 renderers (d3d.ren / soft.ren).
// OURS (BEHAVIOR/ABI-derived): layouts from the verified renderer ABI (docs/seed_pass/renderer.md) and from the
// binary; names follow the LT2.2 Talon / Jupiter renderer naming (d3d_*, g_p*) -- a hypothesis, not original
// LT1 symbols (docs/seed_pass/renderer_avp2.md). Built with Intel C/C++ 2.4 against the DirectX 6.1 SDK headers
// (the renderers use IDirectDraw4 / IDirectDrawSurface4 / IDirect3DDevice3: DX6 interfaces, no DX7).
#ifndef R_COMMON_H
#define R_COMMON_H

#include <windows.h>
#include <ddraw.h>
#include <d3d.h>

typedef unsigned long uint32;

// The engine/renderer interface (Client.exe fills +0x00..+0x30, the renderer +0x50..+0xd4; verified ABI,
// docs/seed_pass/renderer.md A04). Only the engine callbacks the renderer calls are typed here.
typedef void *HCONSOLEVAR;
struct RenderStruct
{
	void		*m_pGetAttachmentObject;					// +0x00
	void		*m_pGetTexture;								// +0x04
	void		*m_pFreeTexture;							// +0x08
	void		*m_pDLinkToPalette;							// +0x0c
	void		*m_pGetPaletteColours;						// +0x10
	void		*m_pGetPaletteUnknown;						// +0x14
	void		*m_pSetPaletteUnknown;						// +0x18
	void		(*RunConsoleString)(char *pStr);			// +0x1c
	void		(*CPrint)(char *pMsg, ...);					// +0x20
	HCONSOLEVAR	(*GetConsoleVar)(char *pName);				// +0x24
	float		(*GetVarValueFloat)(HCONSOLEVAR hVar);		// +0x28
	char		*(*GetVarValueString)(HCONSOLEVAR hVar);	// +0x2c
	void		(*UnknownFunc_5)();							// +0x30
};
extern RenderStruct *g_pStruct;		// d3d.ren 0x10052cc4, soft.ren 0x1003bb64 (set by RenderDLLSetup)

// The renderer's surface handle (CreateSurface allocates 0x88 bytes).
struct RSurface
{
	LPDIRECTDRAWSURFACE4	m_pSurface;					// +0x00
	DDSURFACEDESC2			m_Desc;						// +0x04 (0x7c)
	uint32					m_LastTransparentColor;		// +0x80
	void					*m_pTiles;					// +0x84 optimized (3D) copy of the surface, d3d.ren
};

// BlitRequest (Client.exe builds it; docs/seed_pass/renderer.md A11).
struct LTRect { int left, top, right, bottom; };
struct BlitRequest
{
	RSurface	*m_hBuffer;				// +0x00
	uint32		m_BlitOptions;			// +0x04 bit 0: transparent
	uint32		m_TransparentColor;		// +0x08
	LTRect		*m_pSrcRect;			// +0x0c
	LTRect		*m_pDestRect;			// +0x10
};
#define BLIT_TRANSPARENT	1

// DirectDraw objects of the device unit.
extern LPDIRECTDRAW4		g_pDirectDraw;
extern LPDIRECTDRAWSURFACE4	g_pOffscreen;		// the render target (LockScreen, BlitToScreen, MakeScreenShot)
extern LPDIRECTDRAWSURFACE4	g_pBackBuffer;		// SwapBuffers source / flip chain
extern LPDIRECTDRAWSURFACE4	g_pPrimary;			// windowed: the visible surface (NULL when flipping)
#ifndef RENDERER_SOFT
extern LPDIRECT3DDEVICE3	g_pD3DDevice;
#endif

extern int		g_bIn3D;
extern int		g_bInOptimized2D;
extern int		g_bRunWindowed;
extern HWND		g_hWnd;
extern uint32	g_ScreenWidth, g_ScreenHeight;
extern int		g_ScreenScaleX, g_ScreenScaleY;	// window blit stretch factors
extern int		g_bScreen555;					// GetBufferFormat: 16-bit screen is 5-5-5 (else 5-6-5)

// Float to int with the FPU's current rounding mode (no truncation control word switch): the inline fld/fistp the
// renderers use for colour channels and console values (the inlined copies are fstp [tmp]; fld [tmp]; fistp [res]).
inline int RoundFloatToInt(float f)
{
	int nResult;
	__asm
	{
		fld f
		fistp nResult
	}
	return nResult;
}

// common_stuff
void	*dalloc(unsigned int size);
void	*dalloc_z(unsigned int size);
void	dfree(void *ptr);
void	AddDebugMessage(int level, const char *pMsg, ...);

#endif
