// Blood II 2.1 Direct3D renderer data. RVAs refer to the read-only Blood II 2.1 d3d.ren.
// The ViewParams_t members already have storage in common_draw.cpp.
#include "r_common.h"

class TLVertex;
struct DynamicLight_t;
class DObject;
struct VisitPVSRequest;

LPDIRECT3DDEVICE3 g_pD3DDevice;       // OURS: owner unit unknown, address 0x53238
int g_NormalTextureStage;           // owner unit unknown, address 0x5307c
LPDIRECTDRAW4 g_pDirectDraw;         // OURS: owner unit unknown, address 0x52b08
TLVertex *g_VertexQ;         // owner unit unknown, address 0x53058
int g_LightmapTextureStage;          // owner unit unknown, address 0x53078
int g_bZBufferEnable;                // OURS: owner unit unknown, address 0x53234
LPDIRECTDRAWSURFACE4 g_pOffscreen;   // OURS: owner unit unknown, address 0x52afc
LPDIRECTDRAWSURFACE4 g_pBackBuffer;  // OURS: owner unit unknown, address 0x52b00
int g_bLightmapCapable;                 // owner unit unknown, address 0x53224
int g_bIn3D;                         // owner unit unknown, address 0x53074
int g_VertexQSize;               // owner unit unknown, address 0x53050
LPDIRECTDRAWSURFACE4 g_pPrimary;     // OURS: owner unit unknown, address 0x52b04
int g_bLightAddPolyCapable;                // owner unit unknown, address 0x53218
int g_bGouraudFullbriteCapable;                   // owner unit unknown, address 0x53220
int g_bInOptimized2D;                // owner unit unknown, address 0x53070
int g_bZBufferHSR;                   // OURS: owner unit unknown, address 0x53214
float g_EnvVAdd;                     // owner unit unknown, address 0x52534
float g_EnvUAdd;                     // owner unit unknown, address 0x52538
float g_EnvVScale;                   // owner unit unknown, address 0x52530
float g_EnvUScale;                   // owner unit unknown, address 0x5252c
DynamicLight_t *g_VisibleLights[40]; // owner unit unknown, address 0x5293c
int g_TexturePageSize;               // OURS: owner unit unknown, address 0x52c94
int g_TextureMemory;                 // OURS: owner unit unknown, address 0x52c8c
int g_bSinglePassLM;          // owner unit unknown, address 0x5321c
LPDIRECT3DVIEWPORT3 g_pD3DViewport;   // OURS: owner unit unknown, address 0x53228
int g_nVisibleLeaves;                // owner unit unknown, address 0x529f4
LPDIRECTDRAWSURFACE4 g_pZBuffer;     // OURS: owner unit unknown, address 0x52af8
LPDIRECTDRAWCOLORCONTROL g_pColorControl; // OURS: owner unit unknown, address 0x52af4
int g_bPowerVR;                 // OURS: owner unit unknown, address 0x5320c
int g_bShadowCapable;                      // owner unit unknown, address 0x53210
DLink g_NoZSprites;               // owner unit unknown, address 0x547bc
DLink g_TranslucentSprites;                  // owner unit unknown, address 0x547b0
DLink g_TranslucentWorldModels;   // owner unit unknown, address 0x547dc
DLink g_SolidWorldModels;         // owner unit unknown, address 0x547d0
DLink g_TranslucentPolyGrids;     // owner unit unknown, address 0x5370c
DLink g_SolidPolyGrids;           // owner unit unknown, address 0x53700
DObject **g_pMaxStackPos;      // owner unit unknown, address 0x54fe0
VisitPVSRequest *g_pVisitPVSRequest;    // owner unit unknown, address 0x54fe4
uint32 ours_ModelTermState_522d0;    // OURS: owner unit unknown, address 0x522d0
IUnknown *ours_ModelReleaseObject_522d4; // OURS: owner unit unknown, address 0x522d4
int g_SysMem;                        // OURS: owner unit unknown, address 0x52c70
int g_nRendersSinceClear;            // owner unit unknown, address 0x52cd8
DDPIXELFORMAT g_ZBufferFormat;       // OURS: owner unit unknown, address 0x53080
int g_bWantZBufferFormat;            // OURS: owner unit unknown, address 0x530a0
LPDIRECT3D3 g_pDirect3D;              // OURS: owner unit unknown, address 0x53230
LPDIRECT3DMATERIAL3 g_pD3DMaterial;   // OURS: owner unit unknown, address 0x5322c
RECT g_ScreenLockRect;               // OURS: owner unit unknown, address 0x53244
int g_bScreenLocked;                 // OURS: owner unit unknown, address 0x53240
uint32 g_nVisiblePolies;           // owner unit unknown, address 0x54fd0
int nNewList;    // static local of RecurseAndCallback in Shogo; address 0x555bc
DObject **pNewList; // static local of RecurseAndCallback in Shogo; address 0x555b4
DObject **pTempObjects; // static local of RecurseAndCallback in Shogo; address 0x555b8
uint8 *g_TraverseData;             // owner unit unknown, address 0x54fec
uint32 g_TraverseBit;         // owner unit unknown, address 0x54fe8
