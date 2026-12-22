#ifndef VISIT_PVS_H
#define VISIT_PVS_H

// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// The visibility request and the world records its walk reads. Type and function names are those of Shogo's renderers
// (VisitPVS(VisitPVSRequest *), AddClientObjects(FastNode_t *, DObject **&, int &), DummyIterateLeaf(Leaf_t *, void *),
// r_IsPortalVisible(UserPortal_t *)); the member names follow the engine's copy of this unit
// (engine/world/visit_pvs.cpp) and are ours.
#include "r_bsp_node.h"
#include "r_object.h"
#include "r_world_bsp.h"

struct LeafList
{
    WORD m_PortalID, m_ListSize;
    uint8 *m_pList;
};

struct UserPortal_t
{
    char *m_pName;
    WORD m_Unknown04, m_Flags;
    WORD m_Index, m_Unknown0a;
    DVector m_Center;                     // +0x0c
    DVector m_Dims;                       // +0x18 half extents
};

struct Leaf_t
{
    DVector m_Center;
    float m_Radius;
    LeafList *m_pLeafLists;
    DLink m_ObjectList;                   // +0x14, LeafLinks
    WorldPoly_t **m_ppPolies;             // +0x20
    WORD m_nPolies;                       // +0x24
    WORD m_FrameCode;                     // +0x26
    // Name from surviving LT descendant de_world.h; original B2 spelling unproven.
    // Native software +0x28 supplies the maximum PVS distance; zero selects 65000.0f.
    float m_MaxVisDist;
    WORD m_nLeafLists, m_Unknown2e;       // +0x2c
};

// The engine's record that links one object into one leaf (engine/objects/de_objects.cpp).
struct LeafLink
{
    DLink m_LeafLink;                     // Leaf_t::m_ObjectList
    DLink m_ObjLink;
    DObject *m_pObject;                   // +0x18
};

struct FastNode_t
{
    DLink m_Objects;                      // +0x00, m_pData = DObject
    Node_t *m_pNode;                      // +0x0c
    FastNode_t *m_Sides[2];               // +0x10 back, front
};

void DummyIterateObject(DObject *pObject, void *pUser);
void DummyIterateLeaf(Leaf_t *pLeaf, void *pUser);
void AddClientObjects(FastNode_t *pNode, DObject **&ppObjects, int &nObjects);
static int DummyPortalTest(UserPortal_t *) { return 1; }

struct VisitPVSRequest
{
    VisitPVSRequest()
    {
        m_pViewNode = 0;
        m_pWorldBsp = 0;
        m_ObjectCallback = DummyIterateObject;
        m_LeafCallback = DummyIterateLeaf;
        m_AddObjects = AddClientObjects;
        m_PortalTest = DummyPortalTest;
        m_pUserData = 0;
    }
    Leaf_t *m_pViewNode;                  // +0x00
    WorldBsp_t *m_pWorldBsp;              // +0x04
    void (*m_ObjectCallback)(DObject *, void *);
    void (*m_LeafCallback)(Leaf_t *, void *);
    void (*m_AddObjects)(FastNode_t *, DObject **&, int &);
    int (*m_PortalTest)(UserPortal_t *);
    void *m_pUserData;                    // +0x18
    WORD m_VisitCode;                     // +0x1c
};

extern VisitPVSRequest *g_pVisitPVSRequest;

#endif
