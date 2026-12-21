#ifndef R_MODEL_H
#define R_MODEL_H

#include "r_common.h"

struct LTObject;
struct OursAnimTracker;
struct OursModelData;
class TLVertex;

extern DDWORD g_WarbleIndex; // d3d.ren 2.1 RVA 0x52420, SDK RVA 0x48414, soft.ren 2.1 RVA 0x3d000.
extern float g_WarbleScale; // d3d.ren 2.1 RVA 0x52424 (glx.ren: g_ModelWarbleBetween).
extern float g_WarbleStart; // d3d.ren 2.1 RVA 0x52428, soft.ren 2.1 RVA 0x3d008 (glx.ren: g_ModelWarbleOffset).
extern float g_WarbleTable1[32]; // d3d.ren 2.1 RVA 0x5242c.
extern float g_WarbleTable2[32]; // d3d.ren 2.1 RVA 0x524ac.
extern float g_EnvUScale, g_EnvVScale; // d3d.ren 2.1 RVAs 0x52530, 0x5252c.
extern float g_EnvUAdd, g_EnvVAdd; // d3d.ren 2.1 RVAs 0x52538, 0x52534.
extern int g_nModelTrisDrawn; // d3d.ren 2.1 RVA 0x52a04.
extern int ours_ModelFrame; // d3d.ren 2.1 RVA 0x52410 (glx.ren: g_LodNum).
extern void *ours_ModelBuffer94A, *ours_ModelBuffer94B, *ours_ModelPoseBufferA;
extern void *ours_ModelNormalScratch[3];
extern OursModelData *ours_ModelCurrentData; // d3d.ren 2.1 RVA 0x5241c.
extern LTObject *ours_ModelCurrentObject; // d3d.ren 2.1 RVA 0x52418.
extern OursAnimTracker *ours_ModelCurrentTracker; // d3d.ren 2.1 RVA 0x52414.
extern uint8 *ours_ModelNodeVisibility;
extern uint32 ours_ModelOpaquePath;
extern int ours_ModelTriangleAccumulator;
extern float ours_ModelShadowMatrix3x3_523a8[9], ours_ShadowZRange4e108;

#endif
