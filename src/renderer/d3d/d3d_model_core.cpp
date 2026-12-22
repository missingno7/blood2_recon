// Model drawing of d3d.ren and soft.ren (B2 0x10630..0x12c10): per-model lighting, the vertex callbacks, the vertex
// lists, r_DrawModelObject, the visibility test, r_DrawModel, the shadow helpers and the module init and term.
// The pose storage that only this unit uses is file-local. SDK builds set up the vertices with templates instead of
// the retail callbacks. Function and global names are those of Shogo where its builds have them.

// ---- Per-frame model lighting (B2 0x10630..0x10c4e) ----
#include <math.h>
#include "ours_lt1_view_params.h"
#include <stddef.h>
#include "r_slots.h"
#include "lt1_light_grid.h"
#include "3d_ops.h"
#include "r_model.h"
#include "r_world_bsp.h"
#include "r_world_geometry.h"
#include "r_world.h"
#include "r_scene.h"
#include "r_lighting.h"
#include "d3d_panning_sky.h"
#include "r_console_vars.h"
#include "d3d_clip_state.h"

// Keep the light-grid and quaternion inline definitions ahead of the model-lighting helpers.
#include "lt1_light_grid_sample.h"
#ifndef D3D_SDK242
#include "quat_lt1.h"
#include "lt1_object_transform.h"
#define OURS_MODEL_UNIT_MEMBER      // the included tail files below compile as parts of this object
#endif
extern uint32 g_CloudMapSize[2];                 // B2 +0x52cac, d3d_draw.cpp provider.
extern uint32 g_CloudMapMask[2];                 // B2 +0x52ca4, d3d_draw.cpp provider.
extern int g_CV_CloudMapLight; // Common convar provider owns native linked storage.

// The light of the current model (Shogo names): the directional light added by the normal, the ambient colour and alpha.
DVector g_ModelLightScale;                  // B2 +0x52354
DVector g_ModelLightAdd(0.0f, 0.0f, 0.0f);  // B2 +0x52360, RGB 0..255
uint8 g_ModelAlpha;                         // B2 +0x5236c

// The last field is initialised to the light vector; r_CallModelHook sets the others.
OursModelHookData g_ModelHookData = { 0, 0, 0, &g_ModelLightAdd };

#include "lt1_segment_query.h"

extern void *g_FogTransforms;               // B2 +0x52388
#ifndef RENDERER_SOFT
extern WORD *g_DrawIndexedIndices;          // B2 +0x5239c, model-mesh TU
#endif
void r_TermModelDrawExtra(); // native 0x8e90, shadow no-clip unit

// r_SetupWarbleTable is defined below; d3d_draw.cpp calls it when the WarbleScale console value changes.

// ---- Model vertex callbacks (B2 0x10c50..0x10ddf; not present in SDK 24.2a) ----
#ifndef D3D_SDK242
// The vertex is projected to clip space with MatVMul_H; warbling models advance their 32-entry table once per vertex.
#include "r_slots.h"
#include "3d_ops.h"

#endif

// ---- Model draw: hook callbacks, the draw body, visibility, r_DrawModel (B2 0x10de0..0x126cf) ----

#include <math.h>
#include <stddef.h>
#include "r_slots.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include "quat_lt1.h"
#include "counter.h"
#include "lt1_object_transform.h"

// B2 +0x10630. Lets the game's model hook change the light colour and flags of the model about to be drawn.
inline void r_CallModelHook()
{
    DObject *object = g_pInstance;

    g_ModelHookData.m_ObjectFlags = object->m_Flags;
    g_ModelHookData.m_hObject = (HLOCALOBJ)object;
    g_ModelHookData.m_Flags = MHF_USETEXTURE;
    if (g_pSceneDesc->m_ModelHookFn)
        g_pSceneDesc->m_ModelHookFn(&g_ModelHookData, g_pSceneDesc->m_ModelHookUser);
}

// B2 +0x10680. CloudMapLight: darkens the directional light where the panning cloud layer covers the sky above the
// polygon under the model. The cloud map implies g_pPanningSkyInfo; the game does not check it.
inline void r_ScaleFromClouds()
{
    OursModelPlaneHit hitPlane;
    DVector query, hit;
    DObject *object;
    Node_t *node;
    float cloudU, cloudV, light;
    int x, y;

    if (!g_CV_CloudMapLight || !g_pCloudMapIntensity || !g_pWorldBsp)
        return;

    object = g_pInstance;
    VEC_COPY(query, object->m_Pos);
    query.y -= 200.0f;
    node = IntersectLine(g_pWorldBsp->m_RootNode, &object->m_Pos,
                                      &query, &hit, &hitPlane, (OursNodeVisitCallback)0);
    if(node && node->m_pPoly && node->m_pPoly->m_pSurface &&
       (node->m_pPoly->m_pSurface->m_Flags & SURF_PANNINGSKY))
    {
    cloudU = (g_pPanningSkyInfo->m_OffsetX + object->m_Pos.x) / g_pPanningSkyInfo->m_ScaleX;
    cloudV = (g_pPanningSkyInfo->m_OffsetZ + object->m_Pos.z) / g_pPanningSkyInfo->m_ScaleZ;
    x = (int)cloudU & (int)g_CloudMapMask[0];
    y = (int)cloudV & (int)g_CloudMapMask[1];

    light = (object->m_Pos.y - hit.y) * 0.0025f;
    light += (float)g_pCloudMapIntensity[(uint32)x + (uint32)y * g_CloudMapSize[0]] * (1.0f / 255.0f);
    light = DCLAMP(light, 0.2f, 1.0f);

    g_ModelLightScale.x *= light;
    g_ModelLightScale.y *= light;
    g_ModelLightScale.z *= light;
    }
}

// d3d.ren 2.1 0x10840
inline void r_SetupModelLight()
{
    DVector dynamicAdd;
    DVector maxLight;
    DRGBColor sample;

    g_ModelAlpha = g_pInstance->m_ColorA;
    if (g_bTintModel)
    {
        VEC_INIT(g_ModelLightAdd);
    }
    else
    {
        g_ModelLightAdd.x = (float)g_pInstance->m_ColorR;
        g_ModelLightAdd.y = (float)g_pInstance->m_ColorG;
        g_ModelLightAdd.z = (float)g_pInstance->m_ColorB;
    }

    g_ModelLightAdd.x += g_pSceneDesc->m_GlobalModelLightAdd.x;
    g_ModelLightAdd.y += g_pSceneDesc->m_GlobalModelLightAdd.y;
    g_ModelLightAdd.z += g_pSceneDesc->m_GlobalModelLightAdd.z;

    if (g_pInstance->m_Flags & FLAG_NOLIGHT)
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
        w_GetLightVal(&g_pMainWorld->m_LightTable,
                      &g_pInstance->m_Pos, &sample);
        g_ModelLightScale.x = (float)sample.r;
        g_ModelLightScale.y = (float)sample.g;
        g_ModelLightScale.z = (float)sample.b;
    }
    else
    {
        VEC_INIT(g_ModelLightScale);
    }

    g_ModelLightScale.x += g_pSceneDesc->m_GlobalModelDirAdd.x;
    g_ModelLightScale.y += g_pSceneDesc->m_GlobalModelDirAdd.y;
    g_ModelLightScale.z += g_pSceneDesc->m_GlobalModelDirAdd.z;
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

void __fastcall TransformNormal(ModelVert_t *pSrc, TLVertex *pDest, DMatrix *pMat)
{
	pDest->rhw = MatVMul_H(&pDest->m_Vec, pMat, &pSrc->m_Pos);
}

void TransformStartWarble()
{
	g_TempWarbleOffset = (int)g_ModelWarbleOffset;
}

void __fastcall TransformWarble(ModelVert_t *pSrc, TLVertex *pDest, DMatrix *pMat)
{
	float scale;
	DVector vScaled;

	scale = g_ModelWarbleTableDiff[g_TempWarbleOffset & 31] * g_ModelWarbleBetween + g_ModelWarbleTable[g_TempWarbleOffset & 31];
	g_TempWarbleOffset++;
	VEC_MULSCALAR(vScaled, pSrc->m_Pos, scale);
	pDest->rhw = MatVMul_H(&pDest->m_Vec, pMat, &vScaled);
}

#endif


struct OursModelVector3
{
    float x, y, z;
};



typedef char OursAssert_TrackerSize[(sizeof(AnimTracker) == 0x44) ? 1 : -1];
typedef char OursAssert_ClipPlaneSize[(sizeof(DPlane) == 0x10) ? 1 : -1];
typedef char OursAssert_ViewInvView[(offsetof(ViewParams_t, m_mInvView) == 0x9c) ? 1 : -1];
typedef char OursAssert_ViewMatrix[(offsetof(ViewParams_t, m_mView) == 0x11c) ? 1 : -1];
typedef char OursAssert_ViewFull[(offsetof(ViewParams_t, m_FullTransform) == 0x1dc) ? 1 : -1];
typedef char OursAssert_ViewPlanes[(offsetof(ViewParams_t, m_ClipPlanes) == 0x2d0) ? 1 : -1];
typedef char OursAssert_ViewClosePlanes[(offsetof(ViewParams_t, m_ReallyCloseClipPlanes) == 0x330) ? 1 : -1];
typedef char OursAssert_ViewPosition[(offsetof(ViewParams_t, m_Pos) == 0x3b4) ? 1 : -1];
typedef char OursAssert_ViewSize[(sizeof(ViewParams_t) == 0x3cc) ? 1 : -1];
typedef char OursAssert_ModelVector3[(sizeof(OursModelVector3) == 12) ? 1 : -1];

// Scratch buffers and working state of the current model (B2 addresses).

// Model-owned scratch/working globals, defined by this recovered core TU.
// File-local scratch shared with term and init.
#ifdef RENDERER_SOFT
// soft.ren places this storage in descending address order: the warble state and queues, then the buffers.
#include "d3d_model_module_lifecycle.cpp"
#include "d3d_model_shadow_helpers.cpp"

// soft.ren 0x10f84..0x10fbb: r_SizeAllLists and r_TermModelDraw identify each allocation.
OursModelVector3 g_ModelDirectionalLights[1];       // soft +0x3cfac
uint8 *g_VisibleNodes;
uint32 g_VisibleNodesSize;
WORD *g_DrawIndexedIndices;
uint32 g_DrawIndexedIndicesSize;
void *g_TransformedVerts;
uint32 g_TransformedVertsSize;
uint8 g_ModelSpecular[4];
void *g_FogTransforms;
static void *g_DirTransforms;
void *g_NormalTransforms;
static uint32 g_NormalTransformsSize;
void *g_TransformedLightDirs[3];
void *g_PseudoIndices;
uint32 g_PseudoIndicesSize;
static uint32 g_DirTransformsSize;
static void *g_pDirTransforms;
#else
static uint32 g_DirTransformsSize;              // B2 +0x52340
static void *g_DirTransforms;                        // B2 +0x52344
static void *g_pDirTransforms;                        // B2 +0x52348
static uint32 g_NormalTransformsSize;                  // B2 +0x5234c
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

// The callbacks of r_SetupVertexLists: per model, per node transform and per vertex UV.
struct ModelVert_t;
typedef void (__fastcall *OursModelBeginCallback)(void);
typedef void (__fastcall *OursModelVertexCallback)(ModelVert_t *, TLVertex *);
typedef void (__fastcall *OursModelTransformCallback)(ModelVert_t *, TLVertex *, DMatrix *);

#ifdef RENDERER_SOFT
extern void r_DoModelDrawing(DMatrix *transform);
#else
extern void r_DoModelDrawing(DMatrix *transform);
#endif
extern void model_CreateTransforms2(Model *pModel, ModelAnim *animA,
                                ModelAnim *animB, uint32 frameA,
                                uint32 frameB, float blend,
                                const DMatrix *parent, DMatrix *outputMatrices);
#ifdef D3D_SDK242
#else
extern void r_SetupVertexLists(OursModelBeginCallback begin, OursModelTransformCallback transform,
                               OursModelVertexCallback vertexCallback);
#endif
extern void __fastcall TransformNormal(ModelVert_t *pSrc, TLVertex *pDest, DMatrix *pMat);
extern void TransformStartWarble(void);
extern void __fastcall TransformWarble(ModelVert_t *pSrc, TLVertex *pDest, DMatrix *pMat);
// TransformStartNormal and TCalcNone are empty and share one address (d3d.ren 0x5200, soft.ren 0xf180).
extern void TransformStartNormal(void);
struct ModelVert_t;
extern void __fastcall TCalcNone(ModelVert_t *, TLVertex *);
extern void __fastcall TCalcEnvMap(ModelVert_t *, TLVertex *); // target function RVA +0x10de0

// In d3d_model_pose.cpp.
void model_InterpolateDVertices(Model *model, ModelAnim *animA,
                                    ModelAnim *animB, uint32 frameA,
                                    uint32 frameB, float blend);

#ifndef D3D_SDK242
void __fastcall TCalcNone(ModelVert_t *, TLVertex *)
{
}

// B2 0x10de0. Environment mapping: rotates the vertex normal by its node's matrix and takes the UVs from its x and y.
// The names of the two scales are doubtful: tu multiplies by the global at 0x52530 and tv by the one at 0x5252c, which
// d3d_RenderScene (d3d_draw.cpp) binds as g_EnvVScale and g_EnvUScale. The SDK build pairs them the other way round.
void __fastcall TCalcEnvMap(ModelVert_t *source, TLVertex *output)
{
    DVector normal, transformed;
    DMatrix *pMat = &((DMatrix *)g_NormalTransforms)[source->m_iNode];
    float u, v;

    normal.x = (float)source->m_Normal[0];
    normal.y = (float)source->m_Normal[1];
    normal.z = (float)source->m_Normal[2];
    MatVMul_3x3(&transformed, pMat, &normal);
    u = g_EnvUAdd + transformed.x * g_EnvVScale;
    v = g_EnvVAdd + transformed.y * g_EnvUScale;
    output->tu = u;
    output->tv = v;
}
#endif

// OURS name: a light direction in a node's space, scaled by 1024.
struct OursModelNormal { int x, y, z; };

// OURS: transforms one vertex, lights it from the palette and gives it its UVs.
#ifndef D3D_SDK242
static void ours_TransformModelRecord(ModelVert_t *source, TLVertex *output, TLVertex *transformOutput,
                                      OursModelTransformCallback transform,
                                      OursModelVertexCallback vertexCallback,
                                      uint32 *palette)
{
    DMatrix *matrix = &g_pModel->m_pTransforms[source->m_iNode];
    transform(source, transformOutput, matrix);
    OursModelNormal *normal = (OursModelNormal *)g_TransformedLightDirs[0] + (uint32)source->m_iNode;
    int light = source->m_Normal[0] * normal->x +
                  source->m_Normal[1] * normal->y +
                  source->m_Normal[2] * normal->z;
    output->color = palette[(light + 0x20000) >> 14];
    output->SetTCoordsRaw(source->m_U, source->m_V);
    vertexCallback(source, output);
}

// B2 0x10e70. Interpolates the deforming vertices, builds a 16-step colour ramp (ambient plus the directional light),
// transforms the vertices of the current level of detail and records where each went in g_PseudoIndices; the vertices
// that lower levels of detail replace point at their replacements. Only 16 of the 32 palette entries are used.
void r_SetupVertexLists(OursModelBeginCallback begin, OursModelTransformCallback transform,
                        OursModelVertexCallback vertexCallback)
{
    model_InterpolateDVertices(g_pModel,
        g_pTracker->m_pPrevAnim, g_pTracker->m_pCurAnim,
        g_pTracker->m_iPrevFrame, g_pTracker->m_iCurFrame,
        g_pTracker->m_Percent);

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

    // The second loop keeps separate output cursors for the transform and the colour, as Shogo does.
    TLVertex *transformOutput = (TLVertex *)g_TransformedVerts + (g_LodNum + g_pModel->m_nBaseVerts - 1 - start);
    out = transformOutput;
    source = end + g_LodNum - 1;
#ifdef RENDERER_SOFT
    // The soft.ren code forms this cursor in the other order.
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
// SDK build (0x10d60, 0x12760, 0x12e60, 0x13440): the same work as r_SetupVertexLists above, with the UV, lighting and
// transform steps as template policies (OURS names). The environment UVs use two rows of the node matrix.

struct OursPlainUV
{
    void Apply(ModelVert_t *, TLVertex *) {}
};

struct OursEnvUV
{
    void Apply(ModelVert_t *source, TLVertex *output)
    {
        DMatrix *m = &((DMatrix *)g_NormalTransforms)[source->m_iNode];
        float u = source->m_Normal[0] * m->m[0][0] + source->m_Normal[1] * m->m[0][1] + source->m_Normal[2] * m->m[0][2];
        float v = source->m_Normal[0] * m->m[1][0] + source->m_Normal[1] * m->m[1][1] + source->m_Normal[2] * m->m[1][2];
        output->SetTCoords(g_EnvUAdd + u * g_EnvVScale, g_EnvVAdd + v * g_EnvUScale);
    }
};

struct OursModelLighting
{
    void Apply(ModelVert_t *source, TLVertex *output, uint32 *palette)
    {
        OursModelNormal *normal = (OursModelNormal *)g_TransformedLightDirs[0] + (uint32)source->m_iNode;
        int light = source->m_Normal[0] * normal->x +
                      source->m_Normal[1] * normal->y +
                      source->m_Normal[2] * normal->z;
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
        tracker->m_iPrevFrame, tracker->m_iCurFrame, tracker->m_Percent);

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
        DMatrix *matrix = &g_pModel->m_pTransforms[source->m_iNode];
        transform->Apply(&source->m_Pos, out, matrix);
        lighting->Apply(source, out, palette);
        out->SetTCoordsRaw(source->m_U, source->m_V);
        uv->Apply(source, out);
        ++out;
    }
    out = (TLVertex *)g_TransformedVerts + (g_pModel->m_nBaseVerts - start);
    uint32 *mapEnd = pEnd + g_LodNum;
    for(pRemap = pEnd; pRemap < mapEnd; ++pRemap)
        *pRemap = (uint32)out++;

    // The second loop keeps separate output cursors for the transform and the colour, as Shogo does.
    TLVertex *transformOutput = (TLVertex *)g_TransformedVerts + (g_LodNum + g_pModel->m_nBaseVerts - 1 - start);
    out = transformOutput;
    source = end + g_LodNum - 1;
    pRemap = pEnd + g_LodNum - 1;
    for(; source >= end; --source)
    {
        if(*pRemap == (uint32)out)
        {
            DMatrix *matrix = &g_pModel->m_pTransforms[source->m_iNode];
            transform->Apply(&source->m_Pos, transformOutput, matrix);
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
    r_SetupVertexLists((OursModelBeginCallback)&TransformStartNormal,
                          &TransformNormal,
                          &TCalcNone);
#endif
}

static AnimTracker *ours_TrackerFromObject(DObject *object)
{
    return &((ModelInstance_t *)object)->m_AnimTracker;
}


// Grows the scratch buffers to the size of the current model (Shogo r_SizeAllLists). Returns 0 when an allocation
// fails; the size of the failing list is cleared (not for the light direction buffers).
static int r_SizeAllLists()
{
    uint32 i;

    if(g_pModel->m_nNodeDWords > g_VisibleNodesSize)
    {
        dfree(g_VisibleNodes);
        g_VisibleNodes = (uint8 *)dalloc(g_pModel->m_nNodeDWords * sizeof(uint32));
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
        g_TransformedVerts = dalloc(g_pModel->m_nVerts * sizeof(TLVertex));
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
        g_PseudoIndices = dalloc(g_pModel->m_nVerts * sizeof(TLVertex *));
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
        g_NormalTransforms = dalloc(g_pModel->m_nTransforms * sizeof(DMatrix));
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
        g_DirTransforms = dalloc(g_pModel->m_nTransforms * sizeof(DMatrix));
        g_FogTransforms = dalloc(g_pModel->m_nTransforms * sizeof(DMatrix));
        if(!g_DirTransforms || !g_FogTransforms)
        {
            g_DirTransformsSize = 0;
            return 0;
        }
        g_DirTransformsSize = g_pModel->m_nTransforms;
        for(i=0; i < 3; i++)
        {
            dfree(g_TransformedLightDirs[i]);
            g_TransformedLightDirs[i] = dalloc(g_pModel->m_nTransforms * sizeof(OursModelNormal));
            if(!g_TransformedLightDirs[i])
                return 0;
        }
    }
    return 1;
}

// Shogo r_TransformLightDirs: the model light direction into camera space, then into the space of every node as a
// vector of length 1024. Blood II has one light direction and one output list.
#if defined(D3D_SDK242) || defined(RENDERER_SOFT)
#ifdef RENDERER_SOFT
// soft.ren indexes the light and the output list with the same index, although there is one light.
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
    if(((ModelInstance_t *)g_pInstance)->m_HiddenNodes)
    {
        pHidden = ((ModelInstance_t *)g_pInstance)->m_HiddenNodes;
        while(*pHidden != 0xff)
        {
            g_VisibleNodes[*pHidden] = 0;
            ++pHidden;
        }
    }
}
#else
// Retail: the caller negates the direction first, so that this function is expanded inline.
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
// B2 0x11230. Draws one model: picks the level of detail from the camera distance, sets up the lighting, grows the
// scratch buffers, builds the object transform (with the handedness flipped), poses the nodes, turns the light
// direction into every node and passes the model to r_DoModelDrawing.
// Note: the local lightDir struct and the order of the statements are needed for the match.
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
    g_pTracker = &((ModelInstance_t *)object)->m_AnimTracker;
    g_pModel = g_pTracker->m_pModel;
#elif defined(D3D_SDK242)
    g_pTracker = ours_TrackerFromObject(object);
    g_pModel = ((ModelInstance_t *)object)->m_AnimTracker.m_pModel;
#else
    g_pTracker = ours_TrackerFromObject(object);
    g_pModel = ours_TrackerFromObject(object)->GetModel();
#endif
    g_pInstance = object;
#ifdef RENDERER_SOFT
    // 0xf7a7 clears this even when the object requests environment mapping.
    g_bEnvMap = 0;
#else
    if((g_CV_EnvMapAll || (object->m_Flags & FLAG_ENVIRONMENTMAP)) && g_CV_EnvMapEnable && g_pStruct->m_pEnvMapTexture)
        g_bEnvMap = 1;
    else
        g_bEnvMap = 0;
#endif

#ifndef D3D_SDK242
    if(!g_CV_DrawGuns && (object->m_Flags & FLAG_REALLYCLOSE))
        return;

#endif
    pPrevAnim = g_pTracker->m_pPrevAnim;
    pCurAnim = g_pTracker->m_pCurAnim;
    VEC_SUB(delta, g_pInstance->m_Pos, g_ViewParams.m_Pos);
    g_DistToModel = (float)sqrt(VEC_MAGSQR(delta));

    nearTier = g_pModel->m_LODStartDistance * g_CV_LodScale;
    farTier = g_pModel->m_LODMaxDistance * g_CV_LodScale;
    step = g_pModel->m_LODIncrement * g_CV_LodScale;

    if(g_CV_TintModels && (object->m_Flags & FLAG_MODELTINT) && object->m_ColorA == 0xff)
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

    if(g_ModelHookData.m_ObjectFlags & FLAG_REALLYCLOSE)
    {
        g_ClipMask |= 1;
        g_ViewParams.m_NearZ = 0.01f;
    }

    // The object transform, then the handedness change (negated third column).
#if !defined(D3D_SDK242) && !defined(RENDERER_SOFT)
    DVector *pLightDir = (DVector *)&lightDir;  // OURS vector view
#endif
    d3d_SetupTransformation(&g_pInstance->m_Pos, (float *)&g_pInstance->m_Rotation,
        &g_pInstance->m_Scale, &transform);
    transform.m[0][2] = -transform.m[0][2];
    transform.m[1][2] = -transform.m[1][2];
    transform.m[2][2] = -transform.m[2][2];
    transform.m[3][2] = -transform.m[3][2];

    if(g_bEnvMap)
        model_CreateTransforms2(g_pModel, pPrevAnim, pCurAnim, g_pTracker->m_iPrevFrame,
            g_pTracker->m_iCurFrame, g_pTracker->m_Percent, &transform,
            (DMatrix *)g_NormalTransforms);

    if(g_CV_CoolFog)
    {
        r_GetSpecularFromPoint((const float *)&g_pInstance->m_Pos, g_ModelSpecular);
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
            g_pTracker->m_iCurFrame, g_pTracker->m_Percent, &invViewTransform,
            (DMatrix *)g_DirTransforms);
        g_pDirTransforms = g_DirTransforms;
        MatMul(&finalTransform, &g_ViewParams.m_FullTransform, &transform);
    }
    model_CreateTransforms2(g_pModel, pPrevAnim, pCurAnim, g_pTracker->m_iPrevFrame,
        g_pTracker->m_iCurFrame, g_pTracker->m_Percent, &finalTransform,
        g_pModel->m_pTransforms);

#if defined(D3D_SDK242) || defined(RENDERER_SOFT)
    r_TransformLightDirs();
    r_SetupVisibleNodes();
#else
    lightDir.v[0] = -g_ModelDirectionalLights.x;
    lightDir.v[1] = -g_ModelDirectionalLights.y;
    lightDir.v[2] = -g_ModelDirectionalLights.z;
    r_TransformLightDirs(pLightDir);

    DWordClear(g_VisibleNodes, 0x01010101, g_pModel->m_nNodeDWords);
    if(((ModelInstance_t *)g_pInstance)->m_HiddenNodes)
    {
        pHidden = ((ModelInstance_t *)g_pInstance)->m_HiddenNodes;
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
            r_SetupVertexLists((OursModelBeginCallback)&TransformStartWarble, &TransformWarble,
                &TCalcEnvMap);
        else
            r_SetupVertexLists((OursModelBeginCallback)&TransformStartWarble, &TransformWarble,
                &TCalcNone);
    }
    else
    {
        if(g_bEnvMap)
            r_SetupVertexLists((OursModelBeginCallback)&TransformStartNormal, &TransformNormal,
                &TCalcEnvMap);
        else
            r_SetupVertexLists((OursModelBeginCallback)&TransformStartNormal, &TransformNormal,
                &TCalcNone);
    }
#endif

    r_DoModelDrawing(&transform);
#ifdef D3D_SDK242
    g_nModelTrisDrawn += ours_ModelTriangleAccumulator;
#endif
}

#define LTMAX(a, b)		((a) > (b) ? (a) : (b))

// The sphere clip test of r_GetSphereClipMask (d3d_particles.cpp), expanded inline here.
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

// B2 0x12580. Tests the model's bounding sphere against the frustum: the larger radius of its two animations times
// its largest scale. Sets the clip flags and returns 0 when the model is outside.
static int r_GetModelClipMask(ModelInstance_t *object, uint32 *clipMask)
{
    ModelAnim *previous = object->m_AnimTracker.m_pPrevAnim;
    ModelAnim *current = object->m_AnimTracker.m_pCurAnim;

    g_ModelBoundingRadius = LTMAX(previous->m_Radius, current->m_Radius) *
        LTMAX(object->m_Object.m_Scale.x, LTMAX(object->m_Object.m_Scale.y, object->m_Object.m_Scale.z));
    if (!ours_GetSphereClipFlags(&object->m_Object.m_Pos, g_ModelBoundingRadius,
        (object->m_Object.m_Flags & FLAG_REALLYCLOSE) ? g_ViewParams.m_ReallyCloseClipPlanes : g_ViewParams.m_ClipPlanes,
        clipMask))
        return 0;
    return 1;
}

// B2 0x12670.
void r_DrawModel(DObject *object)
{
    Counter counter(CSTART_NONE);
    uint32 elapsed;

    if (g_CV_DrawModels && r_GetModelClipMask((ModelInstance_t *)object, &g_ClipMask))
    {
        cnt_StartCounter(&counter);
        r_DrawModelObject(object);
        elapsed = cnt_EndCounter(&counter);
        *g_pSceneDesc->m_pTicks_RenderModels += elapsed;
    }
}

#ifdef D3D_SDK242
extern OursModelVector3 g_FogDir;
#include "r_object_queues.h"
#elif !defined(RENDERER_SOFT)
#include "d3d_model_shadow_helpers.cpp"
#include "d3d_model_module_lifecycle.cpp"
#endif

// Finds the plane that receives the shadow: the first surface within 3000 units below position (the direction is not used).
int r_SetupShadowPlane(DVector *position, DPlane *pPlane, DVector *unusedDirection)
{
    DVector end, hit;
    Node_t *root;
    if(g_DistToModel > 1500.0f)
        return 0;
    end.x=position->x;
    end.y=position->y-3000.0f;
    end.z=position->z;
    root=g_pWorldBsp->m_RootNode;
    return IntersectLine(root,position,&end,&hit,
        (OursModelPlaneHit *)pPlane,(OursNodeVisitCallback)0)!=0;
}

// Builds the matrix that projects along d onto the plane n.x = dist: (n.d) I - d n^T, translation d*dist.
// The point argument is not used.
void r_SetupShadowMatrix(DMatrix *out, DPlane *pPlane, DVector *unusedPoint, DVector *pDirection)
{
    float dot=pPlane->m_Normal.x*pDirection->x+pPlane->m_Normal.y*pDirection->y+pPlane->m_Normal.z*pDirection->z;
    out->m[0][0]=dot+-pPlane->m_Normal.x*pDirection->x;
    out->m[0][1]=-pPlane->m_Normal.y*pDirection->x;
    out->m[0][2]=-pPlane->m_Normal.z*pDirection->x;
    out->m[0][3]=pDirection->x*pPlane->m_Dist;
    out->m[1][0]=-pPlane->m_Normal.x*pDirection->y;
    out->m[1][1]=dot+-pPlane->m_Normal.y*pDirection->y;
    out->m[1][2]=-pPlane->m_Normal.z*pDirection->y;
    out->m[1][3]=pDirection->y*pPlane->m_Dist;
    out->m[2][0]=-pPlane->m_Normal.x*pDirection->z;
    out->m[2][1]=-pPlane->m_Normal.y*pDirection->z;
    out->m[2][2]=dot+-pPlane->m_Normal.z*pDirection->z;
    out->m[2][3]=pDirection->z*pPlane->m_Dist;
    out->m[3][0]=0.0f;
    out->m[3][1]=0.0f;
    out->m[3][2]=0.0f;
    out->m[3][3]=dot;
}

// Resets the shadow light directions and the two model queues before a frame.

void r_ModelPreFrame()
{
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
        // Only the amplitude term is clamped; the console value itself stays the base.
        amplitude = (1.0f - (scale < 0.0f ? 0.0f : (scale > 1.0f ? 1.0f : scale))) * 0.5f;
        g_ModelWarbleTable[i] = amplitude * sine + (scale + amplitude);
    }
    for (i = 0; i < 32; ++i)
        g_ModelWarbleTableDiff[i] = g_ModelWarbleTable[(i + 1) & 31] - g_ModelWarbleTable[i];
}

// B2 0x12b10. Frees the model scratch buffers.
void r_TermModelDraw()
{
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


// B2 0x12c10. Module init of models, registered in g_ObjectHandlers[1].
#ifndef RENDERER_SOFT
extern uint32 g_DrawIndexedIndicesSize;      // B2 +0x52398, model-mesh TU
#endif
void r_InitModelDraw()
{
    int i;
    for (i = 0; i < 3; ++i)
        g_TransformedLightDirs[i] = 0;

    r_SetupWarbleTable();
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

    dl_TieOff(&g_SolidModels);
    g_ModelWarbleBetween = 0.0f;
    g_ModelWarbleOffset = 0.0f;
    dl_TieOff(&g_TranslucentModels);
}

