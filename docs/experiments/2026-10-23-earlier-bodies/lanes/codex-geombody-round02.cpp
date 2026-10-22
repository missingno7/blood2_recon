// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// AVP2 geomroutines.cpp ancestry with released LT1 types; native filename/path remains uncertain.
// Server gr_SetupTransformation is strict; Client remains UNPROVEN at two x87 operand-order bytes.
// Candidate include-context hypothesis for the source-absent LT1 geometry TU.
#include <math.h>
#include "bdefs.h"
#include "common_de.h"
#include "physics_lt.h"
#include "impl_common.h"
#include "quat_lt1.h"

// SIBLING_SOURCE_GUIDED: AVP2 reconstructed shared/genericprop_setup.cpp identifies the
// class, table and property-order assignments. The Blood II owner is inferred from the
// initializer position and native global references; no original symbol name survives.
class CPropTypeTable
{
public:
    CPropTypeTable();
    ~CPropTypeTable();
};

uint8 g_PropTypeOrder[8];
static CPropTypeTable g_PropTypeTable;

CPropTypeTable::CPropTypeTable()
{
    g_PropTypeOrder[7] = 0; // PT_ROTATION
    g_PropTypeOrder[6] = 1; // PT_LONGINT
    g_PropTypeOrder[2] = 2; // PT_COLOR
    g_PropTypeOrder[3] = 3; // PT_REAL
    g_PropTypeOrder[1] = 4; // PT_VECTOR
    g_PropTypeOrder[0] = 5; // PT_STRING
    g_PropTypeOrder[4] = 6; // PT_FLAGS
    g_PropTypeOrder[5] = 7; // PT_BOOL
}

CPropTypeTable::~CPropTypeTable()
{
}

void gr_SetupTransformation(DVector *pPos, float *pQuat, DVector *pScale, DMatrix *pMat)
{
    if(pQuat) { quat_ConvertToMatrix(pQuat,pMat->m); }
    else { Mat_Identity(pMat); }
    if(pScale) {
        pMat->m[0][0] *= pScale->x; pMat->m[1][0] *= pScale->x; pMat->m[2][0] *= pScale->x;
        pMat->m[0][1] *= pScale->y; pMat->m[1][1] *= pScale->y; pMat->m[2][1] *= pScale->y;
        pMat->m[0][2] *= pScale->z; pMat->m[1][2] *= pScale->z; pMat->m[2][2] *= pScale->z;
    }
    if(pPos) { pMat->m[0][3]=pPos->x; pMat->m[1][3]=pPos->y; pMat->m[2][3]=pPos->z; }
}
