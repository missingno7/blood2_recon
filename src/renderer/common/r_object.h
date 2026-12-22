#ifndef R_OBJECT_H
#define R_OBJECT_H

#include "r_common.h"

// The LT1 base object (0x128 bytes), the engine's own declaration. The renderers only read it; models, world models,
// sprites and the other types keep their members after it.
#include "../../engine/objects/dobject_lt1.h"

#endif
