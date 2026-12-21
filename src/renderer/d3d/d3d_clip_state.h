#ifndef D3D_CLIP_STATE_H
#define D3D_CLIP_STATE_H

extern unsigned long g_ClipMask; // d3d.ren 2.1 RVA 0x52554, clip planes of the polygon being drawn.
extern float g_NearZ, g_FarZ;

class TLVertex;

extern int g_nClipTests; // d3d.ren 2.1 RVA 0x529f8: "Num Clip Tests: %d".
extern TLVertex *g_pClipVerts; // d3d.ren 2.1 RVA 0x52558, 300-vertex clip scratch.

#endif
