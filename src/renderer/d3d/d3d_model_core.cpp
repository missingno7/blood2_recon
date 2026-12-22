// Blood II reconstruction -- d3d.ren model drawing unit: per-frame model lighting, the model vertex callbacks, the
// model draw body with its visibility test and r_DrawModel.
// Keep the first four pose-storage words file-local so allocator calls do not force reloads.
// SDK builds specialize vertex setup instead of invoking the retail callbacks.

// ---- Per-frame model lighting (B2 0x10630..0x10c4e) ----
// BINARY_GUIDED, B2 d3d.ren 2.1 model lighting state and callbacks.
// The source names for the three output globals are OURS labels; their storage
// extents and writes are measured at 0x52354, 0x52360, and 0x5236c.
// Soft 2.1 shares the model pipeline. Use LT1 names from Shogo soft.ren
// where available. The soft queue calls r_DrawModel.
#ifdef RENDERER_SOFT
#endif

#include <math.h>
#include "ours_lt1_view_params.h"
#include <stddef.h>
#include "r_slots.h"
#include "lt1_light_grid.h"
#include "3d_ops.h"
#include "r_model.h"
#include "r_world.h"
#include "r_lighting.h"
#include "d3d_panning_sky.h"
#include "r_console_vars.h"
#include "d3d_clip_state.h"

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

#define MODEL_UNIT_INLINE inline
#define MODEL_UNIT_STATIC static
#else
// Keep the light-grid and quaternion inline definitions ahead of the model-lighting helpers.
#include "lt1_light_grid_sample.h"
#include "quat_lt1.h"
#include "lt1_object_transform.h"
#define MODEL_UNIT_INLINE inline
#define MODEL_UNIT_STATIC static
#define OURS_MODEL_UNIT_MEMBER      // the included tail files below compile as parts of this object
#endif
class DObject;
struct LMSceneDesc;
struct MainWorld;
struct WorldBsp_t;
struct Node_t;
struct PanningSkyInfo;

struct OursModelSceneDescView
{
    uint8 unknown00[0x1c];
    DVector m_GlobalModelLightAdd;       // SceneDesc_t +0x1c; see engine SceneDesc_t.
    DVector m_GlobalModelDirAdd;       // SceneDesc_t +0x28; see engine SceneDesc_t.
};

typedef char OursModelSceneDescViewSize[(sizeof(OursModelSceneDescView) == 0x34) ? 1 : -1];
typedef char OursModelHookDataSize[(sizeof(OursModelHookData) == 0x10) ? 1 : -1];

extern uint32 g_CloudMapSize[2];                 // B2 +0x52cac, d3d_draw.cpp provider.
extern uint32 g_CloudMapMask[2];                 // B2 +0x52ca4, d3d_draw.cpp provider.
extern int g_CV_CloudMapLight; // Common convar provider owns native linked storage.

// Ordinary global views of three independently measured output locations.
DVector g_ModelLightScale;             // B2 +0x52354; byte-grid/cloud contribution.
DVector g_ModelLightAdd(0.0f, 0.0f, 0.0f);               // B2 +0x52360; model RGB in 0..255 units.
uint8 g_ModelAlpha;                      // B2 +0x5236c; byte store only.

// B2 +0x4e0c0 is the released ModelHookData record. Its last field is already
// initialized in the oracle to &g_ModelLightAdd (0x10052360); the
// 68-byte helper updates only the first three fields.
OursModelHookData g_ModelHookData = { 0, 0, 0, &g_ModelLightAdd };

typedef void (*OursModelHookFn)(OursModelHookData *, void *);

// The direct call at B2 +0x10680 uses a measured six-argument cdecl query
// seam at +0xc390. The query walks the WorldBsp_t root against the object position
// and a point 200 units below it, returning a Node_t and writing two local records.
// Those output fields are kept numeric because the helper's source identity is
// not recovered in this bounded unit.
#include "lt1_segment_query.h"

extern void *g_TransformedLightDirs[3];    // B2 +0x52378, 3-slot pointer array
extern void *g_NormalTransforms;          // B2 +0x52384
extern void *g_FogTransforms;          // B2 +0x52388
#ifndef RENDERER_SOFT
extern WORD *g_DrawIndexedIndices;          // B2 +0x5239c, model-mesh TU
#endif
void r_TermModelDrawExtra(); // native 0x8e90, shadow no-clip unit

// r_SetupWarbleTable (0x12a60) precedes r_TermModelDraw in this unit: its constant pool is
// followed by this unit's static-initializer pool entry (0x57250) and then by the
// r_InitModelDraw pool (0x57254), both in this unit. Called by
// d3d_draw.cpp when the WarbleScale console value changes.

// ---- Model vertex callbacks (B2 0x10c50..0x10ddf; not present in SDK 24.2a) ----
#ifndef D3D_SDK242
// Retail copies the model vertex projection of the software renderer. The projection uses released AppHeaders MatVMul_H and the Jupiter-derived TLVertex.
// The AVP2 setupmodel.cpp has the same projection. ModelWarble advances its 32-entry table once per vertex.
#include "r_slots.h"
#include "3d_ops.h"

#endif

// ---- Model draw: hook callbacks, the draw body, visibility, r_DrawModel (B2 0x10de0..0x126cf) ----
// BINARY_DECOMPILED, provisional source for B2 d3d.ren model drawing.
// Address ancestry: B2.1 0x11230 (4943 bytes), 0x12580 (227 bytes),
// 0x12670 (94 bytes); the corresponding B2.0 bodies are byte-identical.
// All added names are OURS. The model-data field labels that remain opaque are
// deliberately expressed as measured offsets in Model rather than as
// claims about the original LithTech source.

#include <math.h>
#include <stddef.h>
#include "r_slots.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include "quat_lt1.h"
#include "counter.h"
#include "lt1_object_transform.h"

// BINARY_GUIDED helper at B2 +0x10630 (68 bytes). SceneDesc_t +0xe8/+0xec are
// the verified model hook and user pointer. The callback's released ABI is
// ModelHookFn(ModelHookData *, void *).
MODEL_UNIT_INLINE void r_CallModelHook()
{
    uint8 *object = (uint8 *)g_pInstance;
    uint8 *scene = (uint8 *)g_pSceneDesc;
    OursModelHookFn hook;

    // Native (0x10630) loads the object flags before storing the hook data; unit built -O1.
    g_ModelHookData.objectFlags = *(uint32 *)(object + 0x28);
    g_ModelHookData.object = object;
    g_ModelHookData.flags = 1;
    hook = *(OursModelHookFn *)(scene + 0xe8);
    if (hook)
        hook(&g_ModelHookData, *(void **)(scene + 0xec));
}

// BINARY_GUIDED B2 +0x10680 (441 bytes): CloudMapLight modulation for the
// inverse-light RGB vector. The body assumes panning info exists whenever the
// cloud map intensity buffer is present; the native code has no null check.
MODEL_UNIT_INLINE void r_ScaleFromClouds()
{
    OursModelPlaneHit hitPlane;
    DVector query, hit;
    uint8 *object;
    Node_t *node;
    float cloudU, cloudV, light;
    int x, y;

    if (!g_CV_CloudMapLight || !g_pCloudMapIntensity || !g_pWorldBsp)
        return;

    object = (uint8 *)g_pInstance;
    VEC_COPY(query, *(DVector *)(object + 0x38));
    query.y -= 200.0f;
    node = IntersectLine(*(Node_t **)((uint8 *)g_pWorldBsp + 0x44), (DVector *)(object + 0x38),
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

    g_ModelLightScale.x *= light;
    g_ModelLightScale.y *= light;
    g_ModelLightScale.z *= light;
    }
}

// d3d.ren 2.1 0x10840
MODEL_UNIT_INLINE void r_SetupModelLight()
{
    DVector dynamicAdd;
    DVector maxLight;
    SpriteRGB sample;

    g_ModelAlpha = ((uint8 *)g_pInstance)[0x33];
    if (g_bTintModel)
    {
        VEC_INIT(g_ModelLightAdd);
    }
    else
    {
        g_ModelLightAdd.x = (float)((uint8 *)g_pInstance)[0x30];
        g_ModelLightAdd.y = (float)((uint8 *)g_pInstance)[0x31];
        g_ModelLightAdd.z = (float)((uint8 *)g_pInstance)[0x32];
    }

    g_ModelLightAdd.x += ((OursModelSceneDescView *)g_pSceneDesc)->m_GlobalModelLightAdd.x;
    g_ModelLightAdd.y += ((OursModelSceneDescView *)g_pSceneDesc)->m_GlobalModelLightAdd.y;
    g_ModelLightAdd.z += ((OursModelSceneDescView *)g_pSceneDesc)->m_GlobalModelLightAdd.z;

    if (*(uint32 *)((uint8 *)g_pInstance + 0x28) & FLAG_NOLIGHT)
    {
        g_ModelLightAdd.x *= g_GlobalLightScale.x;
        g_ModelLightAdd.y *= g_GlobalLightScale.y;
        g_ModelLightAdd.z *= g_GlobalLightScale.z;
        VEC_CLAMP(g_ModelLightAdd, 0.0f, 255.0f);
        r_CallModelHook();
        g_ModelLightScale.x = (255.0f - g_ModelLightAdd.x) * g_GlobalLightScale.x;
        g_ModelLightScale.y = (255.0f - g_ModelLightAdd.y) * g_GlobalLightScale.y;
        g_ModelLightScale.z = (255.0f - g_ModelLightAdd.z) * g_GlobalLightScale.z;
        return;
    }

    r_CalcLightAdd(g_pInstance, &dynamicAdd);
    g_ModelLightAdd.x = (g_ModelLightAdd.x + dynamicAdd.x) * g_GlobalLightScale.x;
    g_ModelLightAdd.y = (g_ModelLightAdd.y + dynamicAdd.y) * g_GlobalLightScale.y;
    g_ModelLightAdd.z = (g_ModelLightAdd.z + dynamicAdd.z) * g_GlobalLightScale.z;
    VEC_CLAMP(g_ModelLightAdd, 0.0f, 255.0f);
    r_CallModelHook();

    maxLight.x = 255.0f - g_ModelLightAdd.x;
    maxLight.y = 255.0f - g_ModelLightAdd.y;
    maxLight.z = 255.0f - g_ModelLightAdd.z;

    if (g_pMainWorld)
    {
        w_GetLightVal((SpriteLightTable *)((uint8 *)g_pMainWorld + 0x2c),
                      (DVector *)((uint8 *)g_pInstance + 0x38), &sample);
        g_ModelLightScale.x = (float)sample.r;
        g_ModelLightScale.y = (float)sample.g;
        g_ModelLightScale.z = (float)sample.b;
    }
    else
    {
        VEC_INIT(g_ModelLightScale);
    }

    g_ModelLightScale.x += ((OursModelSceneDescView *)g_pSceneDesc)->m_GlobalModelDirAdd.x;
    g_ModelLightScale.y += ((OursModelSceneDescView *)g_pSceneDesc)->m_GlobalModelDirAdd.y;
    g_ModelLightScale.z += ((OursModelSceneDescView *)g_pSceneDesc)->m_GlobalModelDirAdd.z;
    g_ModelLightScale.x *= g_GlobalLightScale.x;
    g_ModelLightScale.y *= g_GlobalLightScale.y;
    g_ModelLightScale.z *= g_GlobalLightScale.z;

    if (g_ModelLightScale.x > maxLight.x)
        g_ModelLightScale.x = maxLight.x;
    if (g_ModelLightScale.y > maxLight.y)
        g_ModelLightScale.y = maxLight.y;
    if (g_ModelLightScale.z > maxLight.z)
        g_ModelLightScale.z = maxLight.z;

    r_ScaleFromClouds();
}

#ifndef D3D_SDK242
// The callbacks have the names and the order of Shogo Linux soft.ren (TransformStartNormal 0x26c04 .. TCalcEnvMap 0x26d04).
void TransformStartNormal()
{
}

void __fastcall TransformNormal(DVector *pSrc, TLVertex *pDest, DMatrix *pMat)
{
	pDest->rhw = MatVMul_H(&pDest->m_Vec, pMat, pSrc);
}

void TransformStartWarble()
{
	g_TempWarbleOffset = (int)g_ModelWarbleOffset;
}

void __fastcall TransformWarble(DVector *pSrc, TLVertex *pDest, DMatrix *pMat)
{
	float scale;
	DVector vScaled;

	scale = g_ModelWarbleTableDiff[g_TempWarbleOffset & 31] * g_ModelWarbleBetween + g_ModelWarbleTable[g_TempWarbleOffset & 31];
	g_TempWarbleOffset++;
	VEC_MULSCALAR(vScaled, *pSrc, scale);
	pDest->rhw = MatVMul_H(&pDest->m_Vec, pMat, &vScaled);
}

#endif

struct Model;
struct ModelAnim;
class DObject;

// Exact offset view for the model's animation tracker, embedded at object+0x12c.
struct AnimTracker
{
    uint8 unknown00[0x14];
    Model *model;                // +0x14 (object+0x140)
#ifndef D3D_SDK242
    // SIBLING_SOURCE_GUIDED: LTAnimTracker::GetModel returns m_TimeRef.m_pModel in the released Jupiter
    // ltanimtracker.h. The B2 tracker record is still the measured flattened view above (model at +0x14).
    // Shogo Mac r_DrawModelObject reads this pointer through the just-published tracker.
    // OURS retail expression obtains that same tracker from the object for both accesses.
    Model *GetModel() { return model; }
#endif
    uint8 unknown18[8];
    ModelAnim *m_pPrevAnim;             // +0x20
    uint8 unknown24[8];
    uint32 m_iPrevFrame;                // +0x2c
    ModelAnim *m_pCurAnim;              // +0x30
    uint8 unknown34[8];
    uint32 m_iCurFrame;                 // +0x3c
    float blend;                         // +0x40
};

// Direct object layout view; members are present only where the binary access is
// measured. In particular, the object model pointer is tracker.model at +0x140.
class DObject
{
public:
    uint8 unknown00[0x28];
    uint32 flags;                       // +0x28
    uint8 unknown2c[4];
    uint8 m_ColorR, m_ColorG, m_ColorB, m_ColorA; // +0x30, as in soft_model.h
    uint8 unknown34[4];
    DVector position;                   // +0x38
    DRotation rotation;                 // +0x44
    DVector scale;                      // +0x54
    uint8 unknown60[0xcc];
    AnimTracker tracker;             // +0x12c
    uint8 unknown170[0x0c];
    uint8 *hiddenNodes;                  // +0x17c
};

// B2 model-data fields read by 0x11230. The counts/pointers are direct reads,
// while most member identities remain OURS/unknown.
struct ModelVert_t;
struct Model
{
    uint8 unknown00[0x90];
    uint32 m_nNodeDWords;                      // +0x90; controls byte map allocation/init
    uint32 m_nVerts;                      // +0x94; controls 32-byte and 4-byte buffers
    ModelVert_t *m_pVerts;           // OURS +0x98, 28-byte records
    uint32 m_nBaseVerts;                  // +0x9c
    uint32 m_nTris;                      // +0xa0; compared to selected frame * 2
    uint8 unknownA4[0x0c];
    uint32 m_nLODs;                      // +0xb0; clamps selected frame
    float m_LODStartDistance;                       // +0xb4
    float m_LODIncrement;                       // +0xb8
    float m_LODMaxDistance;                       // +0xbc
    uint32 unknownC0;
    WORD *m_pLODVertStarts;                        // OURS +0xc4, per-frame first vertex
    void *m_pTransforms;                       // +0xc8; 0x40-byte records
    uint32 m_nTransforms;                      // +0xcc
    uint8 unknownD0[8];
    float m_DrawIndexedDistance;                       // +0xd8; distance threshold for indexed drawing
};

struct OursAnimBoundView
{
    uint8 unknown00[0x30];
    float m_Radius;                        // +0x30, used by 0x12580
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

typedef char OursAssert_ModelCount90[(offsetof(Model, m_nNodeDWords) == 0x90) ? 1 : -1];
typedef char OursAssert_ModelCount94[(offsetof(Model, m_nVerts) == 0x94) ? 1 : -1];
typedef char OursAssert_ModelLimitA0[(offsetof(Model, m_nTris) == 0xa0) ? 1 : -1];
typedef char OursAssert_ModelLimitB0[(offsetof(Model, m_nLODs) == 0xb0) ? 1 : -1];
typedef char OursAssert_ModelArrayC8[(offsetof(Model, m_pTransforms) == 0xc8) ? 1 : -1];
typedef char OursAssert_ModelTransformCount[(offsetof(Model, m_nTransforms) == 0xcc) ? 1 : -1];
typedef char OursAssert_TrackerSize[(sizeof(AnimTracker) == 0x44) ? 1 : -1];
typedef char OursAssert_AnimRadius[(offsetof(OursAnimBoundView, m_Radius) == 0x30) ? 1 : -1];
typedef char OursAssert_ClipPlaneSize[(sizeof(DPlane) == 0x10) ? 1 : -1];
typedef char OursAssert_ObjectPosition[(offsetof(DObject, position) == 0x38) ? 1 : -1];
typedef char OursAssert_ObjectRotation[(offsetof(DObject, rotation) == 0x44) ? 1 : -1];
typedef char OursAssert_ObjectScale[(offsetof(DObject, scale) == 0x54) ? 1 : -1];
typedef char OursAssert_ObjectTracker[(offsetof(DObject, tracker) == 0x12c) ? 1 : -1];
typedef char OursAssert_ObjectModel[(offsetof(DObject, tracker) + offsetof(AnimTracker, model) == 0x140) ? 1 : -1];
typedef char OursAssert_ObjectHiddenNodes[(offsetof(DObject, hiddenNodes) == 0x17c) ? 1 : -1];
typedef char OursAssert_ViewInvView[(offsetof(ViewParams_t, m_mInvView) == 0x9c) ? 1 : -1];
typedef char OursAssert_ViewMatrix[(offsetof(ViewParams_t, m_mView) == 0x11c) ? 1 : -1];
typedef char OursAssert_ViewFull[(offsetof(ViewParams_t, m_FullTransform) == 0x1dc) ? 1 : -1];
typedef char OursAssert_ViewPlanes[(offsetof(ViewParams_t, m_ClipPlanes) == 0x2d0) ? 1 : -1];
typedef char OursAssert_ViewClosePlanes[(offsetof(ViewParams_t, m_ReallyCloseClipPlanes) == 0x330) ? 1 : -1];
typedef char OursAssert_ViewPosition[(offsetof(ViewParams_t, m_Pos) == 0x3b4) ? 1 : -1];
typedef char OursAssert_ViewSize[(sizeof(ViewParams_t) == 0x3cc) ? 1 : -1];
typedef char OursAssert_ModelVector3[(sizeof(OursModelVector3) == 12) ? 1 : -1];

// Shared renderer state below uses established global names; model-owned
// scratch variables are defined in this candidate TU at their measured RVAs.

// Model-owned scratch/working globals, defined by this recovered core TU.
// File-local scratch shared with term and init.
#ifdef RENDERER_SOFT
// Soft model storage in descending address groups. Warble (3d004..3d10b)
// and queues (3cfc4, 3cfd0) precede the light and scratch buffers.
#include "d3d_model_module_lifecycle.cpp"
#include "d3d_model_shadow_helpers.cpp"

// OURS grouping based on the descending pairs in soft 10f84..10fbb.
// r_SizeAllLists and r_TermModelDraw identify each allocation. The soft
// unit owns the index pair too (3cf7c/3cf78, between nodes and vertices).
OursModelVector3 g_ModelDirectionalLights[1];       // soft +0x3cfac
uint8 *g_VisibleNodes;
uint32 g_VisibleNodesSize;
WORD *g_DrawIndexedIndices;
uint32 g_DrawIndexedIndicesSize;
void *g_TransformedVerts;
uint32 g_TransformedVertsSize;
uint8 g_ModelSpecular[4];
void *g_FogTransforms;
MODEL_UNIT_STATIC void *g_DirTransforms;
void *g_NormalTransforms;
MODEL_UNIT_STATIC uint32 g_NormalTransformsSize;
void *g_TransformedLightDirs[3];
void *g_PseudoIndices;
uint32 g_PseudoIndicesSize;
MODEL_UNIT_STATIC uint32 g_DirTransformsSize;
MODEL_UNIT_STATIC void *g_pDirTransforms;
#else
MODEL_UNIT_STATIC uint32 g_DirTransformsSize;              // B2 +0x52340
MODEL_UNIT_STATIC void *g_DirTransforms;                        // B2 +0x52344
MODEL_UNIT_STATIC void *g_pDirTransforms;                        // B2 +0x52348
MODEL_UNIT_STATIC uint32 g_NormalTransformsSize;                  // B2 +0x5234c
uint32 g_PseudoIndicesSize;                 // B2 +0x52370
void *g_PseudoIndices;                          // B2 +0x52374
void *g_TransformedLightDirs[3];                   // B2 +0x52378, 3-slot pointer array
void *g_NormalTransforms;                        // B2 +0x52384
void *g_FogTransforms;                        // B2 +0x52388
uint8 g_ModelSpecular[4];                         // B2 +0x5238c
uint32 g_TransformedVertsSize;                 // B2 +0x52390
void *g_TransformedVerts;                          // B2 +0x52394
uint32 g_VisibleNodesSize;                  // B2 +0x523a0
uint8 *g_VisibleNodes;                    // B2 +0x523a4
OursModelVector3 g_ModelDirectionalLights;          // B2 +0x523cc
#endif
uint32 g_bTintModel;                        // B2 +0x523fc
uint32 g_bDrawModelIndexed;                              // B2 +0x52400
float g_ModelBoundingRadius;                        // B2 +0x52404
uint32 g_bEnvMap;                       // B2 +0x52408
float g_DistToModel;                           // B2 +0x5240c
int g_LodNum;                             // B2 +0x52410
AnimTracker *g_pTracker;          // B2 +0x52414
DObject *g_pInstance;                   // B2 +0x52418
Model *g_pModel;                // B2 +0x5241c

extern uint8 g_CoolFogExtra;                   // B2 +0x52550
extern uint32 g_CV_DrawGuns;         // B2 +0x52cbc
extern int g_CV_EnvMapEnable;             // B2 +0x52c34
extern uint32 g_CV_ModelWarble;              // B2 +0x52bf0
extern uint32 g_CV_LodOffset;                  // B2 +0x52b7c
extern float g_CV_LodScale;                    // B2 +0x4e178
extern uint32 g_CV_TintModels;             // B2 +0x4e190

// Existing APIs and direct helpers identified by the call graph.
extern void r_SetupModelLight();                       // B2 +0x10840; helper identity not yet bound
#ifdef RENDERER_SOFT
extern void r_DoModelDrawing(DMatrix *transform);
#else
extern void r_DoModelDrawing(void *renderParams); // B2 +0x29190, matched by SDK +0x27300
#endif
extern void model_CreateTransforms2(void *modelArgument, ModelAnim *animA,
                                ModelAnim *animB, uint32 frameA,
                                uint32 frameB, float blend,
                                const DMatrix *parent, DMatrix *outputMatrices);
#ifdef D3D_SDK242
#else
extern void r_SetupVertexLists(void *eaxValue, void *edxValue, void *ecxValue); // B2 +0x10e7c
#endif
extern void __fastcall TransformNormal(DVector *pSrc, TLVertex *pDest, DMatrix *pMat);
extern void TransformStartWarble(void);
extern void __fastcall TransformWarble(DVector *pSrc, TLVertex *pDest, DMatrix *pMat);
// The two empty callbacks are folded into one address (d3d.ren 0x5200, soft.ren 0xf180).
extern void TransformStartNormal(void);
struct ModelVert_t;
extern void __fastcall TCalcNone(ModelVert_t *, TLVertex *);
extern void __fastcall TCalcEnvMap(ModelVert_t *, TLVertex *); // target function RVA +0x10de0

// OURS: native shared model callback/TU context.
struct MainWorld;
struct Model;
struct ModelAnim;
struct AnimTracker;
struct ModelVert_t
{
    float m_Pos[3];                 // +0x00
    float m_U, m_V;                 // +0x0c
    signed char normalX, normalY, normalZ; // +0x14
    uint8 m_iNode;                   // +0x17
    WORD m_iReplaced0, m_iReplaced1;                 // +0x18, +0x1a; role unresolved
};
typedef char OursAssert_ModelVertexSize[(sizeof(ModelVert_t) == 0x1c) ? 1 : -1];

// CVar names/links/defaults measured in both tables; C++ owners are OURS.

extern void *g_TransformedLightDirs[3];      // B2 +0x52378, measured three-slot buffer array.
extern void *g_NormalTransforms;           // B2 +0x52384, 64-byte per-type matrix records.
extern DVector g_ModelLightScale;   // B2 +0x52354.
extern DVector g_ModelLightAdd;     // B2 +0x52360.
extern uint8 g_ModelAlpha;            // B2 +0x5236c.

// BINARY_GUIDED: the zero-argument begin callback uses fastcall register-call lowering.
typedef void (__fastcall *OursModelBeginCallback)(void);
typedef void (__fastcall *OursModelVertexCallback)(ModelVert_t *, TLVertex *);
typedef void (__fastcall *OursModelTransformCallback)(DVector *, TLVertex *, DMatrix *);

// B2 0x3f200 lies in another unit (d3d_model_blend_frame.cpp: a plain stack call from 0x10e70, no register entry).
void model_InterpolateDVertices(Model *model, ModelAnim *animA,
                                    ModelAnim *animB, uint32 frameA,
                                    uint32 frameB, float blend);

#ifndef D3D_SDK242
void __fastcall TCalcNone(ModelVert_t *, TLVertex *)
{
}

// BINARY_GUIDED B2 +0x10de0 (139 bytes). Registers are logical input/source in
// ECX and output in EDX; only output UVs +0x18/+0x1c are written. The 64-byte
// table rows are per-type matrices (DMatrix records); their owner name is unknown.
// The vertex normal is rotated by the released matrix_ops.h MatVMul_3x3 (the unused z row is dropped by the
// Calculate both UVs before writing either one.
// UNCERTAIN (scale names): tu multiplies by B2 0x10052530 and tv by 0x1005252c. The strict d3d_RenderScene
// (d3d_draw.cpp, AVP2 seed `g_EnvUScale = g_EnvVScale = ...`; ICL 3.0 stores the inner target first, native
// fst 0x10052530 then fstp 0x1005252c) binds g_EnvVScale to 0x10052530 and g_EnvUScale to 0x1005252c, so the
// names below follow that verified binding. The SDK 24.2a model code pairs the outer (first-stored) scale with
// g_EnvUAdd, which suggests the retail scale names may be swapped; the code bytes do not depend on the names.
void __fastcall TCalcEnvMap(ModelVert_t *source, TLVertex *output)
{
    DVector normal, transformed;
    DMatrix *pMat = &((DMatrix *)g_NormalTransforms)[source->m_iNode];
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
static void ours_TransformModelRecord(ModelVert_t *source, TLVertex *output, TLVertex *transformOutput,
                                      OursModelTransformCallback transform,
                                      OursModelVertexCallback vertexCallback,
                                      uint32 *palette)
{
    DMatrix *matrix = &((DMatrix *)g_pModel->m_pTransforms)[source->m_iNode];
    transform((DVector *)source->m_Pos, transformOutput, matrix);
    OursModelNormal *normal = (OursModelNormal *)g_TransformedLightDirs[0] + (uint32)source->m_iNode;
    int light = source->normalX * normal->x +
                  source->normalY * normal->y +
                  source->normalZ * normal->z;
    output->color = palette[(light + 0x20000) >> 14];
    output->SetTCoordsRaw(source->m_U, source->m_V);
    vertexCallback(source, output);
}

// SIBLING_GUIDED: Shogo Mac r_SetupVertexLists (0x8124) confirms separate reverse-loop
// transform and colour cursors. Binary-guided offsets and names otherwise remain OURS.
// OURS: native pointer walks and per-channel palette writes at B2 0x10e70.
// The 32-entry local palette extent is inferred from native frame offsets; only 16 entries are filled.
void r_SetupVertexLists(void *beginValue, void *transformValue, void *uvValue)
{
    uint8 *tracker = (uint8 *)g_pTracker;
    OursModelBeginCallback begin = (OursModelBeginCallback)beginValue;
    OursModelTransformCallback transform = (OursModelTransformCallback)transformValue;
    OursModelVertexCallback vertexCallback = (OursModelVertexCallback)uvValue;
    model_InterpolateDVertices(g_pModel,
        *(ModelAnim **)(tracker + 0x20), *(ModelAnim **)(tracker + 0x30),
        *(uint32 *)(tracker + 0x2c), *(uint32 *)(tracker + 0x3c),
        *(float *)(tracker + 0x40));

    uint32 start = g_pModel->m_pLODVertStarts[g_LodNum];
    uint32 i;
    ModelVert_t *end = g_pModel->m_pVerts + g_pModel->m_nBaseVerts;
    ModelVert_t *first = g_pModel->m_pVerts + start;
    uint32 *remap = (uint32 *)g_PseudoIndices;
    uint32 *pEnd = remap + g_pModel->m_nBaseVerts;
    DVector delta, color;
    VEC_COPY(color, g_ModelLightAdd);
    VEC_MULSCALAR(delta, g_ModelLightScale, 0.0625f);
    uint32 palette[32];
    TLRGB *pColor = (TLRGB *)palette;
    for(i=16; i; --i)
    {
        pColor->r = (uint8)RoundFloatToInt(color.x);
        pColor->g = (uint8)RoundFloatToInt(color.y);
        pColor->b = (uint8)RoundFloatToInt(color.z);
        pColor->a = g_ModelAlpha;
        VEC_ADD(color, color, delta);
        ++pColor;
    }
    begin();
    ModelVert_t *source;
    uint32 *pRemap = (uint32 *)g_PseudoIndices + start;
    TLVertex *out = (TLVertex *)g_TransformedVerts;
    for(source = first; source < end; ++source)
    {
        *pRemap++ = (uint32)out;
        ours_TransformModelRecord(source, out, out, transform, vertexCallback, palette);
        ++out;
    }
    out = (TLVertex *)g_TransformedVerts + (g_pModel->m_nBaseVerts - start);
    uint32 *mapEnd = pEnd + g_LodNum;
    for(pRemap = pEnd; pRemap < mapEnd; ++pRemap)
        *pRemap = (uint32)out++;

    // BINARY_GUIDED: form the transform cursor before the colour cursor; frame is the index base operand.
    TLVertex *transformOutput = (TLVertex *)g_TransformedVerts + (g_LodNum + g_pModel->m_nBaseVerts - 1 - start);
    out = transformOutput;
    source = end + g_LodNum - 1;
#ifdef RENDERER_SOFT
    // 0xf663 scales the frame separately, then 0xf685 forms the
    // reverse cursor from the last base vertex and that byte offset.
    pRemap = pEnd - 1 + g_LodNum;
#else
    pRemap = pEnd + g_LodNum - 1;
#endif
    for(; source >= end; --source)
    {
        if(*pRemap == (uint32)out)
            ours_TransformModelRecord(source, out, transformOutput, transform, vertexCallback, palette);
        remap[source->m_iReplaced0] = *pRemap;
        remap[source->m_iReplaced1] = *pRemap;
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

struct OursPlainUV
{
    void Apply(ModelVert_t *, TLVertex *) {}
};

struct OursEnvUV
{
    void Apply(ModelVert_t *source, TLVertex *output)
    {
        DMatrix *m = &((DMatrix *)g_NormalTransforms)[source->m_iNode];
        float u = source->normalX * m->m[0][0] + source->normalY * m->m[0][1] + source->normalZ * m->m[0][2];
        float v = source->normalX * m->m[1][0] + source->normalY * m->m[1][1] + source->normalZ * m->m[1][2];
        output->SetTCoords(g_EnvUAdd + u * g_EnvVScale, g_EnvVAdd + v * g_EnvUScale);
    }
};

struct OursModelLighting
{
    void Apply(ModelVert_t *source, TLVertex *output, uint32 *palette)
    {
        OursModelNormal *normal = (OursModelNormal *)g_TransformedLightDirs[0] + (uint32)source->m_iNode;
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
    void Begin() { g_TempWarbleOffset = (DDWORD)g_ModelWarbleOffset; }
    void Apply(DVector *pSrc, TLVertex *pDest, DMatrix *pMat)
    {
        float scale;
        DVector vScaled;

        scale = g_ModelWarbleTableDiff[g_TempWarbleOffset & 31] * g_ModelWarbleBetween + g_ModelWarbleTable[g_TempWarbleOffset & 31];
        g_TempWarbleOffset++;
        VEC_MULSCALAR(vScaled, *pSrc, scale);
        pDest->rhw = MatVMul_H(&pDest->m_Vec, pMat, &vScaled);
    }
};

template<class UV, class Lighting, class Transform>
void r_SetupVertexLists(UV *uv, Lighting *lighting, Transform *transform)
{
    AnimTracker *tracker = g_pTracker;
    model_InterpolateDVertices(g_pModel, tracker->m_pPrevAnim, tracker->m_pCurAnim,
        tracker->m_iPrevFrame, tracker->m_iCurFrame, tracker->blend);

    uint32 start = g_pModel->m_pLODVertStarts[g_LodNum];
    uint32 i;
    ModelVert_t *end = g_pModel->m_pVerts + g_pModel->m_nBaseVerts;
    ModelVert_t *first = g_pModel->m_pVerts + start;
    uint32 *remap = (uint32 *)g_PseudoIndices;
    uint32 *pEnd = remap + g_pModel->m_nBaseVerts;
    DVector delta, color;
    VEC_COPY(color, g_ModelLightAdd);
    VEC_MULSCALAR(delta, g_ModelLightScale, 0.0625f);
    uint32 palette[32];
    TLRGB *pColor = (TLRGB *)palette;
    for(i=16; i; --i)
    {
        pColor->r = (uint8)RoundFloatToInt(color.x);
        pColor->g = (uint8)RoundFloatToInt(color.y);
        pColor->b = (uint8)RoundFloatToInt(color.z);
        pColor->a = g_ModelAlpha;
        VEC_ADD(color, color, delta);
        ++pColor;
    }
    transform->Begin();
    ModelVert_t *source;
    uint32 *pRemap = (uint32 *)g_PseudoIndices + start;
    TLVertex *out = (TLVertex *)g_TransformedVerts;
    for(source = first; source < end; ++source)
    {
        *pRemap++ = (uint32)out;
        DMatrix *matrix = &((DMatrix *)g_pModel->m_pTransforms)[source->m_iNode];
        transform->Apply((DVector *)source->m_Pos, out, matrix);
        lighting->Apply(source, out, palette);
        out->SetTCoordsRaw(source->m_U, source->m_V);
        uv->Apply(source, out);
        ++out;
    }
    out = (TLVertex *)g_TransformedVerts + (g_pModel->m_nBaseVerts - start);
    uint32 *mapEnd = pEnd + g_LodNum;
    for(pRemap = pEnd; pRemap < mapEnd; ++pRemap)
        *pRemap = (uint32)out++;

    // BINARY_GUIDED: form the transform cursor before the colour cursor; frame is the index base operand.
    TLVertex *transformOutput = (TLVertex *)g_TransformedVerts + (g_LodNum + g_pModel->m_nBaseVerts - 1 - start);
    out = transformOutput;
    source = end + g_LodNum - 1;
    pRemap = pEnd + g_LodNum - 1;
    for(; source >= end; --source)
    {
        if(*pRemap == (uint32)out)
        {
            DMatrix *matrix = &((DMatrix *)g_pModel->m_pTransforms)[source->m_iNode];
            transform->Apply((DVector *)source->m_Pos, transformOutput, matrix);
            lighting->Apply(source, out, palette);
            out->SetTCoordsRaw(source->m_U, source->m_V);
            uv->Apply(source, out);
        }
        remap[source->m_iReplaced0] = *pRemap;
        remap[source->m_iReplaced1] = *pRemap;
        --out;
        --transformOutput;
        --pRemap;
    }
}
#endif

void r_SetupShadowVertexLists()
{
#ifdef D3D_SDK242
    OursPlainUV plain;
    OursModelLighting lighting;
    OursNormalTransform normal;
    r_SetupVertexLists(&plain, &lighting, &normal);
#else
    r_SetupVertexLists((void *)&TransformStartNormal,
                          (void *)&TransformNormal,
                          (void *)&TCalcNone);
#endif
}

static AnimTracker *ours_TrackerFromObject(DObject *object)
{
    return &object->tracker;
}

static Model *ours_ModelFromObject(DObject *object)
{
    return object->tracker.model;
}


// SIBLING_GUIDED: Shogo Linux glx.ren r_SizeAllLists (static; FALSE when an allocation fails, the failing list's
// size is zeroed except for the three light-direction buffers). Expanded into the body by -Qip.
static int r_SizeAllLists()
{
    uint32 i;

    if(g_pModel->m_nNodeDWords > g_VisibleNodesSize)
    {
        dfree(g_VisibleNodes);
        g_VisibleNodes = (uint8 *)dalloc(g_pModel->m_nNodeDWords * 4);
        if(!g_VisibleNodes)
        {
            g_VisibleNodesSize = 0;
            return 0;
        }
        g_VisibleNodesSize = g_pModel->m_nNodeDWords;
    }
    if(g_pModel->m_nVerts > g_TransformedVertsSize)
    {
        dfree(g_TransformedVerts);
        g_TransformedVerts = dalloc(g_pModel->m_nVerts * 32);
        if(!g_TransformedVerts)
        {
            g_TransformedVertsSize = 0;
            return 0;
        }
        g_TransformedVertsSize = g_pModel->m_nVerts;
    }
    if(g_pModel->m_nVerts > g_PseudoIndicesSize)
    {
        dfree(g_PseudoIndices);
        g_PseudoIndices = dalloc(g_pModel->m_nVerts * 4);
        if(!g_PseudoIndices)
        {
            g_PseudoIndicesSize = 0;
            return 0;
        }
        g_PseudoIndicesSize = g_pModel->m_nVerts;
    }
    if(g_pModel->m_nTransforms > g_NormalTransformsSize)
    {
        dfree(g_NormalTransforms);
        g_NormalTransforms = dalloc(g_pModel->m_nTransforms * 64);
        if(!g_NormalTransforms)
        {
            g_NormalTransformsSize = 0;
            return 0;
        }
        g_NormalTransformsSize = g_pModel->m_nTransforms;
    }
    if(g_pModel->m_nTransforms > g_DirTransformsSize)
    {
        dfree(g_FogTransforms);
        dfree(g_DirTransforms);
        g_DirTransforms = dalloc(g_pModel->m_nTransforms * 64);
        g_FogTransforms = dalloc(g_pModel->m_nTransforms * 64);
        if(!g_DirTransforms || !g_FogTransforms)
        {
            g_DirTransformsSize = 0;
            return 0;
        }
        g_DirTransformsSize = g_pModel->m_nTransforms;
        for(i=0; i < 3; i++)
        {
            dfree(g_TransformedLightDirs[i]);
            g_TransformedLightDirs[i] = dalloc(g_pModel->m_nTransforms * 12);
            if(!g_TransformedLightDirs[i])
                return 0;
        }
    }
    return 1;
}

// SIBLING_GUIDED: Shogo Linux glx.ren r_TransformLightDirs (static there): the model light direction into camera
// space, then into every node's space as a 1024-scale vector (B2 has one direction and one output list).
#if defined(D3D_SDK242) || defined(RENDERER_SOFT)
// Shogo Mac r_DrawModelObject calls these two helpers at +0x3a4 and +0x3a8.
// Its r_TransformLightDirs (0x8a10) owns both direction vectors.
#ifdef RENDERER_SOFT
// Linux soft.ren 25eda..262b8 indexes the 12-byte directional light array
// and the output pointer table with the same signed index, even with one
// light. The output triples are the normals read by r_SetupVertexLists.
static inline void r_TransformLightDirs()
{
    DVector nodeDir, lightDir;
    DMatrix *pPose;
    OursModelNormal *pScratch;
    uint32 i;
    float mag;
    int n;

    for(n = 0; n < (int)(sizeof(g_ModelDirectionalLights) / sizeof(g_ModelDirectionalLights[0])); ++n)
    {
        lightDir.x = -g_ModelDirectionalLights[n].x;
        lightDir.y = -g_ModelDirectionalLights[n].y;
        lightDir.z = -g_ModelDirectionalLights[n].z;
        MatVMul_InPlace_3x3(&g_ViewParams.m_mInvView, &lightDir);
        pScratch = (OursModelNormal *)g_TransformedLightDirs[n];
        pPose = (DMatrix *)g_pDirTransforms;
        for(i=g_pModel->m_nTransforms; i; i--)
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
            pScratch->x = RoundFloatToInt(nodeDir.x * 1024.0f);
            pScratch->y = RoundFloatToInt(nodeDir.y * 1024.0f);
            pScratch->z = RoundFloatToInt(nodeDir.z * 1024.0f);
            ++pScratch;
            ++pPose;
        }
    }
}
#else
inline void r_TransformLightDirs()
{
    DVector nodeDir, lightDir;
    DMatrix *pPose;
    int *pScratch;
    uint32 i;
    float mag;

    lightDir.x = -g_ModelDirectionalLights.x;
    lightDir.y = -g_ModelDirectionalLights.y;
    lightDir.z = -g_ModelDirectionalLights.z;
    MatVMul_InPlace_3x3(&g_ViewParams.m_mInvView, &lightDir);
    pScratch = (int *)g_TransformedLightDirs[0];
    pPose = (DMatrix *)g_pDirTransforms;
    for(i=g_pModel->m_nTransforms; i; i--)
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
#endif

inline void r_SetupVisibleNodes()
{
    uint8 *pHidden;
    DWordClear(g_VisibleNodes, 0x01010101, g_pModel->m_nNodeDWords);
    if(g_pInstance->hiddenNodes)
    {
        pHidden = g_pInstance->hiddenNodes;
        while(*pHidden != 0xff)
        {
            g_VisibleNodes[*pHidden] = 0;
            ++pHidden;
        }
    }
}
#else
// The caller negates the direction so this transform can inline.
inline void r_TransformLightDirs(DVector *lightDir)
{
    DVector nodeDir;
    DVector *pNodeDir = &nodeDir;   // OURS: the node direction's early reference (ICL-LOC-05), native frame order: light direction below it
    DMatrix *pPose;
    int *pScratch;
    uint32 i;
    float mag;

    MatVMul_InPlace_3x3(&g_ViewParams.m_mInvView, lightDir);
    pScratch = (int *)g_TransformedLightDirs[0];
    pPose = (DMatrix *)g_pDirTransforms;
    for(i=g_pModel->m_nTransforms; i; i--)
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
// BINARY_DECOMPILED, B2 +0x11230 (static: pure -Qip register entry, object in EAX, called from r_DrawModel).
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
static void r_DrawModelObject(DObject *object)
{
    DMatrix transform;
    DMatrix invViewTransform;
    DMatrix finalTransform;
    DVector delta;
#if !defined(D3D_SDK242) && !defined(RENDERER_SOFT)
    struct OursLightDir { float v[3]; } lightDir;  // OURS indexed storage for the vector
#endif
    ModelAnim *pPrevAnim, *pCurAnim;
    float nearTier, farTier, step;
#if !defined(D3D_SDK242) && !defined(RENDERER_SOFT)
    uint8 *pHidden;
#endif

#ifdef RENDERER_SOFT
    // Soft f770. Mac a0ac..a0bc fetches the model through the published tracker.
    g_pTracker = &object->tracker;
    g_pModel = g_pTracker->model;
#elif defined(D3D_SDK242)
    g_pTracker = ours_TrackerFromObject(object);
    g_pModel = object->tracker.model;
#else
    g_pTracker = ours_TrackerFromObject(object);
    g_pModel = ours_TrackerFromObject(object)->GetModel();
#endif
    g_pInstance = object;
#ifdef RENDERER_SOFT
    // 0xf7a7 clears this even when the object requests environment mapping.
    g_bEnvMap = 0;
#else
    if((g_CV_EnvMapAll || (object->flags & FLAG_ENVIRONMENTMAP)) && g_CV_EnvMapEnable && g_pStruct->m_pEnvMapTexture)
        g_bEnvMap = 1;
    else
        g_bEnvMap = 0;
#endif

#ifndef D3D_SDK242
    if(!g_CV_DrawGuns && (object->flags & FLAG_REALLYCLOSE))
        return;

#endif
    pPrevAnim = g_pTracker->m_pPrevAnim;
    pCurAnim = g_pTracker->m_pCurAnim;
    VEC_SUB(delta, g_pInstance->position, g_ViewParams.m_Pos);
    g_DistToModel = (float)sqrt(VEC_MAGSQR(delta));

    nearTier = g_pModel->m_LODStartDistance * g_CV_LodScale;
    farTier = g_pModel->m_LODMaxDistance * g_CV_LodScale;
    step = g_pModel->m_LODIncrement * g_CV_LodScale;

    if(g_CV_TintModels && (object->flags & 4) && object->m_ColorA == 0xff)
        g_bTintModel = 1;
    else
        g_bTintModel = 0;

    if(nearTier > g_DistToModel)
        g_LodNum = 0;
    else if(farTier < g_DistToModel)
        return;
    else
        g_LodNum = (int)((g_DistToModel - nearTier) / step);

    g_LodNum += g_CV_LodOffset;
    if(g_LodNum >= (int)g_pModel->m_nLODs)
        g_LodNum = g_pModel->m_nLODs - 1;
    if(g_LodNum < 0)
        g_LodNum = 0;

    if(g_DistToModel >= g_pModel->m_DrawIndexedDistance)
        g_bDrawModelIndexed = 1;
    else
        g_bDrawModelIndexed = 0;

    r_SetupModelLight();
#ifdef D3D_SDK242
    ours_ModelTriangleAccumulator = 0;
#endif
    if((g_LodNum * 2) >= (int)g_pModel->m_nTris)
        return;

    if(!r_SizeAllLists())
        return;

    if(g_ModelHookData.objectFlags & 0x40)
    {
        g_ClipMask |= 1;
        g_ViewParams.m_NearZ = 0.01f;
    }

    // The object transform, then the handedness change (negated third column).
#if !defined(D3D_SDK242) && !defined(RENDERER_SOFT)
    DVector *pLightDir = (DVector *)&lightDir;  // OURS vector view
#endif
    d3d_SetupTransformation(&g_pInstance->position, (float *)&g_pInstance->rotation,
        &g_pInstance->scale, &transform);
    transform.m[0][2] = -transform.m[0][2];
    transform.m[1][2] = -transform.m[1][2];
    transform.m[2][2] = -transform.m[2][2];
    transform.m[3][2] = -transform.m[3][2];

    if(g_bEnvMap)
        model_CreateTransforms2(g_pModel, pPrevAnim, pCurAnim, g_pTracker->m_iPrevFrame,
            g_pTracker->m_iCurFrame, g_pTracker->blend, &transform,
            (DMatrix *)g_NormalTransforms);

    if(g_CV_CoolFog)
    {
        r_GetSpecularFromPoint((const float *)&g_pInstance->position, g_ModelSpecular);
        uint8 alpha = g_ModelSpecular[3], bias = g_CoolFogExtra;
        if(alpha > bias)
            g_ModelSpecular[3] = alpha - bias;
        else
            g_ModelSpecular[3] = 0;
    }

    if(g_ClipMask & 0x3f)
    {
        g_pDirTransforms = g_pModel->m_pTransforms;
        MatMul(&finalTransform, &g_ViewParams.m_mView, &transform);
    }
    else
    {
        MatMul(&invViewTransform, &g_ViewParams.m_mInvView, &transform);
        model_CreateTransforms2(g_pModel, pPrevAnim, pCurAnim, g_pTracker->m_iPrevFrame,
            g_pTracker->m_iCurFrame, g_pTracker->blend, &invViewTransform,
            (DMatrix *)g_DirTransforms);
        g_pDirTransforms = g_DirTransforms;
        MatMul(&finalTransform, &g_ViewParams.m_FullTransform, &transform);
    }
    model_CreateTransforms2(g_pModel, pPrevAnim, pCurAnim, g_pTracker->m_iPrevFrame,
        g_pTracker->m_iCurFrame, g_pTracker->blend, &finalTransform,
        (DMatrix *)g_pModel->m_pTransforms);

#if defined(D3D_SDK242) || defined(RENDERER_SOFT)
    r_TransformLightDirs();
    r_SetupVisibleNodes();
#else
    lightDir.v[0] = -g_ModelDirectionalLights.x;
    lightDir.v[1] = -g_ModelDirectionalLights.y;
    lightDir.v[2] = -g_ModelDirectionalLights.z;
    r_TransformLightDirs(pLightDir);

    DWordClear(g_VisibleNodes, 0x01010101, g_pModel->m_nNodeDWords);
    if(g_pInstance->hiddenNodes)
    {
        pHidden = g_pInstance->hiddenNodes;
        while(*pHidden != 0xff)
        {
            g_VisibleNodes[*pHidden] = 0;
            ++pHidden;
        }
    }
#endif

#ifdef D3D_SDK242
    OursPlainUV plain;
    OursEnvUV environment;
    OursModelLighting lighting;
    OursNormalTransform normal;
    OursWarbleTransform warble;
    if(g_CV_ModelWarble)
    {
        if(g_bEnvMap)
            r_SetupVertexLists(&environment, &lighting, &warble);
        else
            r_SetupVertexLists(&plain, &lighting, &warble);
    }
    else
    {
        if(g_bEnvMap)
            r_SetupVertexLists(&environment, &lighting, &normal);
        else
            r_SetupVertexLists(&plain, &lighting, &normal);
    }
#else
    if(g_CV_ModelWarble)
    {
        if(g_bEnvMap)
            r_SetupVertexLists((void *)&TransformStartWarble, (void *)&TransformWarble,
                (void *)&TCalcEnvMap);
        else
            r_SetupVertexLists((void *)&TransformStartWarble, (void *)&TransformWarble,
                (void *)&TCalcNone);
    }
    else
    {
        if(g_bEnvMap)
            r_SetupVertexLists((void *)&TransformStartNormal, (void *)&TransformNormal,
                (void *)&TCalcEnvMap);
        else
            r_SetupVertexLists((void *)&TransformStartNormal, (void *)&TransformNormal,
                (void *)&TCalcNone);
    }
#endif

    r_DoModelDrawing(&transform);
#ifdef D3D_SDK242
    g_nModelTrisDrawn += ours_ModelTriangleAccumulator;
#endif
}

#define LTMAX(a, b)		((a) > (b) ? (a) : (b))

// The sphere clip test (the d3d_particles.cpp r_GetSphereClipMask body), expanded inline here.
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
// times the largest scale (LTMAX, as in r_ProcessParticles), then the sphere clip test. Static: the binary
// has a pure -Qip register entry (object in EAX) with the clip-mask argument folded to &g_ClipMask, kept out of line.
static int r_GetModelClipMask(DObject *object, uint32 *clipMask)
{
    uint8 *instance = (uint8 *)object;
    OursAnimBoundView *previous = *(OursAnimBoundView **)(instance + 0x14c);
    OursAnimBoundView *current = *(OursAnimBoundView **)(instance + 0x15c);

    g_ModelBoundingRadius = LTMAX(previous->m_Radius, current->m_Radius) *
        LTMAX(*(float *)(instance + 0x54), LTMAX(*(float *)(instance + 0x58), *(float *)(instance + 0x5c)));
    if (!ours_GetSphereClipFlags((DVector *)(instance + 0x38), g_ModelBoundingRadius,
        (*(uint32 *)(instance + 0x28) & 0x40) ? g_ViewParams.m_ReallyCloseClipPlanes : g_ViewParams.m_ClipPlanes,
        clipMask))
        return 0;
    return 1;
}

// BINARY_DECOMPILED, B2 +0x12670. Counter construction, visibility gate,
// body call and scene tick accumulation follow the native order.
void r_DrawModel(DObject *object)
{
    Counter counter(CSTART_NONE);
    uint32 elapsed;

    if (g_CV_DrawModels && r_GetModelClipMask(object, &g_ClipMask))
    {
        cnt_StartCounter(&counter);
        r_DrawModelObject(object);
        elapsed = cnt_EndCounter(&counter);
        *g_pSceneDesc->modelTicks += elapsed;
    }
}

#ifdef D3D_SDK242
extern OursModelVector3 g_FogDir;
#include "r_object_queues.h"
#elif !defined(RENDERER_SOFT)
#include "d3d_model_shadow_helpers.cpp"
#include "d3d_model_module_lifecycle.cpp"
#endif

// ---- Shadow helpers (B2 0x126d0..0x1283f) ----
// The shadow probe traces 3000 units straight down regardless of the supplied direction and returns the hit plane.
int r_SetupShadowPlane(void *objectPosition, void *planeRecord,
                               void *unusedDirection)
{
    DVector *position=(DVector *)objectPosition;
    DVector end, hit;
    Node_t *root;
    if(g_DistToModel > 1500.0f)
        return 0;
    end.x=position->x;
    end.y=position->y-3000.0f;
    end.z=position->z;
    root=*(Node_t **)((uint8 *)g_pWorldBsp+0x44);
    return IntersectLine(root,position,&end,&hit,
        (OursModelPlaneHit *)planeRecord,(OursNodeVisitCallback)0)!=0;
}

// Native four-argument helper ignores pointScratch. It projects along d
// onto n dot x = planeDistance. The homogeneous matrix is
// (n dot d) I - d n^T, with translation d*planeDistance.
void r_SetupShadowMatrix(void *outMatrix, void *planeRecord,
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
// Reset the shadow direction data and the two model queues before drawing a frame.

// OURS name inferred from the model row at handler table RVA 0x4e9c0: the
// adjacent measured slot at 0x4e9c4 is d3d_ProcessModel (RVA 0x29b80).
void r_ModelPreFrame()
{
    // Released DVector.h VEC_SET/VEC_NORM on each direction; the table rows
    // are viewed as three vectors over the measured float[9].
    DVector *rows = (DVector *)g_ModelShadowLights;

#ifdef RENDERER_SOFT
    VEC_SET(g_ModelDirectionalLights[0], 0.0f, -2.0f, -1.0f);
    VEC_NORM(g_ModelDirectionalLights[0]);
#else
    VEC_SET(g_ModelDirectionalLights, 0.0f, -2.0f, -1.0f);
    VEC_NORM(g_ModelDirectionalLights);
#endif
    VEC_SET(g_FogDir, 0.0f, -2.0f, 0.0f);
    VEC_NORM(g_FogDir);
    VEC_SET(rows[0], 0.0f, -1.0f, -1.0f);
    VEC_SET(rows[1], -2.0f, -2.0f, -2.0f);
    VEC_SET(rows[2], 2.0f, -2.0f, -1.0f);
    VEC_NORM(rows[0]);
    VEC_NORM(rows[1]);
    VEC_NORM(rows[2]);

    dl_TieOff(&g_SolidModels);
    dl_TieOff(&g_TranslucentModels);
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
        g_ModelWarbleTable[i] = amplitude * sine + (scale + amplitude);
    }
    for (i = 0; i < 32; ++i)
        g_ModelWarbleTableDiff[i] = g_ModelWarbleTable[(i + 1) & 31] - g_ModelWarbleTable[i];
}

// r_TermModelDraw (0x12b10) is the last function of this unit before its static initializer (0x12bf0)
// and compiles exact only with the unit's -O1 flags; moved here from d3d_model_module_lifecycle.cpp.
// the native order; dfree itself owns null handling.
void r_TermModelDraw()
{
    // B2 uses a pointer loop over the three-slot model-normal scratch array.
    int i;

    for (i = 0; i < 3; ++i)
    {
        if (g_TransformedLightDirs[i])
        {
            dfree(g_TransformedLightDirs[i]);
            g_TransformedLightDirs[i] = 0;
        }
    }

    dfree(g_DrawIndexedIndices);
    g_DrawIndexedIndices = 0;
    dfree(g_VisibleNodes);
    g_VisibleNodes = 0;
    dfree(g_PseudoIndices);
    g_PseudoIndices = 0;
    dfree(g_TransformedVerts);
    g_TransformedVerts = 0;
    dfree(g_NormalTransforms);
    g_NormalTransforms = 0;
    g_NormalTransformsSize = 0;
    dfree(g_FogTransforms);
    g_FogTransforms = 0;
    dfree(g_DirTransforms);
    g_DirTransforms = 0;
    r_TermModelDrawExtra();
}


// OURS: ordinary binary-guided source proposal for the model module init
// callback registered in g_ObjectHandlers[1]: B2.1 0x12c10 (290 mapped bytes),
// SDK24.2a 0x140d0; B2.0 is byte-identical.
#ifndef RENDERER_SOFT
extern uint32 g_DrawIndexedIndicesSize;      // B2 +0x52398, model-mesh TU
#endif
// OURS name from the verified module-init slot at g_ObjectHandlers[1].
void r_InitModelDraw()
{
    int i;
    for (i = 0; i < 3; ++i)
        g_TransformedLightDirs[i] = 0;

#ifdef RENDERER_SOFT
    // Mac r_InitModelDraw calls the shared builder. Soft 10eb0 expands it.
    r_SetupWarbleTable();
#else
    float sine, scale, amplitude;
    // The init callback carries its own copy of the warble table build
    // (the same operations as r_SetupWarbleTable above).
    for (i = 0; i < 32; ++i)
    {
        sine = (float)sin(((float)i * 0.03125f) * 6.2831855f);
        scale = g_CV_WarbleScale;
        amplitude = (1.0f - (scale < 0.0f ? 0.0f : (scale > 1.0f ? 1.0f : scale))) * 0.5f;
        g_ModelWarbleTable[i] = amplitude * sine + (scale + amplitude);
    }
    for (i = 0; i < 32; ++i)
        g_ModelWarbleTableDiff[i] = g_ModelWarbleTable[(i + 1) & 31] - g_ModelWarbleTable[i];
#endif
    // The D3D copy emits these stores in roughly reverse statement order.
    g_DrawIndexedIndices = 0;
    g_DrawIndexedIndicesSize = 0;
    g_VisibleNodes = 0;
    g_VisibleNodesSize = 0;
    g_PseudoIndices = 0;
    g_PseudoIndicesSize = 0;
    g_TransformedVerts = 0;
    g_TransformedVertsSize = 0;
    g_NormalTransforms = 0;
    g_NormalTransformsSize = 0;
    g_FogTransforms = 0;
    g_DirTransforms = 0;

    // Native initializes solid first, clears warble phase/scale, then ties off
    // the translucent head. The same canonical heads are reset by ModelPreFrame.
    dl_TieOff(&g_SolidModels);
    g_ModelWarbleBetween = 0.0f;
    g_ModelWarbleOffset = 0.0f;
    dl_TieOff(&g_TranslucentModels);
}

