// Object transformation helper. The header name follows Jupiter and AVP2-Reconstructed.
// Reconstructed source, not original Monolith source.
#ifndef ENGINE_GEOMROUTINES_H
#define ENGINE_GEOMROUTINES_H

#include "basedefs_de.h"

// Builds a transformation matrix. pPos, pQuat and pScale may each be NULL.
void gr_SetupTransformation(DVector *pPos, float *pQuat, DVector *pScale, DMatrix *pMat);

#endif
