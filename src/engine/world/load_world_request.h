// OURS: world loader request. Original file name unknown.
#ifndef ENGINE_LOAD_WORLD_REQUEST_H
#define ENGINE_LOAD_WORLD_REQUEST_H

// w_LoadWorld takes a 0x14 request and calls the progress callback with m_pPingUser.
struct LoadWorldRequest_t
{
    DStream                   *m_pFile;
    struct SurfaceEffectReg_t *m_pSurfaceEffects;
    void                      (*m_PingFn)(void *pUser); // Called between world models.
    void                      *m_pPingUser;
    struct MainWorld_t        **m_ppWorld;          // Loader output.
};

#endif
