// OURS: BSP node and fast-node declarations. Original file name unknown.
#ifndef ENGINE_WORLD_NODE_H
#define ENGINE_WORLD_NODE_H

#include "basetypes_de.h"
#include "dlink.h"

// BSP node stride 0x34 from the native w_LoadWorldBsp allocation.
// Node_t::m_Flags of the two leaf markers NODE_IN / NODE_OUT.
#define NF_IN           1
#define NF_OUT          2
#define NF_SPLITS       8           // OURS: set on every node by the loader, not on the two markers

struct Node_t
{
    DDWORD          m_Flags;            // +0x00 (8 after loading)
    struct WorldPoly_t *m_pPoly;
    DPlane          *m_pPlane;
    D_WORD          m_PlaneType;        // +0x0c 0..5 = +x, -x, +y, -y, +z, -z; 6 = any
    D_WORD          m_Unknown0E;
    struct Leaf_t   *m_pLeaf;
    struct WorldBsp_t *m_pWorldBsp;
    DVector         m_Center;
    float           m_Radius;
    struct FastNode_t *m_pFastNode;
    struct Node_t   *m_Sides[2];

#if defined(RENDERER_SOFT) || defined(__DE_NODES_IMPL__)
    // LT1 constructor of the two leaf markers (engine/world/de_nodes.cpp).
    Node_t(DDWORD flags)
    {
        m_Flags = flags;
        m_pPoly = 0;
        m_pPlane = 0;
        m_PlaneType = 0;
        m_pLeaf = 0;
        m_pWorldBsp = 0;
        VEC_INIT(m_Center)
        m_Radius = 0.0f;
        m_pFastNode = 0;
        m_Sides[0] = m_Sides[1] = 0;
    }
#endif
};

// The fast tree links objects to BSP nodes and branches to two child nodes.
struct FastNode_t
{
    DLink           m_Objects;
    struct Node_t   *m_pNode;
    struct FastNode_t *m_Sides[2];
};

#endif
