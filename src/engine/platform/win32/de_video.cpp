// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// OURS TU/name hypothesis: LT1 Smacker video cluster, Client 0x1d5a0..0x1dba0.
// AVP2 smackvideomgrimpl.cpp algorithm/API ancestry; measured LT1 global form.
// OURS: header paths, local names and exact HRESULT syntax are inferred.
// Talon smackvideomgrimpl.cpp supplies the dependency order and two-RECT
// clipping logic. LT1 accesses the Miles driver at +0x12c (soundmgr.h).
#include <windows.h>
#include <ddraw.h>
#include "bdefs.h"

struct Smack { DWORD Version, Width, Height, Frames; BYTE m_Unk10[0x374-0x10]; DWORD FrameNum; };	// FrameNum: +0x374 [vid_UpdateVideo]
typedef void (__stdcall *SmackSoundUseMSSFn)(void *);
typedef Smack *(__stdcall *SmackOpenFn)(const char *, DWORD, DWORD);
typedef void (__stdcall *SmackCloseFn)(Smack *);
typedef DWORD (__stdcall *SmackWaitFn)(Smack *);
typedef void (__stdcall *SmackToBufferFn)(Smack *, DWORD, DWORD, DWORD, DWORD, void *, DWORD);
typedef DWORD (__stdcall *SmackDoFrameFn)(Smack *);
typedef void (__stdcall *SmackNextFrameFn)(Smack *);

#include "render_host_lt1.h"
#include "dsys_interface.h"
#include "mss.h"

static SmackWaitFn g_SmackWait = NULL;
static HMODULE g_hSmackDLL = NULL;
static SmackOpenFn g_SmackOpen = NULL;
static SmackSoundUseMSSFn g_SmackSoundUseMSS = NULL;
static IDirectDrawSurface4 *g_pBackBuffer = NULL;
static SmackNextFrameFn g_SmackNextFrame = NULL;
static RECT g_VideoRect = {0};
static SmackDoFrameFn g_SmackDoFrame = NULL;
static DWORD g_VideoFlags = 0;
static SmackToBufferFn g_SmackToBuffer = NULL;
static IDirectDrawSurface4 *g_pVideoSurface = NULL;
static SmackCloseFn g_SmackClose = NULL;
static Smack *g_pSmack = NULL;
extern RenderStruct_t g_Render;        // Client 0x91158; GetHook is renderer slot +0x98
class CSoundMgr;
CSoundMgr *GetSoundMgr();
// OURS: partial view of CSoundMgr in soundmgr.h.
struct VideoSoundView
{
    InitSoundInfo m_InitSoundInfo;
    BOOL m_bValid;
    BOOL m_bEnabled;
    struct CProvider *m_p3DProviderList;
    HDIGDRIVER m_hDigDriver;
};
BOOL vid_Init()
{
    g_pSmack = NULL;
    g_pVideoSurface = NULL;
    g_pBackBuffer = NULL;
    g_SmackSoundUseMSS = NULL;
    g_SmackOpen = NULL;
    g_SmackClose = NULL;
    g_SmackWait = NULL;
    g_SmackToBuffer = NULL;
    g_SmackDoFrame = NULL;
    g_SmackNextFrame = NULL;
    g_hSmackDLL = NULL;
    return TRUE;
}

void vid_StopVideo();

void vid_Term()
{
    vid_StopVideo();
}

BOOL vid_StartVideo(char *filename, DWORD flags)
{
    IDirectDraw4 *pDirectDraw;
    IDirectDrawSurface4 *pBackBuffer;
    Smack *pSmack;
    DDSURFACEDESC2 desc;
    DDBLTFX fx;
    HRESULT hResult;

    if (!g_Render.m_bInitted || g_pSmack)
        return FALSE;

    pDirectDraw = (IDirectDraw4 *)g_Render.GetHook("LPDIRECTDRAW");
    pBackBuffer = (IDirectDrawSurface4 *)g_Render.GetHook("BACKBUFFER");
    if (!pDirectDraw || !pBackBuffer)
        return FALSE;

    g_hSmackDLL = LoadLibrary("smackw32.dll");
    if (!g_hSmackDLL)
    {
        dsi_PrintToConsole("Unable to find smackw32.dll, video playback disabled.");
        return FALSE;
    }

    g_SmackSoundUseMSS = (SmackSoundUseMSSFn)GetProcAddress(g_hSmackDLL, "_SmackSoundUseMSS@4");
    g_SmackOpen = (SmackOpenFn)GetProcAddress(g_hSmackDLL, "_SmackOpen@12");
    g_SmackClose = (SmackCloseFn)GetProcAddress(g_hSmackDLL, "_SmackClose@4");
    g_SmackWait = (SmackWaitFn)GetProcAddress(g_hSmackDLL, "_SmackWait@4");
    g_SmackToBuffer = (SmackToBufferFn)GetProcAddress(g_hSmackDLL, "_SmackToBuffer@28");
    g_SmackDoFrame = (SmackDoFrameFn)GetProcAddress(g_hSmackDLL, "_SmackDoFrame@4");
    g_SmackNextFrame = (SmackNextFrameFn)GetProcAddress(g_hSmackDLL, "_SmackNextFrame@4");
    if (!g_SmackSoundUseMSS || !g_SmackOpen || !g_SmackClose || !g_SmackWait ||
        !g_SmackToBuffer || !g_SmackDoFrame || !g_SmackNextFrame)
    {
        dsi_PrintToConsole("Invalid smackw32.dll, video playback disabled.");
        FreeLibrary(g_hSmackDLL);
        return FALSE;
    }

    g_SmackSoundUseMSS(((VideoSoundView *)GetSoundMgr())->m_bValid ? ((VideoSoundView *)GetSoundMgr())->m_hDigDriver : NULL);
    pSmack = g_SmackOpen(filename, 0xfe000 | ((flags & PLAYBACK_YINTERLACE) << 19), 0xffffffff);
    if (!pSmack)
    {
        dsi_PrintToConsole("de_video: SmackOpen failed");
        return FALSE;
    }

    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    hResult = pDirectDraw->GetDisplayMode(&desc);
    if (hResult != DD_OK)
    {
        g_SmackClose(pSmack);
        return FALSE;
    }

    desc.dwWidth = pSmack->Width;
    desc.dwHeight = pSmack->Height;
    desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
    desc.ddsCaps.dwCaps = DDSCAPS_SYSTEMMEMORY;
    hResult = pDirectDraw->CreateSurface(&desc, &g_pVideoSurface, NULL);
    if (hResult != DD_OK)
    {
        dsi_PrintToConsole("de_video: CreateSurface failed");
        g_SmackClose(pSmack);
        return FALSE;
    }

    memset(&fx, 0, sizeof(fx));
    fx.dwSize = sizeof(fx);
    g_pVideoSurface->Blt(NULL, NULL, NULL, DDBLT_COLORFILL | DDBLT_DDFX, &fx);
    g_VideoRect.left = (g_Render.m_Width - pSmack->Width) / 2;
    g_VideoRect.top = (g_Render.m_Height - pSmack->Height) / 2;
    g_VideoRect.right = g_VideoRect.left + pSmack->Width;
    g_VideoRect.bottom = g_VideoRect.top + pSmack->Height;
    g_pSmack = pSmack;
    g_pBackBuffer = pBackBuffer;
    g_VideoFlags = flags;
    return TRUE;
}

void vid_StopVideo()
{
    if (g_pSmack)
    {
        g_SmackClose(g_pSmack);
        g_pSmack = NULL;
    }
    if (g_pVideoSurface)
    {
        g_pVideoSurface->Release();
        g_pVideoSurface = NULL;
    }
    if (g_hSmackDLL)
    {
        FreeLibrary(g_hSmackDLL);
        g_hSmackDLL = NULL;
    }
    g_pBackBuffer = NULL;
}

BOOL vid_IsVideoPlaying()
{
    return g_pSmack != NULL;
}

// Client.exe 0x1d970 (555 bytes; OURS name): one video frame. When Smacker says it is time, decode into the
// system-memory surface (5-5-5 or 5-6-5 after the renderer's GetBufferFormat), then blit it to the back buffer --
// stretched over the screen (flag 1) or at the centred position, clipped to the screen -- and advance, stopping
// after the last frame. Returns TRUE when no video is playing.
BOOL vid_UpdateVideo()
{
    DDSURFACEDESC2 desc;
    RECT srcRect, destRect;
    DWORD bWait;

    if (!g_pSmack || !g_pVideoSurface || !g_pBackBuffer || !g_Render.m_bInitted)
        return TRUE;

    bWait = g_SmackWait(g_pSmack);
    if (!bWait)
    {
        HRESULT hResult;
        desc.dwSize = sizeof(desc);
        hResult = g_pVideoSurface->Lock(NULL, &desc, DDLOCK_WRITEONLY, NULL);
        if (hResult == DD_OK)
        {
            g_SmackToBuffer(g_pSmack, 0, 0, desc.lPitch, g_pSmack->Height, desc.lpSurface,
                g_Render.GetBufferFormat() ? 0x80000000 : 0xc0000000);
            g_SmackDoFrame(g_pSmack);
            g_pVideoSurface->Unlock(NULL);
        }
    }

    if (g_VideoFlags & PLAYBACK_FULLSCREEN)
    {
        srcRect.top = 0;
        srcRect.left = 0;
        srcRect.right = g_pSmack->Width;
        srcRect.bottom = g_pSmack->Height;
        destRect.top = 0;
        destRect.left = 0;
        destRect.right = g_Render.m_Width;
        destRect.bottom = g_Render.m_Height;
        g_pBackBuffer->Blt(&destRect, g_pVideoSurface, &srcRect, 0, NULL);
    }
    else
    {
        srcRect.top = 0;
        srcRect.left = 0;
        srcRect.right = g_pSmack->Width;
        srcRect.bottom = g_pSmack->Height;
        destRect.left = g_VideoRect.left;
        destRect.top = g_VideoRect.top;
        if (destRect.left < 0)
        {
            srcRect.left = -destRect.left;
            srcRect.right -= destRect.left;
            destRect.left = 0;
        }
        if (destRect.top < 0)
        {
            srcRect.top = -destRect.top;
            srcRect.bottom -= destRect.top;
            destRect.top = 0;
        }
        destRect.right = destRect.left - srcRect.left + srcRect.right;
        if (destRect.right > (int)g_Render.m_Width)
            srcRect.right += g_Render.m_Width - destRect.right;
        destRect.bottom = destRect.top - srcRect.top + srcRect.bottom;
        if (destRect.bottom > (int)g_Render.m_Height)
            srcRect.bottom += g_Render.m_Height - destRect.bottom;
        g_pBackBuffer->BltFast(destRect.left, destRect.top, g_pVideoSurface, &srcRect, 0);
    }

    if (!bWait)
    {
        if (g_pSmack->FrameNum == g_pSmack->Frames - 1)
        {
            vid_StopVideo();
            return FALSE;
        }
        g_SmackNextFrame(g_pSmack);
    }
    return FALSE;
}
