#ifndef R_WORLD_H
#define R_WORLD_H

struct MainWorld;
struct WorldBsp_t;
struct LMSceneDesc;
struct WorldPoly_t;
struct Leaf_t;
struct LTObject;
struct TagDrawContext;
struct PanningSkyInfo;
struct WorldLMVertex;
class TLVertex;

extern MainWorld *g_pMainWorld; // d3d.ren 2.1 RVA 0x52a60.
extern WorldBsp_t *g_pWorldBsp; // d3d.ren 2.1 RVA 0x52a64, root at WorldBsp_t +0x44.
extern LMSceneDesc *g_pSceneDesc; // d3d.ren 2.1 RVA 0x52a68, set by r_InitFrame.
extern LTObject **g_ObjectOutputLimit; // d3d.ren 2.1 RVA 0x54fe0.
extern TagDrawContext *g_pTagDrawContext;
extern PanningSkyInfo *g_pPanningSkyInfo; // d3d.ren 2.1 RVA 0x52a70.
extern WorldLMVertex *g_pWorldLMClipVerts; // Retail RVA 0x54f10, SDK RVA 0x4af00.
extern float g_PanningSkyUOffset, g_PanningSkyVOffset;
extern float g_PanningSkyUScale, g_PanningSkyVScale;
extern int g_nSkyPortals, g_nVisibleLeaves; // d3d.ren 2.1 RVAs 0x529f0, 0x529f4.
extern int g_nWorldPoliesDrawn, g_nWorldPoliesProcessed; // d3d.ren 2.1 RVAs 0x52a10, 0x52a0c.
extern float g_TriAreaDrawn; // d3d.ren 2.1 RVA 0x529e4.

void DummyIterateLeaf(Leaf_t *pLeaf, unsigned long userData);
void DummyIterateObject(LTObject *pObject, unsigned long userData);
void r_RenderWorldBlocks(TagDrawContext *pContext); // VisitPVS entry, d3d.ren 2.1 RVA 0x40860.
void r_QueueFlatPoly(WorldPoly_t *pPoly); // d3d.ren 2.1 RVA 0x169e0.
void r_ReallyDrawFlatPoly(WorldPoly_t *pPoly); // d3d.ren 2.1 RVA 0x17dc0.
int r_BindCachedLightmap(WorldPoly_t *pPoly);
void r_DrawSkyObjects();

typedef void (*PolyFn)(WorldPoly_t *pPoly);

extern PolyFn g_FlatFn, g_GouraudFn, g_LightmapFn, g_PanningSkyFn;

#endif
