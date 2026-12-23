// Visits the leaves and objects in the potentially visible set.
// Original file C:\proj\DE\Common\World\visit_pvs.cpp, named in Shogo debug assertions. As in Shogo, the client, the server
// and both renderers compile this file. Shogo's Linux server is not optimized: its symbols name the functions and global variables, and its
// code shows the statements and the order of the local variables. The names of most locals are OURS.
// The renderers of the LithTech SDK 24.2a (D3D_SDK242) have an older version without g_pMaxStackPos.
// Reconstructed source, not original Monolith source.
#include "bdefs.h"
#include "dlink.h"
#include "dobject_lt1.h"
#include "de_world_lt1.h"
#include "visit_pvs.h"

VisitPVSRequest *g_pVisitPVSRequest = NULL;
DDWORD g_TraverseBit = 0;
BYTE *g_TraverseData = NULL;
DObject **g_pMaxStackPos = NULL;

static inline BYTE ReadTraverseBit()
{
    BYTE bit;
    bit = g_TraverseData[g_TraverseBit >> 3] & (1 << (g_TraverseBit & 7));
    g_TraverseBit++;
    return bit;
}

// Selects the objects that reach behind the plane. With bAppend the new list starts behind the old one, which stays valid.
static inline DObject **GetBacksideObjects(DPlane *pPlane, DObject **pObjects, int nObjects, int *pnOut, BOOL bAppend)
{
    DObject **pOut;
    float distance;
    pOut = pObjects;
#ifndef D3D_SDK242
    if(bAppend)
#endif
        pOut += nObjects;
    *pnOut = 0;
#ifndef D3D_SDK242
    if(pOut + nObjects >= g_pMaxStackPos)
        return pOut;
#endif
    while(nObjects--)
    {
        if((*pObjects)->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode)
        {
            distance = DIST_TO_PLANE((*pObjects)->m_Pos, *pPlane);
            if(distance < (*pObjects)->m_Radius)
                pOut[(*pnOut)++] = *pObjects;
        }
        ++pObjects;
    }
    return pOut;
}

// Selects the objects that reach in front of the plane.
static inline DObject **GetFrontsideObjects(DPlane *pPlane, DObject **pObjects, int nObjects, int *pnOut)
{
    DObject **pOut;
    float distance;
    pOut = pObjects;
#ifdef D3D_SDK242
    pOut += nObjects;
#endif
    *pnOut = 0;
#ifndef D3D_SDK242
    if(pOut + nObjects >= g_pMaxStackPos)
        return pOut;
#endif
    while(nObjects--)
    {
        if((*pObjects)->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode)
        {
            distance = DIST_TO_PLANE((*pObjects)->m_Pos, *pPlane);
            if(distance > -(*pObjects)->m_Radius)
                pOut[(*pnOut)++] = *pObjects;
        }
        ++pObjects;
    }
    return pOut;
}

// The client callback visits list links in reverse order. Objects with server data belong to the
// paired server callback.
void AddClientObjects(FastNode_t *pNode, DObject **&ppObjects, int &nObjects)
{
    DLink *pListHead, *pCur;
    DObject *pObject;

    pListHead = &pNode->m_Objects;
    for(pCur = pListHead->m_pPrev; pCur != pListHead; pCur = pCur->m_pPrev)
    {
        pObject = (DObject *)pCur->m_pData;
        if(pObject->sd)
            return;
        else if(
#ifndef D3D_SDK242
                ppObjects < g_pMaxStackPos &&
#endif
                pObject->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode)
            ppObjects[nObjects++] = pObject;
    }
}

// The server callback visits list links in forward order and selects objects with server data.
void AddServerObjects(FastNode_t *pNode, DObject **&ppObjects, int &nObjects)
{
    DLink *pListHead, *pCur;
    DObject *pObject;

    pListHead = &pNode->m_Objects;
    for(pCur = pListHead->m_pNext; pCur != pListHead; pCur = pCur->m_pNext)
    {
        pObject = (DObject *)pCur->m_pData;
        if(!pObject->sd || ppObjects >= g_pMaxStackPos)
            return;
        if(pObject->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode)
            ppObjects[nObjects++] = pObject;
    }
}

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

inline void RecurseAndCallback(FastNode_t *pNode, DObject **pObjects, int nObjects)
{
    static DObject **pNewList;
    static DObject **pTempObjects;
    static int nNewList;
    BOOL bBackVis;
    for(;;)
    {
        g_pVisitPVSRequest->m_AddObjects(pNode, pObjects, nObjects);
        if(pNode->m_pNode->m_pLeaf && ReadTraverseBit())
        {
            g_pVisitPVSRequest->m_LeafCB(pNode->m_pNode->m_pLeaf, g_pVisitPVSRequest->m_pUserData);
            pTempObjects = pObjects;
            while(nObjects--)
            {
                if((*pTempObjects)->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode)
                {
                    (*pTempObjects)->m_WTFrameCode = g_pVisitPVSRequest->m_FrameCode;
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

void VisitPVS(VisitPVSRequest *pRequest)
{
    DObject *objectBuffer[5000];
    DObject **pObjects;
    int iObject, nObjects;
    LeafList *pLeafList;
    DDWORD i;
    UserPortal_t *pPortal;
#ifndef D3D_SDK242
    g_pMaxStackPos = &objectBuffer[5000];
#endif
    g_pVisitPVSRequest = pRequest;
    if(pRequest->m_pViewLeaf && pRequest->m_pViewLeaf->m_nLeafLists > 0)
    {
        for(i = 0; i < pRequest->m_pViewLeaf->m_nLeafLists; ++i)
        {
            pLeafList = &pRequest->m_pViewLeaf->m_LeafLists[i];
            if(i != 0)
            {
                pPortal = &pRequest->m_pWorldBsp->m_UserPortals[pLeafList->m_iPortal];
                if(!(pPortal->m_Flags & PORTAL_OPEN))
                    continue;
                if(!pRequest->m_PortalTest(pPortal))
                    continue;
            }
            g_TraverseData = pLeafList->m_pList;
            g_TraverseBit = 0;
            RecurseAndCallback(pRequest->m_pWorldBsp->m_FastRoot, objectBuffer, 0);
        }
    }
    else
    {
        for(i = 0; i < pRequest->m_pWorldBsp->m_nFastNodes; ++i)
        {
            pObjects = objectBuffer;
            nObjects = 0;
            pRequest->m_AddObjects(&pRequest->m_pWorldBsp->m_FastNodes[i], pObjects, nObjects);
            for(iObject = 0; iObject < nObjects; ++iObject)
#ifdef RENDERER_SOFT
                // Only the software renderer ignores a list pointer that the callback moved.
                pRequest->m_ObjectCB(objectBuffer[iObject], pRequest->m_pUserData);
#else
                pRequest->m_ObjectCB(pObjects[iObject], pRequest->m_pUserData);
#endif
        }
    }
}
