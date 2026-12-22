// Software BSP segment query. Shogo Mac visit_pvs.cpp names the six-argument IntersectLine.
// A split defers the far segment until the near side has been searched.
#include "r_slots.h"
#include "lt1_segment_query.h"
#include <stddef.h>

// Both software images use this empty constructor (retail 0x8080, SDK 0x81b0).
OursModelPlaneHit::OursModelPlaneHit() {}

// OURS state names; native stack record is 32 bytes, 400 entries.
struct OursSegmentWalkFrame
{
    Node_t *deferredSide;
    Node_t *splitNode;
    DVector splitPoint;
    DVector oldEnd;
};

Node_t *IntersectLine(Node_t *rootNode,
                               DVector *objectPos,
                               DVector *queryPos,
                               DVector *hitPoint,
                               OursModelPlaneHit *hitPlane,
                               void (*visitNode)(Node_t *))
{
    OursSegmentWalkFrame deferred[400];
    OursSegmentWalkFrame *frame = deferred;
    Node_t *lastCrossing = 0;
    Node_t *node = rootNode;
    DVector start;
    DVector end;
    VEC_COPY(start, *objectPos);
    VEC_COPY(end, *queryPos);

    for (;;)
    {
        if (node->m_Flags & NF_IN)
        {
            if (frame == deferred)
                return 0;
            --frame;
            lastCrossing = frame->splitNode;
            start = frame->splitPoint;
            end = frame->oldEnd;
            node = frame->deferredSide;
            continue;
        }

        if (node->m_Flags & NF_OUT)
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
