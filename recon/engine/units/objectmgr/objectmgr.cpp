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

// RVA 0x418a0, 44 bytes. Target walks Attachment::m_pNext at +0x24,
// pushes each node onto StructBank's free-list at ObjectMgr+0x5c, then clears +0x34.
inline void om_FreeAttachments(ObjectMgr *pMgr, DObject *pObject)
{
    Attachment *pAttachment = pObject->m_Attachments;
    void **ppFree = (void **)(om_BankBytes(pMgr) + 0x5c);
    while (pAttachment)
    {
        Attachment *pNext = pAttachment->m_pNext;
        *(void **)pAttachment = *ppFree;
        *ppFree = pAttachment;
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
    om_Float(pObject, 0x170) = 0;
    om_Float(pObject, 0x174) = -0.707000017f;
    om_Float(pObject, 0x178) = 0.707000017f;
    om_Pointer(pObject, 0x128) = 0;
    trk_Init((AnimTracker *)(om_Bytes(pObject) + 0x12c), 0, 0);
    om_Pointer(pObject, 0x17c) = 0;
}

// RVA 0x41940, 40 bytes. Frees ModelInstance+0x17c when non-null, then BaseTerm.
void ModelTerm(ObjectMgr *pMgr, DObject *pObject)
{
    if (om_Pointer(pObject, 0x17c))
        dfree(om_Pointer(pObject, 0x17c));
    BaseTerm(pMgr, pObject);
}

// RVA 0x41970, 95 bytes. Native selects max of scale xyz and multiplies Model+0x30.
float ModelGetRadius(DObject *pObject)
{
    float scale = om_Max3(om_Float(pObject, 0x54), om_Float(pObject, 0x58), om_Float(pObject, 0x5c));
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
    pObject->m_ColorR = pObject->m_ColorG = pObject->m_ColorB = 0xff;
    om_Dword(pObject, 0x128) = 0;
    om_Dword(pObject, 0x12c) = 0;
    om_Dword(pObject, 0x130) = 0;
    om_Dword(pObject, 0x134) = 0;
    om_Dword(pObject, 0x138) = 0;
    om_Dword(pObject, 0x13c) = 0xffffffff;
    om_Pointer(pObject, 0x144) = pObject;
}

// RVA 0x41a60, 51 bytes. Native uses sqrt(131072.0) times max(scale.x, scale.y).
float SpriteGetRadius(DObject *pObject)
{
    return (float)sqrt(131072.0) * om_Max2(om_Float(pObject, 0x54), om_Float(pObject, 0x58));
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
    om_Float(pObject, 0x13c) = 1.57079637f;
    om_Float(pObject, 0x138) = 1.57079637f;
    om_Dword(pObject, 0x140) = 1;
    om_Dword(pObject, 0x144) = 0;
    om_Dword(pObject, 0x148) = 0;
    om_Dword(pObject, 0x14c) = 0;
}

// RVA 0x41b00, 206 bytes. Private offsets preserve the measured initialization stores;
// names of the particle-only fields remain unresolved.
void PSInit(ObjectMgr *pMgr, ObjectCreateStruct *, DObject *pObject)
{
    BYTE *p = om_Bytes(pObject);
    pObject->m_ColorR = pObject->m_ColorG = pObject->m_ColorB = 0xff;
    p[0x160] = p[0x161] = p[0x162] = 0xff;
    om_Float(pObject, 0x188) = 1.0f;
    om_Float(pObject, 0x198) = 1.0f;
    om_Dword(pObject, 0x15c) = 0;
    om_Float(pObject, 0x1ac) = 0;
    om_Dword(pObject, 0x158) = (DDWORD)(om_BankBytes(pMgr) + 0x0c);
    om_Float(pObject, 0x1a8) = 0;
    om_Float(pObject, 0x1a4) = 0;
    om_Float(pObject, 0x1b8) = 0;
    om_Float(pObject, 0x1b4) = 0;
    om_Float(pObject, 0x1b0) = 0;
    om_Float(pObject, 0x184) = 0;
    om_Float(pObject, 0x180) = 0;
    om_Float(pObject, 0x17c) = 0;
    om_Float(pObject, 0x194) = 0;
    om_Float(pObject, 0x190) = 0;
    om_Float(pObject, 0x18c) = 0;
    om_Float(pObject, 0x1c0) = 300.0f; // native 300.0f
    om_Float(pObject, 0x1bc) = -500.0f; // native -500.0f
    om_Dword(pObject, 0x1c4) = 0;
    om_Dword(pObject, 0x164) = 0;
    om_Dword(pObject, 0x154) = (DDWORD)(p + 0x128);
    om_Dword(pObject, 0x140) = (DDWORD)(p + 0x128);
    om_Dword(pObject, 0x19c) = 0;
    om_Dword(pObject, 0x1a0) = 0;
}

// RVA 0x41bd0, 136 bytes. Releases the particle-system nodes through the manager free-list.
void PSTerm(ObjectMgr *pMgr, DObject *pObject)
{
    BYTE *p = om_Bytes(pObject);
    BYTE *pSentinel = p + 0x128;
    BYTE *pNode = *(BYTE **)(p + 0x140);
    void **ppFree = (void **)(om_BankBytes(pMgr) + 0x24);
    om_Float(pObject, 0x1a4) = om_Float(pObject, 0x1a8) = om_Float(pObject, 0x1ac) = 9.99999993e+36f;
    om_Float(pObject, 0x1b0) = om_Float(pObject, 0x1b4) = om_Float(pObject, 0x1b8) = -9.99999993e+36f;
    om_Dword(pObject, 0x15c) = 0;
    while (pNode != pSentinel)
    {
        BYTE *pNext = *(BYTE **)(pNode + 0x18);
        *(void **)pNode = *ppFree;
        *ppFree = pNode;
        pNode = pNext;
    }
    om_Dword(pObject, 0x154) = (DDWORD)pSentinel;
    om_Dword(pObject, 0x140) = (DDWORD)pSentinel;
    om_Dword(pObject, 0x19c) = 0;
    BaseTerm(pMgr, pObject);
}

// RVA 0x41c60, 10 bytes.
DVector *PSGetCenter(DObject *pObject) { return (DVector *)(om_Bytes(pObject) + 0x17c); }

// RVA 0x41c70, 11 bytes.
float PSGetRadius(DObject *pObject) { return om_Float(pObject, 0x188); }

// RVA 0x41c80, 95 bytes. The +0x164 list head is self-linked in both directions.
void PGInit(ObjectMgr *, ObjectCreateStruct *, DObject *pObject)
{
    BYTE *p = om_Bytes(pObject);
    om_Float(pObject, 0x158) = 1.0f;
    om_Dword(pObject, 0x128) = 0;
    om_Dword(pObject, 0x12c) = 0;
    om_Dword(pObject, 0x130) = 0;
    om_Float(pObject, 0x150) = 0;
    om_Float(pObject, 0x14c) = 0;
    om_Float(pObject, 0x154) = 1.0f;
    om_Float(pObject, 0x148) = 0;
    om_Dword(pObject, 0x15c) = 0;
    om_Dword(pObject, 0x160) = 0;
    om_Dword(pObject, 0x174) = 0;
    om_Dword(pObject, 0x170) = 0;
    *(DDWORD *)(p + 0x164) = (DDWORD)(p + 0x164);
    *(DDWORD *)(p + 0x168) = (DDWORD)(p + 0x164);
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
    float x = (float)(om_Dword(pObject, 0x170) >> 1) * om_Float(pObject, 0x54);
    float y = 128.0f * om_Float(pObject, 0x58);
    float z = (float)(om_Dword(pObject, 0x174) >> 1) * om_Float(pObject, 0x5c);
    return (float)sqrt((double)(x*x + y*y + z*z)) + 1.0f;
}

// RVA 0x41db0, 104 bytes. pMgr+0x28 is stored as the line-system bank pointer.
void LSInit(ObjectMgr *pMgr, ObjectCreateStruct *, DObject *pObject)
{
    BYTE *p = om_Bytes(pObject);
    BYTE *pHead = p + 0x130;
    om_Dword(pObject, 0x16c) = (DDWORD)pHead;
    om_Dword(pObject, 0x170) = (DDWORD)pHead;
    om_Dword(pObject, 0x128) = (DDWORD)(om_BankBytes(pMgr) + 0x28);
    om_Float(pObject, 0x198) = 0;
    om_Dword(pObject, 0x12c) = 0;
    om_Float(pObject, 0x194) = 0;
    om_Float(pObject, 0x190) = 0;
    om_Float(pObject, 0x18c) = 0;
    om_Float(pObject, 0x17c) = 0;
    om_Float(pObject, 0x178) = 0;
    om_Float(pObject, 0x174) = 0;
    om_Float(pObject, 0x188) = 0;
    om_Float(pObject, 0x184) = 0;
    om_Float(pObject, 0x180) = 0;
}

// RVA 0x41e20, 86 bytes.
void LSTerm(ObjectMgr *pMgr, DObject *pObject)
{
    BYTE *p = om_Bytes(pObject);
    BYTE *pHead = p + 0x130;
    BYTE *pNode = *(BYTE **)(p + 0x170);
    BYTE *pBank = *(BYTE **)(p + 0x128);
    void **ppFree = (void **)(pBank + 0x18);
    while (pNode != pHead)
    {
        BYTE *pNext = *(BYTE **)(pNode + 0x40);
        *(void **)pNode = *ppFree;
        *ppFree = pNode;
        pNode = pNext;
    }
    om_Dword(pObject, 0x16c) = (DDWORD)pHead;
    om_Dword(pObject, 0x170) = (DDWORD)pHead;
    om_Dword(pObject, 0x128) = 0;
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

void BaseTerm(ObjectMgr *pMgr,DObject *pObject) { om_FreeAttachments(pMgr,pObject); }


// OURS table/global names reuse the already recovered ClientMgr/ClientShell API identity.
// Callback roles/names are corroborated by Shogo; exact historical table name is unknown.
typedef struct ObjectTypeFns_t {
 void *m_Fn0; void *m_Fn1;
 DVector *(*m_CenterFn)(DObject *); float (*m_RadiusFn)(DObject *);
} ObjectTypeFns;
void BaseInit(ObjectMgr *,ObjectCreateStruct *,DObject *) {}
ObjectTypeFns g_ObjectTypeFns[NUM_OBJECTTYPES] = {
 {(void *)BaseInit,(void *)BaseTerm,BaseGetCenter,BaseGetRadius},
 {(void *)ModelInit,(void *)ModelTerm,BaseGetCenter,ModelGetRadius},
 {(void *)WorldModelInit,(void *)BaseTerm,BaseGetCenter,WorldModelGetRadius},
 {(void *)SpriteInit,(void *)BaseTerm,BaseGetCenter,SpriteGetRadius},
 {(void *)LightInit,(void *)BaseTerm,BaseGetCenter,LightGetRadius},
 {(void *)CameraInit,(void *)BaseTerm,BaseGetCenter,BaseGetRadius},
 {(void *)PSInit,(void *)PSTerm,PSGetCenter,PSGetRadius},
 {(void *)PGInit,(void *)PGTerm,BaseGetCenter,PGGetRadius},
 {(void *)LSInit,(void *)LSTerm,LSGetCenter,LSGetRadius},
 {(void *)ContainerInit,(void *)BaseTerm,ContainerGetCenter,WorldModelGetRadius}
};

D_WORD g_ObjectFrameCode_OURS = 1;
extern D_WORD g_ObjectFrameCode_OURS; // OURS alias; native global VA differs by image and source name is unresolved.

typedef void (*OMTypeInitFn)(ObjectMgr *, ObjectCreateStruct *, DObject *);
typedef void (*OMTypeTermFn)(ObjectMgr *, DObject *);
static OMTypeInitFn om_TypeInitAt(int type)
{
    return (OMTypeInitFn)g_ObjectTypeFns[type].m_Fn0;
}
static OMTypeTermFn om_TypeTermAt(int type)
{
    return (OMTypeTermFn)g_ObjectTypeFns[type].m_Fn1;
}
static DWORD *om_DwordAt(DObject *pObject, DWORD offset)
{
    return (DWORD *)((BYTE *)pObject + offset);
}
static float *om_FloatAt(DObject *pObject, DWORD offset)
{
    return (float *)((BYTE *)pObject + offset);
}

// NATIVE GUIDED: Client.exe RVA 0x420e0 / 583 bytes; Server.dll RVA 0x1aaab / 551 bytes.
// The ObjectMgr argument is ECX/this in Client.exe and stack arg 1 in Server.dll.
DRESULT om_CreateObject(ObjectMgr *pMgr, ObjectCreateStruct *pStruct, DObject **ppObject)
{
    *ppObject = 0;
    unsigned short objectType = pStruct->m_ObjectType;
    if (objectType >= NUM_OBJECTTYPES)
    {
        RETURN_ERROR_PARAM(1, om_CreateObject, DE_ERROR, pStruct->m_Filename);
    }

    // Bank array stride 0x1c; source StructBank::Allocate is inlined in Client.exe
    // and calls the equivalent allocator in Server.dll. Native has no recoverable
    // null-result path after allocation (page-allocation failure is assumed fatal).
    StructBank *pBank = (StructBank *)((BYTE *)pMgr + 0x60 + objectType * 0x1c);
    DObject *pObject = (DObject *)sb_Allocate(pBank);
    BYTE *p = (BYTE *)pObject;
    DWORD zero = 0;

    // Common DObject state written by native before the type-specific initializer.
    *(DWORD *)(p + 0x00) = (DWORD)pObject;
    *(DWORD *)(p + 0x04) = (DWORD)pObject;
    *(DWORD *)(p + 0x0c) = (DWORD)(p + 0x0c); // embedded link at +0x0c: prev
    *(DWORD *)(p + 0x10) = (DWORD)(p + 0x0c); // embedded link at +0x0c: next
    *(DWORD *)(p + 0x14) = (DWORD)pObject;       // embedded link data
    *(DWORD *)(p + 0x18) = zero;
    *(DWORD *)(p + 0x28) = pStruct->m_Flags;
    *(DWORD *)(p + 0x2c) = zero;
    p[0x30] = p[0x31] = p[0x32] = 0;
    p[0x33] = 0xff;
    *(DWORD *)(p + 0x34) = zero;
    pObject->m_Pos = pStruct->m_Pos;
    pObject->m_Rotation = pStruct->m_Rotation;
    pObject->m_Scale = pStruct->m_Scale;

    *(float *)(p + 0x60) = zero;
    *(WORD  *)(p + 0x68) = 0xffff;
    // Native reads (without changing) the global world-tree/frame serial at Client
    // VA 0x4890d8 / Server VA 0x10049098, decrements it, and stores its low word.
    *(WORD  *)(p + 0x6c) = (WORD)(g_ObjectFrameCode_OURS - 1);
    p[0x6e] = (BYTE)objectType;
    p[0x6f] = 0;
    *(DWORD *)(p + 0x70) = zero;
    *(float *)(p + 0x74) = *(float *)(p + 0x78) = *(float *)(p + 0x7c) = zero;
    *(float *)(p + 0x80) = *(float *)(p + 0x84) = *(float *)(p + 0x88) = zero;
    *(float *)(p + 0x8c) = 5.0f;             // 5.0f
    *(float *)(p + 0x90) = 30.0f;             // 30.0f
    *(float *)(p + 0x94) = 1000000.0f;             // 1000000.0f
    *(DWORD *)(p + 0x98) = *(DWORD *)(p + 0x9c) = zero;
    *(float *)(p + 0xa0) = *(float *)(p + 0xa4) = *(float *)(p + 0xa8) = zero;
    *(float *)(p + 0xac) = *(float *)(p + 0xb0) = *(float *)(p + 0xb4) = zero;
    *(DVector *)(p + 0xb8) = DVector(1.0f,1.0f,1.0f);
    *(DWORD *)(p + 0xc4) = *(DWORD *)(p + 0xc8) = (DWORD)(p + 0xc4);
    // The +0xd0 DLink's data is self; native leaves its prev/next untouched here.
    *(DWORD *)(p + 0xd8) = (DWORD)pObject;
    *(DWORD *)(p + 0xdc) = zero;
    *(float *)(p + 0xe0) = zero;
    *(DWORD *)(p + 0xf0) = *(DWORD *)(p + 0xf4) = (DWORD)(p + 0xf0);
    *(DWORD *)(p + 0xf8) = (DWORD)pObject;
    *(float *)(p + 0xfc) = zero;
    *(DWORD *)(p + 0x110) = *(DWORD *)(p + 0x114) = (DWORD)(p + 0x110);
    *(DWORD *)(p + 0x118) = (DWORD)pObject;
    *(WORD  *)(p + 0x11c) = 0;
    *(DWORD *)(p + 0x124) = zero;

    // Native inserts the object's +0x1c DLink at the head of the per-type list,
    // writes m_pData=pObject, increments DList::m_nElements, then calls table slot 0.
    DList *pList = &pMgr->m_ObjectLists[objectType];
    dl_AddHead(pList, (DLink *)(p + 0x1c), pObject);
    om_TypeInitAt(objectType)(pMgr, pStruct, pObject);

    *ppObject = pObject;
    return DE_OK;
}

// NATIVE GUIDED: Client.exe RVA 0x42330 / 204 bytes; Server.dll RVA 0x1acd2 / 188 bytes.
DRESULT om_DestroyObject(ObjectMgr *pMgr, DObject *pObject)
{
    BYTE *p = (BYTE *)pObject;
    int objectType = (signed char)p[0x6e];

    // Unknown scalar gates are compared to native zero constants. Nonzero removes the
    // adjacent DLink; their field meanings are not established by this audit.
    if (*om_FloatAt(pObject, 0xe0) != 0.0f)
        dl_Remove((DLink *)(p + 0xf0));
    if (*om_FloatAt(pObject, 0xfc) != 0.0f)
        dl_Remove((DLink *)(p + 0x110));

    // obj_RemoveNodeObjFromBsp itself unlinks +0x18 when present and has the native
    // object-type-7 cleanup path. This target is in the existing source/API contract.
    obj_RemoveNodeObjFromBsp(pObject);

    // Remove from DList::m_Head; native decrements the list's +0 count.
    dl_Remove((DLink *)(p + 0x1c));
    --pMgr->m_ObjectLists[objectType].m_nElements;

    // Signed-type native guard exactly follows cmp type,10 / jge (no lower-bound check).
    if (objectType < NUM_OBJECTTYPES)
        om_TypeTermAt(objectType)(pMgr, pObject);

    // Push object to the matching StructBank freelist after the type-specific Term.
    StructBank *pBank = (StructBank *)((BYTE *)pMgr + 0x60 + objectType * 0x1c);
    *(DWORD *)p = *(DWORD *)((BYTE *)pBank + 0x18);
    *(DWORD *)((BYTE *)pBank + 0x18) = (DWORD)pObject;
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
    BYTE *pHiddenNodes = pInstance->m_HiddenNodes;
    if (!pHiddenNodes)
        return 0;

    BYTE *pEnd = pHiddenNodes;
    while (*pEnd != 0xff)
        ++pEnd;
    return (DDWORD)(pEnd - pHiddenNodes);
}

// Client.exe RVA 0x42430 / 62 bytes; Server.dll RVA 0x1adac / 47 bytes.
BOOL om_IsModelNodeHidden(ModelInstance *pInstance, DDWORD iNode, DDWORD *pIndex)
{
    BYTE *pHiddenNodes = pInstance->m_HiddenNodes;
    if (!pHiddenNodes)
        return FALSE;

    BYTE *pCur = pHiddenNodes;
    while (*pCur != 0xff)
    {
        if (*pCur == (BYTE)iNode)
        {
            *pIndex = (DDWORD)(pCur - pHiddenNodes);
            return TRUE;
        }
        ++pCur;
    }
    return FALSE;
}

// Client.exe RVA 0x42530 / 108 bytes; Server.dll RVA 0x1ae6e / 101 bytes.
DRESULT om_RemoveAttachment(ObjectMgr *pMgr, DObject *pParent, Attachment *pAttachment)
{
    Attachment **ppCur = &pParent->m_Attachments;
    while (*ppCur && *ppCur != pAttachment)
        ppCur = &(*ppCur)->m_pNext;

    if (!*ppCur)
        RETURN_ERROR(1, om_RemoveAttachment, DE_ERROR);

    *ppCur = pAttachment->m_pNext;
    ((StructLink *)pAttachment)->m_pSLNext = pMgr->m_AttachmentBank.m_FreeListHead;
    pMgr->m_AttachmentBank.m_FreeListHead = (StructLink *)pAttachment;
    return DE_OK;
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
