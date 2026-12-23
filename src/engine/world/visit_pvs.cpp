// Visits the leaves and objects in the potentially visible set.
// Original file name unknown. Function names follow Shogo Linux symbols.
// Related traversal: AVP2-Reconstructed visquery.cpp.
// OURS: request member and traversal local names unless attributed.
// Reconstructed source, not original Monolith source.
#include "bdefs.h"
#include "dlink.h"
#include "dobject_lt1.h"
#include "de_world_lt1.h"
#include "visit_pvs_request.h"

VisitPVSRequest *g_pVisitPVSRequest = NULL;
static DDWORD g_TraverseBit = 0;
static BYTE *g_TraverseData = NULL;
DObject **g_pMaxStackPos = NULL;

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



// OURS: traversal helpers use this view of the fast-node links and child pointers.
struct VisitFastNodeView
{
    DLink m_Objects;
    Node *m_pNode;
    VisitFastNodeView *m_Sides[2];
};

static inline BYTE ReadTraverseBit()
{
    BYTE bit;
    bit = (BYTE)((1 << (g_TraverseBit & 7)) & g_TraverseData[g_TraverseBit >> 3]);
    g_TraverseBit++;
    return bit;
}

// Shogo Linux names pNewList, pTempObjects, and nNewList. The pv_ helper names are OURS.
static inline DObject **GetBacksideObjects(DPlane *pPlane, DObject **pObjects, int nObjects, int *pnOut, BOOL bAppend)
{
    DObject **pOut;
    float distance; // OURS
    pOut = pObjects;
    if(bAppend)
        pOut += nObjects;
    *pnOut = 0;
    if(pOut + nObjects >= g_pMaxStackPos)
        return pOut;
    while(nObjects--)
    {
        if((*pObjects)->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode)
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
    float distance; // OURS
    pOut = pObjects;
    *pnOut = 0;
    if(pObjects + nObjects >= g_pMaxStackPos)
        return pOut;
    while(nObjects--)
    {
        if((*pObjects)->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode)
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

inline void RecurseAndCallback(VisitFastNodeView *pNode, DObject **pObjects, int nObjects)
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
            g_pVisitPVSRequest->m_LeafCB(pNode->m_pNode->m_pLeaf, g_pVisitPVSRequest->m_pUserData);
            pTempObjects = pObjects;
            while(nObjects--)
            {
                pObject = *pTempObjects;
                if(pObject->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode)
                {
                    pObject->m_WTFrameCode = g_pVisitPVSRequest->m_FrameCode;
                    g_pVisitPVSRequest->m_ObjectCB(*pTempObjects, g_pVisitPVSRequest->m_pUserData);
                }
                ++pTempObjects;
            }
            nObjects = 0;
        }
        // A side that is one of the NODE_IN / NODE_OUT markers is empty.
        bBackVis = pNode->m_Sides[1]->m_pNode->m_Flags & NF_SPLITS;
        if((pNode->m_Sides[0]->m_pNode->m_Flags & NF_SPLITS) && ReadTraverseBit())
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
           pObject->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode)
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
        if(pObject->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode)
        {
            ppObjects[nObjects] = pObject;
            nObjects++;
        }
    }
}

void VisitPVS(VisitPVSRequest *pRequest)
{
    DObject *objectBuffer[5000];
    LeafList *pLeafList;
    WorldPortal_t *pPortal;
    DObject **pObjects;
    int nObjects;
    DDWORD iList;
    DDWORD iNode;
    int i;
    g_pMaxStackPos = &objectBuffer[5000];
    g_pVisitPVSRequest = pRequest;
    if(pRequest->m_pViewLeaf && pRequest->m_pViewLeaf->m_nLeafLists > 0)
    {
        for(iList = 0; iList < pRequest->m_pViewLeaf->m_nLeafLists; ++iList)
        {
            pLeafList = &pRequest->m_pViewLeaf->m_LeafLists[iList];
            if(iList != 0)
            {
                pPortal = &pRequest->m_pWorldBsp->m_UserPortals[pLeafList->m_iPortal];
                if(!(pPortal->m_Flags & PORTAL_OPEN))
                    continue;
                if(!pRequest->m_PortalTest((UserPortal_t *)pPortal))
                    continue;
            }
            g_TraverseData = pLeafList->m_pList;
            g_TraverseBit = 0;
            RecurseAndCallback((VisitFastNodeView *)pRequest->m_pWorldBsp->m_FastRoot, objectBuffer, 0);
        }
    }
    else
    {
        for(iNode = 0; iNode < pRequest->m_pWorldBsp->m_nFastNodes; ++iNode)
        {
            pObjects = objectBuffer;
            nObjects = 0;
            pRequest->m_AddObjects(&pRequest->m_pWorldBsp->m_FastNodes[iNode], pObjects, nObjects);
            for(i = 0; i < nObjects; ++i)
                pRequest->m_ObjectCB(pObjects[i], pRequest->m_pUserData);
        }
    }
}
