#ifndef VISIT_PVS_H
#define VISIT_PVS_H

// Renderer visibility request and the world records it reads. Original file name unknown.
// Type and function names follow Shogo renderers. The renderer member names are OURS.
// Reconstructed source, not original Monolith source.
#include "r_bsp_node.h"
#include "r_world_bsp.h"
#include "r_object.h"

typedef struct LeafList_t
{
    WORD m_iPortal, m_ListSize;
    uint8 *m_pList;
} LeafList;

struct UserPortal_t
{
    char *m_pName;
    WORD m_Unknown04, m_Flags;
    WORD m_Index, m_Unknown0a;
    DVector m_Center;
    DVector m_Dims;                       // +0x18 half extents
};

#include "../../engine/world/world_leaf.h"

// The engine's record that links one object into one leaf (engine/objects/de_objects.cpp).
struct LeafLink
{
    DLink m_LeafLink;                     // Leaf_t::m_LeafLinks
    DLink m_ObjLink;
    DObject *m_pObject;
};

void DummyIterateObject(DObject *pObject, void *pUser);
void DummyIterateLeaf(Leaf_t *pLeaf, void *pUser);
void AddClientObjects(FastNode_t *pNode, DObject **&ppObjects, int &nObjects);
int DummyPortalTest(UserPortal_t *pPortal);

struct VisitPVSRequest
{
    VisitPVSRequest()
    {
        m_pViewLeaf = 0;
        m_pWorldBsp = 0;
        m_ObjectCB = DummyIterateObject;
        m_LeafCB = DummyIterateLeaf;
        m_AddObjects = AddClientObjects;
        m_PortalTest = DummyPortalTest;
        m_pUserData = 0;
    }
    Leaf_t *m_pViewLeaf;
    WorldBsp_t *m_pWorldBsp;
    void (*m_ObjectCB)(DObject *, void *);
    void (*m_LeafCB)(Leaf_t *, void *);
    void (*m_AddObjects)(FastNode_t *, DObject **&, int &);
    int (*m_PortalTest)(UserPortal_t *);
    void *m_pUserData;
    WORD m_FrameCode;
};

extern VisitPVSRequest *g_pVisitPVSRequest;

#endif
