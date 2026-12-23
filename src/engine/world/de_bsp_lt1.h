// BSP data used by world models, collision, and rendering.
// Original file name unknown. OURS: the split from the main world declarations.
// Type names follow Shogo Linux. Members follow released headers, Jupiter, and AVP2-Reconstructed.
// Reconstructed source, not original Monolith source.

#ifndef __DE_BSP_LT1_H__
#define __DE_BSP_LT1_H__

#include "world_bsp_lt1.h"

// A world model's BSPs (0x14 bytes): the world-space copy (moved by w_TransformWorldModel) and the
// untransformed original.
typedef struct WorldData_t
{
    WorldBsp        *m_pWorldBsp;
    WorldBsp        *m_pOriginalBsp;
    DLink           m_Link;             // +0x08 in MainWorld_t::m_WorldModelList
} WorldData;

// The leaf markers of the BSP (de_objects.cpp).
extern Node *NODE_IN, *NODE_OUT;
extern FastNode_t *FASTNODE_IN, *FASTNODE_OUT;

// OURS: declaration for the world geometry memory counter used by mw_ShowMemoryWatches.
#ifdef DE_CLIENT_COMPILE
extern DDWORD g_WorldGeometryMemory;
#endif

#endif  // __DE_BSP_LT1_H__
