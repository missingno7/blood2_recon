#ifndef D3D_CLIP_API_H
#define D3D_CLIP_API_H

class TLVertex;

int ClipNear(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipLeft(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipTop(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipRight(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipBottom(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipFar(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);

#endif
