// OURS: shared model and animation layouts.
// Names follow Shogo, Jupiter, and AVP2-Reconstructed where supported.
// Names for unknown fields are OURS.
// Reconstructed source, not original Monolith source.
#ifndef ENGINE_MODEL_LT1_H
#define ENGINE_MODEL_LT1_H

#include "model_ops.h"

#define MNODE_DEFORM 4 // OURS name. The node has deforming vertices and its own transform.

struct ModelNode
{
#ifdef D3D_SDK242
    // The renderers of the LithTech SDK 24.2a have the children first. The members they use fix the order.
    ModelNode *m_pChildren;
    unsigned long m_nChildren;           // +0x04
    char *m_pName;
    DVector m_MinBounds, m_MaxBounds;
    BYTE ours_unknown1c[4];
    WORD *m_pDeformVerts;                // +0x28
    unsigned long m_nDeformVerts;
    BYTE ours_unknown28[4];
    WORD m_NodeIndex;
    BYTE m_Flags;                        // +0x36
#else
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
#endif

    // OURS name. The compiled code of model_RecurseAndCreateTransforms needs an accessor here.
    BYTE HasFlag(BYTE flag) const { return m_Flags & flag; }

    // Jupiter uses this accessor in the functions that walk the nodes. The animation nodes have no counterpart there.
    DDWORD NumChildren() const { return m_nChildren; }
};

// One node's translation and quaternion at a key frame.
struct NodeKeyFrame_t
{
    DVector m_Translation;
    float m_Quaternion[4];
};

// The animation data of one node, mirroring the ModelNode tree.
typedef struct AnimNode_t
{
    ModelNode *m_pNode;
    struct ModelAnim_t *m_pAnim;
    BYTE *m_pDeformVerts;
    unsigned long m_Unknown0c;
    DVector m_Scale, m_Translation;
    NodeKeyFrame_t *m_pKeyFrames;
    AnimNode_t *m_pParent;
    AnimNode_t *m_pChildren;
} AnimNode;

struct ModelVert_t
{
    DVector m_Pos;
    float m_U;
    float m_V;
    signed char m_Normal[3];
    BYTE m_iNode;                   // Selects the node matrix.
    WORD m_iReplaced0;
    WORD m_iReplaced1;
};

struct ModelTri
{
    WORD m_Indices[3];
    BYTE m_Unknown06[3];
    BYTE m_iNode;
};

struct ModelString
{
    ModelString *m_pNext;
    char m_String[1];
};

// servermgr_lt1.h already defines Model, ModelAnim and AnimKeyFrame.
#ifndef __SERVERMGR_LT1_H__
// Model (0xfc bytes).
typedef struct Model_t
{
    DLink       m_Link;             // +0x00 [shellnet OnPreloadListPacket: CClientMgr::m_Models] (A)
    char        *m_pFilename;       // +0x0c (sm_EndCachingFiles) (ours; Jupiter GetFilename())
    DDWORD      m_GeometryMemory, m_AnimationMemory;
    DVector     m_MinBounds, m_MaxBounds;
    float       m_Radius;           // +0x30 (ModelGetRadius)
    Nexus       m_Nexus;            // +0x34 [ClientShell.cpp clienthack_InheritModel: the leech list] (A m_Nexus)
    DDWORD      m_FileID;           // +0x40 (se_LoadModel) (A)
    DDWORD      m_Flags;            // +0x44 (sm_StartCachingFiles, sm_EndCachingFiles) MODELFLAG_ (A)
    ModelNode   m_RootNode;         // +0x48
    ModelNode   **m_FlatNodeList;   // +0x80
    DDWORD      m_nNodes;           // +0x84
    ModelNode   **m_DNodeList;      // +0x88
    DDWORD      m_nDNodes, m_nNodeDWords;
    DDWORD      m_nVerts;           // +0x94
    ModelVert_t *m_pVerts;          // +0x98
    DDWORD      m_nBaseVerts, m_nTris;
    ModelTri    *m_pTris;           // +0xa4
    // Three per triangle. The engine reads them as plain floats.
#if defined(RENDERER_D3D) || defined(RENDERER_SOFT)
    struct UVPair_t *m_pTriUVs;
#else
    float       *m_pTriUVs;
#endif
    float       *m_pSkinCoords;
    DDWORD      m_nLODs;            // +0xb0
    float       m_LODStartDistance, m_LODIncrement, m_LODMaxDistance, m_MipmapDistanceAdd;
    WORD        *m_pLODVertStarts;
    DMatrix     *m_pTransforms;
    DDWORD      m_nTransforms;      // +0xcc
    char        *m_CommandString;  // +0xd0
    ModelString *m_StringList;      // +0xd4
    float       m_DrawIndexedDistance; // +0xd8
    DDWORD      *m_pStripLengths;
    DDWORD      m_nStrips;
    WORD        *m_pStripIndices;
    DDWORD      m_nStripIndices;
    ModelTri    **m_pStripTris;
    DDWORD      m_nStripTris;
    struct ModelAnim_t *m_Anims;    // +0xf4 (FillPacketFromInfo) (ours; AVP2 m_Anims)
    DDWORD      m_nAnims;           // +0xf8 [shellnet SwitchModelAnim] (ours; AVP2 NumAnims())
} Model;

// Model animation record (0x74 bytes).
typedef struct ModelAnim_t
{
    char        *m_pName;
    DDWORD      m_AnimLength;       // +0x04 (FillPacketFromInfo) ms
    DVector     m_vDims;            // +0x08
    AnimNode    **m_pDNodes;         // +0x14
    DVector     m_MinBounds, m_MaxBounds;
    float       m_Radius;           // +0x30
    struct AnimKeyFrame_t *m_KeyFrames; // +0x34
    DDWORD      m_nKeyFrames;       // +0x38
    AnimNode    **m_pNodes;          // +0x3c
    AnimNode    m_RootNode;         // +0x40
} ModelAnim;

typedef void (*StringKeyCallbackFn)(struct AnimTracker_t *pTracker, struct AnimKeyFrame_t *pFrame);
typedef struct AnimKeyFrame_t
{
    DDWORD      m_Time;
    DVector     m_MinBounds, m_MaxBounds;
    char        *m_pString;         // +0x1c (ServerStringKeyCallback) (A)
    DBYTE       m_KeyType;          // +0x20
    BYTE        m_Pad21[3];
    StringKeyCallbackFn m_Callback; // +0x24
    void        *m_pUser;           // +0x28
} AnimKeyFrame;
#endif

DMatrix *model_CreateTransforms(Model *pModel, ModelAnim *pAnimA, ModelAnim *pAnimB,
                              unsigned long frameA, unsigned long frameB,
                              float fraction, DMatrix *pOutputMatrices);
void model_DestroyNode(ModelNode *pNode);
void model_TermAnimationRecord(ModelAnim *pAnim);

#endif
