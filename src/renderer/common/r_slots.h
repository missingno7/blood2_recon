// The renderer side of RenderStruct, including its 34 function slots.
// Original file name unknown. OURS: layout and declarations based on the engine and renderer callers.
// Slot names follow Talon conventions. Types follow the released Blood II headers.
// Reconstructed source, not original Monolith source.
#ifndef R_SLOTS_H
#define R_SLOTS_H

#include "r_common.h"

struct SharedTexture;
struct DEPalette_t;
struct RenderContext_t;
struct RenderContextInit_t;
struct SceneDesc_t;

// Mode and main window supplied by the engine's r_InitRender.
struct RenderStructInit_t
{
	RMode	m_Mode;
	HWND	m_hWnd;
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
