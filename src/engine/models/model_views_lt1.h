// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// OURS: shared views for model_construct.cpp and model_ops.cpp from the LT1
// model reconstruction. Model_t and ModelAnim_t are declared by the includer.
// Reconstructed names, file boundary and include order are hypotheses.
#ifndef MODEL_VIEWS_LT1_H
#define MODEL_VIEWS_LT1_H

struct ModelNodeStorageView;

extern void model_DestroyAnimNode(ModelNodeStorageView *);
extern BOOL cp_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer,
                     char **argPointers, int *nArgs);

#include "matrix_ops.h"
#include <math.h>

struct ModelAnimKeyFrameView;
struct ModelLoadAnimationView {
    char *m_pName;
    unsigned long m_AnimLength;
    DVector m_vDims;
    void *m_pDNodes;
    DVector m_MinBounds, m_MaxBounds;
    float m_Radius;
    ModelAnimKeyFrameView *m_KeyFrames;
    unsigned long m_nKeyFrames;
    void *m_pNodes;
    char m_RootNode[0x34];
};
struct ModelLoadView {
    void *m_pLinkNext, *m_pLinkPrev;    // DLink m_Link
    void *m_pLinkData;
    char *m_pFilename;
    unsigned long m_GeometryMemory, m_AnimationMemory;
    DVector m_MinBounds, m_MaxBounds;
    float m_Radius;
    Nexus m_Nexus; // +0x34: released basetypes_de.h Nexus (leech head + user data)
    unsigned long m_FileID, m_Flags;
    char m_RootNode[0x38];
    void *m_FlatNodeList;
    unsigned long m_nNodes;
    void *m_DNodeList;
    unsigned long m_nDNodes, m_nNodeDWords;
    unsigned long m_nVerts;
    char *m_pVerts;
    unsigned long m_nBaseVerts, m_nTris;
    unsigned short *m_pTris;
    void *m_pTriUVs, *m_pSkinCoords;
    unsigned long m_nLODs;
    float m_LODStartDistance, m_LODIncrement, m_LODMaxDistance, m_MipmapDistanceAdd;
    void *m_pLODVertStarts, *m_pTransforms;
    unsigned long m_nTransforms;
    char *m_CommandString;
    void *m_StringList;
    float m_DrawIndexedDistance;
    unsigned long *m_pStripLengths;
    unsigned long m_nStrips;
    unsigned short *m_pStripIndices;
    unsigned long m_nStripIndices;
    void **m_pStripTris;
    unsigned long m_nStripTris;
    ModelLoadAnimationView *m_Anims;
    unsigned long m_nAnims;
};

// Reconstructed model memory accounting globals; native defining TU remains uncertain.
extern unsigned long g_ModelGeometryMemory, g_ModelAnimationMemory;

// The LT1 model records as the model loader and its users read them. Each view declares only the fields its
// functions touch; one field has one name in every view. Names are from Shogo symbols, Jupiter and AVP2
// where those agree with the code, else ours. One merged declaration of each record changes the compiled
// code (VC5 counts declarations), so the views stay.
// Sizes: Model 0xfc, ModelAnim 0x74, AnimNode 0x34, ModelNode 0x38, AnimKeyFrame 0x2c, ModelVert 0x1c.
#include <string.h>
#include "bdefs.h"
#include "dstream.h"

struct Model_t;
typedef struct Model_t Model;

extern char *model_AddToStringList(Model *pModel, char *pString); // Shogo symbol.

#define MNODE_DEFORM 4 // OURS name: the node has deforming vertices and its own scale/translation

// A model vertex. The last two words are the vertices an added LOD vertex replaces.
struct ModelVert_t
{
    float m_Pos[3]; // +0x00
    float m_U;                  // +0x0c
    float m_V;                  // +0x10
    signed char m_Normal[3];        // +0x14..+0x16
    BYTE m_iNode;                   // +0x17; selects the node matrix.
    WORD m_iReplaced0;              // +0x18
    WORD m_iReplaced1;              // +0x1a
};

// A triangle: three vertex indices; m_iNode is copied from the first vertex.
struct ModelTri
{
    WORD m_Indices[3];
    BYTE m_Unknown06[3];
    BYTE m_iNode;
};

// Model, as model_LoadGeometry and model_SetDefaultTCoords see it.
struct ModelGeometryView
{
    BYTE ours_pad00[0x10];
    unsigned long m_GeometryMemory;      // +0x10; native helper adds selected allocations.
    BYTE ours_pad14[0x7c];
    unsigned long m_nNodeDWords;     // +0x90; outside 0x36960's later logic.
    unsigned long m_nVerts;         // +0x94; drives ModelVertex allocation and reads.
    ModelVert_t *m_pVerts;      // +0x98; 0x1c-byte records.
    unsigned long m_nBaseVerts;   // +0x9c; read here, not otherwise consumed by 0x36960.
    unsigned long m_nTris;       // +0xa0; count read before face/UV arrays.
    ModelTri *m_pTris;           // +0xa4; 10 bytes per count entry.
    float *m_pTriUVs;                   // +0xa8; 6 floats (24 bytes) per count entry.
    BYTE ours_padac[0x04];
    unsigned long m_nLODs;    // +0xb0; count for +0xc4 WORD table.
    BYTE ours_padb4[0x10];
    WORD *m_pLODVertStarts;           // +0xc4; allocation size is count*2 + 2.
};

// ModelNode: a node of the skeleton, with its deforming vertices and children.
struct ModelNode
{
    char *m_pName;                       // +0x00; interned by model_AddToStringList.
    DVector m_MinBounds, m_MaxBounds;    // +0x04, +0x10
    BYTE ours_unknown1c[4];              // +0x1c..+0x1f; untouched by 0x36c30.
    WORD *m_pDeformVerts;              // +0x20; count*2 bytes, stream-loaded.
    unsigned long m_nDeformVerts;      // +0x24; read as a 32-bit count.
    BYTE ours_unknown28[4];              // +0x28..+0x2b; untouched by 0x36c30.
    WORD m_NodeIndex;                    // +0x2c; Jupiter FillNodeList stores this traversal index.
    BYTE m_Flags;                        // +0x2e; flag byte used by node helpers.
    BYTE m_Unknown2f;                  // +0x2f; untouched by 0x36c30.
    ModelNode *m_pChildren;        // +0x30; array stride 0x38.
    unsigned long m_nChildren;          // +0x34; read as a 32-bit count.
};

// Model, as model_LoadNode sees it.
struct ModelNodeOwnerView
{
    BYTE ours_pad00[0x10];
    unsigned long m_GeometryMemory;
};

// Model, as model_GetSkinCoordinates sees it.
struct ModelGeometryTablesView {
    char ours_pad00[0x98];
    unsigned char *m_pVerts;
    unsigned long m_nBaseVerts;
    unsigned long m_nTris;
    unsigned short *m_pTris;
    unsigned char *m_pTriUVs;
    unsigned char *m_pSkinCoords;
    char ours_padb0[0x18];
    float *m_pTransforms;
    char ours_padcc[0x28];
    unsigned char *m_Anims;
};

// AnimKeyFrame, as model_GetSkinCoordinates sees it.
struct ModelKeyBoundsView {
    unsigned long m_Time;
    DVector m_MinBounds, m_MaxBounds;
    char m_Unknown1c[0x10];
};
typedef char ModelKeyBoundsViewSize[(sizeof(ModelKeyBoundsView)==0x2c)?1:-1];

// Animation loading and cleanup.
#include <math.h>
#include <string.h>
#include "bdefs.h"
#include "dstream.h"

struct AnimTracker_t;
struct ModelAnimKeyFrameView;

extern void model_TermAnimationRecord(ModelAnim_t *);
struct ModelCleanupView;
extern void model_DestroyNode(ModelCleanupView *);
extern unsigned long g_ModelGeometryMemory;
extern unsigned long g_ModelAnimationMemory;

// AnimKeyFrame, as the loader sees it.
typedef void (*AnimKeyCallbackFn)(AnimTracker_t *, ModelAnimKeyFrameView *);
struct ModelAnimKeyFrameView {
    unsigned long m_Time;
    DVector m_MinBounds, m_MaxBounds;
    char *m_pString;
    unsigned char m_KeyType;
    unsigned char m_Unknown21[3];
    AnimKeyCallbackFn m_Callback;
    void *m_pUser;
};
typedef char AnimKeyFrame_must_be_2c[(sizeof(ModelAnimKeyFrameView) == 0x2c) ? 1 : -1];

// ModelNode, as the animation loader sees it.
struct ModelNodeAnimationView {
    char *m_pName;
    DVector m_MinBounds, m_MaxBounds;
    BYTE ours_unknown1c[4];
    void *m_pDeformVerts;
    unsigned long m_nDeformVerts;
    BYTE ours_unknown28[4];
    WORD m_NodeIndex;
    BYTE m_Flags, m_Unknown2f;
    ModelNodeAnimationView *m_pChildren;
    unsigned long m_nChildren;
};
typedef char ModelNodeAnimationView_must_be_38[(sizeof(ModelNodeAnimationView) == 0x38) ? 1 : -1];

// AnimNode: the animation data of one node, mirroring the ModelNode tree.
struct AnimNodeAnimationView {
    ModelNodeAnimationView *m_pNode;
    struct ModelLoadAnimationView *m_pAnim;
    void *m_pDeformVerts;
    unsigned long m_Unknown0c;
    float m_Scale[3];
    float m_Translation[3];
    void *m_pKeyFrames;
    AnimNodeAnimationView *m_pParent;
    AnimNodeAnimationView *m_pChildren;
};
typedef char AnimNodeAnimationView_must_be_34[(sizeof(AnimNodeAnimationView) == 0x34) ? 1 : -1];

typedef struct ModelStringNodeCleanupView {
    struct ModelStringNodeCleanupView *m_pNext;
    char m_String[1];
} ModelStringNodeCleanupView;

// ModelNode and Model, as the node list builders see them.
struct ModelFlaggedNodeView {
    char *m_pName;
    DVector m_MinBounds, m_MaxBounds;
    BYTE ours_unknown1c[4];
    void *m_pDeformVerts;
    unsigned long m_nDeformVerts;
    BYTE ours_unknown28[4];
    WORD m_NodeIndex;
    unsigned char m_Flags, m_Unknown2f;
    ModelFlaggedNodeView *m_pChildren;
    unsigned long m_nChildren;
};
struct ModelFlaggedNodeOwnerView {
    char ours_pad00[0x10];
    unsigned long m_GeometryMemory;
    char ours_pad14[0x34];
    ModelFlaggedNodeView m_RootNode;
    void *m_FlatNodeList;
    unsigned long m_nNodes;
    void *m_DNodeList;
    unsigned long m_nDNodes;
};

// Model, as model_BuildTransformList sees it.
struct ModelAnimArrayStorageView {
    char ours_pad00[0x14];
    unsigned long m_AnimationMemory;
    char ours_pad18[0x6c];
    unsigned long m_nNodes;
    char ours_pad88[0x40];
    void *m_pTransforms;
    unsigned long m_nTransforms;
};

// AnimNode (first) and its ModelNode (second), as model_DestroyAnimNode sees them.
struct ModelNodeStorageView {
    ModelNodeStorageView *m_pNode;
    void *m_pAnim;
    void *m_pDeformVerts;
    unsigned long m_Unknown0c;
    float m_Scale[3];
    float m_Translation[3];
    void *m_pKeyFrames;
    ModelNodeStorageView *m_pParent;
    ModelNodeStorageView *m_pChildren;
};
struct ModelNodeStorageOwnerView {
    char ours_pad00[0x34];
    unsigned long m_nChildren;
};

// ModelAnim and Model, as model_BuildAnimNodeList sees them.
struct ModelNodeArrayOwnerView {
    char *m_pName;
    unsigned long m_AnimLength;
    DVector m_vDims;
    void *m_pDNodes;
    DVector m_MinBounds, m_MaxBounds;
    float m_Radius;
    void *m_KeyFrames;
    unsigned long m_nKeyFrames;
    ModelNodeStorageView **m_pNodes;
    ModelNodeStorageView m_RootNode;
};
struct ModelNodeArrayCountView {
    char ours_pad00[0x14];
    unsigned long m_AnimationMemory;
    char ours_pad18[0x6c];
    unsigned long m_nNodes;
};

// AnimNode, ModelAnim, Model and ModelNode, as model_BuildAnimDNodeList sees them.
struct ModelAnimNodeView {
    void *m_pNode;
    void *m_pAnim, *m_pDeformVerts;
    unsigned long m_Unknown0c;
    float m_Scale[3];
    float m_Translation[3];
    void *m_pKeyFrames;
    ModelAnimNodeView *m_pParent;
    ModelAnimNodeView *m_pChildren;
};
struct ModelAnimNodeTableView {
    char *m_pName;
    unsigned long m_AnimLength;
    DVector m_vDims;
    ModelAnimNodeView **m_pDNodes;
};
struct ModelAnimNodeOwnerView {
    char ours_pad00[0x14];
    unsigned long m_AnimationMemory;
    char ours_pad18[0x74];
    unsigned long m_nDNodes;
};
struct ModelAnimModelNodeFlagsView {
    char ours_pad00[0x2e];
    unsigned char m_Flags;
    char ours_pad2f[5];
    unsigned long m_nChildren;
};

// Model and its strings, as model_AddToStringList sees them.
struct ModelString_t {
    ModelString_t *m_pNext;
    char m_String[1];
};
struct ModelStringOwnerView {
    char ours_pad00[0x14];
    unsigned long m_AnimationMemory;
    char ours_pad18[0xbc];
    ModelString_t *m_StringList;
};

// ModelAnim and Model, as model_TermAnimationRecord and model_FindAnim see them.
struct ModelAnimRecordView {
    char *m_pName;
    unsigned long m_AnimLength;
    DVector m_vDims;
    void *m_pDNodes;
    DVector m_MinBounds, m_MaxBounds;
    float m_Radius;
    void *m_KeyFrames;
    unsigned long m_nKeyFrames;
    void *m_pNodes;
    char m_RootNode[0x34];
};
struct ModelAnimArrayView {
    char ours_pad00[0xf4];
    ModelAnimRecordView *m_Anims;
    unsigned long m_nAnims;
};

// Model, as model_ParseCommandString sees it.
struct ModelCommandView {
    char ours_pad00[0xb4];
    float m_LODStartDistance;
    float m_LODIncrement;
    float m_LODMaxDistance;
    float m_MipmapDistanceAdd;
    char ours_padc4[0x0c];
    char *m_CommandString;
    void *m_StringList;
    float m_DrawIndexedDistance;
};

// From model_ops.cpp and model_construct.cpp.
DMatrix *model_CreateTransforms(Model *pModel, ModelAnim_t *pAnimA, ModelAnim_t *pAnimB,
                              unsigned long frameA, unsigned long frameB,
                              float fraction, DMatrix *pOutputMatrices);

void *model_Create();
void model_Destroy(Model *pModel);

#endif // MODEL_VIEWS_LT1_H
