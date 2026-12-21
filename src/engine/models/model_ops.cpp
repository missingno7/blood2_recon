// Evidence: read-only B2.1 model bodies, Shogo symbols and measured offsets.
// Section-scan ancestry: AVP2-Reconstructed src/model/model_load.cpp (pinned in provenance.json).
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// OURS: proposed model_construct.cpp / model_ops.cpp boundary at model_MakeTransforms.
// Server InternalLoad and Construct share constants 0x4257c and 0x42580.
// Client GenerateGeometry compares against zero at RVA 0x7faec. Both transform
// bodies compare against a distinct zero at 0x7fb0c. Header scope, file names and
// includes remain uncertain. Reconstructed names and comments are OURS.
#include <string.h>
#include "bdefs.h"
#include "de_memory.h"
#include "dstream.h"
#include "server_de.h"
#include "impl_common.h"
// OURS: model declaration context inferred from Jupiter runtime model.h (dynarray.h).
#include "Dynarray.h"
// Complete LT1 model string/animation-record/command closure; recovered ordinary source.
// Client.exe 2.1 model helper cluster: 0x38950 (172), 0x38a00 (101),
// 0x38a70 (88), 0x38ad0 (331). The 0x38950 and 0x38ad0 names are supported
// by Shogo symbols; the two animation-record helper names below are OURS.
// AVP2-Reconstructed src/model/model.cpp is the parser/string-list ancestry.
// Its C++ class layouts and extra parser commands are not copied: these are
// LT1 function-local offset views taken from the Client.exe instructions.
#include <stdlib.h>
#include <string.h>
#include "bdefs.h"

struct Model_t;
typedef struct Model_t Model;
struct ModelAnim_t;
// OURS: common declaration per impl_common.cpp.
void model_GetNodeTransform(Model *pModel, ModelAnim_t *pAnimA, ModelAnim_t *pAnimB,
                            DDWORD frameA, DDWORD frameB, float fraction,
                            DDWORD nodeIndex, DMatrix *pInstanceMatrix,
                            DMatrix *pOutputMatrix);

#include "model_views_lt1.h"

// OURS complete shapes used by native transform accesses; other fields remain opaque.
struct ours_ModelNode38 {
 char ours_unknown00[0x2e]; unsigned char m_Flags, ours_unknown2f;
 ours_ModelNode38 *m_pChildren; unsigned long m_ChildCount;
 // OURS: inferred inline flag test over the observed byte at +0x2e.
 unsigned char ours_HasFlag(unsigned char flag) const { return m_Flags & flag; }
};
struct ours_AnimKeyFrame1c { float m_Translation[3]; float m_Quaternion[4]; };
struct ours_AnimNode34 {
 ours_ModelNode38 *m_pModelNode; void *m_pAnimation, *ours_vertexData08;
 unsigned long ours_unknown0c; DVector m_Scale, m_Translation;
 ours_AnimKeyFrame1c *m_pKeyFrames; ours_AnimNode34 *m_pParent, *m_pChildren;
};
typedef char ModelLoadView_size_fc[(sizeof(ModelLoadView)==0xfc)?1:-1];
typedef char ModelLoadAnimationView_size_74[(sizeof(ModelLoadAnimationView)==0x74)?1:-1];
typedef char ours_AnimNode34_size_34[(sizeof(ours_AnimNode34)==0x34)?1:-1];
typedef char ours_ModelNode38_size_38[(sizeof(ours_ModelNode38)==0x38)?1:-1];

// OURS: group the sibling-attested inline helper before the quaternion header.
// Exact original declaration placement is unknown; keep the current declaration order for historical compiler output.
// Genuine Shogo Linux ELF symbol quat_ConvertToMatrixTransposed__FPfPA3_f
// (float *, float [4][4]) supplies this routine. Native Server 0x14e40 stores the
// transposed matrix column by column (xy-wz -> m[1][0], xy+wz -> m[0][1]); its
// model-code callers keep the quaternion in a non-class static (no init guard in
// Server 0x14f57). Body: NOLF-derived algorithm with transposed stores. The
// non-transposed float-array helper Server 0x8532 keeps its own binding.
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

// OURS: inferred model API visible to the operations unit, from the externally
// linked definitions of model_construct.cpp and this file. The original model
// header boundary is unknown. Declarations already in model_views_lt1.h omitted.
void model_FinishGeometry(Model *pModel);
void model_BuildAllNodeArray(Model *pModel);
void model_BuildFlaggedNodeArray(ModelFlaggedNodeOwnerView *owner);
void model_BuildNodePointerArray(ModelNodeArrayCountView *pCountOwner, ModelNodeArrayOwnerView *pOwner);
void model_BuildAnimNodeTable(ModelAnimNodeOwnerView *model, ModelAnimNodeTableView *animation);
void model_ResizeAnimArrayStorage(ModelAnimArrayStorageView *p);
void model_ParseCommandString(Model *pModel);
Model *model_Load(DStream *pStream);
void model_ReleaseNestedStorage(ModelCleanupView *p);
ModelAnim_t *model_FindAnim(Model *pModel, char *pName);
void model_TermAnimationRecord(ModelAnim_t *pRecord);

// OURS: inferred placement after the model layouts. Jupiter model_ops.cpp
// declares the transform state after its includes. Shogo Linux has both file
// statics (b: g_iCreateTransformKeys 8 bytes, g_CreateTransformPercent 4 bytes).
// Blood II binds the keys at Server 0x4efd8/0x4efdc (Client 0x490e90/0x490e94) and the percent at Server 0x4efe8 (Client 0x490ea0).
static int g_iCreateTransformKeys[2];
static float g_CreateTransformPercent;

// OURS: native recursive callee spelling uncertain.
// Reconstructed implementation for Client.exe 0x37940 / Server.dll 0x14baf.
// Provenance: BINARY_DECOMPILED, guided by the pinned AVP2 transformmaker sibling.
// All `ours_` type, function, global, and member spellings below are invented labels.
// This fragment expects DVector.h, matrix_ops.h, and quat_lt1.h from the existing tree.

// The common model-layout header supplies these reconstructed views. Its
// invented views must keep these measured offsets (unclassified slots stay pad):
//   ours_AnimKeyFrame1c: translation +0x00 (3 floats), quaternion +0x0c (4 floats), stride 0x1c.
//   ours_AnimNode34: ModelNode* +0, DVector scale +0x10, DVector translation +0x1c,
//       keyframe pointer +0x28, parent pointer +0x2c, child-array pointer +0x30, stride 0x34.
//   ours_ModelNode38: flags +0x2e, child pointer +0x30, child count +0x34, stride 0x38.
// These `ours_` spellings and declarations are not asserted original class names.


static DMatrix *ours_InterpolateAnimNodesRecursive(
    ours_AnimNode34 *nodeA,
    ours_AnimNode34 *nodeB,
    DMatrix *pParentMatrix,
    DMatrix *pOutputMatrices)
{
    // Statement form follows the Shogo 2.2 debug server body (debug 0x3114b):
    // static key pointers, static rotation and matrix scratch, one local DMatrix,
    // the saved output matrix pointer, and MAT_SET / MAT_COPY (released
    // basetypes_de.h macros). quat is a plain float[4]: the debug body passes the array
    // address to quat_Slerp, and native has exactly two init guards (scale, shift).
    // Static-local names and order from the unstripped Shogo Linux server
    // (model_RecurseAndCreateTransforms: mTemp, pKey1, pKey2, quat, scale, shift).
    DMatrix localMatrix;
    static DMatrix mTemp;                               // Server 0x4f010
    static ours_AnimKeyFrame1c *pKey1;                  // Server 0x4efe0
    static ours_AnimKeyFrame1c *pKey2;                  // Server 0x4efc4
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

    // parent * local into this node's output slot, then advance past it.
    pCurrentMatrix = pOutputMatrices;
    MatMul(pOutputMatrices, pParentMatrix, &localMatrix);
    pOutputMatrices++;

    for (childIndex = 0;
         childIndex < nodeA->m_pModelNode->m_ChildCount;
         childIndex++)
    {
        pOutputMatrices = ours_InterpolateAnimNodesRecursive(
            &nodeA->m_pChildren[childIndex],
            &nodeB->m_pChildren[childIndex],
            pCurrentMatrix,
            pOutputMatrices);
    }

    // Post-order: node flag value 4 composes the interpolated AnimNode +0x10
    // scale and +0x1c translation onto this node's output matrix.
    if (nodeA->m_pModelNode->ours_HasFlag(4))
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

// OURS: ordinary-source rendering of the seven-argument wrapper at Client.exe
// 0x37870. Its first Model pointer is not read by the observed body. The two
// animation-record pointers, frame values, fraction and matrix destination are
// passed through as observed; +0x40 is a function-local offset, not a class
// declaration claim.
DMatrix *model_MakeTransforms(Model *pModel, void *pAnimA, void *pAnimB,
                              unsigned long frameA, unsigned long frameB,
                              float fraction, DMatrix *pOutputMatrices)
{
    DMatrix identity;
    Mat_Identity(&identity);

    g_iCreateTransformKeys[0] = frameA;
    g_iCreateTransformKeys[1] = frameB;
    g_CreateTransformPercent = fraction;

    return ours_InterpolateAnimNodesRecursive(
        (ours_AnimNode34 *)((unsigned char *)pAnimA + 0x40),
        (ours_AnimNode34 *)((unsigned char *)pAnimB + 0x40),
        &identity, pOutputMatrices);
}

typedef ModelAnim_t ModelAnim;
// BINARY_GUIDED ordinary-source reconstruction of Client.exe 0x382f0 / Server.dll
// 0x14f57. All record/field/helper names introduced here are OURS. The body is
// reconstructed from the static disassemblies. The local view and accessor are inferred.
#include <string.h>
#include "bdefs.h"
#include "server_de.h"
#include "matrix_ops.h"
#include "quat_lt1.h"

struct OursNodeTransformFrame1c
{
    float m_Position[3];
    float m_Quaternion[4];
};

struct OursNodeTransformAnimNode34
{
    void *m_pModelNode;
    unsigned char ours_unknown04[0x0c];
    DVector m_Scale, m_Translation;                  // OURS: as in ours_AnimNode34.
    OursNodeTransformFrame1c *m_pKeyFrames;
    OursNodeTransformAnimNode34 *m_pParent;
    unsigned char ours_unknown30[4];
};

struct OursNodeTransformAnimTableView
{
    unsigned char ours_unknown00[0x3c];
    OursNodeTransformAnimNode34 **ours_nodes3c;
    // OURS: accessor form inferred. The LT1 table is indexed at +0x3c.
    OursNodeTransformAnimNode34 *ours_GetNode(unsigned long i) const { return ours_nodes3c[i]; }
};

struct OursNodeTransformModelNodeView
{
    unsigned char ours_unknown00[0x2e];
    unsigned char m_Flags;
};


// The original Shogo-supported declaration is void with these nine arguments.
// pModel is not read in either B2.1 image body.
void model_GetNodeTransform(Model *pModel, ModelAnim *pAnimA, ModelAnim *pAnimB,
                            DDWORD frameA, DDWORD frameB, float fraction,
                            DDWORD nodeIndex, DMatrix *pInstanceMatrix,
                            DMatrix *pOutputMatrix)
{
    // Statement form follows the Shogo 2.2 debug server body (debug 0x31556).
    // Static-local names from the unstripped Shogo Linux server (pKey1, pKey2, quat).
    static OursNodeTransformFrame1c *pKey1;
    static OursNodeTransformFrame1c *pKey2;
    static float quat[4];
    DMatrix local;
    OursNodeTransformModelNodeView *ours_modelNode;
    OursNodeTransformAnimNode34 *nodeA;
    OursNodeTransformAnimNode34 *nodeB;
    DMatrix accumulated;
    DMatrix composed;

    g_iCreateTransformKeys[0] = frameA;
    g_iCreateTransformKeys[1] = frameB;
    g_CreateTransformPercent = fraction;

    nodeA = ((OursNodeTransformAnimTableView *)pAnimA)->ours_GetNode(nodeIndex);
    nodeB = ((OursNodeTransformAnimTableView *)pAnimB)->ours_GetNode(nodeIndex);

    ours_modelNode = (OursNodeTransformModelNodeView *)nodeA->m_pModelNode;
    if (ours_modelNode->m_Flags & 4)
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
        if ((((OursNodeTransformModelNodeView *)nodeA->m_pModelNode)->m_Flags & 4) && nodeA != nodeB)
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
        local.m[0][3] = pKey1->m_Position[0] +
            (pKey2->m_Position[0] - pKey1->m_Position[0]) * g_CreateTransformPercent;
        local.m[1][3] = pKey1->m_Position[1] +
            (pKey2->m_Position[1] - pKey1->m_Position[1]) * g_CreateTransformPercent;
        local.m[2][3] = pKey1->m_Position[2] +
            (pKey2->m_Position[2] - pKey1->m_Position[2]) * g_CreateTransformPercent;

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
    ModelStringNodeView *pCur;
    unsigned long size, nameLen;
    ModelStringNodeView *pNew;

    for (pCur = pOwner->ours_stringListd4; pCur; pCur = pCur->ours_next) {
        if (strcmp(pCur->ours_string, pString) == 0)
            return pCur->ours_string;
    }

    nameLen = strlen(pString) + 1; // separate statement: native adds 1, then 7 (no constant folding)
    size = sizeof(ModelStringNodeView) - 1 + nameLen;
    pNew = (ModelStringNodeView *)dalloc(size);
    pOwner->ours_allocation14 += size;
    pNew->ours_next = pOwner->ours_stringListd4;
    pOwner->ours_stringListd4 = pNew;
    strcpy(pNew->ours_string, pString);
    return pNew->ours_string;
}

// Shogo Linux name model_FindAnim (three arguments there, two in 2.1; impl_common.cpp calls it). It searches
// the ModelAnim record array by its first string pointer, using the target's case-insensitive comparator.
ModelAnim_t *model_FindAnim(Model *pModel, char *pName)
{
    ModelAnimArrayView *pModelView = (ModelAnimArrayView *)pModel;
    unsigned long i;

    for (i = 0; i < pModelView->m_AnimationCount; ++i) {
        if (stricmp(pModelView->m_pAnimations[i].m_pName, pName) == 0)
            return (ModelAnim_t *)&pModelView->m_pAnimations[i];
    }
    return 0;
}

// OURS: inferred helper name. Native order is free +0x34, +0x14, +0x3c,
// then release nested node-tree storage at ModelAnim record+0x40.
void model_TermAnimationRecord(ModelAnim_t *pRecord)
{
    ModelAnimRecordView *pView = (ModelAnimRecordView *)pRecord;
    if (pView->ours_allocation34) {
        dfree(pView->ours_allocation34);
        pView->ours_allocation34 = 0;
    }
    if (pView->ours_allocation14) {
        dfree(pView->ours_allocation14);
        pView->ours_allocation14 = 0;
    }
    if (pView->ours_allocation3c) {
        dfree(pView->ours_allocation3c);
        pView->ours_allocation3c = 0;
    }
    model_ReleaseNodeTreeStorage((ModelNodeStorageView *)pView->ours_nodeTree40);
}

// Shogo name: model_ParseCommandString(Model *). The LT1 target recognizes
// only these five two-argument float properties; AVP2-only command cases are
// intentionally absent. cp_Parse returns true when a semicolon leaves more
// command text, but the final parsed command is still processed on false.
// Keep the parser locals in this declaration order for historical compiler output.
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
    if (!pView->m_pCommandString)
        return;

    commandPos = pView->m_pCommandString;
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
