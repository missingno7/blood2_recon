#ifndef R_SPRITE_TRANSFORM_H
#define R_SPRITE_TRANSFORM_H

#include "r_common.h"

class TLVertex;

void d3d_TransformSpriteVerts(TLVertex *pVerts, int nVerts, DMatrix *pMat);

#endif
