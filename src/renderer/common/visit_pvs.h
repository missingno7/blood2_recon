#ifndef VISIT_PVS_H
#define VISIT_PVS_H

// The engine's visibility request with the world types of the renderer. Original file name unknown.
// Type and function names follow Shogo renderers.
// Reconstructed source, not original Monolith source.
#include "r_bsp_node.h"
#include "r_world_bsp.h"
#include "r_object.h"

typedef WorldBsp_t WorldBsp;

#include "../../engine/world/world_portal.h"
#include "../../engine/world/world_leaf.h"
#include "../../engine/world/visit_pvs.h"

// The engine's record that links one object into one leaf (engine/objects/de_objects.cpp).
struct LeafLink
{
    DLink m_LeafLink;                     // Leaf_t::m_LeafLinks
    DLink m_ObjLink;
    DObject *m_pObject;
};

#endif
