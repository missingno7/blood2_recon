// OURS: reconstructed declarations.
#ifndef ENGINE_VISIT_PVS_H
#define ENGINE_VISIT_PVS_H

// Engine declarations for visit_pvs.cpp.

#include "bdefs.h"

class DObject;
struct FastNode_t;
struct Node_t;
struct WorldPortal_t;

void AddClientObjects(FastNode_t *pNode, DObject **&ppObjects, int &nObjects);  // 0x2b881
void DummyIterateLeaf(struct Leaf_t *pLeaf, void *pUser);  // folded empty body (0x25cdb)
void DummyIterateObject(DObject *pObject, void *pUser);  // folded empty body (0x25cdb)
BOOL DummyPortalTest(struct UserPortal_t *pPortal);  // return TRUE (0x28de5, folded)

#endif
