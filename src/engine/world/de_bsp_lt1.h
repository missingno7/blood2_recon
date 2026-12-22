// de_bsp_lt1.h -- LithTech 1.0 world BSP, nodes, leaves, polies and surfaces.
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// OURS: extracted from de_world_lt1.h at the WorldData boundary. See that header
// for the main world. Both sets of declarations share the following provenance.
// Names: Shogo Linux server.dll symbols (MainWorld_t, WorldBsp_t, WorldData_t, Node_t, FastNode_t,
//   LightTable_t, FogTable_t, LoadWorldRequest_t, WorldModelInstance_t, NODE_IN/NODE_OUT,
//   FASTNODE_IN/FASTNODE_OUT); member names follow the released AppHeaders / Jupiter / AVP2-
//   Reconstructed where a member has a descendant there (m_Polies, m_Leafs, m_RootNode, m_Sides,
//   m_TextureNames, O/P/Q, m_PBlockTable ...), otherwise they are ours.
// Layouts:  from the Blood II 2.1 Server.dll code of de_mainworld.cpp (w_LoadWorldBsp's reads
//   and allocations, w_DestroyWorldBsp's frees, the memory-use sum: sizeof(WorldBsp_t) = 0x168,
//   sizeof(Node_t) = 0x34, sizeof(Surface_t) = 0x5c, sizeof(Leaf_t) = 0x30, sizeof(MainWorld_t) = 0xcc);
//   cross-checked with the Shogo 2.2 debug server.dll and the d_ren LT1 renderer notes.

#ifndef __DE_BSP_LT1_H__
#define __DE_BSP_LT1_H__

#include "world_bsp_lt1.h"

// A world model's BSPs (0x14 bytes): the world-space copy (moved by w_TransformWorldModel) and the
// untransformed original.
typedef struct WorldData_t
{
    WorldBsp        *m_pWorldBsp;       // +0x00
    WorldBsp        *m_pOriginalBsp;    // +0x04
    DLink           m_Link;             // +0x08 in MainWorld_t::m_WorldModelList
} WorldData;

// The leaf markers of the BSP (de_objects.cpp).
extern Node *NODE_IN, *NODE_OUT;
extern FastNode_t *FASTNODE_IN, *FASTNODE_OUT;

// OURS: external statistics view inferred from mw_ShowMemoryWatches (Client 0x35ed0).
// de_mainworld.cpp owns and updates the counter in both builds.
#ifdef DE_CLIENT_COMPILE
extern DDWORD g_WorldGeometryMemory;
#endif

#endif  // __DE_BSP_LT1_H__
