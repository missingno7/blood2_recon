// Blood II reconstruction -- LT1 Direct3D renderer: the out-of-line copies of three shared world-poly functions,
// d3d_GetPolyVertices (d3d.ren 2.1 0x8f20), d3d_ApplyGouraudPolyLights (0x9000) and d3d_ClipPolygon (0x9290; called by
// 0xc840 with the global clip flags g_ClipFlags 0x10052554).
// OURS: packaging and commentary. In the original all three are external inline functions of shared headers
// (d3d_worldpoly_verts.h, d3d_gouraud_lights.h, d3d_clipper.h; header names OURS). The image keeps the copies the
// panning-sky unit compiled (they lie with its dl_Insert 0x8f00 and r_SetCurrentTexture 0x8f60 copies, in definition
// order, directly ahead of its bodies 0x9430/0x95a0); every other world unit calls them. Until that unit is recovered
// as one source file, this file emits them as ordinary functions (D3D_WORLDPOLY_OUT_OF_LINE,
// D3D_CLIPPOLYGON_OUT_OF_LINE); no -Qip register entries arise, as no caller is compiled here.
// d3d_ClipPolygon: the order of the planes and the flag bits (1 near, 4 left, 8 top, 0x10 right, 0x20 bottom, 2 far)
// and the shape (a scratch output cursor, the polygon copied into locals, one clipper call per plane with the address
// of a distinct unused local) are those of the Talon dispatcher (AVP2-Reconstructed FUN_100264ad,
// SIBLING_SOURCE_GUIDED: LT2.2 adds a D3D-clipping early-out that LT1 does not have). The clippers are d3d_clip.cpp
// (seeded renderer_jupiter). Names are ours.
#include "r_common.h"
#include <math.h>

class TLVertex;

#define D3D_CLIPPOLYGON_OUT_OF_LINE
#include "d3d_clipper.h"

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

extern TLVertex	*g_pClipVerts;		// 0x10052558 (ours: the scratch vertices the clippers write)

#define D3D_WORLDPOLY_OUT_OF_LINE
#include "d3d_worldpoly_verts.h"

// OURS: this unit's view of the 0x20-byte TLVertex (3d_ops.h layout).
class TLVertex { public: DVector m_Vec; float rhw; uint32 color, specular; float tu, tv; };

#include "d3d_gouraud_lights.h"

// d3d_ClipPolygon: the shared d3d_clipper.h body, emitted here out of line (D3D_CLIPPOLYGON_OUT_OF_LINE above).
