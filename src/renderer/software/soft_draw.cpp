// Software DirectDraw drawing and display initialization.

#include "r_slots.h"
#include "r_tl_vertex.h"
#include "r_frame.h"
#include "r_object_queues.h"
#include "soft_raster.h"
#include "d3d_device_node.h"
#include "d3d_texture.h"
#include "soft_scanline.h"
#include "StdLithDefs.h"
#include "struct_bank.h"

extern StructBank g_SLEdgeStructBank, g_SLPolygonStructBank;
void d3d_ReallyBlitToScreen(BlitRequest *pRequest);		// surface unit
void r_SoftwareDraw();
extern uint32 *g_ZBuffer;
extern int g_ZPitch;
extern int g_bDrawToSystemMemory;
extern float g_fRecipTable[], g_fRecipTableFixedPoint[];
void d3d_FreeDDraw();
int r_InitSoftTMan();

void d3d_BlitToScreen3D(BlitRequest *pRequest)
{
	d3d_ReallyBlitToScreen(pRequest);
}

// Blood II soft.ren 0x23ec0. Shogo calls this slot r_RenderScene.
// The framebuffer lock supplies the colour pitch. The depth buffer has its own pitch.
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
  g_ZBPitch=g_ZPitch;
  g_ZBPitchDWords=g_ZBPitch/4;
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

int r_PreInitializeDevice(D3DDeviceNode *pDevice, RenderStructInit_t *pInit)
{
    LPDIRECTDRAW pDD;
    DDCAPS caps;
    DDSURFACEDESC2 desc;
    DDSCAPS2 backCaps;
    int i;

    ShowCursor(FALSE);
    for(i=0; i < 14; ++i)
        g_nShiftTable[1 << i] = (unsigned char)i;
    for(i=0; i < 8192; ++i)
        g_fRecipTable[i] = 1.0f / i;
    for(i=0; i < 8192; ++i)
        g_fRecipTableFixedPoint[i] = 65535.0f / i;

    sb_Init(&g_DLinkBank, sizeof(DLink), 500);
    sb_Init(&g_SLEdgeStructBank, sizeof(_SLEdgeLink), 500);
    sb_Init(&g_SLPolygonStructBank, sizeof(_SLPolygon), 300);

    g_pDirectDraw = 0;
    if(DirectDrawCreate(pDevice->m_pGuid, &pDD, 0) != DD_OK)
    {
        AddDebugMessage(1, "DirectDrawCreate failed.");
        d3d_FreeDDraw();
        return 0;
    }
    if(pDD->QueryInterface(IID_IDirectDraw4, (void **)&g_pDirectDraw) != DD_OK)
    {
        AddDebugMessage(1, "Couldn't get IDirectDraw4 interface.");
        d3d_FreeDDraw();
        return 0;
    }
    DWORD dwCoopFlags = g_bRunWindowed ? DDSCL_NORMAL : DDSCL_ALLOWMODEX | DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN;
    if(g_pDirectDraw->SetCooperativeLevel(pInit->m_hWnd, dwCoopFlags) != DD_OK)
    {
        AddDebugMessage(1, "SetCooperativeLevel failed.");
        d3d_FreeDDraw();
        return 0;
    }
    if(!g_bRunWindowed)
    {
        if(g_pDirectDraw->SetDisplayMode(pInit->m_Mode.m_Width, pInit->m_Mode.m_Height,
            g_BitDepth, 0, 0) != DD_OK)
        {
            AddDebugMessage(1, "SetDisplayMode failed.");
            d3d_FreeDDraw();
            return 0;
        }
    }

    caps.dwSize = sizeof(caps);
    g_pDirectDraw->GetCaps(&caps, 0);
    int overlays = !!(caps.dwCaps & DDCAPS_OVERLAY);
    int scaledOverlays = !!(caps.dwCaps & DDCAPS_OVERLAYSTRETCH);
    if(overlays)
        AddDebugMessage(0, "This device supports %s overlays!", scaledOverlays ? "scaled" : "unscaled");

    if(g_bRunWindowed || g_bDrawToSystemMemory || g_ScreenScaleX != 1 || g_ScreenScaleY != 1)
    {
        memset(&desc, 0, sizeof(desc));
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS;
        desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
        if(g_pDirectDraw->CreateSurface(&desc, &g_pPrimary, 0) != DD_OK)
        {
            AddDebugMessage(1, "Unable to create a primary surface.");
            d3d_FreeDDraw();
            return 0;
        }

        memset(&desc, 0, sizeof(desc));
        desc.dwSize = sizeof(desc);
        desc.ddsCaps.dwCaps = g_MemoryMask;
        desc.dwBackBufferCount = 0;
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
        desc.dwWidth = pInit->m_Mode.m_Width;
        desc.dwHeight = pInit->m_Mode.m_Height;
        if(g_pDirectDraw->CreateSurface(&desc, &g_pBackBuffer, 0) != DD_OK)
        {
            AddDebugMessage(1, "Failed to make rendering surface.");
            d3d_FreeDDraw();
            return 0;
        }
        g_pOffscreen = g_pBackBuffer;
    }
    else
    {
        memset(&desc, 0, sizeof(desc));
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
        desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
        desc.dwBackBufferCount = 2;
        if(g_pDirectDraw->CreateSurface(&desc, &g_pBackBuffer, 0) == DD_OK)
            AddDebugMessage(0, "Tripple buffering enabled!");
        else
        {
            desc.dwBackBufferCount = 1;
            if(g_pDirectDraw->CreateSurface(&desc, &g_pBackBuffer, 0) != DD_OK)
            {
                AddDebugMessage(1, "Unable to create a primary surface.");
                d3d_FreeDDraw();
                return 0;
            }
        }

        g_pOffscreen = 0;
        backCaps.dwCaps = DDSCAPS_BACKBUFFER;
        g_pBackBuffer->GetAttachedSurface(&backCaps, &g_pOffscreen);
        if(!g_pOffscreen)
        {
            AddDebugMessage(1, "Couldn't get pointer to offscreen surface.");
            d3d_FreeDDraw();
            return 0;
        }
    }

    g_ZBuffer = (uint32 *)malloc(pInit->m_Mode.m_Width * sizeof(*g_ZBuffer) * pInit->m_Mode.m_Height);
    g_ZPitch = pInit->m_Mode.m_Width * sizeof(*g_ZBuffer);
    if(!r_InitSoftTMan())
    {
        d3d_FreeDDraw();
        return 0;
    }
    return 1;
}

int r_PostInitializeDevice()
{
	r_InitObjectModules();
	r_DrawCommonInit();
	d3d_NullPreFrameCallback();
	return 0;
}
