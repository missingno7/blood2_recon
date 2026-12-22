// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// AVP2 geomroutines.cpp ancestry with released LT1 types; native filename/path remains uncertain.
// Reconstructed geometry include context; native header boundary uncertain.
#include "dsys.h"
#include <math.h>
#include "bdefs.h"
#include "common_de.h"
#include "physics_lt.h"
#include "impl_common.h"
#include "quat_lt1.h"

// OURS: shared geometry prototype from impl_common.cpp and de_objects.cpp.
void gr_SetupTransformation(DVector *pPos, float *pQuat, DVector *pScale, DMatrix *pMat);

void gr_SetupTransformation(DVector *pPos, float *pQuat, DVector *pScale, DMatrix *pMat)
{
    if(pQuat) { quat_ConvertToMatrix(pQuat,pMat->m); }
    else { Mat_Identity(pMat); }
    if(pScale) {
        pMat->m[0][0] *= pScale->x;
        pMat->m[1][0] *= pScale->x;
        pMat->m[2][0] *= pScale->x;
        pMat->m[0][1] *= pScale->y;
        pMat->m[1][1] *= pScale->y;
        pMat->m[2][1] *= pScale->y;
        pMat->m[0][2] *= pScale->z;
        pMat->m[1][2] *= pScale->z;
        pMat->m[2][2] *= pScale->z;
    }
    if(pPos) {
        pMat->m[0][3]=pPos->x;
        pMat->m[1][3]=pPos->y;
        pMat->m[2][3]=pPos->z;
    }
}
