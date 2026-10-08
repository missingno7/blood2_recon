// BINARY_DECOMPILED, provisional source for B2 d3d.ren model drawing.
// Address ancestry: B2.1 0x11230 (4943 bytes), 0x12580 (227 bytes),
// 0x12670 (94 bytes); the corresponding B2.0 bodies are byte-identical.
// All added names are OURS. The model-data field labels that remain opaque are
// deliberately expressed as measured offsets in OursModelData rather than as
// claims about the original LithTech source.

#include <math.h>
#include <stddef.h>
#include "r_slots.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include "../../../recon/libs/lt1quat/quat_lt1.h"
#include "../../../recon/engine/DE/win/counter.h"

struct OursModelData;
struct OursModelAnim;
struct LTObject;

// Exact offset view for the model's animation tracker, embedded at object+0x12c.
struct OursAnimTracker
{
    uint8 unknown00[0x14];
    OursModelData *model;                // +0x14 (object+0x140)
    uint8 unknown18[8];
    OursModelAnim *previous;             // +0x20
    uint8 unknown24[8];
    uint32 previousFrame;                // +0x2c
    OursModelAnim *current;              // +0x30
    uint8 unknown34[8];
    uint32 currentFrame;                 // +0x3c
    float blend;                         // +0x40
};

// Direct object layout view; members are present only where the binary access is
// measured. In particular, the object model pointer is tracker.model at +0x140.
struct LTObject
{
    uint8 unknown00[0x28];
    uint32 flags;                       // +0x28
    uint8 unknown2c[0x0c];
    DVector position;                   // +0x38
    DRotation rotation;                 // +0x44
    DVector scale;                      // +0x54
    uint8 unknown60[0xcc];
    OursAnimTracker tracker;             // +0x12c
    uint8 unknown170[0x0c];
    uint8 *hiddenNodes;                  // +0x17c
};

// B2 model-data fields read by 0x11230. The counts/pointers are direct reads,
// while most member identities remain OURS/unknown.
struct OursModelData
{
    uint8 unknown00[0x90];
    uint32 count90;                      // +0x90; controls byte map allocation/init
    uint32 count94;                      // +0x94; controls 32-byte and 4-byte buffers
    uint8 unknown98[8];
    uint32 limitA0;                      // +0xa0; compared to selected frame * 2
    uint8 unknownA4[0x0c];
    uint32 limitB0;                      // +0xb0; clamps selected frame
    float fieldB4;                       // +0xb4
    float fieldB8;                       // +0xb8
    float fieldBC;                       // +0xbc
    uint8 unknownC0[8];
    void *arrayC8;                       // +0xc8; 0x40-byte records
    uint32 countCC;                      // +0xcc
    uint8 unknownD0[8];
    float fieldD8;                       // +0xd8; compared against frame phase
};

struct OursAnimBoundView
{
    uint8 unknown00[0x30];
    float radius;                        // +0x30, used by 0x12580
};

struct OursClipPlane
{
    float normal[3];
    float distance;
};

struct OursModelVector3
{
    float x, y, z;
};

// Partial but offset-complete ViewParams view for the model path. These fields
// are subobjects of the existing g_ViewParams object, not separate globals.
struct ViewParams
{
    uint8 unknown000[0x9c];
    DMatrix m_mInvView;                  // +0x09c (B2 +0x525f8)
    DMatrix m_mProjection;               // +0x0dc
    DMatrix m_mView;                     // +0x11c (B2 +0x52678)
    DMatrix m_DeviceTimesProjection;     // +0x15c
    uint8 unknown19c[0x40];
    DMatrix m_FullTransform;             // +0x1dc (B2 +0x52738)
    uint8 unknown21c[0xb4];
    OursClipPlane m_ClipPlanes[6];       // +0x2d0 (B2 +0x5282c)
    OursClipPlane m_ReallyCloseClipPlanes[6]; // +0x330 (B2 +0x5288c)
    uint8 unknown390[0x24];
    DVector m_Pos;                       // +0x3b4 (B2 +0x52910)
};

// Existing scene global's +8 counter pointer, measured at B2 +0x52a68.
struct LMSceneDesc
{
    uint32 drawMode;
    uint32 *renderTicks;
    uint32 *modelTicks;                 // +0x08 counter touched by 0x12670
};

typedef char OursAssert_ModelCount90[(offsetof(OursModelData, count90) == 0x90) ? 1 : -1];
typedef char OursAssert_ModelCount94[(offsetof(OursModelData, count94) == 0x94) ? 1 : -1];
typedef char OursAssert_ModelLimitA0[(offsetof(OursModelData, limitA0) == 0xa0) ? 1 : -1];
typedef char OursAssert_ModelLimitB0[(offsetof(OursModelData, limitB0) == 0xb0) ? 1 : -1];
typedef char OursAssert_ModelArrayC8[(offsetof(OursModelData, arrayC8) == 0xc8) ? 1 : -1];
typedef char OursAssert_ModelCountCC[(offsetof(OursModelData, countCC) == 0xcc) ? 1 : -1];
typedef char OursAssert_TrackerSize[(sizeof(OursAnimTracker) == 0x44) ? 1 : -1];
typedef char OursAssert_AnimRadius[(offsetof(OursAnimBoundView, radius) == 0x30) ? 1 : -1];
typedef char OursAssert_ClipPlaneSize[(sizeof(OursClipPlane) == 0x10) ? 1 : -1];
typedef char OursAssert_ObjectPosition[(offsetof(LTObject, position) == 0x38) ? 1 : -1];
typedef char OursAssert_ObjectRotation[(offsetof(LTObject, rotation) == 0x44) ? 1 : -1];
typedef char OursAssert_ObjectScale[(offsetof(LTObject, scale) == 0x54) ? 1 : -1];
typedef char OursAssert_ObjectTracker[(offsetof(LTObject, tracker) == 0x12c) ? 1 : -1];
typedef char OursAssert_ObjectModel[(offsetof(LTObject, tracker) + offsetof(OursAnimTracker, model) == 0x140) ? 1 : -1];
typedef char OursAssert_ObjectHiddenNodes[(offsetof(LTObject, hiddenNodes) == 0x17c) ? 1 : -1];
typedef char OursAssert_ViewInvView[(offsetof(ViewParams, m_mInvView) == 0x9c) ? 1 : -1];
typedef char OursAssert_ViewMatrix[(offsetof(ViewParams, m_mView) == 0x11c) ? 1 : -1];
typedef char OursAssert_ViewFull[(offsetof(ViewParams, m_FullTransform) == 0x1dc) ? 1 : -1];
typedef char OursAssert_ViewPlanes[(offsetof(ViewParams, m_ClipPlanes) == 0x2d0) ? 1 : -1];
typedef char OursAssert_ViewClosePlanes[(offsetof(ViewParams, m_ReallyCloseClipPlanes) == 0x330) ? 1 : -1];
typedef char OursAssert_ViewPosition[(offsetof(ViewParams, m_Pos) == 0x3b4) ? 1 : -1];
typedef char OursAssert_ViewSize[(sizeof(ViewParams) == 0x3c0) ? 1 : -1];
typedef char OursAssert_ModelVector3[(sizeof(OursModelVector3) == 12) ? 1 : -1];

// Shared renderer state below uses established global names; model-owned
// scratch variables are defined in this candidate TU at their measured RVAs.
extern uint32 g_ClipMask;                          // Existing renderer global, B2 +0x52554
extern float g_NearZ;                              // Existing renderer global, B2 +0x525e4
extern ViewParams g_ViewParams;                    // Existing renderer global, B2 +0x5255c
extern LMSceneDesc *g_pSceneDesc;                  // Existing renderer global, B2 +0x52a68

// Model-owned scratch/working globals, defined by this recovered core TU.
uint32 ours_ModelBufferCapacityCCPair;              // B2 +0x52340
void *ours_ModelPoseBufferB;                        // B2 +0x52344
void *ours_ModelPoseCurrent;                        // B2 +0x52348
uint32 ours_ModelBufferCapacityCC;                  // B2 +0x5234c
uint32 ours_ModelBufferCapacity94B;                 // B2 +0x52370
void *ours_ModelBuffer94B;                          // B2 +0x52374
void *ours_ModelNormalScratch[3];                   // B2 +0x52378, 3-slot pointer array
void *ours_ModelPoseBufferA;                        // B2 +0x52384
void *ours_ModelPoseBufferC;                        // B2 +0x52388
uint8 ours_ModelAmbient[4];                         // B2 +0x5238c
uint32 ours_ModelBufferCapacity94A;                 // B2 +0x52390
void *ours_ModelBuffer94A;                          // B2 +0x52394
uint32 ours_ModelBufferCapacity90;                  // B2 +0x523a0
uint8 *ours_ModelNodeVisibility;                    // B2 +0x523a4
OursModelVector3 ours_ModelLightDirection;          // B2 +0x523cc
uint32 ours_ModelOpaquePath;                        // B2 +0x523fc
uint32 ours_ModelMode;                              // B2 +0x52400
float ours_ModelBoundRadius;                        // B2 +0x52404
uint32 ours_ModelFeatureMode;                       // B2 +0x52408
float ours_ModelDistance;                           // B2 +0x5240c
uint32 ours_ModelFrame;                             // B2 +0x52410
OursAnimTracker *ours_ModelCurrentTracker;          // B2 +0x52414
LTObject *ours_ModelCurrentObject;                   // B2 +0x52418
OursModelData *ours_ModelCurrentData;                // B2 +0x5241c

extern uint8 ours_ModelColorBias;                   // B2 +0x52550
extern int g_CV_CoolFog;        // B2 +0x52bec
extern uint32 ours_ModelAlternatePlaneMode;         // B2 +0x52cbc
extern int g_CV_EnvMapAll;             // B2 +0x52c38
extern int g_CV_EnvMapEnable;             // B2 +0x52c34
extern uint32 ours_ModelForceHookMode;              // B2 +0x52bf0
extern uint32 ours_ModelBaseFrame;                  // B2 +0x52b7c
extern float ours_ModelLODScale;                    // B2 +0x4e178
extern uint32 ours_ModelTextureFeature;             // B2 +0x4e190
extern uint32 ours_ModelClipScale;                  // B2 +0x4e0c8
extern int g_CV_DrawModels;                          // Existing renderer console variable, B2 +0x4e180

// Existing APIs and direct helpers identified by the call graph.
extern void ours_SetupModelFrameState();                       // B2 +0x10840; helper identity not yet bound
extern void ours_SampleModelFogAlpha(const float *position, uint8 *rgba); // B2 +0x12e60
extern void ours_DrawModelMeshes(void *renderParams); // B2 +0x29190, matched by SDK +0x27300
extern void ours_BlendModelPose(void *modelArgument, OursModelAnim *animA,
                                OursModelAnim *animB, uint32 frameA,
                                uint32 frameB, float blend,
                                const DMatrix *parent, DMatrix *outputMatrices);
extern void ours_ModelHookDispatch(void *eaxValue, void *edxValue, void *ecxValue); // B2 +0x10e7c
// Existing callbacks recovered in common/drawmodel.cpp; B2 addresses are
// 0x10010c50, 0x10010cd0, and 0x10010d10 respectively.
extern void __fastcall d3d_TransformModelVert(DVector *pSrc, TLVertex *pDest, DMatrix *pMat);
extern void d3d_ResetModelWarble(void);
extern void __fastcall d3d_TransformModelVertWarble(DVector *pSrc, TLVertex *pDest, DMatrix *pMat);
// The empty +0x05200 callback is the existing clipping completion helper.
extern void __fastcall d3d_CopyNoExtra(TLVertex *pDest, TLVertex *pSource);
struct OursModelVertex;
extern void __fastcall ours_ModelHookTarget_10de0(OursModelVertex *, TLVertex *); // target function RVA +0x10de0

static OursAnimTracker *ours_TrackerFromObject(LTObject *object)
{
    return &object->tracker;
}

static OursModelData *ours_ModelFromObject(LTObject *object)
{
    return object->tracker.model;
}

// BINARY_DECOMPILED, B2 +0x12580. This is the per-model frustum sphere test.
// EAX carries the object and EDX carries the address of the shared clip mask.
int ours_IsModelVisible(LTObject *object, uint32 *clipMask)
{
    uint8 *instance = (uint8 *)object;
    OursAnimBoundView *previous = *(OursAnimBoundView **)(instance + 0x14c);
    OursAnimBoundView *current = *(OursAnimBoundView **)(instance + 0x15c);
    OursClipPlane *planes;
    float radius;
    float scaleX, scaleY, scaleZ;
    unsigned int planeIndex;

    radius = previous->radius;
    if (current->radius > radius)
        radius = current->radius;

    scaleX = *(float *)(instance + 0x54);
    scaleY = *(float *)(instance + 0x58);
    scaleZ = *(float *)(instance + 0x5c);
    if (scaleY > scaleX)
        scaleX = scaleY;
    if (scaleZ > scaleX)
        scaleX = scaleZ;
    radius *= scaleX;
    ours_ModelBoundRadius = radius;
    *clipMask = 0x3f;
    planes = (*(uint32 *)(instance + 0x28) & 0x40)
        ? g_ViewParams.m_ReallyCloseClipPlanes : g_ViewParams.m_ClipPlanes;

    for (planeIndex = 0; planeIndex < 6; ++planeIndex)
    {
        OursClipPlane *plane = &planes[planeIndex];
        float distance = *(float *)(instance + 0x38) * plane->normal[0]
                       + *(float *)(instance + 0x3c) * plane->normal[1]
                       + *(float *)(instance + 0x40) * plane->normal[2]
                       - plane->distance;
        if (distance < -radius)
            return 0;
        if (distance > radius)
            *clipMask &= ~(1u << planeIndex);
    }
    return 1;
}

static int ours_ResizeModelBuffer(void **buffer, unsigned long bytes)
{
    void *next;
    dfree(*buffer);
    *buffer = 0;
    next = dalloc(bytes);
    *buffer = next;
    return next != 0;
}

static int ours_EnsureModelBuffers(OursModelData *model)
{
    if (model->count90 > ours_ModelBufferCapacity90)
    {
        if (!ours_ResizeModelBuffer((void **)&ours_ModelNodeVisibility,
                                    model->count90 * 4))
        {
            ours_ModelBufferCapacity90 = 0;
            return 0;
        }
        ours_ModelBufferCapacity90 = model->count90;
    }
    if (model->count94 > ours_ModelBufferCapacity94A)
    {
        if (!ours_ResizeModelBuffer(&ours_ModelBuffer94A, model->count94 * 32))
        {
            ours_ModelBufferCapacity94A = 0;
            return 0;
        }
        ours_ModelBufferCapacity94A = model->count94;
    }
    if (model->count94 > ours_ModelBufferCapacity94B)
    {
        if (!ours_ResizeModelBuffer(&ours_ModelBuffer94B, model->count94 * 4))
        {
            ours_ModelBufferCapacity94B = 0;
            return 0;
        }
        ours_ModelBufferCapacity94B = model->count94;
    }
    if (model->countCC > ours_ModelBufferCapacityCC)
    {
        if (!ours_ResizeModelBuffer(&ours_ModelPoseBufferA, model->countCC * 64))
        {
            ours_ModelBufferCapacityCC = 0;
            return 0;
        }
        ours_ModelBufferCapacityCC = model->countCC;
    }
    if (model->countCC > ours_ModelBufferCapacityCCPair)
    {
        dfree(ours_ModelPoseBufferC);
        dfree(ours_ModelPoseBufferB);
        ours_ModelPoseBufferB = dalloc(model->countCC * 64);
        ours_ModelPoseBufferC = dalloc(model->countCC * 64);
        if (!ours_ModelPoseBufferB || !ours_ModelPoseBufferC)
        {
            ours_ModelBufferCapacityCCPair = 0;
            return 0;
        }
        ours_ModelBufferCapacityCCPair = model->countCC;
        {
            unsigned int i;
            for (i = 0; i < 3; ++i)
            {
                if (!ours_ResizeModelBuffer(&ours_ModelNormalScratch[i], model->countCC * 12))
                    return 0;
            }
        }
    }
    return 1;
}

static void ours_BuildObjectMatrix(void *object, DMatrix *matrix)
{
    float *q = (float *)((uint8 *)object + 0x44);
    DMatrix rotation;
    float *rotationValues = (float *)rotation.m;
    unsigned int i;

    for (i = 0; i < 4; ++i)
    {
        // Native 0x11691..0x11717 clamps the three vector components to zero
        // outside [-100000,+100000], and clamps w to one. The stores target the
        // object's quaternion itself. The inclusive range test also maps NaNs
        // to the native unordered-comparison fallback.
        if (!(q[i] >= -100000.0f && q[i] <= 100000.0f))
            q[i] = (i == 3) ? 1.0f : 0.0f;
    }

    quat_ConvertToMatrix(q, rotation.m);

    for (i = 0; i < 16; ++i)
        ((float *)matrix->m)[i] = rotationValues[i];
    for (i = 0; i < 3; ++i)
    {
        matrix->m[0][i] *= *(float *)((uint8 *)object + 0x54 + i * 4);
        matrix->m[1][i] *= *(float *)((uint8 *)object + 0x54 + i * 4);
        matrix->m[2][i] *= *(float *)((uint8 *)object + 0x54 + i * 4);
    }
    // Native 0x118b9..0x11914 changes handedness after scaling by negating all
    // four entries of the third column. In this row-major layout the final
    // entry is m[3][2]; m[3][3] remains the +1 written by quat_ConvertToMatrix.
    matrix->m[0][2] = -matrix->m[0][2];
    matrix->m[1][2] = -matrix->m[1][2];
    matrix->m[2][2] = -matrix->m[2][2];
    matrix->m[3][2] = -matrix->m[3][2];
    matrix->m[0][3] = *(float *)((uint8 *)object + 0x38);
    matrix->m[1][3] = *(float *)((uint8 *)object + 0x3c);
    matrix->m[2][3] = *(float *)((uint8 *)object + 0x40);
    matrix->m[3][0] = 0.0f;
    matrix->m[3][1] = 0.0f;
    // Keep the negated third-column bottom cell from the handedness conversion.
    matrix->m[3][3] = 1.0f;
}

static void ours_ApplyHiddenNodeList(OursModelData *model, LTObject *object)
{
    uint32 i;
    uint32 *entries = (uint32 *)ours_ModelNodeVisibility;
    uint8 *hidden = object->hiddenNodes;

    for (i = 0; i < model->count90; ++i)
        entries[i] = 0x01010101;

    if (hidden && *hidden != 0xff)
    {
        uint8 index;
        for (;;)
        {
            index = *hidden++;
            if (index == 0xff)
                break;
            ours_ModelNodeVisibility[index] = 0;
        }
    }
}

// BINARY_DECOMPILED, B2 +0x11230. The renderer-side flow is reproduced in
// ordinary C++; unknown data identities and the model-pipeline handoff retain
// measured offsets/provisional names. The very large vertex/light transform
// block is kept as the target's distinct matrix and node stages rather than
// relabeled as a world-polygon routine.
void ours_DrawModelBody(LTObject *object)
{
    OursModelData *model = ours_ModelFromObject(object);
    OursAnimTracker *tracker = ours_TrackerFromObject(object);
    DMatrix objectToWorld;
    DMatrix objectToCamera;
    DMatrix finalTransform;
    OursModelAnim *previous = *(OursModelAnim **)((uint8 *)object + 0x14c);
    OursModelAnim *current = *(OursModelAnim **)((uint8 *)object + 0x15c);
    uint32 previousFrame = tracker->previousFrame;
    uint32 currentFrame = tracker->currentFrame;
    float blend = tracker->blend;
    uint32 i;

    // Native body publishes the active per-object renderer state before work.
    ours_ModelCurrentTracker = tracker;
    ours_ModelCurrentObject = object;
    ours_ModelCurrentData = model;
    ours_ModelFeatureMode = 0;
    if (g_CV_EnvMapAll || (object->flags & 0x20))
    {
        if (g_CV_EnvMapEnable && g_pStruct &&
            g_pStruct->m_pEnvMapTexture)
            ours_ModelFeatureMode = 1;
    }
    if (!ours_ModelAlternatePlaneMode && (object->flags & 0x40))
        return;

    // The target computes and stores camera distance through the same scalar
    // operation once for object animation selection, then once per node light.
    {
        float dx = *(float *)((uint8 *)object + 0x38) - g_ViewParams.m_Pos.x;
        float dy = *(float *)((uint8 *)object + 0x3c) - g_ViewParams.m_Pos.y;
        float dz = *(float *)((uint8 *)object + 0x40) - g_ViewParams.m_Pos.z;
        double squared = (double)dx * dx + (double)dy * dy + (double)dz * dz;
        ours_ModelDistance = (float)sqrt(squared);
    }

    // Native sets the opaque-path state before distance-tier early returns.
    ours_ModelOpaquePath = 0;
    if (ours_ModelTextureFeature && (object->flags & 4) &&
        *((uint8 *)object + 0x33) == 0xff)
        ours_ModelOpaquePath = 1;

    // The binary selects the model's distance tier from three scaled values at
    // +b4/+b8/+bc. The conversion is toward zero (the target temporarily sets
    // the x87 rounding control word to truncate before FISTP).
    {
        float nearTier = model->fieldB4 * ours_ModelLODScale;
        float step = model->fieldB8 * ours_ModelLODScale;
        float farTier = model->fieldBC * ours_ModelLODScale;
        int selectedFrame;

        if (nearTier > ours_ModelDistance)
            selectedFrame = 0;
        else if (farTier < ours_ModelDistance)
            return;
        else
            selectedFrame = (int)((ours_ModelDistance - nearTier) / step);

        selectedFrame += (int)ours_ModelBaseFrame;
        if (selectedFrame >= (int)model->limitB0)
            selectedFrame = (int)model->limitB0 - 1;
        if (selectedFrame < 0)
            selectedFrame = 0;
        ours_ModelFrame = (uint32)selectedFrame;
    }
    ours_ModelMode = (ours_ModelDistance >= model->fieldD8) ? 1 : 0;
    ours_SetupModelFrameState();
    // Native calls +0x10840 at 0x1142d before this frame/count early return
    // at 0x11446.
    if ((ours_ModelFrame * 2) >= model->limitA0)
        return;

    if (!ours_EnsureModelBuffers(model))
        return;

    if (ours_ModelClipScale & 0x40)
    {
        g_ClipMask |= 1;
        g_NearZ = 0.01f;
    }

    ours_BuildObjectMatrix(object, &objectToWorld);

    // Existing blend API (d3d_model_pose.cpp / native +0x3e710). The first
    // call at 0x11947 is guarded by g_ModelFeatureMode at 0x1191a; its stack
    // arguments are model, previous/current anim, their frames, blend,
    // object-to-world, and +0x52384 output.
    if (ours_ModelFeatureMode)
        ours_BlendModelPose(model, previous, current, previousFrame, currentFrame,
                            blend, &objectToWorld, (DMatrix *)ours_ModelPoseBufferA);

    if (g_CV_CoolFog)
    {
        ours_SampleModelFogAlpha((const float *)((uint8 *)object + 0x38), ours_ModelAmbient);
        // Both alpha comparisons/subtraction are inside the flag branch at
        // 0x1194f..0x11988.
        if (ours_ModelAmbient[3] <= ours_ModelColorBias)
            ours_ModelAmbient[3] = 0;
        else
            ours_ModelAmbient[3] = (uint8)(ours_ModelAmbient[3] - ours_ModelColorBias);
    }

    // The no-plane branch builds a parent-space pose; the plane-active branch
    // uses the camera view. The final matrix is composed into a distinct local
    // before the last pose call, matching the non-aliased native MatMul use.
    if ((g_ClipMask & 0x3f) == 0)
    {
        MatMul(&objectToCamera, &g_ViewParams.m_mInvView, &objectToWorld);
        ours_BlendModelPose(model, previous, current, previousFrame, currentFrame,
                            blend, &objectToCamera, (DMatrix *)ours_ModelPoseBufferB);
        ours_ModelPoseCurrent = ours_ModelPoseBufferB;
        MatMul(&finalTransform, &g_ViewParams.m_FullTransform, &objectToWorld);
    }
    else
    {
        MatMul(&objectToCamera, &g_ViewParams.m_mView, &objectToWorld);
        ours_ModelPoseCurrent = model->arrayC8;
        finalTransform = objectToCamera;
    }

    // Native call at 0x1219a is unconditional after the clip/no-clip matrix
    // branch: model is argument one, final object-to-camera matrix is argument
    // seven, and model->+0xc8 is the output (argument eight).
    ours_BlendModelPose(model, previous, current, previousFrame, currentFrame,
                        blend, &finalTransform, (DMatrix *)model->arrayC8);

    // The renderer transforms the negative global direction by the matrix at
    // +0x525f8, then transforms that vector by each 0x40 node matrix. Valid
    // magnitudes are normalized to a 1024-unit integer vector; outside the
    // measured 1e-4..10000 interval the binary uses (1,0,0).
    {
        DVector sourceDirection;
        DVector transformedDirection;
        sourceDirection.x = -ours_ModelLightDirection.x;
        sourceDirection.y = -ours_ModelLightDirection.y;
        sourceDirection.z = -ours_ModelLightDirection.z;
        transformedDirection.x = g_ViewParams.m_mInvView.m[0][0] * sourceDirection.x
                               + g_ViewParams.m_mInvView.m[0][1] * sourceDirection.y
                               + g_ViewParams.m_mInvView.m[0][2] * sourceDirection.z;
        transformedDirection.y = g_ViewParams.m_mInvView.m[1][0] * sourceDirection.x
                               + g_ViewParams.m_mInvView.m[1][1] * sourceDirection.y
                               + g_ViewParams.m_mInvView.m[1][2] * sourceDirection.z;
        transformedDirection.z = g_ViewParams.m_mInvView.m[2][0] * sourceDirection.x
                               + g_ViewParams.m_mInvView.m[2][1] * sourceDirection.y
                               + g_ViewParams.m_mInvView.m[2][2] * sourceDirection.z;

    for (i = 0; i < model->countCC; ++i)
    {
        const DMatrix *pose = &((DMatrix *)ours_ModelPoseCurrent)[i];
        float x = pose->m[0][0] * transformedDirection.x
                + pose->m[1][0] * transformedDirection.y
                + pose->m[2][0] * transformedDirection.z;
        float y = pose->m[0][1] * transformedDirection.x
                + pose->m[1][1] * transformedDirection.y
                + pose->m[2][1] * transformedDirection.z;
        float z = pose->m[0][2] * transformedDirection.x
                + pose->m[1][2] * transformedDirection.y
                + pose->m[2][2] * transformedDirection.z;
        double lengthSquared = (double)x * x + (double)y * y + (double)z * z;
        float length = (float)sqrt(lengthSquared);
        if (length >= 0.0001f && length <= 10000.0f)
        {
            float reciprocalLength = 1.0f / length;
            x *= reciprocalLength;
            y *= reciprocalLength;
            z *= reciprocalLength;
        }
        else
        {
            x = 1.0f;
            y = 0.0f;
            z = 0.0f;
        }
        ((int *)ours_ModelNormalScratch[0])[i * 3 + 0] = RoundFloatToInt(x * 1024.0f);
        ((int *)ours_ModelNormalScratch[0])[i * 3 + 1] = RoundFloatToInt(y * 1024.0f);
        ((int *)ours_ModelNormalScratch[0])[i * 3 + 2] = RoundFloatToInt(z * 1024.0f);
    }
    }

    ours_ApplyHiddenNodeList(model, object);
    // Native selects one of four callback triplets from the force mode and
    // feature flag. The callback targets remain external; +0x29190 receives
    // the local object transform immediately afterward.
    if (!ours_ModelForceHookMode)
    {
        if (!ours_ModelFeatureMode)
            ours_ModelHookDispatch((void *)&d3d_CopyNoExtra,
                                   (void *)&d3d_TransformModelVert,
                                   (void *)&d3d_CopyNoExtra);
        else
            ours_ModelHookDispatch((void *)&d3d_CopyNoExtra,
                                   (void *)&d3d_TransformModelVert,
                                   (void *)&ours_ModelHookTarget_10de0);
    }
    else
    {
        if (!ours_ModelFeatureMode)
            ours_ModelHookDispatch((void *)&d3d_ResetModelWarble,
                                   (void *)&d3d_TransformModelVertWarble,
                                   (void *)&d3d_CopyNoExtra);
        else
            ours_ModelHookDispatch((void *)&d3d_ResetModelWarble,
                                   (void *)&d3d_TransformModelVertWarble,
                                   (void *)&ours_ModelHookTarget_10de0);
    }

    ours_DrawModelMeshes(&objectToWorld);
}

// BINARY_DECOMPILED, B2 +0x12670. Counter construction, visibility gate,
// body call and scene tick accumulation follow the native order.
void d3d_DrawModel(LTObject *object)
{
    Counter counter(CSTART_NONE);
    uint32 elapsed;

    if (!g_CV_DrawModels)
        return;
    if (!ours_IsModelVisible(object, &g_ClipMask))
        return;

    cnt_StartCounter(&counter);
    ours_DrawModelBody(object);
    elapsed = cnt_EndCounter(&counter);
    *g_pSceneDesc->modelTicks += elapsed;
}

// OURS: native shared model callback/TU context.
struct MainWorld;
struct OursModelData;
struct OursModelAnim;
struct OursAnimTracker;
struct OursModelVertex
{
    float position[3];                 // +0x00
    float baseU, baseV;                 // +0x0c
    signed char normalX, normalY, normalZ; // +0x14
    uint8 vertexType;                   // +0x17
    WORD remapA, remapB;                 // +0x18, +0x1a; role unresolved
};
typedef char OursAssert_ModelVertexSize[(sizeof(OursModelVertex) == 0x1c) ? 1 : -1];

extern MainWorld *g_pMainWorld;
// CVar names/links/defaults measured in both tables; C++ owners are OURS.
int g_CV_EnvMapEnable, g_CV_EnvMapAll; // both defaults and initial BSS are zero.
extern int g_CV_CoolFog;                // B2 +0x52bec, verified by console-variable table.

extern OursModelData *ours_ModelCurrentData; // B2 +0x5241c.
extern OursAnimTracker *ours_ModelCurrentTracker; // B2 +0x52414.
extern uint32 ours_ModelFrame;               // B2 +0x52410.
extern void *ours_ModelBuffer94B;            // B2 +0x52374, dword lookup/remap table.
extern void *ours_ModelNormalScratch[3];      // B2 +0x52378, measured three-slot buffer array.
extern void *ours_ModelPoseBufferA;           // B2 +0x52384, 64-byte per-type matrix records.
extern void *ours_ModelBuffer94A;              // B2 +0x52394, output stream.
extern DVector ours_ModelInverseLightColor;   // B2 +0x52354.
extern DVector ours_ModelFrameLightColor;     // B2 +0x52360.
extern uint8 ours_ModelFrameAlpha;            // B2 +0x5236c.
extern float g_EnvUScale, g_EnvVScale;        // B2 +0x52530/+0x5252c.
extern float g_EnvUAdd, g_EnvVAdd;            // B2 +0x52538/+0x52534.

typedef void (*OursModelBeginCallback)(void);
typedef void (__fastcall *OursModelVertexCallback)(OursModelVertex *, TLVertex *);
typedef void (__fastcall *OursModelTransformCallback)(DVector *, TLVertex *, DMatrix *);

// BINARY_GUIDED B2 +0x12e60 (818 bytes). MainWorld +0x08 is FogTable:
// dims +0x08..+0x10, XY stride +0x14, minimum +0x18. Native assumes the table
// is present and valid; it writes only output[3]. Coordinates are ordered with
// Z contiguous, Y stride = dimX, X stride = dimX*dimY.
void ours_SampleModelFogAlpha(const float *position, uint8 *output)
{
    const uint8 *world;
    const uint8 *fog;
    const uint8 *data;
    int dimX;
    int xyStride;
    float dx, dy, dz;
    double gx, gy, gz;
    int ix, iy, iz;
    float fx, fy, fz;
    int base;
    float x00, x01, x10, x11, x20, x21, x30, x31;
    float y0, y1, y2, y3;
    float result;

    if (!g_CV_CoolFog)
    {
        output[3] = 0xff;
        return;
    }

    world = (const uint8 *)g_pMainWorld;
    fog = world + 0x08;
    data = *(const uint8 * const *)(fog + 0x00);
    dimX = *(const int *)(fog + 0x08);
    xyStride = *(const int *)(fog + 0x14);
    // Native stores each position-minus-minimum intermediate as float, then
    // multiplies by the single-precision 1/400 constant in the x87 register.
    dx = position[0] - *(const float *)(fog + 0x18);
    dy = position[1] - *(const float *)(fog + 0x1c);
    dz = position[2] - *(const float *)(fog + 0x20);
    gx = (double)dx * (double)0.0025f;
    gy = (double)dy * (double)0.0025f;
    gz = (double)dz * (double)0.0025f;

    // The binary truncates each coordinate for the integer table coordinate,
    // while its fraction helper is floor-based (including negative positions).
    ix = (int)gx;
    iy = (int)gy;
    iz = (int)gz;
    fx = (float)(gx - floor(gx));
    fy = (float)(gy - floor(gy));
    fz = (float)(gz - floor(gz));
    base = ix * xyStride + iy * dimX + iz;

    // Eight neighboring bytes; no edge clamp or table-null test is present in
    // the measured routine. Interpolation is Z, then Y, then X.
    x00 = (float)data[base];
    x01 = (float)data[base + 1];
    x10 = (float)data[base + dimX];
    x11 = (float)data[base + dimX + 1];
    x20 = (float)data[base + xyStride];
    x21 = (float)data[base + xyStride + 1];
    x30 = (float)data[base + xyStride + dimX];
    x31 = (float)data[base + xyStride + dimX + 1];
    y0 = x00 + (x01 - x00) * fz;
    y1 = x10 + (x11 - x10) * fz;
    y2 = x20 + (x21 - x20) * fz;
    y3 = x30 + (x31 - x30) * fz;
    y0 = y0 + (y1 - y0) * fy;
    y2 = y2 + (y3 - y2) * fy;
    result = y0 + (y2 - y0) * fx;

    // Native uses truncating FISTP here and stores the low byte, without clamp.
    output[3] = (uint8)(int)result;
}

// BINARY_GUIDED B2 +0x10de0 (139 bytes). Registers are logical input/source in
// ECX and output in EDX; only output UVs +0x18/+0x1c are written. The 64-byte
// table rows are measured; their original field names are unknown.
void __fastcall ours_ModelHookTarget_10de0(OursModelVertex *source, TLVertex *output)
{
    const float *row = (const float *)((const uint8 *)ours_ModelPoseBufferA +
                                       (uint32)source->vertexType * 0x40);
    float nx = (float)source->normalX;
    float ny = (float)source->normalY;
    float nz = (float)source->normalZ;
    output->tu = (nx * row[0] + ny * row[1] + nz * row[2]) * g_EnvUScale + g_EnvUAdd;
    output->tv = (nx * row[4] + ny * row[5] + nz * row[6]) * g_EnvVScale + g_EnvVAdd;
}

// BINARY_GUIDED B2 +0x3f200 (364 bytes). The animation frame records and their
// packed point buffers are represented by measured offsets, not guessed source
// types. Each record supplies a three-byte-per-node frame stride and a word map
// selecting the model vertex whose position is updated.
void ours_BlendFrameVertices_03f200(OursModelData *model, OursModelAnim *animA,
                                    OursModelAnim *animB, uint32 frameA,
                                    uint32 frameB, float blend)
{
#ifdef D3D_SDK242
    const unsigned mapOffset=0x28, countOffset=0x2c;
#else
    const unsigned mapOffset=0x20, countOffset=0x24;
#endif
    uint8 *modelBytes = (uint8 *)model;
    uint8 *a = (uint8 *)animA;
    uint8 *b = (uint8 *)animB;
    uint32 nodeCount = *(uint32 *)(modelBytes + 0x8c);
    OursModelVertex *vertices = *(OursModelVertex **)(modelBytes + 0x98);
    int q14;

    if (nodeCount == 0)
        return;

    // Native FISTP writes a signed 64-bit integer after setting x87 truncation;
    // the inner IMUL consumes its low DWORD as a signed integer.
    q14 = (int)(__int64)(blend * 16384.0f);
    for (uint32 node = 0; node < nodeCount; ++node)
    {
        uint8 *frameInfoA = *(uint8 **)(*(uint8 **)(a + 0x14) + node * 4);
        uint8 *frameInfoB = *(uint8 **)(*(uint8 **)(b + 0x14) + node * 4);
        uint8 *frameDataA = *(uint8 **)frameInfoA;
        uint8 *frameDataB = *(uint8 **)frameInfoB;
        uint32 pointCountA = *(uint32 *)(frameDataA + countOffset);
        uint32 pointCountB = *(uint32 *)(frameDataB + countOffset);
        uint8 *packedA = *(uint8 **)(frameInfoA + 8) + frameA * pointCountA * 3;
        uint8 *packedB = *(uint8 **)(frameInfoB + 8) + frameB * pointCountB * 3;
        WORD *vertexMapA = *(WORD **)(frameDataA + mapOffset);
        float inverseQ14 = 1.0f / 16384.0f;

        // The native inner count and vertex map come from animation A's node
        // record; paired B data is indexed in its own per-node frame stride.
        for (uint32 point = 0; point < pointCountA; ++point)
        {
            int packed[3];
            for (int axis = 0; axis < 3; ++axis)
            {
                int aValue = packedA[axis];
                int bValue = packedB[axis];
                packed[axis] = (aValue << 14) + (bValue - aValue) * q14;
            }
            OursModelVertex *dst = vertices + vertexMapA[point];
            dst->position[0] = (float)packed[0] * inverseQ14;
            dst->position[1] = (float)packed[1] * inverseQ14;
            dst->position[2] = (float)packed[2] * inverseQ14;
            packedA += 3;
            packedB += 3;
        }
    }
}

static uint32 ours_PaletteColor(float b, float g, float r, uint8 a)
{
    uint32 bi = (uint32)RoundFloatToInt(b);
    uint32 gi = (uint32)RoundFloatToInt(g);
    uint32 ri = (uint32)RoundFloatToInt(r);
    return (bi & 0xff) | ((gi & 0xff) << 8) | ((ri & 0xff) << 16) |
           ((uint32)a << 24);
}

static void ours_TransformModelRecord(OursModelVertex *source, TLVertex *output,
                                      OursModelTransformCallback transform,
                                      OursModelVertexCallback vertexCallback,
                                      uint32 *palette)
{
    uint8 *modelBytes = (uint8 *)ours_ModelCurrentData;
    DMatrix *matrix = (DMatrix *)(*(uint8 **)(modelBytes + 0xc8) +
                                 (uint32)source->vertexType * 0x40);
    int *normal = (int *)ours_ModelNormalScratch[0] + (uint32)source->vertexType * 3;
    int light = source->normalX * normal[0] +
                  source->normalY * normal[1] +
                  source->normalZ * normal[2];
    int paletteIndex = (light + 0x20000) >> 14;

    transform((DVector *)source->position, output, matrix);
    output->color = palette[paletteIndex];
    output->tu = source->baseU;
    output->tv = source->baseV;
    vertexCallback(source, output);
}

// BINARY_GUIDED B2 +0x10e7c (915 bytes). The model's final two per-vertex
// words feed a measured remap table; their semantic names remain unknown.
// Callback order follows native EAX, EDX, ECX: begin, transform, per-vertex UV.
void ours_ModelHookDispatch(void *beginValue, void *transformValue, void *uvValue)
{
    uint8 *tracker = (uint8 *)ours_ModelCurrentTracker;
    OursModelData *currentData = ours_ModelCurrentData;
    OursModelBeginCallback begin = (OursModelBeginCallback)beginValue;
    OursModelTransformCallback transform = (OursModelTransformCallback)transformValue;
    OursModelVertexCallback vertexCallback = (OursModelVertexCallback)uvValue;
    uint8 *model;
    OursModelVertex *vertices;
    uint32 vertexCount;
    WORD *frameStarts;
    uint32 start;
    uint32 extensionCount;
    uint32 *remap;
    TLVertex *out;
    uint32 palette[16];
    uint32 i, n;
    float b, g, r, db, dg, dr;

    // Native updates the packed pose stream before palette preparation.
    ours_BlendFrameVertices_03f200(currentData,
        *(OursModelAnim **)(tracker + 0x20), *(OursModelAnim **)(tracker + 0x30),
        *(uint32 *)(tracker + 0x2c), *(uint32 *)(tracker + 0x3c),
        *(float *)(tracker + 0x40));

    model = (uint8 *)currentData;
    vertices = *(OursModelVertex **)(model + 0x98);
    vertexCount = *(uint32 *)(model + 0x9c);
    frameStarts = *(WORD **)(model + 0xc4);
    start = frameStarts[ours_ModelFrame];
    extensionCount = ours_ModelFrame;
    remap = (uint32 *)ours_ModelBuffer94B;
    out = (TLVertex *)ours_ModelBuffer94A;
    b = (float)ours_ModelFrameLightColor.z;
    g = (float)ours_ModelFrameLightColor.y;
    r = (float)ours_ModelFrameLightColor.x;
    db = (float)ours_ModelInverseLightColor.z * 0.0625f;
    dg = (float)ours_ModelInverseLightColor.y * 0.0625f;
    dr = (float)ours_ModelInverseLightColor.x * 0.0625f;

    for (i = 0; i < 16; ++i)
    {
        palette[i] = ours_PaletteColor(b, g, r, ours_ModelFrameAlpha);
        b += db;
        g += dg;
        r += dr;
    }

    begin();

    for (i = start; i < vertexCount; ++i)
    {
        OursModelVertex *source = vertices + i;
        remap[i] = (uint32)out;
        ours_TransformModelRecord(source, out, transform, vertexCallback, palette);
        ++out;
    }

    // Native reserves an appended per-frame tail, then walks it backwards.
    // Entries overwritten by a previous remap are skipped by the equality test.
    TLVertex *tail = out;
    for (i = 0; i < extensionCount; ++i)
        remap[vertexCount + i] = (uint32)(tail + i);
    for (n = extensionCount; n != 0; --n)
    {
        uint32 i = n - 1;
        OursModelVertex *source = vertices + vertexCount + i;
        TLVertex *dest = (TLVertex *)remap[vertexCount + i];
        if (dest == tail + i)
            ours_TransformModelRecord(source, dest, transform, vertexCallback, palette);
        remap[source->remapA] = (uint32)dest;
        remap[source->remapB] = (uint32)dest;
    }
}

void ours_ModelShadowFinalize_11210()
{
    ours_ModelHookDispatch((void *)&d3d_CopyNoExtra,
                          (void *)&d3d_TransformModelVert,
                          (void *)&d3d_CopyNoExtra);
}
