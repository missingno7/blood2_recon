// Blood II reconstruction -- LT1 Direct3D renderer: DLL interface and device bring-up (exports GetSupportedModes,
// FreeModeList, RenderDLLSetup; slots Init, Term, GetHook). d3d.ren 2.1 0x159d0-0x1642b, LithTech SDK 24.2a
// 0x16f00-0x17990.
// OURS: written from the binary. The unit's shape (device list helpers, ListDevices, GetHook, FreeDDraw, Term, Init,
// mode enumeration callback, the three exports, RenderDLLSetup) is that of the Talon/Jupiter sys/d3d/common_init.cpp
// (AVP2-Reconstructed is its LT2.2 form: SIBLING_SOURCE_GUIDED); the LT1 differences are measured: DirectDraw4 /
// Direct3D3 objects, a DLink device list with dalloc'ed nodes, 16-bit modes only, 99-character name copies, the
// 5-5-5 / 5-6-5 screen format test instead of a PFormat, the StructBank set up in Init and freed in FreeDDraw, no
// renderer version word, no window clamping. Names: the Talon/Jupiter ones where the function exists there
// (d3d_Init, d3d_Term, d3d_GetHook, d3d_IsNullRenderOn, d3d_ListDevices, d3d_FreeDDraw), else ours.
// Compiled -O1 -Qip (both builds). Measured source facts: the Talon order of the definitions (FreeDeviceList and FindDevice
// are inlined into Term / GetSupportedModes / Init, Init calls IsNullRenderOn); IsNullRenderOn is Jupiter's
// `return !!...` (the `!= 0.0f` form gets inlined into Init, unlike the binary); GetSurfaceFormat gets -Qip's register
// entry; Intel emits the independent global stores at the top of Init in reverse statement order.
#include "r_slots.h"

// StdLith (linked from StdLith.lib: sb_Term 0x10041140; sb_Init2 0x100410d0)
#include "../../libs/misc/common/StdLithDefs.h"
#include "../../libs/misc/common/struct_bank.h"
int		sb_Init2(StructBank *pBank, unsigned long structSize, unsigned long cacheSize, unsigned long nPreallocations);
void	sb_Term(StructBank *pBank);

// One enumerated DirectDraw device (dalloc(0xec) by the enumeration callback, d3d.ren 0x35fcc): linked into
// g_DeviceList through its own DLink (m_Link.m_pData points to the node).
struct D3DDeviceNode
{
	DLink		m_Link;					// +0x00
	int			m_bHardware;			// +0x0c (caps bit 0 of the HAL caps)
	GUID		m_Guid;					// +0x10
	GUID		*m_pGuid;				// +0x20 &m_Guid, or NULL for the primary display driver
	char		m_Name[100];			// +0x24
	char		m_Description[100];		// +0x88
};

extern DLink			g_DeviceList;			// 0x1004e0f0 (DECLARE_DLINK)
RMode				*g_pModeList;			// Genuine sibling source name/type; native initial NULL.
D3DDeviceNode		*g_pEnumDevice;			// OURS name; borrowed enumeration callback device, native initial NULL.
DECLARE_STRUCTBANK(g_ObjectBank) // OURS name; native16-byte ObjectLink allocator, original Linux g_ObjectDrawBank.
extern uint8			*g_pCloudMapIntensity;	// 0x10052cb4 (glx.ren name: the panning sky's cloud map grey levels, d3d_draw.cpp)
extern SharedTexture	*g_pLastCloudMap;		// 0x10052ca0 (glx.ren name: the cloud map the grey levels were made from)
extern int				g_SysMem;				// 0x10052c70: the "SysMem" console variable
extern int				g_TextureMemory;		// 0x10052c8c (ours: 0x4000 at Init)
extern int				g_bUseMMX, g_bUseRGB;	// soft.ren 0x1003bb18 / 0x1003bb14 (ours: the "d3dmmx" / "d3drgb" variables)
extern int				g_TexturePageSize;		// 0x10052c94 (ours: 16 at Init)
#ifdef RENDERER_D3D
// BINARY_GUIDED: the six D3D cache flags are owned by d3d_extra_consolevars
// and d3d_draw. The last reset is the frame sequence in common_draw.
extern int ours_FilterCacheValid52b14, ours_DitherCacheValid52b1c;
extern int ours_MipmapBiasCacheValid52b24, ours_FogCacheValid52b40, ours_GammaCacheValid52b48;
extern int g_bWarbleScaleInitted, g_FrameSequenceCounter;
#else
extern int				g_FrameStat0, g_FrameStat1, g_FrameStat2, g_FrameStat3, g_FrameStat4, g_FrameStat5, g_FrameStat6;
#endif
extern int				g_bFogDisabled;			// common_stuff
extern LPDIRECTDRAWCLIPPER	g_pClipper;

int		d3d_EnumerateDevices();				// 0x10036160 (device enumeration unit)
void	d3d_FreeDevice();					// 0x1001ced0 (d3d_init)
void	d3d_TermDevice();					// 0x1001cf90 (d3d_init)
int		d3d_InitDevice(D3DDeviceNode *pDevice, RenderStructInit *pInit);	// 0x1001d210 (d3d_init)
int		d3d_InitFrameStuff();				// 0x1001d180 (d3d_init)
int		d3d_IsNullRenderOn();
void	d3d_StrUpper(char *pStr);			// common_stuff
int		d3d_CountSetBits(uint32 mask);		// common_stuff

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

// Is the surface's pixel format 5-5-5 or 5-6-5 (the only 16-bit formats the renderer draws to)?
int d3d_GetSurfaceFormat(LPDIRECTDRAWSURFACE4 pSurface, int *pb555)
{
	DDPIXELFORMAT format;
	WORD nRBits, nGBits, nBBits;

	memset(&format, 0, sizeof(format));
	format.dwSize = sizeof(format);
	pSurface->GetPixelFormat(&format);

	nRBits = (WORD)d3d_CountSetBits(format.dwRBitMask);
	nGBits = (WORD)d3d_CountSetBits(format.dwGBitMask);
	nBBits = (WORD)d3d_CountSetBits(format.dwBBitMask);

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

void d3d_FreeDDraw()
{
	ShowCursor(TRUE);
	d3d_FreeDevice();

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

	sb_Term(&g_ObjectBank);
}

void d3d_Term()
{
	d3d_FreeDeviceList();
	d3d_TermDevice();
	d3d_FreeDDraw();
}

static D3DDeviceNode* d3d_FindDevice(char *pName)
{
	char szRequested[100], szDevice[100];
	DLink *pCur;
	D3DDeviceNode *pDevice;

	strncpy(szRequested, pName, 100);
	d3d_StrUpper(szRequested);

	for(pCur=g_DeviceList.m_pNext; pCur != &g_DeviceList; pCur=pCur->m_pNext)
	{
		pDevice = (D3DDeviceNode*)pCur->m_pData;
		strncpy(szDevice, pDevice->m_Name, 100);
		d3d_StrUpper(szDevice);
		if(strcmp(szRequested, szDevice) == 0)
			return pDevice;
	}

	return 0;
}

// OURS: assignment in the FindDevice condition retains the native inlined zero-result join.
// OURS: In D3D the empty-name edge goes directly to the fallback scan. ICL then
// emits the selected-device assignment between the failure log and that scan.
// The original condition spelling is uncertain.
int d3d_Init(RenderStructInit *pInit)
{
	char *pWindowed;
	D3DDeviceNode *pDevice;
	DLink *pCur;
	RECT rcDesktop, rcWindow;
	D3DDeviceNode *pTest;
	char *pName;

	d3d_CreateConsoleVariables();
	d3d_ReadConsoleVariables();

	pWindowed = g_pStruct->GetVarValueString(g_pStruct->GetConsoleVar("windowed"));
	g_bRunWindowed = pWindowed ? (atoi(pWindowed) == 1) : 0;

	g_SysMem = (int)g_pStruct->GetVarValueFloat(g_pStruct->GetConsoleVar("SysMem"));

	g_hWnd = pInit->m_hWnd;
	g_TexturePageSize = 16;
	g_bFogDisabled = 0;
	g_TextureMemory = 0x4000;
	g_ScreenScaleX = g_ScreenScaleY = 1;
#ifdef RENDERER_SOFT
	if(g_pStruct->GetVarValueFloat(g_pStruct->GetConsoleVar("pixeldouble")) != 0.0f)
		g_ScreenScaleX = g_ScreenScaleY = 2;
	g_ScreenWidth = pInit->m_Mode.m_Width / g_ScreenScaleX;
	g_ScreenHeight = pInit->m_Mode.m_Height / g_ScreenScaleY;
	g_TexturePageSize = 16;
	g_bFogDisabled = 1;
	g_TextureMemory = 0x800;
	if(g_pStruct->GetVarValueFloat(g_pStruct->GetConsoleVar("d3dmmx")) == 1.0f)
	{
		g_bUseMMX = 1;
	}
	else if(g_pStruct->GetVarValueFloat(g_pStruct->GetConsoleVar("d3drgb")) == 1.0f)
	{
		g_bUseRGB = 1;
		g_TexturePageSize = 16;
	}
#else
	g_ScreenWidth = pInit->m_Mode.m_Width;
	g_ScreenHeight = pInit->m_Mode.m_Height;
#endif

	if(!d3d_EnumerateDevices())
		return 10;

	pDevice = 0;
	pName = pInit->m_Mode.m_InternalName;
#ifdef RENDERER_D3D
	if(!pName[0]) goto Fallback;
#else
	if(pName[0])
#endif
	{
		if((pTest = d3d_FindDevice(pName)) != 0)
		{
#ifdef RENDERER_D3D
			if(d3d_InitDevice(pTest, pInit))
			{
				pDevice = pTest;
				goto Found;
			}
#else
			if(d3d_InitDevice(pTest, pInit) && (pDevice = pTest))
			{
				goto Found;
			}
#endif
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

#ifdef RENDERER_D3D
Fallback:
#endif
	for(pCur=g_DeviceList.m_pNext; pCur != &g_DeviceList; pCur=pCur->m_pNext)
	{
		pTest = (D3DDeviceNode*)pCur->m_pData;
		if(d3d_InitDevice(pTest, pInit))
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

#ifdef RENDERER_D3D
	ours_FilterCacheValid52b14 = ours_DitherCacheValid52b1c = ours_MipmapBiasCacheValid52b24 =
		ours_FogCacheValid52b40 = ours_GammaCacheValid52b48 = g_bWarbleScaleInitted = g_FrameSequenceCounter = 0;
#else
	g_FrameStat0 = g_FrameStat1 = g_FrameStat2 = g_FrameStat3 = g_FrameStat4 = g_FrameStat5 = g_FrameStat6 = 0;
#endif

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

	if(!d3d_GetSurfaceFormat(g_pBackBuffer, &g_bScreen555))
	{
		d3d_Term();
		AddDebugMessage(0, "Unknown DirectDraw surface format.");
		return 1;
	}

	sb_Init2(&g_ObjectBank, 16, 32, 128);
	d3d_InitFrameStuff();

	g_pStruct->m_Width /= g_ScreenScaleX;
	g_pStruct->m_Height /= g_ScreenScaleY;
	return 0;
}


int d3d_IsNullRenderOn()
{
	return !!g_pStruct->GetVarValueFloat(g_pStruct->GetConsoleVar("nullrender"));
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
	pStruct->DeoptimizeSurface = d3d_DeoptimizeSurface;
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
	pStruct->ReadConsoleVariables = d3d_ReadConsoleVariables;
	pStruct->BlitToScreen = d3d_BlitToScreen;
}

