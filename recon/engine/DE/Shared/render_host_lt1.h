// RECONSTRUCTED LT1 host renderer ABI. OURS member labels where native names
// are unknown. Offsets: Blood II Client, renderer SDK and retail dual oracles.
// Seeded from the recovered render.cpp and surface views; no LT2 alpha slots.
#ifndef RENDER_HOST_LT1_OURS_H
#define RENDER_HOST_LT1_OURS_H
struct SharedTexture; struct DEPalette; struct DEPalMgr_t;
struct RenderStructInit_t;
struct BlitRequest {
    void *m_hBuffer;
    DDWORD m_BlitOptions,m_TransparentColor;
    DRect *m_pSrcRect,*m_pDestRect;
};
struct RenderStruct_t {
    void *m_EngineCallback[13];
    unsigned long m_Width,m_Height;
    BOOL m_bInitted;
    unsigned long m_Unknown40[2],m_TextureMemory,m_TextureMemory8Bit;
    int (*Init)(RenderStructInit_t *);
    void (*Term)();
    void (*SetSoftSky)(SharedTexture **);
    void (*BindTexture)(SharedTexture *);
    void (*UnbindTexture)(SharedTexture *);
    DBOOL (*QueryDeletePalette)(DEPalette *);
    void (*SetMasterPalette)(SharedTexture *);
    BYTE m_Unrecovered6C[0xa4-0x6c];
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
    void (*BlitToScreen)(BlitRequest *);
    void (*BlitFromScreen)(BlitRequest *);
    BYTE m_UnrecoveredD4[0x108-0xd4];
    HINSTANCE m_hRenderDLL;
    DEPalMgr_t *m_PaletteList;
};
#endif
