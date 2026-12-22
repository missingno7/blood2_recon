// BINARY_GUIDED shared particle layout for the particle unit and SDL3 port.
// OURS names; released DEParticle/PSParticle and B2/SDK field reads constrain it.
#ifndef LT1_PARTICLE_H
#define LT1_PARTICLE_H
#include "r_common.h"
#include <stddef.h>
struct SharedTexture;
struct PSParticle_t
{
    DVector velocity, color;
    PSParticle_t *next;
    DVector position;
    float lifetime;
    PSParticle_t *previous;
};
// The particle-system object fields the renderer reads (B2 r_DrawParticleSystem and its batch). Field names are
// provisional; the batch reads only the colour, the driver the rest, including the embedded head's next pointer.
struct ParticleSystem_t
{
    uint8 unknown00[0x30];
    uint8 colorRGBA[4];             // DObject color +0x30
    uint8 unknown34[4];
    DVector position;               // +0x38
    float rotation[4];              // +0x44
    DVector scale;                  // +0x54
    uint8 unknown60[0xe0];
    PSParticle_t *firstParticle;     // embedded particle head next, +0x140
    uint8 unknown144[0x18];
    SharedTexture *texture;          // +0x15c
    uint8 particleRGB[3];            // soft 0x1ab66..0x1aba4
    uint8 unknown163[0x39];
    int particleCount;               // +0x19c
    uint8 unknown1a0[0x20];
    float particleRadius;            // +0x1c0
    uint32 particleFlags;            // +0x1c4
};
typedef char OursPortParticleSize[(sizeof(PSParticle_t)==0x30)?1:-1];
typedef char OursPortParticleNext[(offsetof(PSParticle_t,next)==0x18)?1:-1];
typedef char OursPortParticlePosition[(offsetof(PSParticle_t,position)==0x1c)?1:-1];
typedef char OursPortParticleColor[(offsetof(ParticleSystem_t,colorRGBA)==0x30)?1:-1];
typedef char OursPortParticleSystemPosition[(offsetof(ParticleSystem_t,position)==0x38)?1:-1];
typedef char OursPortParticleSystemRotation[(offsetof(ParticleSystem_t,rotation)==0x44)?1:-1];
typedef char OursPortParticleSystemScale[(offsetof(ParticleSystem_t,scale)==0x54)?1:-1];
typedef char OursPortParticleSystemHead[(offsetof(ParticleSystem_t,firstParticle)==0x140)?1:-1];
typedef char OursPortParticleSystemTexture[(offsetof(ParticleSystem_t,texture)==0x15c)?1:-1];
typedef char OursPortParticleSystemCount[(offsetof(ParticleSystem_t,particleCount)==0x19c)?1:-1];
typedef char OursPortParticleSystemRadius[(offsetof(ParticleSystem_t,particleRadius)==0x1c0)?1:-1];
typedef char OursPortParticleSystemFlags[(offsetof(ParticleSystem_t,particleFlags)==0x1c4)?1:-1];
// The batch helper (B2 0xbd00, SDK 0xd720) is a static function of d3d_particle_driver.cpp: -Qip gives it a
// register entry (system/list/count in EAX/EDX/ECX, the radius in x87 ST0, matrix and mode on the stack).
#endif
