// BINARY_DECOMPILED from read-only D3D 2.1/SDK instructions, not original source.
// All labels are OURS; offsets constrained by renderer ABI and engine wave 4.
// OURS proposed separate fast-visibility TU. Original filename/boundary unverified.
// D3D native caller 0x40340 calls 0x40860 with a separate 5000-pointer stack frame.
#include "r_common.h"
struct WorldBsp;
struct WorldPoly;
struct Node;
struct FastNode;
struct LeafList;
struct WorldPortal;
struct Plane;
struct TagDLink
{
    TagDLink *m_pPrev; // OURS: DLink-compatible field at +0.
    TagDLink *m_pNext; // OURS: DLink-compatible field at +4.
    void *m_pData; // OURS: DLink-compatible field at +8.
};

struct Leaf // OURS: partial leaf layout; offsets follow engine wave 4.
{
    DVector m_Center;
    float m_Radius;
    LeafList *m_pLeafLists;
    TagDLink m_ObjectList;
    WorldPoly **m_ppPolies;
    WORD m_nPolies;
    WORD m_FrameCode; // Renderer observation +0x26.
    uint32 m_Unknown28;
    WORD m_nLeafLists, m_Unknown2e;
};

struct WorldBsp // OURS field labels; partial layout uses engine wave 4 offsets.
{
    uint8 prefix00[0x18];
    FastNode *m_pFastNodes;
    uint32 m_nFastNodes;
    uint8 prefix20[0x10];
    Leaf *m_pLeaves;
    uint32 m_nLeaves;
    uint32 m_Unknown38[2];
    uint32 m_nLeafListData; // Engine wave 4 verified offset +0x40.
    Node *m_pDrawRoot; // OURS: node/root passed to the BSP draw helper at +0x44.
    FastNode *m_pFastRoot; // +0x48, recovered engine layout.
    uint8 prefix4c[0x10];
    WorldPortal *m_pPortals; // +0x5c, recovered engine layout.
};

struct LTObject // OURS field labels; renderer runtime offsets are binary-observed.
{
    uint8 prefix00[0x28];
    uint32 m_Flags;
    uint8 prefix2c[0x08];
    void *m_pAttachments; // OURS: attachment chain head at +0x34.
    DVector m_Pos; // Renderer observes +0x38..+0x40 in split-plane sphere tests.
    uint8 prefix44[0x1c];
    float m_Radius; // Renderer +0x60.
    uint8 prefix64[8];
    WORD m_FrameCode;
    signed char m_Type;
    uint8 prefix6f[0xb5];
    uint32 m_ObjectListStop; // OURS +0x124; nonzero ends the callback list walk.
};

struct TagDrawContext // OURS: stack context layout from target stores at +0x00..+0x1c.
{
    void *m_pWorldBounds; // +0x00
    void *m_pWorldData; // +0x04
    void *m_pCallbacks[5]; // +0x08 .. +0x1b
    WORD m_FrameCode; // +0x1c
};

struct Plane // OURS field labels; normal/distance offsets follow observed 16-byte reads.
{
    DVector m_Normal;
    float m_Distance;
};
struct Node
{
    uint32 m_Flags;
    WorldPoly *m_pPoly;
    Plane *m_pPlane;
    WORD m_PlaneType, m_Unknown0e;
    Leaf *m_pLeaf;
    WorldBsp *m_pWorldBsp;
    DVector m_Center;
    float m_Radius;
    TagDLink *m_pFastObjects; // Node +0x28: FastNode starts with a DLink sentinel.
    Node *m_Sides[2];
};
extern LTObject **g_ObjectOutputLimit;
extern TagDrawContext *g_pTagDrawContext;
static float r_WorldPlaneDistance(Plane *pPlane, DVector *pPoint)
{
    float distance = pPoint->x * pPlane->m_Normal.x;
    distance += pPoint->y * pPlane->m_Normal.y;
    distance += pPoint->z * pPlane->m_Normal.z;
    return distance - pPlane->m_Distance;
}


// The fast BSP visibility walker: D3D 0x40860 / recursive continuation 0x40d20.
// OURS names. LeafList's size WORD is not read by this algorithm; do not infer its limit.
struct LeafList
{
    WORD m_PortalID, m_ListSize;
    uint8 *m_pList;
};
struct WorldPortal
{
    char *m_pName;
    WORD m_Unknown04, m_Flags;
    WORD m_Index, m_Unknown0a;
    DVector m_Center, m_Dims;
};
struct FastNode
{
    TagDLink m_Objects;
    Node *m_pNode;
    FastNode *m_Sides[2];
};
// Layout checks validate assumptions without contributing executable code.
#include <stddef.h>
typedef char TagCheckLeafSize[sizeof(Leaf) == 0x30 ? 1 : -1];
typedef char TagCheckNodeSize[sizeof(Node) == 0x34 ? 1 : -1];
typedef char TagCheckFastNodeSize[sizeof(FastNode) == 0x18 ? 1 : -1];
typedef char TagCheckPortalSize[sizeof(WorldPortal) == 0x24 ? 1 : -1];
typedef char TagCheckLeafPolies[offsetof(Leaf, m_ppPolies) == 0x20 ? 1 : -1];
typedef char TagCheckObjectRadius[offsetof(LTObject, m_Radius) == 0x60 ? 1 : -1];
typedef char TagCheckContextFrame[offsetof(TagDrawContext, m_FrameCode) == 0x1c ? 1 : -1];
extern uint32 g_VisibilityBitIndex; // D3D +0x54fe8.
extern uint8 *g_VisibilityBits; // D3D +0x54fec.
extern LTObject **g_VisibilityObjectCursor; // D3D +0x555b8; callbacks may update globals.
extern LTObject **g_VisibilityChildObjects; // D3D +0x555b4.
extern uint32 g_VisibilityChildObjectCount; // D3D +0x555bc.
typedef void (*TagProcessObjectFn)(LTObject *, uint32);
typedef void (*TagProcessLeafFn)(Leaf *, uint32);
typedef void (*TagCollectObjectsFn)(TagDLink *, LTObject ***, uint32 *);
typedef int (*TagPortalVisibleFn)(WorldPortal *);

static int r_ReadVisibilityBit()
{
    uint32 index = g_VisibilityBitIndex++;
    return (g_VisibilityBits[index >> 3] & (1 << (index & 7))) != 0;
}

static void r_DispatchVisibilityObjects(LTObject **ppObjects, uint32 count)
{
    g_VisibilityObjectCursor = ppObjects;
    while (count--)
    {
        LTObject *pObject = *g_VisibilityObjectCursor;
        if (pObject->m_FrameCode != g_pTagDrawContext->m_FrameCode)
        {
            pObject->m_FrameCode = g_pTagDrawContext->m_FrameCode;
            ((TagProcessObjectFn)g_pTagDrawContext->m_pCallbacks[0])(
                pObject, (uint32)g_pTagDrawContext->m_pCallbacks[4]);
        }
        ++g_VisibilityObjectCursor;
    }
}

// For child 0, reserve separate space when child 1 can reuse the original list.
// The strict '<' capacity check is observed, including rejection of exact fits.
static uint32 r_SelectVisibilityObjects(LTObject **ppObjects, uint32 count,
                                       LTObject **ppOutput, Plane *pPlane, int side)
{
    uint32 selected = 0;
    if (ppOutput + count >= g_ObjectOutputLimit)
        return 0;
    for (uint32 i = 0; i < count; ++i)
    {
        LTObject *pObject = ppObjects[i];
        if (pObject->m_FrameCode == g_pTagDrawContext->m_FrameCode)
            continue;
        float distance = r_WorldPlaneDistance(pPlane, &pObject->m_Pos);
        if (side ? distance > 0.0f - pObject->m_Radius : distance < pObject->m_Radius)
            ppOutput[selected++] = pObject;
    }
    return selected;
}

static void r_WalkVisibleFastNode(FastNode *pFastNode, LTObject **ppObjects, uint32 count)
{
    for (;;)
    {
        ((TagCollectObjectsFn)g_pTagDrawContext->m_pCallbacks[2])(
            &pFastNode->m_Objects, &ppObjects, &count);
        Leaf *pLeaf = pFastNode->m_pNode->m_pLeaf;
        if (pLeaf && r_ReadVisibilityBit())
        {
            ((TagProcessLeafFn)g_pTagDrawContext->m_pCallbacks[1])(
                pLeaf, (uint32)g_pTagDrawContext->m_pCallbacks[4]);
            r_DispatchVisibilityObjects(ppObjects, count);
            count = 0;
        }
        int leftEligible = pFastNode->m_Sides[0]->m_pNode->m_Flags & 8;
        int rightEligible = pFastNode->m_Sides[1]->m_pNode->m_Flags & 8;
        if (leftEligible && r_ReadVisibilityBit())
        {
            LTObject **ppLeft = rightEligible ? ppObjects + count : ppObjects;
            g_VisibilityChildObjectCount = r_SelectVisibilityObjects(
                ppObjects, count, ppLeft, pFastNode->m_pNode->m_pPlane, 0);
            g_VisibilityChildObjects = ppLeft;
            if (!rightEligible)
            {
                count = g_VisibilityChildObjectCount;
                ppObjects = g_VisibilityChildObjects;
                pFastNode = pFastNode->m_Sides[0];
                continue; // Original tail path: no recursive stack growth for a single side.
            }
            r_WalkVisibleFastNode(pFastNode->m_Sides[0],
                                 g_VisibilityChildObjects, g_VisibilityChildObjectCount);
        }
        if (rightEligible && r_ReadVisibilityBit())
        {
            count = r_SelectVisibilityObjects(ppObjects, count, ppObjects,
                                             pFastNode->m_pNode->m_pPlane, 1);
            pFastNode = pFastNode->m_Sides[1];
            continue;
        }
        return;
    }
}

void r_RenderWorldBlocks(TagDrawContext *pContext)
{
    // Observed fixed pointer arena: 0x4e20 bytes = 5000 pointers on the historical ABI.
    LTObject *objectScratch[5000];
    g_pTagDrawContext = pContext;
    g_ObjectOutputLimit = objectScratch + 5000;
    Leaf *pStartLeaf = (Leaf *)pContext->m_pWorldBounds;
    WorldBsp *pBsp = (WorldBsp *)pContext->m_pWorldData;
    if (!pStartLeaf || pStartLeaf->m_nLeafLists == 0)
    {
        // Without a starting visibility list the renderer collects every fast node's objects.
        // This branch does not call the leaf callback and does not frame-stamp the objects.
        for (uint32 i = 0; i < pBsp->m_nFastNodes; ++i)
        {
            LTObject **ppObjects = objectScratch;
            uint32 count = 0;
            ((TagCollectObjectsFn)pContext->m_pCallbacks[2])(
                &pBsp->m_pFastNodes[i].m_Objects, &ppObjects, &count);
            for (uint32 j = 0; j < count; ++j)
                ((TagProcessObjectFn)pContext->m_pCallbacks[0])(
                    ppObjects[j], (uint32)pContext->m_pCallbacks[4]);
        }
        return;
    }
    for (uint32 i = 0; i < pStartLeaf->m_nLeafLists; ++i)
    {
        LeafList *pList = &pStartLeaf->m_pLeafLists[i];
        if (i != 0)
        {
            WorldPortal *pPortal = &pBsp->m_pPortals[pList->m_PortalID];
            if (!(pPortal->m_Flags & 1) ||
                !((TagPortalVisibleFn)pContext->m_pCallbacks[3])(pPortal))
                continue;
        }
        g_VisibilityBitIndex = 0;
        g_VisibilityBits = pList->m_pList;
        r_WalkVisibleFastNode(pBsp->m_pFastRoot, objectScratch, 0);
    }
    // Globals retain the last cursor/context/arena bounds, as in the original function.
}
