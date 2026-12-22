#ifndef D3D_POLY_VERTICES_H
#define D3D_POLY_VERTICES_H

struct WorldPoly_t;
struct SPolyVertex;

extern void r_GetPolyVertices(WorldPoly_t *pPoly, SPolyVertex **ppVertices, int *pnVertices);

#endif
