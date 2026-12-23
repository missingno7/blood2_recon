// OURS: engine BSP visibility entry points. Original file name unknown.
#ifndef ENGINE_VISIT_PVS_H
#define ENGINE_VISIT_PVS_H


#include "bdefs.h"

class DObject;
struct FastNode_t;
struct Node_t;
struct UserPortal_t;

void AddClientObjects(FastNode_t *pNode, DObject **&ppObjects, int &nObjects);  // Server.dll 0x2b881.
void DummyIterateLeaf(struct Leaf_t *pLeaf, void *pUser);  // Empty body shared at Server.dll 0x25cdb.
void DummyIterateObject(DObject *pObject, void *pUser);  // Empty body shared at Server.dll 0x25cdb.
BOOL DummyPortalTest(struct UserPortal_t *pPortal);  // Shares the TRUE return at Server.dll 0x28de5.

#include "visit_pvs_request.h"

extern VisitPVSRequest *g_pVisitPVSRequest;

void VisitPVS(VisitPVSRequest *pRequest);

inline VisitPVSRequest::VisitPVSRequest()
{
    m_pViewLeaf = NULL;
    m_pWorldBsp = 0;
    m_ObjectCB = DummyIterateObject;
    m_LeafCB = DummyIterateLeaf;
    m_AddObjects = AddClientObjects;
    m_PortalTest = DummyPortalTest;
    m_pUserData = NULL;
}

#endif
