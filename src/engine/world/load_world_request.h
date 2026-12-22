// OURS: reconstructed LT1 declarations.
#ifndef ENGINE_LOAD_WORLD_REQUEST_H
#define ENGINE_LOAD_WORLD_REQUEST_H

// w_LoadWorld takes a 0x14 request and calls the progress callback with m_pPingUser.
struct LoadWorldRequest_t
{
    DStream                   *m_pFile;             // +0x00
    struct SurfaceEffectReg_t *m_pSurfaceEffects;   // +0x04
    void                      (*m_PingFn)(void *pUser); // +0x08 called between the world models
    void                      *m_pPingUser;         // +0x0c
    struct MainWorld_t        **m_ppWorld;          // +0x10 the result
};

#endif
