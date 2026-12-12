// BINARY_DECOMPILED written-unproven reconstruction of the B2.1 d3d.ren model transform unit: 0x3e2d0 (1078 bytes,
// model_RecurseAndCreateTransforms), 0x3e710 (2787 bytes, model_CreateTransforms2) and 0x3f200 (364 bytes,
// model_InterpolateDVertices); SDK 24.2a 0x33dd0 / 0x34220 / 0x34d30. Function order follows the LT1 model file
// (Shogo Linux server.dll: CreateTransforms, CreateTransforms2, GetNodeTransform, InterpolateDVertices).
// This is not original Monolith source. Genuine names come from the unstripped Shogo Linux images (LT1 model code);
// record views, `ours_` routine names and field names below are OURS. The node routine's statement form follows the
// Shogo 2.2 debug server body of the same routine (as the engine copy, recon/engine/DE/Shared/model_construct.cpp):
// quat_Slerp (quat_lt1.h), quat_ConvertToMatrixTransposed, MatMul, MAT_SET / MAT_COPY, the saved output pointer.
// Unit shape: -Qip expands the node routine inside model_CreateTransforms2 (explicit inline) together with the
// conversion and MatMul, while the out-of-line node routine calls them (default heuristic refusals). The conversion
// copy this unit emits is a duplicate COMDAT of the one d3d_model_quat.cpp supplies (linked first, 0x3e1d0); the
// MatMul copy matches 0xfb60 like the other units' copies.
// Pool evidence (.data1 0x592a0..; SDK 0x4f180..): model_CreateTransforms packet 0x592b0, node routine 0x592d8,
// model_CreateTransforms2 0x592f8, model_GetNodeTransform 0x59320, model_InterpolateDVertices 0x59344, at the offsets
// of this unit's packets; the first 16 bytes (0.0f, 0.0f, 1.0f, 0.0f) are unidentified here (ours: the duplicate
// conversion copy's packet; no code reads either). model_CreateTransforms and model_GetNodeTransform are compiled but
// unreferenced in the renderer: the original link dropped them (no code in B2.1 d3d.ren).

#include <math.h>
#include <stddef.h>
#include "r_common.h"
#include "matrix_ops.h"
#include "../../../recon/libs/lt1quat/quat_lt1.h"

// OURS: a seven-float model-animation frame. The D3D bodies index these with a
// 0x1c-byte stride, read position at +0..+8, and quaternion at +0x0c..+0x18.
struct OursModelAnimFrame
{
    float position[3];
    float quaternion[4];
};

struct OursModelNode;

// OURS: measured node-animation record view (0x34-byte stride in the tree).
// The two DVectors are used only when the associated ModelNode has flag bit 4: the interpolated scale (diagonal) and
// translation of an additional matrix (the engine copy's view has the same DVector pair at +0x10 / +0x1c). Member
// access, not a float array, is what the native -Qip scheduling regions of model_CreateTransforms2 require.
struct OursModelAnimNode
{
    OursModelNode *modelNode;            // +0x00
    uint8 unknown04[0x0c];               // +0x04
    DVector nodeScale;                   // +0x10
    DVector nodeTranslation;             // +0x1c
    OursModelAnimFrame *frames;          // +0x28
    uint32 unknown2c;                    // +0x2c
    OursModelAnimNode *children;         // +0x30; children are 0x34 bytes apart
};

// OURS: the target reads only these fields from the associated model-node object (SDK 24.2a: child count +0x04,
// flags +0x36).
struct OursModelNode
{
#ifdef D3D_SDK242
    uint8 unknown00[4];
    uint32 childCount;                   // +0x04
    uint8 unknown08[0x2e];
    uint8 flags;                         // +0x36
#else
    uint8 unknown00[0x2e];
    uint8 flags;                         // +0x2e
    uint8 unknown2f[5];
    uint32 childCount;                   // +0x34
#endif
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

// Genuine names (Shogo Linux soft.ren/glx.ren symbols of the LT1 model transform code): the current key pair and the
// blend percent are the file statics g_iCreateTransformKeys / g_CreateTransformPercent (B2 0x54f20..0x54f28).
static uint32 g_iCreateTransformKeys[2];
static float g_CreateTransformPercent;

// Genuine LT1 quat_ConvertToMatrixTransposed (Shogo Linux ELF symbol quat_ConvertToMatrixTransposed__FPfPA3_f):
// an inline definition with an extern prototype. The node routine's expansion inside model_CreateTransforms2 inlines
// it, while the out-of-line node routine calls it (kept copy: d3d_model_quat.cpp, 0x3e1d0 / SDK 0x33cd0).
void quat_ConvertToMatrixTransposed(float *pQuat, float mat[4][4]);

inline void quat_ConvertToMatrixTransposed(float *pQuat, float mat[4][4])
{
	float s, xs, ys, zs, wx, wy, wz, xx, xy, xz, yy, yz, zz;

	// get the values for matrix calcuation...
	s = 2.0f / ((pQuat[0] * pQuat[0]) + (pQuat[1] * pQuat[1]) +
		(pQuat[2] * pQuat[2]) + (pQuat[3] * pQuat[3]));

	xs = pQuat[0] * s;
	ys = pQuat[1] * s;
	zs = pQuat[2] * s;

	wx = pQuat[3] * xs;
	wy = pQuat[3] * ys;
	wz = pQuat[3] * zs;

	xx = pQuat[0] * xs;
	xy = pQuat[0] * ys;
	xz = pQuat[0] * zs;

	yy = pQuat[1] * ys;
	yz = pQuat[1] * zs;

	zz = pQuat[2] * zs;

	// Fill in matrix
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

// BINARY_DECOMPILED, RVA 0x3e2d0 (Shogo name model_RecurseAndCreateTransforms(AnimNode_t*, AnimNode_t*, DMatrix*,
// DMatrix*), a static recursive routine; ours_BlendAnimNode is OURS). Its function-local statics follow the Shogo
// symbols mTemp, pKey1, pKey2, quat, scale, shift (B2 0x54f30..0x54f9f); the two DVector statics carry the guard bits
// 1 and 2 of 0x54f2c that native tests at entry (ICL -Qvc5 guard byte). B2's quat is a plain float[4] (no guard
// bit). Statement order as the Shogo debug body: keys, slerp, conversion, interpolated translation, parent * local
// into the saved output slot, children, then the post-order scale/shift composition. Returns the first unused
// matrix slot after this node and every descendant (each matrix occupies 0x40 bytes).
static inline OursMatrix4 *ours_BlendAnimNode(OursModelAnimNode *a, OursModelAnimNode *b,
                                             OursMatrix4 *parent, OursMatrix4 *dest)
{
    static OursMatrix4 mTemp;
    static OursModelAnimFrame *pKey1, *pKey2;
    static float quat[4];
    static DVector scale, shift;
    OursMatrix4 local;
    OursMatrix4 *current;
    uint32 i;

    pKey1 = a->frames + g_iCreateTransformKeys[0];
    pKey2 = b->frames + g_iCreateTransformKeys[1];
    quat_Slerp(quat, pKey1->quaternion, pKey2->quaternion, g_CreateTransformPercent);
    quat_ConvertToMatrixTransposed(quat, local.m);
    local.m[0][3] = pKey1->position[0] + (pKey2->position[0] - pKey1->position[0]) * g_CreateTransformPercent;
    local.m[1][3] = pKey1->position[1] + (pKey2->position[1] - pKey1->position[1]) * g_CreateTransformPercent;
    local.m[2][3] = pKey1->position[2] + (pKey2->position[2] - pKey1->position[2]) * g_CreateTransformPercent;

    current = dest;
    MatMul(dest, parent, &local);
    dest++;

    for (i = 0; i < a->modelNode->childCount; i++)
    {
        dest = ours_BlendAnimNode(&a->children[i], &b->children[i], current, dest);
    }

    if (a->modelNode->flags & 4)
    {
        VEC_LERP(scale, a->nodeScale, b->nodeScale, g_CreateTransformPercent);
        VEC_LERP(shift, a->nodeTranslation, b->nodeTranslation, g_CreateTransformPercent);

        MAT_SET(local,
            scale.x, 0.0f, 0.0f, shift.x,
            0.0f, scale.y, 0.0f, shift.y,
            0.0f, 0.0f, scale.z, shift.z,
            0.0f, 0.0f, 0.0f, 1.0f);

        MAT_COPY(mTemp, *current);
        MatMul(current, &mTemp, &local);
    }

    return dest;
}

// LT1 model_CreateTransforms (Shogo Linux ELF model_CreateTransforms__FP5ModelP9ModelAnimT1UlUlfP7DMatrix; the engine
// copy is Client.exe 0x37870): the identity-parent variant. Unreferenced in the renderer, so the original link dropped
// it (no code in B2.1 d3d.ren), but it is compiled here: its .data1 packet is the pool bytes at 0x592b0..0x592d3
// (SDK 0x4f190), and it fixes the SDK 24.2a .bss order of the unit statics (percent, pKey2, keys, pKey1, ...).
void model_CreateTransforms(void *pModel, OursModelAnim *pAnim1, OursModelAnim *pAnim2,
                            uint32 iKey1, uint32 iKey2, float percent, OursMatrix4 *pTransforms)
{
    OursMatrix4 mIdentity;

    Mat_Identity(&mIdentity);
    g_iCreateTransformKeys[0] = iKey1;
    g_iCreateTransformKeys[1] = iKey2;
    g_CreateTransformPercent = percent;
    ours_BlendAnimNode(&pAnim1->root, &pAnim2->root, &mIdentity, pTransforms);
}

// BINARY_DECOMPILED, RVA 0x3e710 (Shogo name model_CreateTransforms2(Model*, ModelAnim*, ModelAnim*, unsigned long,
// unsigned long, float, DMatrix*, DMatrix*); ours_BlendModelPose and the const parent are the existing OURS link
// identity of its callers). The first argument is not read. It publishes the key pair and percent, then forms the
// root and its subtree through the node routine (native expands that routine here).
void ours_BlendModelPose(void *unreadFirstSlot, OursModelAnim *animA, OursModelAnim *animB,
                         uint32 frameA, uint32 frameB, float blend,
                         const OursMatrix4 *parent, OursMatrix4 *outputMatrices)
{
    g_iCreateTransformKeys[0] = frameA;
    g_iCreateTransformKeys[1] = frameB;
    g_CreateTransformPercent = blend;
    ours_BlendAnimNode(&animA->root, &animB->root, (OursMatrix4 *)parent, outputMatrices);
}

// LT1 model_GetNodeTransform (Shogo Linux ELF model_GetNodeTransform__FP5ModelP9ModelAnimT1UlUlfUlP7DMatrixT7; engine
// copy strict at Server.dll 0x14f57, model_construct.cpp, whose Shogo-debug statement form this follows). Unreferenced
// in the renderer (dropped by the original link); compiled here, its .data1 packet is the pool bytes at 0x59320
// (SDK 0x4f200). The node-table view (+0x3c) and the parent link (+0x2c) are OURS, as in the engine copy.
struct OursNodeAnimTable
{
    uint8 unknown00[0x3c];
    OursModelAnimNode **nodes;           // +0x3c
};

void model_GetNodeTransform(void *pModel, OursModelAnim *pAnimA, OursModelAnim *pAnimB,
                            uint32 frameA, uint32 frameB, float fraction,
                            uint32 nodeIndex, OursMatrix4 *pInstanceMatrix,
                            OursMatrix4 *pOutputMatrix)
{
    static OursModelAnimFrame *pKey1;
    static OursModelAnimFrame *pKey2;
    static float quat[4];
    OursMatrix4 local;
    OursModelAnimNode *nodeA;
    OursModelAnimNode *nodeB;
    OursMatrix4 accumulated;
    OursMatrix4 composed;

    g_iCreateTransformKeys[0] = frameA;
    g_iCreateTransformKeys[1] = frameB;
    g_CreateTransformPercent = fraction;

    nodeA = ((OursNodeAnimTable *)pAnimA)->nodes[nodeIndex];
    nodeB = ((OursNodeAnimTable *)pAnimB)->nodes[nodeIndex];

    if (nodeA->modelNode->flags & 4)
    {
        MAT_SET(accumulated,
            nodeB->nodeScale.x, 0.0f, 0.0f, nodeB->nodeTranslation.x,
            0.0f, nodeB->nodeScale.y, 0.0f, nodeB->nodeTranslation.y,
            0.0f, 0.0f, nodeB->nodeScale.z, nodeB->nodeTranslation.z,
            0.0f, 0.0f, 0.0f, 1.0f);
    }
    else
    {
        Mat_Identity(&accumulated);
    }

    while (nodeA && nodeB)
    {
        if ((nodeA->modelNode->flags & 4) && nodeA != nodeB)
        {
            pKey2 = nodeA->frames + g_iCreateTransformKeys[0];
            pKey1 = pKey2;
        }
        else
        {
            pKey1 = nodeA->frames + g_iCreateTransformKeys[0];
            pKey2 = nodeB->frames + g_iCreateTransformKeys[1];
        }

        quat_Slerp(quat, pKey1->quaternion, pKey2->quaternion, g_CreateTransformPercent);
        quat_ConvertToMatrixTransposed(quat, local.m);
        local.m[0][3] = pKey1->position[0] + (pKey2->position[0] - pKey1->position[0]) * g_CreateTransformPercent;
        local.m[1][3] = pKey1->position[1] + (pKey2->position[1] - pKey1->position[1]) * g_CreateTransformPercent;
        local.m[2][3] = pKey1->position[2] + (pKey2->position[2] - pKey1->position[2]) * g_CreateTransformPercent;

        MatMul(&composed, &local, &accumulated);
        MAT_COPY(accumulated, composed);

        nodeA = (OursModelAnimNode *)nodeA->unknown2c;
        nodeB = (OursModelAnimNode *)nodeB->unknown2c;
    }

    MatMul(pOutputMatrix, pInstanceMatrix, &accumulated);
}

// model_InterpolateDVertices (Shogo Linux ELF model_InterpolateDVertices__FP5ModelP9ModelAnimT1UlUlf; the body and
// labels below moved unchanged from the OURS unit d3d_model_blend_frame.cpp). It belongs to this -O2 -Qip unit: its
// literals sit at 0x59344/0x59348 inside this unit's pool, right after the model_GetNodeTransform packet, and its loop
// head carries the -O2 alignment pad (mov esi,esi at 0x3f2ae). Called through a plain stack entry from the model draw
// unit.
struct OursModelData;
struct OursModelVertex
{
    float position[3];                 // +0x00
    float baseU, baseV;                 // +0x0c
    signed char normalX, normalY, normalZ; // +0x14
    uint8 vertexType;                   // +0x17
    WORD remapA, remapB;                 // +0x18, +0x1a; role unresolved
};
// OURS view of the model record's vertex array (+0x98): the typed member access gives native's base+index store
// addressing; the byte-offset cast form did not.
struct OursModelVertexTable { uint8 m_Unknown00[0x98]; OursModelVertex *m_pVertices; };
typedef char OursAssert_ModelVertexSize[(sizeof(OursModelVertex) == 0x1c) ? 1 : -1];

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
    uint32 node, nPoints;
    int q14;
    int packed[3];
    uint8 *frameInfoA, *frameInfoB, *packedA, *packedB;
    WORD *vertexMap;
    OursModelVertex *dst;

    for (node = 0; node < *(uint32 *)(modelBytes + 0x8c); node++)
    {
        q14 = (int)(blend * 16384.0f);
        frameInfoA = *(uint8 **)(*(uint8 **)((uint8 *)animA + 0x14) + node * 4);
        frameInfoB = *(uint8 **)(*(uint8 **)((uint8 *)animB + 0x14) + node * 4);
        packedA = *(uint8 **)(frameInfoA + 8) + frameA * *(uint32 *)(*(uint8 **)frameInfoA + countOffset) * 3;
        nPoints = *(uint32 *)(*(uint8 **)frameInfoA + countOffset);
        vertexMap = *(WORD **)(*(uint8 **)frameInfoA + mapOffset);
        packedB = *(uint8 **)(frameInfoB + 8) + frameB * *(uint32 *)(*(uint8 **)frameInfoB + countOffset) * 3;
        while (nPoints--)
        {
            // OURS names. Compute X and Z before the first array write so ICL can convert both before the stores.
            int xFixed = (packedA[0] << 14) + (packedB[0] - packedA[0]) * q14;
            int zFixed = (packedA[2] << 14) + (packedB[2] - packedA[2]) * q14;
            packed[0] = xFixed;
            packed[2] = zFixed;
            packed[1] = (packedA[1] << 14) + (packedB[1] - packedA[1]) * q14;
            dst = &((OursModelVertexTable *)model)->m_pVertices[*vertexMap];
            dst->position[0] = (float)packed[0] * (1.0f / 16384.0f);
            dst->position[1] = (float)packed[1] * (1.0f / 16384.0f);
            dst->position[2] = (float)packed[2] * (1.0f / 16384.0f);
            packedA += 3;
            packedB += 3;
            vertexMap++;
        }
    }
}
