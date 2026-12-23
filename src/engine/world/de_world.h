// OURS: world loading and transformation entry points. Original file name unknown.
#ifndef ENGINE_DE_WORLD_H
#define ENGINE_DE_WORLD_H


#include "basedefs_de.h"

class DLink;
class DStream;
struct LoadWorldRequest_t;
struct MainWorld_t;
struct WorldBsp_t;
struct WorldData_t;
struct WorldModelInstance_t;
struct WorldPoly_t;
struct WorldPortal_t;

WorldData_t* w_FindWorldModel(DLink *pListHead, char *pName);  // world 0x7b28 (S)
void w_FreeLightmapData(MainWorld_t *pWorld);  // 0x1c010 (S)
void w_GenerateTextureCoordinates(WorldPoly_t *pPoly);  // 0x1c410 (S)
DRESULT w_LoadWorld(LoadWorldRequest_t *pRequest);  // de_mainworld.cpp 0x5bab (S)
DRESULT w_ReadLightmapData(MainWorld_t *pWorld, DStream *pStream);  // 0x1be20 (S)

#endif
