// OURS: ordinary binary-guided source proposal for the model module callbacks
// registered in g_ObjectHandlers[1]. B2.1 functions are 0x12c10 (290 mapped
// bytes, init) and 0x12b10 (214 mapped bytes, term); B2.0 is byte-identical.
// `r_SetupWarbleTable` maps to SDK 0x13f20 (163 bytes), called by SDK
// 0x19290. The matching SDK24.2a row uses 0x140d0 (292 bytes) / 0x13fd0 (214 bytes).
// No historical source filename or original callback symbols are claimed.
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
float g_CV_WarbleScale;               // B2 +0x52c50
extern DLink g_SolidModelList;               // B2 +0x523f0
extern DLink g_TranslucentModelList;         // B2 +0x523e4

// OURS: the native 0x8e90 helper's third vtable slot has the IUnknown::Release
// contract. The two globals' exact original meanings/owners remain unknown.
extern IUnknown *ours_ModelReleaseObject_522d4;
extern uint32 ours_ModelTermState_522d0;

// The native frame-rebuild and module-init functions each contain their own
// table-building loop. Keep these bodies duplicated: the native init does not
// call this function or the frame-rebuild entry.
void r_SetupWarbleTable()
{
    int i;

    for (i = 0; i < 32; ++i)
    {
        double angle = (double)i * 0.03125f;
        double sine;
        double value;
        float rawScale;
        float clampedScale;
        uint32 scaleBits;
        double amplitude;

        angle *= 6.2831855f;
        sine = sin(angle);
        rawScale = g_CV_WarbleScale;
        clampedScale = rawScale;
        memcpy(&scaleBits, &rawScale, sizeof(scaleBits));
        if (scaleBits > 0x80000000UL)
            clampedScale = 0.0f;
        else if ((long)scaleBits > 0x3f800000)
            clampedScale = 1.0f;

        amplitude = (1.0 - (double)clampedScale) * 0.5;
        value = (double)rawScale + amplitude;
        value += sine * amplitude;
        g_WarbleTable2[i] = (float)value;
    }
    for (i = 0; i < 32; ++i)
    {
        int next = (i + 1) & 31;
        g_WarbleTable1[i] = g_WarbleTable2[next] - g_WarbleTable2[i];
    }
}

// OURS name from the verified module-init slot at g_ObjectHandlers[1].
void d3d_ModelInit()
{
    ours_ModelNormalScratch[0] = 0;
    ours_ModelNormalScratch[1] = 0;
    ours_ModelNormalScratch[2] = 0;

    // The init callback independently duplicates the warble table generation.
    // These raw-bit clamps and double intermediates were observed in its body.
    {
        int i;

        for (i = 0; i < 32; ++i)
        {
            double angle = (double)i * 0.03125f;
            double sine;
            double value;
            float rawScale;
            float clampedScale;
            uint32 scaleBits;
            double amplitude;

            angle *= 6.2831855f;
            sine = sin(angle);
            rawScale = g_CV_WarbleScale;
            clampedScale = rawScale;
            memcpy(&scaleBits, &rawScale, sizeof(scaleBits));
            if (scaleBits > 0x80000000UL)
                clampedScale = 0.0f;
            else if ((long)scaleBits > 0x3f800000)
                clampedScale = 1.0f;

            amplitude = (1.0 - (double)clampedScale) * 0.5;
            value = (double)rawScale + amplitude;
            value += sine * amplitude;
            g_WarbleTable2[i] = (float)value;
        }
        for (i = 0; i < 32; ++i)
        {
            int next = (i + 1) & 31;
            g_WarbleTable1[i] = g_WarbleTable2[next] - g_WarbleTable2[i];
        }
    }
    ours_ModelPoseBufferB = 0;
    ours_ModelPoseBufferC = 0;
    ours_ModelBufferCapacityCC = 0;
    ours_ModelPoseBufferA = 0;
    ours_ModelBufferCapacity94A = 0;
    ours_ModelBuffer94A = 0;
    ours_ModelBufferCapacity94B = 0;
    ours_ModelBuffer94B = 0;
    ours_ModelBufferCapacity90 = 0;
    ours_ModelNodeVisibility = 0;
    ours_ModelIndexCapacity = 0;
    ours_ModelIndexBuffer = 0;

    // Native initializes solid first, clears warble phase/scale, then ties off
    // the translucent head. The same canonical heads are reset by ModelPreFrame.
    dl_TieOff(&g_SolidModelList);
    g_WarbleScale = 0.0f;
    g_WarbleStart = 0.0f;
    dl_TieOff(&g_TranslucentModelList);
}

// OURS local rendering of native helper 0x8e90. It is a COM Release through
// vtable slot +8, followed by clearing the adjacent renderer state word.
void ours_ReleaseModelModuleInterface()
{
    if (ours_ModelReleaseObject_522d4)
    {
        ours_ModelReleaseObject_522d4->Release();
        ours_ModelReleaseObject_522d4 = 0;
    }
    ours_ModelTermState_522d0 = 0;
}

// OURS name from the verified module-term slot at g_ObjectHandlers[1]. The
// unconditional dfree calls after the first measured null-checked trio match
// the native order; dfree itself owns null handling.
void d3d_ModelTerm()
{
    // B2 uses a pointer loop over the three-slot model-normal scratch array.
    int i;

    for (i = 0; i < 3; ++i)
    {
        if (ours_ModelNormalScratch[i])
        {
            dfree(ours_ModelNormalScratch[i]);
            ours_ModelNormalScratch[i] = 0;
        }
    }

    dfree(ours_ModelIndexBuffer);
    ours_ModelIndexBuffer = 0;
    dfree(ours_ModelNodeVisibility);
    ours_ModelNodeVisibility = 0;
    dfree(ours_ModelBuffer94B);
    ours_ModelBuffer94B = 0;
    dfree(ours_ModelBuffer94A);
    ours_ModelBuffer94A = 0;
    dfree(ours_ModelPoseBufferA);
    ours_ModelBufferCapacityCC = 0;
    ours_ModelPoseBufferA = 0;
    dfree(ours_ModelPoseBufferC);
    ours_ModelPoseBufferC = 0;
    dfree(ours_ModelPoseBufferB);
    ours_ModelPoseBufferB = 0;
    ours_ReleaseModelModuleInterface();
}
