// OURS: reconstructed declarations.
#ifndef ENGINE_WORLD_NODE_H
#define ENGINE_WORLD_NODE_H

#include "basetypes_de.h"

// BSP node stride 0x34 from the native w_LoadWorldBsp allocation.
// Node_t::m_Flags of the two leaf markers NODE_IN / NODE_OUT.
#define NF_IN           1
#define NF_OUT          2
#define NF_SPLITS       8           // OURS: set on every node by the loader, not on the two markers

struct Node_t
{
    DDWORD          m_Flags;            // +0x00 (8 after loading)
    struct WorldPoly_t *m_pPoly;        // +0x04
    DPlane          *m_pPlane;          // +0x08
    D_WORD          m_PlaneType;        // +0x0c 0..5 = +x, -x, +y, -y, +z, -z; 6 = any
    D_WORD          m_Unknown0E;
    struct Leaf_t   *m_pLeaf;           // +0x10
    struct WorldBsp_t *m_pWorldBsp;     // +0x14
    DVector         m_Center;           // +0x18
    float           m_Radius;           // +0x24
    struct FastNode_t *m_pFastNode;     // +0x28
    struct Node_t   *m_Sides[2];        // +0x2c

#ifdef RENDERER_SOFT
    Node_t() {}
    // LT1 constructor of the two leaf markers (engine/objects/de_objects.cpp).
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

// obj_FindMinimumNode confirms the object list at +0, the BSP node pointer
// at +0x0c and the children at +0x10.
struct FastNode_t
{
    DLink           m_Objects;          // +0x00
    struct Node_t   *m_pNode;           // +0x0c
    struct FastNode_t *m_Sides[2];      // +0x10
};

#endif
