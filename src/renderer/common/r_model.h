#ifndef R_MODEL_H
#define R_MODEL_H

#include "r_common.h"

struct LTObject;
struct AnimTracker;
struct Model;
class TLVertex;

extern DDWORD g_TempWarbleOffset; // d3d.ren 2.1 RVA 0x52420, SDK RVA 0x48414, soft.ren 2.1 RVA 0x3d000.
extern float g_ModelWarbleBetween; // d3d.ren 2.1 RVA 0x52424 (glx.ren: g_ModelWarbleBetween).
extern float g_ModelWarbleOffset; // d3d.ren 2.1 RVA 0x52428, soft.ren 2.1 RVA 0x3d008 (glx.ren: g_ModelWarbleOffset).
extern float g_ModelWarbleTableDiff[32]; // d3d.ren 2.1 RVA 0x5242c.
extern float g_ModelWarbleTable[32]; // d3d.ren 2.1 RVA 0x524ac.
extern float g_EnvUScale, g_EnvVScale; // d3d.ren 2.1 RVAs 0x52530, 0x5252c.
extern float g_EnvUAdd, g_EnvVAdd; // d3d.ren 2.1 RVAs 0x52538, 0x52534.
extern int g_nModelTrisDrawn; // d3d.ren 2.1 RVA 0x52a04.
extern int g_LodNum; // d3d.ren 2.1 RVA 0x52410 (glx.ren: g_LodNum).
extern void *g_TransformedVerts, *g_PseudoIndices, *g_NormalTransforms;
extern void *g_TransformedLightDirs[3];
extern Model *g_pModel; // d3d.ren 2.1 RVA 0x5241c.
extern LTObject *g_pInstance; // d3d.ren 2.1 RVA 0x52418.
extern AnimTracker *g_pTracker; // d3d.ren 2.1 RVA 0x52414.
extern uint8 *g_VisibleNodes;
extern uint32 g_bTintModel;
extern int ours_ModelTriangleAccumulator;
extern float g_ModelShadowLights[9], g_CV_ShadowZRange;

#endif
