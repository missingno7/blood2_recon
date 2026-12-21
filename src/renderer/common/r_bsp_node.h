#ifndef R_BSP_NODE_H
#define R_BSP_NODE_H

#include "r_common.h"

struct WorldPoly;
struct WorldBsp;
struct Leaf;
struct TagDLink;

struct Node
{
    uint32 m_Flags;
    WorldPoly *m_pPoly;
    DPlane *m_pPlane;
    WORD m_PlaneType, m_Unknown0e;
    Leaf *m_pLeaf;
    WorldBsp *m_pWorldBsp;
    DVector m_Center;
    float m_Radius;
    TagDLink *m_pFastObjects; // Node +0x28: FastNode starts with a DLink sentinel.
    Node *m_Sides[2];
};

#endif
