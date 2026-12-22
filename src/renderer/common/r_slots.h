// Blood II reconstruction -- the renderer's side of the LT1 RenderStruct: the full 0x110-byte layout with the 34
// renderer slots, and the declarations of the slot functions. OURS: layout and slot order verified from both sides
// (docs/seed_pass/renderer.md A04); slot names are the community / Talon names of that table (STRUCTURAL_ABI, not
// original symbols); the function signatures are the ones the reconstructed units define (the mangled names must agree
// across units: engverify binds every symbol to one address). Types of the released AppHeaders (basedefs_de.h: RMode,
// DLink, DVector) where the interface uses them.
#ifndef R_SLOTS_H
#define R_SLOTS_H

#include "r_common.h"

struct SharedTexture;
struct DEPalette_t;
struct RenderContext_t;
struct RenderContextInit_t;
struct SceneDesc_t;

// RenderStructInit_t: the mode to set and the main window (Client.exe r_InitRender; A03).
struct RenderStructInit_t
{
	RMode	m_Mode;			// +0x000
	HWND	m_hWnd;			// +0x1a4
};

// The slot functions (definitions in the units named in the comments).
int			d3d_Init(RenderStructInit_t *pInit);										// common_init
void		d3d_Term();																// common_init
void		d3d_SetSoftSky(SharedTexture **ppTextures);
void		d3d_BindTexture(SharedTexture *pTexture);
void		d3d_UnbindTexture(SharedTexture *pTexture);
int			d3d_QueryDeletePalette(DEPalette_t *pPalette);
int			d3d_SetMasterPalette(SharedTexture *pTexture);
RenderContext_t *d3d_CreateContext(RenderContextInit_t *pInit);
void		d3d_DeleteContext(RenderContext_t *pContext);
void		d3d_Clear(LTRect *pRect, uint32 flags);
int			d3d_Start3D();
int			d3d_End3D();
DBOOL		d3d_IsIn3D();
int			d3d_StartOptimized2D();
void		d3d_EndOptimized2D();
DBOOL		d3d_IsInOptimized2D();
int			d3d_RenderScene(SceneDesc_t *pScene);
void		d3d_RenderCommand(int nArgs, char **ppArgs);
void		*d3d_GetHook(char *pName);												// common_init
void		d3d_SwapBuffers();														// surface
int			d3d_GetInfoFlags();
int			d3d_GetBufferFormat();													// surface
RSurface_t	*d3d_CreateSurface(int width, int height);								// surface
void		d3d_DeleteSurface(RSurface_t *pSurface);									// surface
void		d3d_GetSurfaceInfo(RSurface_t *pSurface, uint32 *pWidth, uint32 *pHeight, long *pPitch);	// surface
void		*d3d_LockSurface(RSurface_t *pSurface);									// surface
void		d3d_UnlockSurface(RSurface_t *pSurface);									// surface
int			d3d_OptimizeSurface(RSurface_t *pSurface, uint32 transparentColor);
void		d3d_UnoptimizeSurface(RSurface_t *pSurface);
int			d3d_LockScreen(int left, int top, int right, int bottom, void **pData, long *pPitch);	// surface
void		d3d_UnlockScreen();														// surface
void		d3d_BlitToScreen(BlitRequest *pRequest);								// surface
void		d3d_MakeScreenShot(const char *pFilename);								// surface
void		r_ReadConsoleVariables();												// common_stuff
void		r_CreateConsoleVariables();											// common_stuff

#endif
