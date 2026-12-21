// Blood II 2.1 Direct3D renderer data. RVAs refer to the read-only Blood II 2.1 d3d.ren.
// The ViewParams members already have storage in common_draw.cpp.
#include "r_common.h"

class TLVertex;
struct DynamicLight;
struct LTObject;
struct TagDrawContext;

LPDIRECT3DDEVICE3 g_pD3DDevice;       // OURS: owner unit unknown, address 0x53238
int g_NormalTextureStage;           // OURS: owner unit unknown, address 0x5307c
LPDIRECTDRAW4 g_pDirectDraw;         // OURS: owner unit unknown, address 0x52b08
TLVertex *g_pTLVertexBuffer;         // OURS: owner unit unknown, address 0x53058
int g_LightmapTextureStage;          // OURS: owner unit unknown, address 0x53078
int g_bZBufferEnable;                // OURS: owner unit unknown, address 0x53234
LPDIRECTDRAWSURFACE4 g_pOffscreen;   // OURS: owner unit unknown, address 0x52afc
LPDIRECTDRAWSURFACE4 g_pBackBuffer;  // OURS: owner unit unknown, address 0x52b00
int g_bLightmapping;                 // OURS: owner unit unknown, address 0x53224
int g_bIn3D;                         // OURS: owner unit unknown, address 0x53074
int g_nTLVertexBuffer;               // OURS: owner unit unknown, address 0x53050
LPDIRECTDRAWSURFACE4 g_pPrimary;     // OURS: owner unit unknown, address 0x52b04
int g_bAdditiveBlend;                // OURS: owner unit unknown, address 0x53218
int g_bAlphaBlend;                   // OURS: owner unit unknown, address 0x53220
int g_bInOptimized2D;                // OURS: owner unit unknown, address 0x53070
int g_bZBufferHSR;                   // OURS: owner unit unknown, address 0x53214
float g_EnvVAdd;                     // OURS: owner unit unknown, address 0x52534
float g_EnvUAdd;                     // OURS: owner unit unknown, address 0x52538
float g_EnvVScale;                   // OURS: owner unit unknown, address 0x52530
float g_EnvUScale;                   // OURS: owner unit unknown, address 0x5252c
DynamicLight *g_ObjectDynamicLights[40]; // OURS: owner unit unknown, address 0x5293c
int g_TexturePageSize;               // OURS: owner unit unknown, address 0x52c94
int g_TextureMemory;                 // OURS: owner unit unknown, address 0x52c8c
int g_bOnePassLightmapping;          // OURS: owner unit unknown, address 0x5321c
LPDIRECT3DVIEWPORT3 g_pD3DViewport;   // OURS: owner unit unknown, address 0x53228
int g_nVisibleLeaves;                // OURS: owner unit unknown, address 0x529f4
LPDIRECTDRAWSURFACE4 g_pZBuffer;     // OURS: owner unit unknown, address 0x52af8
LPDIRECTDRAWCOLORCONTROL g_pColorControl; // OURS: owner unit unknown, address 0x52af4
int g_bNoFullbrites;                 // OURS: owner unit unknown, address 0x5320c
int g_bShadows;                      // OURS: owner unit unknown, address 0x53210
DLink g_NoZSpriteList;               // OURS: owner unit unknown, address 0x547bc
DLink g_SpriteList;                  // OURS: owner unit unknown, address 0x547b0
DLink g_TranslucentWorldModelList;   // OURS: owner unit unknown, address 0x547dc
DLink g_SolidWorldModelList;         // OURS: owner unit unknown, address 0x547d0
DLink g_TranslucentPolyGridList;     // OURS: owner unit unknown, address 0x5370c
DLink g_SolidPolyGridList;           // OURS: owner unit unknown, address 0x53700
LTObject **g_ObjectOutputLimit;      // OURS: owner unit unknown, address 0x54fe0
TagDrawContext *g_pTagDrawContext;    // OURS: owner unit unknown, address 0x54fe4
uint32 ours_ModelTermState_522d0;    // OURS: owner unit unknown, address 0x522d0
IUnknown *ours_ModelReleaseObject_522d4; // OURS: owner unit unknown, address 0x522d4
int g_SysMem;                        // OURS: owner unit unknown, address 0x52c70
int g_nRendersSinceClear;            // OURS: owner unit unknown, address 0x52cd8
DDPIXELFORMAT g_ZBufferFormat;       // OURS: owner unit unknown, address 0x53080
int g_bWantZBufferFormat;            // OURS: owner unit unknown, address 0x530a0
LPDIRECT3D3 g_pDirect3D;              // OURS: owner unit unknown, address 0x53230
LPDIRECT3DMATERIAL3 g_pD3DMaterial;   // OURS: owner unit unknown, address 0x5322c
RECT g_ScreenLockRect;               // OURS: owner unit unknown, address 0x53244
int g_bScreenLocked;                 // OURS: owner unit unknown, address 0x53240
uint32 g_nSkyClipperPolies;           // OURS: owner unit unknown, address 0x54fd0
int g_VisibilityChildObjectCount;    // OURS: owner unit unknown, address 0x555bc
LTObject **g_VisibilityChildObjects; // OURS: owner unit unknown, address 0x555b4
LTObject **g_VisibilityObjectCursor; // OURS: owner unit unknown, address 0x555b8
uint8 *g_VisibilityBits;             // OURS: owner unit unknown, address 0x54fec
uint32 g_VisibilityBitIndex;         // OURS: owner unit unknown, address 0x54fe8
