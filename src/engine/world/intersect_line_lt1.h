// RECONSTRUCTED HEADER -- Blood II reconstruction project. OURS: LT1 field names.
// The two line walkers and FullIntersectLine share the callback and request.
// Layout from Server.dll 0x1158e and Shogo debug 0x2af84..0x2b200.
// Compare Jupiter runtime/world/src/intersect_line.h for the API boundary.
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
