// BINARY_GUIDED, B2 d3d.ren 2.1 model lighting state and callbacks.
// The source names for the three output globals are OURS labels; their storage
// extents and writes are measured at 0x52354, 0x52360, and 0x5236c.
#include <math.h>
#include <stddef.h>
#include "r_slots.h"
#include "lt1_light_grid.h"
#include "3d_ops.h"

struct LTObject;
struct LMSceneDesc;
struct MainWorld;
struct WorldBsp;
struct Node;
struct PanningSkyInfo;

struct OursModelSceneDescView
{
    uint8 unknown00[0x1c];
    DVector field1c;       // SceneDesc +0x1c; semantic name remains unknown.
    DVector field28;       // SceneDesc +0x28; semantic name remains unknown.
};
struct OursModelHookData
{
    void *object;          // Released ModelHookData +0x00
    uint32 flags;          // +0x04
    uint32 objectFlags;    // +0x08
    DVector *lightAdd;     // +0x0c
};
typedef char OursModelSceneDescViewSize[(sizeof(OursModelSceneDescView) == 0x34) ? 1 : -1];
typedef char OursModelHookDataSize[(sizeof(OursModelHookData) == 0x10) ? 1 : -1];

extern LTObject *ours_ModelCurrentObject;        // B2 +0x52418, shared with d3d_model_core.cpp.
extern uint32 ours_ModelOpaquePath;              // B2 +0x523fc.
extern LMSceneDesc *g_pSceneDesc;                  // B2 +0x52a68.
extern MainWorld *g_pMainWorld;                  // B2 +0x52a60.
extern WorldBsp *g_pWorldBsp;                    // B2 +0x52a64.
extern PanningSkyInfo *g_pPanningSkyInfo;        // B2 +0x52a70.
extern DVector g_GlobalLightScale;               // B2 +0x52a34, common_draw.cpp provider.
extern uint32 g_CloudMapSize[2];                 // B2 +0x52cac, d3d_draw.cpp provider.
extern uint32 g_CloudMapMask[2];                 // B2 +0x52ca4, d3d_draw.cpp provider.
extern uint8 *g_pCloudMapIntensity;              // B2 +0x52cb4, d3d_draw.cpp provider.
int g_CV_CloudMapLight = 1;                          // B2 +0x4e10c, CloudMapLight console link.

// Ordinary global views of three independently measured output locations.
DVector ours_ModelInverseLightColor;             // B2 +0x52354; byte-grid/cloud contribution.
DVector ours_ModelFrameLightColor(0.0f, 0.0f, 0.0f);               // B2 +0x52360; model RGB in 0..255 units.
uint8 ours_ModelFrameAlpha;                      // B2 +0x5236c; byte store only.

// B2 +0x4e0c0 is the released ModelHookData record. Its last field is already
// initialized in the oracle to &ours_ModelFrameLightColor (0x10052360); the
// 68-byte helper updates only the first three fields.
OursModelHookData ours_ModelHookData = { 0, 0, 0, &ours_ModelFrameLightColor };

typedef void (*OursModelHookFn)(OursModelHookData *, void *);
extern void d3d_CalcLightAdd(LTObject *, DVector *);

// BINARY_GUIDED helper at B2 +0x10630 (68 bytes). SceneDesc +0xe8/+0xec are
// the verified model hook and user pointer. The callback's released ABI is
// ModelHookFn(ModelHookData *, void *).
void ours_InvokeModelHook_010630()
{
    uint8 *object = (uint8 *)ours_ModelCurrentObject;
    uint8 *scene = (uint8 *)g_pSceneDesc;
    OursModelHookFn hook;

    // Native (0x10630) loads the object flags before storing the hook data; unit built -O1.
    ours_ModelHookData.objectFlags = *(uint32 *)(object + 0x28);
    ours_ModelHookData.object = object;
    ours_ModelHookData.flags = 1;
    hook = *(OursModelHookFn *)(scene + 0xe8);
    if (hook)
        hook(&ours_ModelHookData, *(void **)(scene + 0xec));
}

static void ours_ClampModelLightColor()
{
    if (ours_ModelFrameLightColor.x < 0.0f)
        ours_ModelFrameLightColor.x = 0.0f;
    else if (ours_ModelFrameLightColor.x > 255.0f)
        ours_ModelFrameLightColor.x = 255.0f;

    if (ours_ModelFrameLightColor.y < 0.0f)
        ours_ModelFrameLightColor.y = 0.0f;
    else if (ours_ModelFrameLightColor.y > 255.0f)
        ours_ModelFrameLightColor.y = 255.0f;

    if (ours_ModelFrameLightColor.z < 0.0f)
        ours_ModelFrameLightColor.z = 0.0f;
    else if (ours_ModelFrameLightColor.z > 255.0f)
        ours_ModelFrameLightColor.z = 255.0f;
}

// The direct call at B2 +0x10680 uses a measured six-argument cdecl query
// seam at +0xc390. The query walks the WorldBsp root against the object position
// and a point 200 units below it, returning a Node and writing two local records.
// Those output fields are kept numeric because the helper's source identity is
// not recovered in this bounded unit.
struct OursModelPlaneHit { float values[4]; };
typedef void (*OursNodeVisitCallback)(Node *);
extern Node *ours_QueryWorldNode_00c390(Node *, DVector *, DVector *, DVector *,
                                        OursModelPlaneHit *, OursNodeVisitCallback);

// BINARY_GUIDED B2 +0x10680 (441 bytes): CloudMapLight modulation for the
// inverse-light RGB vector. The body assumes panning info exists whenever the
// cloud map intensity buffer is present; the native code has no null check.
void ours_ModulateModelLightFromCloud_010680()
{
    uint8 *object = (uint8 *)ours_ModelCurrentObject;
    uint8 *worldBsp = (uint8 *)g_pWorldBsp;
    uint8 *panning = (uint8 *)g_pPanningSkyInfo;
    Node *root;
    float query[3];
    float hit[3];
    OursModelPlaneHit hitPlane;
    Node *node;
    uint8 *poly;
    uint8 *surface;
    float cloudU, cloudV, light;
    int x, y;
    uint32 pixel;

    if (!g_CV_CloudMapLight || !g_pCloudMapIntensity || !g_pWorldBsp)
        return;

    root = *(Node **)(worldBsp + 0x44);
    query[0] = *(float *)(object + 0x38);
    query[1] = *(float *)(object + 0x3c) - 200.0f;
    query[2] = *(float *)(object + 0x40);
    node = ours_QueryWorldNode_00c390(root, (DVector *)(object + 0x38),
                                      (DVector *)query, (DVector *)hit,
                                      &hitPlane, (OursNodeVisitCallback)0);
    // Native10706/10708 rejects a null segment-query result before Node+4.
    if(!node) return;
    poly = *(uint8 **)((uint8 *)node + 0x04);
    if (!poly)
        return;
    surface = *(uint8 **)(poly + 0x10);
    if (!surface)
        return;
    if ((*(uint32 *)(surface + 0x50) & 0x8000) == 0)
        return;

    cloudU = (*(float *)(panning + 0x04) + *(float *)(object + 0x38)) /
             *(float *)(panning + 0x0c);
    cloudV = (*(float *)(panning + 0x08) + *(float *)(object + 0x40)) /
             *(float *)(panning + 0x10);
    x = (int)cloudU;
    y = (int)cloudV;
    x &= (int)g_CloudMapMask[0];
    y &= (int)g_CloudMapMask[1];
    pixel = (uint32)x + (uint32)y * g_CloudMapSize[0];

    light = (*(float *)(object + 0x3c) - hit[1]) * 0.0025f;
    light += (float)g_pCloudMapIntensity[pixel] * (1.0f / 255.0f);
    if (light < 0.2f)
        light = 0.2f;
    else if (light > 1.0f)
        light = 1.0f;

    ours_ModelInverseLightColor.x *= light;
    ours_ModelInverseLightColor.y *= light;
    ours_ModelInverseLightColor.z *= light;
}

// BINARY_GUIDED B2 +0x10840 (1038 bytes). The scene's +0x1c/+0x28 vectors keep
// numeric field labels because the public SceneDesc confirms their locations,
// not their semantic names. 0x10680 is an explicit measured helper boundary.
void ours_SetupModelFrameState()
{
    uint8 *object = (uint8 *)ours_ModelCurrentObject;
    OursModelSceneDescView *scene = (OursModelSceneDescView *)g_pSceneDesc;
    DVector dynamicAdd;
    SpriteRGB sample;
    uint32 objectFlags = *(uint32 *)(object + 0x28);
    float *globalScale = &g_GlobalLightScale.x;

    ours_ModelFrameAlpha = object[0x33];
    if (ours_ModelOpaquePath)
    {
        ours_ModelFrameLightColor.x = 0.0f;
        ours_ModelFrameLightColor.y = 0.0f;
        ours_ModelFrameLightColor.z = 0.0f;
    }
    else
    {
        ours_ModelFrameLightColor.x = (float)object[0x30];
        ours_ModelFrameLightColor.y = (float)object[0x31];
        ours_ModelFrameLightColor.z = (float)object[0x32];
    }

    ours_ModelFrameLightColor.x += scene->field1c.x;
    ours_ModelFrameLightColor.y += scene->field1c.y;
    ours_ModelFrameLightColor.z += scene->field1c.z;

    if (objectFlags & 0x200)
    {
        ours_ModelFrameLightColor.x *= globalScale[0];
        ours_ModelFrameLightColor.y *= globalScale[1];
        ours_ModelFrameLightColor.z *= globalScale[2];
        ours_ClampModelLightColor();
        ours_InvokeModelHook_010630();
        ours_ModelInverseLightColor.x = (255.0f - ours_ModelFrameLightColor.x) * globalScale[0];
        ours_ModelInverseLightColor.y = (255.0f - ours_ModelFrameLightColor.y) * globalScale[1];
        ours_ModelInverseLightColor.z = (255.0f - ours_ModelFrameLightColor.z) * globalScale[2];
        return;
    }

    d3d_CalcLightAdd(ours_ModelCurrentObject, &dynamicAdd);
    ours_ModelFrameLightColor.x = (ours_ModelFrameLightColor.x + dynamicAdd.x) * globalScale[0];
    ours_ModelFrameLightColor.y = (ours_ModelFrameLightColor.y + dynamicAdd.y) * globalScale[1];
    ours_ModelFrameLightColor.z = (ours_ModelFrameLightColor.z + dynamicAdd.z) * globalScale[2];
    ours_ClampModelLightColor();
    ours_InvokeModelHook_010630();

    ours_ModelInverseLightColor.x = (255.0f - ours_ModelFrameLightColor.x) * globalScale[0];
    ours_ModelInverseLightColor.y = (255.0f - ours_ModelFrameLightColor.y) * globalScale[1];
    ours_ModelInverseLightColor.z = (255.0f - ours_ModelFrameLightColor.z) * globalScale[2];

    if (g_pMainWorld)
    {
        w_GetLightVal((SpriteLightTable *)((uint8 *)g_pMainWorld + 0x2c),
                      (DVector *)(object + 0x38), &sample);
        ours_ModelInverseLightColor.x = (float)sample.r;
        ours_ModelInverseLightColor.y = (float)sample.g;
        ours_ModelInverseLightColor.z = (float)sample.b;
    }
    else
    {
        ours_ModelInverseLightColor.x = 0.0f;
        ours_ModelInverseLightColor.y = 0.0f;
        ours_ModelInverseLightColor.z = 0.0f;
    }

    ours_ModelInverseLightColor.x = (ours_ModelInverseLightColor.x + scene->field28.x) * globalScale[0];
    if (ours_ModelInverseLightColor.x > (255.0f - ours_ModelFrameLightColor.x) * globalScale[0])
        ours_ModelInverseLightColor.x = (255.0f - ours_ModelFrameLightColor.x) * globalScale[0];
    ours_ModelInverseLightColor.y = (ours_ModelInverseLightColor.y + scene->field28.y) * globalScale[1];
    if (ours_ModelInverseLightColor.y > (255.0f - ours_ModelFrameLightColor.y) * globalScale[1])
        ours_ModelInverseLightColor.y = (255.0f - ours_ModelFrameLightColor.y) * globalScale[1];
    ours_ModelInverseLightColor.z = (ours_ModelInverseLightColor.z + scene->field28.z) * globalScale[2];
    if (ours_ModelInverseLightColor.z > (255.0f - ours_ModelFrameLightColor.z) * globalScale[2])
        ours_ModelInverseLightColor.z = (255.0f - ours_ModelFrameLightColor.z) * globalScale[2];

    ours_ModulateModelLightFromCloud_010680();
}

extern void *ours_ModelNormalScratch[3];    // B2 +0x52378, 3-slot pointer array
extern void *ours_ModelPoseBufferB;          // B2 +0x52344
extern uint32 ours_ModelBufferCapacityCC;   // B2 +0x5234c
extern void *ours_ModelBuffer94B;            // B2 +0x52374
extern void *ours_ModelPoseBufferA;          // B2 +0x52384
extern void *ours_ModelPoseBufferC;          // B2 +0x52388
extern void *ours_ModelBuffer94A;            // B2 +0x52394
extern WORD *ours_ModelIndexBuffer;          // B2 +0x5239c, model-mesh TU
extern uint8 *ours_ModelNodeVisibility;      // B2 +0x523a4
void ours_ReleaseModelModuleInterface(); // native 0x8e90, shadow no-clip unit

// r_SetupWarbleTable (0x12a60) precedes d3d_ModelTerm in this unit: its constant pool is
// followed by this unit's static-initializer pool entry (0x57250) and then by the
// d3d_ModelInit pool (0x57254), so d3d_ModelInit lies in the next unit. Called by
// d3d_draw.cpp when the WarbleScale console value changes.
extern float g_CV_WarbleScale;               // B2 +0x52c50
extern float g_WarbleTable1[32];             // B2 +0x5242c
extern float g_WarbleTable2[32];             // B2 +0x524ac

void r_SetupWarbleTable()
{
    int i;
    float sine, scale, amplitude;

    for (i = 0; i < 32; ++i)
    {
        sine = (float)sin(((float)i * 0.03125f) * 6.2831855f);
        scale = g_CV_WarbleScale;
        // Native clamps only the amplitude term; the raw CVar stays the base.
        amplitude = (1.0f - (scale < 0.0f ? 0.0f : (scale > 1.0f ? 1.0f : scale))) * 0.5f;
        g_WarbleTable2[i] = scale + amplitude + amplitude * sine;
    }
    for (i = 0; i < 32; ++i)
        g_WarbleTable1[i] = g_WarbleTable2[(i + 1) & 31] - g_WarbleTable2[i];
}

// d3d_ModelTerm (0x12b10) is the last function of this unit before its static initializer (0x12bf0)
// and compiles exact only with the unit's -O1 flags; moved here from d3d_model_module_lifecycle.cpp.
// the native order; dfree itself owns null handling.
void d3d_ModelTerm()
{
    // B2 uses a pointer loop over the three-slot model-normal scratch array.
    int i;

    for (i = 0; i < 3; ++i)
    {
        if (ours_ModelNormalScratch[i])
        {
            dfree(ours_ModelNormalScratch[i]);
            ours_ModelNormalScratch[i] = 0;
        }
    }

    dfree(ours_ModelIndexBuffer);
    ours_ModelIndexBuffer = 0;
    dfree(ours_ModelNodeVisibility);
    ours_ModelNodeVisibility = 0;
    dfree(ours_ModelBuffer94B);
    ours_ModelBuffer94B = 0;
    dfree(ours_ModelBuffer94A);
    ours_ModelBuffer94A = 0;
    dfree(ours_ModelPoseBufferA);
    ours_ModelPoseBufferA = 0;
    ours_ModelBufferCapacityCC = 0;
    dfree(ours_ModelPoseBufferC);
    ours_ModelPoseBufferC = 0;
    dfree(ours_ModelPoseBufferB);
    ours_ModelPoseBufferB = 0;
    ours_ReleaseModelModuleInterface();
}
