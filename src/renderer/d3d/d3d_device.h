#ifndef D3D_DEVICE_H
#define D3D_DEVICE_H

#include "r_common.h"

extern DLink g_DeviceList; // d3d.ren 2.1 RVA 0x4e0f0.
extern LPDIRECT3DVIEWPORT3 g_pD3DViewport; // d3d.ren 2.1 RVA 0x53228.
extern LPDIRECTDRAWCOLORCONTROL g_pColorControl; // d3d.ren 2.1 RVA 0x52af4.
extern LPDIRECTDRAWSURFACE4 g_pZBuffer; // d3d.ren 2.1 RVA 0x52af8.
extern int g_bGouraudFullbriteCapable; // RVA 0x53220 (glx.ren: g_bGouraudFullbriteCapable).
extern int g_bLightAddPolyCapable; // RVA 0x53218, ONE/ONE (glx.ren: g_bLightAddPolyCapable).
extern int g_bZBufferEnable; // RVA 0x53234, ZENABLE device state.
extern int g_bZBufferHSR; // RVA 0x53214 (SDK 24.2a RVA 0x49204), inverse of ZBUFFERLESSHSR.
extern int g_bLightmapCapable; // RVA 0x53224 (glx.ren: g_bLightmapCapable).
extern int g_bSinglePassLM; // RVA 0x5321c, Force1Pass subject to device support.
extern int g_bShadowCapable; // RVA 0x53210, cleared for PowerVR and Permedia 2.

void r_Toupper(char *pStr);

#endif
