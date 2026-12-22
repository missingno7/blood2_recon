// Shogo soft.ren _g_InNode and _g_OutNode at the start of the light unit.
// Constructor and flags from the LT1 Node_t in engine/objects/de_objects.cpp.
#include "r_bsp_node.h"
#define NF_IN 1
#define NF_OUT 2

static Node_t _g_InNode(NF_IN);
static Node_t _g_OutNode(NF_OUT);
Node_t *NODE_IN = &_g_InNode;
Node_t *NODE_OUT = &_g_OutNode;
