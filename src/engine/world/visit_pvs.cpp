// RECONSTRUCTED SOURCE -- Blood II 2.1 visit_pvs.cpp; NOT original Monolith source.
// Provenance: BINARY_DECOMPILED from the read-only Blood II Server.dll / Client.exe oracles,
// using Shogo Linux symbol names and the AVP2 visquery traversal as structural evidence.
// Seed licence: AVP2-Reconstructed unclear; comparison only, body text authored here.
// Names of request members and traversal locals are OURS unless cited as existing engine names.
// OURS: object and world definitions follow the dependencies of Talon visquery.cpp.
// The request fields retain ServerMgr.cpp's layout. Mac VisitPVS at 0x55f50 reads
// the leaf lists, then indexes the world portal array at 0x55f94.
#include "bdefs.h"
#include "dlink.h"
#include "dobject_lt1.h"
#include "de_world_lt1.h"

struct UserPortal_t;

struct VisitPVSRequest
{
    Leaf_t *m_pViewNode;
    DDWORD m_pWorldBsp;
    void (*m_ObjectCallback)(DObject *, void *);
    void (*m_LeafCallback)(Leaf_t *, void *);
    void (*m_AddObjects)(FastNode_t *, DObject **&, int &);
    BOOL (*m_PortalTest)(UserPortal_t *);
    void *m_pUserData;
    D_WORD m_VisitCode;
};

VisitPVSRequest *g_pVisitPVSRequest;
DObject **g_pMaxStackPos;

void DummyIterateObject(DObject *pObject, void *pUser)
{
}

void DummyIterateLeaf(Leaf_t *pLeaf, void *pUser)
{
}

BOOL DummyPortalTest(UserPortal_t *pPortal)
{
    return TRUE;
}



// OURS: keep the existing private recursive interface. FastNode in de_world_lt1.h
// has the same links, Node pointer and two children at +0, +0xc and +0x10.
struct VisitFastNodeView
{
    DLink m_Objects;
    Node *m_pNode;
    VisitFastNodeView *m_Sides[2];
};

static DDWORD g_TraverseBit;
static BYTE *g_TraverseData;

static inline BYTE ReadTraverseBit()
{
    BYTE bit;
    bit = (BYTE)((1 << (g_TraverseBit & 7)) & g_TraverseData[g_TraverseBit >> 3]);
    g_TraverseBit++;
    return bit;
}

// Names pNewList, pTempObjects, and nNewList are attested by Shogo Linux ELF
// local symbols in RecurseAndCallback; the pv_ helper names remain OURS.
static inline DObject **GetBacksideObjects(DPlane *pPlane, DObject **pObjects, int nObjects, int *pnOut, BOOL bAppend)
{
    DObject **pOut;
    float distance; // OURS local name; staged plane distance is guided by named Shogo helpers.
    pOut = pObjects;
    if(bAppend)
        pOut += nObjects;
    *pnOut = 0;
    if(pOut + nObjects >= g_pMaxStackPos)
        return pOut;
    while(nObjects--)
    {
        if((*pObjects)->m_WTFrameCode != g_pVisitPVSRequest->m_VisitCode)
        {
            distance = DIST_TO_PLANE((*pObjects)->m_Pos, *pPlane);
            if(distance < (*pObjects)->m_Radius)
            {
                pOut[*pnOut] = *pObjects;
                ++*pnOut;
            }
        }
        ++pObjects;
    }
    return pOut;
}

static inline DObject **GetFrontsideObjects(DPlane *pPlane, DObject **pObjects, int nObjects, int *pnOut)
{
    DObject **pOut;
    float distance; // OURS local name; staged plane distance is guided by named Shogo helpers.
    pOut = pObjects;
    *pnOut = 0;
    if(pObjects + nObjects >= g_pMaxStackPos)
        return pOut;
    while(nObjects--)
    {
        if((*pObjects)->m_WTFrameCode != g_pVisitPVSRequest->m_VisitCode)
        {
            distance = DIST_TO_PLANE((*pObjects)->m_Pos, *pPlane);
            if(distance > -(*pObjects)->m_Radius)
            {
                pOut[*pnOut] = *pObjects;
                ++*pnOut;
            }
        }
        ++pObjects;
    }
    return pOut;
}

static inline void RecurseAndCallback(VisitFastNodeView *pNode, DObject **pObjects, int nObjects)
{
    static DObject **pNewList;
    static DObject **pTempObjects;
    static int nNewList;
    DObject *pObject;
    BOOL bBackVis;
    for(;;)
    {
        g_pVisitPVSRequest->m_AddObjects((FastNode_t *)pNode, pObjects, nObjects);
        if(pNode->m_pNode->m_pLeaf && ReadTraverseBit())
        {
            g_pVisitPVSRequest->m_LeafCallback(pNode->m_pNode->m_pLeaf, g_pVisitPVSRequest->m_pUserData);
            pTempObjects = pObjects;
            while(nObjects--)
            {
                pObject = *pTempObjects;
                if(pObject->m_WTFrameCode != g_pVisitPVSRequest->m_VisitCode)
                {
                    pObject->m_WTFrameCode = g_pVisitPVSRequest->m_VisitCode;
                    g_pVisitPVSRequest->m_ObjectCallback(*pTempObjects, g_pVisitPVSRequest->m_pUserData);
                }
                ++pTempObjects;
            }
            nObjects = 0;
        }
        bBackVis = pNode->m_Sides[1]->m_pNode->m_Flags & 8;
        if((pNode->m_Sides[0]->m_pNode->m_Flags & 8) && ReadTraverseBit())
        {
            pNewList = GetBacksideObjects(pNode->m_pNode->m_pPlane, pObjects, nObjects, &nNewList, bBackVis);
            if(bBackVis)
                RecurseAndCallback(pNode->m_Sides[0], pNewList, nNewList);
            else
            {
                pObjects = pNewList;
                nObjects = nNewList;
                pNode = pNode->m_Sides[0];
                continue;
            }
        }
        if(bBackVis && ReadTraverseBit())
        {
            pObjects = GetFrontsideObjects(pNode->m_pNode->m_pPlane, pObjects, nObjects, &nObjects);
            pNode = pNode->m_Sides[1];
            continue;
        }
        return;
    }
}

// The client callback visits list links in reverse order. Objects with server data belong to the
// paired server callback.
void AddClientObjects(FastNode_t *pNode, DObject **&ppObjects, int &nObjects)
{
    DLink *pCur;
    DObject *pObject;
    DLink *pHead;

    pHead = (DLink *)pNode;
    for(pCur = pHead->m_pPrev; pCur != pHead; pCur = pCur->m_pPrev)
    {
        pObject = (DObject *)pCur->m_pData;
        if(pObject->sd)
            break;
        if(ppObjects < g_pMaxStackPos &&
           pObject->m_WTFrameCode != g_pVisitPVSRequest->m_VisitCode)
        {
            ppObjects[nObjects] = pObject;
            nObjects++;
        }
    }
}

// The server callback visits list links in forward order and selects objects with server data.
void AddServerObjects(FastNode_t *pNode, DObject **&ppObjects, int &nObjects)
{
    DLink *pCur;
    DObject *pObject;
    DLink *pHead;

    pHead = (DLink *)pNode;
    for(pCur = pHead->m_pNext; pCur != pHead; pCur = pCur->m_pNext)
    {
        pObject = (DObject *)pCur->m_pData;
        if(!pObject->sd || ppObjects >= g_pMaxStackPos)
            break;
        if(pObject->m_WTFrameCode != g_pVisitPVSRequest->m_VisitCode)
        {
            ppObjects[nObjects] = pObject;
            nObjects++;
        }
    }
}

void VisitPVS(VisitPVSRequest *pRequest)
{
    DObject *objectBuffer[5000];
    LeafList *pList;
    WorldPortal *pPortal;
    DObject **pObjects;
    int nObjects;
    DDWORD iList;
    DDWORD iNode;
    int i;
    g_pMaxStackPos = &objectBuffer[5000];
    g_pVisitPVSRequest = pRequest;
    if(pRequest->m_pViewNode && pRequest->m_pViewNode->m_nLeafLists > 0)
    {
        for(iList = 0; iList < pRequest->m_pViewNode->m_nLeafLists; ++iList)
        {
            pList = &pRequest->m_pViewNode->m_LeafLists[iList];
            if(iList != 0)
            {
                pPortal = &((WorldBsp *)pRequest->m_pWorldBsp)->m_Portals[pList->m_PortalID];
                if(!(pPortal->m_Flags & 1))
                    continue;
                if(!pRequest->m_PortalTest((UserPortal_t *)pPortal))
                    continue;
            }
            g_TraverseData = pList->m_pList;
            g_TraverseBit = 0;
            RecurseAndCallback((VisitFastNodeView *)((WorldBsp *)pRequest->m_pWorldBsp)->m_FastRoot, objectBuffer, 0);
        }
    }
    else
    {
        for(iNode = 0; iNode < ((WorldBsp *)pRequest->m_pWorldBsp)->m_nFastNodes; ++iNode)
        {
            pObjects = objectBuffer;
            nObjects = 0;
            pRequest->m_AddObjects(&((WorldBsp *)pRequest->m_pWorldBsp)->m_FastNodes[iNode], pObjects, nObjects);
            for(i = 0; i < nObjects; ++i)
                pRequest->m_ObjectCallback(pObjects[i], pRequest->m_pUserData);
        }
    }
}
