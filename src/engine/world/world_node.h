// OURS: reconstructed declarations.
#ifndef ENGINE_WORLD_NODE_H
#define ENGINE_WORLD_NODE_H

#include "basetypes_de.h"

// BSP node stride 0x34 from the native w_LoadWorldBsp allocation.
// Node_t::m_Flags of the two leaf markers NODE_IN / NODE_OUT.
#define NF_IN           1
#define NF_OUT          2

typedef struct Node_t
{
    DDWORD          m_Flags;            // +0x00 (8 after loading)
    struct WorldPoly_t *m_pPoly;           // +0x04
    DPlane          *m_pPlane;          // +0x08
    D_WORD          m_PlaneType;        // +0x0c 0..5 = +x, -x, +y, -y, +z, -z; 6 = any
    D_WORD          m_Unknown0E;
    struct Leaf_t   *m_pLeaf;           // +0x10
    struct WorldBsp_t *m_pWorldBsp;     // +0x14
    DVector         m_Center;           // +0x18
    float           m_Radius;           // +0x24
    struct FastNode_t *m_pFastNode;     // +0x28
    struct Node_t   *m_Sides[2];        // +0x2c

} Node;

#endif
