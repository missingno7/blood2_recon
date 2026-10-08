// BINARY_GUIDED shared particle layout for the batch/driver and SDL3 port.
// OURS names; released DEParticle/PSParticle and B2/SDK field reads constrain it.
#ifndef OURS_LT1_PARTICLE_H
#define OURS_LT1_PARTICLE_H
#include "r_common.h"
#include <stddef.h>
struct OursParticle
{
    DVector velocity, color;
    OursParticle *next;
    DVector position;
    float lifetime;
    OursParticle *previous;
};
struct OursParticleObject
{
    uint8 unknown00[0x30];
    uint8 colorRGBA[4];
};
typedef char OursPortParticleSize[(sizeof(OursParticle)==0x30)?1:-1];
typedef char OursPortParticleNext[(offsetof(OursParticle,next)==0x18)?1:-1];
typedef char OursPortParticlePosition[(offsetof(OursParticle,position)==0x1c)?1:-1];
typedef char OursPortParticleColor[(offsetof(OursParticleObject,colorRGBA)==0x30)?1:-1];
// Logical adapter: native radius arrives in x87 and object/list/count in registers.
// This ordinary interface is written-unproven, not an asserted native ABI match.
OursParticle *ours_DrawParticleBatch(OursParticleObject *, OursParticle *,
                                    uint32, DMatrix *, int, float);
#endif
