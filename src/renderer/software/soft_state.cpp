// Software renderer storage. The Windows TU owners are provisional.
// Blood II references and Shogo soft.ren symbols give the types and extents.
#include "r_common.h"
#include "r_object_types.h"
#include "r_world.h"


// Soft.ren 0x3b99c..0x3bb84: display and device state.
LPDIRECTDRAWSURFACE4 g_pOffscreen, g_pBackBuffer, g_pPrimary;
LPDIRECTDRAW4 g_pDirectDraw;
int g_bSoftwareRGB, g_bSoftwareMMX, g_SysMem;
int g_TexturePageSize, g_TextureMemory;
int g_bBilinearInitted, g_bDitherInitted, g_bMipmapBiasInitted;
int g_bFogInitted, g_bGammaInitted, g_bWarbleScaleInitted;
int g_bScreenLocked;
RECT g_ScreenLockRect;

// 0x5bdfc..0x5be1c and the device pitch at 0x40044.
uint32 *g_pZbuffer;
int g_ZPitch, g_ZBPitch, g_ZBPitchDWords;
int g_ScreenPitch, g_ScreenPitchWords;
uint32 g_dwScreenWidth, g_dwScreenHeight, g_dwScreenWidthFixed;
uint8 *g_pScreenBytes;

// Frame lighting and world traversal.
int g_nVisibleLeaves;
float g_EnvUScale, g_EnvVScale, g_EnvUAdd, g_EnvVAdd;
SharedTexture *g_pLastCloudMap;
uint32 g_CloudMapMask[2], g_CloudMapSize[2];
uint8 *g_pCloudMapIntensity;

// Texture coordinate scales.
float g_uMul, g_vMul;
