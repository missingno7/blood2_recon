#ifndef R_OBJECT_QUEUES_H
#define R_OBJECT_QUEUES_H

class DLink;
struct StructBank_t;
typedef StructBank_t StructBank;
class DObject;
struct SpriteInstance_t;
struct PolyGrid_t;
struct ViewParams_t;
struct FastNode_t;
struct PolyQ_t;

extern StructBank g_ObjectDrawBank; // d3d.ren 2.1 RVA 0x52ad8, soft.ren 2.1 RVA 0x3b978.
extern StructBank g_PolyQBank, g_DLinkBank; // Object queue at d3d.ren 2.1 RVA 0x53018.
extern DLink g_SolidSprites, g_TranslucentSprites; // soft.ren 2.1 RVAs 0x5c1d0, 0x5c1dc.
extern DLink g_NoZSprites;
extern DLink g_SolidModels, g_TranslucentModels; // d3d.ren 2.1 RVAs 0x523f0, 0x523e4.
extern DLink g_SolidPolyGrids, g_TranslucentPolyGrids;
extern DLink g_SolidWorldModels, g_TranslucentWorldModels;
extern DLink g_Particles; // d3d.ren 2.1 RVA 0x536ec, soft.ren 2.1 RVA 0x5bef8.
extern int g_nParticlesDrawn;

void r_FreePolyList(PolyQ_t *pObject);
void r_InitObjectModules();
void r_DrawInit();
void r_DrawCommonInit();
void r_DrawModel(DObject *pObject);
void r_DrawParticleSystem(DObject *pObject);
void r_DrawTranslucentParticles();
void r_DrawSolidPolyGrids();
void r_DrawTranslucentPolyGrids();
void d3d_SetTranslucentObjectStates();
void d3d_UnsetTranslucentObjectStates(int bChangeZ);
void d3d_NullPreFrameCallback();
void r_DrawSprite(ViewParams_t *pParams, SpriteInstance_t *pInstance);
void r_DrawPolyGrid(PolyGrid_t *pGrid, ViewParams_t *pParams, int mode);
void AddClientObjects(FastNode_t *pNode, DObject **&ppObjects, int &nObjects);

void	r_TermObjectModules();  // 0x10029d40
void	r_FlushObjectQueues();  // 0x10029d80 (drawobjects.cpp)
void	r_InitObjectQueues();  // 0x10029e10 (drawobjects.cpp)

#endif
