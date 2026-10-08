// BINARY_DECOMPILED written-unproven reconstruction of D3D renderer bodies at RVAs
// 0x3e1d0 (245 bytes), 0x3e2d0 (1078 bytes), and 0x3e710 (2787 bytes).
// This is not original Monolith source. Function and structure names below are OURS;
// the root body calling convention and the meanings of several fields remain uncertain.
// The quaternion-to-matrix equations are also present in the NOLF-derived LT1 header
// recon/libs/lt1quat/quat_lt1.h; that is ancestry evidence, while the B2.1 body remains
// authoritative for this renderer copy.

#include <math.h>
#include <stddef.h>
#include "r_common.h"
#include "matrix_ops.h"

// OURS: a seven-float model-animation frame. The D3D bodies index these with a
// 0x1c-byte stride, read position at +0..+8, and quaternion at +0x0c..+0x18.
struct OursModelAnimFrame
{
    float position[3];
    float quaternion[4];
};

struct OursModelNode;

// OURS: measured node-animation record view (0x34-byte stride in the tree).
// `affine6` is used only when the associated ModelNode has flag bit 4. Its exact
// semantic name is unresolved; the binary uses its first three values as the diagonal
// of an additional affine matrix and its last three as translation.
struct OursModelAnimNode
{
    OursModelNode *modelNode;            // +0x00
    uint8 unknown04[0x0c];               // +0x04
    float affine6[6];                    // +0x10
    OursModelAnimFrame *frames;          // +0x28
    uint32 unknown2c;                    // +0x2c
    OursModelAnimNode *children;         // +0x30; children are 0x34 bytes apart
};

// OURS: the target reads only these fields from the associated model-node object.
struct OursModelNode
{
    uint8 unknown00[0x2e];
    uint8 flags;                         // +0x2e
    uint8 unknown2f[5];
    uint32 childCount;                   // +0x34
};

// OURS: the 0x74-byte ModelAnim view evidenced by the inline root record.
// The root record starts at +0x40; its frame and child pointers are consequently
// at +0x68 and +0x70.
struct OursModelAnim
{
    uint8 unknown00[0x40];
    OursModelAnimNode root;
};

// OURS: compile-time layout checks for the measured B2 frame/node records.
typedef char OursAssert_FrameSize[(sizeof(OursModelAnimFrame) == 0x1c) ? 1 : -1];
typedef char OursAssert_NodeSize[(sizeof(OursModelAnimNode) == 0x34) ? 1 : -1];
typedef char OursAssert_RootOffset[(offsetof(OursModelAnim, root) == 0x40) ? 1 : -1];
typedef char OursAssert_AnimSize[(sizeof(OursModelAnim) == 0x74) ? 1 : -1];
typedef char OursAssert_RootFramesOffset[
    (offsetof(OursModelAnim, root) + offsetof(OursModelAnimNode, frames) == 0x68) ? 1 : -1];
typedef char OursAssert_RootChildrenOffset[
    (offsetof(OursModelAnim, root) + offsetof(OursModelAnimNode, children) == 0x70) ? 1 : -1];

typedef DMatrix OursMatrix4; // Released matrix ABI, shared with the verified renderer helper.

// OURS: shared scratch globals observed at D3D RVAs +0x54f20 through +0x54f9c.
// Their use makes the target routines non-reentrant. The target also tests and sets
// bits 0 and 1 of a byte at +0x54f2c, but that byte has no initialization body or
// consumer. Released basedefs_de.h/dvector.h declares empty default constructors for
// DRotation and DVector; this guard sequence is treated as compiler lifetime
// bookkeeping and is omitted from the recovered pose algorithm.
static uint32 ours_frameA;
static uint32 ours_frameB;
static float ours_blend;
static OursModelAnimFrame *ours_framePtrA;
static OursModelAnimFrame *ours_framePtrB;
static float ours_quaternion[4];
static float ours_matrixCopy[4][4];
static float ours_auxScratch[6];

// BINARY_DECOMPILED, RVA 0x3e1d0. The order of the matrix stores follows the
// row-major DMatrix layout used by the surrounding renderer.
// B2 d3d.ren 0x3e1d0: the released quat_ConvertToMatrix body (strict copy at 0xac10, transform.cpp)
// with the rotation stores transposed (identical instruction stream; they go to m[j][i]); the zero chain is
// the released one.
void ours_D3DQuatToMatrix(const float *q, OursMatrix4 *matrix)
{
    float (*mat)[4] = matrix->m;
    float s, xs, ys, zs, wx, wy, wz, xx, xy, xz, yy, yz, zz;

    s = 2.0f / ((q[0] * q[0]) + (q[1] * q[1]) +
        (q[2] * q[2]) + (q[3] * q[3]));

    xs = q[0] * s;
    ys = q[1] * s;
    zs = q[2] * s;
    wx = q[3] * xs;
    wy = q[3] * ys;
    wz = q[3] * zs;
    xx = q[0] * xs;
    xy = q[0] * ys;
    xz = q[0] * zs;
    yy = q[1] * ys;
    yz = q[1] * zs;
    zz = q[2] * zs;

    mat[0][0] = 1.0f - (yy + zz);
    mat[1][0] = xy - wz;
    mat[2][0] = xz + wy;

    mat[0][1] = xy + wz;
    mat[1][1] = 1.0f - (xx + zz);
    mat[2][1] = yz - wx;
    mat[0][2] = xz - wy;
    mat[1][2] = yz + wx;
    mat[2][2] = 1.0f - (xx + yy);
    mat[0][3] = mat[1][3] = mat[2][3] = mat[3][0] = mat[3][1] = mat[3][2] = 0.0f;
    mat[3][3] = 1.0f;
}

// The target calls the existing MatMul helper (B2 +fb60, SDK +fae0).
// Reuse its released accumulation order rather than a second local matrix algorithm.
static void ours_Multiply4x4(OursMatrix4 *dest, const OursMatrix4 *left,
                             const OursMatrix4 *right)
{
    MatMul(dest, (DMatrix *)left, (DMatrix *)right);
}

static void ours_SlerpFrameRotation(const float *qA, const float *qB, float t,
                                    float *dest)
{
    float dot;
    float adjustedB[4];
    float scaleA, scaleB;
    unsigned int i;

    dot = qA[0] * qB[0] + qA[1] * qB[1] + qA[2] * qB[2] + qA[3] * qB[3];
    if (dot < 0.0f)
    {
        dot = -dot;
        for (i = 0; i < 4; ++i)
            adjustedB[i] = -qB[i];
    }
    else
    {
        for (i = 0; i < 4; ++i)
            adjustedB[i] = qB[i];
    }

    // Both B2.0 and B2.1 compare 1-dot against the measured 1e-5 double constant.
    if ((1.0 - dot) > 0.00001f)
    {
        float omega = (float)atan2(sqrt((1.0f + dot) * (1.0f - dot)), dot);
        float sinOmega = (float)sin(omega);
        scaleA = (float)(sin((1.0f - t) * omega) / sinOmega);
        scaleB = (float)(sin(t * omega) / sinOmega);
    }
    else
    {
        scaleA = 1.0f - t;
        scaleB = t;
    }

    for (i = 0; i < 4; ++i)
        dest[i] = scaleA * qA[i] + scaleB * adjustedB[i];
}

static OursModelAnimFrame *ours_FrameAt(OursModelAnimNode *node, uint32 frame)
{
    return (OursModelAnimFrame *)((uint8 *)node->frames + frame * 0x1c);
}

static OursModelAnimFrame *ours_RootFrameAt(OursModelAnim *anim, uint32 frame)
{
    return (OursModelAnimFrame *)((uint8 *)anim->root.frames + frame * 0x1c);
}

static void ours_InterpolateAux6(const float *a, const float *b, float t, float *out)
{
    unsigned int i;
    for (i = 0; i < 6; ++i)
        out[i] = a[i] + (b[i] - a[i]) * t;
}

static void ours_BuildAuxiliaryMatrix(const float *v, OursMatrix4 *matrix)
{
    unsigned int i;
    for (i = 0; i < 4; ++i)
    {
        matrix->m[i][0] = 0.0f;
        matrix->m[i][1] = 0.0f;
        matrix->m[i][2] = 0.0f;
        matrix->m[i][3] = 0.0f;
    }
    matrix->m[0][0] = v[0];
    matrix->m[0][3] = v[3];
    matrix->m[1][1] = v[1];
    matrix->m[1][3] = v[4];
    matrix->m[2][2] = v[2];
    matrix->m[2][3] = v[5];
    matrix->m[3][3] = 1.0f;
}

static void ours_ApplyAuxiliaryMatrix(OursMatrix4 *dest, const float *v)
{
    OursMatrix4 aux;
    ours_BuildAuxiliaryMatrix(v, &aux);
    ours_matrixCopy[0][0] = dest->m[0][0];
    ours_matrixCopy[0][1] = dest->m[0][1];
    ours_matrixCopy[0][2] = dest->m[0][2];
    ours_matrixCopy[0][3] = dest->m[0][3];
    ours_matrixCopy[1][0] = dest->m[1][0];
    ours_matrixCopy[1][1] = dest->m[1][1];
    ours_matrixCopy[1][2] = dest->m[1][2];
    ours_matrixCopy[1][3] = dest->m[1][3];
    ours_matrixCopy[2][0] = dest->m[2][0];
    ours_matrixCopy[2][1] = dest->m[2][1];
    ours_matrixCopy[2][2] = dest->m[2][2];
    ours_matrixCopy[2][3] = dest->m[2][3];
    ours_matrixCopy[3][0] = dest->m[3][0];
    ours_matrixCopy[3][1] = dest->m[3][1];
    ours_matrixCopy[3][2] = dest->m[3][2];
    ours_matrixCopy[3][3] = dest->m[3][3];
    ours_Multiply4x4(dest, (const OursMatrix4 *)&ours_matrixCopy, &aux);
}

// BINARY_DECOMPILED, RVA 0x3e2d0. The returned pointer is the first unused matrix
// slot after this node and every descendant (each matrix occupies 0x40 bytes).
static OursMatrix4 *ours_BlendAnimNode(OursModelAnimNode *a, OursModelAnimNode *b,
                                      const OursMatrix4 *parent, OursMatrix4 *dest)
{
    OursModelAnimFrame *frameA = ours_FrameAt(a, ours_frameA);
    OursModelAnimFrame *frameB = ours_FrameAt(b, ours_frameB);
    OursMatrix4 local;
    OursModelNode *modelNode = a->modelNode;
    OursMatrix4 *next;
    uint32 i;

    ours_framePtrA = frameA;
    ours_framePtrB = frameB;
    ours_SlerpFrameRotation(ours_framePtrA->quaternion, ours_framePtrB->quaternion,
                            ours_blend, ours_quaternion);
    ours_D3DQuatToMatrix(ours_quaternion, &local);
    local.m[0][3] = ours_framePtrA->position[0] + (ours_framePtrB->position[0] - ours_framePtrA->position[0]) * ours_blend;
    local.m[1][3] = ours_framePtrA->position[1] + (ours_framePtrB->position[1] - ours_framePtrA->position[1]) * ours_blend;
    local.m[2][3] = ours_framePtrA->position[2] + (ours_framePtrB->position[2] - ours_framePtrA->position[2]) * ours_blend;
    ours_Multiply4x4(dest, parent, &local);

    next = dest + 1;
    for (i = 0; i < modelNode->childCount; ++i)
    {
        OursModelAnimNode *childA = (OursModelAnimNode *)((uint8 *)a->children + i * 0x34);
        OursModelAnimNode *childB = (OursModelAnimNode *)((uint8 *)b->children + i * 0x34);
        next = ours_BlendAnimNode(childA, childB, dest, next);
    }

    // Observed after the child walk: the optional matrix changes this node's output
    // after its children were formed from the pre-adjusted output.
    if (modelNode->flags & 4)
    {
        ours_InterpolateAux6(a->affine6, b->affine6, ours_blend, ours_auxScratch);
        ours_ApplyAuxiliaryMatrix(dest, ours_auxScratch);
    }
    return next;
}

// BINARY_DECOMPILED, RVA 0x3e710. The first stack slot is present at callers but is
// not read by this body; its type and role are unresolved. The other arguments are
// inferred from the wrapper's direct call sites. Matrix output is a preorder array.
void ours_BlendModelPose(void *unreadFirstSlot, OursModelAnim *animA, OursModelAnim *animB,
                         uint32 frameA, uint32 frameB, float blend,
                         const OursMatrix4 *parent, OursMatrix4 *outputMatrices)
{
    OursModelAnimFrame *rootFrameA;
    OursModelAnimFrame *rootFrameB;
    OursModelNode *rootModelNode;
    OursMatrix4 localRoot;
    OursMatrix4 *next;
    uint32 i;

    ours_frameA = frameA;
    ours_frameB = frameB;
    ours_blend = blend;
    rootModelNode = animA->root.modelNode;
    rootFrameA = ours_RootFrameAt(animA, frameA);
    rootFrameB = ours_RootFrameAt(animB, frameB);
    ours_framePtrA = rootFrameA;
    ours_framePtrB = rootFrameB;

    ours_SlerpFrameRotation(ours_framePtrA->quaternion, ours_framePtrB->quaternion,
                            ours_blend, ours_quaternion);
    ours_D3DQuatToMatrix(ours_quaternion, &localRoot);
    localRoot.m[0][3] = ours_framePtrA->position[0] + (ours_framePtrB->position[0] - ours_framePtrA->position[0]) * ours_blend;
    localRoot.m[1][3] = ours_framePtrA->position[1] + (ours_framePtrB->position[1] - ours_framePtrA->position[1]) * ours_blend;
    localRoot.m[2][3] = ours_framePtrA->position[2] + (ours_framePtrB->position[2] - ours_framePtrA->position[2]) * ours_blend;
    ours_Multiply4x4(&outputMatrices[0], parent, &localRoot);

    next = outputMatrices + 1;
    for (i = 0; i < rootModelNode->childCount; ++i)
    {
        OursModelAnimNode *childA = (OursModelAnimNode *)((uint8 *)animA->root.children + i * 0x34);
        OursModelAnimNode *childB = (OursModelAnimNode *)((uint8 *)animB->root.children + i * 0x34);
        next = ours_BlendAnimNode(childA, childB, &outputMatrices[0], next);
    }

    // The root's six auxiliary values are at ModelAnim +0x50..+0x64, the same
    // positions as root.affine6. As in the child helper, this is applied after children.
    if (rootModelNode->flags & 4)
    {
        ours_InterpolateAux6(animA->root.affine6, animB->root.affine6,
                             ours_blend, ours_auxScratch);
        ours_ApplyAuxiliaryMatrix(&outputMatrices[0], ours_auxScratch);
    }
}
