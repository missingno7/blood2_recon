// RECONSTRUCTED LT1 host renderer ABI. OURS member labels where native names
// are unknown. Offsets: Blood II Client, renderer SDK and retail dual oracles.
// Seeded from the recovered render.cpp and surface views; no LT2 alpha slots.
// Slots 0x6c..0xa0 and 0xd0..0xe0: docs/seed_pass/renderer.md (RenderDLLSetup stores, identical 34 slots in
// B1.0..B2.1 and SDK d3d/soft.ren) and the Client callers' measured absolute addresses (0x4911c0..0x491238),
// which previously were declared as separate OURS globals (g_RenderClear, g_RenderWidth, ...). Function-pointer
// signatures follow the Client call sites; names follow the AVP2/D-source members.
#ifndef ENGINE_RENDER_HOST_LT1_H
#define ENGINE_RENDER_HOST_LT1_H
struct SharedTexture; struct DEPalette_t; struct DEPalMgr_t;
struct RenderStructInit_t; struct RenderContextInit_t; struct SceneDesc_t;
struct BlitRequest {
    void *m_hBuffer;
    DDWORD m_BlitOptions,m_TransparentColor;
    DRect *m_pSrcRect,*m_pDestRect;
};
#define NUM_GLOBALPAN_TYPES 2       // (A) name; value [ci_SetGlobalPanTexture: cmp 2]
typedef struct GlobalPanInfo_t {    // (A) GlobalPanInfo, 0x14 bytes (renderer loop stride 0x14)
    SharedTexture *m_pTexture;      // +0x00
    float m_xOffset, m_zOffset;     // +0x04
    float m_xScale, m_zScale;       // +0x0c
} GlobalPanInfo;
struct RenderStruct_t {
    void *GetAttachmentObject;
    void *GetTexture;
    void *FreeTexture;
    void *DLinkToPalette;
    void *GetPaletteColors;
    void *GetPaletteUserData;
    void *SetPaletteUserData;
    void *RunConsoleString;
    void *CPrint;
    void *GetConsoleVar;
    void *GetVarValueFloat;
    void *GetVarValueString;
    void *BlastServer;
    unsigned long m_Width,m_Height;                 // +0x34
    BOOL m_bInitted;                                // +0x3c
    unsigned long m_SceneTextureMemory,m_SceneLightmapMemory;  // +0x40 (OURS names: memorywatch "Textures"/"Lightmaps")
    unsigned long m_TextureMemory,m_MPTextureMemorySaved;      // +0x48 (OURS names; memorywatch "MP Memory Saved")
    int (*Init)(RenderStructInit_t *);              // +0x50
    void (*Term)();
    void (*SetSoftSky)(SharedTexture **);
    void (*BindTexture)(SharedTexture *);
    void (*UnbindTexture)(SharedTexture *);
    DBOOL (*QueryDeletePalette)(DEPalette_t *);
    DBOOL (*SetMasterPalette)(SharedTexture *);     // +0x68 (ClientMgr tests the result)
    void *(*CreateContext)(RenderContextInit_t *);  // +0x6c
    void (*DeleteContext)(void *);                  // +0x70
    void (*Clear)(DRect *, DDWORD);                 // +0x74
    void (*Start3D)();                              // +0x78
    void (*End3D)();                                // +0x7c
    DBOOL (*IsIn3D)();                              // +0x80
    void (*StartOptimized2D)();                     // +0x84
    void (*EndOptimized2D)();                       // +0x88
    DBOOL (*IsInOptimized2D)();                     // +0x8c
    int (*RenderScene)(SceneDesc_t *);              // +0x90
    void (*RenderCommand)(int, char **);            // +0x94
    void *(*GetRenderInfo)(char *);                 // +0x98 (D source GetHook; de_video asks "LPDIRECTDRAW")
    void (*SwapBuffers)();                          // +0x9c
    int (*GetInfoFlags)();                          // +0xa0
    int (*GetBufferFormat)();
    void *(*CreateSurface)(DDWORD,DDWORD);
    void (*DeleteSurface)(void *);
    void (*GetSurfaceInfo)(void *,DDWORD *,DDWORD *,long *);
    void *(*LockSurface)(void *);
    void (*UnlockSurface)(void *);
    DBOOL (*OptimizeSurface)(void *,DDWORD);
    void (*UnoptimizeSurface)(void *);
    DBOOL (*LockScreen)(int,int,int,int,void **,long *);
    void (*UnlockScreen)();
    void (*BlitToScreen)(BlitRequest *);            // +0xcc
    void (*MakeScreenShot)(char *);                 // +0xd0 (d3d 0x1f140 / soft 0x5380)
    void (*ReadConsoleVariables)();                 // +0xd4
    DDWORD m_UnknownD8;                             // +0xd8 (not cleared by the soft reset)
    SharedTexture *m_pEnvMapTexture;                // +0xdc (console command EnvMap)
    GlobalPanInfo m_GlobalPans[NUM_GLOBALPAN_TYPES];  // +0xe0
    HINSTANCE m_hRenderDLL;                         // +0x108
    DEPalMgr_t *m_PaletteList;                      // +0x10c
};
#endif
