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
float ours_ModelShadowMatrix3x3_523a8[9];

// First direction is owned by model_core.cpp and consumed by model lighting.
// Keep that nominal tag/provider; the second measured triple has its own owner.
#ifdef D3D_SDK242
struct OursModelVector3 { float x, y, z; };
#endif
OursModelVector3 ours_ModelAuxDirection523d8;

// Measured model-list owners; objectqueues.cpp consumes these same DLink tags.
DLink g_TranslucentModelList; // B2 +0x100523e4
DLink g_SolidModelList;       // B2 +0x100523f0

#endif
