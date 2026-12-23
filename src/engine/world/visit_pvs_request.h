// OURS: BSP visibility visit request. Original file name unknown.
#ifndef ENGINE_VISIT_PVS_REQUEST_H
#define ENGINE_VISIT_PVS_REQUEST_H

struct UserPortal_t;
typedef void (*VisitLeafFn)(struct Leaf_t *pLeaf, void *pUser);
typedef void (*AddObjectsFn)(FastNode_t *pNode, DObject** &pObjects, int &nObjects);

struct VisitPVSRequest
{
    VisitPVSRequest();

    Leaf_t           *m_pViewLeaf;
    WorldBsp         *m_pWorldBsp;
    void             (*m_ObjectCB)(DObject *pObject, void *pUser);
    VisitLeafFn      m_LeafCB;
    AddObjectsFn     m_AddObjects;
    BOOL             (*m_PortalTest)(UserPortal_t *pPortal);
    void             *m_pUserData;
    D_WORD           m_FrameCode;                             // Visit stamp assigned to collected objects.
};

#endif
