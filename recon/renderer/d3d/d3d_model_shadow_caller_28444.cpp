// BINARY_DECOMPILED, ordinary recovery source for B2.1 d3d.ren RVA 0x28444.
// Called from the model backend with the local object-transform address in EAX.
// This file keeps the established backend API and names uncertain helper/layout
// details as OURS. It is written-unproven and retains unresolved native ABI and precision seams.
#include <stddef.h>
#include "r_slots.h"
#include "matrix_ops.h"
#include "renderer_jupiter/3d_ops.h"

struct OursModelData;
struct OursModelAnim;
struct OursAnimTracker;
struct LTObject;
struct RTexture;
struct OursClipPlane { float normal[3]; float distance; };
struct ViewParams
{
    uint8 unknown000[0x9c];
    DMatrix m_mInvView;
    DMatrix m_mProjection;
    DMatrix m_mView;
    DMatrix m_DeviceTimesProjection;
    uint8 unknown19c[0x40];
    DMatrix m_FullTransform;
    uint8 unknown21c[0xb4];
    OursClipPlane m_ClipPlanes[6];
    OursClipPlane m_ReallyCloseClipPlanes[6];
    uint8 unknown390[0x24];
    DVector m_Pos;
};
typedef char OursAssert_AuxViewParamsSize[(sizeof(ViewParams) == 0x3c0) ? 1 : -1];
extern ViewParams g_ViewParams;

// Existing core/backend symbols: same global identities, no candidate providers.
extern OursModelData *ours_ModelCurrentData;       // B2 +0x1005241c
extern OursAnimTracker *ours_ModelCurrentTracker; // B2 +0x10052414
extern LTObject *ours_ModelCurrentObject;           // B2 +0x10052418
extern uint32 ours_ModelFrame;                     // B2 +0x10052410
extern float ours_ModelDistance;                   // B2 +0x1005240c
extern float ours_ModelBoundRadius;                // B2 +0x10052404
// Distinct measured 3x3 float storage: initializer 0x12840..0x12a5b writes
// the row-major matrix at B2 +0x100523a8..0x100523c8. Its semantic owner/name
// remains OURS; this is not derived from the neighboring visibility global.
extern float ours_ModelShadowMatrix3x3_523a8[9];
extern uint32 g_ClipMask;                           // B2 +0x10052554
extern int g_CV_FogEnable;                          // B2 +0x10052bd8
extern LPDIRECT3DDEVICE3 g_pD3DDevice;             // B2 +0x10053238
extern int g_bShadows;                              // canonical d3d_init global, B2 +0x10053210
// The RConVar table links these integer globals directly. Defaults are backed
// by entries 82/83 at table RVA 0x4e194 (float defaults round to 100 and 1).
extern int g_CV_ShadowLodOffset; // Common convar provider owns native linked storage.
extern int g_CV_MaxModelShadows; // Common convar provider owns native linked storage.
extern int g_NormalTextureStage;                    // canonical renderer texture-stage global, B2 +0x1005307c
extern RTexture *g_pBoundTextures[2];               // canonical partial RTexture cache, B2 +0x10053560

// Existing model-pose and geometry helpers. 0x3e710 has the same measured
// eight-argument shape as the canonical model-core blend routine; the raw
// 0x126d0/0x12740/0x11210/0x8990 seams remain intentionally opaque.
extern void ours_BlendModelPose(void *modelArgument, OursModelAnim *animA,
                                OursModelAnim *animB, uint32 frameA,
                                uint32 frameB, float blend,
                                const DMatrix *parent, DMatrix *outputMatrices);
extern int ours_ModelShadowProbe_126d0(void *objectPosition, void *pointRecord,
                                       void *shadowMatrixRow);
extern void ours_ModelShadowBuildPlane_12740(void *outMatrix,
                                             void *pointRecords,
                                             void *pointScratch,
                                             void *shadowMatrixRow);
extern void ours_ModelShadowFinalize_11210(void);
extern void ours_ModelShadowNoClip_08990(uint32 alphaDiffuse);
extern void ours_ModelShadowGeometry_06d10(uint32 alphaDiffuse);

// Minimal measured tracker view for offsets read at 0x28e2b..0x28e5b.
struct OursShadowTrackerView
{
    uint8 unknown00[0x20];
    OursModelAnim *anim20;
    uint8 unknown24[8];
    uint32 frame2c;
    uint8 unknown30[0x0c];
    uint32 frame3c;
    float blend40;
};
typedef char OursAssert_AuxTrackerSize[(sizeof(OursShadowTrackerView) == 0x44) ? 1 : -1];

static uint32 ours_ShadowClampCount(int count)
{
    if (count >= 3) return 3;
    if (count < 0) return 0;
    return (uint32)count;
}

// B2 entry 0x28444. The DMatrix type is a measured logical view of the pointer
// passed in EAX; no additional fields are attached to it.
void ours_ModelAuxiliary_28444(void *renderParams)
{
    DMatrix *objectTransform = (DMatrix *)renderParams;
    uint32 shadowCount = ours_ShadowClampCount(g_CV_MaxModelShadows);
    uint8 scratch[0x23c];
    DVector objectPosition;
    double fade;
    uint32 savedClipMask;
    uint32 acceptedCount = 0;
    DWORD savedStates[5];
    static const D3DRENDERSTATETYPE states[5] = {
        (D3DRENDERSTATETYPE)9, (D3DRENDERSTATETYPE)0x1b,
        (D3DRENDERSTATETYPE)0x13, (D3DRENDERSTATETYPE)0x14,
        (D3DRENDERSTATETYPE)0x0e
    };
    static const DWORD shadowStates[5] = { 1, 1, 5, 6, 1 };
    unsigned int i;

    // Native early exits: MaxModelShadows<=0 or the canonical g_bShadows gate off.
    if (!shadowCount || !g_bShadows)
        return;

    // Fade expression measured at 0x2848d..0x284ee. Native stores the x87
    // result as a qword, caps that value at 110, then performs the later double
    // comparison against 254.4. Keep the signed raw-float threshold test.
    {
        union { float f; uint32 u; } distanceBits;
        float clampedDistance;
        distanceBits.f = ours_ModelDistance;
        if ((long)distanceBits.u < (long)0x447a0000)
            clampedDistance = distanceBits.f;
        else
            clampedDistance = 1000.0f;
        fade = ((double)1000.0f - (double)clampedDistance)
             * (double)0.001f * (double)255.0f;
        if (fade >= (double)110.0f) fade = (double)110.0f;
        // Native retains this compare after the 110 cap. It is normally false
        // for finite values, but remains part of the observed control flow.
        if (fade >= 254.4)
            return;
    }

    // The first pass samples one 16-byte record per candidate shadow. The
    // third helper argument is the candidate row of the separately initialized
    // 0x523a8 3x3 block. Record +4 is compared to 0.7f;
    // accepted records are compacted.
    objectPosition.x = *(float *)((uint8 *)ours_ModelCurrentObject + 0x38);
    objectPosition.y = *(float *)((uint8 *)ours_ModelCurrentObject + 0x3c);
    objectPosition.z = *(float *)((uint8 *)ours_ModelCurrentObject + 0x40);
    for (i = 0; i < shadowCount; ++i)
    {
        uint8 *record = scratch + 0x20 + acceptedCount * 0x10;
        float *control = &ours_ModelShadowMatrix3x3_523a8[i * 3];
        if (ours_ModelShadowProbe_126d0(
                (uint8 *)ours_ModelCurrentObject + 0x38, record,
                control) &&
            *(float *)(record + 4) > 0.7f)
        {
            // Native copies and transforms the control triple into a compact
            // local point vector. The two indices are intentionally distinct:
            // EBX follows the candidate control index, while ESI follows the
            // accepted-record index. When a candidate is skipped, later reads
            // at candidateVector retain the native uninitialized stack state.
            {
                float *pointVectors = (float *)(scratch + 0xa0);
                float *acceptedVector = pointVectors + acceptedCount * 3;
                float *candidateVector = pointVectors + i * 3;
                const float pointBase = 0.0f;  // measured B2 data RVA 0x58e04
                const float pointScale = 200.0f; // measured B2 data RVA 0x58e1c

                // Stores mirror 0x2854f..0x285f6. The native three array bases
                // are the same byte vector at +0xa0,+0xa4,+0xa8, so the lanes
                // are represented here as one interleaved xyz vector.
                acceptedVector[0] = pointBase - control[0];
                acceptedVector[0] = pointScale * candidateVector[0];
                acceptedVector[2] = pointBase - control[2];
                acceptedVector[2] = pointScale * candidateVector[2];
                acceptedVector[1] = pointBase - control[1];
                acceptedVector[1] = pointScale * candidateVector[1];
                acceptedVector[0] = candidateVector[0] + objectPosition.x;
                acceptedVector[1] = candidateVector[1] + objectPosition.y;
                acceptedVector[2] = candidateVector[2] + objectPosition.z;
            }
            ++acceptedCount;
        }
    }

    // Native advances the model frame once, then clamps it to [0, model+0xb0].
    ours_ModelFrame += (uint32)g_CV_ShadowLodOffset;
    if ((int)ours_ModelFrame < 0)
        ours_ModelFrame = 0;
    else if (ours_ModelFrame > *(uint32 *)((uint8 *)ours_ModelCurrentData + 0xb0))
        ours_ModelFrame = *(uint32 *)((uint8 *)ours_ModelCurrentData + 0xb0);

    savedClipMask = g_ClipMask;
    g_ClipMask = 0x3f;

    // Native conditionally unbinds the current model texture stage before the
    // shadow state setup, then clears the canonical per-stage cache slot.
    {
        uint32 stage = (uint32)g_NormalTextureStage;
        if (g_pBoundTextures[stage])
        {
            g_pD3DDevice->SetTexture(stage, 0);
            g_pBoundTextures[stage] = 0;
        }
    }

    if (g_CV_FogEnable)
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1c, 0);
    for (i = 0; i < 5; ++i)
    {
        g_pD3DDevice->GetRenderState(states[i], &savedStates[i]);
        g_pD3DDevice->SetRenderState(states[i], shadowStates[i]);
    }

    // Each accepted shadow uses a compacted record, its matching 12-byte local
    // point vector, and the corresponding row of the measured 3x3 matrix. Native advances
    // those pointer bases by 0x10, 0x0c, and 0x0c respectively at 0x2904b..87.
    for (i = 0; i < acceptedCount; ++i)
    {
        DMatrix *planeMatrix = (DMatrix *)(scratch + 0x1a0);
        DMatrix *viewPlane = (DMatrix *)(scratch + 0x160);
        DMatrix *parent = (DMatrix *)(scratch + 0x120);
        uint8 *pointRecords = scratch + 0x20 + i * 0x10;
        uint8 *pointScratch = scratch + 0xa0 + i * 12;
        void *shadowMatrixRow = &ours_ModelShadowMatrix3x3_523a8[i * 3];
        OursShadowTrackerView *tracker =
            (OursShadowTrackerView *)ours_ModelCurrentTracker;

        ours_ModelShadowBuildPlane_12740(planeMatrix, pointRecords,
                                         pointScratch, shadowMatrixRow);
        MatMul(viewPlane, &g_ViewParams.m_mView, planeMatrix);
        // The native block computes view * plane at 0x2889e..0x28bcd, then
        // (view * plane) * incoming object transform at 0x28bd0..0x28e28.
        // MatMul preserves the measured operand order; x87 term order remains
        // an instruction-level strict-match seam.
        MatMul(parent, viewPlane, objectTransform);
        ours_BlendModelPose(ours_ModelCurrentData, tracker->anim20,
                            tracker->anim20, tracker->frame2c,
                            tracker->frame3c, tracker->blend40,
                            parent,
                            *(DMatrix **)((uint8 *)ours_ModelCurrentData + 0xc8));

        // 0x28e68..0x28f0b computes the object-position center through the
        // helper-produced matrix with a homogeneous divide; 0x58e00 is 1.0f.
        // The native matrix expression is represented by the existing inline
        // helper, while its x87 evaluation order remains unproven.
        {
            DVector *center = (DVector *)(scratch + 0x100);
            unsigned int plane;
            MatVMul_H(center, planeMatrix, &objectPosition);
            g_ClipMask = 0x3f;
            for (plane = 0; plane < 6; ++plane)
            {
                OursClipPlane *p = &g_ViewParams.m_ClipPlanes[plane];
                float distance = center->x * p->normal[0]
                               + center->y * p->normal[1]
                               + center->z * p->normal[2] - p->distance;
                if (distance < -ours_ModelBoundRadius)
                {
                    // Target rejects this shadow candidate and advances to
                    // the next record without invoking either geometry body.
                    break;
                }
                if (distance > ours_ModelBoundRadius)
                    g_ClipMask &= ~(1u << plane);
            }
            if (plane != 6)
                continue;
        }

        ours_ModelShadowFinalize_11210();
        {
            __int64 integerValue = (__int64)fade;
            uint32 alpha = ((uint32)integerValue) << 24;
            if (g_ClipMask == 0)
                ours_ModelShadowNoClip_08990(alpha);
            else
                ours_ModelShadowGeometry_06d10(alpha);
        }
    }

    // Restore the five captured states, optional fog default, and original clip
    // mask in native order. Native does not restore ours_ModelFrame here.
    for (i = 0; i < 5; ++i)
        g_pD3DDevice->SetRenderState(states[i], savedStates[i]);
    if (g_CV_FogEnable)
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1c, 1);
    g_ClipMask = savedClipMask;
}
