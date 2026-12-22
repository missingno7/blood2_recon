// Software device shutdown, soft.ren 0x141d0 and 0x14210 (beside soft_device.cpp in the original; Shogo Mac
// soft_draw.cpp contains r_TermExtra), and device initialization, soft.ren 0x240d0 and SDK 24.2a 0x20930.
#include <stdlib.h>
#include "r_slots.h"
#include "d3d_texture.h"
#include "soft_scanline.h"
#include "r_object_queues.h"
#define ASSERT(exp)
#include "struct_bank.h"

extern int g_ZBPitch;
extern uint32 *g_ZBuffer;
extern StructBank g_SLEdgeStructBank, g_SLPolygonStructBank;
void d3d_FreePaletteTables();
void r_DrawCommonTerm();
void r_TermTagNodes();

void r_InternalTermExtra()
{
    if(g_ZBuffer)
    {
        free(g_ZBuffer);
        g_ZBuffer = 0;
    }
    g_ZBPitch = 0;
    d3d_FreePaletteTables();
}

void r_TermExtra()
{
    r_TermObjectModules();
    r_DrawCommonTerm();
    r_TermTagNodes();
    if(g_pEdgeTable)
    {
        g_pEdgeTable->Term();
        delete g_pEdgeTable;
        g_pEdgeTable = 0;
    }
    sb_Term(&g_DLinkBank);
    sb_Term(&g_SLEdgeStructBank);
    sb_Term(&g_SLPolygonStructBank);
}

// The software version of the common InitDevice slot initializes the tables
// from Shogo's r_InitExtra before creating the Windows display surfaces.
// Reconstructed from soft.ren 2.1 RVA 0x240d0.
struct D3DDeviceNode
{
    DLink m_Link;
    int m_bHardware;
    GUID m_Guid;
    GUID *m_pGuid;
    char m_Name[100];
    char m_Description[100];
};

extern int g_bDrawToSystemMemory;
extern unsigned char g_nShiftTable[];
extern float g_fRecipTable[], g_fRecipTableFixedPoint[];

void d3d_FreeDDraw();
int r_InitSoftTMan();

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
    g_ZBPitch = pInit->m_Mode.m_Width * sizeof(*g_ZBuffer);
    if(!r_InitSoftTMan())
    {
        d3d_FreeDDraw();
        return 0;
    }
    return 1;
}
