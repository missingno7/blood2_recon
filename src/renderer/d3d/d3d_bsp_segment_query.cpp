// Reconstructed ordinary source for B2 d3d.ren 0xc390 and SDK 24.2a 0xdde0.
// OURS: function and local names. Node/DVector/DPlane layouts come from the
// verified engine header; visitor is an ordinary void(Node*) callback.
#include "r_slots.h"
#include "lt1_segment_query.h"
#include <stddef.h>

// B2 0xc380 / SDK 24.2a 0xddd0: the hit plane's empty constructor, kept out of line in this unit (mov eax, ecx; ret).
OursModelPlaneHit::OursModelPlaneHit()
{
}
// OURS state names; native stack record is 32 bytes, 400 entries.
struct OursSegmentWalkFrame
{
    Node *deferredSide;
    Node *splitNode;
    DVector splitPoint;
    DVector oldEnd;
};

Node *ours_QueryWorldNode_00c390(Node *rootNode,
                               DVector *objectPos,
                               DVector *queryPos,
                               DVector *hitPoint,
                               OursModelPlaneHit *hitPlane,
                               void (*visitNode)(Node *))
{
    OursSegmentWalkFrame deferred[400];
    OursSegmentWalkFrame *frame = deferred;
    Node *lastCrossing = 0;
    Node *node = rootNode;
    DVector start;
    DVector end;
    VEC_COPY(start, *objectPos);
    VEC_COPY(end, *queryPos);

    for (;;)
    {
        while (node->m_Flags & 1)
        {
            if (frame == deferred)
                return 0;
            --frame;
            lastCrossing = frame->splitNode;
            start = frame->splitPoint;
            end = frame->oldEnd;
            node = frame->deferredSide;
        }

        if (node->m_Flags & 2)
        {
            if (lastCrossing)
            {
                VEC_COPY(*hitPoint, start);
                if (VEC_DOT(*objectPos, lastCrossing->m_pPlane->m_Normal)
                    - lastCrossing->m_pPlane->m_Dist > 0.0f)
                {
                    hitPlane->values[0] = lastCrossing->m_pPlane->m_Normal.x;
                    hitPlane->values[1] = lastCrossing->m_pPlane->m_Normal.y;
                    hitPlane->values[2] = lastCrossing->m_pPlane->m_Normal.z;
                    hitPlane->values[3] = lastCrossing->m_pPlane->m_Dist;
                }
                else
                {
                    hitPlane->values[0] = -lastCrossing->m_pPlane->m_Normal.x;
                    hitPlane->values[1] = -lastCrossing->m_pPlane->m_Normal.y;
                    hitPlane->values[2] = -lastCrossing->m_pPlane->m_Normal.z;
                    hitPlane->values[3] = -lastCrossing->m_pPlane->m_Dist;
                }
            }
            return lastCrossing;
        }

        if (visitNode)
            visitNode(node);

        const DPlane *plane = node->m_pPlane;
        const float startDistance = VEC_DOT(plane->m_Normal, start) - plane->m_Dist;
        const float endDistance = VEC_DOT(plane->m_Normal, end) - plane->m_Dist;

        if (startDistance > -0.1f && endDistance > -0.1f)
            node = node->m_Sides[1];
        else if (startDistance < 0.1f && endDistance < 0.1f)
            node = node->m_Sides[0];
        else
        {
            const int nearSide = startDistance > 0.0f;
            const float fraction = -startDistance / (endDistance - startDistance);
            VEC_LERP(frame->splitPoint, start, end, fraction);
            frame->deferredSide = node->m_Sides[!nearSide];
            VEC_COPY(frame->oldEnd, end);
            frame->splitNode = node;
            VEC_COPY(end, frame->splitPoint);
            ++frame;
            node = node->m_Sides[nearSide];
        }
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
