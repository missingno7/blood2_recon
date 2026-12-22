// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: objectmgr.cpp. Seed: AVP2-Reconstructed/Jupiter object manager, used for structural comparison only.
// Seed licence status: unclear; this file is our independently written LT1 hypothesis.
// Names/signatures: Shogo sibling symbols and Blood II return-error names. Layouts: recon/engine/LOG.md and servermgr_lt1.h.
#define __OBJECTMGR_IMPL__ // OURS: exposes the prediction and model fields used by the object factory.
#include "servermgr_lt1.h"
#include "objectmgr.h"
#include "animtracker.h"
#include "particle_system.h"
#include "object_type_fns.h"
#include "world_node.h"

// Sentinel for the list of object managers.
DLink g_ObjectMgrs = { &g_ObjectMgrs, &g_ObjectMgrs, 0 };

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

    DLink *pNode = &pMgr->m_InternalLink;
    pNode->m_pData = pMgr;
    dl_Insert(&g_ObjectMgrs, pNode);
    return DE_OK;
}

DRESULT om_Term(ObjectMgr *pMgr)
{
    StructBank *pBank = pMgr->m_ObjectBanks;
    for (int i = 0; i < NUM_OBJECTTYPES; ++i) {
        sb_Term(pBank);
        ++pBank;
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

#include "servermgr_lt1.h"
#include <math.h>

void BaseTerm(ObjectMgr *,DObject *);
struct Model_t;

// The camera and grid layouts used by the object callbacks.
#include "sprite_lt1.h"
#include "de_memory.h"
struct SharedTexture;
// Original CameraInstance_t name: Shogo and the existing ClientMgr source view.
typedef struct CameraInstance_t
{
    DObject m_Object;
    int m_Left, m_Top, m_Right, m_Bottom;
    float m_xFov, m_yFov;
    BOOL m_bFullScreen;
    DVector m_LightAdd;
} CameraInstance;
// PSParticle_t / ParticleSystem_t names: Shogo; DEParticle's released prefix.
// PolyGrid_t name: Shogo. Fields follow the same native layout as clientde_impl.
// The layout of objects/de_objects_lt1.h; the tracker is SpriteTracker_t (0x14).
typedef struct PolyGrid_t : public DObject
{
    char        *m_Data;            // +0x128 [ci_GetPolyGridInfo] (A)
    unsigned short *m_Indices;      // +0x12c (PGTerm)
    struct Sprite_t *m_pSprite;     // +0x130 [ci_SetPolyGridTexture] (A)
    BYTE        m_SpriteTracker[0x148 - 0x134];  // +0x134 SpriteTracker (A)
    SharedTexture *m_pEnvMap;       // +0x148 [ci_SetPolyGridEnvMap] (A)
    float       m_xPan;             // +0x14c [ci_Get/SetPolyGridTextureInfo] (A)
    float       m_yPan;             // +0x150 (A)
    float       m_xScale;           // +0x154 (A)
    float       m_yScale;           // +0x158 (A)
    DDWORD      m_nTris, m_nIndices; // +0x15c, +0x160 (PGInit)
    DLink       m_LeafLinks;        // +0x164 (PGInit, obj_RemovePolyGridFromLeaves)
    DDWORD      m_Width;            // +0x170 [ci_GetPolyGridInfo, ci_FitPolyGrid] (A)
    DDWORD      m_Height;           // +0x174 (A)
    PGColor     m_ColorTable[256];  // +0x178 native allocation size 0x1178; untouched by PGInit
} PolyGrid;
#include "line_system_lt1.h"


// Original helper name/API: Shogo ELF om_RemoveAttachments(ObjectMgr_t*, DObject*).
// Released sb_Free and the native Attachment/StructBank fields recover the same loop.
// Server native helper is RVA 0x1a367; Client inlines it into BaseTerm at 0x418a0.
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

// RVA 0x418d0, 8 bytes. Returns DObject::m_Pos at +0x38.
DVector *BaseGetCenter(DObject *pObject) { return &pObject->m_Pos; }

// RVA 0x418e0, 7 bytes. Read-only native constant at VA 0x47fc80 is 1.0f.
float BaseGetRadius(DObject *) { return 1.0f; }

// RVA 0x418f0, 76 bytes. OCS and manager are unused by the native body.
void ModelInit(ObjectMgr *, ObjectCreateStruct *, DObject *pObject)
{
    ModelInstance *pInstance = (ModelInstance *)pObject;
    pInstance->m_LightDirection_OURS.x = 0.0f;
    pInstance->m_LightDirection_OURS.y = -0.707000017f;
    pInstance->m_LightDirection_OURS.z = 0.707000017f;
    pInstance->m_pSkin = 0;
    trk_Init(&pInstance->m_AnimTracker, 0, 0);
    pInstance->m_HiddenNodes = 0;
}

// RVA 0x41940, 40 bytes. Frees ModelInstance+0x17c when non-null, then BaseTerm.
void ModelTerm(ObjectMgr *pMgr, DObject *pObject)
{
    if (((ModelInstance *)pObject)->m_HiddenNodes)
        dfree(((ModelInstance *)pObject)->m_HiddenNodes);
    BaseTerm(pMgr, pObject);
}

// Native selects max of scale xyz and multiplies Model+0x30.
// Released DMAX evaluates the nested scale expression again on its false branch;
// Shogo ELF and the AVP2 descendant corroborate that source form. Model radius is read from the measured +0x30 field.
float ModelGetRadius(DObject *pObject)
{
    float scale = DMAX(pObject->m_Scale.x, DMAX(pObject->m_Scale.y, pObject->m_Scale.z));
    Model_t *pModel = ((ModelInstance *)pObject)->m_AnimTracker.m_pModel;
    return scale * pModel->m_Radius;
}

// RVA 0x419d0, 15 bytes.
void WorldModelInit(ObjectMgr *, ObjectCreateStruct *, DObject *pObject)
{
    ((WorldModelInstance_t *)pObject)->m_pWorldData = 0;
}

// RVA 0x41a00, 19 bytes. Table shares this body for WorldModel and Container radius.
float WorldModelGetRadius(DObject *pObject)
{
    return ((WorldModelInstance_t *)pObject)->m_pWorldData->m_pWorldBsp->m_RootNode->m_Radius;
}

// RVA 0x41a20, 54 bytes.
void SpriteInit(ObjectMgr *, ObjectCreateStruct *, DObject *pObject)
{
    SpriteInstance *pInstance = (SpriteInstance *)pObject;
    pObject->m_ColorR = pObject->m_ColorG = pObject->m_ColorB = 0xff;
    memset(&pInstance->m_SpriteTracker, 0, sizeof(pInstance->m_SpriteTracker));
    pInstance->m_ClipperPoly = INVALID_HPOLY;
    pInstance->m_SCImpl.m_pSprite = pInstance;
}

// RVA 0x41a60, 51 bytes. Native uses sqrt(131072.0) times max(scale.x, scale.y).
float SpriteGetRadius(DObject *pObject)
{
    float baseMax;
    baseMax = (float)sqrt(256*256 + 256*256);
    return baseMax * DMAX(pObject->m_Scale.x, pObject->m_Scale.y);
}

// RVA 0x41aa0, 15 bytes. The native stores IEEE-754 100.0f at +0x128.
void LightInit(ObjectMgr *, ObjectCreateStruct *, DObject *pObject)
{
    ((DynamicLight *)pObject)->m_LightRadius = 100.0f;
}

// RVA 0x41ab0, 11 bytes.
float LightGetRadius(DObject *pObject) { return ((DynamicLight *)pObject)->m_LightRadius; }

// RVA 0x41ac0, 52 bytes. Two half-pi values, unit zoom, remaining words zero.
void CameraInit(ObjectMgr *, ObjectCreateStruct *, DObject *pObject)
{
    CameraInstance *pCamera = (CameraInstance *)pObject;
    pCamera->m_bFullScreen = TRUE;
    pCamera->m_xFov = pCamera->m_yFov = 1.57079637f;
    pCamera->m_LightAdd.x = 0.0f;
    pCamera->m_LightAdd.y = 0.0f;
    pCamera->m_LightAdd.z = 0.0f;
}

// Original Shogo PSInit source groups recovered from its ELF instructions:
// bounds/center/radii, resource/bank fields, colors, then particle sentinel/counts.
// Names follow the descendant; LT1 names remain hypotheses where not corroborated.
void PSInit(ObjectMgr *pMgr, ObjectCreateStruct *, DObject *pObject)
{
    ParticleSystem *pSystem = (ParticleSystem *)pObject;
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

// Original Shogo PSTerm calls sb_Free on the particle bank, VEC_SET initializes
// independent bounds components, and the particle sentinel is tied off afterward.
void PSTerm(ObjectMgr *pMgr, DObject *pObject)
{
    ParticleSystem *pSystem = (ParticleSystem *)pObject;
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

// RVA 0x41c60, 10 bytes.
DVector *PSGetCenter(DObject *pObject) { return &((ParticleSystem *)pObject)->m_SystemCenter; }

// RVA 0x41c70, 11 bytes.
float PSGetRadius(DObject *pObject) { return ((ParticleSystem *)pObject)->m_SystemRadius; }

// RVA 0x41c80, 95 bytes. The +0x164 list head is self-linked in both directions.
void PGInit(ObjectMgr *, ObjectCreateStruct *, DObject *pObject)
{
    PolyGrid *pGrid = (PolyGrid *)pObject;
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

// RVA 0x41ce0, 79 bytes. Native frees both auxiliary pointers and then BaseTerm.
void PGTerm(ObjectMgr *pMgr, DObject *pObject)
{
    if (((PolyGrid *)pObject)->m_Data) { dfree(((PolyGrid *)pObject)->m_Data); ((PolyGrid *)pObject)->m_Data = 0; }
    if (((PolyGrid *)pObject)->m_Indices) { dfree(((PolyGrid *)pObject)->m_Indices); ((PolyGrid *)pObject)->m_Indices = 0; }
    BaseTerm(pMgr, pObject);
}

// RVA 0x41d30, 114 bytes. Native computes the scaled half-diagonal and adds one unit.
float PGGetRadius(DObject *pObject)
{
    DVector vDims;

    vDims.x = (float)(((PolyGrid *)pObject)->m_Width >> 1) * pObject->m_Scale.x;
    vDims.y = pObject->m_Scale.y * 128.0f;
    vDims.z = (float)(((PolyGrid *)pObject)->m_Height >> 1) * pObject->m_Scale.z;
    return VEC_MAG(vDims) + 1.0f;
}

// RVA 0x41db0, 104 bytes. pMgr+0x28 is stored as the line-system bank pointer.
void LSInit(ObjectMgr *pMgr, ObjectCreateStruct *, DObject *pObject)
{
    LineSystem *pSystem = (LineSystem *)pObject;
    pSystem->m_LineHead.m_pNext = pSystem->m_LineHead.m_pPrev = &pSystem->m_LineHead;
    pSystem->m_pLineBank = &pMgr->m_LineBank;
    pSystem->m_SystemRadius = 0.0f;
    pSystem->m_bChanged = FALSE;
    VEC_INIT(pSystem->m_SystemCenter);
    VEC_INIT(pSystem->m_MinPos);
    VEC_INIT(pSystem->m_MaxPos);
}

// RVA 0x41e20, 86 bytes.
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

// RVA 0x41e80, 10 bytes.
DVector *LSGetCenter(DObject *pObject) { return &((LineSystem *)pObject)->m_SystemCenter; }

// RVA 0x41e90, 11 bytes.
float LSGetRadius(DObject *pObject) { return ((LineSystem *)pObject)->m_SystemRadius; }

// RVA 0x41ea0, 30 bytes. Copies OCS word +0x30 to object word +0x1ac.
void ContainerInit(ObjectMgr *, ObjectCreateStruct *pStruct, DObject *pObject)
{
    ((ContainerInstance *)pObject)->m_pWorldData = 0;
    ((ContainerInstance *)pObject)->m_ContainerCode = pStruct->m_ContainerCode;
}

// RVA 0x419e0, 19 bytes. Native follows +0x128 -> first pointer -> +0x44 -> +0x18.
DVector *ContainerGetCenter(DObject *pObject)
{
    return &((ContainerInstance *)pObject)->m_pWorldData->m_pWorldBsp->m_RootNode->m_Center;
}

void BaseTerm(ObjectMgr *pMgr,DObject *pObject) { om_RemoveAttachments(pMgr,pObject); }


// Shogo ELF om_CreateObject references g_ObjectInfos for the type callbacks.
void BaseInit(ObjectMgr *,ObjectCreateStruct *,DObject *) {}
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

D_WORD g_OMCurFrameCode = 1;

typedef void (*OMTypeInitFn)(ObjectMgr *, ObjectCreateStruct *, DObject *);
typedef void (*OMTypeTermFn)(ObjectMgr *, DObject *);
static OMTypeInitFn om_TypeInitAt(int type)
{
    return (OMTypeInitFn)g_ObjectInfos[type].m_InitFn;
}


// Original Shogo obj_InitializeObjectNode(DObject*) weak helper: clear BSP links,
// set node-link data (+0x14)=self and tie off the WT link; original factory uses it.
inline void obj_InitializeObjectNode(DObject *pObject)
{
    pObject->m_pBspLinks = 0;
    pObject->m_NodeLink.m_pData = pObject;
    dl_TieOff(&pObject->m_WTLink);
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




// Native frame-code globals are Client VA 0x4890d8 and Server VA 0x10049098.
// Shogo ELF om_IncFrameCode names the global g_OMCurFrameCode.

// Client.exe RVA 0x42400 / 36 bytes; Server.dll RVA 0x1ad8e / 30 bytes.
DDWORD om_GetNumHiddenNodes(ModelInstance *pInstance)
{
    if (!pInstance->m_HiddenNodes)
        return 0;
    DBYTE *pCur = pInstance->m_HiddenNodes;
    while (*pCur != 0xff)
        ++pCur;
    return (DDWORD)(pCur - pInstance->m_HiddenNodes);
}

// Client.exe RVA 0x42430 / 62 bytes; Server.dll RVA 0x1adac / 47 bytes.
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

// Client.exe RVA 0x42530 / 108 bytes; Server.dll RVA 0x1ae6e / 101 bytes.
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

// Client.exe RVA 0x425a0 / 99 bytes; Server.dll RVA 0x1aed3 / 90 bytes.
// Native ignores pMgr and uses the global ObjectMgr registry to clear stale visit codes on wrap.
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
                DList *pList = &pCurMgr->m_ObjectLists[type];
                for (DLink *pObjectLink = pList->m_Head.m_pNext;
                     pObjectLink != &pList->m_Head;
                     pObjectLink = pObjectLink->m_pNext)
                {
                    DObject *pObject = (DObject *)pObjectLink->m_pData;
                    pObject->m_WTFrameCode = 0;
                }
            }
        }
    }
    return g_OMCurFrameCode;
}

// Native Server.dll 0x1af2d; Shogo Linux om_ClearSerializeIDs__FP11ObjectMgr_t follows om_IncFrameCode.
// Called by game_serialize.cpp before numbering the objects; 0xFFFF is its INVALID_SERIALIZEID.
void om_ClearSerializeIDs(ObjectMgr *pMgr)
{
    for (int type = 0; type < NUM_OBJECTTYPES; ++type)
    {
        DList *pList = &pMgr->m_ObjectLists[type];
        for (DLink *pLink = pList->m_Head.m_pNext; pLink != &pList->m_Head; pLink = pLink->m_pNext)
            ((DObject *)pLink->m_pData)->m_SerializeID = 0xFFFF;
    }
}
