// Interpolates model node matrices and deforming vertices between key frames.
// Shogo's renderers contain every function of the engine's model_ops.cpp, so the original renderers compiled
// that file. Its code for these functions gives the same machine code here. This part and d3d_model_quat.cpp
// stay separate because the constants of the complete file also belong to functions that no Blood II program has.
// Retail d3d.ren 0x3e2d0-0x3f36c, SDK 0x33dd0-0x34d30, soft.ren 0x84e0, 0x8920, and 0x9410.
// Reconstructed source, not original Monolith source.

#include <math.h>
#include <stddef.h>
#include "r_common.h"
#include "matrix_ops.h"
#include "quat_lt1.h"
#include "r_model.h"

// Layout checks.
typedef char OursAssert_FrameSize[(sizeof(NodeKeyFrame_t) == 0x1c) ? 1 : -1];
typedef char OursAssert_NodeSize[(sizeof(AnimNode_t) == 0x34) ? 1 : -1];
typedef char OursAssert_RootOffset[(offsetof(ModelAnim, m_RootNode) == 0x40) ? 1 : -1];
typedef char OursAssert_AnimSize[(sizeof(ModelAnim) == 0x74) ? 1 : -1];
typedef char OursAssert_RootFramesOffset[
    (offsetof(ModelAnim, m_RootNode) + offsetof(AnimNode_t, m_pKeyFrames) == 0x68) ? 1 : -1];
typedef char OursAssert_RootChildrenOffset[
    (offsetof(ModelAnim, m_RootNode) + offsetof(AnimNode_t, m_pChildren) == 0x70) ? 1 : -1];

// Shogo names: the key frame pair and blend of the transform in progress (B2 0x54f20..0x54f28).
static uint32 g_iCreateTransformKeys[2];
static float g_CreateTransformPercent;

// model_CreateTransforms2 expands the converter, while the out-of-line node
// routine calls the copy in d3d_model_quat.cpp (0x3e1d0 / SDK 0x33cd0).
#include "r_model_rotation.h"

// OURS: recursive helper name. Writes parent times local matrix, then processes the children.
// Applies scale and translation only to deforming nodes. d3d.ren 2.1 RVA 0x3e2d0.
static inline DMatrix *model_RecurseAndCreateTransforms(AnimNode_t *a, AnimNode_t *b,
                                             DMatrix *parent, DMatrix *dest)
{
    static DMatrix mTemp;
    static NodeKeyFrame_t *pKey1, *pKey2;
    static float quat[4];
    static DVector scale, shift;
    DMatrix local;
    DMatrix *current;
    uint32 i;

    pKey1 = a->m_pKeyFrames + g_iCreateTransformKeys[0];
    pKey2 = b->m_pKeyFrames + g_iCreateTransformKeys[1];
    quat_Slerp(quat, pKey1->m_Quaternion, pKey2->m_Quaternion, g_CreateTransformPercent);
    quat_ConvertToMatrixTransposed(quat, local.m);
    local.m[0][3] = pKey1->m_Translation.x + (pKey2->m_Translation.x - pKey1->m_Translation.x) * g_CreateTransformPercent;
    local.m[1][3] = pKey1->m_Translation.y + (pKey2->m_Translation.y - pKey1->m_Translation.y) * g_CreateTransformPercent;
    local.m[2][3] = pKey1->m_Translation.z + (pKey2->m_Translation.z - pKey1->m_Translation.z) * g_CreateTransformPercent;

    current = dest;
    MatMul(dest, parent, &local);
    dest++;

    for (i = 0; i < a->m_pNode->m_nChildren; i++)
    {
        dest = model_RecurseAndCreateTransforms(&a->m_pChildren[i], &b->m_pChildren[i], current, dest);
    }

    if (a->m_pNode->m_Flags & MNODE_DEFORM)
    {
        VEC_LERP(scale, a->m_Scale, b->m_Scale, g_CreateTransformPercent);
        VEC_LERP(shift, a->m_Translation, b->m_Translation, g_CreateTransformPercent);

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

// Identity-parent variant. Keep it here for the SDK static layout to match.
DMatrix *model_CreateTransforms(Model *pModel, ModelAnim *pAnim1, ModelAnim *pAnim2,
                            uint32 iKey1, uint32 iKey2, float percent, DMatrix *pTransforms)
{
    DMatrix mIdentity;

    Mat_Identity(&mIdentity);
    g_iCreateTransformKeys[0] = iKey1;
    g_iCreateTransformKeys[1] = iKey2;
    g_CreateTransformPercent = percent;
    return model_RecurseAndCreateTransforms(&pAnim1->m_RootNode, &pAnim2->m_RootNode, &mIdentity, pTransforms);
}

// 0x3e710. Poses the whole model between two key frames; pModel is not read.
void model_CreateTransforms2(Model *pModel, ModelAnim *animA, ModelAnim *animB,
                         uint32 frameA, uint32 frameB, float blend,
                         DMatrix *parent, DMatrix *outputMatrices)
{
    g_iCreateTransformKeys[0] = frameA;
    g_iCreateTransformKeys[1] = frameB;
    g_CreateTransformPercent = blend;
    model_RecurseAndCreateTransforms(&animA->m_RootNode, &animB->m_RootNode, parent, outputMatrices);
}

// Computes one node's matrix by walking up to the root. The engine copy is at Server.dll 0x14f57.
void model_GetNodeTransform(Model *pModel, ModelAnim *pAnimA, ModelAnim *pAnimB,
                            uint32 frameA, uint32 frameB, float fraction,
                            uint32 nodeIndex, DMatrix *pInstanceMatrix,
                            DMatrix *pOutputMatrix)
{
    static NodeKeyFrame_t *pKey1;
    static NodeKeyFrame_t *pKey2;
    static float quat[4];
    DMatrix local;
    AnimNode_t *nodeA;
    AnimNode_t *nodeB;
    DMatrix accumulated;
    DMatrix composed;

    g_iCreateTransformKeys[0] = frameA;
    g_iCreateTransformKeys[1] = frameB;
    g_CreateTransformPercent = fraction;

    nodeA = pAnimA->m_pNodes[nodeIndex];
    nodeB = pAnimB->m_pNodes[nodeIndex];

    if (nodeA->m_pNode->m_Flags & MNODE_DEFORM)
    {
        MAT_SET(accumulated,
            nodeB->m_Scale.x, 0.0f, 0.0f, nodeB->m_Translation.x,
            0.0f, nodeB->m_Scale.y, 0.0f, nodeB->m_Translation.y,
            0.0f, 0.0f, nodeB->m_Scale.z, nodeB->m_Translation.z,
            0.0f, 0.0f, 0.0f, 1.0f);
    }
    else
    {
        Mat_Identity(&accumulated);
    }

    while (nodeA && nodeB)
    {
        if ((nodeA->m_pNode->m_Flags & MNODE_DEFORM) && nodeA != nodeB)
        {
            pKey2 = nodeA->m_pKeyFrames + g_iCreateTransformKeys[0];
            pKey1 = pKey2;
        }
        else
        {
            pKey1 = nodeA->m_pKeyFrames + g_iCreateTransformKeys[0];
            pKey2 = nodeB->m_pKeyFrames + g_iCreateTransformKeys[1];
        }

        quat_Slerp(quat, pKey1->m_Quaternion, pKey2->m_Quaternion, g_CreateTransformPercent);
        quat_ConvertToMatrixTransposed(quat, local.m);
        local.m[0][3] = pKey1->m_Translation.x + (pKey2->m_Translation.x - pKey1->m_Translation.x) * g_CreateTransformPercent;
        local.m[1][3] = pKey1->m_Translation.y + (pKey2->m_Translation.y - pKey1->m_Translation.y) * g_CreateTransformPercent;
        local.m[2][3] = pKey1->m_Translation.z + (pKey2->m_Translation.z - pKey1->m_Translation.z) * g_CreateTransformPercent;

        MatMul(&composed, &local, &accumulated);
        MAT_COPY(accumulated, composed);

        nodeA = nodeA->m_pParent;
        nodeB = nodeB->m_pParent;
    }

    MatMul(pOutputMatrix, pInstanceMatrix, &accumulated);
}


// Interpolates three bytes per deforming vertex between key frames. d3d.ren 2.1 RVA 0x3f200.
// Keep it in this unit for the constant layout to match.
void model_InterpolateDVertices(Model *model, ModelAnim *animA,
                                    ModelAnim *animB, uint32 frameA,
                                    uint32 frameB, float blend)
{
    uint32 node, nPoints;
    int q14;
    int packed[3];
    AnimNode_t *pNodeA, *pNodeB;
    uint8 *packedA, *packedB;
    WORD *vertexMap;
    ModelVert_t *dst;

    for (node = 0; node < model->m_nDNodes; node++)
    {
        q14 = (int)(blend * 16384.0f);
        pNodeA = animA->m_pDNodes[node];
        pNodeB = animB->m_pDNodes[node];
        packedA = pNodeA->m_pDeformVerts + frameA * pNodeA->m_pNode->m_nDeformVerts * 3;
        nPoints = pNodeA->m_pNode->m_nDeformVerts;
        vertexMap = pNodeA->m_pNode->m_pDeformVerts;
        packedB = pNodeB->m_pDeformVerts + frameB * pNodeB->m_pNode->m_nDeformVerts * 3;
        while (nPoints--)
        {
            // Computing x and z before the first store is needed for the match.
            int xFixed = (packedA[0] << 14) + (packedB[0] - packedA[0]) * q14;
            int zFixed = (packedA[2] << 14) + (packedB[2] - packedA[2]) * q14;
            packed[0] = xFixed;
            packed[2] = zFixed;
            packed[1] = (packedA[1] << 14) + (packedB[1] - packedA[1]) * q14;
            dst = &model->m_pVerts[*vertexMap];
            dst->m_Pos.x = (float)packed[0] * (1.0f / 16384.0f);
            dst->m_Pos.y = (float)packed[1] * (1.0f / 16384.0f);
            dst->m_Pos.z = (float)packed[2] * (1.0f / 16384.0f);
            packedA += 3;
            packedB += 3;
            vertexMap++;
        }
    }
}
