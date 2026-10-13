// BINARY_GUIDED shared particle layout for the particle unit and SDL3 port.
// OURS names; released DEParticle/PSParticle and B2/SDK field reads constrain it.
#ifndef OURS_LT1_PARTICLE_H
#define OURS_LT1_PARTICLE_H
#include "r_common.h"
#include <stddef.h>
struct SharedTexture;
struct OursParticle
{
    DVector velocity, color;
    OursParticle *next;
    DVector position;
    float lifetime;
    OursParticle *previous;
};
// The particle-system object fields the renderer reads (B2 d3d_DrawParticleSystem and its batch). Field names are
// provisional; the batch reads only the colour, the driver the rest, including the embedded head's next pointer.
struct OursParticleSystemView
{
    uint8 unknown00[0x30];
    uint8 colorRGBA[4];             // DObject color +0x30
    uint8 unknown34[4];
    DVector position;               // +0x38
    float rotation[4];              // +0x44
    DVector scale;                  // +0x54
    uint8 unknown60[0xe0];
    OursParticle *firstParticle;     // embedded particle head next, +0x140
    uint8 unknown144[0x18];
    SharedTexture *texture;          // +0x15c
    uint8 unknown160[0x3c];
    int particleCount;               // +0x19c
    uint8 unknown1a0[0x20];
    float particleRadius;            // +0x1c0
    uint32 particleFlags;            // +0x1c4
};
typedef char OursPortParticleSize[(sizeof(OursParticle)==0x30)?1:-1];
typedef char OursPortParticleNext[(offsetof(OursParticle,next)==0x18)?1:-1];
typedef char OursPortParticlePosition[(offsetof(OursParticle,position)==0x1c)?1:-1];
typedef char OursPortParticleColor[(offsetof(OursParticleSystemView,colorRGBA)==0x30)?1:-1];
typedef char OursPortParticleSystemPosition[(offsetof(OursParticleSystemView,position)==0x38)?1:-1];
typedef char OursPortParticleSystemRotation[(offsetof(OursParticleSystemView,rotation)==0x44)?1:-1];
typedef char OursPortParticleSystemScale[(offsetof(OursParticleSystemView,scale)==0x54)?1:-1];
typedef char OursPortParticleSystemHead[(offsetof(OursParticleSystemView,firstParticle)==0x140)?1:-1];
typedef char OursPortParticleSystemTexture[(offsetof(OursParticleSystemView,texture)==0x15c)?1:-1];
typedef char OursPortParticleSystemCount[(offsetof(OursParticleSystemView,particleCount)==0x19c)?1:-1];
typedef char OursPortParticleSystemRadius[(offsetof(OursParticleSystemView,particleRadius)==0x1c0)?1:-1];
typedef char OursPortParticleSystemFlags[(offsetof(OursParticleSystemView,particleFlags)==0x1c4)?1:-1];
// The batch helper (B2 0xbd00, SDK 0xd720) is a static function of d3d_particle_driver.cpp: -Qip gives it a
// register entry (system/list/count in EAX/EDX/ECX, the radius in x87 ST0, matrix and mode on the stack).
#endif
