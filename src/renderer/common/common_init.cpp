// Renderer exports, display mode enumeration, and device startup and shutdown.
// Original file name unknown. Jupiter and AVP2-Reconstructed use common_init.cpp.
// Based on AVP2-Reconstructed src/d3dren/sys/d3d/common_init.cpp and Jupiter.
// Keep the double negation in IsNullRenderOn for the device initializer to match.
// Reconstructed source, not original Monolith source.
#include "r_slots.h"
#include "d3d_device.h"
#include "d3d_panning_sky.h"
#include "d3d_texture.h"
#include "r_console_vars.h"

// StdLith (linked from StdLith.lib: sb_Term 0x10041140; sb_Init2 0x100410d0)
#include "StdLithDefs.h"
#include "struct_bank.h"

#include "d3d_device_node.h"

LPDIRECTDRAW4 g_pDirectDraw;
LPDIRECTDRAWSURFACE4 g_pPrimary;
LPDIRECTDRAWSURFACE4 g_pBackBuffer;
LPDIRECTDRAWSURFACE4 g_pOffscreen;
LPDIRECTDRAWSURFACE4 g_pZBuffer;
LPDIRECTDRAWCOLORCONTROL g_pColorControl;

DECLARE_STRUCTBANK(g_ObjectDrawBank) // OURS: object-link bank name. Shogo Linux calls it g_ObjectDrawBank.
RMode *g_pModeList;
D3DDeviceNode		*g_pEnumDevice;			// OURS: device borrowed from the enumeration callback.
extern SharedTexture	*g_pLastCloudMap;		// Shogo glx.ren names the cloud map used to make the grey levels.
extern int				g_bDrawToSystemMemory;				// The SysMem console variable.
extern int				g_bSoftwareMMX, g_bSoftwareRGB;	// OURS: the d3dmmx and d3drgb console flags.
// The console variable caches are reset on device initialization.
extern int g_bBilinearInitted, g_bDitherInitted;
extern int g_bMipmapBiasInitted, g_bFogInitted, g_bGammaInitted;
extern int g_bWarbleScaleInitted, g_nFramesDrawn;
extern LPDIRECTDRAWCLIPPER	g_pClipper;

int		d3d_EnumerateDevices();				// 0x10036160 (device enumeration unit)
void	r_InternalTermExtra();					// 0x1001ced0 (d3d_init)
void	r_TermExtra();					// 0x1001cf90 (d3d_init)
int		r_PreInitializeDevice(D3DDeviceNode *pDevice, RenderStructInit_t *pInit);	// 0x1001d210 (d3d_init)
int		r_PostInitializeDevice();				// 0x1001d180 (d3d_init)

DECLARE_DLINK(g_DeviceList)

void d3d_FreeDeviceList()
{
	DLink *pCur, *pNext;

	pCur = g_DeviceList.m_pNext;
	while(pCur != &g_DeviceList)
	{
		pNext = pCur->m_pNext;
		dfree(pCur->m_pData);
		pCur = pNext;
	}
	dl_TieOff(&g_DeviceList);
}

int d3d_IsNullRenderOn()
{
	return !!g_pStruct->GetVarValueFloat(g_pStruct->GetConsoleVar("nullrender"));
}

void d3d_ListDevices()
{
	DLink *pCur;

	for(pCur=g_DeviceList.m_pPrev; pCur != &g_DeviceList; pCur=pCur->m_pPrev)
		g_pStruct->CPrint("Device: %s", ((D3DDeviceNode*)pCur->m_pData)->m_Name);
}

void* d3d_GetHook(char *pName)
	{
	if(strcmp(pName, "LPDIRECTDRAW") == 0)
		return g_pDirectDraw;
	else if(strcmp(pName, "BACKBUFFER") == 0)
		return g_pOffscreen;
	else
		return 0;
}

void d3d_FreeDDraw()
{
	ShowCursor(TRUE);
	r_InternalTermExtra();

	if(g_pCloudMapIntensity)
	{
		dfree(g_pCloudMapIntensity);
		g_pCloudMapIntensity = 0;
	}
	g_pLastCloudMap = 0;

	if(g_pPrimary)
	{
		g_pPrimary->Release();
		g_pPrimary = 0;

		if(g_pBackBuffer)
		{
			g_pBackBuffer->Release();
			g_pBackBuffer = 0;
		}
		g_pOffscreen = 0;
	}
	else
	{
		if(g_pBackBuffer)
		{
			g_pBackBuffer->Release();
			g_pBackBuffer = 0;
		}

		if(g_pOffscreen)
			g_pOffscreen = 0;
	}

	if(g_pDirectDraw)
	{
		g_pDirectDraw->RestoreDisplayMode();
		g_pDirectDraw->SetCooperativeLevel(0, DDSCL_NORMAL);
		g_pDirectDraw->Release();
		g_pDirectDraw = 0;
}

	sb_Term(&g_ObjectDrawBank);
}

void d3d_Term()
{
	d3d_FreeDeviceList();
	r_TermExtra();
	d3d_FreeDDraw();
}

// Is the surface's pixel format 5-5-5 or 5-6-5 (the only 16-bit formats the renderer draws to)?
int d3d_GetSurfaceFormat(LPDIRECTDRAWSURFACE4 pSurface, int *pb555)
{
	DDPIXELFORMAT format;
	WORD nRBits, nGBits, nBBits;

	memset(&format, 0, sizeof(format));
	format.dwSize = sizeof(format);
	pSurface->GetPixelFormat(&format);

	nRBits = (WORD)r_GetBitCount(format.dwRBitMask);
	nGBits = (WORD)r_GetBitCount(format.dwGBitMask);
	nBBits = (WORD)r_GetBitCount(format.dwBBitMask);

	if(nRBits == 5 && nGBits == 5 && nBBits == 5)
	{
		*pb555 = 1;
		return 1;
	}
	else if(nRBits == 5 && nGBits == 6 && nBBits == 5)
	{
		*pb555 = 0;
		return 1;
	}
	else
	{
		return 0;
	}
}

static D3DDeviceNode* d3d_FindDevice(char *pName)
{
	char szRequested[100], szDevice[100];
	DLink *pCur;
	D3DDeviceNode *pDevice;

	strncpy(szRequested, pName, 100);
	r_Toupper(szRequested);

	for(pCur=g_DeviceList.m_pNext; pCur != &g_DeviceList; pCur=pCur->m_pNext)
	{
		pDevice = (D3DDeviceNode*)pCur->m_pData;
		strncpy(szDevice, pDevice->m_Name, 100);
		r_Toupper(szDevice);
		if(strcmp(szRequested, szDevice) == 0)
			return pDevice;
	}

	return 0;
}

// An empty name goes straight to the fallback scan.
// Both software builds need -Qmem disabled for this lookup to match.
int d3d_Init(RenderStructInit_t *pInit)
{
	char *pWindowed;
	D3DDeviceNode *pDevice;
	DLink *pCur;
	RECT rcDesktop, rcWindow;
	D3DDeviceNode *pTest;
	char *pName;

	r_CreateConsoleVariables();
	r_ReadConsoleVariables();

	pWindowed = g_pStruct->GetVarValueString(g_pStruct->GetConsoleVar("windowed"));
	g_bRunWindowed = pWindowed ? (atoi(pWindowed) == 1) : 0;

	g_bDrawToSystemMemory = (int)g_pStruct->GetVarValueFloat(g_pStruct->GetConsoleVar("SysMem"));

	g_hWnd = pInit->m_hWnd;
	g_BitDepth = 16;
	g_bSoftware = 0;
	g_MemoryMask = 0x4000;
	g_ScreenScaleX = g_ScreenScaleY = 1;
#ifdef RENDERER_SOFT
	if(g_pStruct->GetVarValueFloat(g_pStruct->GetConsoleVar("pixeldouble")) != 0.0f)
		g_ScreenScaleY = g_ScreenScaleX = 2;
	g_ScreenWidth = pInit->m_Mode.m_Width / g_ScreenScaleX;
	g_ScreenHeight = pInit->m_Mode.m_Height / g_ScreenScaleY;
	g_BitDepth = 16;
	g_bSoftware = 1;
	g_MemoryMask = 0x800;
	if(g_pStruct->GetVarValueFloat(g_pStruct->GetConsoleVar("d3dmmx")) == 1.0f)
	{
		g_bSoftwareMMX = 1;
	}
	else if(g_pStruct->GetVarValueFloat(g_pStruct->GetConsoleVar("d3drgb")) == 1.0f)
	{
		g_bSoftwareRGB = 1;
		g_BitDepth = 16;
	}
#else
	g_ScreenWidth = pInit->m_Mode.m_Width;
	g_ScreenHeight = pInit->m_Mode.m_Height;
#endif

	if(!d3d_EnumerateDevices())
		return 10;

	pDevice = 0;
	pName = pInit->m_Mode.m_InternalName;
	if(!pName[0]) goto Fallback;
	{
#ifdef RENDERER_D3D
		if((pTest = d3d_FindDevice(pName)) != 0)
#else
		pTest = d3d_FindDevice(pName);
		if(pTest)
#endif
		{
			if(r_PreInitializeDevice(pTest, pInit))
			{
				pDevice = pTest;
				goto Found;
			}
			else
			{
				AddDebugMessage(1, "Can't initialize hardware device: %s", pName);
			}
		}
		else
		{
			AddDebugMessage(1, "Can't find hardware device: %s", pName);
		}
	}

Fallback:
	for(pCur=g_DeviceList.m_pNext; pCur != &g_DeviceList; pCur=pCur->m_pNext)
	{
		pTest = (D3DDeviceNode*)pCur->m_pData;
		if(r_PreInitializeDevice(pTest, pInit))
		{
			pDevice = pTest;
			break;
		}
	}
Found:
	if(!pDevice)
	{
		d3d_Term();
		AddDebugMessage(0, "Can't find any d3d devices to use!");
		return 1;
	}

	strncpy(pInit->m_Mode.m_InternalName, pDevice->m_Name, 99);
	strncpy(pInit->m_Mode.m_Description, pDevice->m_Description, 99);
	AddDebugMessage(0, "Using Direct3D Device %s", pDevice->m_Name);

	g_bBilinearInitted = g_bDitherInitted = g_bMipmapBiasInitted =
		g_bFogInitted = g_bGammaInitted = g_bWarbleScaleInitted = g_nFramesDrawn = 0;

	if(g_bRunWindowed || d3d_IsNullRenderOn())
	{
			GetWindowRect(GetDesktopWindow(), &rcDesktop);
		rcWindow.left = (uint32)((rcDesktop.right - rcDesktop.left) - pInit->m_Mode.m_Width) >> 1;
		rcWindow.top = (uint32)((rcDesktop.right - rcDesktop.left) - pInit->m_Mode.m_Width) >> 1;
		rcWindow.right = rcWindow.left + pInit->m_Mode.m_Width;
		rcWindow.bottom = rcWindow.top + pInit->m_Mode.m_Height;
		AdjustWindowRect(&rcWindow, WS_OVERLAPPEDWINDOW, FALSE);
		SetWindowPos(g_hWnd, 0, rcWindow.left, rcWindow.top,
			rcWindow.right - rcWindow.left, rcWindow.bottom - rcWindow.top, SWP_NOOWNERZORDER);
	}
	else
	{
		SetWindowPos(g_hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
	}

	if(!d3d_GetSurfaceFormat(g_pBackBuffer, &g_BufferFormat))
	{
		d3d_Term();
		AddDebugMessage(0, "Unknown DirectDraw surface format.");
		return 1;
	}

	sb_Init2(&g_ObjectDrawBank, 16, 32, 128);
	r_PostInitializeDevice();

	g_pStruct->m_Width /= g_ScreenScaleX;
	g_pStruct->m_Height /= g_ScreenScaleY;
	return 0;
}

HRESULT WINAPI d3d_EnumModesCallback(LPDDSURFACEDESC2 pDesc, LPVOID pUser)
{
	RMode *pMode;

	if(pDesc->ddpfPixelFormat.dwRGBBitCount == 16)
	{
		pMode = (RMode*)malloc(sizeof(RMode));
		if(pMode)
		{
#ifdef RENDERER_SOFT
			pMode->m_bHardware = 0;
#else
			pMode->m_bHardware = 1;
#endif
			strncpy(pMode->m_InternalName, g_pEnumDevice->m_Name, 99);
			strncpy(pMode->m_Description, g_pEnumDevice->m_Description, 99);
			pMode->m_Width = pDesc->dwWidth;
			pMode->m_Height = pDesc->dwHeight;
			pMode->m_BitDepth = pDesc->ddpfPixelFormat.dwRGBBitCount;
			pMode->m_pNext = g_pModeList;
			g_pModeList = pMode;
		}
	}

	return DDENUMRET_OK;
}

extern "C" __declspec(dllexport) RMode* GetSupportedModes()
{
	DLink *pCur;
	D3DDeviceNode *pDevice;
	LPDIRECTDRAW pDD;
	LPDIRECTDRAW4 pDD4;

	g_pModeList = 0;
	d3d_EnumerateDevices();

	for(pCur=g_DeviceList.m_pNext; pCur != &g_DeviceList; pCur=pCur->m_pNext)
	{
		pDevice = (D3DDeviceNode*)pCur->m_pData;

		if(DirectDrawCreate(pDevice->m_pGuid, &pDD, 0) == DD_OK)
		{
			if(pDD->QueryInterface(IID_IDirectDraw4, (void**)&pDD4) == DD_OK)
			{
				g_pEnumDevice = pDevice;
				pDD4->EnumDisplayModes(0, 0, 0, d3d_EnumModesCallback);
				pDD4->Release();
			}

			pDD->Release();
		}
	}

	d3d_FreeDeviceList();
	return g_pModeList;
}

extern "C" __declspec(dllexport) void FreeModeList(RMode *pModes)
{
	RMode *pNext;

	while(pModes)
		{
			pNext = pModes->m_pNext;
			free(pModes);
			pModes = pNext;
	}
}

extern "C" __declspec(dllexport) void RenderDLLSetup(RenderStruct *pStruct)
{
	g_pStruct = pStruct;

	pStruct->Init = d3d_Init;
	pStruct->Term = d3d_Term;
	pStruct->BindTexture = d3d_BindTexture;
	pStruct->UnbindTexture = d3d_UnbindTexture;
	pStruct->SetMasterPalette = d3d_SetMasterPalette;
	pStruct->CreateContext = d3d_CreateContext;
	pStruct->DeleteContext = d3d_DeleteContext;
	pStruct->Clear = d3d_Clear;
	pStruct->Start3D = d3d_Start3D;
	pStruct->End3D = d3d_End3D;
	pStruct->IsIn3D = d3d_IsIn3D;
	pStruct->StartOptimized2D = d3d_StartOptimized2D;
	pStruct->EndOptimized2D = d3d_EndOptimized2D;
	pStruct->IsInOptimized2D = d3d_IsInOptimized2D;
	pStruct->OptimizeSurface = d3d_OptimizeSurface;
	pStruct->UnoptimizeSurface = d3d_UnoptimizeSurface;
	pStruct->RenderScene = d3d_RenderScene;
	pStruct->RenderCommand = d3d_RenderCommand;
	pStruct->GetHook = d3d_GetHook;
	pStruct->SwapBuffers = d3d_SwapBuffers;
	pStruct->GetInfoFlags = d3d_GetInfoFlags;
	pStruct->GetBufferFormat = d3d_GetBufferFormat;
	pStruct->CreateSurface = d3d_CreateSurface;
	pStruct->DeleteSurface = d3d_DeleteSurface;
	pStruct->GetSurfaceInfo = d3d_GetSurfaceInfo;
	pStruct->LockSurface = d3d_LockSurface;
	pStruct->UnlockSurface = d3d_UnlockSurface;
	pStruct->LockScreen = d3d_LockScreen;
	pStruct->UnlockScreen = d3d_UnlockScreen;
	pStruct->MakeScreenShot = d3d_MakeScreenShot;
	pStruct->QueryDeletePalette = d3d_QueryDeletePalette;
	pStruct->SetSoftSky = d3d_SetSoftSky;
	pStruct->ReadConsoleVariables = r_ReadConsoleVariables;
	pStruct->BlitToScreen = d3d_BlitToScreen;
}

