#ifndef R_BSP_NODE_H
#define R_BSP_NODE_H

#include "r_common.h"

struct WorldPoly_t;
struct WorldBsp_t;
struct Leaf_t;
struct TagDLink;

struct Node_t
{
    uint32 m_Flags;
    WorldPoly_t *m_pPoly;
    DPlane *m_pPlane;
    WORD m_PlaneType, m_Unknown0e;
    Leaf_t *m_pLeaf;
    WorldBsp_t *m_pWorldBsp;
    DVector m_Center;
    float m_Radius;
    TagDLink *m_pFastObjects; // Node_t +0x28: FastNode starts with a DLink sentinel.
    Node_t *m_Sides[2];

    Node_t() {}
    // LT1 constructor of the two leaf markers (engine/objects/de_objects.cpp).
    Node_t(uint32 flags)
    {
        m_Flags = flags;
        m_pPoly = 0;
        m_pPlane = 0;
        m_PlaneType = 0;
        m_pLeaf = 0;
        m_pWorldBsp = 0;
        VEC_INIT(m_Center)
        m_Radius = 0.0f;
        m_pFastObjects = 0;
        m_Sides[0] = m_Sides[1] = 0;
    }
};

#endif
