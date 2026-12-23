// Shared data and DirectX 6 interfaces for the Direct3D and software renderers.
// Original file name unknown. OURS: layout declarations and names based on related Jupiter and Talon code.
// Reconstructed source, not original Monolith source.
#ifndef R_COMMON_H
#define R_COMMON_H

#include <windows.h>
#include <ddraw.h>
#include <d3d.h>
#include "basedefs_de.h"		// released AppHeaders: LT1 base types (DVector, DLink, RMode, HCONSOLEVAR)

#define NUM_CLIPPLANES 6

typedef unsigned long uint32;
typedef unsigned char uint8;


// The renderer's surface handle (CreateSurface allocates 0x88 bytes).
struct RSurface_t
{
	LPDIRECTDRAWSURFACE4	m_pSurface;
	DDSURFACEDESC2			m_Desc;
	uint32					m_LastTransparentColor;
	void					*m_pTiles;					// +0x84 optimized (3D) copy of the surface, d3d.ren
};

// Blit request from the engine.
struct LTRect { int left, top, right, bottom; };
struct BlitRequest
{
	RSurface_t	*m_hBuffer;
	uint32		m_BlitOptions;			// +0x04 bit 0: transparent
	uint32		m_TransparentColor;
	LTRect		*m_pSrcRect;
	LTRect		*m_pDestRect;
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
    SharedTexture *m_pTexture;
    float m_xOffset, m_zOffset;
    float m_xScale, m_zScale;
};

// Engine callbacks, renderer entry points, and the data shared by both.
struct RenderStruct
{
	void		*(*GetAttachmentObject)(void *pParent, void *pAttachment);
	void		*(*GetTexture)(SharedTexture *pTexture, void *pOut);
	void		(*FreeTexture)(SharedTexture *pTexture);
	DEPalette_t	*(*DLinkToPalette)(DLink *pLink);
	void		*(*GetPaletteColors)(DEPalette_t *pPalette);
	void		*(*GetPaletteUserData)(DEPalette_t *pPalette);			// +0x14 the renderer's per-palette data
	void		(*SetPaletteUserData)(DEPalette_t *pPalette, void *pData);
	void		(*RunConsoleString)(char *pStr);
	void		(*CPrint)(char *pMsg, ...);
	HCONSOLEVAR	(*GetConsoleVar)(char *pName);
	float		(*GetVarValueFloat)(HCONSOLEVAR hVar);
	char		*(*GetVarValueString)(HCONSOLEVAR hVar);
	void		(*BlastServer)();

	uint32		m_Width;									// +0x34 screen width (the renderer divides it by its scale)
	uint32		m_Height;
	int			m_bInitted;
	uint32		m_SceneMemory[2];							// +0x40 bytes bound in the scene: [0] textures, [1] lightmap pages
	uint32		m_TextureMemory;							// +0x48 bytes of the renderer's textures (d3d_texture; name ours)
	uint32		m_MPTextureMemorySaved;						// +0x4c ... saved by the master palette (name ours)

	int			(*Init)(RenderStructInit_t *pInit);
	void		(*Term)();
	void		(*SetSoftSky)(SharedTexture **ppTextures);
	void		(*BindTexture)(SharedTexture *pTexture);
	void		(*UnbindTexture)(SharedTexture *pTexture);
	int			(*QueryDeletePalette)(DEPalette_t *pPalette);
	int			(*SetMasterPalette)(SharedTexture *pTexture);
	RenderContext_t *(*CreateContext)(RenderContextInit_t *pInit);
	void		(*DeleteContext)(RenderContext_t *pContext);
	void		(*Clear)(LTRect *pRect, uint32 flags);
	int			(*Start3D)();
	int			(*End3D)();
	DBOOL		(*IsIn3D)();
	int			(*StartOptimized2D)();
	void		(*EndOptimized2D)();
	DBOOL		(*IsInOptimized2D)();
	int			(*RenderScene)(SceneDesc_t *pScene);
	void		(*RenderCommand)(int nArgs, char **ppArgs);
	void		*(*GetHook)(char *pName);
	void		(*SwapBuffers)();
	int			(*GetInfoFlags)();
	int			(*GetBufferFormat)();
	RSurface_t	*(*CreateSurface)(int width, int height);
	void		(*DeleteSurface)(RSurface_t *pSurface);
	void		(*GetSurfaceInfo)(RSurface_t *pSurface, uint32 *pWidth, uint32 *pHeight, long *pPitch);
	void		*(*LockSurface)(RSurface_t *pSurface);
	void		(*UnlockSurface)(RSurface_t *pSurface);
	int			(*OptimizeSurface)(RSurface_t *pSurface, uint32 transparentColor);
	void		(*UnoptimizeSurface)(RSurface_t *pSurface);
	int			(*LockScreen)(int left, int top, int right, int bottom, void **pData, long *pPitch);
	void		(*UnlockScreen)();
	void		(*BlitToScreen)(BlitRequest *pRequest);
	void		(*MakeScreenShot)(const char *pFilename);
	void		(*ReadConsoleVariables)();

	uint32		m_UnknownD8;
	SharedTexture *m_pEnvMapTexture;
	PanningSkyInfo m_GlobalPans[2];											// +0xe0 (2 x 20 bytes)
	HINSTANCE	m_hRenderDLL;
	DEPalMgr_t	*m_PaletteList;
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

// Converts a float to an int using the current FPU rounding mode.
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

extern ModelHookData g_ModelHookData;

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
    ViewBoxDef_t m_ViewBox;
    int m_Rect[4];
    float m_fScreenMinX, m_fScreenMaxX;
    float m_fScreenMinY, m_fScreenMaxY;
    int m_nScreenMinX, m_nScreenMaxX;          // +0x03c (rounded from the float bounds in this order)
    int m_nScreenMinY, m_nScreenMaxY;
    unsigned char m_Unknown04c[8];
    float m_fScreenWidth, m_fScreenHeight;
    float m_fHalfScreenWidth, m_fHalfScreenHeight;
    float m_fInvHalfScreenWidth, m_fInvHalfScreenHeight;
    float m_fScreenCenterX, m_fScreenCenterY;
    float m_fProjectionScaleX, m_fProjectionScaleY;
    float m_fInvProjectionScaleX, m_fInvProjectionScaleY;
    float m_fProjectionScaleProduct;
    float m_NearZ, m_FarZ, m_ClipFarZ;
    float m_fFovXScale, m_fFovYScale;
    DMatrix m_mInvView;
    DMatrix m_mProjection;
    DMatrix m_mView;
    DMatrix m_DeviceTimesProjection;
    unsigned char m_Unknown19c[0x40];
    DMatrix m_FullTransform;
    float m_fProjXScale, m_fProjXOffset;
    float m_fProjYScale, m_fProjYOffset;
    float m_fProjZScale, m_fProjZOffset;
    DVector m_ViewPoints[5];
    DPlane m_CSClipPlanes[NUM_CLIPPLANES];
    DPlane m_ClipPlanes[NUM_CLIPPLANES];
    DPlane m_ReallyCloseClipPlanes[NUM_CLIPPLANES];
    DVector m_Up, m_Right, m_Forward;             // Vector order follows Jupiter ViewParams_t.
    DVector m_Pos;
    DVector m_SkyViewPos;
};

extern ViewParams_t g_ViewParams;
extern ViewParams_t g_SkyParams;

#endif
