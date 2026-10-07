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

static BYTE pv_ReadVisBit()
{
    BYTE bit;
    bit = (BYTE)((1 << (g_VisBitPos & 7)) & g_pVisBits[g_VisBitPos >> 3]);
    g_VisBitPos++;
    return bit;
}

static float pv_PlaneDistance(DPlane *pPlane, DVector *pPoint)
{
    return pPlane->m_Normal.x * pPoint->x + pPlane->m_Normal.y * pPoint->y +
           pPlane->m_Normal.z * pPoint->z - pPlane->m_Dist;
}

static DObject **pv_ClipBack(DPlane *pPlane, DObject **pObjects, int nObjects, int *pnOut, BOOL bAppend)
{
    DObject **pOut;
    DObject *pObject;
    int i;
    pOut = pObjects;
    if(bAppend)
        pOut += nObjects;
    *pnOut = 0;
    if(pOut + nObjects >= g_pVisBufEnd || nObjects == 0)
        return pOut;
    for(i = 0; i < nObjects; ++i)
    {
        pObject = pObjects[i];
        if(pObject->m_WTFrameCode != g_pCurVisitRequest->m_VisitCode &&
           pv_PlaneDistance(pPlane, &pObject->m_Pos) < pObject->m_Radius)
        {
            pOut[*pnOut] = pObject;
            ++*pnOut;
        }
    }
    return pOut;
}

static DObject **pv_ClipFront(DPlane *pPlane, DObject **pObjects, int nObjects, int *pnOut)
{
    DObject **pOut;
    DObject *pObject;
    int i;
    pOut = pObjects;
    *pnOut = 0;
    if(pObjects + nObjects >= g_pVisBufEnd)
        return pOut;
    for(i = 0; i < nObjects; ++i)
    {
        pObject = pObjects[i];
        if(pObject->m_WTFrameCode != g_pCurVisitRequest->m_VisitCode &&
           pv_PlaneDistance(pPlane, &pObject->m_Pos) > -pObject->m_Radius)
        {
            pOut[*pnOut] = pObject;
            ++*pnOut;
        }
    }
    return pOut;
}

static void pv_VisitNode(VisitFastNodeView *pNode, DObject **pObjects, int nObjects)
{
    VisitWorldNodeView *pWorldNode;
    DObject **pNewObjects;
    int nNewObjects;
    DObject *pObject;
    int i;
    BOOL bBackVis;
    for(;;)
    {
        g_pCurVisitRequest->m_AddObjects((FastNode_t *)pNode, pObjects, nObjects);
        pWorldNode = pNode->m_pNode;
        if(pWorldNode->m_pLeaf && pv_ReadVisBit())
        {
            g_pCurVisitRequest->m_LeafCallback((Leaf_t *)pWorldNode->m_pLeaf, g_pCurVisitRequest->m_pUserData);
            for(i = 0; i < nObjects; ++i)
            {
                pObject = pObjects[i];
                if(pObject->m_WTFrameCode != g_pCurVisitRequest->m_VisitCode)
                {
                    pObject->m_WTFrameCode = g_pCurVisitRequest->m_VisitCode;
                    g_pCurVisitRequest->m_ObjectCallback(pObject, g_pCurVisitRequest->m_pUserData);
                }
            }
            nObjects = 0;
        }
        bBackVis = (pNode->m_Sides[1]->m_pNode->m_Flags & 8) != 0;
        if((pNode->m_Sides[0]->m_pNode->m_Flags & 8) && pv_ReadVisBit())
        {
            pNewObjects = pv_ClipBack(pWorldNode->m_pPlane, pObjects, nObjects, &nNewObjects, bBackVis);
            if(bBackVis)
                pv_VisitNode(pNode->m_Sides[0], pNewObjects, nNewObjects);
            else
            {
                pObjects = pNewObjects;
                nObjects = nNewObjects;
                pNode = pNode->m_Sides[0];
                continue;
            }
        }
        if(bBackVis && pv_ReadVisBit())
        {
            pObjects = pv_ClipFront(pWorldNode->m_pPlane, pObjects, nObjects, &nObjects);
            pNode = pNode->m_Sides[1];
            continue;
        }
        return;
    }
}

void VisitPVS(VisitPVSRequest *pRequest)
{
    DObject *objectBuffer[5000];
    VisitLeafView *pViewLeaf;
    VisitLeafListView *pList;
    VisitWorldBspView *pWorld;
    VisitWorldPortalView *pPortal;
    DObject **pObjects;
    int nObjects;
    DDWORD iList;
    DDWORD iNode;
    int i;
    pWorld = (VisitWorldBspView *)pRequest->m_pWorldBsp;
    g_pVisBufEnd = &objectBuffer[5000];
    g_pCurVisitRequest = pRequest;
    pViewLeaf = (VisitLeafView *)pRequest->m_pViewNode;
    if(pViewLeaf && pViewLeaf->m_nLists > 0)
    {
        for(iList = 0; iList < pViewLeaf->m_nLists; ++iList)
        {
            pList = &pViewLeaf->m_pLists[iList];
            if(iList != 0)
            {
                pPortal = &pWorld->m_pPortals[pList->m_PortalID];
                if(!(pPortal->m_Flags & 1) || !g_pCurVisitRequest->m_PortalTest((UserPortal_t *)pPortal))
                    continue;
            }
            g_pVisBits = pList->m_pBits;
            g_VisBitPos = 0;
            pObjects = objectBuffer;
            nObjects = 0;
            pv_VisitNode(pWorld->m_pFastRoot, pObjects, nObjects);
        }
    }
    else
    {
        for(iNode = 0; iNode < pWorld->m_nFastNodes; ++iNode)
        {
            VisitFastNodeView *pNode = &pWorld->m_pFastNodes[iNode];
            VisitWorldNodeView *pWorldNode = pNode->m_pNode;
            if(pWorldNode->m_pLeaf)
                g_pCurVisitRequest->m_LeafCallback((Leaf_t *)pWorldNode->m_pLeaf, g_pCurVisitRequest->m_pUserData);
            pObjects = objectBuffer;
            nObjects = 0;
            g_pCurVisitRequest->m_AddObjects((FastNode_t *)pNode, pObjects, nObjects);
            for(i = 0; i < nObjects; ++i)
                g_pCurVisitRequest->m_ObjectCallback(pObjects[i], g_pCurVisitRequest->m_pUserData);
        }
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
        if(!pObject->sd && ppObjects < g_pVisBufEnd &&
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
        if(pObject->sd && ppObjects < g_pVisBufEnd &&
           pObject->m_WTFrameCode != g_pCurVisitRequest->m_VisitCode)
        {
            ppObjects[nObjects] = pObject;
            nObjects++;
        }
    }
}
