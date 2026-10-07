// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// OURS TU/name hypothesis: LT1 Smacker video cluster, Client 0x1d5a0..0x1dba0.
// AVP2 smackvideomgrimpl.cpp algorithm/API ancestry; measured LT1 global form.
#include <windows.h>
#include <ddraw.h>
struct Smack { DWORD Version, Width, Height, Frames; };
typedef void (__stdcall *SmackSoundUseMSSFn)(void *);
typedef Smack *(__stdcall *SmackOpenFn)(const char *, DWORD, DWORD);
typedef void (__stdcall *SmackCloseFn)(Smack *);
typedef DWORD (__stdcall *SmackWaitFn)(Smack *);
typedef void (__stdcall *SmackToBufferFn)(Smack *, DWORD, DWORD, DWORD, DWORD, void *, DWORD);
typedef DWORD (__stdcall *SmackDoFrameFn)(Smack *);
typedef void (__stdcall *SmackNextFrameFn)(Smack *);
static Smack *g_pSmack;
static IDirectDrawSurface4 *g_pVideoSurface, *g_pBackBuffer;
static HMODULE g_hSmackDLL;
static SmackSoundUseMSSFn g_SmackSoundUseMSS;
static SmackOpenFn g_SmackOpen;
static SmackCloseFn g_SmackClose;
static SmackWaitFn g_SmackWait;
static SmackToBufferFn g_SmackToBuffer;
static SmackDoFrameFn g_SmackDoFrame;
static SmackNextFrameFn g_SmackNextFrame;
static RECT g_VideoRect;
static DWORD g_VideoFlags;
extern int g_RenderInitted;
extern DWORD g_RenderWidth, g_RenderHeight;
// OURS flat name for measured renderer data-query callback, LT1 slot +0x98.
extern void *(*g_RenderGetRenderInfo)(char *);
void dsi_PrintToConsole(char *, ...);
class CSoundMgr;
CSoundMgr *GetSoundMgr();
// OURS partial view agrees with canonical soundmgr.h; no CSoundMgr redefinition.
struct VideoSoundView { BYTE beforeValid[0x120]; BOOL valid; BYTE beforeDriver[8]; void *driver; };
BOOL vid_Init()
{
 g_pSmack=NULL; g_pVideoSurface=NULL; g_pBackBuffer=NULL;
 g_SmackSoundUseMSS=NULL; g_SmackOpen=NULL; g_SmackClose=NULL;
 g_SmackWait=NULL; g_SmackToBuffer=NULL; g_SmackDoFrame=NULL;
 g_SmackNextFrame=NULL; g_hSmackDLL=NULL;
 return TRUE;
}
void vid_StopVideo()
{
 if(g_pSmack) { g_SmackClose(g_pSmack); g_pSmack=NULL; }
 if(g_pVideoSurface) { g_pVideoSurface->Release(); g_pVideoSurface=NULL; }
 if(g_hSmackDLL) { FreeLibrary(g_hSmackDLL); g_hSmackDLL=NULL; }
 g_pBackBuffer=NULL;
}
void vid_Term() { vid_StopVideo(); }
BOOL vid_IsVideoPlaying() { return g_pSmack!=NULL; }
BOOL vid_StartVideo(char *filename, DWORD flags)
{
 IDirectDraw4 *pDirectDraw;
 IDirectDrawSurface4 *pBackBuffer;
 Smack *pSmack;
 DDSURFACEDESC2 desc;
 DDBLTFX fx;
 if(!g_RenderInitted || g_pSmack) return FALSE;
 pDirectDraw=(IDirectDraw4 *)g_RenderGetRenderInfo("LPDIRECTDRAW");
 pBackBuffer=(IDirectDrawSurface4 *)g_RenderGetRenderInfo("BACKBUFFER");
 if(!pDirectDraw || !pBackBuffer) return FALSE;
 g_hSmackDLL=LoadLibrary("smackw32.dll");
 if(!g_hSmackDLL) {
  dsi_PrintToConsole("Unable to find smackw32.dll, video playback disabled."); return FALSE;
 }
 g_SmackSoundUseMSS=(SmackSoundUseMSSFn)GetProcAddress(g_hSmackDLL,"_SmackSoundUseMSS@4");
 g_SmackOpen=(SmackOpenFn)GetProcAddress(g_hSmackDLL,"_SmackOpen@12");
 g_SmackClose=(SmackCloseFn)GetProcAddress(g_hSmackDLL,"_SmackClose@4");
 g_SmackWait=(SmackWaitFn)GetProcAddress(g_hSmackDLL,"_SmackWait@4");
 g_SmackToBuffer=(SmackToBufferFn)GetProcAddress(g_hSmackDLL,"_SmackToBuffer@28");
 g_SmackDoFrame=(SmackDoFrameFn)GetProcAddress(g_hSmackDLL,"_SmackDoFrame@4");
 g_SmackNextFrame=(SmackNextFrameFn)GetProcAddress(g_hSmackDLL,"_SmackNextFrame@4");
 if(!g_SmackSoundUseMSS || !g_SmackOpen || !g_SmackClose || !g_SmackWait ||
    !g_SmackToBuffer || !g_SmackDoFrame || !g_SmackNextFrame) {
  dsi_PrintToConsole("Invalid smackw32.dll, video playback disabled.");
  FreeLibrary(g_hSmackDLL); return FALSE;
 }
 g_SmackSoundUseMSS(((VideoSoundView *)GetSoundMgr())->valid ? ((VideoSoundView *)GetSoundMgr())->driver : NULL);
 pSmack=g_SmackOpen(filename,0xfe000|((flags&2)<<19),0xffffffff);
 if(!pSmack) { dsi_PrintToConsole("de_video: SmackOpen failed"); return FALSE; }
 memset(&desc,0,sizeof(desc)); desc.dwSize=sizeof(desc);
 if(pDirectDraw->GetDisplayMode(&desc)!=DD_OK) { g_SmackClose(pSmack); return FALSE; }
 desc.dwWidth=pSmack->Width; desc.dwHeight=pSmack->Height;
 desc.dwFlags=DDSD_CAPS|DDSD_HEIGHT|DDSD_WIDTH; desc.ddsCaps.dwCaps=DDSCAPS_SYSTEMMEMORY;
 if(pDirectDraw->CreateSurface(&desc,&g_pVideoSurface,NULL)!=DD_OK) {
  dsi_PrintToConsole("de_video: CreateSurface failed"); g_SmackClose(pSmack); return FALSE;
 }
 memset(&fx,0,sizeof(fx)); fx.dwSize=sizeof(fx);
 g_pVideoSurface->Blt(NULL,NULL,NULL,DDBLT_COLORFILL|DDBLT_DDFX,&fx);
 g_VideoRect.left=(g_RenderWidth-pSmack->Width)/2;
 g_VideoRect.top=(g_RenderHeight-pSmack->Height)/2;
 g_VideoRect.right=g_VideoRect.left+pSmack->Width;
 g_VideoRect.bottom=g_VideoRect.top+pSmack->Height;
 g_pSmack=pSmack; g_pBackBuffer=pBackBuffer; g_VideoFlags=flags;
 return TRUE;
}
