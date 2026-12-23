// OURS: renderer segment query declarations. Original file name unknown.
// The Node_t prefix follows the engine layout. Reconstructed source, not original Monolith source.
#ifndef LT1_SEGMENT_QUERY_H
#define LT1_SEGMENT_QUERY_H
#include "r_common.h"
#include "r_bsp_node.h"
#include <stddef.h>
struct WorldPoly_t;
// OURS: hit-plane name. The cloud pass calls its empty constructor (retail 0xc380, SDK 0xddd0).
struct OursModelPlaneHit : DPlane { OursModelPlaneHit(); };
typedef void (*OursNodeVisitCallback)(Node_t *);
typedef char OursPortNodeSize[(sizeof(Node_t)==0x34)?1:-1];
typedef char OursPortNodeChildren[(offsetof(Node_t,m_Sides)==0x2c)?1:-1];
// The callback runs before splitter distance reads. Outputs can alias inputs.
// Preserve the store and reread order when they do.
Node_t *IntersectLine(Node_t *, DVector *, DVector *, DVector *,
                              DPlane *, OursNodeVisitCallback);
#endif
