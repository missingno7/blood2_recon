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
