#ifndef D3D_MODEL_SHADOW_GEOMETRY_H
#define D3D_MODEL_SHADOW_GEOMETRY_H

// OURS: shared signature for the B2 shadow-triangle classifier (model shadow geometry).
class TLVertex;
int r_GetTriClipStatus(unsigned long active, unsigned long *clipPlanes,
                                      TLVertex *v0, TLVertex *v1, TLVertex *v2);

extern void r_DrawModelTrisSolidClipped(uint32 alphaDiffuse);

#endif
