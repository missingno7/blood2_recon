// Blood II reconstruction -- d3d.ren model drawing unit: per-frame model lighting, the model vertex callbacks, the
// model draw body with its visibility test and d3d_DrawModel.
// d3d.ren 2.1 0x10630..0x12c01, SDK 24.2a 0x106e0..0x140c1 (ICL -O1 -Qip). One native unit: the bodies are contiguous
// in this order, d3d_DrawModel calls the body and the visibility test through their -Qip register entries, and the
// .data1 constants form one run (B2 0x57190..0x5726f: the kept w_GetLightVal copy's constant, the discarded
// quat_ConvertToMatrix packet, then the bodies' constants in function order). The retail build compiles the whole unit
// as this one object: the tail (shadow helpers, PreFrame, warble table, term: d3d_model_shadow_helpers.cpp) and the
// module init (d3d_model_module_lifecycle.cpp) are included after d3d_DrawModel, and the unit's four storage words
// B2 0x52340..0x5234c are file-local (what the draw body's code shape needs: no reloads across dalloc/dfree). The SDK
// 24.2a build keeps the tail as separate objects until its draw body's inlined hook dispatch is reconstructed (see
// d3d_model_shadow_helpers.cpp). Merged from d3d_model_frame_lighting.cpp, this
// file and the d3d.ren copies of the common/drawmodel.cpp callbacks; their provenance notes follow per section. The
// file name is ours.

// ---- Per-frame model lighting (B2 0x10630..0x10c4e) ----
// BINARY_GUIDED, B2 d3d.ren 2.1 model lighting state and callbacks.
// The source names for the three output globals are OURS labels; their storage
// extents and writes are measured at 0x52354, 0x52360, and 0x5236c.
#include <math.h>
#include <stddef.h>
#include "r_slots.h"
#include "lt1_light_grid.h"
#include "3d_ops.h"

#ifdef D3D_SDK242
#define OURS_UNIT_FN
#define OURS_UNIT_STATIC
#else
// OURS, retail unit shape (measured on d3d.ren 2.1, B2 0x57190..): this object compiles w_GetLightVal's out-of-line
// copy first (its 1.0 is the pool word 0x57190, the copy itself is the kept one at 0xfde0, -O1), then the discarded
// quat_ConvertToMatrix copy (packet 1, 2, 1, 0 at 0x57194). The three lighting functions are inline functions whose
// out-of-line copies (0x10630, 0x10680, 0x10840) are compiled with the default heuristic only, which keeps the large
// light-grid sample a call (0x10a49); the draw body refuses to expand the lighting setup (inline budget). The
// headers come before those definitions, as the copies' compile order requires.
#include "lt1_light_grid_sample.h"
#include "../../../recon/libs/lt1quat/quat_lt1.h"
#include "lt1_object_transform.h"
#define OURS_UNIT_FN inline
#define OURS_UNIT_STATIC static
#define OURS_MODEL_UNIT_MEMBER      // the included tail files below compile as parts of this object
#endif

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
extern int g_CV_CloudMapLight; // Common convar provider owns native linked storage.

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
OURS_UNIT_FN void ours_InvokeModelHook_010630()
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

// The direct call at B2 +0x10680 uses a measured six-argument cdecl query
// seam at +0xc390. The query walks the WorldBsp root against the object position
// and a point 200 units below it, returning a Node and writing two local records.
// Those output fields are kept numeric because the helper's source identity is
// not recovered in this bounded unit.
#include "lt1_segment_query.h"

// BINARY_GUIDED B2 +0x10680 (441 bytes): CloudMapLight modulation for the
// inverse-light RGB vector. The body assumes panning info exists whenever the
// cloud map intensity buffer is present; the native code has no null check.
OURS_UNIT_FN void ours_ModulateModelLightFromCloud_010680()
{
    OursModelPlaneHit hitPlane;
    DVector query, hit;
    uint8 *object;
    Node *node;
    float cloudU, cloudV, light;
    int x, y;

    if (!g_CV_CloudMapLight || !g_pCloudMapIntensity || !g_pWorldBsp)
        return;

    object = (uint8 *)ours_ModelCurrentObject;
    VEC_COPY(query, *(DVector *)(object + 0x38));
    query.y -= 200.0f;
    node = ours_QueryWorldNode_00c390(*(Node **)((uint8 *)g_pWorldBsp + 0x44), (DVector *)(object + 0x38),
                                      &query, &hit, &hitPlane, (OursNodeVisitCallback)0);
    if(node && node->m_pPoly && *(uint8 **)((uint8 *)node->m_pPoly + 0x10) &&
       (*(uint32 *)(*(uint8 **)((uint8 *)node->m_pPoly + 0x10) + 0x50) & 0x8000))
    {
    cloudU = (((float *)g_pPanningSkyInfo)[1] + *(float *)(object + 0x38)) / ((float *)g_pPanningSkyInfo)[3];
    cloudV = (((float *)g_pPanningSkyInfo)[2] + *(float *)(object + 0x40)) / ((float *)g_pPanningSkyInfo)[4];
    x = (int)cloudU & (int)g_CloudMapMask[0];
    y = (int)cloudV & (int)g_CloudMapMask[1];

    light = (*(float *)(object + 0x3c) - hit.y) * 0.0025f;
    light += (float)g_pCloudMapIntensity[(uint32)x + (uint32)y * g_CloudMapSize[0]] * (1.0f / 255.0f);
    light = DCLAMP(light, 0.2f, 1.0f);

    ours_ModelInverseLightColor.x *= light;
    ours_ModelInverseLightColor.y *= light;
    ours_ModelInverseLightColor.z *= light;
    }
}

// BINARY_GUIDED B2 +0x10840 (1038 bytes). The scene's +0x1c/+0x28 vectors keep
// numeric field labels because the public SceneDesc confirms their locations,
// not their semantic names. 0x10680 is an explicit measured helper boundary.
OURS_UNIT_FN void ours_SetupModelFrameState()
{
    DVector dynamicAdd;
    DVector maxLight;
    SpriteRGB sample;

    ours_ModelFrameAlpha = ((uint8 *)ours_ModelCurrentObject)[0x33];
    if (ours_ModelOpaquePath)
    {
        VEC_INIT(ours_ModelFrameLightColor);
    }
    else
    {
        ours_ModelFrameLightColor.x = (float)((uint8 *)ours_ModelCurrentObject)[0x30];
        ours_ModelFrameLightColor.y = (float)((uint8 *)ours_ModelCurrentObject)[0x31];
        ours_ModelFrameLightColor.z = (float)((uint8 *)ours_ModelCurrentObject)[0x32];
    }

    ours_ModelFrameLightColor.x += ((OursModelSceneDescView *)g_pSceneDesc)->field1c.x;
    ours_ModelFrameLightColor.y += ((OursModelSceneDescView *)g_pSceneDesc)->field1c.y;
    ours_ModelFrameLightColor.z += ((OursModelSceneDescView *)g_pSceneDesc)->field1c.z;

    if (*(uint32 *)((uint8 *)ours_ModelCurrentObject + 0x28) & 0x200)
    {
        ours_ModelFrameLightColor.x *= g_GlobalLightScale.x;
        ours_ModelFrameLightColor.y *= g_GlobalLightScale.y;
        ours_ModelFrameLightColor.z *= g_GlobalLightScale.z;
        VEC_CLAMP(ours_ModelFrameLightColor, 0.0f, 255.0f);
        ours_InvokeModelHook_010630();
        ours_ModelInverseLightColor.x = (255.0f - ours_ModelFrameLightColor.x) * g_GlobalLightScale.x;
        ours_ModelInverseLightColor.y = (255.0f - ours_ModelFrameLightColor.y) * g_GlobalLightScale.y;
        ours_ModelInverseLightColor.z = (255.0f - ours_ModelFrameLightColor.z) * g_GlobalLightScale.z;
        return;
    }

    d3d_CalcLightAdd(ours_ModelCurrentObject, &dynamicAdd);
    ours_ModelFrameLightColor.x = (ours_ModelFrameLightColor.x + dynamicAdd.x) * g_GlobalLightScale.x;
    ours_ModelFrameLightColor.y = (ours_ModelFrameLightColor.y + dynamicAdd.y) * g_GlobalLightScale.y;
    ours_ModelFrameLightColor.z = (ours_ModelFrameLightColor.z + dynamicAdd.z) * g_GlobalLightScale.z;
    VEC_CLAMP(ours_ModelFrameLightColor, 0.0f, 255.0f);
    ours_InvokeModelHook_010630();

    maxLight.x = 255.0f - ours_ModelFrameLightColor.x;
    maxLight.y = 255.0f - ours_ModelFrameLightColor.y;
    maxLight.z = 255.0f - ours_ModelFrameLightColor.z;

    if (g_pMainWorld)
    {
        w_GetLightVal((SpriteLightTable *)((uint8 *)g_pMainWorld + 0x2c),
                      (DVector *)((uint8 *)ours_ModelCurrentObject + 0x38), &sample);
        ours_ModelInverseLightColor.x = (float)sample.r;
        ours_ModelInverseLightColor.y = (float)sample.g;
        ours_ModelInverseLightColor.z = (float)sample.b;
    }
    else
    {
        VEC_INIT(ours_ModelInverseLightColor);
    }

    ours_ModelInverseLightColor.x += ((OursModelSceneDescView *)g_pSceneDesc)->field28.x;
    ours_ModelInverseLightColor.y += ((OursModelSceneDescView *)g_pSceneDesc)->field28.y;
    ours_ModelInverseLightColor.z += ((OursModelSceneDescView *)g_pSceneDesc)->field28.z;
    ours_ModelInverseLightColor.x *= g_GlobalLightScale.x;
    ours_ModelInverseLightColor.y *= g_GlobalLightScale.y;
    ours_ModelInverseLightColor.z *= g_GlobalLightScale.z;

    if (ours_ModelInverseLightColor.x > maxLight.x)
        ours_ModelInverseLightColor.x = maxLight.x;
    if (ours_ModelInverseLightColor.y > maxLight.y)
        ours_ModelInverseLightColor.y = maxLight.y;
    if (ours_ModelInverseLightColor.z > maxLight.z)
        ours_ModelInverseLightColor.z = maxLight.z;

    ours_ModulateModelLightFromCloud_010680();
}

extern void *ours_ModelNormalScratch[3];    // B2 +0x52378, 3-slot pointer array
#ifdef D3D_SDK242
extern void *ours_ModelPoseBufferB;          // B2 +0x52344
extern uint32 ours_ModelBufferCapacityCC;   // B2 +0x5234c
#endif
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

// ---- Model vertex callbacks (B2 0x10c50..0x10ddf; not present in SDK 24.2a) ----
#ifndef D3D_SDK242
// Blood II reconstruction -- LT1 renderers, model drawing unit (partial): the per-vertex projection of model vertices
// into TLVertex (plain and with the "ModelWarble" scale) and the warble index reset. d3d.ren 2.1 0x10c50 / 0x10cd0 /
// 0x10d10 (ICL 3.0 -O2 -Qip), soft.ren 2.1 0xf190 / 0xf210 / 0xf230 (-O2 -Qip -Qrcd: the (int) conversion without the
// truncating control word); no matching copies in the SDK 24.2a builds.
// OURS (own file of the seeded unit renderer_jupiter, for its TLVertex): the projection is the released AppHeaders
// MatVMul_H (matrix_ops.h) storing its 1/w into rhw; the warble scale is a 32-entry wave table walked one step per vertex
// (VEC_MULSCALAR of the AppHeaders). __fastcall as in the binaries (vertex in ecx, output in edx). The AVP2 seed
// setupmodel.cpp FUN_1000ddc5 is the same projection (NEAR_CODEGEN_ONLY). Names and globals ours. This section is the
// d3d.ren copy of recon/renderer/common/drawmodel.cpp, which keeps the soft.ren build.
#include "r_slots.h"
#include "3d_ops.h"

extern DDWORD	g_WarbleIndex;			// d3d.ren 0x10052420, soft.ren 0x1003d000
extern float	g_WarbleScale;			// d3d.ren 0x10052424
extern float	g_WarbleStart;			// d3d.ren 0x10052428, soft.ren 0x1003d008
extern float	g_WarbleTable1[32];		// d3d.ren 0x1005242c
extern float	g_WarbleTable2[32];		// d3d.ren 0x100524ac

void __fastcall d3d_TransformModelVert(DVector *pSrc, TLVertex *pDest, DMatrix *pMat)
{
	pDest->rhw = MatVMul_H(&pDest->m_Vec, pMat, pSrc);
}

void d3d_ResetModelWarble()
{
	g_WarbleIndex = (int)g_WarbleStart;
}

void __fastcall d3d_TransformModelVertWarble(DVector *pSrc, TLVertex *pDest, DMatrix *pMat)
{
	float scale;
	DVector vScaled;

	scale = g_WarbleTable1[g_WarbleIndex & 31] * g_WarbleScale + g_WarbleTable2[g_WarbleIndex & 31];
	g_WarbleIndex++;
	VEC_MULSCALAR(vScaled, *pSrc, scale);
	pDest->rhw = MatVMul_H(&pDest->m_Vec, pMat, &vScaled);
}

#endif

// ---- Model draw: hook callbacks, the draw body, visibility, d3d_DrawModel (B2 0x10de0..0x126cf) ----
// BINARY_DECOMPILED, provisional source for B2 d3d.ren model drawing.
// Address ancestry: B2.1 0x11230 (4943 bytes), 0x12580 (227 bytes),
// 0x12670 (94 bytes); the corresponding B2.0 bodies are byte-identical.
// All added names are OURS. The model-data field labels that remain opaque are
// deliberately expressed as measured offsets in OursModelData rather than as
// claims about the original LithTech source.

#include <math.h>
#include <stddef.h>
#include "r_slots.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include "../../../recon/libs/lt1quat/quat_lt1.h"
#include "../../../recon/engine/DE/win/counter.h"
#include "lt1_object_transform.h"

struct OursModelData;
struct OursModelAnim;
struct LTObject;

// Exact offset view for the model's animation tracker, embedded at object+0x12c.
struct OursAnimTracker
{
    uint8 unknown00[0x14];
    OursModelData *model;                // +0x14 (object+0x140)
#ifndef D3D_SDK242
    // SIBLING_SOURCE_GUIDED: LTAnimTracker::GetModel returns m_TimeRef.m_pModel in the released Jupiter
    // ltanimtracker.h. The B2 tracker record is still the measured flattened view above (model at +0x14).
    // Shogo Mac r_DrawModelObject also reads this pointer through the just-published tracker.
    OursModelData *GetModel() { return model; }
#endif
    uint8 unknown18[8];
    OursModelAnim *previous;             // +0x20
    uint8 unknown24[8];
    uint32 previousFrame;                // +0x2c
    OursModelAnim *current;              // +0x30
    uint8 unknown34[8];
    uint32 currentFrame;                 // +0x3c
    float blend;                         // +0x40
};

// Direct object layout view; members are present only where the binary access is
// measured. In particular, the object model pointer is tracker.model at +0x140.
struct LTObject
{
    uint8 unknown00[0x28];
    uint32 flags;                       // +0x28
    uint8 unknown2c[0x0c];
    DVector position;                   // +0x38
    DRotation rotation;                 // +0x44
    DVector scale;                      // +0x54
    uint8 unknown60[0xcc];
    OursAnimTracker tracker;             // +0x12c
    uint8 unknown170[0x0c];
    uint8 *hiddenNodes;                  // +0x17c
};

// B2 model-data fields read by 0x11230. The counts/pointers are direct reads,
// while most member identities remain OURS/unknown.
struct OursModelData
{
    uint8 unknown00[0x90];
    uint32 count90;                      // +0x90; controls byte map allocation/init
    uint32 count94;                      // +0x94; controls 32-byte and 4-byte buffers
    uint8 unknown98[8];
    uint32 limitA0;                      // +0xa0; compared to selected frame * 2
    uint8 unknownA4[0x0c];
    uint32 limitB0;                      // +0xb0; clamps selected frame
    float fieldB4;                       // +0xb4
    float fieldB8;                       // +0xb8
    float fieldBC;                       // +0xbc
    uint8 unknownC0[8];
    void *arrayC8;                       // +0xc8; 0x40-byte records
    uint32 countCC;                      // +0xcc
    uint8 unknownD0[8];
    float fieldD8;                       // +0xd8; compared against frame phase
};

struct OursAnimBoundView
{
    uint8 unknown00[0x30];
    float radius;                        // +0x30, used by 0x12580
};

struct OursClipPlane
{
    float normal[3];
    float distance;
};

struct OursModelVector3
{
    float x, y, z;
};

// Partial but offset-complete ViewParams view for the model path. These fields
// are subobjects of the existing g_ViewParams object, not separate globals.
struct ViewParams
{
    uint8 unknown000[0x9c];
    DMatrix m_mInvView;                  // +0x09c (B2 +0x525f8)
    DMatrix m_mProjection;               // +0x0dc
    DMatrix m_mView;                     // +0x11c (B2 +0x52678)
    DMatrix m_DeviceTimesProjection;     // +0x15c
    uint8 unknown19c[0x40];
    DMatrix m_FullTransform;             // +0x1dc (B2 +0x52738)
    uint8 unknown21c[0xb4];
    OursClipPlane m_ClipPlanes[6];       // +0x2d0 (B2 +0x5282c)
    OursClipPlane m_ReallyCloseClipPlanes[6]; // +0x330 (B2 +0x5288c)
    uint8 unknown390[0x24];
    DVector m_Pos;                       // +0x3b4 (B2 +0x52910)
};

// Existing scene global's +8 counter pointer, measured at B2 +0x52a68.
struct LMSceneDesc
{
    uint32 drawMode;
    uint32 *renderTicks;
    uint32 *modelTicks;                 // +0x08 counter touched by 0x12670
};

typedef char OursAssert_ModelCount90[(offsetof(OursModelData, count90) == 0x90) ? 1 : -1];
typedef char OursAssert_ModelCount94[(offsetof(OursModelData, count94) == 0x94) ? 1 : -1];
typedef char OursAssert_ModelLimitA0[(offsetof(OursModelData, limitA0) == 0xa0) ? 1 : -1];
typedef char OursAssert_ModelLimitB0[(offsetof(OursModelData, limitB0) == 0xb0) ? 1 : -1];
typedef char OursAssert_ModelArrayC8[(offsetof(OursModelData, arrayC8) == 0xc8) ? 1 : -1];
typedef char OursAssert_ModelCountCC[(offsetof(OursModelData, countCC) == 0xcc) ? 1 : -1];
typedef char OursAssert_TrackerSize[(sizeof(OursAnimTracker) == 0x44) ? 1 : -1];
typedef char OursAssert_AnimRadius[(offsetof(OursAnimBoundView, radius) == 0x30) ? 1 : -1];
typedef char OursAssert_ClipPlaneSize[(sizeof(OursClipPlane) == 0x10) ? 1 : -1];
typedef char OursAssert_ObjectPosition[(offsetof(LTObject, position) == 0x38) ? 1 : -1];
typedef char OursAssert_ObjectRotation[(offsetof(LTObject, rotation) == 0x44) ? 1 : -1];
typedef char OursAssert_ObjectScale[(offsetof(LTObject, scale) == 0x54) ? 1 : -1];
typedef char OursAssert_ObjectTracker[(offsetof(LTObject, tracker) == 0x12c) ? 1 : -1];
typedef char OursAssert_ObjectModel[(offsetof(LTObject, tracker) + offsetof(OursAnimTracker, model) == 0x140) ? 1 : -1];
typedef char OursAssert_ObjectHiddenNodes[(offsetof(LTObject, hiddenNodes) == 0x17c) ? 1 : -1];
typedef char OursAssert_ViewInvView[(offsetof(ViewParams, m_mInvView) == 0x9c) ? 1 : -1];
typedef char OursAssert_ViewMatrix[(offsetof(ViewParams, m_mView) == 0x11c) ? 1 : -1];
typedef char OursAssert_ViewFull[(offsetof(ViewParams, m_FullTransform) == 0x1dc) ? 1 : -1];
typedef char OursAssert_ViewPlanes[(offsetof(ViewParams, m_ClipPlanes) == 0x2d0) ? 1 : -1];
typedef char OursAssert_ViewClosePlanes[(offsetof(ViewParams, m_ReallyCloseClipPlanes) == 0x330) ? 1 : -1];
typedef char OursAssert_ViewPosition[(offsetof(ViewParams, m_Pos) == 0x3b4) ? 1 : -1];
typedef char OursAssert_ViewSize[(sizeof(ViewParams) == 0x3c0) ? 1 : -1];
typedef char OursAssert_ModelVector3[(sizeof(OursModelVector3) == 12) ? 1 : -1];

// Shared renderer state below uses established global names; model-owned
// scratch variables are defined in this candidate TU at their measured RVAs.
extern uint32 g_ClipMask;                          // Existing renderer global, B2 +0x52554
extern float g_NearZ;                              // Existing renderer global, B2 +0x525e4
extern ViewParams g_ViewParams;                    // Existing renderer global, B2 +0x5255c
extern LMSceneDesc *g_pSceneDesc;                  // Existing renderer global, B2 +0x52a68

// Model-owned scratch/working globals, defined by this recovered core TU.
// The first four are the unit's own storage (retail: file-local, the shadow term and the module init in the tail write
// two of them; SDK 24.2a: external, its tail is separate objects).
OURS_UNIT_STATIC uint32 ours_ModelBufferCapacityCCPair;              // B2 +0x52340
OURS_UNIT_STATIC void *ours_ModelPoseBufferB;                        // B2 +0x52344
OURS_UNIT_STATIC void *ours_ModelPoseCurrent;                        // B2 +0x52348
OURS_UNIT_STATIC uint32 ours_ModelBufferCapacityCC;                  // B2 +0x5234c
uint32 ours_ModelBufferCapacity94B;                 // B2 +0x52370
void *ours_ModelBuffer94B;                          // B2 +0x52374
void *ours_ModelNormalScratch[3];                   // B2 +0x52378, 3-slot pointer array
void *ours_ModelPoseBufferA;                        // B2 +0x52384
void *ours_ModelPoseBufferC;                        // B2 +0x52388
uint8 ours_ModelAmbient[4];                         // B2 +0x5238c
uint32 ours_ModelBufferCapacity94A;                 // B2 +0x52390
void *ours_ModelBuffer94A;                          // B2 +0x52394
uint32 ours_ModelBufferCapacity90;                  // B2 +0x523a0
uint8 *ours_ModelNodeVisibility;                    // B2 +0x523a4
OursModelVector3 ours_ModelLightDirection;          // B2 +0x523cc
uint32 ours_ModelOpaquePath;                        // B2 +0x523fc
uint32 ours_ModelMode;                              // B2 +0x52400
float ours_ModelBoundRadius;                        // B2 +0x52404
uint32 ours_ModelFeatureMode;                       // B2 +0x52408
float ours_ModelDistance;                           // B2 +0x5240c
int ours_ModelFrame;                             // B2 +0x52410
OursAnimTracker *ours_ModelCurrentTracker;          // B2 +0x52414
LTObject *ours_ModelCurrentObject;                   // B2 +0x52418
OursModelData *ours_ModelCurrentData;                // B2 +0x5241c

extern uint8 ours_ModelColorBias;                   // B2 +0x52550
extern int g_CV_CoolFog;        // B2 +0x52bec
extern uint32 ours_ModelAlternatePlaneMode;         // B2 +0x52cbc
extern int g_CV_EnvMapAll;             // B2 +0x52c38
extern int g_CV_EnvMapEnable;             // B2 +0x52c34
extern uint32 ours_ModelForceHookMode;              // B2 +0x52bf0
extern uint32 ours_ModelBaseFrame;                  // B2 +0x52b7c
extern float ours_ModelLODScale;                    // B2 +0x4e178
extern uint32 ours_ModelTextureFeature;             // B2 +0x4e190
extern uint32 ours_ModelClipScale;                  // B2 +0x4e0c8
extern int g_CV_DrawModels;                          // Existing renderer console variable, B2 +0x4e180

// Existing APIs and direct helpers identified by the call graph.
extern void ours_SetupModelFrameState();                       // B2 +0x10840; helper identity not yet bound
extern void ours_SampleModelFogAlpha(const float *position, uint8 *rgba); // B2 +0x12e60
extern void ours_DrawModelMeshes(void *renderParams); // B2 +0x29190, matched by SDK +0x27300
extern void ours_BlendModelPose(void *modelArgument, OursModelAnim *animA,
                                OursModelAnim *animB, uint32 frameA,
                                uint32 frameB, float blend,
                                const DMatrix *parent, DMatrix *outputMatrices);
extern void ours_ModelHookDispatch(void *eaxValue, void *edxValue, void *ecxValue); // B2 +0x10e7c
// Existing callbacks recovered in common/drawmodel.cpp; B2 addresses are
// 0x10010c50, 0x10010cd0, and 0x10010d10 respectively.
extern void __fastcall d3d_TransformModelVert(DVector *pSrc, TLVertex *pDest, DMatrix *pMat);
extern void d3d_ResetModelWarble(void);
extern void __fastcall d3d_TransformModelVertWarble(DVector *pSrc, TLVertex *pDest, DMatrix *pMat);
// The empty +0x05200 callback is the existing clipping completion helper.
extern void __fastcall d3d_CopyNoExtra(TLVertex *pDest, TLVertex *pSource);
struct OursModelVertex;
extern void __fastcall ours_ModelHookTarget_10de0(OursModelVertex *, TLVertex *); // target function RVA +0x10de0

// OURS: native shared model callback/TU context.
struct MainWorld;
struct OursModelData;
struct OursModelAnim;
struct OursAnimTracker;
struct OursModelVertex
{
    float position[3];                 // +0x00
    float baseU, baseV;                 // +0x0c
    signed char normalX, normalY, normalZ; // +0x14
    uint8 vertexType;                   // +0x17
    WORD remapA, remapB;                 // +0x18, +0x1a; role unresolved
};
typedef char OursAssert_ModelVertexSize[(sizeof(OursModelVertex) == 0x1c) ? 1 : -1];

extern MainWorld *g_pMainWorld;
// CVar names/links/defaults measured in both tables; C++ owners are OURS.
extern int g_CV_EnvMapEnable, g_CV_EnvMapAll; // Common convar provider owns native linked storage.
extern int g_CV_CoolFog;                // B2 +0x52bec, verified by console-variable table.

extern OursModelData *ours_ModelCurrentData; // B2 +0x5241c.
extern OursAnimTracker *ours_ModelCurrentTracker; // B2 +0x52414.
extern int ours_ModelFrame;               // B2 +0x52410.
extern void *ours_ModelBuffer94B;            // B2 +0x52374, dword lookup/remap table.
extern void *ours_ModelNormalScratch[3];      // B2 +0x52378, measured three-slot buffer array.
extern void *ours_ModelPoseBufferA;           // B2 +0x52384, 64-byte per-type matrix records.
extern void *ours_ModelBuffer94A;              // B2 +0x52394, output stream.
extern DVector ours_ModelInverseLightColor;   // B2 +0x52354.
extern DVector ours_ModelFrameLightColor;     // B2 +0x52360.
extern uint8 ours_ModelFrameAlpha;            // B2 +0x5236c.
extern float g_EnvUScale, g_EnvVScale;        // B2 +0x5252c/+0x52530 as bound by the strict d3d_RenderScene.
extern float g_EnvUAdd, g_EnvVAdd;            // B2 +0x52538/+0x52534.

// BINARY_GUIDED: the zero-argument begin callback uses fastcall register-call lowering.
typedef void (__fastcall *OursModelBeginCallback)(void);
typedef void (__fastcall *OursModelVertexCallback)(OursModelVertex *, TLVertex *);
typedef void (__fastcall *OursModelTransformCallback)(DVector *, TLVertex *, DMatrix *);

// B2 0x3f200 lies in another unit (d3d_model_blend_frame.cpp: a plain stack call from 0x10e70, no register entry).
void ours_BlendFrameVertices_03f200(OursModelData *model, OursModelAnim *animA,
                                    OursModelAnim *animB, uint32 frameA,
                                    uint32 frameB, float blend);

// BINARY_GUIDED B2 +0x10de0 (139 bytes). Registers are logical input/source in
// ECX and output in EDX; only output UVs +0x18/+0x1c are written. The 64-byte
// table rows are per-type matrices (DMatrix records); their owner name is unknown.
// The vertex normal is rotated by the released matrix_ops.h MatVMul_3x3 (the unused z row is dropped by the
// compiler). Native reads both V terms before the tu store (fld 0x1005252c/0x10052534 ahead of fstp [edx+0x18]),
// so both texture coordinates are formed in locals before the stores; the offset-first sums give native's x87
// operand order (lane opus-d3d3, measured).
// UNCERTAIN (scale names): tu multiplies by B2 0x10052530 and tv by 0x1005252c. The strict d3d_RenderScene
// (d3d_draw.cpp, AVP2 seed `g_EnvUScale = g_EnvVScale = ...`; ICL 3.0 stores the inner target first, native
// fst 0x10052530 then fstp 0x1005252c) binds g_EnvVScale to 0x10052530 and g_EnvUScale to 0x1005252c, so the
// names below follow that verified binding. The SDK 24.2a model code pairs the outer (first-stored) scale with
// g_EnvUAdd, which suggests the retail scale names may be swapped; the code bytes do not depend on the names.
void __fastcall ours_ModelHookTarget_10de0(OursModelVertex *source, TLVertex *output)
{
    DVector normal, transformed;
    DMatrix *pMat = &((DMatrix *)ours_ModelPoseBufferA)[source->vertexType];
    float u, v;

    normal.x = (float)source->normalX;
    normal.y = (float)source->normalY;
    normal.z = (float)source->normalZ;
    MatVMul_3x3(&transformed, pMat, &normal);
    u = g_EnvUAdd + transformed.x * g_EnvVScale;
    v = g_EnvVAdd + transformed.y * g_EnvUScale;
    output->tu = u;
    output->tv = v;
}

// OURS: measured 12-byte integer normal record; semantic field names inferred from its dot product.
struct OursModelNormal { int x, y, z; };

// OURS: binary-guided record expansion, native transform precedes the normal-light reads.
#ifndef D3D_SDK242
static void ours_TransformModelRecord(OursModelVertex *source, TLVertex *output, TLVertex *transformOutput,
                                      OursModelTransformCallback transform,
                                      OursModelVertexCallback vertexCallback,
                                      uint32 *palette)
{
    DMatrix *matrix = &((DMatrix *)ours_ModelCurrentData->arrayC8)[source->vertexType];
    transform((DVector *)source->position, transformOutput, matrix);
    OursModelNormal *normal = (OursModelNormal *)ours_ModelNormalScratch[0] + (uint32)source->vertexType;
    int light = source->normalX * normal->x +
                  source->normalY * normal->y +
                  source->normalZ * normal->z;
    output->color = palette[(light + 0x20000) >> 14];
    float u = source->baseU, v = source->baseV;
    output->tu = u;
    output->tv = v;
    vertexCallback(source, output);
}

// SIBLING_GUIDED: Shogo Mac r_SetupVertexLists (0x8124) confirms separate reverse-loop
// transform and colour cursors. Binary-guided offsets and names otherwise remain OURS.
// OURS: native pointer walks and per-channel palette writes at B2 0x10e70.
// The 32-entry local palette extent is inferred from native frame offsets; only 16 entries are filled.
void ours_ModelHookDispatch(void *beginValue, void *transformValue, void *uvValue)
{
    uint8 *tracker = (uint8 *)ours_ModelCurrentTracker;
    OursModelBeginCallback begin = (OursModelBeginCallback)beginValue;
    OursModelTransformCallback transform = (OursModelTransformCallback)transformValue;
    OursModelVertexCallback vertexCallback = (OursModelVertexCallback)uvValue;
    ours_BlendFrameVertices_03f200(ours_ModelCurrentData,
        *(OursModelAnim **)(tracker + 0x20), *(OursModelAnim **)(tracker + 0x30),
        *(uint32 *)(tracker + 0x2c), *(uint32 *)(tracker + 0x3c),
        *(float *)(tracker + 0x40));

    uint8 *model = (uint8 *)ours_ModelCurrentData;
    OursModelVertex *vertices = *(OursModelVertex **)(model + 0x98);
    uint32 start = (*(WORD **)(model + 0xc4))[ours_ModelFrame];
    uint32 vertexCount = *(uint32 *)(model + 0x9c);
    uint32 i;
    OursModelVertex *end = vertices + vertexCount;
    OursModelVertex *first = vertices + start;
    uint32 *remap = (uint32 *)ours_ModelBuffer94B;
    uint32 *pEnd = remap + vertexCount;
    DVector delta, color;
    VEC_COPY(color, ours_ModelFrameLightColor);
    VEC_MULSCALAR(delta, ours_ModelInverseLightColor, 0.0625f);
    uint32 palette[32];
    TLRGB *pColor = (TLRGB *)palette;
    for(i=16; i; --i)
    {
        pColor->r = (uint8)RoundFloatToInt(color.x);
        pColor->g = (uint8)RoundFloatToInt(color.y);
        pColor->b = (uint8)RoundFloatToInt(color.z);
        pColor->a = ours_ModelFrameAlpha;
        VEC_ADD(color, color, delta);
        ++pColor;
    }
    begin();
    OursModelVertex *source;
    uint32 *pRemap = (uint32 *)ours_ModelBuffer94B + start;
    TLVertex *out = (TLVertex *)ours_ModelBuffer94A;
    for(source = first; source < end; ++source)
    {
        *pRemap++ = (uint32)out;
        ours_TransformModelRecord(source, out, out, transform, vertexCallback, palette);
        ++out;
    }
    uint32 count = *(uint32 *)((uint8 *)ours_ModelCurrentData + 0x9c);
    out = (TLVertex *)ours_ModelBuffer94A + (count - start);
    uint32 *mapEnd = pEnd + ours_ModelFrame;
    for(pRemap = pEnd; pRemap < mapEnd; ++pRemap)
        *pRemap = (uint32)out++;

    // BINARY_GUIDED: form the transform cursor before the colour cursor; frame is the index base operand.
    TLVertex *transformOutput = (TLVertex *)ours_ModelBuffer94A + (ours_ModelFrame + *(uint32 *)((uint8 *)ours_ModelCurrentData + 0x9c) - 1 - start);
    out = transformOutput;
    source = end + ours_ModelFrame - 1;
    pRemap = pEnd + ours_ModelFrame - 1;
    for(; source >= end; --source)
    {
        if(*pRemap == (uint32)out)
            ours_TransformModelRecord(source, out, transformOutput, transform, vertexCallback, palette);
        remap[source->remapA] = *pRemap;
        remap[source->remapB] = *pRemap;
        --out;
        --transformOutput;
        --pRemap;
    }
}

#endif

void ours_ModelShadowFinalize_11210()
{
#ifdef D3D_SDK242
    // OURS: three legacy address slots required by SDK 0x10d30; source types/purpose uncertain.
    TLVertex *vertices;
    uint32 vertexCount;
    uint32 *indices;
    ours_ModelHookDispatch(&vertices, &vertexCount, &indices);
#else
    ours_ModelHookDispatch((void *)&d3d_CopyNoExtra,
                          (void *)&d3d_TransformModelVert,
                          (void *)&d3d_CopyNoExtra);
#endif
}

static OursAnimTracker *ours_TrackerFromObject(LTObject *object)
{
    return &object->tracker;
}

static OursModelData *ours_ModelFromObject(LTObject *object)
{
    return object->tracker.model;
}

// OURS: fills count dwords with value. B2 0x12446..0x12474 stores the three operands to stack temporaries and then
// runs `repne stosd` from them: the code of an inline __asm helper (ours; its LT1 name is unknown).
inline void ours_FillDwords(void *pDest, uint32 value, uint32 count)
{
    __asm
    {
        mov ecx, count
        mov edi, pDest
        mov eax, value
        repne stosd
    }
}

// SIBLING_GUIDED: Shogo Linux glx.ren r_SizeAllLists (static; FALSE when an allocation fails, the failing list's
// size is zeroed except for the three light-direction buffers). Expanded into the body by -Qip.
static int r_SizeAllLists()
{
    uint32 i;

    if(ours_ModelCurrentData->count90 > ours_ModelBufferCapacity90)
    {
        dfree(ours_ModelNodeVisibility);
        ours_ModelNodeVisibility = (uint8 *)dalloc(ours_ModelCurrentData->count90 * 4);
        if(!ours_ModelNodeVisibility)
        {
            ours_ModelBufferCapacity90 = 0;
            return 0;
        }
        ours_ModelBufferCapacity90 = ours_ModelCurrentData->count90;
    }
    if(ours_ModelCurrentData->count94 > ours_ModelBufferCapacity94A)
    {
        dfree(ours_ModelBuffer94A);
        ours_ModelBuffer94A = dalloc(ours_ModelCurrentData->count94 * 32);
        if(!ours_ModelBuffer94A)
        {
            ours_ModelBufferCapacity94A = 0;
            return 0;
        }
        ours_ModelBufferCapacity94A = ours_ModelCurrentData->count94;
    }
    if(ours_ModelCurrentData->count94 > ours_ModelBufferCapacity94B)
    {
        dfree(ours_ModelBuffer94B);
        ours_ModelBuffer94B = dalloc(ours_ModelCurrentData->count94 * 4);
        if(!ours_ModelBuffer94B)
        {
            ours_ModelBufferCapacity94B = 0;
            return 0;
        }
        ours_ModelBufferCapacity94B = ours_ModelCurrentData->count94;
    }
    if(ours_ModelCurrentData->countCC > ours_ModelBufferCapacityCC)
    {
        dfree(ours_ModelPoseBufferA);
        ours_ModelPoseBufferA = dalloc(ours_ModelCurrentData->countCC * 64);
        if(!ours_ModelPoseBufferA)
        {
            ours_ModelBufferCapacityCC = 0;
            return 0;
        }
        ours_ModelBufferCapacityCC = ours_ModelCurrentData->countCC;
    }
    if(ours_ModelCurrentData->countCC > ours_ModelBufferCapacityCCPair)
    {
        dfree(ours_ModelPoseBufferC);
        dfree(ours_ModelPoseBufferB);
        ours_ModelPoseBufferB = dalloc(ours_ModelCurrentData->countCC * 64);
        ours_ModelPoseBufferC = dalloc(ours_ModelCurrentData->countCC * 64);
        if(!ours_ModelPoseBufferB || !ours_ModelPoseBufferC)
        {
            ours_ModelBufferCapacityCCPair = 0;
            return 0;
        }
        ours_ModelBufferCapacityCCPair = ours_ModelCurrentData->countCC;
        for(i=0; i < 3; i++)
        {
            dfree(ours_ModelNormalScratch[i]);
            ours_ModelNormalScratch[i] = dalloc(ours_ModelCurrentData->countCC * 12);
            if(!ours_ModelNormalScratch[i])
                return 0;
        }
    }
    return 1;
}

// SIBLING_GUIDED: Shogo Linux glx.ren r_TransformLightDirs (static there): the model light direction into camera
// space, then into every node's space as a 1024-scale vector (B2: one direction, one output list). Inline here (OURS
// inference): as a plain static helper its expansion costs 297 > the 230 -Qip limit and stays a call, while native
// expands it; as an inline clone it reproduces native's inline-argument group and the inverse-view/temp packets.
// The light direction is a float array (OURS spelling; the released inline helpers take a DVector view of it).
// Measured with the CSE region trace (2026-11-01): indexed stores and loads give native's x, z, y negation order and
// the product rows that start with the operand already on the FP stack (z, then y, y); DVector member stores give
// x, y, z and x-first products, in any statement order. Remaining retail residue: the lightDir array base stays
// entry-hoisted. GetModel's argument lowering now ranks transform before lightDir; delta/lightDir remain swapped
// (27 displacement bytes). A two-operation CSE window shift from the previous direct-field entry would place
// the hoisted base after delta too; eliminating hoisting is therefore not a necessary condition.
inline void r_TransformLightDirs()
{
    float lightDir[3];
    DVector nodeDir;
    DVector *pNodeDir = &nodeDir;   // OURS: the node direction's early reference (ICL-LOC-05), native frame order: light direction below it
    DMatrix *pPose;
    int *pScratch;
    uint32 i;
    float mag;

    lightDir[0] = -ours_ModelLightDirection.x;
    lightDir[1] = -ours_ModelLightDirection.y;
    lightDir[2] = -ours_ModelLightDirection.z;
    MatVMul_InPlace_3x3(&g_ViewParams.m_mInvView, (DVector *)lightDir);
    pScratch = (int *)ours_ModelNormalScratch[0];
    pPose = (DMatrix *)ours_ModelPoseCurrent;
    for(i=ours_ModelCurrentData->countCC; i; i--)
    {
        MatVMul_Transposed3x3(pNodeDir, pPose, (DVector *)lightDir);
        mag = (float)sqrt(VEC_MAGSQR(nodeDir));
        if(mag < 0.0001f || mag > 10000.0f)
        {
            nodeDir.x = 1.0f;
            nodeDir.y = 0.0f;
            nodeDir.z = 0.0f;
        }
        else
        {
            VEC_MULSCALAR(nodeDir, nodeDir, 1.0f / mag);
        }
        pScratch[0] = RoundFloatToInt(nodeDir.x * 1024.0f);
        pScratch[1] = RoundFloatToInt(nodeDir.y * 1024.0f);
        pScratch[2] = RoundFloatToInt(nodeDir.z * 1024.0f);
        pScratch += 3;
        ++pPose;
    }
}

// BINARY_DECOMPILED, B2 +0x11230 (static: pure -Qip register entry, object in EAX, called from d3d_DrawModel).
// Publishes the current object/tracker/model, picks the LOD frame from the camera distance, sets up the
// frame lighting, grows the per-model scratch buffers, builds the object transform (handedness flipped), blends
// the pose, transforms the model light direction into every node and hands off to the mesh pass 0x29190.
// SIBLING_GUIDED (Shogo Linux glx.ren r_DrawModelObject, same algorithm): publish order tracker/model/instance,
// the r_SizeAllLists helper, the object transform through the inline d3d_SetupTransformation (its clone holds the
// quaternion expansion, so the -Qip pass-1 budget keeps the view and full-transform MatMul expansions while the
// inverse-view product stays a call, as native), g_pDirTransforms published before the clip-path MatMul, and the
// warble/env-map callback selection. Native's g_DirTransformsSize, g_DirTransforms, g_pDirTransforms and
// g_NormalTransformsSize are unit statics (glx GOTOFF): file-local in the retail one-object unit. Known residue
// (measured, 2026-11-01): the instruction sequence equals native (1,229 instructions); the light direction array's
// frame slot now sorts between the object transform and delta (native: transform, delta, lightDir), leaving 27
// differing displacement bytes, all on delta and lightDir. Every other packet and the instruction order match.
static void ours_DrawModelBody(LTObject *object)
{
    DMatrix transform;
    DMatrix *pTransform;
    DMatrix invViewTransform;
    DMatrix finalTransform;
    DVector delta, lightDir, nodeDir;
    OursModelAnim *pPrevAnim, *pCurAnim;
    float nearTier, farTier, step, mag;
    DMatrix *pPose;
    int *pScratch;
    uint32 i;
    uint8 *pHidden;

    ours_ModelCurrentTracker = &object->tracker;
#ifdef D3D_SDK242
    ours_ModelCurrentData = object->tracker.model;
#else
    ours_ModelCurrentData = ours_ModelCurrentTracker->GetModel();
#endif
    ours_ModelCurrentObject = object;
    if((g_CV_EnvMapAll || (object->flags & 0x20)) && g_CV_EnvMapEnable && g_pStruct->m_pEnvMapTexture)
        ours_ModelFeatureMode = 1;
    else
        ours_ModelFeatureMode = 0;

    if(!ours_ModelAlternatePlaneMode && (object->flags & 0x40))
        return;

    pPrevAnim = ours_ModelCurrentTracker->previous;
    pCurAnim = ours_ModelCurrentTracker->current;
    VEC_SUB(delta, ours_ModelCurrentObject->position, g_ViewParams.m_Pos);
    ours_ModelDistance = (float)sqrt(VEC_MAGSQR(delta));

    nearTier = ours_ModelCurrentData->fieldB4 * ours_ModelLODScale;
    farTier = ours_ModelCurrentData->fieldBC * ours_ModelLODScale;
    step = ours_ModelCurrentData->fieldB8 * ours_ModelLODScale;

    if(ours_ModelTextureFeature && (object->flags & 4) && *((uint8 *)object + 0x33) == 0xff)
        ours_ModelOpaquePath = 1;
    else
        ours_ModelOpaquePath = 0;

    if(nearTier > ours_ModelDistance)
        ours_ModelFrame = 0;
    else if(farTier < ours_ModelDistance)
        return;
    else
        ours_ModelFrame = (int)((ours_ModelDistance - nearTier) / step);

    ours_ModelFrame += ours_ModelBaseFrame;
    if(ours_ModelFrame >= (int)ours_ModelCurrentData->limitB0)
        ours_ModelFrame = ours_ModelCurrentData->limitB0 - 1;
    if(ours_ModelFrame < 0)
        ours_ModelFrame = 0;

    if(ours_ModelDistance >= ours_ModelCurrentData->fieldD8)
        ours_ModelMode = 1;
    else
        ours_ModelMode = 0;

    ours_SetupModelFrameState();
    if((ours_ModelFrame * 2) >= (int)ours_ModelCurrentData->limitA0)
        return;

    if(!r_SizeAllLists())
        return;

    if(ours_ModelClipScale & 0x40)
    {
        g_ClipMask |= 1;
        g_NearZ = 0.01f;
    }

    // The object transform, then the handedness change (negated third column).
    pTransform = &transform;
    d3d_SetupTransformation(&ours_ModelCurrentObject->position, (float *)&ours_ModelCurrentObject->rotation,
        &ours_ModelCurrentObject->scale, pTransform);
    transform.m[0][2] = -transform.m[0][2];
    transform.m[1][2] = -transform.m[1][2];
    transform.m[2][2] = -transform.m[2][2];
    transform.m[3][2] = -transform.m[3][2];

    if(ours_ModelFeatureMode)
        ours_BlendModelPose(ours_ModelCurrentData, pPrevAnim, pCurAnim, ours_ModelCurrentTracker->previousFrame,
            ours_ModelCurrentTracker->currentFrame, ours_ModelCurrentTracker->blend, pTransform,
            (DMatrix *)ours_ModelPoseBufferA);

    if(g_CV_CoolFog)
    {
        ours_SampleModelFogAlpha((const float *)&ours_ModelCurrentObject->position, ours_ModelAmbient);
        uint8 alpha = ours_ModelAmbient[3], bias = ours_ModelColorBias;
        if(alpha > bias)
            ours_ModelAmbient[3] = alpha - bias;
        else
            ours_ModelAmbient[3] = 0;
    }

    if(g_ClipMask & 0x3f)
    {
        ours_ModelPoseCurrent = ours_ModelCurrentData->arrayC8;
        MatMul(&finalTransform, &g_ViewParams.m_mView, pTransform);
    }
    else
    {
        MatMul(&invViewTransform, &g_ViewParams.m_mInvView, pTransform);
        ours_BlendModelPose(ours_ModelCurrentData, pPrevAnim, pCurAnim, ours_ModelCurrentTracker->previousFrame,
            ours_ModelCurrentTracker->currentFrame, ours_ModelCurrentTracker->blend, &invViewTransform,
            (DMatrix *)ours_ModelPoseBufferB);
        ours_ModelPoseCurrent = ours_ModelPoseBufferB;
        MatMul(&finalTransform, &g_ViewParams.m_FullTransform, pTransform);
    }
    ours_BlendModelPose(ours_ModelCurrentData, pPrevAnim, pCurAnim, ours_ModelCurrentTracker->previousFrame,
        ours_ModelCurrentTracker->currentFrame, ours_ModelCurrentTracker->blend, &finalTransform,
        (DMatrix *)ours_ModelCurrentData->arrayC8);

    r_TransformLightDirs();

    ours_FillDwords(ours_ModelNodeVisibility, 0x01010101, ours_ModelCurrentData->count90);
    if(ours_ModelCurrentObject->hiddenNodes)
    {
        pHidden = ours_ModelCurrentObject->hiddenNodes;
        while(*pHidden != 0xff)
        {
            ours_ModelNodeVisibility[*pHidden] = 0;
            ++pHidden;
        }
    }

    if(ours_ModelForceHookMode)
    {
        if(ours_ModelFeatureMode)
            ours_ModelHookDispatch((void *)&d3d_ResetModelWarble, (void *)&d3d_TransformModelVertWarble,
                (void *)&ours_ModelHookTarget_10de0);
        else
            ours_ModelHookDispatch((void *)&d3d_ResetModelWarble, (void *)&d3d_TransformModelVertWarble,
                (void *)&d3d_CopyNoExtra);
    }
    else
    {
        if(ours_ModelFeatureMode)
            ours_ModelHookDispatch((void *)&d3d_CopyNoExtra, (void *)&d3d_TransformModelVert,
                (void *)&ours_ModelHookTarget_10de0);
        else
            ours_ModelHookDispatch((void *)&d3d_CopyNoExtra, (void *)&d3d_TransformModelVert,
                (void *)&d3d_CopyNoExtra);
    }

    ours_DrawModelMeshes(pTransform);
}

#define LTMAX(a, b)		((a) > (b) ? (a) : (b))

// The sphere clip test (the d3d_particles.cpp d3d_GetSphereClipFlags body), expanded inline here.
inline int ours_GetSphereClipFlags(DVector *pPos, float fRadius, OursClipPlane *pPlanes, uint32 *pFlags)
{
    int i;
    float dot;
    OursClipPlane *pPlane;

    *pFlags = 0x3f;
    pPlane = pPlanes;
    for(i=0; i < 6; i++)
    {
        dot = pPos->x*pPlane->normal[0] + pPos->y*pPlane->normal[1] + pPos->z*pPlane->normal[2] - pPlane->distance;
        if(dot < -fRadius)
            return 0;
        else if(dot > fRadius)
            *pFlags &= ~(1 << i);
        ++pPlane;
    }
    return 1;
}

// BINARY_DECOMPILED, B2 +0x12580. This is the per-model frustum sphere test: the radius is the larger bound
// times the largest scale (LTMAX, as in d3d_ProcessParticleSystem), then the sphere clip test. Static: the binary
// has a pure -Qip register entry (object in EAX) with the clip-mask argument folded to &g_ClipMask, kept out of line.
static int ours_IsModelVisible(LTObject *object, uint32 *clipMask)
{
    uint8 *instance = (uint8 *)object;
    OursAnimBoundView *previous = *(OursAnimBoundView **)(instance + 0x14c);
    OursAnimBoundView *current = *(OursAnimBoundView **)(instance + 0x15c);

    ours_ModelBoundRadius = LTMAX(previous->radius, current->radius) *
        LTMAX(*(float *)(instance + 0x54), LTMAX(*(float *)(instance + 0x58), *(float *)(instance + 0x5c)));
    if (!ours_GetSphereClipFlags((DVector *)(instance + 0x38), ours_ModelBoundRadius,
        (*(uint32 *)(instance + 0x28) & 0x40) ? g_ViewParams.m_ReallyCloseClipPlanes : g_ViewParams.m_ClipPlanes,
        clipMask))
        return 0;
    return 1;
}

// BINARY_DECOMPILED, B2 +0x12670. Counter construction, visibility gate,
// body call and scene tick accumulation follow the native order.
void d3d_DrawModel(LTObject *object)
{
    Counter counter(CSTART_NONE);
    uint32 elapsed;

    if (g_CV_DrawModels && ours_IsModelVisible(object, &g_ClipMask))
    {
        cnt_StartCounter(&counter);
        ours_DrawModelBody(object);
        elapsed = cnt_EndCounter(&counter);
        *g_pSceneDesc->modelTicks += elapsed;
    }
}

#ifndef D3D_SDK242
// ---- Unit tail (retail: the same object, in the native order) ----
// B2 0x126d0..0x12b1f: shadow probe and plane, PreFrame, warble table, term; then the static initializer (0x12bf0, made
// by the compiler) and the module init 0x12c10 (a deferred caller of an inline function, compiled after it). The
// sources stay in their own files because the SDK 24.2a objects still use them as separate TUs.
#include "d3d_model_shadow_helpers.cpp"
#include "d3d_model_module_lifecycle.cpp"
#endif
