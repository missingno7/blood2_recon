// Shadow light directions, fog direction and model queues. The retail builds include this file in
// d3d_model_core.cpp; the SDK build compiles it by itself.
#if defined(D3D_SDK242) || defined(OURS_MODEL_UNIT_MEMBER)

#include <math.h>
#include "r_slots.h"
#define ASSERT(exp)
#include "struct_bank.h" // DLink and dl_TieOff from released AppHeaders.

// The directions of the three lights that cast model shadows (DVector[3] in Shogo), B2 0x523a8.
float g_ModelShadowLights[9];

// Shogo name; g_ModelDirectionalLights is in d3d_model_core.cpp.
#ifdef D3D_SDK242
struct OursModelVector3 { float x, y, z; };
#endif
OursModelVector3 g_FogDir;

// The model queues of d3d_objectqueues.cpp.
#ifdef RENDERER_SOFT
DLink g_SolidModels;
DLink g_TranslucentModels;
#else
DLink g_TranslucentModels; // B2 +0x100523e4
DLink g_SolidModels;       // B2 +0x100523f0
#endif

#endif
