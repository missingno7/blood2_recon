// Engine particle records used by both renderer drivers.
#ifndef LT1_PARTICLE_H
#define LT1_PARTICLE_H
#include "r_object.h"
#include "../../engine/effects/particle_system.h"
#include <stddef.h>

typedef char OursPortParticleSize[(sizeof(PSParticle_t)==0x30)?1:-1];
typedef char OursPortParticleNext[(offsetof(PSParticle_t,m_pNext)==0x18)?1:-1];
typedef char OursPortParticlePosition[(offsetof(PSParticle_t,m_Pos)==0x1c)?1:-1];
typedef char OursPortParticleColor[(offsetof(ParticleSystem_t,m_ColorR)==0x30)?1:-1];
typedef char OursPortParticleSystemPosition[(offsetof(ParticleSystem_t,m_Pos)==0x38)?1:-1];
typedef char OursPortParticleSystemRotation[(offsetof(ParticleSystem_t,m_Rotation)==0x44)?1:-1];
typedef char OursPortParticleSystemScale[(offsetof(ParticleSystem_t,m_Scale)==0x54)?1:-1];
typedef char OursPortParticleSystemHead[(offsetof(ParticleSystem_t,m_ParticleHead)==0x128)?1:-1];
typedef char OursPortParticleSystemTexture[(offsetof(ParticleSystem_t,m_pCurTexture)==0x15c)?1:-1];
typedef char OursPortParticleSystemCount[(offsetof(ParticleSystem_t,m_nParticles)==0x19c)?1:-1];
typedef char OursPortParticleSystemRadius[(offsetof(ParticleSystem_t,m_ParticleRadius)==0x1c0)?1:-1];
typedef char OursPortParticleSystemFlags[(offsetof(ParticleSystem_t,m_PSFlags)==0x1c4)?1:-1];
// The batch helper (B2 0xbd00, SDK 0xd720) is a static function of d3d_particle_driver.cpp: -Qip gives it a
// register entry (system/list/count in EAX/EDX/ECX, the radius in x87 ST0, matrix and mode on the stack).
#endif
