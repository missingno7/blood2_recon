// OURS: reconstructed text and layout views; native-name evidence and uncertainty follow.
// Evidence: sibling sprite symbols, measured B2.1 fields and structural AVP2 comparisons.
// Original header: unknown; OURS shared sprite layout view. Verification: consuming Client.exe TUs.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Seed evidence: AVP2-Reconstructed sprite declarations are used as structural evidence only;
// no seed text is copied. Licence status is unclear. Member names below are OURS hypotheses.
// Layout facts are checked against Client.exe 2.1 sprite functions at 0x63c00..0x63ca0.
#ifndef ENGINE_SPRITE_LT1_H
#define ENGINE_SPRITE_LT1_H

#include "dlink.h"

struct SharedTexture;

struct SpriteEntry_t
{
    SharedTexture *m_pTex;
};

struct SpriteAnim_t
{
    char m_Name[0x20];
    SpriteEntry_t *m_Frames;
    unsigned long m_nFrames;
    unsigned long m_AnimLength;
    unsigned long m_FrameRate;
    unsigned char m_Keyed;
    unsigned char private_31[3];
    unsigned long m_ColourKey;
    unsigned char m_Translucent;
    unsigned char private_39[3];
};

struct Sprite_t
{
    DLink m_Link;
    SpriteAnim_t *m_Anims;
    unsigned long m_nAnims;
};

struct SpriteTracker_t
{
    Sprite_t *m_pSprite;
    SpriteAnim_t *m_pCurAnim;
    SpriteEntry_t *m_pCurFrame;
    unsigned long m_MsCurTime;
    unsigned long m_Flags;
};

void spr_Destroy(Sprite_t *pSprite);  // 0x63c00 (S)
void spr_InitTracker(SpriteTracker_t *pTracker, Sprite_t *pSprite);
void spr_UpdateTracker(SpriteTracker_t *pTracker, unsigned long msFrameTime);

#endif
