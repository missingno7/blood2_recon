// Reconstructed source, not original Monolith source.
// Animated sprite textures on BSP surfaces. Original file name unknown.
// Related source is AVP2-Reconstructed src/client/cobject.cpp.
// UpdateAnimations is at Client.exe 0x1bf0.
#include "servermgr_lt1.h"
#include "clientmgr_lt1.h"
#include "clientshell_surface_sprite.h"
#include "client_time_data.h"
typedef SharedTexture SharedTexture_t;
#include "world_surface.h"

// Refresh the textures of BSP surfaces that use animated sprites.
void UpdateAnimations(CClientMgr *pClientMgr)
{
    CClientShell *pShell;
    SurfaceSprite *pCur;
    unsigned long msFrameTime;

    pShell = pClientMgr->m_pCurShell;
    if(pShell)
    {
        msFrameTime = (unsigned long)(pShell->m_GameFrameTime * g_ClientMillisecondsPerSecond_OURS);
        if(msFrameTime > 0)
        {
            for(pCur = (SurfaceSprite *)pClientMgr->m_SurfaceSprites; pCur; pCur = pCur->m_pNext)
            {
                spr_UpdateTracker(&pCur->m_SpriteTracker, msFrameTime);
                if(pCur->m_SpriteTracker.m_pCurFrame)
                    pCur->m_pSurface->m_pTexture = pCur->m_SpriteTracker.m_pCurFrame->m_pTex;
            }
        }
    }
}

// Milliseconds per second, shared by the client animation update routines.
extern const float g_ClientMillisecondsPerSecond_OURS = 1000.0f;
