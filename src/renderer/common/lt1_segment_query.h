// Declaration of the BSP line walker for the renderer files that call it. Original file name unknown.
// The walker is src/engine/world/intersect_line.cpp, which the engine and both renderers compile.
// Reconstructed source, not original Monolith source.
#ifndef LT1_SEGMENT_QUERY_H
#define LT1_SEGMENT_QUERY_H
#include "r_common.h"
#include "r_bsp_node.h"

typedef void (*ILineCallback)(Node_t *pNode);

Node_t *IntersectLine(Node_t *pRoot, DVector *pPoint1, DVector *pPoint2,
    DVector *pIPos, DPlane *pIPlane, ILineCallback callback);
#endif
