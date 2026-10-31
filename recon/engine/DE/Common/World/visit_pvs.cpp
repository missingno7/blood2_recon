// RECONSTRUCTED SOURCE -- Blood II 2.1 visit_pvs.cpp; NOT original Monolith source.
// Provenance: BINARY_DECOMPILED from the read-only Blood II Server.dll / Client.exe oracles,
// using Shogo Linux symbol names and the AVP2 visquery traversal as structural evidence.
// Seed licence: AVP2-Reconstructed unclear; comparison only, body text authored here.
// Names of request members and traversal locals are OURS unless cited as existing engine names.
// Verified by the wave-5 scratch build; function results are reported per module in the experiment log.
#include "servermgr_lt1.h"

struct Leaf_t;
struct UserPortal_t;
struct Node_t;
struct FastNode_t;
struct VisitPVSRequest;

struct VisitPVSRequest
{
    FastNode_t *m_pViewNode;
    DDWORD m_pWorldBsp;
    void (*m_ObjectCallback)(DObject *, void *);
    void (*m_LeafCallback)(Leaf_t *, void *);
    void (*m_AddObjects)(FastNode_t *, DObject **&, int &);
    BOOL (*m_PortalTest)(UserPortal_t *);
    void *m_pUserData;
    D_WORD m_VisitCode;
};

VisitPVSRequest *g_pCurVisitRequest;
DObject **g_pVisBufEnd;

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



// OURS: private views of the LT1 records used by VisitPVS. The retail routine reads view+0x10
// (list pointer), view+0x2c (list count), FastNode+0x0c (world node), and FastNode+0x10/+0x14
// (fast children). The public/caller-side tag `FastNode_t` is retained in signatures; retail treats
// the request's offset-zero pointer as a leaf-list view here. Its semantic type remains unresolved.
struct VisitWorldBspView;
struct VisitLeafListView { D_WORD m_PortalID; D_WORD m_Bytes; BYTE *m_pBits; };
struct VisitLeafView
{
    BYTE m_Unknown00[0x10];
    VisitLeafListView *m_pLists;
    BYTE m_Unknown14[0x18];
    D_WORD m_nLists;
};
struct VisitWorldPortalView { BYTE m_Unknown00[6]; D_WORD m_Flags; BYTE m_Unknown08[0x1c]; };
struct VisitWorldNodeView
{
    DDWORD m_Flags;
    BYTE m_Unknown04[4];
    DPlane *m_pPlane;
    BYTE m_Unknown0C[4];
    union
    {
        VisitLeafView *m_pLeaf;
        FastNode_t *m_pFastNode;
    };
    VisitWorldBspView *m_pWorld;
    BYTE m_Unknown18[0x14];
    VisitWorldNodeView *m_Sides[2];
};
struct VisitFastNodeView
{
    DLink m_Objects;
    VisitWorldNodeView *m_pNode;
    VisitFastNodeView *m_Sides[2];
};
struct VisitWorldBspView
{
    BYTE m_Unknown00[0x18];
    VisitFastNodeView *m_pFastNodes;
    DDWORD m_nFastNodes;
    BYTE m_Unknown20[0x28];
    VisitFastNodeView *m_pFastRoot;
    BYTE m_Unknown4C[0x10];
    VisitWorldPortalView *m_pPortals;
};

static DDWORD g_VisBitPos;
static BYTE *g_pVisBits;

static inline BYTE pv_ReadVisBit()
{
    BYTE bit;
    bit = (BYTE)((1 << (g_VisBitPos & 7)) & g_pVisBits[g_VisBitPos >> 3]);
    g_VisBitPos++;
    return bit;
}

// Names pNewList, pTempObjects, and nNewList are attested by Shogo Linux ELF
// local symbols in RecurseAndCallback; the pv_ helper names remain OURS.
static inline DObject **pv_ClipBack(DPlane *pPlane, DObject **pObjects, int nObjects, int *pnOut, BOOL bAppend)
{
    DObject **pOut;
    float distance; // OURS local name; staged plane distance is guided by named Shogo helpers.
    pOut = pObjects;
    if(bAppend)
        pOut += nObjects;
    *pnOut = 0;
    if(pOut + nObjects >= g_pVisBufEnd)
        return pOut;
    while(nObjects--)
    {
        if((*pObjects)->m_WTFrameCode != g_pCurVisitRequest->m_VisitCode)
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

static inline DObject **pv_ClipFront(DPlane *pPlane, DObject **pObjects, int nObjects, int *pnOut)
{
    DObject **pOut;
    float distance; // OURS local name; staged plane distance is guided by named Shogo helpers.
    pOut = pObjects;
    *pnOut = 0;
    if(pObjects + nObjects >= g_pVisBufEnd)
        return pOut;
    while(nObjects--)
    {
        if((*pObjects)->m_WTFrameCode != g_pCurVisitRequest->m_VisitCode)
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

static inline void pv_VisitNode(VisitFastNodeView *pNode, DObject **pObjects, int nObjects)
{
    static DObject **pNewList;
    static DObject **pTempObjects;
    static int nNewList;
    DObject *pObject;
    BOOL bBackVis;
    for(;;)
    {
        g_pCurVisitRequest->m_AddObjects((FastNode_t *)pNode, pObjects, nObjects);
        if(pNode->m_pNode->m_pLeaf && pv_ReadVisBit())
        {
            g_pCurVisitRequest->m_LeafCallback((Leaf_t *)pNode->m_pNode->m_pLeaf, g_pCurVisitRequest->m_pUserData);
            pTempObjects = pObjects;
            while(nObjects--)
            {
                pObject = *pTempObjects;
                if(pObject->m_WTFrameCode != g_pCurVisitRequest->m_VisitCode)
                {
                    pObject->m_WTFrameCode = g_pCurVisitRequest->m_VisitCode;
                    g_pCurVisitRequest->m_ObjectCallback(*pTempObjects, g_pCurVisitRequest->m_pUserData);
                }
                ++pTempObjects;
            }
            nObjects = 0;
        }
        bBackVis = pNode->m_Sides[1]->m_pNode->m_Flags & 8;
        if((pNode->m_Sides[0]->m_pNode->m_Flags & 8) && pv_ReadVisBit())
        {
            pNewList = pv_ClipBack(pNode->m_pNode->m_pPlane, pObjects, nObjects, &nNewList, bBackVis);
            if(bBackVis)
                pv_VisitNode(pNode->m_Sides[0], pNewList, nNewList);
            else
            {
                pObjects = pNewList;
                nObjects = nNewList;
                pNode = pNode->m_Sides[0];
                continue;
            }
        }
        if(bBackVis && pv_ReadVisBit())
        {
            pObjects = pv_ClipFront(pNode->m_pNode->m_pPlane, pObjects, nObjects, &nObjects);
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
        if(ppObjects < g_pVisBufEnd &&
           pObject->m_WTFrameCode != g_pCurVisitRequest->m_VisitCode)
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
        if(!pObject->sd || ppObjects >= g_pVisBufEnd)
            break;
        if(pObject->m_WTFrameCode != g_pCurVisitRequest->m_VisitCode)
        {
            ppObjects[nObjects] = pObject;
            nObjects++;
        }
    }
}

void VisitPVS(VisitPVSRequest *pRequest)
{
    DObject *objectBuffer[5000];
    VisitLeafListView *pList;
    VisitWorldPortalView *pPortal;
    DObject **pObjects;
    int nObjects;
    DDWORD iList;
    DDWORD iNode;
    int i;
    g_pVisBufEnd = &objectBuffer[5000];
    g_pCurVisitRequest = pRequest;
    if(pRequest->m_pViewNode && ((VisitLeafView *)pRequest->m_pViewNode)->m_nLists > 0)
    {
        for(iList = 0; iList < ((VisitLeafView *)pRequest->m_pViewNode)->m_nLists; ++iList)
        {
            pList = &((VisitLeafView *)pRequest->m_pViewNode)->m_pLists[iList];
            if(iList != 0)
            {
                pPortal = &((VisitWorldBspView *)pRequest->m_pWorldBsp)->m_pPortals[pList->m_PortalID];
                if(!(pPortal->m_Flags & 1))
                    continue;
                if(!pRequest->m_PortalTest((UserPortal_t *)pPortal))
                    continue;
            }
            g_pVisBits = pList->m_pBits;
            g_VisBitPos = 0;
            pv_VisitNode(((VisitWorldBspView *)pRequest->m_pWorldBsp)->m_pFastRoot, objectBuffer, 0);
        }
    }
    else
    {
        for(iNode = 0; iNode < ((VisitWorldBspView *)pRequest->m_pWorldBsp)->m_nFastNodes; ++iNode)
        {
            pObjects = objectBuffer;
            nObjects = 0;
            pRequest->m_AddObjects((FastNode_t *)&((VisitWorldBspView *)pRequest->m_pWorldBsp)->m_pFastNodes[iNode], pObjects, nObjects);
            for(i = 0; i < nObjects; ++i)
                pRequest->m_ObjectCallback(pObjects[i], pRequest->m_pUserData);
        }
    }
}
