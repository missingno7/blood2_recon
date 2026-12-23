// Shared callback and request for line intersection walkers.
// Original file name unknown. Related source: Jupiter runtime/world/src/intersect_line.h.
// OURS: the Blood II field names. Reconstructed source, not original Monolith source.
#ifndef INTERSECT_LINE_LT1_H
#define INTERSECT_LINE_LT1_H

typedef void (*ILineCallback)(Node *pNode);

struct IntersectRequest
{
// Input to the routine.
    DVector         *m_pPoints[2];
    DVector         *m_pIPos;   // Intersection position.
    ILineCallback   m_Callback;

// Output (if it returns TRUE).
    Node			*m_pNodeHit;
};

#endif
