// BINARY_GUIDED, B2 d3d.ren 2.1 RVA 0x0fde0 (strict in B2 and SDK 24.2a since 2026-10-09).
// Seed: the AVP2 descendant's w_GetLightVal (assets/external/gh_avp2_recon src/client/clientde_impl.cpp,
// LITHTECH 0x00405980), back-evolved to the B2 form: no endpoint back-up (B2 and SDK clamp the integer
// coordinates and read the +1 neighbours directly), per-component subtraction instead of the vector
// operator, the three fractions before the three inverses, an int[3] grid (kept in memory, as in the binary)
// and the base index summed z, y, x. The sample order and the blend sequence are the seed's.
// All names in this recovery are OURS or reused interface/layout names.

#include <math.h>
#include "r_slots.h"
#include "lt1_light_grid.h"
#include "3d_ops.h"

typedef char OursLightTableSize[(sizeof(SpriteLightTable) == 0x48) ? 1 : -1];
typedef char OursSpriteRGBSize[(sizeof(SpriteRGB) == 4) ? 1 : -1];

// The body is shared with the callers that expand it inline (lt1_light_grid_sample.h); this file emits the ordinary
// function.
#define W_GETLIGHTVAL_OUT_OF_LINE
#include "lt1_light_grid_sample.h"
