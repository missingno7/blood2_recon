#ifndef D3D_VERTEX_BUFFER_H
#define D3D_VERTEX_BUFFER_H

class TLVertex;

extern TLVertex *g_pTLVertexBuffer; // d3d.ren 2.1 RVA 0x53058 (glx.ren: g_VertexQ).
extern int g_nTLVertexBuffer, g_VertexQCount; // Scratch buffer count at d3d.ren 2.1 RVA 0x53050.
int d3d_SetTLVertexBufferSize(int nVerts);

#endif
