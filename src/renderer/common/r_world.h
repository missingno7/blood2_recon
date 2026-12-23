#ifndef R_WORLD_H
#define R_WORLD_H

struct MainWorld;
struct WorldBsp_t;
struct SceneDesc_t;
struct WorldPoly_t;
struct Leaf_t;
class DObject;
struct VisitPVSRequest;
struct PanningSkyInfo;
struct LMVertex;
class TLVertex;

extern MainWorld *g_pMainWorld;
extern WorldBsp_t *g_pWorldBsp;
extern SceneDesc_t *g_pSceneDesc;
extern DObject **g_pMaxStackPos;
extern VisitPVSRequest *g_pVisitPVSRequest; // Shared with the software collector for its frame code.
extern PanningSkyInfo *g_pPanningSkyInfo;
extern LMVertex *g_pLMClipVerts;
extern float g_SkyPanOffsets[2];
extern float g_SkyPanScale[2];
extern int g_nSkyPortals, g_nVisibleLeaves;
extern int g_nWorldPoliesDrawn, g_nWorldPoliesProcessed;
extern float g_TriAreaDrawn;

void DummyIterateLeaf(Leaf_t *pLeaf, void *pUser);
void DummyIterateObject(DObject *pObject, void *pUser);
void VisitPVS(VisitPVSRequest *pRequest); // d3d.ren 2.1 RVA 0x40860.
void r_QueueFlatPoly(WorldPoly_t *pPoly); // d3d.ren 2.1 RVA 0x169e0.
void r_ReallyDrawFlatPoly(WorldPoly_t *pPoly); // d3d.ren 2.1 RVA 0x17dc0.
int r_SetLightmap(WorldPoly_t *pPoly);
void r_DrawSkyObjects();

typedef void (*PolyFn)(WorldPoly_t *pPoly);

extern PolyFn g_FlatFn, g_GouraudFn, g_LightmapFn, g_PanningSkyFn;

#endif
