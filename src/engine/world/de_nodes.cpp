// Leaf markers of the world BSP. Shogo Mac names DE_NODES.cpp in the initializer of this file,
// and the Linux build of Shogo also keeps these two nodes in a file of their own.
// Reconstructed source, not original Monolith source.
#define __DE_NODES_IMPL__        // OURS: world_node.h shows the node constructor to this file.
#include "bdefs.h"
#include "de_world_lt1.h"

LT1_CHECKSIZE(Node_t, 0x34)
LT1_CHECKSIZE(FastNode_t, 0x18)

static Node_t _g_InNode(NF_IN);
static Node_t _g_OutNode(NF_OUT);

Node_t *NODE_IN = &_g_InNode;
Node_t *NODE_OUT = &_g_OutNode;
