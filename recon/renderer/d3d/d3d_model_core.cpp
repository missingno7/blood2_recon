// Blood II reconstruction -- d3d.ren model drawing unit: per-frame model lighting, the model vertex callbacks, the
// model draw body with its visibility test and d3d_DrawModel.
// d3d.ren 2.1 0x10630..0x12c01, SDK 24.2a 0x106e0..0x140c1 (ICL -O1 -Qip). One native unit: the bodies are contiguous
// in this order, d3d_DrawModel calls the body and the visibility test through their -Qip register entries, and the
// .data1 constants form one run. SDK starts at 0x4d180, with the kept w_GetLightVal word at 0x4d184
// and discarded quat_ConvertToMatrix packet at 0x4d188. Retail starts at 0x57190. The first
// four storage words are file-local, with no reloads across dalloc/dfree. SDK specializes vertex setup
// four ways instead of passing the retail callbacks. The three successor bodies occupy 0x12760..0x13a5f.
// Merged from d3d_model_frame_lighting.cpp, this file, d3d_model_sdk_vertices.cpp,
// d3d_model_shadow_helpers.cpp, d3d_model_module_lifecycle.cpp and the d3d.ren copies of
// the common/drawmodel.cpp callbacks. Provenance notes follow per section. File and Ours names are ours.

// ---- Per-frame model lighting (B2 0x10630..0x10c4e) ----
// BINARY_GUIDED, B2 d3d.ren 2.1 model lighting state and callbacks.
// The source names for the three output globals are OURS labels; their storage
// extents and writes are measured at 0x52354, 0x52360, and 0x5236c.
#include <math.h>
#include "ours_lt1_view_params.h"
#include <stddef.h>
#include "r_slots.h"
#include "lt1_light_grid.h"
#include "3d_ops.h"

#ifdef D3D_SDK242
// SDK model unit supplies the 0xfe40 copy. Same ordinary sampler as lt1_light_grid_sample.h
// (see common/w_get_light_val.cpp for provenance). No new headers in this unit.
// BINARY_GUIDED, target API inferred from its two cdecl call sites and the
// matching AVP2 symbol. It samples eight packed light-grid entries and writes
// only B/G/R; the caller owns the alpha byte.
inline void w_GetLightVal(SpriteLightTable *pTable, DVector *pPos, SpriteRGB *pRGB)
{
    DVector fSamplePt;
    DVector samples[8];
    DVector ySamples[2];
    DVector xySamples[2];
    DVector vInv;
    DVector finalColor;
    int gridCoords[3];
    SpriteRGB *pBase;

    fSamplePt.x = pPos->x - pTable->m_LookupStart.x;
    fSamplePt.y = pPos->y - pTable->m_LookupStart.y;
    fSamplePt.z = pPos->z - pTable->m_LookupStart.z;
    fSamplePt.x *= pTable->m_InvBlockSize.x;
    fSamplePt.y *= pTable->m_InvBlockSize.y;
    fSamplePt.z *= pTable->m_InvBlockSize.z;

    gridCoords[0] = (int)fSamplePt.x;
    gridCoords[1] = (int)fSamplePt.y;
    gridCoords[2] = (int)fSamplePt.z;
    gridCoords[0] = DCLAMP(gridCoords[0], 0, pTable->m_DimsMinus1[0]);
    gridCoords[1] = DCLAMP(gridCoords[1], 0, pTable->m_DimsMinus1[1]);
    gridCoords[2] = DCLAMP(gridCoords[2], 0, pTable->m_DimsMinus1[2]);

    fSamplePt.x = fSamplePt.x - (float)floor(fSamplePt.x);
    fSamplePt.y = fSamplePt.y - (float)floor(fSamplePt.y);
    fSamplePt.z = fSamplePt.z - (float)floor(fSamplePt.z);
    vInv.x = 1.0f - fSamplePt.x;
    vInv.y = 1.0f - fSamplePt.y;
    vInv.z = 1.0f - fSamplePt.z;

    pBase = &pTable->m_pData[gridCoords[2]*pTable->m_XSizeTimesYSize + gridCoords[1]*pTable->m_Dims[0] + gridCoords[0]];
    samples[0].x = pBase[pTable->m_Dims[0]].r;
    samples[0].y = pBase[pTable->m_Dims[0]].g;
    samples[0].z = pBase[pTable->m_Dims[0]].b;
    samples[1].x = pBase[pTable->m_Dims[0] + 1].r;
    samples[1].y = pBase[pTable->m_Dims[0] + 1].g;
    samples[1].z = pBase[pTable->m_Dims[0] + 1].b;
    samples[2].x = pBase[0].r;
    samples[2].y = pBase[0].g;
    samples[2].z = pBase[0].b;
    samples[3].x = pBase[1].r;
    samples[3].y = pBase[1].g;
    samples[3].z = pBase[1].b;

    pBase += pTable->m_XSizeTimesYSize;
    samples[4].x = pBase[pTable->m_Dims[0]].r;
    samples[4].y = pBase[pTable->m_Dims[0]].g;
    samples[4].z = pBase[pTable->m_Dims[0]].b;
    samples[5].x = pBase[pTable->m_Dims[0] + 1].r;
    samples[5].y = pBase[pTable->m_Dims[0] + 1].g;
    samples[5].z = pBase[pTable->m_Dims[0] + 1].b;
    samples[6].x = pBase[0].r;
    samples[6].y = pBase[0].g;
    samples[6].z = pBase[0].b;
    samples[7].x = pBase[1].r;
    samples[7].y = pBase[1].g;
    samples[7].z = pBase[1].b;

    ySamples[0].x = samples[2].x * vInv.y;
    ySamples[0].y = samples[2].y * vInv.y;
    ySamples[0].z = samples[2].z * vInv.y;
    ySamples[0].x += samples[0].x * fSamplePt.y;
    ySamples[0].y += samples[0].y * fSamplePt.y;
    ySamples[0].z += samples[0].z * fSamplePt.y;
    ySamples[1].x = samples[3].x * vInv.y;
    ySamples[1].y = samples[3].y * vInv.y;
    ySamples[1].z = samples[3].z * vInv.y;
    ySamples[1].x += samples[1].x * fSamplePt.y;
    ySamples[1].y += samples[1].y * fSamplePt.y;
    ySamples[1].z += samples[1].z * fSamplePt.y;
    xySamples[0].x = ySamples[0].x * vInv.x;
    xySamples[0].y = ySamples[0].y * vInv.x;
    xySamples[0].z = ySamples[0].z * vInv.x;
    xySamples[0].x += ySamples[1].x * fSamplePt.x;
    xySamples[0].y += ySamples[1].y * fSamplePt.x;
    xySamples[0].z += ySamples[1].z * fSamplePt.x;
    ySamples[0].x = samples[6].x * vInv.y;
    ySamples[0].y = samples[6].y * vInv.y;
    ySamples[0].z = samples[6].z * vInv.y;
    ySamples[0].x += samples[4].x * fSamplePt.y;
    ySamples[0].y += samples[4].y * fSamplePt.y;
    ySamples[0].z += samples[4].z * fSamplePt.y;
    ySamples[1].x = samples[7].x * vInv.y;
    ySamples[1].y = samples[7].y * vInv.y;
    ySamples[1].z = samples[7].z * vInv.y;
    ySamples[1].x += samples[5].x * fSamplePt.y;
    ySamples[1].y += samples[5].y * fSamplePt.y;
    ySamples[1].z += samples[5].z * fSamplePt.y;
    xySamples[1].x = ySamples[0].x * vInv.x;
    xySamples[1].y = ySamples[0].y * vInv.x;
    xySamples[1].z = ySamples[0].z * vInv.x;
    xySamples[1].x += ySamples[1].x * fSamplePt.x;
    xySamples[1].y += ySamples[1].y * fSamplePt.x;
    xySamples[1].z += ySamples[1].z * fSamplePt.x;
    finalColor.x = xySamples[0].x * vInv.z;
    finalColor.y = xySamples[0].y * vInv.z;
    finalColor.z = xySamples[0].z * vInv.z;
    finalColor.x += xySamples[1].x * fSamplePt.z;
    finalColor.y += xySamples[1].y * fSamplePt.z;
    finalColor.z += xySamples[1].z * fSamplePt.z;

    pRGB->r = (uint8)(int)finalColor.x;
    pRGB->g = (uint8)(int)finalColor.y;
    pRGB->b = (uint8)(int)finalColor.z;
}

#define OURS_UNIT_FN inline
#define OURS_UNIT_STATIC static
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

// The direct call at B2 +0x10680 uses a measured six-argument cdecl query
// seam at +0xc390. The query walks the WorldBsp root against the object position
// and a point 200 units below it, returning a Node and writing two local records.
// Those output fields are kept numeric because the helper's source identity is
// not recovered in this bounded unit.
#include "lt1_segment_query.h"

extern void *ours_ModelNormalScratch[3];    // B2 +0x52378, 3-slot pointer array
extern void *ours_ModelBuffer94B;            // B2 +0x52374
extern void *ours_ModelPoseBufferA;          // B2 +0x52384
extern void *ours_ModelPoseBufferC;          // B2 +0x52388
extern void *ours_ModelBuffer94A;            // B2 +0x52394
extern WORD *ours_ModelIndexBuffer;          // B2 +0x5239c, model-mesh TU
extern uint8 *ours_ModelNodeVisibility;      // B2 +0x523a4
void ours_ReleaseModelModuleInterface(); // native 0x8e90, shadow no-clip unit

// r_SetupWarbleTable (0x12a60) precedes d3d_ModelTerm in this unit: its constant pool is
// followed by this unit's static-initializer pool entry (0x57250) and then by the
// d3d_ModelInit pool (0x57254), both in this unit. Called by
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

#ifndef D3D_SDK242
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
    // Shogo Mac r_DrawModelObject reads this pointer through the just-published tracker.
    // OURS retail expression obtains that same tracker from the object for both accesses.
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
struct OursModelVertex;
struct OursModelData
{
    uint8 unknown00[0x90];
    uint32 count90;                      // +0x90; controls byte map allocation/init
    uint32 count94;                      // +0x94; controls 32-byte and 4-byte buffers
    OursModelVertex *vertices;           // OURS +0x98, 28-byte records
    uint32 vertexCount;                  // +0x9c
    uint32 limitA0;                      // +0xa0; compared to selected frame * 2
    uint8 unknownA4[0x0c];
    uint32 limitB0;                      // +0xb0; clamps selected frame
    float fieldB4;                       // +0xb4
    float fieldB8;                       // +0xb8
    float fieldBC;                       // +0xbc
    uint32 unknownC0;
    WORD *starts;                        // OURS +0xc4, per-frame first vertex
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


struct OursModelVector3
{
    float x, y, z;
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
typedef char OursAssert_ClipPlaneSize[(sizeof(DPlane) == 0x10) ? 1 : -1];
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
typedef char OursAssert_ViewSize[(sizeof(ViewParams) == 0x3cc) ? 1 : -1];
typedef char OursAssert_ModelVector3[(sizeof(OursModelVector3) == 12) ? 1 : -1];

// Shared renderer state below uses established global names; model-owned
// scratch variables are defined in this candidate TU at their measured RVAs.
extern uint32 g_ClipMask;                          // Existing renderer global, B2 +0x52554
extern float g_NearZ;                              // Existing renderer global, B2 +0x525e4
extern LMSceneDesc *g_pSceneDesc;                  // Existing renderer global, B2 +0x52a68

// Model-owned scratch/working globals, defined by this recovered core TU.
// File-local scratch shared with term and init.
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
#ifdef D3D_SDK242
extern int ours_ModelTriangleAccumulator;
extern int g_nModelTrisDrawn;
#else
extern void ours_ModelHookDispatch(void *eaxValue, void *edxValue, void *ecxValue); // B2 +0x10e7c
#endif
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

#ifndef D3D_SDK242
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
#endif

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
    output->SetTCoordsRaw(source->baseU, source->baseV);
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

    uint32 start = ours_ModelCurrentData->starts[ours_ModelFrame];
    uint32 i;
    OursModelVertex *end = ours_ModelCurrentData->vertices + ours_ModelCurrentData->vertexCount;
    OursModelVertex *first = ours_ModelCurrentData->vertices + start;
    uint32 *remap = (uint32 *)ours_ModelBuffer94B;
    uint32 *pEnd = remap + ours_ModelCurrentData->vertexCount;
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
    out = (TLVertex *)ours_ModelBuffer94A + (ours_ModelCurrentData->vertexCount - start);
    uint32 *mapEnd = pEnd + ours_ModelFrame;
    for(pRemap = pEnd; pRemap < mapEnd; ++pRemap)
        *pRemap = (uint32)out++;

    // BINARY_GUIDED: form the transform cursor before the colour cursor; frame is the index base operand.
    TLVertex *transformOutput = (TLVertex *)ours_ModelBuffer94A + (ours_ModelFrame + ours_ModelCurrentData->vertexCount - 1 - start);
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

#ifdef D3D_SDK242
// BINARY_GUIDED SDK 0x10d60, 0x12760, 0x12e60, 0x13440. OURS policy names and types inferred from
// five distinct addresses at 0x11250+0x142c..0x1492. Three pointer arguments select UV, lighting and
// transform operations. Normal projection, lighting and warble follow the retail operations above.
// Shogo Mac SW-Renderer r_SetupVertexLists (0x8124) walks separate transform and colour cursors,
// updates each record in both loops and calls SetTCoordsRaw. Its environment mapping helper at 0x7f94
// uses just two matrix rows. Only 16 entries of the inferred 32-word local palette are filled.
extern DDWORD	g_WarbleIndex;			// d3d.ren 0x10052420, SDK 0x10048414
extern float	g_WarbleScale;			// d3d.ren 0x10052424
extern float	g_WarbleStart;			// d3d.ren 0x10052428, soft.ren 0x1003d008

struct OursPlainUV
{
    void Apply(OursModelVertex *, TLVertex *) {}
};

struct OursEnvUV
{
    void Apply(OursModelVertex *source, TLVertex *output)
    {
        DMatrix *m = &((DMatrix *)ours_ModelPoseBufferA)[source->vertexType];
        float u = source->normalX * m->m[0][0] + source->normalY * m->m[0][1] + source->normalZ * m->m[0][2];
        float v = source->normalX * m->m[1][0] + source->normalY * m->m[1][1] + source->normalZ * m->m[1][2];
        output->SetTCoords(g_EnvUAdd + u * g_EnvVScale, g_EnvVAdd + v * g_EnvUScale);
    }
};

struct OursModelLighting
{
    void Apply(OursModelVertex *source, TLVertex *output, uint32 *palette)
    {
        OursModelNormal *normal = (OursModelNormal *)ours_ModelNormalScratch[0] + (uint32)source->vertexType;
        int light = source->normalX * normal->x +
                      source->normalY * normal->y +
                      source->normalZ * normal->z;
        output->color = palette[(light + 0x20000) >> 14];
    }
};

struct OursNormalTransform
{
    void Begin() {}
    void Apply(DVector *pSrc, TLVertex *pDest, DMatrix *pMat)
    {
        pDest->rhw = MatVMul_H(&pDest->m_Vec, pMat, pSrc);
    }
};

struct OursWarbleTransform
{
    void Begin() { g_WarbleIndex = (DDWORD)g_WarbleStart; }
    void Apply(DVector *pSrc, TLVertex *pDest, DMatrix *pMat)
    {
        float scale;
        DVector vScaled;

        scale = g_WarbleTable1[g_WarbleIndex & 31] * g_WarbleScale + g_WarbleTable2[g_WarbleIndex & 31];
        g_WarbleIndex++;
        VEC_MULSCALAR(vScaled, *pSrc, scale);
        pDest->rhw = MatVMul_H(&pDest->m_Vec, pMat, &vScaled);
    }
};

template<class UV, class Lighting, class Transform>
void ours_ModelHookDispatch(UV *uv, Lighting *lighting, Transform *transform)
{
    OursAnimTracker *tracker = ours_ModelCurrentTracker;
    ours_BlendFrameVertices_03f200(ours_ModelCurrentData, tracker->previous, tracker->current,
        tracker->previousFrame, tracker->currentFrame, tracker->blend);

    uint32 start = ours_ModelCurrentData->starts[ours_ModelFrame];
    uint32 i;
    OursModelVertex *end = ours_ModelCurrentData->vertices + ours_ModelCurrentData->vertexCount;
    OursModelVertex *first = ours_ModelCurrentData->vertices + start;
    uint32 *remap = (uint32 *)ours_ModelBuffer94B;
    uint32 *pEnd = remap + ours_ModelCurrentData->vertexCount;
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
    transform->Begin();
    OursModelVertex *source;
    uint32 *pRemap = (uint32 *)ours_ModelBuffer94B + start;
    TLVertex *out = (TLVertex *)ours_ModelBuffer94A;
    for(source = first; source < end; ++source)
    {
        *pRemap++ = (uint32)out;
        DMatrix *matrix = &((DMatrix *)ours_ModelCurrentData->arrayC8)[source->vertexType];
        transform->Apply((DVector *)source->position, out, matrix);
        lighting->Apply(source, out, palette);
        out->SetTCoordsRaw(source->baseU, source->baseV);
        uv->Apply(source, out);
        ++out;
    }
    out = (TLVertex *)ours_ModelBuffer94A + (ours_ModelCurrentData->vertexCount - start);
    uint32 *mapEnd = pEnd + ours_ModelFrame;
    for(pRemap = pEnd; pRemap < mapEnd; ++pRemap)
        *pRemap = (uint32)out++;

    // BINARY_GUIDED: form the transform cursor before the colour cursor; frame is the index base operand.
    TLVertex *transformOutput = (TLVertex *)ours_ModelBuffer94A + (ours_ModelFrame + ours_ModelCurrentData->vertexCount - 1 - start);
    out = transformOutput;
    source = end + ours_ModelFrame - 1;
    pRemap = pEnd + ours_ModelFrame - 1;
    for(; source >= end; --source)
    {
        if(*pRemap == (uint32)out)
        {
            DMatrix *matrix = &((DMatrix *)ours_ModelCurrentData->arrayC8)[source->vertexType];
            transform->Apply((DVector *)source->position, transformOutput, matrix);
            lighting->Apply(source, out, palette);
            out->SetTCoordsRaw(source->baseU, source->baseV);
            uv->Apply(source, out);
        }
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
    OursPlainUV plain;
    OursModelLighting lighting;
    OursNormalTransform normal;
    ours_ModelHookDispatch(&plain, &lighting, &normal);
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
// space, then into every node's space as a 1024-scale vector (B2 has one direction and one output list).
#ifdef D3D_SDK242
// SDK. Shogo Mac r_DrawModelObject calls these two helpers at +0x3a4 and +0x3a8.
// Its r_TransformLightDirs (0x8a10) owns both direction vectors.
inline void r_TransformLightDirs()
{
    DVector nodeDir, lightDir;
    DMatrix *pPose;
    int *pScratch;
    uint32 i;
    float mag;

    lightDir.x = -ours_ModelLightDirection.x;
    lightDir.y = -ours_ModelLightDirection.y;
    lightDir.z = -ours_ModelLightDirection.z;
    MatVMul_InPlace_3x3(&g_ViewParams.m_mInvView, &lightDir);
    pScratch = (int *)ours_ModelNormalScratch[0];
    pPose = (DMatrix *)ours_ModelPoseCurrent;
    for(i=ours_ModelCurrentData->countCC; i; i--)
    {
        MatVMul_Transposed3x3(&nodeDir, pPose, &lightDir);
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

inline void r_SetupVisibleNodes()
{
    uint8 *pHidden;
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
}
#else
// OURS inference. With local negation the static helper cost 297, above the 230 -Qip limit. Native expands
// the transform. Here the caller supplies the negated direction and the helper uses the released vector math.
// Indexed stores in the caller give native's x, z, y negation order and z, y, y first operands in the products.
// Direct vector component stores instead give x, y, z and x-first products (CSE trace, 2026-11-01).
inline void r_TransformLightDirs(DVector *lightDir)
{
    DVector nodeDir;
    DVector *pNodeDir = &nodeDir;   // OURS: the node direction's early reference (ICL-LOC-05), native frame order: light direction below it
    DMatrix *pPose;
    int *pScratch;
    uint32 i;
    float mag;

    MatVMul_InPlace_3x3(&g_ViewParams.m_mInvView, lightDir);
    pScratch = (int *)ours_ModelNormalScratch[0];
    pPose = (DMatrix *)ours_ModelPoseCurrent;
    for(i=ours_ModelCurrentData->countCC; i; i--)
    {
        MatVMul_Transposed3x3(pNodeDir, pPose, lightDir);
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

#endif
// BINARY_DECOMPILED, B2 +0x11230 (static: pure -Qip register entry, object in EAX, called from d3d_DrawModel).
// Publishes the current object/tracker/model, picks the LOD frame from the camera distance, sets up the
// frame lighting, grows the per-model scratch buffers, builds the object transform (handedness flipped), blends
// the pose, transforms the model light direction into every node and hands off to the mesh pass 0x29190.
// SIBLING_GUIDED (Shogo Linux glx.ren r_DrawModelObject, same algorithm): publish order tracker/model/instance,
// the r_SizeAllLists helper, the object transform through the inline d3d_SetupTransformation (its clone holds the
// quaternion expansion, so the -Qip pass-1 budget keeps the view and full-transform MatMul expansions while the
// inverse-view product stays a call, as native), g_pDirTransforms published before the clip-path MatMul, and the
// warble/env-map callback selection. Native's g_DirTransformsSize, g_DirTransforms, g_pDirTransforms and
// g_NormalTransformsSize are unit statics (glx GOTOFF): file-local in the retail one-object unit.
// OURS reconstruction (ICL-LOC-04/05, retail). The nested tracker access raises the operation ID of the
// hoisted light array base. Its vector address at transform setup then determines the slot, after delta and
// before invViewTransform. The local type and helper boundary are inferred from code generation.
static void ours_DrawModelBody(LTObject *object)
{
    DMatrix transform;
    DMatrix invViewTransform;
    DMatrix finalTransform;
    DVector delta;
#ifndef D3D_SDK242
    struct OursLightDir { float v[3]; } lightDir;  // OURS indexed storage for the vector
#endif
    OursModelAnim *pPrevAnim, *pCurAnim;
    float nearTier, farTier, step;
#ifndef D3D_SDK242
    uint8 *pHidden;
#endif

    ours_ModelCurrentTracker = ours_TrackerFromObject(object);
#ifdef D3D_SDK242
    ours_ModelCurrentData = object->tracker.model;
#else
    ours_ModelCurrentData = ours_TrackerFromObject(object)->GetModel();
#endif
    ours_ModelCurrentObject = object;
    if((g_CV_EnvMapAll || (object->flags & 0x20)) && g_CV_EnvMapEnable && g_pStruct->m_pEnvMapTexture)
        ours_ModelFeatureMode = 1;
    else
        ours_ModelFeatureMode = 0;

#ifndef D3D_SDK242
    if(!ours_ModelAlternatePlaneMode && (object->flags & 0x40))
        return;

#endif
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
#ifdef D3D_SDK242
    ours_ModelTriangleAccumulator = 0;
#endif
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
#ifndef D3D_SDK242
    DVector *pLightDir = (DVector *)&lightDir;  // OURS vector view
#endif
    d3d_SetupTransformation(&ours_ModelCurrentObject->position, (float *)&ours_ModelCurrentObject->rotation,
        &ours_ModelCurrentObject->scale, &transform);
    transform.m[0][2] = -transform.m[0][2];
    transform.m[1][2] = -transform.m[1][2];
    transform.m[2][2] = -transform.m[2][2];
    transform.m[3][2] = -transform.m[3][2];

    if(ours_ModelFeatureMode)
        ours_BlendModelPose(ours_ModelCurrentData, pPrevAnim, pCurAnim, ours_ModelCurrentTracker->previousFrame,
            ours_ModelCurrentTracker->currentFrame, ours_ModelCurrentTracker->blend, &transform,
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
        MatMul(&finalTransform, &g_ViewParams.m_mView, &transform);
    }
    else
    {
        MatMul(&invViewTransform, &g_ViewParams.m_mInvView, &transform);
        ours_BlendModelPose(ours_ModelCurrentData, pPrevAnim, pCurAnim, ours_ModelCurrentTracker->previousFrame,
            ours_ModelCurrentTracker->currentFrame, ours_ModelCurrentTracker->blend, &invViewTransform,
            (DMatrix *)ours_ModelPoseBufferB);
        ours_ModelPoseCurrent = ours_ModelPoseBufferB;
        MatMul(&finalTransform, &g_ViewParams.m_FullTransform, &transform);
    }
    ours_BlendModelPose(ours_ModelCurrentData, pPrevAnim, pCurAnim, ours_ModelCurrentTracker->previousFrame,
        ours_ModelCurrentTracker->currentFrame, ours_ModelCurrentTracker->blend, &finalTransform,
        (DMatrix *)ours_ModelCurrentData->arrayC8);

#ifdef D3D_SDK242
    r_TransformLightDirs();
    r_SetupVisibleNodes();

    OursPlainUV plain;
    OursEnvUV environment;
    OursModelLighting lighting;
    OursNormalTransform normal;
    OursWarbleTransform warble;
    if(ours_ModelForceHookMode)
    {
        if(ours_ModelFeatureMode)
            ours_ModelHookDispatch(&environment, &lighting, &warble);
        else
            ours_ModelHookDispatch(&plain, &lighting, &warble);
    }
    else
    {
        if(ours_ModelFeatureMode)
            ours_ModelHookDispatch(&environment, &lighting, &normal);
        else
            ours_ModelHookDispatch(&plain, &lighting, &normal);
    }
#else
    lightDir.v[0] = -ours_ModelLightDirection.x;
    lightDir.v[1] = -ours_ModelLightDirection.y;
    lightDir.v[2] = -ours_ModelLightDirection.z;
    r_TransformLightDirs(pLightDir);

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
#endif

    ours_DrawModelMeshes(&transform);
#ifdef D3D_SDK242
    g_nModelTrisDrawn += ours_ModelTriangleAccumulator;
#endif
}

#define LTMAX(a, b)		((a) > (b) ? (a) : (b))

// The sphere clip test (the d3d_particles.cpp d3d_GetSphereClipFlags body), expanded inline here.
inline int ours_GetSphereClipFlags(DVector *pPos, float fRadius, DPlane *pPlanes, uint32 *pFlags)
{
    int i;
    float dot;
    DPlane *pPlane;

    *pFlags = 0x3f;
    pPlane = pPlanes;
    for(i=0; i < 6; i++)
    {
        dot = DIST_TO_PLANE(*pPos, *pPlane);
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

// Retail keeps the storage in this object. SDK keeps the shared list and warble
// storage separate. Both versions use the same file-local scratch above.
#ifndef D3D_SDK242
#include "d3d_model_shadow_helpers.cpp"
#include "d3d_model_module_lifecycle.cpp"
#else
extern float ours_ModelShadowMatrix3x3_523a8[9];
extern OursModelVector3 ours_ModelAuxDirection523d8;
extern DLink g_TranslucentModelList;
extern DLink g_SolidModelList;
#endif

// ---- Shadow helpers (B2 0x126d0..0x1283f) ----
// BINARY_DECOMPILED ordinary recovery source, written-unproven.
// B2 shadow ray probe126d0/112B, parallel projection matrix12740/247B,
// and callback selection11210/25B. OURS logical names/formals retain the
// caller's measured values without claiming its native register-entry ABI.
// Probe ignores the direction passed by its caller. Native126d0 always
// traces a vertical 3000-unit segment; only its plane output escapes.
int ours_ModelShadowProbe_126d0(void *objectPosition, void *planeRecord,
                               void *unusedDirection)
{
    DVector *position=(DVector *)objectPosition;
    DVector end, hit;
    Node *root;
    if(ours_ModelDistance > 1500.0f)
        return 0;
    end.x=position->x;
    end.y=position->y-3000.0f;
    end.z=position->z;
    root=*(Node **)((uint8 *)g_pWorldBsp+0x44);
    return ours_QueryWorldNode_00c390(root,position,&end,&hit,
        (OursModelPlaneHit *)planeRecord,(OursNodeVisitCallback)0)!=0;
}

// Native four-argument helper ignores pointScratch. It projects along d
// onto n dot x = planeDistance. The homogeneous matrix is
// (n dot d) I - d n^T, with translation d*planeDistance.
void ours_ModelShadowBuildPlane_12740(void *outMatrix, void *planeRecord,
                                    void *unusedPointScratch, void *direction)
{
    DMatrix *out=(DMatrix *)outMatrix;
    const float *plane=(const float *)planeRecord;
    const float *d=(const float *)direction;
    float dot=plane[0]*d[0]+plane[1]*d[1]+plane[2]*d[2];
    out->m[0][0]=dot+-plane[0]*d[0];
    out->m[0][1]=-plane[1]*d[0];
    out->m[0][2]=-plane[2]*d[0];
    out->m[0][3]=d[0]*plane[3];
    out->m[1][0]=-plane[0]*d[1];
    out->m[1][1]=dot+-plane[1]*d[1];
    out->m[1][2]=-plane[2]*d[1];
    out->m[1][3]=d[1]*plane[3];
    out->m[2][0]=-plane[0]*d[2];
    out->m[2][1]=-plane[1]*d[2];
    out->m[2][2]=dot+-plane[2]*d[2];
    out->m[2][3]=d[2]*plane[3];
    out->m[3][0]=0.0f;
    out->m[3][1]=0.0f;
    out->m[3][2]=0.0f;
    out->m[3][3]=dot;
}

// ---- Model PreFrame (B2 0x12840..0x12a5f) ----
// BINARY_DECOMPILED, written-unproven ordinary-source proposal for B2.1
// d3d.ren RVA 0x12840. The function's role as the model handler's PreFrame
// callback is inferred from the measured g_ObjectHandlers row; this name is
// OURS. It resets the model shadow direction data and the two model queues.

// OURS name inferred from the model row at handler table RVA 0x4e9c0: the
// adjacent measured slot at 0x4e9c4 is d3d_ProcessModel (RVA 0x29b80).
void d3d_ModelPreFrame()
{
    // Released DVector.h VEC_SET/VEC_NORM on each direction; the table rows
    // are viewed as three vectors over the measured float[9].
    DVector *rows = (DVector *)ours_ModelShadowMatrix3x3_523a8;

    VEC_SET(ours_ModelLightDirection, 0.0f, -2.0f, -1.0f);
    VEC_NORM(ours_ModelLightDirection);
    VEC_SET(ours_ModelAuxDirection523d8, 0.0f, -2.0f, 0.0f);
    VEC_NORM(ours_ModelAuxDirection523d8);
    VEC_SET(rows[0], 0.0f, -1.0f, -1.0f);
    VEC_SET(rows[1], -2.0f, -2.0f, -2.0f);
    VEC_SET(rows[2], 2.0f, -2.0f, -1.0f);
    VEC_NORM(rows[0]);
    VEC_NORM(rows[1]);
    VEC_NORM(rows[2]);

    dl_TieOff(&g_SolidModelList);
    dl_TieOff(&g_TranslucentModelList);
}

// ---- Warble table and module term (B2 0x12a60..0x12bef) ----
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
        g_WarbleTable2[i] = amplitude * sine + (scale + amplitude);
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


// OURS: ordinary binary-guided source proposal for the model module init
// callback registered in g_ObjectHandlers[1]: B2.1 0x12c10 (290 mapped bytes),
// SDK24.2a 0x140d0; B2.0 is byte-identical.
extern uint32 ours_ModelIndexCapacity;      // B2 +0x52398, model-mesh TU
// OURS name from the verified module-init slot at g_ObjectHandlers[1].
void d3d_ModelInit()
{
    int i;
    float sine, scale, amplitude;

    for (i = 0; i < 3; ++i)
        ours_ModelNormalScratch[i] = 0;

    // The init callback carries its own copy of the warble table build
    // (the same operations as r_SetupWarbleTable above).
    for (i = 0; i < 32; ++i)
    {
        sine = (float)sin(((float)i * 0.03125f) * 6.2831855f);
        scale = g_CV_WarbleScale;
        amplitude = (1.0f - (scale < 0.0f ? 0.0f : (scale > 1.0f ? 1.0f : scale))) * 0.5f;
        g_WarbleTable2[i] = amplitude * sine + (scale + amplitude);
    }
    for (i = 0; i < 32; ++i)
        g_WarbleTable1[i] = g_WarbleTable2[(i + 1) & 31] - g_WarbleTable2[i];

    // ICL emits these zero stores in reverse statement order.
    ours_ModelIndexBuffer = 0;
    ours_ModelIndexCapacity = 0;
    ours_ModelNodeVisibility = 0;
    ours_ModelBufferCapacity90 = 0;
    ours_ModelBuffer94B = 0;
    ours_ModelBufferCapacity94B = 0;
    ours_ModelBuffer94A = 0;
    ours_ModelBufferCapacity94A = 0;
    ours_ModelPoseBufferA = 0;
    ours_ModelBufferCapacityCC = 0;
    ours_ModelPoseBufferC = 0;
    ours_ModelPoseBufferB = 0;

    // Native initializes solid first, clears warble phase/scale, then ties off
    // the translucent head. The same canonical heads are reset by ModelPreFrame.
    dl_TieOff(&g_SolidModelList);
    g_WarbleScale = 0.0f;
    g_WarbleStart = 0.0f;
    dl_TieOff(&g_TranslucentModelList);
}

