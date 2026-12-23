// Object allocation, type callbacks, and visit codes.
// Original file objectmgr.cpp, identified by Shogo symbols.
// Related source: AVP2-Reconstructed src/shared/objectmgr.cpp.
// Reconstructed source, not original Monolith source.
#define __OBJECTMGR_IMPL__ // OURS: exposes the prediction and model fields used by the object factory.
#include "servermgr_lt1.h"
#include "objectmgr.h"
#include "animtracker.h"
#include "particle_system.h"
#include "object_type_fns.h"
#include "world_node.h"

D_WORD g_OMCurFrameCode = 1;

// Sentinel for the list of object managers.
DLink g_ObjectMgrs = { &g_ObjectMgrs, &g_ObjectMgrs, 0 };

#include "servermgr_lt1.h"
#include <math.h>

void BaseTerm(ObjectMgr *,DObject *);

#include "sprite_lt1.h"
#include "de_memory.h"
// Shogo names this type CameraInstance_t.
typedef struct CameraInstance_t
{
    DObject m_Object;
    int m_Left, m_Top, m_Right, m_Bottom;
    float m_xFov, m_yFov;
    BOOL m_bFullScreen;
    DVector m_LightAdd;
} CameraInstance;
#include "polygrid.h"
#include "line_system_lt1.h"


// Shogo names this helper om_RemoveAttachments. Server.dll 0x1a367.
// Client.exe inlines it in BaseTerm at 0x418a0.
inline void om_RemoveAttachments(ObjectMgr *pMgr, DObject *pObject)
{
    Attachment *pAttachment = pObject->m_Attachments;
    while (pAttachment)
    {
        Attachment *pNext = pAttachment->m_pNext;
        sb_Free(&pMgr->m_AttachmentBank, pAttachment);
        pAttachment = pNext;
    }
    pObject->m_Attachments = 0;
}

void BaseTerm(ObjectMgr *pMgr,DObject *pObject) { om_RemoveAttachments(pMgr,pObject); }

// Client.exe 0x418d0.
DVector *BaseGetCenter(DObject *pObject) { return &pObject->m_Pos; }

// Client.exe 0x418e0.
float BaseGetRadius(DObject *) { return 1.0f; }

inline ModelInstance *ToModel(DObject *pObject)
{
    ASSERT(pObject->m_ObjectType == OT_MODEL);
    return (ModelInstance *)pObject;
}

// Client.exe 0x418f0.
void ModelInit(ObjectMgr *, ObjectCreateStruct *, DObject *pObject)
{
    ModelInstance *pInstance = ToModel(pObject);
    pInstance->m_LightDirection_OURS.x = 0.0f;
    pInstance->m_LightDirection_OURS.y = -0.707000017f;
    pInstance->m_LightDirection_OURS.z = 0.707000017f;
    pInstance->m_pSkin = 0;
    trk_Init(&pInstance->m_AnimTracker, 0, 0);
    pInstance->m_HiddenNodes = 0;
}

// Client.exe 0x41940.
void ModelTerm(ObjectMgr *pMgr, DObject *pObject)
{
    ModelInstance *pInstance = ToModel(pObject);
    if (pInstance->m_HiddenNodes)
        dfree(pInstance->m_HiddenNodes);
    BaseTerm(pMgr, pObject);
}

float ModelGetRadius(DObject *pObject)
{
    float scale = DMAX(pObject->m_Scale.x, DMAX(pObject->m_Scale.y, pObject->m_Scale.z));
    Model_t *pModel = ToModel(pObject)->m_AnimTracker.m_pModel;
    return scale * pModel->m_Radius;
}

inline DBOOL HasWorldModel(DObject *pObject)
{
    return pObject->m_ObjectType == OT_WORLDMODEL || pObject->m_ObjectType == OT_CONTAINER;
}

inline WorldModelInstance_t *ToWorldModel(DObject *pObject)
{
    ASSERT(HasWorldModel(pObject));
    return (WorldModelInstance_t *)pObject;
}

// Client.exe 0x419d0.
void WorldModelInit(ObjectMgr *, ObjectCreateStruct *, DObject *pObject)
{
    ToWorldModel(pObject)->m_pWorldData = 0;
}

inline ContainerInstance *ToContainer(DObject *pObject)
{
    ASSERT(pObject->m_ObjectType == OT_CONTAINER);
    return (ContainerInstance *)pObject;
}

// Client.exe 0x419e0.
DVector *ContainerGetCenter(DObject *pObject)
{
    return &ToContainer(pObject)->m_pWorldData->m_pWorldBsp->m_RootNode->m_Center;
}

// World models and containers share this radius callback. Client.exe 0x41a00.
float WorldModelGetRadius(DObject *pObject)
{
    return ToWorldModel(pObject)->m_pWorldData->m_pWorldBsp->m_RootNode->m_Radius;
}

inline SpriteInstance *ToSprite(DObject *pObject)
{
    ASSERT(pObject->m_ObjectType == OT_SPRITE);
    return (SpriteInstance *)pObject;
}

// Client.exe 0x41a20.
void SpriteInit(ObjectMgr *, ObjectCreateStruct *, DObject *pObject)
{
    SpriteInstance *pInstance = ToSprite(pObject);
    pObject->m_ColorR = pObject->m_ColorG = pObject->m_ColorB = 0xff;
    memset(&pInstance->m_SpriteTracker, 0, sizeof(pInstance->m_SpriteTracker));
    pInstance->m_ClipperPoly = INVALID_HPOLY;
    pInstance->m_SCImpl.m_pSprite = pInstance;
}

// Uses the diagonal of a 256-by-256 sprite. Client.exe 0x41a60.
float SpriteGetRadius(DObject *pObject)
{
    float baseMax;
    baseMax = (float)sqrt(256*256 + 256*256);
    return baseMax * DMAX(pObject->m_Scale.x, pObject->m_Scale.y);
}

inline DynamicLight *ToDynamicLight(DObject *pObject)
{
    ASSERT(pObject->m_ObjectType == OT_LIGHT);
    return (DynamicLight *)pObject;
}

// Client.exe 0x41aa0.
void LightInit(ObjectMgr *, ObjectCreateStruct *, DObject *pObject)
{
    ToDynamicLight(pObject)->m_LightRadius = 100.0f;
}

// Client.exe 0x41ab0.
float LightGetRadius(DObject *pObject) { return ToDynamicLight(pObject)->m_LightRadius; }

inline CameraInstance *ToCamera(DObject *pObject)
{
    ASSERT(pObject->m_ObjectType == OT_CAMERA);
    return (CameraInstance *)pObject;
}

// Client.exe 0x41ac0.
void CameraInit(ObjectMgr *, ObjectCreateStruct *, DObject *pObject)
{
    CameraInstance *pCamera = ToCamera(pObject);
    pCamera->m_bFullScreen = TRUE;
    pCamera->m_xFov = pCamera->m_yFov = 1.57079637f;
    pCamera->m_LightAdd.x = 0.0f;
    pCamera->m_LightAdd.y = 0.0f;
    pCamera->m_LightAdd.z = 0.0f;
}

inline ParticleSystem *ToParticleSystem(DObject *pObject)
{
    ASSERT(pObject->m_ObjectType == OT_PARTICLESYSTEM);
    return (ParticleSystem *)pObject;
}

void PSInit(ObjectMgr *pMgr, ObjectCreateStruct *, DObject *pObject)
{
    ParticleSystem *pSystem = ToParticleSystem(pObject);
    pSystem->m_pCurTexture = 0;
    VEC_INIT(pSystem->m_MinPos);
    VEC_INIT(pSystem->m_MaxPos);
    VEC_INIT(pSystem->m_SystemCenter);
    pSystem->m_SystemRadius = 1.0f;
    VEC_INIT(pSystem->m_OldCenter);
    pSystem->m_OldRadius = 1.0f;
    pSystem->m_ParticleRadius = 300.0f;
    pSystem->m_GravityAccel = -500.0f;
    pSystem->m_PSFlags = 0;
    pSystem->m_pParticleBank = &pMgr->m_ParticleBank;
    pSystem->m_pSprite = 0;
    pObject->m_ColorR = pObject->m_ColorG = pObject->m_ColorB = 0xff;
    pSystem->m_SoftwareR = pSystem->m_SoftwareG = pSystem->m_SoftwareB = 0xff;
    pSystem->m_ParticleHead.m_pNext = pSystem->m_ParticleHead.m_pPrev = &pSystem->m_ParticleHead;
    pSystem->m_nParticles = 0;
    pSystem->m_nChangedParticles = 0;
}

void PSTerm(ObjectMgr *pMgr, DObject *pObject)
{
    ParticleSystem *pSystem = ToParticleSystem(pObject);
    VEC_SET(pSystem->m_MinPos, 1e37f, 1e37f, 1e37f);
    VEC_SET(pSystem->m_MaxPos, -1e37f, -1e37f, -1e37f);
    pSystem->m_pCurTexture = 0;
    PSParticle *pCur = static_cast<PSParticle *>(pSystem->m_ParticleHead.m_pNext);
    while (pCur != &pSystem->m_ParticleHead)
    {
        PSParticle *pNext = static_cast<PSParticle *>(pCur->m_pNext);
        sb_Free(&pMgr->m_ParticleBank, pCur);
        pCur = pNext;
    }
    pSystem->m_ParticleHead.m_pNext = pSystem->m_ParticleHead.m_pPrev = &pSystem->m_ParticleHead;
    pSystem->m_nParticles = 0;
    BaseTerm(pMgr, pObject);
}

// Client.exe 0x41c60.
DVector *PSGetCenter(DObject *pObject) { return &ToParticleSystem(pObject)->m_SystemCenter; }

// Client.exe 0x41c70.
float PSGetRadius(DObject *pObject) { return ToParticleSystem(pObject)->m_SystemRadius; }

inline PolyGrid *ToPolyGrid(DObject *pObject)
{
    ASSERT(pObject->m_ObjectType == OT_POLYGRID);
    return (PolyGrid *)pObject;
}

// Client.exe 0x41c80.
void PGInit(ObjectMgr *, ObjectCreateStruct *, DObject *pObject)
{
    PolyGrid *pGrid = ToPolyGrid(pObject);
    dl_TieOff(&pGrid->m_LeafLinks);
    pGrid->m_Data = 0;
    pGrid->m_Indices = 0;
    pGrid->m_pSprite = 0;
    pGrid->m_xPan = pGrid->m_yPan = 0.0f;
    pGrid->m_xScale = pGrid->m_yScale = 1.0f;
    pGrid->m_pEnvMap = 0;
    pGrid->m_nTris = 0;
    pGrid->m_nIndices = 0;
    pGrid->m_Width = pGrid->m_Height = 0;
}

// Client.exe 0x41ce0.
void PGTerm(ObjectMgr *pMgr, DObject *pObject)
{
    PolyGrid *pGrid = ToPolyGrid(pObject);
    if (pGrid->m_Data)
    {
        dfree(pGrid->m_Data);
        pGrid->m_Data = 0;
    }
    if (pGrid->m_Indices)
    {
        dfree(pGrid->m_Indices);
        pGrid->m_Indices = 0;
    }
    BaseTerm(pMgr, pObject);
}

// The radius includes one extra unit beyond the scaled half-diagonal. Client.exe 0x41d30.
float PGGetRadius(DObject *pObject)
{
    DVector vDims;
    PolyGrid *pGrid = ToPolyGrid(pObject);

    vDims.x = (float)(pGrid->m_Width >> 1) * pGrid->m_Scale.x;
    vDims.y = 128.0f * pGrid->m_Scale.y;
    vDims.z = (float)(pGrid->m_Height >> 1) * pGrid->m_Scale.z;
    return VEC_MAG(vDims) + 1.0f;
}

inline LineSystem *ToLineSystem(DObject *pObject)
{
    ASSERT(pObject->m_ObjectType == OT_LINESYSTEM);
    return (LineSystem *)pObject;
}

// Client.exe 0x41db0.
void LSInit(ObjectMgr *pMgr, ObjectCreateStruct *, DObject *pObject)
{
    LineSystem *pSystem = ToLineSystem(pObject);
    pSystem->m_LineHead.m_pNext = pSystem->m_LineHead.m_pPrev = &pSystem->m_LineHead;
    pSystem->m_pLineBank = &pMgr->m_LineBank;
    pSystem->m_SystemRadius = 0.0f;
    pSystem->m_bChanged = FALSE;
    VEC_INIT(pSystem->m_SystemCenter);
    VEC_INIT(pSystem->m_MinPos);
    VEC_INIT(pSystem->m_MaxPos);
}

// Client.exe 0x41e20.
void LSTerm(ObjectMgr *pMgr, DObject *pObject)
{
    LineSystem *pSystem = (LineSystem *)pObject;
    LSLine *pCur = pSystem->m_LineHead.m_pNext;
    while (pCur != &pSystem->m_LineHead)
    {
        LSLine *pNext = pCur->m_pNext;
        sb_Free(pSystem->m_pLineBank, pCur);
        pCur = pNext;
    }
    pSystem->m_LineHead.m_pNext = pSystem->m_LineHead.m_pPrev = &pSystem->m_LineHead;
    pSystem->m_pLineBank = 0;
    BaseTerm(pMgr, pObject);
}

// Client.exe 0x41e80.
DVector *LSGetCenter(DObject *pObject) { return &ToLineSystem(pObject)->m_SystemCenter; }

// Client.exe 0x41e90.
float LSGetRadius(DObject *pObject) { return ToLineSystem(pObject)->m_SystemRadius; }

// Client.exe 0x41ea0.
void ContainerInit(ObjectMgr *, ObjectCreateStruct *pStruct, DObject *pObject)
{
    ContainerInstance *pInstance = ToContainer(pObject);
    pInstance->m_pWorldData = 0;
    pInstance->m_ContainerCode = pStruct->m_ContainerCode;
}


// Shogo names this callback table g_ObjectInfos.
static void BaseInit(ObjectMgr *,ObjectCreateStruct *,DObject *) {}
ObjectTypeFns g_ObjectInfos[NUM_OBJECTTYPES] = {
 {BaseInit,BaseTerm,BaseGetCenter,BaseGetRadius},
 {ModelInit,ModelTerm,BaseGetCenter,ModelGetRadius},
 {WorldModelInit,BaseTerm,BaseGetCenter,WorldModelGetRadius},
 {SpriteInit,BaseTerm,BaseGetCenter,SpriteGetRadius},
 {LightInit,BaseTerm,BaseGetCenter,LightGetRadius},
 {CameraInit,BaseTerm,BaseGetCenter,BaseGetRadius},
 {PSInit,PSTerm,PSGetCenter,PSGetRadius},
 {PGInit,PGTerm,BaseGetCenter,PGGetRadius},
 {LSInit,LSTerm,LSGetCenter,LSGetRadius},
 {ContainerInit,BaseTerm,ContainerGetCenter,WorldModelGetRadius}
};


typedef void (*OMTypeInitFn)(ObjectMgr *, ObjectCreateStruct *, DObject *);
typedef void (*OMTypeTermFn)(ObjectMgr *, DObject *);

// Shogo names this helper obj_InitializeObjectNode.
inline void obj_InitializeObjectNode(DObject *pObject)
{
    pObject->m_pBspLinks = 0;
    pObject->m_NodeLink.m_pData = pObject;
    dl_TieOff(&pObject->m_WTLink);
}

DRESULT om_Init(ObjectMgr *pMgr, BOOL bClient)
{
    sb_Init2(&pMgr->m_ObjectBanks[OT_NORMAL], sizeof(DObject), 0x20, 0x20);    // DObject
    sb_Init2(&pMgr->m_ObjectBanks[OT_MODEL], sizeof(ModelInstance), 0x20, 0x100);    // ModelInstance
    sb_Init2(&pMgr->m_ObjectBanks[OT_WORLDMODEL], sizeof(WorldModelInstance_t), 0x20, 0x20);    // WorldModelInstance_t
    sb_Init2(&pMgr->m_ObjectBanks[OT_SPRITE], sizeof(SpriteInstance), 0x20, 0x80);    // SpriteInstance
    sb_Init2(&pMgr->m_ObjectBanks[OT_LIGHT], sizeof(DynamicLight), 0x20, 0x20);    // DynamicLight
    sb_Init2(&pMgr->m_ObjectBanks[OT_CAMERA], 0x150, 0x20, 0x20);    // CameraInstance
    sb_Init2(&pMgr->m_ObjectBanks[OT_PARTICLESYSTEM], 0x1c8, 0x20, 0x20);    // ParticleSystem
    sb_Init2(&pMgr->m_ObjectBanks[OT_POLYGRID], 0x1178, 0x20, 0x20);    // PolyGrid
    sb_Init2(&pMgr->m_ObjectBanks[OT_LINESYSTEM], 0x19c, 0x20, 0x20);    // LineSystem
    sb_Init2(&pMgr->m_ObjectBanks[OT_CONTAINER], sizeof(ContainerInstance), 0x20, 0x20);    // ContainerInstance

    if (bClient) {
        sb_Init2(&pMgr->m_ParticleBank, 0x30, 0x400, 0x400);
        sb_Init2(&pMgr->m_LineBank, 0x44, 0x40, 0x40);
    } else {
        sb_Init(&pMgr->m_ParticleBank, 0x30, 0x40);
        sb_Init(&pMgr->m_LineBank, 0x44, 0x40);
    }
    sb_Init2(&pMgr->m_AttachmentBank, 0x28, 0x10, 0x20);

    for (int i = 0; i < NUM_OBJECTTYPES; ++i) {
        dl_InitList(&pMgr->m_ObjectLists[i]);
    }

    pMgr->m_InternalLink.m_pData = pMgr;
    dl_Insert(&g_ObjectMgrs, &pMgr->m_InternalLink);
    return DE_OK;
}

DRESULT om_Term(ObjectMgr *pMgr)
{
    for (int i = 0; i < NUM_OBJECTTYPES; ++i) {
        ASSERT(pMgr->m_ObjectLists[i].m_Head.m_pNext == &pMgr->m_ObjectLists[i].m_Head);
        sb_Term(&pMgr->m_ObjectBanks[i]);
	}
    sb_Term(&pMgr->m_ParticleBank);
    sb_Term(&pMgr->m_LineBank);
	sb_Term(&pMgr->m_AttachmentBank);

    DLink *pNode = g_ObjectMgrs.m_pNext;
    for (; pNode != &g_ObjectMgrs; pNode = pNode->m_pNext) {
        if (pNode->m_pData == pMgr) {
            pNode->m_pPrev->m_pNext = pNode->m_pNext;
            pNode->m_pNext->m_pPrev = pNode->m_pPrev;
			break;
		}
	}
    return DE_OK;
}

// Allocates and initializes an object of the requested type (Client.exe 0x420e0, Server.dll 0x1aaab).
DRESULT om_CreateObject(ObjectMgr *pMgr, ObjectCreateStruct *pStruct, DObject **ppObject)
{
    *ppObject = 0;
    unsigned short objectType = pStruct->m_ObjectType;
    if (objectType >= NUM_OBJECTTYPES)
        RETURN_ERROR_PARAM(1, om_CreateObject, DE_ERROR, pStruct->m_Filename);
    DObject *pObject = (DObject *)sb_Allocate(&pMgr->m_ObjectBanks[objectType]);
    dl_TieOff(&pObject->m_WTLink);
    dl_TieOff(&pObject->m_NodeLink);
    obj_InitializeObjectNode(pObject);
    pObject->m_Flags = pStruct->m_Flags;
    pObject->m_UserFlags = 0;
    pObject->m_ColorR = pObject->m_ColorG = pObject->m_ColorB = 0;
    pObject->m_ColorA = 0xff;
    pObject->m_Attachments = 0;
    VEC_COPY(pObject->m_Pos, pStruct->m_Pos);
    VEC_COPY(pObject->m_Rotation.m_Vec, pStruct->m_Rotation.m_Vec);
    pObject->m_Rotation.m_Spin = pStruct->m_Rotation.m_Spin;
    VEC_COPY(pObject->m_Scale, pStruct->m_Scale);
    pObject->m_Radius = 0.0f;
    pObject->m_ObjectID = INVALID_OBJECTID;
    pObject->m_WTFrameCode = g_OMCurFrameCode - 1;
    pObject->m_ObjectType = (char)objectType;
    pObject->m_pUserData = 0;
    VEC_INIT(pObject->m_Velocity);
    VEC_INIT(pObject->m_Acceleration);
    pObject->m_FrictionCoefficient = 5.0f;
    pObject->m_Mass = 30.0f;
    pObject->m_pStandingOn = 0;
    pObject->m_pNodeStandingOn = 0;
    VEC_INIT(pObject->m_MinBox);
    VEC_INIT(pObject->m_MaxBox);
    VEC_SET(pObject->m_Dims, 1.0f, 1.0f, 1.0f);
    dl_TieOff(&pObject->m_ObjectsStandingOn);
    pObject->m_StandingOnLink.m_pData = pObject;
    pObject->sd = 0;
    pObject->m_BPriority = 0;
    pObject->m_ForceIgnoreLimitSqr = 1000.0f * 1000.0f;
    pObject->m_InternalFlags = 0;
    pObject->m_ClientFlags = 0;
    pObject->cd.m_fMoveAccumulatedTime = 0.0f;
    pObject->cd.m_MovingLink.m_pData = pObject;
    dl_TieOff(&pObject->cd.m_MovingLink);
    pObject->cd.m_fRotAccumulatedTime = 0.0f;
    pObject->cd.m_RotatingLink.m_pData = pObject;
    dl_TieOff(&pObject->cd.m_RotatingLink);
    dl_AddHead(&pMgr->m_ObjectLists[objectType], &pObject->m_Link, pObject);
    g_ObjectInfos[objectType].m_InitFn(pMgr, pStruct, pObject);
    *ppObject = pObject;
    return DE_OK;
}

// Unlinks the object before calling its type-specific destructor (Client.exe 0x42330, Server.dll 0x1acd2).
DRESULT om_DestroyObject(ObjectMgr *pMgr, DObject *pObject)
{
    if (pObject->cd.m_fMoveAccumulatedTime != 0.0f)
        dl_Remove(&pObject->cd.m_MovingLink);
    if (pObject->cd.m_fRotAccumulatedTime != 0.0f)
        dl_Remove(&pObject->cd.m_RotatingLink);
    obj_RemoveNodeObjFromBsp(pObject);
    dl_RemoveAt(&pMgr->m_ObjectLists[pObject->m_ObjectType], &pObject->m_Link);
    if (pObject->m_ObjectType < NUM_OBJECTTYPES)
        g_ObjectInfos[pObject->m_ObjectType].m_TermFn(pMgr, pObject);
    sb_Free(&pMgr->m_ObjectBanks[pObject->m_ObjectType], pObject);
    return DE_OK;
}




// Shogo names this global g_OMCurFrameCode.

// Client.exe 0x42400, Server.dll 0x1ad8e.
DDWORD om_GetNumHiddenNodes(ModelInstance *pInstance)
{
    if (!pInstance->m_HiddenNodes)
        return 0;
    DBYTE *pCur = pInstance->m_HiddenNodes;
    while (*pCur != 0xff)
        ++pCur;
    return (DDWORD)(pCur - pInstance->m_HiddenNodes);
}

// Client.exe 0x42430, Server.dll 0x1adac.
BOOL om_IsModelNodeHidden(ModelInstance *pInstance, DDWORD iNode, DDWORD *pIndex)
{
    if (!pInstance->m_HiddenNodes)
        return FALSE;
    DBYTE *pCur = pInstance->m_HiddenNodes;
    while (*pCur != 0xff)
    {
        if (*pCur == (DBYTE)iNode)
        {
            *pIndex = (DDWORD)(pCur - pInstance->m_HiddenNodes);
            return TRUE;
        }
        ++pCur;
    }
    return FALSE;
}

DRESULT om_CreateAttachment(ObjectMgr *pMgr, DObject *pParent, WORD childID, int socket,
                            DVector *offset, DRotation *rotation, Attachment **outAttachment)
{
    Attachment *pAttachment = (Attachment *)sb_Allocate(&pMgr->m_AttachmentBank);
    if (pAttachment == 0) {
        return DE_ERROR;
    }
    pAttachment->m_pNext = pParent->m_Attachments;
    pParent->m_Attachments = pAttachment;
    pAttachment->m_nParentID = pParent->m_ObjectID;
    pAttachment->m_nChildID = childID;
    pAttachment->m_iSocket = socket;
    if (offset) {
        VEC_COPY(pAttachment->m_OffsetPos, *offset);
    }
    if (rotation) {
        pAttachment->m_OffsetRot.m_Vec.x = rotation->m_Vec.x;
        pAttachment->m_OffsetRot.m_Vec.y = rotation->m_Vec.y;
        pAttachment->m_OffsetRot.m_Vec.z = rotation->m_Vec.z;
        pAttachment->m_OffsetRot.m_Spin = rotation->m_Spin;
    } else {
        pAttachment->m_OffsetRot.m_Vec.z = 0.0f;
        pAttachment->m_OffsetRot.m_Vec.y = 0.0f;
        pAttachment->m_OffsetRot.m_Vec.x = 0.0f;
        pAttachment->m_OffsetRot.m_Spin = 1.0f;
	}
    if (outAttachment) {
        *outAttachment = pAttachment;
	}
    return DE_OK;
	}

// Client.exe 0x42530, Server.dll 0x1ae6e.
DRESULT om_RemoveAttachment(ObjectMgr *pMgr, DObject *pParent, Attachment *pAttachment)
{
    Attachment **ppPrev = &pParent->m_Attachments;
    Attachment *pCur = pParent->m_Attachments;
    while (pCur)
    {
        if (pCur == pAttachment)
        {
            *ppPrev = pCur->m_pNext;
            sb_Free(&pMgr->m_AttachmentBank, pAttachment);
            return DE_OK;
        }
        ppPrev = &pCur->m_pNext;
        pCur = pCur->m_pNext;
    }
    RETURN_ERROR(1, ServerDE::RemoveAttachment, DE_ERROR);
}

// Client.exe 0x425a0, Server.dll 0x1aed3.
// When the visit code wraps, clear it across all object managers.
D_WORD om_IncFrameCode(ObjectMgr *pMgr)
{
    if (++g_OMCurFrameCode == 0)
    {
        g_OMCurFrameCode = 1;
        for (DLink *pMgrLink = g_ObjectMgrs.m_pNext;
             pMgrLink != &g_ObjectMgrs;
             pMgrLink = pMgrLink->m_pNext)
        {
            ObjectMgr *pCurMgr = (ObjectMgr *)pMgrLink->m_pData;
            for (int type = 0; type < NUM_OBJECTTYPES; ++type)
            {
                DLink *pHead = &pCurMgr->m_ObjectLists[type].m_Head;
                for (DLink *pObjectLink = pHead->m_pNext;
                     pObjectLink != pHead;
                     pObjectLink = pObjectLink->m_pNext)
                {
                    ((DObject *)pObjectLink->m_pData)->m_WTFrameCode = 0;
                }
            }
        }
    }
    return g_OMCurFrameCode;
}

// Server.dll 0x1af2d. Shogo names this helper om_ClearSerializeIDs.
// Called before the save code assigns fresh object IDs.
void om_ClearSerializeIDs(ObjectMgr *pMgr)
{
    for (int type = 0; type < NUM_OBJECTTYPES; ++type)
    {
        DLink *pHead = &pMgr->m_ObjectLists[type].m_Head;
        for (DLink *pLink = pHead->m_pNext; pLink != pHead; pLink = pLink->m_pNext)
            ((DObject *)pLink->m_pData)->m_SerializeID = 0xFFFF;
    }
}
