// OURS: reconstructed declarations.
#ifndef ENGINE_PARTICLE_SYSTEM_H
#define ENGINE_PARTICLE_SYSTEM_H

#include "client_de.h"
#include "sprite_lt1.h"

// The released DEParticle prefix carries velocity, color and the next link.
// LTClientDE::AddParticle verifies the extension and the particle head at +0x128.
// PSInit and the particle bank allocations verify the complete system size 0x1c8.
// Include after the DObject definition used by the object manager.
typedef struct PSParticle_t : public DEParticle
{
    DVector m_Pos;
    float m_Lifetime;
    PSParticle_t *m_pPrev;
} PSParticle;

typedef struct ParticleSystem_t : public DObject
{
    PSParticle m_ParticleHead;       // +128
    struct StructBank_t *m_pParticleBank;     // +158
    struct SharedTexture *m_pCurTexture;    // +15c
    DBYTE m_SoftwareR, m_SoftwareG, m_SoftwareB, m_Unknown163;
    Sprite_t *m_pSprite;            // +164
    SpriteTracker_t m_SpriteTracker;// +168, sizeof14
    DVector m_SystemCenter;         // +17c
    float m_SystemRadius;           // +188
    DVector m_OldCenter;            // +18c
    float m_OldRadius;              // +198
    DDWORD m_nParticles, m_nChangedParticles; // +19c,1a0
    DVector m_MinPos, m_MaxPos;     // +1a4,1b0
    float m_GravityAccel, m_ParticleRadius; // +1bc,1c0
    DDWORD m_PSFlags;              // +1c4
} ParticleSystem;

#endif
