// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: unknown. UpdateAnimations is at Client.exe RVA 0x1bf0, outside the main
// ClientMgr body; the nearby client-manager relationship is evidence, not TU attribution.
// Seed: AVP2 cobject.cpp and mss.h (licence unclear); generic signature/type lines use copy ranges.
// OURS: structures and the remaining body are binary-layout reconstructions.
// Names remain hypotheses except for shared sprite declarations.
// Client.exe 0x1bf0.
class CClientMgr;
#include "clientshell_surface_sprite.h"
#include "client_time_data.h"
struct SurfaceView { unsigned char m_Unknown00[0x48]; void *m_pTexture; };
struct ShellView { unsigned char m_Unknown00[0x2c]; float m_GameFrameTime; };
struct ClientMgrView { unsigned char m_Unknown00[0xd50]; SurfaceSprite *m_pSurfaceSprites; unsigned char m_UnknownD54[0x2ac]; ShellView *m_pCurShell; };

void UpdateAnimations(CClientMgr *pClientMgr)
{
    ClientMgrView *pMgr;
    ShellView *pShell;
    SurfaceSprite *pCur;
    unsigned long msFrameTime;
    pMgr = (ClientMgrView *)pClientMgr;
    pShell = pMgr->m_pCurShell;
    if(pShell)
	{
        msFrameTime = (unsigned long)(pShell->m_GameFrameTime * g_ClientMillisecondsPerSecond_OURS);
        if(msFrameTime > 0)
		{
            for(pCur = pMgr->m_pSurfaceSprites; pCur; pCur = pCur->m_pNext)
			{
                spr_UpdateTracker(&pCur->m_SpriteTracker, msFrameTime);
                if(pCur->m_SpriteTracker.m_pCurFrame)
                    ((SurfaceView *)pCur->m_pSurface)->m_pTexture = pCur->m_SpriteTracker.m_pCurFrame->m_pTex;
				}
			}
		}
	}

// OURS shared read-only data identity; native time-conversion value.
extern const float g_ClientMillisecondsPerSecond_OURS = 1000.0f;
