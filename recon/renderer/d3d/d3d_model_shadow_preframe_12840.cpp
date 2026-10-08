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

static double ours_ShadowDirectionInverseLength(double lengthSquared)
{
    // Native calls the positive finite double-sqrt helper at RVA 0x411b0,
    // then computes 1.0 / sqrt(lengthSquared). This states the measured
    // formula; exact x87 precision/rounding remains a strict-match question.
    return 1.0 / ::sqrt(lengthSquared);
}

static void ours_ScaleShadowDirection(float *v, double inverseLength)
{
    v[0] = (float)((double)v[0] * inverseLength);
    v[1] = (float)((double)v[1] * inverseLength);
    v[2] = (float)((double)v[2] * inverseLength);
}

static void ours_ScaleModelDirection(OursModelVector3 *v, double inverseLength)
{
    v->x=(float)((double)v->x*inverseLength);
    v->y=(float)((double)v->y*inverseLength);
    v->z=(float)((double)v->z*inverseLength);
}

// OURS name inferred from the model row at handler table RVA 0x4e9c0: the
// adjacent measured slot at 0x4e9c4 is d3d_ProcessModel (RVA 0x29b80).
void d3d_ModelPreFrame()
{
    OursModelVector3 *auxA = &ours_ModelLightDirection;
    OursModelVector3 *auxB = &ours_ModelAuxDirection523d8;
    float *row0 = &ours_ModelShadowMatrix3x3_523a8[0];
    float *row1 = &ours_ModelShadowMatrix3x3_523a8[3];
    float *row2 = &ours_ModelShadowMatrix3x3_523a8[6];
    double inverseLength;

    // Native sqrt inputs are 5,4,2,12,9. This ordinary recovery groups
    // seed stores; native interleaves them with x87 work differently.
    auxA->x = 0.0f;
    auxA->y = -2.0f;
    auxA->z = -1.0f;
    inverseLength = ours_ShadowDirectionInverseLength(5.0);

    // These seeds are native literal immediates in 0x12896..0x1291d.
    // Standard sqrt/inlining/global-store scheduling remains unproven.
    auxB->x = 0.0f;
    auxB->y = -2.0f;
    auxB->z = 0.0f;
    row0[0] = 0.0f;  row0[1] = -1.0f; row0[2] = -1.0f;
    row1[0] = -2.0f; row1[1] = -2.0f; row1[2] = -2.0f;
    row2[0] = 2.0f;  row2[1] = -2.0f; row2[2] = -1.0f;

    // Apply the first measured reciprocal, then sqrt(4) for auxB, then
    // sqrt(2) for the first table row, in the native helper-call order.
    ours_ScaleModelDirection(auxA, inverseLength);
    inverseLength = ours_ShadowDirectionInverseLength(4.0);
    ours_ScaleModelDirection(auxB, inverseLength);
    inverseLength = ours_ShadowDirectionInverseLength(2.0);
    ours_ScaleShadowDirection(row0, inverseLength);

    // These last two helper inputs are computed in native x87 from the raw
    // triples: (-2,-2,-2) -> 12, then (2,-2,-1) -> 9.
    inverseLength = ours_ShadowDirectionInverseLength(
        (double)row1[0] * row1[0] + (double)row1[1] * row1[1] +
        (double)row1[2] * row1[2]);
    ours_ScaleShadowDirection(row1, inverseLength);

    inverseLength = ours_ShadowDirectionInverseLength(
        (double)row2[0] * row2[0] + (double)row2[1] * row2[1] +
        (double)row2[2] * row2[2]);

    // Native writes both pointer fields of each existing DLink head to itself.
    // Preserve the native solid-then-translucent list order; don't define a
    // second list object or a storage array adjacent to these canonical heads.
    dl_TieOff(&g_SolidModelList);
    dl_TieOff(&g_TranslucentModelList);
    ours_ScaleShadowDirection(row2, inverseLength);
}
