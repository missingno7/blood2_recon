// Blood II reconstruction -- LT1 software renderer, draw/device unit (partial): BlitToScreen3D (the software renderer
// has no 3D blit: plain blit), the Clear slot (colour-fill blit of the render target) and the frame set-up called by
// Init. soft.ren 2.1 0x23ea0, 0x24000, 0x240b0 (ICL 3.0 -O2 -Qip); RenderScene 0x23ec0 and the device set-up 0x240d0
// of this unit are not reconstructed yet.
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
