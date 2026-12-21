#ifndef D3D_POLY_VERTICES_H
#define D3D_POLY_VERTICES_H

struct WorldPoly;
struct SPolyVertex;

extern void d3d_GetPolyVertices(WorldPoly *pPoly, SPolyVertex **ppVertices, int *pnVertices);

#endif
