// Recovered ordinary source (written-unproven) for B2 d3d.ren 0xC390..0xC642.
// OURS: function and local names. Node/DVector/DPlane layouts come from the
// verified engine header; visitor is an ordinary void(Node*) callback.
#include "r_slots.h"
#include "lt1_segment_query.h"
#include <stddef.h>

// B2 0xc380 / SDK 24.2a 0xddd0: the hit plane's empty constructor, kept out of line in this unit (mov eax, ecx; ret).
OursModelPlaneHit::OursModelPlaneHit()
{
}
struct OursSegmentWalkFrame
{
    Node *deferredSide;
    Node *splitNode;
    float splitPoint[3];
    float oldEnd[3];
};

static float ours_SignedDistanceToNodePlane(const Node *node, const float point[3])
{
    const DPlane *plane = node->m_pPlane;
    return plane->m_Normal.x * point[0]
         + plane->m_Normal.y * point[1]
         + plane->m_Normal.z * point[2]
         - plane->m_Dist;
}

Node *ours_QueryWorldNode_00c390(Node *rootNode,
                               DVector *objectPos,
                               DVector *queryPos,
                               DVector *hitPoint,
                               OursModelPlaneHit *hitPlane,
                               void (*visitNode)(Node *))
{
    OursSegmentWalkFrame deferred[400]; // Native reserves 0x3200 bytes: 400 x 0x20.
    unsigned int deferredCount = 0;
    Node *node = rootNode;
    Node *lastCrossing = 0;
    float start[3] = { objectPos->x, objectPos->y, objectPos->z };
    float end[3] = { queryPos->x, queryPos->y, queryPos->z };

    for (;;)
    {
        if ((node->m_Flags & 1) != 0) // NODE_OUT: resume the saved far-side interval.
        {
            if (deferredCount == 0)
                return 0;

            const OursSegmentWalkFrame &frame = deferred[--deferredCount];
            lastCrossing = frame.splitNode;
            node = frame.deferredSide;
            start[0] = frame.splitPoint[0];
            start[1] = frame.splitPoint[1];
            start[2] = frame.splitPoint[2];
            end[0] = frame.oldEnd[0];
            end[1] = frame.oldEnd[1];
            end[2] = frame.oldEnd[2];
            continue;
        }

        if ((node->m_Flags & 2) != 0) // NODE_IN: hit only after crossing a splitter.
        {
            if (!lastCrossing)
                return 0;

            hitPoint->x = start[0];
            hitPoint->y = start[1];
            hitPoint->z = start[2];

            const DPlane *splitPlane = lastCrossing->m_pPlane;
            // Native rereads the original formal after output point stores;
            // preserve that order even if a caller aliases those pointers.
            const float orientationPoint[3] = {objectPos->x,objectPos->y,objectPos->z};
            if (ours_SignedDistanceToNodePlane(lastCrossing,
                                               orientationPoint) > 0.0f)
            {
                hitPlane->values[0] = splitPlane->m_Normal.x;
                hitPlane->values[1] = splitPlane->m_Normal.y;
                hitPlane->values[2] = splitPlane->m_Normal.z;
                hitPlane->values[3] = splitPlane->m_Dist;
            }
            else
            {
                hitPlane->values[0] = 0.0f - splitPlane->m_Normal.x;
                hitPlane->values[1] = 0.0f - splitPlane->m_Normal.y;
                hitPlane->values[2] = 0.0f - splitPlane->m_Normal.z;
                hitPlane->values[3] = 0.0f - splitPlane->m_Dist;
            }
            return lastCrossing;
        }

        if (visitNode)
            visitNode(node); // Native ignores the callback's return value.

        const float startDistance = ours_SignedDistanceToNodePlane(node, start);
        const float endDistance = ours_SignedDistanceToNodePlane(node, end);

        // Native B2 and SDK compare against the open +/-0.1 band. The order is
        // significant: a segment in the band is assigned to side 1 first.
        if (startDistance > -0.1f && endDistance > -0.1f)
        {
            node = node->m_Sides[1];
            continue;
        }
        if (!(startDistance >= 0.1f) && !(endDistance >= 0.1f))
        {
            node = node->m_Sides[0];
            continue;
        }

        const float fraction = startDistance / (startDistance - endDistance);
        const float crossing[3] = {
            start[0] + fraction * (end[0] - start[0]),
            start[1] + fraction * (end[1] - start[1]),
            start[2] + fraction * (end[2] - start[2])
        };
        const unsigned int nearSide = startDistance > 0.0f ? 1u : 0u;
        const unsigned int farSide = nearSide ^ 1u;

        // Native fixed stack has no overflow or null-child branch. Asset tree
        // depth/capacity is an unresolved precondition, not a new safety policy.
        OursSegmentWalkFrame &frame = deferred[deferredCount++];
        frame.deferredSide = node->m_Sides[farSide];
        frame.splitNode = node;
        frame.splitPoint[0] = crossing[0];
        frame.splitPoint[1] = crossing[1];
        frame.splitPoint[2] = crossing[2];
        frame.oldEnd[0] = end[0];
        frame.oldEnd[1] = end[1];
        frame.oldEnd[2] = end[2];

        node = node->m_Sides[nearSide];
        end[0] = crossing[0];
        end[1] = crossing[1];
        end[2] = crossing[2];
    }

}

// r_BindCachedLightmap (B2 0xc6c0) is the last function of this unit: it is called with
// stack arguments from three other units (0xcc44, 0xe08e, 0x394dd) and has no -Qip
// register entry. The cached page view: byte count +8, frame code +0xc, texture +0x14.
struct RTexture;
struct CachedLightmapPage
{
    uint32 m_Unknown00[2];
    uint32 m_MemoryBytes;          // +0x08
    uint32 m_FrameCode;            // +0x0c
    uint32 m_Unknown10;
    LPDIRECT3DTEXTURE2 m_pTexture; // +0x14
};
extern LPDIRECT3DDEVICE3 g_pD3DDevice;
extern RenderStruct *g_pStruct;
extern RTexture *g_pBoundTextures[2];              // 0x10053560
extern int g_LightmapTextureStage;                 // 0x10053078
extern WORD g_CurFrameCode;                        // 0x10052a5c

int r_BindCachedLightmap(WorldPoly *pPoly)
{
    CachedLightmapPage *pPage = *(CachedLightmapPage **)((uint8 *)pPoly + 0x2c);

    if(!pPage)
        return 0;
    if((RTexture *)pPage == g_pBoundTextures[g_LightmapTextureStage])
        return 1;

    if(pPage->m_FrameCode != g_CurFrameCode)
    {
        g_pStruct->m_Unknown40[1] += pPage->m_MemoryBytes; // RenderStruct +0x44
        pPage->m_FrameCode = g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(g_LightmapTextureStage, pPage->m_pTexture);
    g_pBoundTextures[g_LightmapTextureStage] = (RTexture *)pPage;
    return 1;
}
