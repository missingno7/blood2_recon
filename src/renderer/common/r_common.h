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
#include "basedefs_de.h"		// released AppHeaders: LT1 base types (DVector, DLink, RMode, HCONSOLEVAR)

typedef unsigned long uint32;
typedef unsigned char uint8;


// The renderer's surface handle (CreateSurface allocates 0x88 bytes).
struct RSurface_t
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
	RSurface_t	*m_hBuffer;				// +0x00
	uint32		m_BlitOptions;			// +0x04 bit 0: transparent
	uint32		m_TransparentColor;		// +0x08
	LTRect		*m_pSrcRect;			// +0x0c
	LTRect		*m_pDestRect;			// +0x10
};
#define BLIT_TRANSPARENT	1

struct SharedTexture;
struct DEPalette_t;
struct DEPalMgr_t;
struct RenderContext_t;
struct RenderContextInit_t;
struct SceneDesc_t;
struct RenderStructInit_t;

// OURS: the cloud texture and X/Z panning inputs read by the D3D sky pass.
struct PanningSkyInfo
{
    SharedTexture *m_pCloudMap;
    float m_OffsetX, m_OffsetZ;
    float m_ScaleX, m_ScaleZ;
};

// The interface struct (verified layout, docs/seed_pass/renderer.md A04): 13 engine callbacks, data members, 34
// renderer slots, engine data.
struct RenderStruct
{
	void		*(*GetAttachmentObject)(void *pParent, void *pAttachment);	// +0x00
	void		*(*GetTexture)(SharedTexture *pTexture, void *pOut);	// +0x04
	void		(*FreeTexture)(SharedTexture *pTexture);				// +0x08
	DEPalette_t	*(*DLinkToPalette)(DLink *pLink);					// +0x0c
	void		*(*GetPaletteColours)(DEPalette_t *pPalette);			// +0x10
	void		*(*GetPaletteUnknown)(DEPalette_t *pPalette);			// +0x14 the renderer's per-palette data
	void		(*SetPaletteUnknown)(DEPalette_t *pPalette, void *pData);	// +0x18
	void		(*RunConsoleString)(char *pStr);			// +0x1c
	void		(*CPrint)(char *pMsg, ...);					// +0x20
	HCONSOLEVAR	(*GetConsoleVar)(char *pName);				// +0x24
	float		(*GetVarValueFloat)(HCONSOLEVAR hVar);		// +0x28
	char		*(*GetVarValueString)(HCONSOLEVAR hVar);	// +0x2c
	void		(*UnknownFunc_5)();							// +0x30

	uint32		m_Width;									// +0x34 screen width (the renderer divides it by its scale)
	uint32		m_Height;									// +0x38
	int			m_bInitted;									// +0x3c (engine)
	uint32		m_SceneMemory[2];							// +0x40 bytes bound in the scene: [0] textures, [1] lightmap pages
	uint32		m_TextureMemory;							// +0x48 bytes of the renderer's textures (d3d_texture; name ours)
	uint32		m_MPTextureMemorySaved;						// +0x4c ... saved by the master palette (name ours)

	int			(*Init)(RenderStructInit_t *pInit);								// +0x50
	void		(*Term)();														// +0x54
	void		(*SetSoftSky)(SharedTexture **ppTextures);						// +0x58
	void		(*BindTexture)(SharedTexture *pTexture);						// +0x5c
	void		(*UnbindTexture)(SharedTexture *pTexture);						// +0x60
	int			(*QueryDeletePalette)(DEPalette_t *pPalette);						// +0x64
	int			(*SetMasterPalette)(SharedTexture *pTexture);					// +0x68
	RenderContext_t *(*CreateContext)(RenderContextInit_t *pInit);					// +0x6c
	void		(*DeleteContext)(RenderContext_t *pContext);						// +0x70
	void		(*Clear)(LTRect *pRect, uint32 flags);							// +0x74
	int			(*Start3D)();													// +0x78
	int			(*End3D)();														// +0x7c
	DBOOL		(*IsIn3D)();													// +0x80
	int			(*StartOptimized2D)();											// +0x84
	void		(*EndOptimized2D)();											// +0x88
	DBOOL		(*IsInOptimized2D)();											// +0x8c
	int			(*RenderScene)(SceneDesc_t *pScene);								// +0x90
	void		(*RenderCommand)(int nArgs, char **ppArgs);						// +0x94
	void		*(*GetHook)(char *pName);										// +0x98
	void		(*SwapBuffers)();												// +0x9c
	int			(*GetInfoFlags)();												// +0xa0
	int			(*GetBufferFormat)();											// +0xa4
	RSurface_t	*(*CreateSurface)(int width, int height);						// +0xa8
	void		(*DeleteSurface)(RSurface_t *pSurface);							// +0xac
	void		(*GetSurfaceInfo)(RSurface_t *pSurface, uint32 *pWidth, uint32 *pHeight, long *pPitch);	// +0xb0
	void		*(*LockSurface)(RSurface_t *pSurface);							// +0xb4
	void		(*UnlockSurface)(RSurface_t *pSurface);							// +0xb8
	int			(*OptimizeSurface)(RSurface_t *pSurface, uint32 transparentColor);	// +0xbc
	void		(*DeoptimizeSurface)(RSurface_t *pSurface);						// +0xc0
	int			(*LockScreen)(int left, int top, int right, int bottom, void **pData, long *pPitch);	// +0xc4
	void		(*UnlockScreen)();												// +0xc8
	void		(*BlitToScreen)(BlitRequest *pRequest);							// +0xcc
	void		(*MakeScreenShot)(const char *pFilename);						// +0xd0
	void		(*ReadConsoleVariables)();										// +0xd4

	uint32		m_UnknownD8;												// +0xd8
	SharedTexture *m_pEnvMapTexture;										// +0xdc
	PanningSkyInfo m_GlobalPans[2];											// +0xe0 (2 x 20 bytes)
	HINSTANCE	m_hRenderDLL;												// +0x108
	DEPalMgr_t	*m_PaletteList;											// +0x10c
};

extern RenderStruct *g_pStruct;		// d3d.ren 0x10052cc4, soft.ren 0x1003bb64 (set by RenderDLLSetup)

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
extern int		g_BufferFormat;					// GetBufferFormat: 16-bit screen is 5-5-5 (else 5-6-5)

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
void	*dalloc(unsigned long size);
void	*dalloc_z(unsigned long size);
void	dfree(void *ptr);
void	AddDebugMessage(int level, const char *pMsg, ...);

struct OursModelHookData   // the SDK's ModelHookData (basedefs_de.h), declared again for the renderers
{
    HLOCALOBJ m_hObject;   // +0x00
    uint32 m_Flags;        // +0x04, MHF_
    uint32 m_ObjectFlags;  // +0x08, FLAG_
    DVector *m_LightAdd;   // +0x0c, RGB 0..255
};
extern OursModelHookData g_ModelHookData;

struct D3DDeviceCaps
{
	int m_bSrcBlendSrcColor;
	int m_bDestBlendSrcAlpha;
	int m_bTexBlendAdd;
	int m_bTexBlendModulate;
	int m_bDither;
	int m_bDrawPrimTLVertex;
	int m_bTexVideoMemory;
	int m_bTexSystemMemory;
	int m_bTexNonLocalVidMem;
	int m_ZBufferBitDepth;
	int m_RenderBitDepth;
	DWORD m_TextureMemory;
	DWORD m_VideoMemory;
	D3DDEVICEDESC m_Desc;
	D3DPRIMCAPS m_TriCaps;
};
extern D3DDeviceCaps g_DeviceCaps;

struct ViewBoxDef_t
{
    DVector m_COP;
    float m_WindowSize[2];
    float m_NearZ, m_FarZ;
};
struct ViewParams_t
{
    ViewBoxDef_t m_ViewBox;                     // +0x000
    int m_Rect[4];                             // +0x01c
    float m_fScreenMinX, m_fScreenMaxX;        // +0x02c
    float m_fScreenMinY, m_fScreenMaxY;        // +0x034
    int m_nScreenMinX, m_nScreenMaxX;          // +0x03c (rounded from the float bounds in this order)
    int m_nScreenMinY, m_nScreenMaxY;          // +0x044
    unsigned char m_Unknown04c[8];                      // +0x04c
    float m_fScreenWidth, m_fScreenHeight;      // +0x054
    float m_fHalfScreenWidth, m_fHalfScreenHeight; // +0x05c
    float m_fInvHalfScreenWidth, m_fInvHalfScreenHeight; // +0x064
    float m_fScreenCenterX, m_fScreenCenterY;   // +0x06c
    float m_fProjectionScaleX, m_fProjectionScaleY; // +0x074
    float m_fInvProjectionScaleX, m_fInvProjectionScaleY; // +0x07c
    float m_fProjectionScaleProduct;            // +0x084
    float m_NearZ, m_FarZ, m_ClipFarZ;          // +0x088 / +0x08c / +0x090
    float m_fFovXScale, m_fFovYScale;           // +0x094
    DMatrix m_mInvView;                          // +0x09c
    DMatrix m_mProjection;                       // +0x0dc
    DMatrix m_mView;                             // +0x11c
    DMatrix m_DeviceTimesProjection;             // +0x15c
    unsigned char m_Unknown19c[0x40];                    // +0x19c
    DMatrix m_FullTransform;                     // +0x1dc
    float m_fProjXScale, m_fProjXOffset;         // +0x21c
    float m_fProjYScale, m_fProjYOffset;
    float m_fProjZScale, m_fProjZOffset;
    DVector m_ViewPoints[5];                     // +0x234
    DPlane m_CSClipPlanes[6];                    // +0x270
    DPlane m_ClipPlanes[6];                      // +0x2d0
    DPlane m_ReallyCloseClipPlanes[6];            // +0x330
    DVector m_Up, m_Right, m_Forward;             // +0x390/+0x39c/+0x3a8 (Jupiter ViewParams_t order)
    DVector m_Pos;                               // +0x3b4
    DVector m_SkyViewPos;                        // +0x3c0
};

extern ViewParams_t g_ViewParams;
extern ViewParams_t g_SkyParams;

#endif
