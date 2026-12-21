// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// UserPortal_t pointer name follows Shogo Linux/Mac renderer symbols; fields remain OURS.
// VisitPVS boundary is supported by the Shogo symbol/call graph and engine visit_pvs.cpp.
// Renderer function names and fields remain OURS except the supported DummyIterate* labels.
// VisitPVS entry and recursive continuation are EXACT_MATCH on all four renderer images.
// Claims are accepted only through the unchanged all-eight gate; empty software callbacks remain ambiguous.
// Source is binary-guided own reconstruction with our engine VisitPVS source as structural context.
// SDK keeps its observed unbounded append behavior; retail includes its measured arena checks.
#include "r_common.h"
struct Node;
struct FastNode;
struct LeafList;
struct UserPortal_t;
struct WorldPoly;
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
    UserPortal_t *m_pPortals; // +0x5c, recovered engine layout.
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

struct TagDrawContext // OURS member names; VisitPVSRequest layout supported by Shogo.
{
    TagDrawContext();
    void *m_pWorldBounds;
    void *m_pWorldData;
    void (*m_ObjectCallback)(LTObject *, uint32);
    void (*m_LeafCallback)(Leaf *, uint32);
    void (*m_AddObjects)(TagDLink *, LTObject ***, uint32 *);
    int (*m_PortalTest)(UserPortal_t *);
    uint32 m_UserData;
    WORD m_FrameCode;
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
// The fast BSP visibility walker: D3D 0x40860 / recursive continuation 0x40d20.
// OURS names. LeafList's size WORD is not read by this algorithm; do not infer its limit.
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
typedef char TagCheckPortalSize[sizeof(UserPortal_t) == 0x24 ? 1 : -1];
typedef char TagCheckLeafPolies[offsetof(Leaf, m_ppPolies) == 0x20 ? 1 : -1];
typedef char TagCheckObjectRadius[offsetof(LTObject, m_Radius) == 0x60 ? 1 : -1];
typedef char TagCheckContextFrame[offsetof(TagDrawContext, m_FrameCode) == 0x1c ? 1 : -1];
extern uint32 g_VisibilityBitIndex; // D3D +0x54fe8.
extern uint8 *g_VisibilityBits; // D3D +0x54fec.
extern LTObject **g_VisibilityObjectCursor; // D3D +0x555b8; callbacks may update globals.
extern LTObject **g_VisibilityChildObjects; // D3D +0x555b4.
extern int g_VisibilityChildObjectCount; // D3D +0x555bc.

static inline uint8 r_ReadVisibilityBit()
{
    uint8 bit = (uint8)((1 << (g_VisibilityBitIndex & 7)) & g_VisibilityBits[g_VisibilityBitIndex >> 3]);
    ++g_VisibilityBitIndex;
    return bit;
}

static inline LTObject **r_ClipVisibilityBack(Plane *pPlane, LTObject **ppObjects, int count,
                                      int *pSelected, int append)
{
    LTObject **ppOut = ppObjects;
#ifdef D3D_SDK242
    ppOut += count; // SDK always appends; retail can reuse a single-side list.
#else
    if (append)
        ppOut += count;
#endif

    *pSelected = 0;
#ifndef D3D_SDK242
    if ((int)(ppOut + count) >= (int)g_ObjectOutputLimit)
        return ppOut;
#endif
    {
#ifdef D3D_SDK242
        for (int i = count; i--; ++ppObjects)
#else
        for (int i = count; i != 0; --i, ++ppObjects)
#endif
        {
            LTObject *pObject = *ppObjects;
            if (pObject->m_FrameCode != g_pTagDrawContext->m_FrameCode &&
                (VEC_DOT(pPlane->m_Normal, pObject->m_Pos) - pPlane->m_Distance) < pObject->m_Radius)
                ppOut[(*pSelected)++] = *ppObjects;
        }
    }
    return ppOut;
}

static inline LTObject **r_ClipVisibilityFront(Plane *pPlane, LTObject **ppObjects, int count,
                                       int *pSelected)
{
    LTObject **ppOut = ppObjects;
#ifdef D3D_SDK242
    ppOut += count; // SDK does not compact the forward-side list in place.
#endif
    *pSelected = 0;
#ifndef D3D_SDK242
    if ((int)(ppOut + count) >= (int)g_ObjectOutputLimit)
        return ppOut;
#endif
    {
        for (int i = count; i--; ++ppObjects)
        {
            LTObject *pObject = *ppObjects;
            if (pObject->m_FrameCode != g_pTagDrawContext->m_FrameCode &&
                (VEC_DOT(pPlane->m_Normal, pObject->m_Pos) - pPlane->m_Distance) >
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

static inline void r_WalkVisibleFastNode(FastNode *pFastNode, LTObject **ppObjects, int count)
{
    for (;;)
    {
        ((void (*)(TagDLink *, LTObject ***, int *))g_pTagDrawContext->m_AddObjects)(&pFastNode->m_Objects, &ppObjects, &count);
        if (pFastNode->m_pNode->m_pLeaf && r_ReadVisibilityBit())
        {
            g_pTagDrawContext->m_LeafCallback(pFastNode->m_pNode->m_pLeaf, g_pTagDrawContext->m_UserData);
            g_VisibilityObjectCursor = ppObjects;
            while (count--)
            {
                if ((*g_VisibilityObjectCursor)->m_FrameCode != g_pTagDrawContext->m_FrameCode)
                {
                    (*g_VisibilityObjectCursor)->m_FrameCode = g_pTagDrawContext->m_FrameCode;
                    g_pTagDrawContext->m_ObjectCallback(*g_VisibilityObjectCursor, g_pTagDrawContext->m_UserData);
                }
                ++g_VisibilityObjectCursor;
            }
            count = 0;
        }
        uint32 rightEligible = pFastNode->m_Sides[1]->m_pNode->m_Flags & 8;
        if ((pFastNode->m_Sides[0]->m_pNode->m_Flags & 8) && r_ReadVisibilityBit())
        {
            g_VisibilityChildObjects = r_ClipVisibilityBack(pFastNode->m_pNode->m_pPlane,
                ppObjects, count, &g_VisibilityChildObjectCount, rightEligible);
            if (rightEligible)
                r_WalkVisibleFastNode(pFastNode->m_Sides[0], g_VisibilityChildObjects, g_VisibilityChildObjectCount);
            else
            {
                ppObjects = g_VisibilityChildObjects;
                count = g_VisibilityChildObjectCount;
                pFastNode = pFastNode->m_Sides[0];
                continue;
            }
        }
        if (rightEligible && r_ReadVisibilityBit())
        {
            ppObjects = r_ClipVisibilityFront(pFastNode->m_pNode->m_pPlane, ppObjects, count, &count);
            pFastNode = pFastNode->m_Sides[1];
            continue;
        }
        return;
    }
}

void r_RenderWorldBlocks(TagDrawContext *pContext)
{
    LTObject *objectScratch[5000];
    LTObject **ppObjects;
    int count;
#ifndef D3D_SDK242
    g_ObjectOutputLimit = objectScratch + 5000;
#endif
    g_pTagDrawContext = pContext;
    LTObject **pObjectBuffer = objectScratch;
    if (pContext->m_pWorldBounds && ((Leaf *)pContext->m_pWorldBounds)->m_nLeafLists > 0)
    {
        for (uint32 i = 0; i < ((Leaf *)pContext->m_pWorldBounds)->m_nLeafLists; ++i)
        {
            LeafList *pList = &((Leaf *)pContext->m_pWorldBounds)->m_pLeafLists[i];
            if (i != 0)
            {
                UserPortal_t *pPortal = &((WorldBsp *)pContext->m_pWorldData)->m_pPortals[pList->m_PortalID];
                if (!(pPortal->m_Flags & 1) || !pContext->m_PortalTest(pPortal))
                    continue;
            }
            g_VisibilityBits = pList->m_pList;
            g_VisibilityBitIndex = 0;
            r_WalkVisibleFastNode(((WorldBsp *)pContext->m_pWorldData)->m_pFastRoot, pObjectBuffer, 0);
        }
    }
    else
    {
        for (uint32 i = 0; i < ((WorldBsp *)pContext->m_pWorldData)->m_nFastNodes; ++i)
        {
            ppObjects = pObjectBuffer;
            count = 0;
            ((void (*)(TagDLink *, LTObject ***, int *))pContext->m_AddObjects)(&((WorldBsp *)pContext->m_pWorldData)->m_pFastNodes[i].m_Objects,
                                  &ppObjects, &count);
            for (int j = 0; j < (int)count; ++j)
#ifdef RENDERER_SOFT
                // Native software fallback ignores the collector-updated array pointer.
                pContext->m_ObjectCallback(objectScratch[j], pContext->m_UserData);
#else
                pContext->m_ObjectCallback(ppObjects[j], pContext->m_UserData);
#endif
        }
    }
}

void DummyIterateObject(LTObject *pObject, uint32 userData) {}
void DummyIterateLeaf(Leaf *pLeaf, uint32 userData) {}
