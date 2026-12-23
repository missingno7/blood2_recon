// Model node lists, transforms, string storage, animation cleanup, and command parsing.
// The Linux build of Shogo ends model_load.cpp after model_Destroy and has these functions in one file.
// Its debug build names model_ops.cpp in a later function of that file.
// Parser and string list follow AVP2-Reconstructed src/model/model.cpp. Reconstructed source, not original Monolith source.
#include <string.h>
#include <stdlib.h>
#include "bdefs.h"
#include "conparse.h"
#include "struct_bank.h"
#include "model_lt1.h"
#include "quat_lt1.h"

// Name from Shogo Linux. Matrix conversion adapted from NOLF. Server.dll 0x14e40.
// The Server.dll inline copy follows model_RecurseAndCreateTransforms.
__inline void quat_ConvertToMatrixTransposed(float *pQuat, float mat[4][4])
{
	float s, xs, ys, zs, wx, wy, wz, xx, xy, xz, yy, yz, zz;

	// Compute the matrix terms.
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

static unsigned long model_CalcNumNodes(ModelNode *node, unsigned long flagsOnly);
static void model_FillNodeList(Model *owner, ModelNode *node, unsigned long *index);
static void model_FillDNodeList(Model *owner, ModelNode *node, unsigned long *index);
static void model_FillAnimNodeList(ModelAnim *owner, AnimNode *node, unsigned long *index);
static void model_FillAnimDNodeList(ModelAnim *animation, AnimNode *node, unsigned long *index);

static DMatrix *model_RecurseAndCreateTransforms(AnimNode *nodeA, AnimNode *nodeB,
    DMatrix *pParentMatrix, DMatrix *pOutputMatrices);

// The key frame pair and blend fraction of the pose being built (Shogo Linux file statics).
// Server 0x4efd8/0x4efe8; Client 0x490e90/0x490ea0.
static int g_iCreateTransformKeys[2];
static float g_CreateTransformPercent;

void model_DestroyNode(ModelNode *p)
{
    unsigned long i;
    if (p->m_pDeformVerts) {
        dfree(p->m_pDeformVerts);
        p->m_pDeformVerts = 0;
    }
    p->m_nDeformVerts = 0;
    if (p->m_pChildren) {
        for (i = 0; i < p->NumChildren(); ++i) {
            model_DestroyNode(&p->m_pChildren[i]);
        }
        dfree(p->m_pChildren);
    }
}

void model_DestroyAnimNode(AnimNode *p)
{
    unsigned long i;
    if (p->m_pKeyFrames) {
        dfree(p->m_pKeyFrames);
        p->m_pKeyFrames = 0;
    }
    if (p->m_pDeformVerts) {
        dfree(p->m_pDeformVerts);
        p->m_pDeformVerts = 0;
    }
    if (p->m_pChildren) {
        for (i = 0; i < p->m_pNode->m_nChildren; ++i) {
            model_DestroyAnimNode(&p->m_pChildren[i]);
        }
        dfree(p->m_pChildren);
        p->m_pChildren = 0;
    }
}

// Builds the flat node list; m_nNodeDWords is the size in DWORDs of one byte per node.
void model_BuildFlatNodeList(Model *pModel)
{
    unsigned long index, size;

    if (pModel->m_FlatNodeList) {
        dfree(pModel->m_FlatNodeList);
        pModel->m_FlatNodeList = 0;
    }
    pModel->m_nNodes = model_CalcNumNodes(&pModel->m_RootNode, 0);
    size = pModel->m_nNodes * 4;
    pModel->m_FlatNodeList = (ModelNode **)dalloc(size);
    pModel->m_GeometryMemory += size;
    index = 0;
    model_FillNodeList(pModel, &pModel->m_RootNode, &index);
    pModel->m_nNodeDWords = pModel->m_nNodes >> 2;
    if (pModel->m_nNodes & 3)
        ++pModel->m_nNodeDWords;
}

static unsigned long model_CalcNumNodes(ModelNode *node, unsigned long flagsOnly)
{
    unsigned long count;
    unsigned long i;
    count = 1;
    if (flagsOnly && !node->HasFlag(MNODE_DEFORM))
        count = 0;
    for (i = 0; i < node->NumChildren(); ++i) {
        count += model_CalcNumNodes(&node->m_pChildren[i], flagsOnly);
    }
    return count;
}

// Fills the flat node list and numbers the nodes in traversal order.
static void model_FillNodeList(Model *owner, ModelNode *node, unsigned long *index)
{
    unsigned long i;
    node->m_NodeIndex = (unsigned short)*index;
    owner->m_FlatNodeList[*index] = node;
    ++*index;

    for (i = 0; i < node->NumChildren(); ++i) {
        model_FillNodeList(owner, &node->m_pChildren[i], index);
    }
}

void model_BuildDNodeList(Model *owner)
{
    unsigned long index, size;
    if (owner->m_DNodeList) {
        dfree(owner->m_DNodeList);
        owner->m_DNodeList = 0;
    }
    owner->m_nDNodes = model_CalcNumNodes(&owner->m_RootNode, 1);
    size = owner->m_nNodes << 2;
    owner->m_DNodeList = (ModelNode **)dalloc(size);
    owner->m_GeometryMemory += size;
    index = 0;
    model_FillDNodeList(owner, &owner->m_RootNode, &index);
}

static void model_FillDNodeList(Model *owner, ModelNode *node, unsigned long *index)
{
    unsigned long i;
    if (node->HasFlag(MNODE_DEFORM)) {
        owner->m_DNodeList[*index] = node;
        ++*index;
    }
    for (i = 0; i < node->NumChildren(); ++i) {
        model_FillDNodeList(owner, &node->m_pChildren[i], index);
    }
}

void model_BuildAnimNodeList(Model *pModel, ModelAnim *pAnim)
{
    unsigned long index, size;
    if (pAnim->m_pNodes) {
        dfree(pAnim->m_pNodes);
        pAnim->m_pNodes = 0;
    }
    size = pModel->m_nNodes << 2;
    pAnim->m_pNodes = (AnimNode **)dalloc(size);
    pModel->m_AnimationMemory += size;
    index = 0;
    model_FillAnimNodeList(pAnim, &pAnim->m_RootNode, &index);
}

// Fills an animation's flat node list, in the order of the model's. Server.dll 0x14a3e; Client.exe 0x37700.
static void model_FillAnimNodeList(ModelAnim *owner, AnimNode *node, unsigned long *index)
{
    unsigned long i;
    owner->m_pNodes[*index] = node;
    ++*index;
    for (i = 0; i < node->m_pNode->m_nChildren; ++i) {
        model_FillAnimNodeList(owner, &node->m_pChildren[i], index);
    }
}

void model_BuildAnimDNodeList(Model *model, ModelAnim *animation)
{
    unsigned long index, size;
    if (animation->m_pDNodes) {
        dfree(animation->m_pDNodes);
        animation->m_pDNodes = 0;
    }
    size = model->m_nDNodes << 2;
    animation->m_pDNodes = (AnimNode **)dalloc(size);
    model->m_AnimationMemory += size;
    index = 0;
    model_FillAnimDNodeList(animation, &animation->m_RootNode, &index);
}

static void model_FillAnimDNodeList(ModelAnim *animation, AnimNode *node, unsigned long *index)
{
    unsigned long i;
    if (node->m_pNode->HasFlag(MNODE_DEFORM)) {
        animation->m_pDNodes[*index] = node;
        ++*index;
    }
    for (i = 0; i < node->m_pNode->m_nChildren; ++i) {
        model_FillAnimDNodeList(animation, &node->m_pChildren[i], index);
    }
}

void model_BuildTransformList(Model *p)
{
    unsigned long size;
    if (p->m_pTransforms) {
        dfree(p->m_pTransforms);
        p->m_pTransforms = 0;
    }
    p->m_nTransforms = p->m_nNodes;
    size = p->m_nNodes << 6;
    p->m_pTransforms = (DMatrix *)dalloc(size);
    p->m_AnimationMemory += size;
}

// Poses the model between two key frames. Client.exe 0x37870 / Server.dll 0x14b68.
DMatrix *model_CreateTransforms(Model *pModel, ModelAnim *pAnimA, ModelAnim *pAnimB,
                              unsigned long frameA, unsigned long frameB,
                              float fraction, DMatrix *pOutputMatrices)
{
    DMatrix identity;
    Mat_Identity(&identity);

    g_iCreateTransformKeys[0] = frameA;
    g_iCreateTransformKeys[1] = frameB;
    g_CreateTransformPercent = fraction;

    return model_RecurseAndCreateTransforms(&pAnimA->m_RootNode, &pAnimB->m_RootNode,
                                             &identity, pOutputMatrices);
}

// Builds the matrix of each node in traversal order. Client.exe 0x37940 / Server.dll 0x14baf.
static DMatrix *model_RecurseAndCreateTransforms(
    AnimNode *nodeA,
    AnimNode *nodeB,
    DMatrix *pParentMatrix,
    DMatrix *pOutputMatrices)
{
    // Shogo Linux puts the child index first and names the statics.
    unsigned int childIndex;
    DMatrix localMatrix;
    static DMatrix mTemp;                               // Server 0x4f010
    static NodeKeyFrame_t *pKey1;                       // Server 0x4efe0
    static NodeKeyFrame_t *pKey2;                       // Server 0x4efc4
    static float quat[4];                               // Server 0x4f000
    static DVector scale;                               // Server 0x4efc8
    static DVector shift;                               // Server 0x4eff0
    DMatrix *pCurrentMatrix;

    pKey1 = nodeA->m_pKeyFrames + g_iCreateTransformKeys[0];
    pKey2 = nodeB->m_pKeyFrames + g_iCreateTransformKeys[1];

    quat_Slerp(quat, pKey1->m_Quaternion, pKey2->m_Quaternion, g_CreateTransformPercent);
    quat_ConvertToMatrixTransposed(quat, localMatrix.m);

    localMatrix.m[0][3] = pKey1->m_Translation.x +
        (pKey2->m_Translation.x - pKey1->m_Translation.x) * g_CreateTransformPercent;
    localMatrix.m[1][3] = pKey1->m_Translation.y +
        (pKey2->m_Translation.y - pKey1->m_Translation.y) * g_CreateTransformPercent;
    localMatrix.m[2][3] = pKey1->m_Translation.z +
        (pKey2->m_Translation.z - pKey1->m_Translation.z) * g_CreateTransformPercent;

    pCurrentMatrix = pOutputMatrices;
    MatMul(pOutputMatrices, pParentMatrix, &localMatrix);
    pOutputMatrices++;

    for (childIndex = 0; childIndex < nodeA->m_pNode->m_nChildren; ++childIndex) {
        pOutputMatrices = model_RecurseAndCreateTransforms(
            &nodeA->m_pChildren[childIndex],
            &nodeB->m_pChildren[childIndex],
            pCurrentMatrix,
            pOutputMatrices);
    }

    // The children inherit the pose before deformation.
    if (nodeA->m_pNode->HasFlag(MNODE_DEFORM)) {
        VEC_LERP(scale, nodeA->m_Scale, nodeB->m_Scale, g_CreateTransformPercent);
        VEC_LERP(shift, nodeA->m_Translation, nodeB->m_Translation, g_CreateTransformPercent);

        MAT_SET(localMatrix,
            scale.x, 0.0f, 0.0f, shift.x,
            0.0f, scale.y, 0.0f, shift.y,
            0.0f, 0.0f, scale.z, shift.z,
            0.0f, 0.0f, 0.0f, 1.0f);

        MAT_COPY(mTemp, *pCurrentMatrix);
        MatMul(pCurrentMatrix, &mTemp, &localMatrix);
    }

    return pOutputMatrices;
}

// The transform of one node, built by walking up its parents. Client.exe 0x382f0 / Server.dll 0x14f57.
void model_GetNodeTransform(Model *pModel, ModelAnim *pAnimA, ModelAnim *pAnimB,
                            DDWORD frameA, DDWORD frameB, float fraction,
                            DDWORD nodeIndex, DMatrix *pInstanceMatrix,
                            DMatrix *pOutputMatrix)
{
    // Locals follow Shogo debug 0x31556. Static names from Shogo Linux.
    DMatrix local;
    AnimNode *nodeA, *nodeB;
    DMatrix accumulated, composed;
    static NodeKeyFrame_t *pKey1, *pKey2;
    static float quat[4];

    g_iCreateTransformKeys[0] = frameA;
    g_iCreateTransformKeys[1] = frameB;
    g_CreateTransformPercent = fraction;

    nodeA = pAnimA->m_pNodes[nodeIndex];
    nodeB = pAnimB->m_pNodes[nodeIndex];

    if (nodeA->m_pNode->m_Flags & MNODE_DEFORM) {
        MAT_SET(accumulated,
            nodeB->m_Scale.x, 0.0f, 0.0f, nodeB->m_Translation.x,
            0.0f, nodeB->m_Scale.y, 0.0f, nodeB->m_Translation.y,
            0.0f, 0.0f, nodeB->m_Scale.z, nodeB->m_Translation.z,
            0.0f, 0.0f, 0.0f, 1.0f);
    } else {
        Mat_Identity(&accumulated);
    }

    while (nodeA && nodeB) {
        if ((nodeA->m_pNode->m_Flags & MNODE_DEFORM) && nodeA != nodeB) {
            pKey2 = nodeA->m_pKeyFrames + g_iCreateTransformKeys[0];
            pKey1 = pKey2;
        } else {
            pKey1 = nodeA->m_pKeyFrames + g_iCreateTransformKeys[0];
            pKey2 = nodeB->m_pKeyFrames + g_iCreateTransformKeys[1];
        }

        quat_Slerp(quat, pKey1->m_Quaternion, pKey2->m_Quaternion, g_CreateTransformPercent);
        quat_ConvertToMatrixTransposed(quat, local.m);
        local.m[0][3] = pKey1->m_Translation.x +
            (pKey2->m_Translation.x - pKey1->m_Translation.x) * g_CreateTransformPercent;
        local.m[1][3] = pKey1->m_Translation.y +
            (pKey2->m_Translation.y - pKey1->m_Translation.y) * g_CreateTransformPercent;
        local.m[2][3] = pKey1->m_Translation.z +
            (pKey2->m_Translation.z - pKey1->m_Translation.z) * g_CreateTransformPercent;

        MatMul(&composed, &local, &accumulated);
        MAT_COPY(accumulated, composed);
        nodeA = nodeA->m_pParent;
        nodeB = nodeB->m_pParent;
    }

    MatMul(pOutputMatrix, pInstanceMatrix, &accumulated);
}

// Shogo name: model_AddToStringList(Model *, char *).
char *model_AddToStringList(Model *pModel, char *pString)
{
    ModelString *pCur;
    unsigned long size, nameLen;
    ModelString *pNew;

    pCur = pModel->m_StringList;
    while (pCur) {
        if (strcmp(pCur->m_String, pString) == 0)
            return pCur->m_String;
        pCur = pCur->m_pNext;
    }

    nameLen = strlen(pString) + 1;
    size = sizeof(ModelString) - 1 + nameLen;
    pNew = (ModelString *)dalloc(size);
    pModel->m_AnimationMemory += size;
    pNew->m_pNext = pModel->m_StringList;
    pModel->m_StringList = pNew;
    strcpy(pNew->m_String, pString);
    return pNew->m_String;
}

// Finds an animation by name, ignoring case (Shogo has a third argument here).
ModelAnim *model_FindAnim(Model *pModel, char *pName)
{
    unsigned long i;

    for (i = 0; i < pModel->m_nAnims; ++i) {
        if (stricmp(pModel->m_Anims[i].m_pName, pName) == 0)
            return &pModel->m_Anims[i];
    }
    return 0;
}

// Frees the animation data. Shogo ModelAnim::Term. Name OURS.
void model_TermAnimationRecord(ModelAnim *pRecord)
{
    if (pRecord->m_KeyFrames) {
        dfree(pRecord->m_KeyFrames);
        pRecord->m_KeyFrames = 0;
    }
    if (pRecord->m_pDNodes) {
        dfree(pRecord->m_pDNodes);
        pRecord->m_pDNodes = 0;
    }
    if (pRecord->m_pNodes) {
        dfree(pRecord->m_pNodes);
        pRecord->m_pNodes = 0;
    }
    model_DestroyAnimNode(&pRecord->m_RootNode);
}

// Reads five LOD and drawing commands. The last command is used even when cp_Parse returns false.
// Keep the local declaration order for the function to match.
void model_ParseCommandString(Model *pModel)
{
    char *commandPos;
    int nArgs;
    char *args[PARSE_MAXARGS];
    char argBuffer[PARSE_MAXARGS * PARSE_MAXARGLEN];
    BOOL moreCommands;

    if (!pModel || !pModel->m_CommandString)
        return;

    commandPos = pModel->m_CommandString;
    do {
        moreCommands = cp_Parse(commandPos, &commandPos,
                                argBuffer, args, &nArgs);
        if (nArgs == 2) {
            if (stricmp("LODSTARTDIST", args[0]) == 0)
                pModel->m_LODStartDistance = (float)atof(args[1]);
            else if (stricmp("LODINCREMENT", args[0]) == 0)
                pModel->m_LODIncrement = (float)atof(args[1]);
            else if (stricmp("LODMAXDIST", args[0]) == 0)
                pModel->m_LODMaxDistance = (float)atof(args[1]);
            else if (stricmp("MIPMAPDISTADD", args[0]) == 0)
                pModel->m_MipmapDistanceAdd = (float)atof(args[1]);
            else if (stricmp("DrawIndexedDist", args[0]) == 0)
                pModel->m_DrawIndexedDistance = (float)atof(args[1]);
        }
    } while (moreCommands);
}
