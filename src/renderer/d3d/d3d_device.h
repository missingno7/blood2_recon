#ifndef D3D_DEVICE_H
#define D3D_DEVICE_H

#include "r_common.h"

extern DLink g_DeviceList;
extern LPDIRECT3DVIEWPORT3 g_pD3DViewport;
extern LPDIRECTDRAWCOLORCONTROL g_pColorControl;
extern LPDIRECTDRAWSURFACE4 g_pZBuffer;
extern int g_bGouraudFullbriteCapable; // Name from Shogo glx.ren.
extern int g_bLightAddPolyCapable; // ONE/ONE blending. Name from Shogo glx.ren.
extern int g_bZBufferEnable; // Tracks the ZENABLE device state.
extern int g_bZBufferHSR; // Inverse of the ZBUFFERLESSHSR capability.
extern int g_bLightmapCapable; // Name from Shogo glx.ren.
extern int g_bSinglePassLM; // Force1Pass still requires device support.
extern int g_bShadowCapable; // Cleared for PowerVR and Permedia 2.

void r_Toupper(char *pStr);

#endif
