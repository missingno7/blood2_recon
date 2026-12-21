// OURS: isolated out-of-line copy of the shared Gouraud-light helper at retail RVA 0x9000.
// The native floating-point constants precede the panning-sky bodies. Moving the claim to the
// sky-object caller would bind that caller's constant pool to a second retail address.
#include "r_common.h"
#include <math.h>

class TLVertex;

// A world polygon (only what is used here; the layout of soft_device.cpp / docs/seed_pass/renderer.md A07).
struct SPolyVertex					// 0x18 bytes
{
	uint32		m_Unknown00[6];
};

struct WorldPoly
{
	uint32		m_Unknown00[16];
	WORD		m_nVertices;		// +0x40
	WORD		m_nExtraVertices;	// +0x42 (the FixTJunc vertex set follows the normal one)
	SPolyVertex	m_Vertices[1];		// +0x44
};

extern void d3d_ApplyGouraudPolyLights(WorldPoly *, TLVertex *, int);
#define D3D_WORLDPOLY_FN inline

// OURS: this unit's view of the 0x20-byte TLVertex (3d_ops.h layout).
class TLVertex { public: DVector m_Vec; float rhw; uint32 color, specular; float tu, tv; };

#include "d3d_gouraud_lights.h"
