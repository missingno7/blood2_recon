// OURS: reconstructed LT1 declarations.
#ifndef ENGINE_VISIT_PVS_REQUEST_H
#define ENGINE_VISIT_PVS_REQUEST_H

struct UserPortal_t;
typedef void (*VisitLeafFn)(struct Leaf_t *pLeaf, void *pUser);
typedef void (*AddObjectsFn)(FastNode_t *pNode, DObject** &pObjects, int &nObjects);

struct VisitPVSRequest
{
    VisitPVSRequest();

    Leaf_t           *m_pViewLeaf;                            // +0x00
    WorldBsp         *m_pWorldBsp;                            // +0x04
    void             (*m_ObjectCB)(DObject *pObject, void *pUser); // +0x08
    VisitLeafFn      m_LeafCB;                                // +0x0c
    AddObjectsFn     m_AddObjects;                            // +0x10
    BOOL             (*m_PortalTest)(UserPortal_t *pPortal);  // +0x14
    void             *m_pUserData;                            // +0x18
    D_WORD           m_FrameCode;                             // +0x1c (DObject::m_WTFrameCode of the objects added)
};

#endif
