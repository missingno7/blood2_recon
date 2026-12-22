// Model light and queue storage. SDK provides these separately. Retail includes this file in
// d3d_model_core.cpp. The implementations of the shadow helpers, PreFrame, warble and term moved
// into the shared draw unit, which also owns the file-local pose buffers.
#if defined(D3D_SDK242) || defined(OURS_MODEL_UNIT_MEMBER)

#include <math.h>
#include "r_slots.h"
#define ASSERT(exp)
#include "struct_bank.h" // DLink and dl_TieOff from released AppHeaders.

// The first nine floats are the separately measured row-major direction table
// at B2 +0x100523a8..+0x100523c8. Owner/type remain root-owned.
float g_ModelShadowLights[9];

// First direction is owned by model_core.cpp and consumed by model lighting.
// Keep that nominal tag/provider; the second measured triple has its own owner.
#ifdef D3D_SDK242
struct OursModelVector3 { float x, y, z; };
#endif
OursModelVector3 g_FogDir;

// Measured model-list owners; objectqueues.cpp consumes these same DLink tags.
#ifdef RENDERER_SOFT
DLink g_SolidModels;
DLink g_TranslucentModels;
#else
DLink g_TranslucentModels; // B2 +0x100523e4
DLink g_SolidModels;       // B2 +0x100523f0
#endif

#endif
