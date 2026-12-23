// Samples the world light grid. d3d.ren 2.1 RVA 0x0fde0.
// Original file name unknown. Based on AVP2-Reconstructed w_GetLightVal in src/client/clientde_impl.cpp.
// Integer grid coordinates are clamped before sampling the adjacent entries.
// Reconstructed source, not original Monolith source.

#include <math.h>
#include "r_slots.h"
#include "lt1_light_grid.h"
#include "3d_ops.h"

typedef char OursLightTableSize[(sizeof(LightTable_t) == 0x48) ? 1 : -1];
typedef char OursSpriteRGBSize[(sizeof(DRGBColor) == 4) ? 1 : -1];

// This definition is needed for the SDK copy at 0xe510.
#define W_GETLIGHTVAL_OUT_OF_LINE
#include "lt1_light_grid_sample.h"
