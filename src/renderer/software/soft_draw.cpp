// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: software draw/device unit; precise original filename unestablished.
// Seed: none. OURS: binary-derived implementation; no copied seed source.
// Verification: scripts/build_renderer.py, soft.ren 2.1 and SDK 24.2a; RenderScene EXACT_MATCH.
// Blood II reconstruction -- LT1 software renderer, draw/device unit (partial): BlitToScreen3D (the software renderer
// has no 3D blit: plain blit), the Clear slot (colour-fill blit of the render target) and the frame set-up called by
// Init and RenderScene. soft.ren 2.1 0x23ea0, 0x23ec0, 0x24000, 0x240b0 (ICL 3.0 -O2 -Qip); the device set-up 0x240d0
// of this unit is not reconstructed yet; RenderScene is now strict on both software images.
// OURS: written from the binary. Names: the RenderStruct slot (Clear), the surface unit's declaration
// (d3d_BlitToScreen3D), the D3D renderer's counterpart (d3d_InitFrameStuff, d3d_init.cpp); helpers ours.
#include "r_slots.h"

void d3d_ReallyBlitToScreen(BlitRequest *pRequest);		// surface unit
void d3d_InitObjectModules();							// soft.ren 0x10019a40 (drawobjects.cpp)
void d3d_InitPolyDrawPools();							// soft.ren 0x100019c0 (ours: the struct banks of the draw code)
void d3d_NullPreFrameCallback();						// soft.ren 0x10027c00 (the folded empty function)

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
class TLVertex { public: DVector m_Vec; float rhw; uint32 color, specular; float tu, tv; };
int r_InitFrame(SceneDesc *scene, TLVertex *vertices);
void r_SoftwareDraw();
extern uint8 *g_pScreenBytes;
extern int g_ScreenPitch, g_ScreenPitchWords;
extern uint32 g_dwScreenWidth, g_dwScreenWidthFixed, g_dwScreenHeight;
extern uint32 *g_ZBuffer, *g_pZbuffer;
extern int g_ZBufferPitch, g_ZPitch, g_ZBPitchDWords; // OURS: g_ZBufferPitch names the device pitch source.
int d3d_RenderScene(SceneDesc *scene)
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
