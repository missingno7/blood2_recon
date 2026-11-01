// OURS: ordinary binary-guided source proposal for the model module init
// callback registered in g_ObjectHandlers[1]: B2.1 0x12c10 (290 mapped bytes),
// SDK24.2a 0x140d0; B2.0 is byte-identical. The term callback (0x12b10) and
// r_SetupWarbleTable (0x12a60, SDK 0x13f20) precede the previous unit's static
// initializer (0x12bf0) and live in d3d_model_frame_lighting.cpp.
// No historical source filename or original callback symbols are claimed.
// The retail build includes this file at the end of d3d_model_core.cpp (one object; compiled standalone it is empty
// there); SDK 24.2a keeps the separate object (see d3d_model_shadow_helpers.cpp).
#if defined(D3D_SDK242) || defined(OURS_MODEL_UNIT_MEMBER)
#include <math.h>
#include <string.h>
#include "r_slots.h"
#define ASSERT(exp)
#include "struct_bank.h"

// These storage providers already belong to the model, model-mesh, drawmodel,
// and object-queue units. This callback resets/frees their measured fields; it
// does not define duplicate storage for any of them.
extern void *ours_ModelNormalScratch[3];    // B2 +0x52378, 3-slot pointer array
extern void *ours_ModelPoseBufferB;          // B2 +0x52344
extern uint32 ours_ModelBufferCapacityCC;   // B2 +0x5234c
extern uint32 ours_ModelBufferCapacity94B;  // B2 +0x52370
extern void *ours_ModelBuffer94B;            // B2 +0x52374
extern void *ours_ModelPoseBufferA;          // B2 +0x52384
extern void *ours_ModelPoseBufferC;          // B2 +0x52388
extern uint32 ours_ModelBufferCapacity94A;  // B2 +0x52390
extern void *ours_ModelBuffer94A;            // B2 +0x52394
extern uint32 ours_ModelIndexCapacity;      // B2 +0x52398, model-mesh TU
extern WORD *ours_ModelIndexBuffer;          // B2 +0x5239c, model-mesh TU
extern uint32 ours_ModelBufferCapacity90;   // B2 +0x523a0
extern uint8 *ours_ModelNodeVisibility;      // B2 +0x523a4

// Existing shared owners: common/drawmodel.cpp consumes the warble names,
// and model-shadow preframe provides the shared model list heads. The two arrays have no
// current canonical storage definition; this TU is their single OURS provider
// because the native init and frame-rebuild bodies both write these exact tables.
float g_WarbleScale;                  // B2 +0x52424
float g_WarbleStart;                  // B2 +0x52428
DDWORD g_WarbleIndex;                       // existing common/drawmodel.cpp nominal type, B2 +0x52420
float g_WarbleTable1[32];                    // B2 +0x5242c; sole candidate storage
float g_WarbleTable2[32];                    // B2 +0x524ac; sole candidate storage
// NativeBSS is zero; RConVar row20 float-link initializes WarbleScale to0.92.
extern float g_CV_WarbleScale; // Common convar provider owns native linked storage.
extern DLink g_SolidModelList;               // B2 +0x523f0
extern DLink g_TranslucentModelList;         // B2 +0x523e4

// OURS: the native 0x8e90 helper's third vtable slot has the IUnknown::Release
// contract. The two globals' exact original meanings/owners remain unknown.
extern IUnknown *ours_ModelReleaseObject_522d4;
extern uint32 ours_ModelTermState_522d0;

// OURS name from the verified module-init slot at g_ObjectHandlers[1].
void d3d_ModelInit()
{
    int i;
    float sine, scale, amplitude;

    for (i = 0; i < 3; ++i)
        ours_ModelNormalScratch[i] = 0;

    // The init callback carries its own copy of the warble table build
    // (r_SetupWarbleTable lives in the previous unit, d3d_model_frame_lighting.cpp).
    for (i = 0; i < 32; ++i)
    {
        sine = (float)sin(((float)i * 0.03125f) * 6.2831855f);
        scale = g_CV_WarbleScale;
        amplitude = (1.0f - (scale < 0.0f ? 0.0f : (scale > 1.0f ? 1.0f : scale))) * 0.5f;
        g_WarbleTable2[i] = amplitude * sine + (scale + amplitude);
    }
    for (i = 0; i < 32; ++i)
        g_WarbleTable1[i] = g_WarbleTable2[(i + 1) & 31] - g_WarbleTable2[i];

    // ICL emits these zero stores in reverse statement order.
    ours_ModelIndexBuffer = 0;
    ours_ModelIndexCapacity = 0;
    ours_ModelNodeVisibility = 0;
    ours_ModelBufferCapacity90 = 0;
    ours_ModelBuffer94B = 0;
    ours_ModelBufferCapacity94B = 0;
    ours_ModelBuffer94A = 0;
    ours_ModelBufferCapacity94A = 0;
    ours_ModelPoseBufferA = 0;
    ours_ModelBufferCapacityCC = 0;
    ours_ModelPoseBufferC = 0;
    ours_ModelPoseBufferB = 0;

    // Native initializes solid first, clears warble phase/scale, then ties off
    // the translucent head. The same canonical heads are reset by ModelPreFrame.
    dl_TieOff(&g_SolidModelList);
    g_WarbleScale = 0.0f;
    g_WarbleStart = 0.0f;
    dl_TieOff(&g_TranslucentModelList);
}

#endif
