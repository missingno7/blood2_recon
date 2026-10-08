// BINARY_DECOMPILED, written-unproven ordinary-source proposal for B2.1
// d3d.ren RVA 0x12840. The function's role as the model handler's PreFrame
// callback is inferred from the measured g_ObjectHandlers row; this name is
// OURS. It resets the model shadow direction data and the two model queues.
#include <math.h>
#include "r_slots.h"
#define ASSERT(exp)
#include "struct_bank.h" // DLink and dl_TieOff from released AppHeaders.

// The first nine floats are the separately measured row-major direction table
// at B2 +0x100523a8..+0x100523c8. Owner/type remain root-owned.
float ours_ModelShadowMatrix3x3_523a8[9];

// First direction is owned by model_core.cpp and consumed by model lighting.
// Keep that nominal tag/provider; the second measured triple has its own owner.
struct OursModelVector3 { float x, y, z; };
extern OursModelVector3 ours_ModelLightDirection;
OursModelVector3 ours_ModelAuxDirection523d8;

// Measured model-list owners; objectqueues.cpp consumes these same DLink tags.
DLink g_TranslucentModelList; // B2 +0x100523e4
DLink g_SolidModelList;       // B2 +0x100523f0

// OURS name inferred from the model row at handler table RVA 0x4e9c0: the
// adjacent measured slot at 0x4e9c4 is d3d_ProcessModel (RVA 0x29b80).
void d3d_ModelPreFrame()
{
    // Released DVector.h VEC_SET/VEC_NORM on each direction; the table rows
    // are viewed as three vectors over the measured float[9].
    DVector *rows = (DVector *)ours_ModelShadowMatrix3x3_523a8;

    VEC_SET(ours_ModelLightDirection, 0.0f, -2.0f, -1.0f);
    VEC_NORM(ours_ModelLightDirection);
    VEC_SET(ours_ModelAuxDirection523d8, 0.0f, -2.0f, 0.0f);
    VEC_NORM(ours_ModelAuxDirection523d8);
    VEC_SET(rows[0], 0.0f, -1.0f, -1.0f);
    VEC_SET(rows[1], -2.0f, -2.0f, -2.0f);
    VEC_SET(rows[2], 2.0f, -2.0f, -1.0f);
    VEC_NORM(rows[0]);
    VEC_NORM(rows[1]);
    VEC_NORM(rows[2]);

    dl_TieOff(&g_SolidModelList);
    dl_TieOff(&g_TranslucentModelList);
}
