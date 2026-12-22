// Model warble storage. SDK provides this separately. Retail includes this file in
// d3d_model_core.cpp, which holds the module init and its file-local pose and capacity state.
#if defined(D3D_SDK242) || defined(OURS_MODEL_UNIT_MEMBER)
#include <math.h>
#include <string.h>
#include "r_slots.h"
#define ASSERT(exp)
#include "struct_bank.h"

#ifdef RENDERER_SOFT
float g_ModelWarbleOffset;
float g_ModelWarbleBetween;
#else
float g_ModelWarbleBetween;                  // B2 +0x52424
float g_ModelWarbleOffset;                  // B2 +0x52428
#endif
DDWORD g_TempWarbleOffset;                       // existing common/drawmodel.cpp nominal type, B2 +0x52420
float g_ModelWarbleTableDiff[32];                    // B2 +0x5242c; sole candidate storage
float g_ModelWarbleTable[32];                    // B2 +0x524ac; sole candidate storage

#endif
