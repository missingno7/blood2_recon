#ifndef R_MODEL_H
#define R_MODEL_H

#include "r_common.h"
#include "r_object.h"
#include "matrix_ops.h"
#include "dlink.h"
#include "../../engine/models/model_lt1.h"

struct UVPair_t;
struct SharedTexture;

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

// d3d_model_pose.cpp. The signatures are those of Shogo.
void model_CreateTransforms2(Model *pModel, ModelAnim *animA, ModelAnim *animB,
                             uint32 frameA, uint32 frameB, float blend,
                             DMatrix *parent, DMatrix *outputMatrices);
void model_InterpolateDVertices(Model *model, ModelAnim *animA, ModelAnim *animB,
                                uint32 frameA, uint32 frameB, float blend);

#endif
