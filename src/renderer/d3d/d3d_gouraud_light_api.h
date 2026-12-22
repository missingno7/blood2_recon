#ifndef D3D_GOURAUD_LIGHT_API_H
#define D3D_GOURAUD_LIGHT_API_H

struct WorldPoly_t;
class TLVertex;

extern void d3d_ApplyGouraudPolyLights(WorldPoly_t *pPoly, TLVertex *pVertices, int unusedCount);

#endif
