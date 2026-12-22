// Software DirectDraw entry points. BlitToScreen3D is a plain blit, and Clear fills the requested rectangle.
#include "r_slots.h"
#include "r_tl_vertex.h"
#include "r_frame.h"
#include "r_object_queues.h"
#include "soft_raster.h"

void d3d_ReallyBlitToScreen(BlitRequest *pRequest);		// surface unit

void d3d_BlitToScreen3D(BlitRequest *pRequest)
{
	d3d_ReallyBlitToScreen(pRequest);
}

// Blood II soft.ren 0x23ec0. Shogo calls this slot r_RenderScene.
// The framebuffer lock supplies the colour pitch. The depth buffer has its own pitch.
void r_SoftwareDraw();
extern uint32 g_dwScreenWidthFixed;
extern uint32 *g_ZBuffer;
extern int g_ZBPitch, g_ZPitch; // g_ZBPitch is the device pitch source.
int d3d_RenderScene(SceneDesc_t *scene)
{
 TLVertex vertices[300];
 DDSURFACEDESC2 surface;
 DDSURFACEDESC2 *pSurface=&surface;
 TLVertex *pVertices=vertices;
 if(!scene || !g_pBackBuffer || !g_pDirectDraw) return 0;
 if(!r_InitFrame(scene,pVertices)) return 0;
 memset(pSurface,0,sizeof(surface));
 surface.dwSize=sizeof(surface);
 if(g_pOffscreen->Lock(0,pSurface,DDLOCK_WAIT,0)==DD_OK)
 {
  g_pScreenBytes=(uint8*)surface.lpSurface;
  g_ScreenPitch=surface.lPitch;
  g_ScreenPitchWords=g_ScreenPitch>>1;
  g_dwScreenWidth=surface.dwWidth;
  g_dwScreenWidthFixed=g_dwScreenWidth<<16;
  g_dwScreenHeight=surface.dwHeight;
  g_pZbuffer=g_ZBuffer;
  g_ZPitch=g_ZBPitch;
  g_ZBPitchDWords=g_ZPitch/4;
  r_SoftwareDraw();
  g_pOffscreen->Unlock(0);
 }
 return 0;
}

void d3d_Clear(LTRect *pRect, uint32 flags)
{
	DDBLTFX fx;
	RECT rect;

	if(!g_pOffscreen)
		return;

	if(flags & CLEARSCREEN_SCREEN)
	{
		memset(&fx, 0, sizeof(fx));
		fx.dwSize = sizeof(fx);
		rect.left = pRect->left;
		rect.top = pRect->top;
		rect.right = pRect->right;
		rect.bottom = pRect->bottom;
		g_pOffscreen->Blt(&rect, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &fx);
	}
}

int r_PostInitializeDevice()
{
	r_InitObjectModules();
	r_DrawCommonInit();
	d3d_NullPreFrameCallback();
	return 0;
}
