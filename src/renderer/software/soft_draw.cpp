// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: software draw/device unit; precise original filename unestablished.
// Seed: none. OURS: binary-derived implementation; no copied seed source.
// The software renderer implements BlitToScreen3D as a plain blit and Clear as a colour-fill blit.
// OURS: written from the binary. Names: the RenderStruct slot (Clear), the surface unit's declaration
// (d3d_BlitToScreen3D), the D3D renderer's counterpart (d3d_InitFrameStuff, d3d_init.cpp); helpers ours.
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

void d3d_Clear(LTRect *pRect, uint32 flags)
{
	DDBLTFX fx;
	RECT rect;

	if(!g_pOffscreen)
		return;

	if(flags & 1)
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

int d3d_InitFrameStuff()
{
	d3d_InitObjectModules();
	d3d_InitPolyDrawPools();
	d3d_NullPreFrameCallback();
	return 0;
}

// OURS: software frame buffer setup observed at soft.ren 0x23ec0; framework/global names from Shogo Linux.
// The slot keeps the reconstruction's d3d_ prefix; its Shogo symbol is r_RenderScene.
void r_SoftwareDraw();
extern uint32 g_dwScreenWidthFixed;
extern uint32 *g_ZBuffer;
extern int g_ZBufferPitch, g_ZPitch; // OURS: g_ZBufferPitch names the device pitch source.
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
  g_ZPitch=g_ZBufferPitch;
  g_ZBPitchDWords=g_ZPitch/4;
  r_SoftwareDraw();
  g_pOffscreen->Unlock(0);
 }
 return 0;
}
