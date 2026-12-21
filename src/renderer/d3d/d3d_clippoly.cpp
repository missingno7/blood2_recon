// OURS: isolated out-of-line copy of the shared Gouraud-light helper at retail RVA 0x9000.
// The native floating-point constants precede the panning-sky bodies. Moving the claim to the
// sky-object caller would bind that caller's constant pool to a second retail address.
#include "r_common.h"
#include "r_tl_vertex.h"
#include "r_world_geometry.h"
#include <math.h>

class TLVertex;

// A world polygon (only what is used here; the layout of soft_device.cpp / docs/seed_pass/renderer.md A07).


#include "d3d_gouraud_light_api.h"
#define D3D_WORLDPOLY_FN inline

// OURS: this unit's view of the 0x20-byte TLVertex (3d_ops.h layout).

#include "d3d_gouraud_lights.h"
