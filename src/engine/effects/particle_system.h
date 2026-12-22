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
    PSParticle  m_ParticleHead;     // +0x128 list head [LTClientDE::AddParticle, ci_GetParticles]
    struct StructBank_t *m_pParticleBank;   // +0x158 [LTClientDE::AddParticle: sb_Allocate; ci_RemoveParticle]
    struct SharedTexture *m_pCurTexture;    // +0x15c
    DBYTE       m_SoftwareR;        // +0x160 [ci_SetSoftwarePSColor] (A)
    DBYTE       m_SoftwareG;        // +0x161 (A)
    DBYTE       m_SoftwareB;        // +0x162 (A)
    DBYTE       m_Unknown163;
    struct Sprite_t *m_pSprite;     // +0x164
    SpriteTracker_t m_SpriteTracker;    // +0x168, 0x14 bytes
    DVector     m_SystemCenter;     // +0x17c
    float       m_SystemRadius;     // +0x188
    DVector     m_OldCenter;        // +0x18c
    float       m_OldRadius;        // +0x198
    DDWORD      m_nParticles;       // +0x19c (A)
    DDWORD      m_nChangedParticles;    // +0x1a0 (A)
    DVector     m_MinPos;           // +0x1a4 (A)
    DVector     m_MaxPos;           // +0x1b0 (A)
    float       m_GravityAccel;     // +0x1bc [ci_SetupParticleSystem] (A)
    float       m_ParticleRadius;   // +0x1c0 (A)
    DDWORD      m_PSFlags;          // +0x1c4 PS_ flags (name ours; AVP2 m_Unknown260)
} ParticleSystem;

#endif
