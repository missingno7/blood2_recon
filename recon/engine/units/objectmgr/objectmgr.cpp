// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: objectmgr.cpp. Seed: AVP2-Reconstructed/Jupiter object manager, used for structural comparison only.
// Seed licence status: unclear; this file is our independently written LT1 hypothesis.
// Names/signatures: Shogo sibling symbols and Blood II return-error names. Layouts: recon/engine/LOG.md and servermgr_lt1.h.
// Verification: full strict Server.dll and Client.exe builds; om_Term is strict in both images (wave 6).
#include "servermgr_lt1.h"

// OURS: retail data has two self-linked pointers and a null data field; the target initializes a DLink sentinel.
DLink g_ObjectMgrs = { &g_ObjectMgrs, &g_ObjectMgrs, 0 };

DRESULT om_Init(ObjectMgr *pMgr, BOOL bClient)
{
    sb_Init2((StructBank *)((BYTE *)pMgr + 0x60), 0x128, 0x20, 0x20);
    sb_Init2((StructBank *)((BYTE *)pMgr + 0x7c), 0x180, 0x20, 0x100);
    sb_Init2((StructBank *)((BYTE *)pMgr + 0x98), 0x1ac, 0x20, 0x20);
    sb_Init2((StructBank *)((BYTE *)pMgr + 0xb4), 0x148, 0x20, 0x80);
    sb_Init2((StructBank *)((BYTE *)pMgr + 0xd0), 0x12c, 0x20, 0x20);
    sb_Init2((StructBank *)((BYTE *)pMgr + 0xec), 0x150, 0x20, 0x20);
    sb_Init2((StructBank *)((BYTE *)pMgr + 0x108), 0x1c8, 0x20, 0x20);
    sb_Init2((StructBank *)((BYTE *)pMgr + 0x124), 0x1178, 0x20, 0x20);
    sb_Init2((StructBank *)((BYTE *)pMgr + 0x140), 0x19c, 0x20, 0x20);
    sb_Init2((StructBank *)((BYTE *)pMgr + 0x15c), 0x1b0, 0x20, 0x20);

    if (bClient) {
        sb_Init2((StructBank *)((BYTE *)pMgr + 0x0c), 0x30, 0x400, 0x400);
        sb_Init2((StructBank *)((BYTE *)pMgr + 0x28), 0x44, 0x40, 0x40);
    } else {
        sb_Init((StructBank *)((BYTE *)pMgr + 0x0c), 0x30, 0x40);
        sb_Init((StructBank *)((BYTE *)pMgr + 0x28), 0x44, 0x40);
}
    sb_Init2(&pMgr->m_AttachmentBank, 0x28, 0x10, 0x20);

    for (int i = 0; i < NUM_OBJECTTYPES; ++i) {
		dl_InitList(&pMgr->m_ObjectLists[i]);
	}

    DLink *pNode = (DLink *)pMgr;
    pNode->m_pData = pMgr;
    dl_Insert(&g_ObjectMgrs, pNode);
    return DE_OK;
}

DRESULT om_Term(ObjectMgr *pMgr)
{
    StructBank *pBank = (StructBank *)((BYTE *)pMgr + 0x60);
    for (int i = 0; i < NUM_OBJECTTYPES; ++i) {
        sb_Term(pBank);
        pBank = (StructBank *)((BYTE *)pBank + 0x1c);
	}
    sb_Term((StructBank *)((BYTE *)pMgr + 0x0c));
    sb_Term((StructBank *)((BYTE *)pMgr + 0x28));
	sb_Term(&pMgr->m_AttachmentBank);

    DLink *pNode = g_ObjectMgrs.m_pNext;
    for (; pNode != &g_ObjectMgrs; pNode = pNode->m_pNext) {
        if (pNode->m_pData == pMgr) {
            pNode->m_pPrev->m_pNext = pNode->m_pNext;
            pNode->m_pNext->m_pPrev = pNode->m_pPrev;
			break;
		}
	}
    return 0;
}

DRESULT om_CreateAttachment(ObjectMgr *pMgr, DObject *pParent, WORD childID, int socket,
                            DVector *offset, DRotation *rotation, Attachment * *outAttachment)
{
    Attachment *pAttachment = (Attachment *)sb_Allocate(&pMgr->m_AttachmentBank);
    if (pAttachment == 0) {
        return 1;
	}
	pAttachment->m_pNext = pParent->m_Attachments;
	pParent->m_Attachments = pAttachment;
	pAttachment->m_nParentID = pParent->m_ObjectID;
    pAttachment->m_nChildID = childID;
    pAttachment->m_iSocket = socket;
    if (offset) {
        pAttachment->m_OffsetPos.x = offset->x;
        pAttachment->m_OffsetPos.y = offset->y;
        pAttachment->m_OffsetPos.z = offset->z;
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

// Native callback/factory source closure. Names/offset helper labels OURS.
#include "servermgr_lt1.h"
#include <math.h>

void BaseTerm(ObjectMgr *,DObject *);
struct Model_t;
extern void trk_Init(AnimTracker *, Model_t *, DDWORD);
extern void dfree(void *);

// OURS local concrete object views. C-style containment, offsets and initializer
// operations are corroborated by B2.1 and Shogo ELF; member names follow the
// AVP2 descendant where applicable. They do not refine any shared header.
#include "sprite_lt1.h"
struct SharedTexture;
struct ObjectMgrBanksView_OURS
{
    DLink m_InternalLink;
    StructBank m_ParticleBank;
    StructBank m_LineBank;
    StructBank m_AttachmentBank;
    StructBank m_ObjectBanks_OURS[NUM_OBJECTTYPES]; // Native array at +0x60, stride0x1c.
    DList m_ObjectLists[NUM_OBJECTTYPES];
};
struct ObjectModelInitView_OURS
{
    DObject m_Object;
    SharedTexture *m_pSkin;
    AnimTracker m_AnimTracker;
    DVector m_LightDirection_OURS; // +0x170; direction meaning/name remains uncertain.
    DBYTE *m_HiddenNodes;
};
struct ObjectSpriteInitView_OURS;
struct ObjectSpriteControlView_OURS
{
    void *m_VTable_OURS; // +0x140 is not initialized by this native callback.
    ObjectSpriteInitView_OURS *m_pSprite;
};
struct ObjectSpriteInitView_OURS
{
    DObject m_Object;
    SpriteTracker_t m_SpriteTracker;
    HPOLY m_ClipperPoly;
    ObjectSpriteControlView_OURS m_SCImpl;
};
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
typedef struct PSParticle_t
{
    DVector m_Velocity;
    DVector m_Color;
    struct PSParticle_t *m_pNext;
    DVector m_Pos;
    float m_Lifetime;
    struct PSParticle_t *m_pPrev;
} PSParticle;
typedef struct ParticleSystem_t
{
    DObject m_Object;
    PSParticle m_ParticleHead;
    StructBank *m_pParticleBank;
    SharedTexture *m_pCurTexture;
    DBYTE m_SoftwareR, m_SoftwareG, m_SoftwareB, m_Padding;
    Sprite_t *m_pSprite;
    SpriteTracker_t m_SpriteTracker;
    DVector m_SystemCenter;
    float m_SystemRadius;
    DVector m_OldCenter;
    float m_OldRadius;
    DDWORD m_nParticles, m_nChangedParticles;
    DVector m_MinPos, m_MaxPos;
    float m_GravityAccel;
    float m_ParticleRadius;
    DDWORD m_PSFlags; // OURS name; actual flag role established by SetupParticleSystem.
} ParticleSystem;
// PolyGrid_t name: Shogo. Fields follow the same native layout as clientde_impl.
typedef struct PolyGrid_t
{
    DObject m_Object;
    char *m_Data;
    unsigned short *m_Indices;
    Sprite_t *m_pSprite;
    SpriteTracker_t m_SpriteTracker;
    SharedTexture *m_pEnvMap;
    float m_xPan, m_yPan, m_xScale, m_yScale;
    DDWORD m_nTris, m_nIndices;
    DLink m_LeafLinks;
    DDWORD m_Width, m_Height;
    PGColor m_ColorTable[256]; // Native allocation size 0x1178; untouched by PGInit.
} PolyGrid;
// LineSystem_t follows Shogo naming; LSLine_t tag spelling is OURS after the
// descendant LSLine. Point/prev/next fields and 0x44-byte size are native-measured.
struct LineSystem_t;
struct LSLinePt_OURS { DVector m_Pos; float r, g, b, a; };
typedef struct LSLine_t
{
    LSLinePt_OURS m_Points[2];
    LineSystem_t *m_pSystem;
    LSLine_t *m_pPrev, *m_pNext;
} LSLine;
typedef struct LineSystem_t
{
    DObject m_Object;
    StructBank *m_pLineBank;
    BOOL m_bChanged;
    LSLine m_LineHead;
    DVector m_MinPos, m_MaxPos, m_SystemCenter;
    float m_SystemRadius;
} LineSystem;


// OURS full consumed DObject view. Known fields follow servermgr_lt1.h; the
// interpolation subobject is the existing predict.cpp ClientPredictionData layout.
// Unknown +0x0c/+0x1c link names remain OURS. No shared DObject declaration changes.
struct ObjectPredictionFields_OURS
{
    float m_fMoveAccumulatedTime;
    DVector m_LastUpdatePosServer;
    DLink m_MovingLink;
    float m_fRotAccumulatedTime;
    DRotation m_rLastUpdateRotServer;
    DLink m_RotatingLink;
};
struct ObjectLifecycleView_OURS
{
    DLink m_WTLink;
    DLink m_NodeLink_OURS;
    void *m_pBspLinks;
    DLink m_ObjectLink_OURS;
    DDWORD m_Flags, m_UserFlags;
    DBYTE m_ColorR, m_ColorG, m_ColorB, m_ColorA;
    Attachment *m_Attachments;
    DVector m_Pos;
    DRotation m_Rotation;
    DVector m_Scale;
    float m_Radius, m_Unk64_OURS;
    WORD m_ObjectID, m_SerializeID, m_WTFrameCode;
    char m_ObjectType;
    DBYTE m_BPriority;
    void *m_pUserData;
    DVector m_Velocity, m_Acceleration;
    float m_FrictionCoefficient, m_Mass, m_ForceIgnoreLimitSqr;
    DObject *m_pStandingOn;
    Node_t *m_pNodeStandingOn;
    DVector m_MinBox, m_MaxBox, m_Dims;
    DLink m_ObjectsStandingOn, m_StandingOnLink;
    DDWORD m_InternalFlags;
    ObjectPredictionFields_OURS cd;
    WORD m_ClientFlags;
    BYTE m_Unk11E_OURS[6];
    SObjData *sd;
};

inline BYTE *om_Bytes(DObject *pObject) { return (BYTE *)pObject; }
inline BYTE *om_BankBytes(ObjectMgr *pMgr) { return (BYTE *)pMgr; }
inline DDWORD &om_Dword(DObject *pObject, DDWORD offset)
{
    return *(DDWORD *)(om_Bytes(pObject) + offset);
}
inline float &om_Float(DObject *pObject, DDWORD offset)
{
    return *(float *)(om_Bytes(pObject) + offset);
}
inline void *&om_Pointer(DObject *pObject, DDWORD offset)
{
    return *(void **)(om_Bytes(pObject) + offset);
}
inline float om_Max3(float x, float y, float z)
{
    float v = y > z ? y : z;
    return x > v ? x : v;
}
inline float om_Max2(float x, float y)
{
    return x > y ? x : y;
}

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
    ObjectModelInitView_OURS *pInstance = (ObjectModelInitView_OURS *)pObject;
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
    if (om_Pointer(pObject, 0x17c))
        dfree(om_Pointer(pObject, 0x17c));
    BaseTerm(pMgr, pObject);
}

// Native selects max of scale xyz and multiplies Model+0x30.
// Released DMAX evaluates the nested scale expression again on its false branch;
// Shogo ELF and the AVP2 descendant corroborate that source form. Model radius name is unresolved here.
float ModelGetRadius(DObject *pObject)
{
    float scale = DMAX(pObject->m_Scale.x, DMAX(pObject->m_Scale.y, pObject->m_Scale.z));
    Model_t *pModel = *(Model_t **)(om_Bytes(pObject) + 0x140);
    return scale * *(float *)((BYTE *)pModel + 0x30);
}

// RVA 0x419d0, 15 bytes.
void WorldModelInit(ObjectMgr *, ObjectCreateStruct *, DObject *pObject)
{
    om_Dword(pObject, 0x128) = 0;
}

// RVA 0x41a00, 19 bytes. Table shares this body for WorldModel and Container radius.
float WorldModelGetRadius(DObject *pObject)
{
    BYTE *pData = *(BYTE **)(om_Bytes(pObject) + 0x128);
    BYTE *pWorldData = *(BYTE **)(*(BYTE **)pData + 0x44);
    return *(float *)(pWorldData + 0x24);
}

// RVA 0x41a20, 54 bytes.
void SpriteInit(ObjectMgr *, ObjectCreateStruct *, DObject *pObject)
{
    ObjectSpriteInitView_OURS *pInstance = (ObjectSpriteInitView_OURS *)pObject;
    pObject->m_ColorR = pObject->m_ColorG = pObject->m_ColorB = 0xff;
    memset(&pInstance->m_SpriteTracker, 0, sizeof(pInstance->m_SpriteTracker));
    pInstance->m_ClipperPoly = 0xffffffff;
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
    om_Float(pObject, 0x128) = 100.0f;
}

// RVA 0x41ab0, 11 bytes.
float LightGetRadius(DObject *pObject) { return om_Float(pObject, 0x128); }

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
    pSystem->m_pParticleBank = &((ObjectMgrBanksView_OURS *)pMgr)->m_ParticleBank;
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
    PSParticle *pCur = pSystem->m_ParticleHead.m_pNext;
    while (pCur != &pSystem->m_ParticleHead)
    {
        PSParticle *pNext = pCur->m_pNext;
        sb_Free(&((ObjectMgrBanksView_OURS *)pMgr)->m_ParticleBank, pCur);
        pCur = pNext;
    }
    pSystem->m_ParticleHead.m_pNext = pSystem->m_ParticleHead.m_pPrev = &pSystem->m_ParticleHead;
    pSystem->m_nParticles = 0;
    BaseTerm(pMgr, pObject);
}

// RVA 0x41c60, 10 bytes.
DVector *PSGetCenter(DObject *pObject) { return (DVector *)(om_Bytes(pObject) + 0x17c); }

// RVA 0x41c70, 11 bytes.
float PSGetRadius(DObject *pObject) { return om_Float(pObject, 0x188); }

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
    if (om_Pointer(pObject, 0x128)) { dfree(om_Pointer(pObject, 0x128)); om_Pointer(pObject, 0x128) = 0; }
    if (om_Pointer(pObject, 0x12c)) { dfree(om_Pointer(pObject, 0x12c)); om_Pointer(pObject, 0x12c) = 0; }
    BaseTerm(pMgr, pObject);
}

// RVA 0x41d30, 114 bytes. Native computes the scaled half-diagonal and adds one unit.
float PGGetRadius(DObject *pObject)
{
    DVector vDims;

    vDims.x = (float)(om_Dword(pObject, 0x170) >> 1) * om_Float(pObject, 0x54);
    vDims.y = om_Float(pObject, 0x58) * 128.0f;
    vDims.z = (float)(om_Dword(pObject, 0x174) >> 1) * om_Float(pObject, 0x5c);
    return VEC_MAG(vDims) + 1.0f;
}

// RVA 0x41db0, 104 bytes. pMgr+0x28 is stored as the line-system bank pointer.
void LSInit(ObjectMgr *pMgr, ObjectCreateStruct *, DObject *pObject)
{
    LineSystem *pSystem = (LineSystem *)pObject;
    pSystem->m_LineHead.m_pNext = pSystem->m_LineHead.m_pPrev = &pSystem->m_LineHead;
    pSystem->m_pLineBank = &((ObjectMgrBanksView_OURS *)pMgr)->m_LineBank;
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
DVector *LSGetCenter(DObject *pObject) { return (DVector *)(om_Bytes(pObject) + 0x18c); }

// RVA 0x41e90, 11 bytes.
float LSGetRadius(DObject *pObject) { return om_Float(pObject, 0x198); }

// RVA 0x41ea0, 30 bytes. Copies OCS word +0x30 to object word +0x1ac.
void ContainerInit(ObjectMgr *, ObjectCreateStruct *pStruct, DObject *pObject)
{
    om_Dword(pObject, 0x128) = 0;
    *(D_WORD *)(om_Bytes(pObject) + 0x1ac) = *(D_WORD *)((BYTE *)pStruct + 0x30);
}

// RVA 0x419e0, 19 bytes. Native follows +0x128 -> first pointer -> +0x44 -> +0x18.
DVector *ContainerGetCenter(DObject *pObject)
{
    BYTE *pData = *(BYTE **)(om_Bytes(pObject) + 0x128);
    BYTE *pInstance = *(BYTE **)pData;
    BYTE *pWorldData = *(BYTE **)(pInstance + 0x44);
    return (DVector *)(pWorldData + 0x18);
}

void BaseTerm(ObjectMgr *pMgr,DObject *pObject) { om_RemoveAttachments(pMgr,pObject); }


// OURS table/global names reuse the already recovered ClientMgr/ClientShell API identity.
// Callback roles/names are corroborated by Shogo; exact historical table name is unknown.
typedef struct ObjectTypeFns_t {
 void (*m_Fn0)(ObjectMgr *, ObjectCreateStruct *, DObject *);
 void (*m_Fn1)(ObjectMgr *, DObject *);
 DVector *(*m_CenterFn)(DObject *); float (*m_RadiusFn)(DObject *);
} ObjectTypeFns;
void BaseInit(ObjectMgr *,ObjectCreateStruct *,DObject *) {}
ObjectTypeFns g_ObjectTypeFns[NUM_OBJECTTYPES] = {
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

D_WORD g_ObjectFrameCode_OURS = 1;
extern D_WORD g_ObjectFrameCode_OURS; // OURS alias; native global VA differs by image and source name is unresolved.

typedef void (*OMTypeInitFn)(ObjectMgr *, ObjectCreateStruct *, DObject *);
typedef void (*OMTypeTermFn)(ObjectMgr *, DObject *);
static OMTypeInitFn om_TypeInitAt(int type)
{
    return (OMTypeInitFn)g_ObjectTypeFns[type].m_Fn0;
}

static DWORD *om_DwordAt(DObject *pObject, DWORD offset)
{
    return (DWORD *)((BYTE *)pObject + offset);
}


// Original Shogo obj_InitializeObjectNode(DObject*) weak helper: clear BSP links,
// set node-link data (+0x14)=self and tie off the WT link; original factory uses it.
inline void obj_InitializeObjectNode(DObject *pObject)
{
    ObjectLifecycleView_OURS *pView = (ObjectLifecycleView_OURS *)pObject;
    pView->m_pBspLinks = 0;
    pView->m_NodeLink_OURS.m_pData = pObject;
    dl_TieOff(&pView->m_WTLink);
}

// NATIVE GUIDED: Client.exe RVA 0x420e0 / 583 bytes; Server.dll RVA 0x1aaab / 551 bytes.
// Both images pass ObjectMgr on the stack; native Client ECX carries the object type.
DRESULT om_CreateObject(ObjectMgr *pMgr, ObjectCreateStruct *pStruct, DObject **ppObject)
{
    *ppObject = 0;
    unsigned short objectType = pStruct->m_ObjectType;
    if (objectType >= NUM_OBJECTTYPES)
        RETURN_ERROR_PARAM(1, om_CreateObject, DE_ERROR, pStruct->m_Filename);
    ObjectMgrBanksView_OURS *pMgrView = (ObjectMgrBanksView_OURS *)pMgr;
    DObject *pObject = (DObject *)sb_Allocate(&pMgrView->m_ObjectBanks_OURS[objectType]);
    ObjectLifecycleView_OURS *pView = (ObjectLifecycleView_OURS *)pObject;
    dl_TieOff(&pView->m_WTLink);
    dl_TieOff(&pView->m_NodeLink_OURS);
    obj_InitializeObjectNode(pObject);
    pView->m_Flags = pStruct->m_Flags;
    pView->m_UserFlags = 0;
    pView->m_ColorR = pView->m_ColorG = pView->m_ColorB = 0;
    pView->m_ColorA = 0xff;
    pView->m_Attachments = 0;
    VEC_COPY(pView->m_Pos, pStruct->m_Pos);
    VEC_COPY(pView->m_Rotation.m_Vec, pStruct->m_Rotation.m_Vec);
    pView->m_Rotation.m_Spin = pStruct->m_Rotation.m_Spin;
    VEC_COPY(pView->m_Scale, pStruct->m_Scale);
    pView->m_Radius = 0.0f;
    pView->m_ObjectID = 0xffff;
    pView->m_WTFrameCode = g_ObjectFrameCode_OURS - 1;
    pView->m_ObjectType = (char)objectType;
    pView->m_pUserData = 0;
    VEC_INIT(pView->m_Velocity);
    VEC_INIT(pView->m_Acceleration);
    pView->m_FrictionCoefficient = 5.0f;
    pView->m_Mass = 30.0f;
    pView->m_pStandingOn = 0;
    pView->m_pNodeStandingOn = 0;
    VEC_INIT(pView->m_MinBox);
    VEC_INIT(pView->m_MaxBox);
    VEC_SET(pView->m_Dims, 1.0f, 1.0f, 1.0f);
    dl_TieOff(&pView->m_ObjectsStandingOn);
    pView->m_StandingOnLink.m_pData = pObject;
    pView->sd = 0;
    pView->m_BPriority = 0;
    pView->m_ForceIgnoreLimitSqr = 1000.0f * 1000.0f;
    pView->m_InternalFlags = 0;
    pView->m_ClientFlags = 0;
    pView->cd.m_fMoveAccumulatedTime = 0.0f;
    pView->cd.m_MovingLink.m_pData = pObject;
    dl_TieOff(&pView->cd.m_MovingLink);
    pView->cd.m_fRotAccumulatedTime = 0.0f;
    pView->cd.m_RotatingLink.m_pData = pObject;
    dl_TieOff(&pView->cd.m_RotatingLink);
    dl_AddHead(&pMgrView->m_ObjectLists[objectType], &pView->m_ObjectLink_OURS, pObject);
    g_ObjectTypeFns[objectType].m_Fn0(pMgr, pStruct, pObject);
    *ppObject = pObject;
    return DE_OK;
}

// Original typed callback table, dl_RemoveAt and sb_Free interface: Shogo ELF.
// Prediction subobject fields follow existing predict.cpp and native gates/links.
// Object type is reloaded after callbacks, as in the original source.
// Native Client.exe0x42330/204 and Server.dll0x1acd2/188.
DRESULT om_DestroyObject(ObjectMgr *pMgr, DObject *pObject)
{
    ObjectLifecycleView_OURS *pView = (ObjectLifecycleView_OURS *)pObject;
    ObjectMgrBanksView_OURS *pMgrView = (ObjectMgrBanksView_OURS *)pMgr;
    if (pView->cd.m_fMoveAccumulatedTime != 0.0f)
        dl_Remove(&pView->cd.m_MovingLink);
    if (pView->cd.m_fRotAccumulatedTime != 0.0f)
        dl_Remove(&pView->cd.m_RotatingLink);
    obj_RemoveNodeObjFromBsp(pObject);
    dl_RemoveAt(&pMgrView->m_ObjectLists[pView->m_ObjectType], &pView->m_ObjectLink_OURS);
    if (pView->m_ObjectType < NUM_OBJECTTYPES)
        g_ObjectTypeFns[pView->m_ObjectType].m_Fn1(pMgr, pObject);
    sb_Free(&pMgrView->m_ObjectBanks_OURS[pView->m_ObjectType], pObject);
    return DE_OK;
}




// Native frame-code globals are Client VA 0x4890d8 and Server VA 0x10049098.
// The source-level global name is not established here; this is an explicitly OURS alias.
extern WORD g_ObjectFrameCode_OURS;
extern DLink g_ObjectMgrs;

// Client.exe RVA 0x42400 / 36 bytes; Server.dll RVA 0x1ad8e / 30 bytes.
// Exact released/native name: om_GetNumHiddenNodes (not om_GetNumModelHiddenNodes).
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
    if (++g_ObjectFrameCode_OURS == 0)
    {
        g_ObjectFrameCode_OURS = 1;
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
    return g_ObjectFrameCode_OURS;
}

// Native Server.dll 0x1af2d (43 bytes); Shogo Linux om_ClearSerializeIDs__FP11ObjectMgr_t follows om_IncFrameCode.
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
