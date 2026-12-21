// OURS: reconstructed declarations.
#ifndef ENGINE_WORLD_FAST_NODE_H
#define ENGINE_WORLD_FAST_NODE_H

#include "dlink.h"

// obj_FindMinimumNode confirms the object list at +0, the BSP node pointer
// at +0x0c and the children at +0x10.
struct FastNode_t
{
    DLink           m_Objects;          // +0x00
    struct Node_t   *m_pNode;           // +0x0c
    struct FastNode_t *m_Sides[2];      // +0x10
};

#endif
