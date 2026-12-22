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

extern MainWorld *g_pMainWorld; // d3d.ren 2.1 RVA 0x52a60.
extern WorldBsp_t *g_pWorldBsp; // d3d.ren 2.1 RVA 0x52a64, root at WorldBsp_t +0x44.
extern SceneDesc_t *g_pSceneDesc; // d3d.ren 2.1 RVA 0x52a68, set by r_InitFrame.
extern DObject **g_pMaxStackPos; // d3d.ren 2.1 RVA 0x54fe0.
extern VisitPVSRequest *g_pVisitPVSRequest; // Shared with the software collector for its frame code.
extern PanningSkyInfo *g_pPanningSkyInfo; // d3d.ren 2.1 RVA 0x52a70.
extern LMVertex *g_pLMClipVerts; // Retail RVA 0x54f10, SDK RVA 0x4af00.
extern float g_SkyPanOffsets[2];
extern float g_SkyPanScale[2];
extern int g_nSkyPortals, g_nVisibleLeaves; // d3d.ren 2.1 RVAs 0x529f0, 0x529f4.
extern int g_nWorldPoliesDrawn, g_nWorldPoliesProcessed; // d3d.ren 2.1 RVAs 0x52a10, 0x52a0c.
extern float g_TriAreaDrawn; // d3d.ren 2.1 RVA 0x529e4.

void DummyIterateLeaf(Leaf_t *pLeaf, void *pUser);
void DummyIterateObject(DObject *pObject, void *pUser);
void VisitPVS(VisitPVSRequest *pRequest); // VisitPVS entry, d3d.ren 2.1 RVA 0x40860.
void r_QueueFlatPoly(WorldPoly_t *pPoly); // d3d.ren 2.1 RVA 0x169e0.
void r_ReallyDrawFlatPoly(WorldPoly_t *pPoly); // d3d.ren 2.1 RVA 0x17dc0.
int r_SetLightmap(WorldPoly_t *pPoly);
void r_DrawSkyObjects();

typedef void (*PolyFn)(WorldPoly_t *pPoly);

extern PolyFn g_FlatFn, g_GouraudFn, g_LightmapFn, g_PanningSkyFn;

#endif
