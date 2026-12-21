// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original TU: unknown. UpdateAnimations is at Client.exe RVA 0x1bf0, outside the main
// ClientMgr body; the nearby client-manager relationship is evidence, not TU attribution.
// Seed: AVP2 cobject.cpp and mss.h (licence unclear); generic signature/type lines use copy ranges.
// OURS: structures and the remaining body are binary-layout reconstructions.
// Names are hypotheses except where independently shared with the private sprite candidate.
// Verified: Client.exe strict exact at RVA 0x1bf0 in a private full-module build.
typedef unsigned char	U8;
typedef unsigned long	U32;
typedef unsigned short	U16;
class CClientMgr;
#include "sprite_lt1.h"
#include "client_time_data.h"
struct SpriteSurfaceView { void *m_pSurface; SpriteSurfaceView *m_pNext; U32 m_Unknown08; SpriteTracker_t m_Tracker; };
struct SurfaceView { U8 m_Unknown00[0x48]; void *m_pTexture; };
struct ShellView { U8 m_Unknown00[0x2c]; float m_GameFrameTime; };
struct ClientMgrView { U8 m_Unknown00[0xd50]; SpriteSurfaceView *m_pSurfaceSprites; U8 m_UnknownD54[0x2ac]; ShellView *m_pCurShell; };

void UpdateAnimations(CClientMgr *pClientMgr)
{
    ClientMgrView *pMgr;
    ShellView *pShell;
    SpriteSurfaceView *pCur;
    U32 msFrameTime;
    pMgr = (ClientMgrView *)pClientMgr;
    pShell = pMgr->m_pCurShell;
    if(pShell)
	{
        msFrameTime = (U32)(pShell->m_GameFrameTime * g_ClientMillisecondsPerSecond_OURS);
        if(msFrameTime > 0)
		{
            for(pCur = pMgr->m_pSurfaceSprites; pCur; pCur = pCur->m_pNext)
			{
                spr_UpdateTracker(&pCur->m_Tracker, msFrameTime);
                if(pCur->m_Tracker.m_pCurFrame)
                    ((SurfaceView *)pCur->m_pSurface)->m_pTexture = (void *)pCur->m_Tracker.m_pCurFrame->m_Value;
				}
			}
		}
	}

// OURS shared read-only data identity; native time-conversion value.
extern const float g_ClientMillisecondsPerSecond_OURS = 1000.0f;
