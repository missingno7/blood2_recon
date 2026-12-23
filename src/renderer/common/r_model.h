#ifndef R_MODEL_H
#define R_MODEL_H

#include "r_common.h"
#include "r_object.h"
#include "matrix_ops.h"

struct UVPair_t;
struct SharedTexture;
struct Model;

// One node's translation and quaternion at a keyframe (0x1c bytes; Jupiter's tools call it NodeKeyFrame).
struct NodeKeyFrame
{
    DVector m_Translation;
    float m_Quaternion[4];
};

struct ModelAnim;

#define MNODE_DEFORM 4 // OURS name: the node has deforming vertices and its own scale/translation

// Renderer view of a 0x38-byte skeleton node. SDK 24.2a uses a different record.
struct ModelNode
{
#ifdef D3D_SDK242
    uint8 m_Unknown00[4];
    uint32 m_nChildren;
    uint8 m_Unknown08[0x28 - 0x08];
    WORD *m_pDeformVerts;
    uint32 m_nDeformVerts;
    uint8 m_Unknown30[0x36 - 0x30];
    uint8 m_Flags;                      // +0x36, MNODE_
#else
    uint8 m_Unknown00[0x20];
    WORD *m_pDeformVerts;               // +0x20, the model vertex of each deforming vertex
    uint32 m_nDeformVerts;
    uint8 m_Unknown28[0x2e - 0x28];
    uint8 m_Flags;                      // +0x2e, MNODE_
    uint8 m_Unknown2f;
    ModelNode *m_pChildren;
    uint32 m_nChildren;
#endif
};

// The animation data of one node, mirroring the ModelNode tree (0x34 bytes).
struct AnimNode_t
{
    ModelNode *m_pNode;
    ModelAnim *m_pAnim;
    uint8 *m_pDeformVerts;              // +0x08, three bytes per deforming vertex per key frame
    uint32 m_Unknown0c;
    DVector m_Scale;                    // +0x10, with m_Translation an extra matrix of MNODE_DEFORM nodes
    DVector m_Translation;
    NodeKeyFrame *m_pKeyFrames;
    AnimNode_t *m_pParent;
    AnimNode_t *m_pChildren;
};

// A model animation (engine: ModelAnim_t, 0x74 bytes).
struct ModelAnim
{
    char *m_pName;
    uint32 m_AnimLength;
    DVector m_vDims;
    AnimNode_t **m_pDNodes;              // +0x14, the deforming nodes
    DVector m_MinBounds, m_MaxBounds;    // +0x18, +0x24
    float m_Radius;
    void *m_KeyFrames;
    uint32 m_nKeyFrames;
    AnimNode_t **m_pNodes;               // +0x3c, all nodes by index
    AnimNode_t m_RootNode;
};

// A model vertex (0x1c bytes).
struct ModelVert_t
{
    DVector m_Pos;
    float m_U, m_V;
    signed char m_Normal[3];
    uint8 m_iNode;
    WORD m_iReplaced0, m_iReplaced1;   // +0x18, +0x1a, the vertices an added level-of-detail vertex replaces
};

// A model triangle (10 bytes).
struct ModelTri
{
    WORD m_Indices[3];
    uint8 m_Unknown06[3], m_iNode;     // +0x09, the node of the first vertex; hidden nodes hide the triangle
};

// Model_t as read by the renderer (0xfc bytes).
struct Model
{
    DLink m_Link;
    char *m_pFilename;
    uint32 m_GeometryMemory;
    uint32 m_AnimationMemory;
    DVector m_MinBounds, m_MaxBounds;
    float m_Radius;
    Nexus m_Nexus;
    uint32 m_FileID, m_Flags;
    ModelNode m_RootNode;
    ModelNode **m_FlatNodeList;
    uint32 m_nNodes;
    ModelNode **m_DNodeList;            // +0x88, the deforming nodes
    uint32 m_nDNodes;
    uint32 m_nNodeDWords;               // +0x90, one byte per node: the size of the visible-node flags
    uint32 m_nVerts;
    ModelVert_t *m_pVerts;
    uint32 m_nBaseVerts;
    uint32 m_nTris;
    ModelTri *m_pTris;
    UVPair_t *m_pTriUVs;                // +0xa8, three per triangle
    float *m_pSkinCoords;               // +0xac, six per triangle
    uint32 m_nLODs;
    float m_LODStartDistance;
    float m_LODIncrement;
    float m_LODMaxDistance;
    float m_MipmapDistanceAdd;
    WORD *m_pLODVertStarts;             // +0xc4, per level of detail
    DMatrix *m_pTransforms;             // +0xc8, one per node
    uint32 m_nTransforms;
    char *m_CommandString;
    void *m_StringList;
    float m_DrawIndexedDistance;
    uint32 *m_pStripLengths;
    uint32 m_nStrips;
    WORD *m_pStripIndices;
    uint32 m_nStripIndices;
    ModelTri **m_pStripTris;
    uint32 m_nStripTris;
    ModelAnim *m_Anims;
    uint32 m_nAnims;
};

// The animation tracker of a model instance (engine: AnimTracker_t, 0x44 bytes).
struct AnimTracker
{
    uint8 m_Unknown00[0x0c];
    void *m_StringKeyCallback;
    void *m_pUserData;
    Model *m_pModel;
#ifndef D3D_SDK242
    // Jupiter's LTAnimTracker::GetModel and Shogo Mac r_DrawModelObject read this model pointer.
    Model *GetModel() { return m_pModel; }
#endif
    uint32 m_CurKey;
    WORD m_Flags;
    WORD m_InterpolationMS;
    ModelAnim *m_pPrevAnim;
    void *m_pPrevFrame;
    uint32 m_PrevTime;
    uint32 m_iPrevFrame;
    ModelAnim *m_pCurAnim;
    void *m_pCurFrame;
    uint32 m_CurTime;
    uint32 m_iCurFrame;
    float m_Percent;
};

// A model object (engine: ModelInstance_t, 0x180 bytes).
struct ModelInstance_t
{
    DObject m_Object;
    SharedTexture *m_pSkin;
    AnimTracker m_AnimTracker;
    DVector m_LightDirection_OURS;
    uint8 *m_HiddenNodes;
};

typedef char OursAssert_ModelVertexSize[(sizeof(ModelVert_t) == 0x1c) ? 1 : -1];
typedef char OursAssert_ModelTriSize[(sizeof(ModelTri) == 10) ? 1 : -1];
typedef char OursAssert_ModelSize[(sizeof(Model) == 0xfc) ? 1 : -1];
typedef char OursAssert_ModelInstanceSize[(sizeof(ModelInstance_t) == 0x180) ? 1 : -1];
class TLVertex;

extern DDWORD g_TempWarbleOffset;
extern float g_ModelWarbleBetween; // Name from Shogo glx.ren.
extern float g_ModelWarbleOffset; // Name from Shogo glx.ren.
extern float g_ModelWarbleTableDiff[32];
extern float g_ModelWarbleTable[32];
extern float g_EnvUScale, g_EnvVScale;
extern float g_EnvUAdd, g_EnvVAdd;
extern int g_nModelTrisDrawn;
extern int g_LodNum; // Name from Shogo glx.ren.
extern TLVertex *g_TransformedVerts;
extern TLVertex **g_PseudoIndices;
extern Model *g_pModel;
extern DObject *g_pInstance;
extern AnimTracker *g_pTracker;
extern uint8 *g_VisibleNodes;
extern uint32 g_bTintModel;
#ifdef D3D_SDK242
extern int g_nCurrentModelTris;
#endif
extern DVector g_ModelShadowLights[3];
extern float g_CV_ShadowZRange;

#endif
