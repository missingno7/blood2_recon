// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// VisitPVS boundary is supported by the Shogo symbol/call graph and engine visit_pvs.cpp.
// Function names come from the same symbols and from the engine copy of this unit; field names are ours.
// Source is binary-guided own reconstruction with our engine VisitPVS source as structural context.
// SDK keeps its observed unbounded append behavior; retail includes its measured arena checks.
#include "visit_pvs.h"
#include "r_world.h"

// The fast BSP visibility walker: D3D 0x40860 / recursive continuation 0x40d20.
// Layout checks validate assumptions without contributing executable code.
#include <stddef.h>
typedef char TagCheckLeafSize[sizeof(Leaf_t) == 0x30 ? 1 : -1];
typedef char TagCheckNodeSize[sizeof(Node_t) == 0x34 ? 1 : -1];
typedef char TagCheckFastNodeSize[sizeof(FastNode_t) == 0x18 ? 1 : -1];
typedef char TagCheckPortalSize[sizeof(UserPortal_t) == 0x24 ? 1 : -1];
typedef char TagCheckLeafPolies[offsetof(Leaf_t, m_Polies) == 0x20 ? 1 : -1];
typedef char TagCheckObjectRadius[offsetof(DObject, m_Radius) == 0x60 ? 1 : -1];
typedef char TagCheckContextFrame[offsetof(VisitPVSRequest, m_FrameCode) == 0x1c ? 1 : -1];
// VisitPVS initializes the traversal state used by its recursive walker.
// Scratch lists shared by recursive calls to RecurseAndCallback.
int nNewList;
DObject **pTempObjects, **pNewList;
uint8 *g_TraverseData;
uint32 g_TraverseBit;
VisitPVSRequest *g_pVisitPVSRequest;
DObject **g_pMaxStackPos;

void AddClientObjects(FastNode_t *pNode, DObject **&ppObjects, int &nObjects)
{
    DLink *pLink;
    DObject *pObject;
    for(pLink=pNode->m_Objects.m_pPrev; pLink!=&pNode->m_Objects; pLink=pLink->m_pPrev)
    {
        pObject=(DObject *)pLink->m_pData;
        if(pObject->sd) return;
        if(
#ifndef D3D_SDK242
           ppObjects < g_pMaxStackPos &&
#endif
           pObject->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode)
        {
            ppObjects[nObjects++] = pObject;
        }
    }
}

void DummyIterateObject(DObject *pObject, void *pUser) {}
void DummyIterateLeaf(Leaf_t *pLeaf, void *pUser) {}
int DummyPortalTest(UserPortal_t *pPortal) { return 1; }

static inline uint8 ReadTraverseBit()
{
    uint8 bit = (uint8)((1 << (g_TraverseBit & 7)) & g_TraverseData[g_TraverseBit >> 3]);
    ++g_TraverseBit;
    return bit;
}

static inline DObject **GetBacksideObjects(DPlane *pPlane, DObject **ppObjects, int count,
                                      int *pSelected, int append)
{
    DObject **ppOut = ppObjects;
#ifdef D3D_SDK242
    ppOut += count; // SDK always appends; retail can reuse a single-side list.
#else
    if (append)
        ppOut += count;
#endif

    *pSelected = 0;
#ifndef D3D_SDK242
    if ((int)(ppOut + count) >= (int)g_pMaxStackPos)
        return ppOut;
#endif
    {
#ifdef D3D_SDK242
        for (int i = count; i--; ++ppObjects)
#else
        for (int i = count; i != 0; --i, ++ppObjects)
#endif
        {
            DObject *pObject = *ppObjects;
            if (pObject->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode &&
                (VEC_DOT(pPlane->m_Normal, pObject->m_Pos) - pPlane->m_Dist) < pObject->m_Radius)
                ppOut[(*pSelected)++] = *ppObjects;
        }
    }
    return ppOut;
}

static inline DObject **GetFrontsideObjects(DPlane *pPlane, DObject **ppObjects, int count,
                                       int *pSelected)
{
    DObject **ppOut = ppObjects;
#ifdef D3D_SDK242
    ppOut += count; // SDK does not compact the forward-side list in place.
#endif
    *pSelected = 0;
#ifndef D3D_SDK242
    if ((int)(ppOut + count) >= (int)g_pMaxStackPos)
        return ppOut;
#endif
    {
        for (int i = count; i--; ++ppObjects)
        {
            DObject *pObject = *ppObjects;
            if (pObject->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode &&
                (VEC_DOT(pPlane->m_Normal, pObject->m_Pos) - pPlane->m_Dist) >
#ifdef D3D_SDK242
                -pObject->m_Radius
#else
                0.0f - pObject->m_Radius
#endif
)
                ppOut[(*pSelected)++] = *ppObjects;
        }
    }
    return ppOut;
}

static inline void RecurseAndCallback(FastNode_t *pFastNode, DObject **ppObjects, int count)
{
    for (;;)
    {
        g_pVisitPVSRequest->m_AddObjects(pFastNode, ppObjects, count);
        if (pFastNode->m_pNode->m_pLeaf && ReadTraverseBit())
        {
            g_pVisitPVSRequest->m_LeafCB(pFastNode->m_pNode->m_pLeaf, g_pVisitPVSRequest->m_pUserData);
            pTempObjects = ppObjects;
            while (count--)
            {
                if ((*pTempObjects)->m_WTFrameCode != g_pVisitPVSRequest->m_FrameCode)
                {
                    (*pTempObjects)->m_WTFrameCode = g_pVisitPVSRequest->m_FrameCode;
                    g_pVisitPVSRequest->m_ObjectCB(*pTempObjects, g_pVisitPVSRequest->m_pUserData);
                }
                ++pTempObjects;
            }
            count = 0;
        }
        uint32 rightEligible = pFastNode->m_Sides[1]->m_pNode->m_Flags & NF_SPLITS;
        if ((pFastNode->m_Sides[0]->m_pNode->m_Flags & NF_SPLITS) && ReadTraverseBit())
        {
            pNewList = GetBacksideObjects(pFastNode->m_pNode->m_pPlane,
                ppObjects, count, &nNewList, rightEligible);
            if (rightEligible)
                RecurseAndCallback(pFastNode->m_Sides[0], pNewList, nNewList);
            else
            {
                ppObjects = pNewList;
                count = nNewList;
                pFastNode = pFastNode->m_Sides[0];
                continue;
            }
        }
        if (rightEligible && ReadTraverseBit())
        {
            ppObjects = GetFrontsideObjects(pFastNode->m_pNode->m_pPlane, ppObjects, count, &count);
            pFastNode = pFastNode->m_Sides[1];
            continue;
        }
        return;
    }
}

void VisitPVS(VisitPVSRequest *pRequest)
{
    DObject *objectScratch[5000];
    DObject **ppObjects;
    int count;
#ifndef D3D_SDK242
    g_pMaxStackPos = objectScratch + 5000;
#endif
    g_pVisitPVSRequest = pRequest;
    DObject **pObjectBuffer = objectScratch;
    if (pRequest->m_pViewLeaf && pRequest->m_pViewLeaf->m_nLeafLists > 0)
    {
        for (uint32 i = 0; i < pRequest->m_pViewLeaf->m_nLeafLists; ++i)
        {
            LeafList *pLeafList = &pRequest->m_pViewLeaf->m_LeafLists[i];
            if (i != 0)
            {
                UserPortal_t *pPortal = &pRequest->m_pWorldBsp->m_UserPortals[pLeafList->m_iPortal];
                if (!(pPortal->m_Flags & PORTAL_OPEN) || !pRequest->m_PortalTest(pPortal))
                    continue;
            }
            g_TraverseData = pLeafList->m_pList;
            g_TraverseBit = 0;
            RecurseAndCallback(pRequest->m_pWorldBsp->m_FastRoot, pObjectBuffer, 0);
        }
    }
    else
    {
        for (uint32 i = 0; i < pRequest->m_pWorldBsp->m_nFastNodes; ++i)
        {
            ppObjects = pObjectBuffer;
            count = 0;
            pRequest->m_AddObjects(&pRequest->m_pWorldBsp->m_FastNodes[i], ppObjects, count);
            for (int j = 0; j < (int)count; ++j)
#ifdef RENDERER_SOFT
                // Native software fallback ignores the collector-updated array pointer.
                pRequest->m_ObjectCB(objectScratch[j], pRequest->m_pUserData);
#else
                pRequest->m_ObjectCB(ppObjects[j], pRequest->m_pUserData);
#endif
        }
    }
}
