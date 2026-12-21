// Model warble storage. SDK provides this separately. Retail includes this file in
// d3d_model_core.cpp, which holds the module init and its file-local pose and capacity state.
#if defined(D3D_SDK242) || defined(OURS_MODEL_UNIT_MEMBER)
#include <math.h>
#include <string.h>
#include "r_slots.h"
#define ASSERT(exp)
#include "struct_bank.h"

float g_WarbleScale;                  // B2 +0x52424
float g_WarbleStart;                  // B2 +0x52428
DDWORD g_WarbleIndex;                       // existing common/drawmodel.cpp nominal type, B2 +0x52420
float g_WarbleTable1[32];                    // B2 +0x5242c; sole candidate storage
float g_WarbleTable2[32];                    // B2 +0x524ac; sole candidate storage

#endif
