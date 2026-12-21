// BINARY_GUIDED renderer/port ABI; engine Node_t confirms the offsets.
// Partial Node field names and the logical query name are OURS. Unknown
// bytes preserve the measured prefix without inventing other semantics.
#ifndef OURS_LT1_SEGMENT_QUERY_H
#define OURS_LT1_SEGMENT_QUERY_H
#include "r_common.h"
#include <stddef.h>
struct WorldPoly;
struct Node
{
    uint32 m_Flags;
    WorldPoly *m_pPoly;
    DPlane *m_pPlane;
    uint8 m_Unknown0c[0x20];
    Node *m_Sides[2];
};
// The hit plane has an out-of-line empty constructor (B2 0xc380 / SDK 0xddd0, the first function of the
// segment-query unit): the cloud light modulation constructs its local with a call. OURS name.
struct OursModelPlaneHit { OursModelPlaneHit(); float values[4]; };
typedef void (*OursNodeVisitCallback)(Node *);
typedef char OursPortNodeSize[(sizeof(Node)==0x34)?1:-1];
typedef char OursPortNodeChildren[(offsetof(Node,m_Sides)==0x2c)?1:-1];
// Callback runs before splitter distance reads. Outputs can alias inputs;
// the source query preserves the native store/reread sequence. Fixed stack
// capacity and world-tree validity remain native asset preconditions.
Node *ours_QueryWorldNode_00c390(Node *, DVector *, DVector *, DVector *,
                              OursModelPlaneHit *, OursNodeVisitCallback);
#endif
