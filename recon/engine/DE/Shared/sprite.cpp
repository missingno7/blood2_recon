// OURS: reconstructed text and layout views; native-name evidence and uncertainty follow.
// Evidence: sibling sprite symbols, measured B2.1 fields and structural AVP2 comparisons.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: sprite.cpp (Shogo Mac symbol evidence; path is unconfirmed).
// Seed evidence: AVP2-Reconstructed sprite declarations used only as structural evidence;
// seed text is not copied. Its licence status is unclear, so implementation text here is OURS.
// Names/offsets are checked against Client.exe 2.1 bodies at 0x63c00/0x63c60; some member
// labels remain OURS hypotheses. Verified by strict Client.exe private full-module build.

#include "sprite_lt1.h"

void dfree(void *pMemory);

void spr_Destroy(Sprite_t *pSprite)
{
    unsigned long i;
    if(pSprite->m_Anims)
    {
        for(i = 0; i < pSprite->m_nAnims; ++i)
        {
            if(pSprite->m_Anims[i].m_Frames)
                dfree(pSprite->m_Anims[i].m_Frames);
        }
        dfree(pSprite->m_Anims);
    }
    dfree(pSprite);
}

void spr_InitTracker(SpriteTracker_t *pTracker, Sprite_t *pSprite)
{
    pTracker->m_pSprite = pSprite;
    pTracker->m_pCurAnim = pSprite->m_Anims;
    if(pTracker->m_pCurAnim->m_nFrames > 0)
    {
        pTracker->m_pCurFrame = pTracker->m_pCurAnim->m_Frames;
        pTracker->m_MsCurTime = 0;
        pTracker->m_Flags = 3;
    }
    else
    {
        pTracker->m_pCurFrame = 0;
        pTracker->m_MsCurTime = 0;
        pTracker->m_Flags = 3;
    }
}

void spr_UpdateTracker(SpriteTracker_t *pTracker, unsigned long msFrameTime)
{
    SpriteAnim_t *pAnim = pTracker->m_pCurAnim;
    unsigned long nTicksPerFrame;
    if(!pAnim || !pAnim->m_AnimLength)
        goto no_frame;
    if(pTracker->m_Flags & 1)
        pTracker->m_MsCurTime += msFrameTime;
    if(pTracker->m_MsCurTime >= pAnim->m_AnimLength && !(pTracker->m_Flags & 2))
        pTracker->m_MsCurTime = pAnim->m_AnimLength - 1;
    else
        pTracker->m_MsCurTime %= pAnim->m_AnimLength;
    nTicksPerFrame = 1000 / pAnim->m_FrameRate;
    pTracker->m_pCurFrame = pAnim->m_Frames +
        ((pTracker->m_MsCurTime / nTicksPerFrame) % pAnim->m_nFrames);
    return;
no_frame:
    pTracker->m_pCurFrame = 0;
}
