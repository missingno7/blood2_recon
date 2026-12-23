// OURS: links between objects and the world BSP, defined in de_objects.cpp. Original header name unknown.
// Function names follow Shogo Linux.
#ifndef ENGINE_OBJECT_NODES_H
#define ENGINE_OBJECT_NODES_H

struct WorldBsp_t;
struct WorldModelInstance_t;
struct PolyGrid_t;

void obj_Init();
void obj_Term();

// Returns the containing FastNode_t or null.
void *obj_AddNodeObjToBsp(WorldBsp_t *pWorldBsp, DObject *pObject, DVector *pPos, float radius);
void obj_RemoveNodeObjFromBsp(DObject *pObject);

void obj_AddPolyGridToLeaves(WorldBsp_t *pWorldBsp, PolyGrid_t *pGrid);
void obj_RemovePolyGridFromLeaves(PolyGrid_t *pGrid);

void obj_SetupWorldModelTransform(WorldModelInstance_t *pWorldModel);

#endif
