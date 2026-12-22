#ifndef R_MODEL_H
#define R_MODEL_H

#include "r_common.h"
#include "r_object.h"
#include "matrix_ops.h"

struct UVPair_t;
struct SharedTexture;
struct Model;

// OURS: a seven-float model-animation frame. The D3D bodies index these with a
// 0x1c-byte stride, read position at +0..+8, and m_Quaternion at +0x0c..+0x18.
struct OursModelAnimFrame
{
    DVector m_Translation;
    float m_Quaternion[4];
};

struct ModelAnim;

#define MNODE_DEFORM 4 // OURS name: the node has deforming vertices and its own scale/translation

// A node of the skeleton (engine/models/model_views_lt1.h, 0x38 bytes). Only the members the renderers read are
// given here; SDK 24.2a has a different record.
struct ModelNode
{
#ifdef D3D_SDK242
    uint8 m_Unknown00[4];
    uint32 m_nChildren;                 // +0x04
    uint8 m_Unknown08[0x28 - 0x08];
    WORD *m_pDeformVerts;               // +0x28
    uint32 m_nDeformVerts;              // +0x2c
    uint8 m_Unknown30[0x36 - 0x30];
    uint8 m_Flags;                      // +0x36, MNODE_
#else
    uint8 m_Unknown00[0x20];
    WORD *m_pDeformVerts;               // +0x20, the model vertex of each deforming vertex
    uint32 m_nDeformVerts;              // +0x24
    uint8 m_Unknown28[0x2e - 0x28];
    uint8 m_Flags;                      // +0x2e, MNODE_
    uint8 m_Unknown2f;
    ModelNode *m_pChildren;             // +0x30
    uint32 m_nChildren;                 // +0x34
#endif
};

// The animation data of one node, mirroring the ModelNode tree (0x34 bytes).
struct AnimNode_t
{
    ModelNode *m_pNode;                 // +0x00
    ModelAnim *m_pAnim;                 // +0x04
    uint8 *m_pDeformVerts;              // +0x08, three bytes per deforming vertex per key frame
    uint32 m_Unknown0c;
    DVector m_Scale;                    // +0x10, with m_Translation an extra matrix of MNODE_DEFORM nodes
    DVector m_Translation;              // +0x1c
    OursModelAnimFrame *m_pKeyFrames;   // +0x28
    AnimNode_t *m_pParent;              // +0x2c
    AnimNode_t *m_pChildren;            // +0x30
};

// A model animation (engine: ModelAnim_t, 0x74 bytes).
struct ModelAnim
{
    char *m_pName;                       // +0x00
    uint32 m_AnimLength;                 // +0x04
    DVector m_vDims;                     // +0x08
    AnimNode_t **m_pDNodes;              // +0x14, the deforming nodes
    DVector m_MinBounds, m_MaxBounds;    // +0x18, +0x24
    float m_Radius;                      // +0x30
    void *m_KeyFrames;                   // +0x34
    uint32 m_nKeyFrames;                 // +0x38
    AnimNode_t **m_pNodes;               // +0x3c, all nodes by index
    AnimNode_t m_RootNode;               // +0x40
};

// A model vertex (0x1c bytes).
struct ModelVert_t
{
    DVector m_Pos;                     // +0x00
    float m_U, m_V;                // +0x0c
    signed char m_Normal[3];           // +0x14
    uint8 m_iNode;                  // +0x17
    WORD m_iReplaced0, m_iReplaced1;   // +0x18, +0x1a, the vertices an added level-of-detail vertex replaces
};

// A model triangle (10 bytes).
struct ModelTri
{
    WORD m_Indices[3];
    uint8 m_Unknown06[3], m_iNode;     // +0x09, the node of the first vertex; hidden nodes hide the triangle
};

// The model data (engine: Model_t, 0xfc bytes), with the names of engine/models/model_views_lt1.h.
struct Model
{
    DLink m_Link;                       // +0x00
    char *m_pFilename;                  // +0x0c
    uint32 m_GeometryMemory;            // +0x10
    uint32 m_AnimationMemory;           // +0x14
    DVector m_MinBounds, m_MaxBounds;   // +0x18, +0x24
    float m_Radius;                     // +0x30
    Nexus m_Nexus;                      // +0x34
    uint32 m_FileID, m_Flags;           // +0x40, +0x44
    ModelNode m_RootNode;               // +0x48
    ModelNode **m_FlatNodeList;         // +0x80
    uint32 m_nNodes;                    // +0x84
    ModelNode **m_DNodeList;            // +0x88, the deforming nodes
    uint32 m_nDNodes;                   // +0x8c, deforming nodes
    uint32 m_nNodeDWords;               // +0x90, one byte per node: the size of the visible-node flags
    uint32 m_nVerts;                    // +0x94
    ModelVert_t *m_pVerts;              // +0x98
    uint32 m_nBaseVerts;                // +0x9c
    uint32 m_nTris;                     // +0xa0
    ModelTri *m_pTris;                  // +0xa4
    UVPair_t *m_pTriUVs;                // +0xa8, three per triangle
    float *m_pSkinCoords;               // +0xac, six per triangle
    uint32 m_nLODs;                     // +0xb0
    float m_LODStartDistance;           // +0xb4
    float m_LODIncrement;               // +0xb8
    float m_LODMaxDistance;             // +0xbc
    float m_MipmapDistanceAdd;          // +0xc0
    WORD *m_pLODVertStarts;             // +0xc4, per level of detail
    DMatrix *m_pTransforms;             // +0xc8, one per node
    uint32 m_nTransforms;               // +0xcc
    char *m_pCommandString;             // +0xd0
    void *m_StringList;                 // +0xd4
    float m_DrawIndexedDistance;        // +0xd8
    uint32 *m_pStripLengths;            // +0xdc
    uint32 m_nStrips;                   // +0xe0
    WORD *m_pStripIndices;              // +0xe4
    uint32 m_nStripIndices;             // +0xe8
    ModelTri **m_pStripTris;            // +0xec
    uint32 m_nStripTris;                // +0xf0
    ModelAnim *m_Anims;                 // +0xf4
    uint32 m_nAnims;                    // +0xf8
};

// The animation tracker of a model instance (engine: AnimTracker_t, 0x44 bytes).
struct AnimTracker
{
    uint8 m_Unknown00[0x0c];
    void *m_StringKeyCallback;         // +0x0c
    void *m_pUserData;                 // +0x10
    Model *m_pModel;                   // +0x14 (instance +0x140)
#ifndef D3D_SDK242
    // SIBLING_SOURCE_GUIDED: LTAnimTracker::GetModel returns m_TimeRef.m_pModel in the released Jupiter
    // ltanimtracker.h. Shogo Mac r_DrawModelObject reads this pointer through the just-published tracker.
    Model *GetModel() { return m_pModel; }
#endif
    uint32 m_CurKey;                   // +0x18
    WORD m_Flags;                      // +0x1c
    WORD m_InterpolationMS;            // +0x1e
    ModelAnim *m_pPrevAnim;            // +0x20
    void *m_pPrevFrame;                // +0x24
    uint32 m_PrevTime;                 // +0x28
    uint32 m_iPrevFrame;               // +0x2c
    ModelAnim *m_pCurAnim;             // +0x30
    void *m_pCurFrame;                 // +0x34
    uint32 m_CurTime;                  // +0x38
    uint32 m_iCurFrame;                // +0x3c
    float m_Percent;                   // +0x40
};

// A model object (engine: ModelInstance_t, 0x180 bytes).
struct ModelInstance_t
{
    DObject m_Object;                  // +0x000
    SharedTexture *m_pSkin;            // +0x128
    AnimTracker m_AnimTracker;         // +0x12c
    DVector m_LightDirection_OURS;     // +0x170, initialized by objectmgr
    uint8 *m_HiddenNodes;              // +0x17c
};

typedef char OursAssert_ModelVertexSize[(sizeof(ModelVert_t) == 0x1c) ? 1 : -1];
typedef char OursAssert_ModelTriSize[(sizeof(ModelTri) == 10) ? 1 : -1];
typedef char OursAssert_ModelSize[(sizeof(Model) == 0xfc) ? 1 : -1];
typedef char OursAssert_ModelInstanceSize[(sizeof(ModelInstance_t) == 0x180) ? 1 : -1];
class TLVertex;

extern DDWORD g_TempWarbleOffset; // d3d.ren 2.1 RVA 0x52420, SDK RVA 0x48414, soft.ren 2.1 RVA 0x3d000.
extern float g_ModelWarbleBetween; // d3d.ren 2.1 RVA 0x52424 (glx.ren: g_ModelWarbleBetween).
extern float g_ModelWarbleOffset; // d3d.ren 2.1 RVA 0x52428, soft.ren 2.1 RVA 0x3d008 (glx.ren: g_ModelWarbleOffset).
extern float g_ModelWarbleTableDiff[32]; // d3d.ren 2.1 RVA 0x5242c.
extern float g_ModelWarbleTable[32]; // d3d.ren 2.1 RVA 0x524ac.
extern float g_EnvUScale, g_EnvVScale; // d3d.ren 2.1 RVAs 0x52530, 0x5252c.
extern float g_EnvUAdd, g_EnvVAdd; // d3d.ren 2.1 RVAs 0x52538, 0x52534.
extern int g_nModelTrisDrawn; // d3d.ren 2.1 RVA 0x52a04.
extern int g_LodNum; // d3d.ren 2.1 RVA 0x52410 (glx.ren: g_LodNum).
extern void *g_TransformedVerts, *g_PseudoIndices, *g_NormalTransforms;
extern void *g_TransformedLightDirs[3];
extern Model *g_pModel; // d3d.ren 2.1 RVA 0x5241c.
extern DObject *g_pInstance; // d3d.ren 2.1 RVA 0x52418.
extern AnimTracker *g_pTracker; // d3d.ren 2.1 RVA 0x52414.
extern uint8 *g_VisibleNodes;
extern uint32 g_bTintModel;
extern int ours_ModelTriangleAccumulator;
extern float g_ModelShadowLights[9], g_CV_ShadowZRange;

#endif
