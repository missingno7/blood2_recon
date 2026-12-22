// Model shadows (B2 0x28440) and the render states of the model passes (0x29190). Names are those of Shogo glx.ren
// and Mac. Both are in one unit so that r_DrawModelShadows keeps its register entry. r_DoModelDrawing is in
// drawmodel.cpp in the Shogo Mac build (assertion file name).
#include <stddef.h>
#include "ours_lt1_view_params.h"
#include "r_slots.h"
#include "d3d_texture_types.h"
#include "d3d_device.h"
#include "r_console_vars.h"
#include "r_model.h"
#include "d3d_clip_state.h"
#include "d3d_texture.h"
#include "r_frame.h"
#include "matrix_ops.h"
#include "3d_ops.h"

struct Model;
struct ModelAnim;
struct AnimTracker;
class DObject;
typedef char OursAssert_AuxViewParamsSize[(sizeof(ViewParams_t) == 0x3cc) ? 1 : -1];

extern float g_DistToModel;                   // B2 +0x1005240c
extern float g_ModelBoundingRadius;                // B2 +0x10052404
// Console variables (table entries 82 and 83; defaults 100 and 1).
extern int g_CV_ShadowLodOffset; // Common convar provider owns native linked storage.
extern int g_CV_MaxModelShadows; // Common convar provider owns native linked storage.

// In d3d_model_core.cpp and d3d_model_pose.cpp.
extern void model_CreateTransforms2(Model *pModel, ModelAnim *animA,
                                ModelAnim *animB, uint32 frameA,
                                uint32 frameB, float blend,
                                const DMatrix *parent, DMatrix *outputMatrices);
extern int r_SetupShadowPlane(DVector *position, DPlane *pPlane, DVector *pDirection);
extern void r_SetupShadowMatrix(DMatrix *pMat, DPlane *pPlane, DVector *pPoint, DVector *pDirection);
extern void r_SetupShadowVertexLists(void);
extern void r_DrawModelTrisSolidUnclipped(uint32 alphaDiffuse);
extern void r_DrawModelTrisSolidClipped(uint32 alphaDiffuse);

// OURS: MatMul of matrix_ops.h with the operands of m[3][2]*m[2][3] swapped, which the retail code requires.
	static inline void ours_AuxMatMul(DMatrix *pDest, DMatrix *pMat1, DMatrix *pMat2)
	{
		pDest->m[0][0] = pMat1->m[0][0]*pMat2->m[0][0] + pMat1->m[0][1]*pMat2->m[1][0] + pMat1->m[0][2]*pMat2->m[2][0] + pMat1->m[0][3]*pMat2->m[3][0];
		pDest->m[1][0] = pMat1->m[1][0]*pMat2->m[0][0] + pMat1->m[1][1]*pMat2->m[1][0] + pMat1->m[1][2]*pMat2->m[2][0] + pMat1->m[1][3]*pMat2->m[3][0];
		pDest->m[2][0] = pMat1->m[2][0]*pMat2->m[0][0] + pMat1->m[2][1]*pMat2->m[1][0] + pMat1->m[2][2]*pMat2->m[2][0] + pMat1->m[2][3]*pMat2->m[3][0];
		pDest->m[3][0] = pMat1->m[3][0]*pMat2->m[0][0] + pMat1->m[3][1]*pMat2->m[1][0] + pMat1->m[3][2]*pMat2->m[2][0] + pMat1->m[3][3]*pMat2->m[3][0];

		pDest->m[0][1] = pMat1->m[0][0]*pMat2->m[0][1] + pMat1->m[0][1]*pMat2->m[1][1] + pMat1->m[0][2]*pMat2->m[2][1] + pMat1->m[0][3]*pMat2->m[3][1];
		pDest->m[1][1] = pMat1->m[1][0]*pMat2->m[0][1] + pMat1->m[1][1]*pMat2->m[1][1] + pMat1->m[1][2]*pMat2->m[2][1] + pMat1->m[1][3]*pMat2->m[3][1];
		pDest->m[2][1] = pMat1->m[2][0]*pMat2->m[0][1] + pMat1->m[2][1]*pMat2->m[1][1] + pMat1->m[2][2]*pMat2->m[2][1] + pMat1->m[2][3]*pMat2->m[3][1];
		pDest->m[3][1] = pMat1->m[3][0]*pMat2->m[0][1] + pMat1->m[3][1]*pMat2->m[1][1] + pMat1->m[3][2]*pMat2->m[2][1] + pMat1->m[3][3]*pMat2->m[3][1];

		pDest->m[0][2] = pMat1->m[0][0]*pMat2->m[0][2] + pMat1->m[0][1]*pMat2->m[1][2] + pMat1->m[0][2]*pMat2->m[2][2] + pMat1->m[0][3]*pMat2->m[3][2];
		pDest->m[1][2] = pMat1->m[1][0]*pMat2->m[0][2] + pMat1->m[1][1]*pMat2->m[1][2] + pMat1->m[1][2]*pMat2->m[2][2] + pMat1->m[1][3]*pMat2->m[3][2];
		pDest->m[2][2] = pMat1->m[2][0]*pMat2->m[0][2] + pMat1->m[2][1]*pMat2->m[1][2] + pMat1->m[2][2]*pMat2->m[2][2] + pMat1->m[2][3]*pMat2->m[3][2];
		pDest->m[3][2] = pMat1->m[3][0]*pMat2->m[0][2] + pMat1->m[3][1]*pMat2->m[1][2] + pMat1->m[3][2]*pMat2->m[2][2] + pMat1->m[3][3]*pMat2->m[3][2];

		pDest->m[0][3] = pMat1->m[0][0]*pMat2->m[0][3] + pMat1->m[0][1]*pMat2->m[1][3] + pMat1->m[0][2]*pMat2->m[2][3] + pMat1->m[0][3]*pMat2->m[3][3];
		pDest->m[1][3] = pMat1->m[1][0]*pMat2->m[0][3] + pMat1->m[1][1]*pMat2->m[1][3] + pMat1->m[1][2]*pMat2->m[2][3] + pMat1->m[1][3]*pMat2->m[3][3];
		pDest->m[2][3] = pMat1->m[2][0]*pMat2->m[0][3] + pMat1->m[2][1]*pMat2->m[1][3] + pMat1->m[2][2]*pMat2->m[2][3] + pMat1->m[2][3]*pMat2->m[3][3];
		pDest->m[3][3] = pMat1->m[3][0]*pMat2->m[0][3] + pMat1->m[3][1]*pMat2->m[1][3] + pMat2->m[2][3]*pMat1->m[3][2] + pMat1->m[3][3]*pMat2->m[3][3];
	}


// Shogo Mac r_GetSphereClipMask: sets the planes the sphere crosses; returns 0 when it is outside one.
static inline int r_GetSphereClipMask(DVector *center, float radius,
                                     DPlane *planes, uint32 *clipMask)
{
    *clipMask = 0x3f;
    for (int plane = 0; plane < 6; ++planes, ++plane)
    {
        float distance = planes->m_Normal.x * center->x
                       + planes->m_Normal.y * center->y
                       + planes->m_Normal.z * center->z - planes->m_Dist;
        if (distance < -radius) return 0;
        if (distance > radius) *clipMask &= ~(1u << plane);
    }
    return 1;
}

// B2 0x28440. Casts the shadows of the current model onto the surfaces below it.
void r_DrawModelShadows(DMatrix *objectTransform)
{
    // The order of these locals is that of the frame of the original (SDK and retail differ).
#ifdef D3D_SDK242
    DVector pointVectorsStorage[8];
    DVector projectedCenter;
    DPlane pointRecordsStorage[8];
#else
    DPlane pointRecordsStorage[8];
    DVector pointVectorsStorage[8];
    DVector projectedCenter;
#endif
    DMatrix planeMatrixStorage, viewPlaneStorage, parentStorage;
    float fade;
    uint32 savedClipMask;
    int acceptedCount;
    DWORD savedShadowPassShadeMode, savedShadowPassAlphaBlend, savedShadowPassSrcBlend, savedShadowPassDestBlend, savedShadowPassZWrite;
    int i;

    int shadowCount = DMIN(g_CV_MaxModelShadows, 3);

    if (shadowCount > 3) shadowCount = 3;
#ifdef D3D_SDK242
    // Shogo Mac and glx.ren clamp twice in the same way.
    if (shadowCount < 0) shadowCount = 0;
    if (!shadowCount || !g_bShadowCapable) return;
#else
    else if (shadowCount < 0) return;
    int shadowsEnabled = g_bShadowCapable;
    if (!shadowCount || !shadowsEnabled) return;
#endif

    // The shadow fades out with distance (at most 110 of 255, none from 1000 units). The last test cannot be true
    // after the cap; the code has it.
    {
        float clampedDistance = DMIN(g_DistToModel, 1000.0f);
        float opacity = (1000.0f - clampedDistance) * 0.001f * 255.0f;
        fade = opacity < 110.0f ? opacity : 110.0f;
        if (fade >= 254.4)
            return;
    }

    // Find the planes that receive a shadow (those facing up enough) and project each light direction.
    acceptedCount = 0;
    for (i = 0; i < shadowCount; ++i)
    {
        DPlane *record = &pointRecordsStorage[acceptedCount];
        if (r_SetupShadowPlane(
                &g_pInstance->m_Pos, record,
                (DVector *)&g_ModelShadowLights[i * 3]) &&
            pointRecordsStorage[acceptedCount].m_Normal.y > 0.7f)
        {
            // The indices differ on purpose as in the binary: the light is i, the accepted slot acceptedCount. When a light was
            // skipped, pointVectorsStorage[i] is read before it was written.
            {
                pointVectorsStorage[acceptedCount].x = -g_ModelShadowLights[i * 3 + 0];
                pointVectorsStorage[acceptedCount].x = 200.0f * pointVectorsStorage[i].x;
                pointVectorsStorage[acceptedCount].y = -g_ModelShadowLights[i * 3 + 1];
                pointVectorsStorage[acceptedCount].y = 200.0f * pointVectorsStorage[i].y;
                pointVectorsStorage[acceptedCount].z = -g_ModelShadowLights[i * 3 + 2];
                pointVectorsStorage[acceptedCount].z = 200.0f * pointVectorsStorage[i].z;
                VEC_ADD(pointVectorsStorage[acceptedCount], pointVectorsStorage[i], g_pInstance->m_Pos);
            }
            ++acceptedCount;
        }
    }

    // Shadows use a lower level of detail.
    g_LodNum += g_CV_ShadowLodOffset;
    if (g_LodNum < 0)
        g_LodNum = 0;
    else
        g_LodNum = (g_LodNum > (int)g_pModel->m_nLODs ? (int)g_pModel->m_nLODs : g_LodNum);

    savedClipMask = g_ClipMask;
    g_ClipMask = 0x3f;

    // Shadows are drawn without texture.
    {
        uint32 stage = (uint32)g_NormalTextureStage;
        if (g_CurTex[stage])
        {
            g_pD3DDevice->SetTexture(0, 0);
            g_CurTex[g_NormalTextureStage] = 0;
        }
    }

    if (g_CV_FogEnable)
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE, 0);
    g_pD3DDevice->GetRenderState(D3DRENDERSTATE_SHADEMODE, &savedShadowPassShadeMode);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_SHADEMODE, D3DSHADE_FLAT);
    g_pD3DDevice->GetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, &savedShadowPassAlphaBlend);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
    g_pD3DDevice->GetRenderState(D3DRENDERSTATE_SRCBLEND, &savedShadowPassSrcBlend);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    g_pD3DDevice->GetRenderState(D3DRENDERSTATE_DESTBLEND, &savedShadowPassDestBlend);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_pD3DDevice->GetRenderState(D3DRENDERSTATE_ZWRITEENABLE, &savedShadowPassZWrite);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 1);

    for (i = 0; i < acceptedCount; ++i)
    {
        DMatrix *planeMatrix = &planeMatrixStorage;
        DMatrix *viewPlane = &viewPlaneStorage;
        DMatrix *parent = &parentStorage;
        DPlane *pointRecords = &pointRecordsStorage[i];
        DVector *pointScratch = &pointVectorsStorage[i];
        DVector *shadowMatrixRow = (DVector *)&g_ModelShadowLights[i * 3];
        r_SetupShadowMatrix(planeMatrix, pointRecords,
                                         pointScratch, shadowMatrixRow);
        MatMul(viewPlane, &g_ViewParams.m_mView, planeMatrix);
#ifdef D3D_SDK242
        MatMul(parent, viewPlane, objectTransform);
#else
        ours_AuxMatMul(parent, viewPlane, objectTransform);
#endif
        AnimTracker *tracker = g_pTracker;
        model_CreateTransforms2(g_pModel, tracker->m_pPrevAnim,
                            tracker->m_pPrevAnim, tracker->m_iPrevFrame,
                            tracker->m_iCurFrame, tracker->m_Percent,
                            parent,
                            (DMatrix *)g_pModel->m_pTransforms);

        // The sphere test of the flattened model.
        {
            DVector *center = &projectedCenter;
            MatVMul_H(center, planeMatrix, &g_pInstance->m_Pos);
            if (!r_GetSphereClipMask(center, g_ModelBoundingRadius,
                    g_ViewParams.m_ClipPlanes, &g_ClipMask))
                continue;
        }

        r_SetupShadowVertexLists();
        {
            if (g_ClipMask != 0)
                r_DrawModelTrisSolidClipped(((uint32)(__int64)fade) << 24);
            else
                r_DrawModelTrisSolidUnclipped(((uint32)(__int64)fade) << 24);
        }
    }

    // Restore the states. g_LodNum is not restored.
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_SHADEMODE, savedShadowPassShadeMode);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, savedShadowPassAlphaBlend);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_SRCBLEND, savedShadowPassSrcBlend);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_DESTBLEND, savedShadowPassDestBlend);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, savedShadowPassZWrite);
    if (g_CV_FogEnable)
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE, 1);
    g_ClipMask = savedClipMask;
}

// ---- The model passes. ----
#include <stddef.h>
#include "r_slots.h"
#include "matrix_ops.h"
#include "3d_ops.h"
#include "dlink.h"

struct SharedTexture;



class DObject;
extern uint32 g_bEnvMap;                             // B2 +0x10052408; measured CoolFog selector
extern uint32 g_CV_ModelBoxes;                         // B2 +0x10052b74; direct boolean test
extern uint32 g_CV_ModelFullbrite;                          // B2 +0x1004e16c
extern uint32 g_CV_ShowFullbriteModels;                          // B2 +0x10052ba4
extern uint32 g_CV_TextureModels;                        // B2 +0x1004e158; nonzero test
uint32 g_OldModelFillMode;                              // B2 +0x100536d0; backend GetRenderState output


// In d3d_model_draw.cpp.
extern void r_DrawTheModelTris(int bDecal, int bEnvMap, int unused);
extern void r_DrawModelShadows(DMatrix *objectTransform);
extern void r_DrawModelBox(void);

// Shogo names r_DisableTexture and r_SetTexture.
static inline void r_DisableTexture()
{
    if (g_CurTex[g_NormalTextureStage])
    {
        g_pD3DDevice->SetTexture(0, 0);
        g_CurTex[g_NormalTextureStage] = 0;
    }
}

#ifndef D3D_SDK242
// OURS: the texture of the chain that was made for this stage.
static inline RTexture_t *ours_FindTextureStage(RTexture_t *texture, uint8 stage)
{
    do
    {
        if (texture->m_Stage == stage) return texture;
        texture = texture->m_pNext;
    } while (texture);
    return 0;
}
#endif

static inline int r_SetTexture(SharedTexture *shared, uint32 stage)
{
#ifndef D3D_SDK242
    RTexture_t *texture, *created;
    texture = shared->m_pRenderData;
    if (texture && (texture = ours_FindTextureStage(texture, (uint8)stage)))
    {
        if (g_CurTex[stage] == texture) return 1;
    }
    else
    {
        texture = shared->m_pRenderData;
        if (texture)
        {
            created = r_InternalSetTexture(shared, stage, 1);
            if (!created) return 0;
            created->m_pNext = texture->m_pNext;
            texture->m_pNext = created;
            texture = created;
        }
        else
        {
            texture = r_InternalSetTexture(shared, stage, 0);
            if (!texture) return 0;
        }
    }

    g_CurTex[texture->m_Stage] = texture;
    if (texture->m_FrameCode != g_CurFrameCode)
    {
        dl_Remove(&texture->m_Link);
        dl_Insert(g_Textures.m_pPrev, &texture->m_Link);
        g_pStruct->m_SceneMemory[0] += texture->m_MemoryUse;
        texture->m_FrameCode = g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(texture->m_Stage, texture->m_pD3DTexture);
    float *uvScale = g_TMul[texture->m_Stage];
    float uScale = texture->m_UScale, vScale = texture->m_VScale;
    uvScale[0] = uScale;
    uvScale[1] = vScale;
    ++g_nTextureChanges;
#else
    // The SDK has one normal stage.
    RTextureNode *node;
    RTexture_t *texture;
    uint32 normalStage;
    if (shared->m_pRenderData)
    {
        node = shared->m_pRenderData;
        normalStage = g_NormalTextureStage;
        texture = &node->m_Tex;
        if (g_CurTex[normalStage] == texture) return 1;
    }
    else
    {
        if (!r_InternalSetTexture(shared)) return 0;
        node = shared->m_pRenderData;
        normalStage = g_NormalTextureStage;
        texture = &node->m_Tex;
    }
    g_CurTex[normalStage] = texture;
    if (node->m_Tex.m_FrameCode != g_CurFrameCode)
    {
        dl_Remove(&node->m_Link);
        dl_Insert(g_Textures.m_pPrev, &node->m_Link);
        g_pStruct->m_SceneMemory[0] += node->m_Tex.m_MemoryUse;
        node->m_Tex.m_FrameCode = g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(normalStage, node->m_Tex.m_pD3DTexture);
    g_NormalTextureUScale = node->m_Tex.m_UScale;
    g_NormalTextureVScale = node->m_Tex.m_VScale;
    ++g_nTextureChanges;
#endif
    return 1;
}

// Shogo Mac r_IsAlphaBlendEnabled (B2 0x29b50).
static uint32 r_IsAlphaBlendEnabled()
{
    uint32 value;
    g_pD3DDevice->GetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, &value);
    return value;
}

// Shogo names: bind the model skin and fill mode; tell whether a fullbright pass is needed.
static inline void r_SetModelTextureInfo(float modelDistance, int *fullbritePass)
{
    SharedTexture *shared = ((ModelInstance_t *)g_pInstance)->m_pSkin;
    if (shared && g_CV_TextureModels && (g_ModelHookData.m_Flags & MHF_USETEXTURE))
    {
        if (!r_SetTexture(((ModelInstance_t *)g_pInstance)->m_pSkin, g_NormalTextureStage)) r_DisableTexture();
    }
    else
        r_DisableTexture();

    g_pD3DDevice->GetRenderState(D3DRENDERSTATE_FILLMODE, &g_OldModelFillMode);
    if (g_ModelHookData.m_ObjectFlags & 0x10)
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FILLMODE, D3DFILL_WIREFRAME);

    uint32 alphaBlend = r_IsAlphaBlendEnabled();
    int fullbrite = 0;
    if (g_bZBufferHSR && g_CV_ModelFullbrite &&
        g_CurTex[g_NormalTextureStage] &&
        ((RTextureNode *)g_CurTex[g_NormalTextureStage]->m_pData)->m_bFullbrite &&
        !alphaBlend)
    {
        fullbrite = 1;
        if (g_CV_ShowFullbriteModels)
        {
            fullbrite = 0;
            r_DisableTexture();
        }
    }
    *fullbritePass = fullbrite;
}

static inline void r_UnsetModelTextureInfo()
{
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FILLMODE, g_OldModelFillMode);
}

// B2 0x29190, Shogo r_DoModelDrawing: draws the model's triangles with its textures, then the shadows and the debug
// box, according to the hook's flags.
void r_DoModelDrawing(DMatrix *objectTransform)
{
    int fullbritePass;
    DWORD savedAlphaBlend;
    if (g_CV_EnvMapAll && g_pStruct->m_pEnvMapTexture)
    {
        r_SetTexture(g_pStruct->m_pEnvMapTexture, g_NormalTextureStage);
        r_DrawTheModelTris(0, 1, 0); // r_DrawTheModelTris(int,int,int).
    }
    else if (g_bEnvMap) // sibling g_bEnvMap.
    {
        r_SetTexture(g_pStruct->m_pEnvMapTexture, g_NormalTextureStage);
        r_DrawTheModelTris(0, 1, 0);
        g_pD3DDevice->GetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, &savedAlphaBlend);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
        r_SetModelTextureInfo(g_DistToModel, &fullbritePass);
        r_DrawTheModelTris(0, 0, g_CV_CoolFog);
        r_UnsetModelTextureInfo();
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, savedAlphaBlend);
    }
    else
    {
        r_SetModelTextureInfo(g_DistToModel, &fullbritePass);
        r_DrawTheModelTris(fullbritePass, 0, g_CV_CoolFog);
        r_UnsetModelTextureInfo();
    }
    DWORD drawShadows = (g_ModelHookData.m_ObjectFlags & 2) != 0;
    if (drawShadows) r_DrawModelShadows(objectTransform);
    if (g_CV_ModelBoxes) r_DrawModelBox();
    if (g_ModelHookData.m_ObjectFlags & 0x40) g_ViewParams.m_NearZ = 7.0f;
}
