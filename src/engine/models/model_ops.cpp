// LT1 model operations: node transforms, the string list, animation cleanup and the command string.
// Reconstructed source, not original Monolith. The placement of the model_construct.cpp / model_ops.cpp
// boundary is ours. Parser and string-list ancestry: AVP2-Reconstructed src/model/model.cpp.
#include <string.h>
#include "bdefs.h"
#include "de_memory.h"
#include "dstream.h"
#include "server_de.h"
#include "impl_common.h"
// Jupiter model.h includes dynarray.h.
#include "Dynarray.h"
#include <stdlib.h>
#include <string.h>
#include "bdefs.h"

typedef struct Model_t Model;
struct ModelAnim_t;
void model_GetNodeTransform(Model *pModel, ModelAnim_t *pAnimA, ModelAnim_t *pAnimB,
                            DDWORD frameA, DDWORD frameB, float fraction,
                            DDWORD nodeIndex, DMatrix *pInstanceMatrix,
                            DMatrix *pOutputMatrix);

#include "model_views_lt1.h"

// ModelNode and AnimNode, as the pose functions see them.
struct ModelNodeOpsView {
    char *m_pName;
    DVector m_MinBounds, m_MaxBounds;
    BYTE ours_unknown1c[4];
    WORD *m_pDeformVerts;
    unsigned long m_nDeformVerts;
    BYTE ours_unknown28[4];
    WORD m_NodeIndex;
    BYTE m_Flags, m_Unknown2f;
    ModelNodeOpsView *m_pChildren;
    unsigned long m_nChildren;
    unsigned char HasFlag(unsigned char flag) const { return m_Flags & flag; }
};
struct NodeKeyFrame_t { float m_Translation[3]; float m_Quaternion[4]; };
struct AnimNode_t {
 ModelNodeOpsView *m_pNode; void *m_pAnim, *m_pDeformVerts;
 unsigned long m_Unknown0c; DVector m_Scale, m_Translation;
 NodeKeyFrame_t *m_pKeyFrames; AnimNode_t *m_pParent, *m_pChildren;
};
typedef char ModelLoadView_size_fc[(sizeof(ModelLoadView)==0xfc)?1:-1];
typedef char ModelLoadAnimationView_size_74[(sizeof(ModelLoadAnimationView)==0x74)?1:-1];
typedef char AnimNode_size_34[(sizeof(AnimNode_t)==0x34)?1:-1];
typedef char ModelNodeOpsView_size_38[(sizeof(ModelNodeOpsView)==0x38)?1:-1];

// Genuine name (Shogo Linux quat_ConvertToMatrixTransposed__FPfPA3_f). Body after NOLF's matrix conversion,
// storing the transpose. Server.dll 0x14e40. Keep it above quat_lt1.h: the order affects the compiler.
__inline void quat_ConvertToMatrixTransposed(float *pQuat, float mat[4][4])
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

#include "quat_lt1.h"

// Model functions of model_construct.cpp and this file.
void model_SetDefaultTCoords(Model *pModel);
void model_BuildFlatNodeList(Model *pModel);
void model_BuildDNodeList(ModelFlaggedNodeOwnerView *owner);
void model_BuildAnimNodeList(ModelNodeArrayCountView *pCountOwner, ModelNodeArrayOwnerView *pOwner);
void model_BuildAnimDNodeList(ModelAnimNodeOwnerView *model, ModelAnimNodeTableView *animation);
void model_BuildTransformList(ModelAnimArrayStorageView *p);
void model_ParseCommandString(Model *pModel);
Model *model_Load(DStream *pStream);
void model_DestroyNode(ModelCleanupView *p);
ModelAnim_t *model_FindAnim(Model *pModel, char *pName);
void model_TermAnimationRecord(ModelAnim_t *pRecord);

// The key frame pair and blend fraction of the pose being built (Shogo Linux file statics).
// Server 0x4efd8/0x4efe8; Client 0x490e90/0x490ea0.
static int g_iCreateTransformKeys[2];
static float g_CreateTransformPercent;

// Builds the matrix of each node in traversal order. Client.exe 0x37940 / Server.dll 0x14baf.
static DMatrix *model_RecurseAndCreateTransforms(
    AnimNode_t *nodeA,
    AnimNode_t *nodeB,
    DMatrix *pParentMatrix,
    DMatrix *pOutputMatrices)
{
    // Form and static names from the Shogo 2.2 debug server (debug 0x3114b) and Shogo Linux symbols.
    DMatrix localMatrix;
    static DMatrix mTemp;                               // Server 0x4f010
    static NodeKeyFrame_t *pKey1;                  // Server 0x4efe0
    static NodeKeyFrame_t *pKey2;                  // Server 0x4efc4
    static float quat[4];                               // Server 0x4f000
    static DVector scale;                               // Server 0x4efc8
    static DVector shift;                               // Server 0x4eff0
    DMatrix *pCurrentMatrix;
    unsigned int childIndex;

    pKey1 = nodeA->m_pKeyFrames + g_iCreateTransformKeys[0];
    pKey2 = nodeB->m_pKeyFrames + g_iCreateTransformKeys[1];

    quat_Slerp(quat,
               pKey1->m_Quaternion,
               pKey2->m_Quaternion,
               g_CreateTransformPercent);
    quat_ConvertToMatrixTransposed(quat, localMatrix.m);

    localMatrix.m[0][3] = pKey1->m_Translation[0] +
        (pKey2->m_Translation[0] - pKey1->m_Translation[0]) * g_CreateTransformPercent;
    localMatrix.m[1][3] = pKey1->m_Translation[1] +
        (pKey2->m_Translation[1] - pKey1->m_Translation[1]) * g_CreateTransformPercent;
    localMatrix.m[2][3] = pKey1->m_Translation[2] +
        (pKey2->m_Translation[2] - pKey1->m_Translation[2]) * g_CreateTransformPercent;

    // parent * interpolated local transform
    pCurrentMatrix = pOutputMatrices;
    MatMul(pOutputMatrices, pParentMatrix, &localMatrix);
    pOutputMatrices++;

    for (childIndex = 0;
         childIndex < nodeA->m_pNode->m_nChildren;
         childIndex++)
    {
        pOutputMatrices = model_RecurseAndCreateTransforms(
            &nodeA->m_pChildren[childIndex],
            &nodeB->m_pChildren[childIndex],
            pCurrentMatrix,
            pOutputMatrices);
    }

    // A deforming node's own scale and translation apply to its matrix only, not to its children's.
    if (nodeA->m_pNode->HasFlag(MNODE_DEFORM))
    {
        scale.x = nodeA->m_Scale.x +
            (nodeB->m_Scale.x - nodeA->m_Scale.x) * g_CreateTransformPercent;
        scale.y = nodeA->m_Scale.y +
            (nodeB->m_Scale.y - nodeA->m_Scale.y) * g_CreateTransformPercent;
        scale.z = nodeA->m_Scale.z +
            (nodeB->m_Scale.z - nodeA->m_Scale.z) * g_CreateTransformPercent;

        shift.x = nodeA->m_Translation.x +
            (nodeB->m_Translation.x - nodeA->m_Translation.x) * g_CreateTransformPercent;
        shift.y = nodeA->m_Translation.y +
            (nodeB->m_Translation.y - nodeA->m_Translation.y) * g_CreateTransformPercent;
        shift.z = nodeA->m_Translation.z +
            (nodeB->m_Translation.z - nodeA->m_Translation.z) * g_CreateTransformPercent;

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

// Poses the whole model between two key frames; pModel is not used. Client.exe 0x37870.
DMatrix *model_CreateTransforms(Model *pModel, ModelAnim_t *pAnimA, ModelAnim_t *pAnimB,
                              unsigned long frameA, unsigned long frameB,
                              float fraction, DMatrix *pOutputMatrices)
{
    DMatrix identity;
    Mat_Identity(&identity);

    g_iCreateTransformKeys[0] = frameA;
    g_iCreateTransformKeys[1] = frameB;
    g_CreateTransformPercent = fraction;

    return model_RecurseAndCreateTransforms(
        (AnimNode_t *)((ModelLoadAnimationView *)pAnimA)->m_RootNode,
        (AnimNode_t *)((ModelLoadAnimationView *)pAnimB)->m_RootNode,
        &identity, pOutputMatrices);
}

typedef ModelAnim_t ModelAnim;
// The transform of one node, built by walking up its parents. Client.exe 0x382f0 / Server.dll 0x14f57.
#include <string.h>
#include "bdefs.h"
#include "server_de.h"
#include "matrix_ops.h"
#include "quat_lt1.h"

struct NodeTransformFrame
{
    float m_Translation[3];
    float m_Quaternion[4];
};

struct NodeTransformAnimNode
{
    void *m_pNode;
    void *m_pAnim, *m_pDeformVerts;
    unsigned long m_Unknown0c;
    DVector m_Scale, m_Translation;                  // OURS: as in AnimNode_t.
    NodeTransformFrame *m_pKeyFrames;
    NodeTransformAnimNode *m_pParent;
    unsigned char m_pChildren[4];
};

struct NodeTransformAnimTable
{
    unsigned char m_Unknown00[0x3c];
    NodeTransformAnimNode **m_pNodes;
    // Jupiter TransformMaker indexes the current and previous animations with GetAnimNode.
    NodeTransformAnimNode *GetAnimNode(unsigned long i) const { return m_pNodes[i]; }
};

struct NodeTransformModelNode
{
    unsigned char m_Unknown00[0x2e];
    unsigned char m_Flags;
};


// pModel is not used.
void model_GetNodeTransform(Model *pModel, ModelAnim *pAnimA, ModelAnim *pAnimB,
                            DDWORD frameA, DDWORD frameB, float fraction,
                            DDWORD nodeIndex, DMatrix *pInstanceMatrix,
                            DMatrix *pOutputMatrix)
{
    // Form from the Shogo 2.2 debug server (debug 0x31556); static names from Shogo Linux.
    static NodeTransformFrame *pKey1;
    static NodeTransformFrame *pKey2;
    static float quat[4];
    DMatrix local;
    NodeTransformModelNode *pModelNode;
    NodeTransformAnimNode *nodeA;
    NodeTransformAnimNode *nodeB;
    DMatrix accumulated;
    DMatrix composed;

    g_iCreateTransformKeys[0] = frameA;
    g_iCreateTransformKeys[1] = frameB;
    g_CreateTransformPercent = fraction;

    nodeA = ((NodeTransformAnimTable *)pAnimA)->GetAnimNode(nodeIndex);
    nodeB = ((NodeTransformAnimTable *)pAnimB)->GetAnimNode(nodeIndex);

    pModelNode = (NodeTransformModelNode *)nodeA->m_pNode;
    if (pModelNode->m_Flags & MNODE_DEFORM)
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
        if ((((NodeTransformModelNode *)nodeA->m_pNode)->m_Flags & MNODE_DEFORM) && nodeA != nodeB)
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
        local.m[0][3] = pKey1->m_Translation[0] +
            (pKey2->m_Translation[0] - pKey1->m_Translation[0]) * g_CreateTransformPercent;
        local.m[1][3] = pKey1->m_Translation[1] +
            (pKey2->m_Translation[1] - pKey1->m_Translation[1]) * g_CreateTransformPercent;
        local.m[2][3] = pKey1->m_Translation[2] +
            (pKey2->m_Translation[2] - pKey1->m_Translation[2]) * g_CreateTransformPercent;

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
    ModelStringOwnerView *pOwner = (ModelStringOwnerView *)pModel;
    ModelString_t *pCur;
    unsigned long size, nameLen;
    ModelString_t *pNew;

    for (pCur = pOwner->m_StringList; pCur; pCur = pCur->m_pNext) {
        if (strcmp(pCur->m_String, pString) == 0)
            return pCur->m_String;
    }

    nameLen = strlen(pString) + 1;
    size = sizeof(ModelString_t) - 1 + nameLen;
    pNew = (ModelString_t *)dalloc(size);
    pOwner->m_AnimationMemory += size;
    pNew->m_pNext = pOwner->m_StringList;
    pOwner->m_StringList = pNew;
    strcpy(pNew->m_String, pString);
    return pNew->m_String;
}

// Finds an animation by name, ignoring case (Shogo has a third argument here).
ModelAnim_t *model_FindAnim(Model *pModel, char *pName)
{
    ModelAnimArrayView *pModelView = (ModelAnimArrayView *)pModel;
    unsigned long i;

    for (i = 0; i < pModelView->m_nAnims; ++i) {
        if (stricmp(pModelView->m_Anims[i].m_pName, pName) == 0)
            return (ModelAnim_t *)&pModelView->m_Anims[i];
    }
    return 0;
}

// Frees what an animation owns (Shogo: ModelAnim::Term; this name is ours).
void model_TermAnimationRecord(ModelAnim_t *pRecord)
{
    ModelAnimRecordView *pView = (ModelAnimRecordView *)pRecord;
    if (pView->m_KeyFrames) {
        dfree(pView->m_KeyFrames);
        pView->m_KeyFrames = 0;
    }
    if (pView->m_pDNodes) {
        dfree(pView->m_pDNodes);
        pView->m_pDNodes = 0;
    }
    if (pView->m_pNodes) {
        dfree(pView->m_pNodes);
        pView->m_pNodes = 0;
    }
    model_DestroyAnimNode((ModelNodeStorageView *)pView->m_RootNode);
}

// Reads the LOD and indexed-drawing settings from the model's command string. LT1 knows only these five
// commands. The last command is processed even when cp_Parse returns false.
// Keep the local declaration order: the code depends on it.
void model_ParseCommandString(Model *pModel)
{
    char *commandPos;
    int nArgs;
    char *args[30];
    char argBuffer[0x960];
    ModelCommandView *pView;
    BOOL moreCommands;

    if (!pModel)
        return;
    pView = (ModelCommandView *)pModel;
    if (!pView->m_CommandString)
        return;

    commandPos = pView->m_CommandString;
    do {
        moreCommands = cp_Parse(commandPos, &commandPos,
                                argBuffer, args, &nArgs);
        if (nArgs == 2) {
            if (stricmp("LODSTARTDIST", args[0]) == 0)
                pView->m_LODStartDistance = (float)atof(args[1]);
            else if (stricmp("LODINCREMENT", args[0]) == 0)
                pView->m_LODIncrement = (float)atof(args[1]);
            else if (stricmp("LODMAXDIST", args[0]) == 0)
                pView->m_LODMaxDistance = (float)atof(args[1]);
            else if (stricmp("MIPMAPDISTADD", args[0]) == 0)
                pView->m_MipmapDistanceAdd = (float)atof(args[1]);
            else if (stricmp("DrawIndexedDist", args[0]) == 0)
                pView->m_DrawIndexedDistance = (float)atof(args[1]);
        }
    } while (moreCommands);
}
