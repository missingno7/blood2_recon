#ifndef R_OBJECT_QUEUES_H
#define R_OBJECT_QUEUES_H

class DLink;
struct StructBank_t;
typedef StructBank_t StructBank;
struct LTObject;
struct SpriteInstance;
struct PolyGrid_t;
struct ViewParams;
struct TagDLink;
struct QueuedObject;

extern StructBank g_ObjectBank; // d3d.ren 2.1 RVA 0x52ad8, soft.ren 2.1 RVA 0x3b978.
extern StructBank g_ObjectQueueBank, g_DLinkBank; // Object queue at d3d.ren 2.1 RVA 0x53018.
extern DLink g_ChromaKeySpriteList, g_SpriteList; // soft.ren 2.1 RVAs 0x5c1d0, 0x5c1dc.
extern DLink g_NoZSpriteList;
extern DLink g_SolidModelList, g_TranslucentModelList; // d3d.ren 2.1 RVAs 0x523f0, 0x523e4.
extern DLink g_SolidPolyGridList, g_TranslucentPolyGridList;
extern DLink g_SolidWorldModelList, g_TranslucentWorldModelList;
extern DLink g_ParticleSystemList; // d3d.ren 2.1 RVA 0x536ec, soft.ren 2.1 RVA 0x5bef8.
extern int g_nParticlesDrawn;

void d3d_FreeObjectQueue(QueuedObject *pObject);
void d3d_InitObjectModules();
void d3d_InitPolyDrawPools();
void d3d_DrawModel(LTObject *pObject);
void d3d_DrawParticleSystem(LTObject *pObject);
void d3d_DrawParticleSystems();
void d3d_DrawSolidPolyGrids();
void d3d_DrawTranslucentPolyGrids();
void d3d_SetTranslucentObjectStates();
void d3d_UnsetTranslucentObjectStates(int bChangeZ);
void d3d_NullPreFrameCallback();
void r_DrawSprite(ViewParams *pParams, SpriteInstance *pInstance);
void r_DrawPolyGrid(PolyGrid_t *pGrid, ViewParams *pParams, int mode);
void r_CollectVisibleObjects(TagDLink *pObjectList, LTObject ***ppObjects, unsigned long *pCount);

#endif
