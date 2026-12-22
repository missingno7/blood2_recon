#ifndef R_WORLD_BSP_H
#define R_WORLD_BSP_H

#include "r_common.h"

struct FastNode_t;
struct Leaf_t;
struct Node_t;
struct UserPortal_t;
struct WorldPoly_t;

// OURS: renderer-visible world BSP fields. The engine's serialization
// and the renderer's root/leaf/poly loads establish the offsets.
struct WorldBsp_t
{
    uint8 m_Unknown00[0x18];
    FastNode_t *m_pFastNodes;           // +0x18
    uint32 m_nFastNodes;              // +0x1c
    uint8 m_Unknown20[0xc];
    uint32 m_nLeafLists;              // +0x2c
    Leaf_t *m_pLeaves;                  // +0x30
    uint32 m_nLeaves;                 // +0x34
    uint8 m_Unknown38[8];
    uint32 m_nLeafListData;           // +0x40
    Node_t *m_pDrawRoot;                // +0x44
    FastNode_t *m_pFastRoot;            // +0x48
    WorldPoly_t **m_ppPolies;           // +0x4c
    uint32 m_nPolies;                 // +0x50
    uint8 m_Unknown54[8];
    UserPortal_t *m_pPortals;         // +0x5c
    uint8 m_Unknown60[0x80];
    DVector m_ExtentsMin, m_ExtentsMax; // +0xe0, +0xec
    uint8 m_Unknownf8[0x20];
    void *m_pLightmapData;           // +0x118
};

#endif
