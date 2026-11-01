// BINARY_DECOMPILED + SIBLING_SYMBOL_GUIDED: model shadow auxiliary pass.
// Shogo glx.ren: r_DrawModelShadows(DMatrix*), 0x1d208; Shogo Mac retail:
// r_DrawModelShadows(DMatrix*), 0x14c6dc. Existing OURS linkage labels are retained.
// Blood II retail callable extent: stub 0x28440 + register body 0x28444,
// aligned size 3408 bytes. This source remains UNPROVEN: one branch byte differs.
// OURS source packaging: merge the measured genuine backend caller into this
// ordinary TU to recover ICL -Qip's native stack stub / EAX register entry.
// The complete original model TU and its exact source spelling remain unknown.
#include <stddef.h>
#include "r_slots.h"
#include "matrix_ops.h"
#include "renderer_jupiter/3d_ops.h"

struct OursModelData;
struct OursModelAnim;
struct OursAnimTracker;
struct LTObject;
struct RTexture;
struct OursClipPlane { float normal[3]; float distance; };
struct ViewParams
{
    uint8 unknown000[0x9c];
    DMatrix m_mInvView;
    DMatrix m_mProjection;
    DMatrix m_mView;
    DMatrix m_DeviceTimesProjection;
    uint8 unknown19c[0x40];
    DMatrix m_FullTransform;
    uint8 unknown21c[0xb4];
    OursClipPlane m_ClipPlanes[6];
    OursClipPlane m_ReallyCloseClipPlanes[6];
    uint8 unknown390[0x24];
    DVector m_Pos;
};
typedef char OursAssert_AuxViewParamsSize[(sizeof(ViewParams) == 0x3c0) ? 1 : -1];
extern ViewParams g_ViewParams;

// Existing core/backend symbols: same global identities, no candidate providers.
extern OursModelData *ours_ModelCurrentData;       // B2 +0x1005241c
extern OursAnimTracker *ours_ModelCurrentTracker; // B2 +0x10052414
extern LTObject *ours_ModelCurrentObject;           // B2 +0x10052418
extern uint32 ours_ModelFrame;                     // B2 +0x10052410
extern float ours_ModelDistance;                   // B2 +0x1005240c
extern float ours_ModelBoundRadius;                // B2 +0x10052404
// SIBLING_SYMBOL_GUIDED: g_ModelShadowLights[3] (DVector) in Shogo glx.ren.
// Retain the existing provider's float[9] linkage and the measured Blood II
// initializer storage at 0x523a8..0x523c8; the cross-version identity is inferred.
extern float ours_ModelShadowMatrix3x3_523a8[9];
extern uint32 g_ClipMask;                           // B2 +0x10052554
extern int g_CV_FogEnable;                          // B2 +0x10052bd8
extern LPDIRECT3DDEVICE3 g_pD3DDevice;             // B2 +0x10053238
extern int g_bShadows;                              // canonical d3d_init global, B2 +0x10053210
// The RConVar table links these integer globals directly. Defaults are backed
// by entries 82/83 at table RVA 0x4e194 (float defaults round to 100 and 1).
extern int g_CV_ShadowLodOffset; // Common convar provider owns native linked storage.
extern int g_CV_MaxModelShadows; // Common convar provider owns native linked storage.
extern int g_NormalTextureStage;                    // canonical renderer texture-stage global, B2 +0x1005307c
extern RTexture *g_pBoundTextures[2];               // canonical partial RTexture cache, B2 +0x10053560

// Existing provider identities are retained. Sibling symbols identify:
// 0x126d0: r_SetupShadowPlane(DVector*,DPlane*,DVector*);
// 0x12740: r_SetupShadowMatrix(DMatrix*,DPlane*,DVector*,DVector*);
// 0x11210: r_SetupShadowVertexLists(). Blood II signatures remain measured views.
// 0x3e710 has the canonical eight-argument model-pose blend shape.
extern void ours_BlendModelPose(void *modelArgument, OursModelAnim *animA,
                                OursModelAnim *animB, uint32 frameA,
                                uint32 frameB, float blend,
                                const DMatrix *parent, DMatrix *outputMatrices);
extern int ours_ModelShadowProbe_126d0(void *objectPosition, void *pointRecord,
                                       void *shadowMatrixRow);
extern void ours_ModelShadowBuildPlane_12740(void *outMatrix,
                                             void *pointRecords,
                                             void *pointScratch,
                                             void *shadowMatrixRow);
extern void ours_ModelShadowFinalize_11210(void);
extern void ours_ModelShadowNoClip_08990(uint32 alphaDiffuse);
extern void ours_ModelShadowGeometry_06d10(uint32 alphaDiffuse);

// Minimal measured tracker view for offsets read at 0x28e2b..0x28e5b.
struct OursShadowTrackerView
{
    uint8 unknown00[0x20];
    OursModelAnim *anim20;
    uint8 unknown24[8];
    uint32 frame2c;
    uint8 unknown30[0x0c];
    uint32 frame3c;
    float blend40;
};
typedef char OursAssert_AuxTrackerSize[(sizeof(OursShadowTrackerView) == 0x44) ? 1 : -1];

// OURS: private ordinary-source representation of the second MatMul expansion.
// Derived from released recon/libs/appheaders/matrix_ops.h. Only the written
// operand order of m[3][2]*m[2][3] is reversed; the addition tree is unchanged.
// This preserves the measured native load order without changing a shared header.
// Original helper spelling / boundary is unknown; no helper body is transplanted.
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


// SIBLING_SYMBOL_GUIDED: Shogo Mac r_GetSphereClipMask(DVector*,float,DPlane*,uint32*).
// BINARY_DECOMPILED: helper body spelling inferred from retail inline expansion.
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

// B2 entry 0x28444. The DMatrix type is a measured logical view of the pointer
// passed in EAX; no additional fields are attached to it.
void ours_ModelAuxiliary_28444(void *renderParams)
{
    DMatrix *objectTransform = (DMatrix *)renderParams;
    int shadowCount = DMIN(g_CV_MaxModelShadows, 3);
    // SIBLING_GUIDED: Shogo Mac retail constructs eight DVector and eight DPlane
    // elements at 0x14c720..0x14c7a4. Blood II's measured packet spans agree:
    // planes 0x20..0xa0, points 0xa0..0x100. Local names remain OURS.
    DPlane pointRecordsStorage[8];
    DVector pointVectorsStorage[8];
    DVector projectedCenter;
    DMatrix planeMatrixStorage, viewPlaneStorage, parentStorage;
    float fade;
    uint32 savedClipMask;
    int acceptedCount;
    DWORD savedState0, savedState1, savedState2, savedState3, savedState4;
    int i;

    // Native early exits: MaxModelShadows<=0 or the canonical g_bShadows gate off.
    if (g_CV_MaxModelShadows > 3) shadowCount = 3;
    else if (shadowCount < 0) return;
    int shadowsEnabled = g_bShadows;
    if (!shadowCount || !shadowsEnabled) return;

    // Fade expression measured at 0x2848d..0x284ee. Native stores the x87
    // result as a qword, caps that value at 110, then performs the later double
    // comparison against 254.4. Keep the signed raw-float threshold test.
    {
        float clampedDistance = DMIN(ours_ModelDistance, 1000.0f);
        float opacity = (1000.0f - clampedDistance) * 0.001f * 255.0f;
        fade = opacity < 110.0f ? opacity : 110.0f;
        // Native retains this compare after the 110 cap. It is normally false
        // for finite values, but remains part of the observed control flow.
        if (fade >= 254.4)
            return;
    }

    // The first pass samples one 16-byte record per candidate shadow. The
    // third helper argument is the candidate row of the separately initialized
    // 0x523a8 3x3 block. Record +4 is compared to 0.7f;
    // accepted records are compacted.
    acceptedCount = 0;
    for (i = 0; i < shadowCount; ++i)
    {
        DPlane *record = &pointRecordsStorage[acceptedCount];
        if (ours_ModelShadowProbe_126d0(
                (uint8 *)ours_ModelCurrentObject + 0x38, record,
                &ours_ModelShadowMatrix3x3_523a8[i * 3]) &&
            pointRecordsStorage[acceptedCount].m_Normal.y > 0.7f)
        {
            // Native copies and transforms the control triple into a compact
            // local point vector. The two indices are intentionally distinct:
            // EBX follows the candidate control index, while ESI follows the
            // accepted-record index. When a candidate is skipped, later reads
            // at candidateVector retain the native uninitialized stack state.
            {
                pointVectorsStorage[acceptedCount].x = -ours_ModelShadowMatrix3x3_523a8[i * 3 + 0];
                pointVectorsStorage[acceptedCount].x = 200.0f * pointVectorsStorage[i].x;
                pointVectorsStorage[acceptedCount].y = -ours_ModelShadowMatrix3x3_523a8[i * 3 + 1];
                pointVectorsStorage[acceptedCount].y = 200.0f * pointVectorsStorage[i].y;
                pointVectorsStorage[acceptedCount].z = -ours_ModelShadowMatrix3x3_523a8[i * 3 + 2];
                pointVectorsStorage[acceptedCount].z = 200.0f * pointVectorsStorage[i].z;
                VEC_ADD(pointVectorsStorage[acceptedCount], pointVectorsStorage[i], *(DVector *)((uint8 *)ours_ModelCurrentObject + 0x38));
            }
            ++acceptedCount;
        }
    }

    // OURS signed scalar view: native uses signed LOD comparisons. Keep the
    // canonical uint32 provider identity while preserving its exact storage.
    int &shadowLod = *(int *)&ours_ModelFrame;
    // Native advances the model frame once, then clamps it to [0, model+0xb0].
    shadowLod += g_CV_ShadowLodOffset;
    if (shadowLod < 0)
        shadowLod = 0;
    else
        shadowLod = (shadowLod > *(int *)((uint8 *)ours_ModelCurrentData + 0xb0) ? *(int *)((uint8 *)ours_ModelCurrentData + 0xb0) : shadowLod);

    savedClipMask = g_ClipMask;
    g_ClipMask = 0x3f;

    // Native conditionally unbinds the current model texture stage before the
    // shadow state setup, then clears the canonical per-stage cache slot.
    {
        uint32 stage = (uint32)g_NormalTextureStage;
        if (g_pBoundTextures[stage])
        {
            g_pD3DDevice->SetTexture(0, 0);
            g_pBoundTextures[g_NormalTextureStage] = 0;
        }
    }

    if (g_CV_FogEnable)
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1c, 0);
    g_pD3DDevice->GetRenderState((D3DRENDERSTATETYPE)9, &savedState0);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)9, 1);
    g_pD3DDevice->GetRenderState((D3DRENDERSTATETYPE)0x1b, &savedState1);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b, 1);
    g_pD3DDevice->GetRenderState((D3DRENDERSTATETYPE)0x13, &savedState2);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x13, 5);
    g_pD3DDevice->GetRenderState((D3DRENDERSTATETYPE)0x14, &savedState3);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x14, 6);
    g_pD3DDevice->GetRenderState((D3DRENDERSTATETYPE)0x0e, &savedState4);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x0e, 1);

    // Each accepted shadow uses a compacted record, its matching 12-byte local
    // point vector, and the corresponding row of the measured 3x3 matrix. Native advances
    // those pointer bases by 0x10, 0x0c, and 0x0c respectively at 0x2904b..87.
    for (i = 0; i < acceptedCount; ++i)
    {
        DMatrix *planeMatrix = &planeMatrixStorage;
        DMatrix *viewPlane = &viewPlaneStorage;
        DMatrix *parent = &parentStorage;
        uint8 *pointRecords = (uint8 *)&pointRecordsStorage[i];
        uint8 *pointScratch = (uint8 *)&pointVectorsStorage[i];
        void *shadowMatrixRow = &ours_ModelShadowMatrix3x3_523a8[i * 3];
        ours_ModelShadowBuildPlane_12740(planeMatrix, pointRecords,
                                         pointScratch, shadowMatrixRow);
        MatMul(viewPlane, &g_ViewParams.m_mView, planeMatrix);
        // The native block computes view * plane at 0x2889e..0x28bcd, then
        // (view * plane) * incoming object transform at 0x28bd0..0x28e28.
        // The private helper preserves the measured product load order and
        // the released header's complete four-term addition tree.
        ours_AuxMatMul(parent, viewPlane, objectTransform);
        OursShadowTrackerView *tracker =
            (OursShadowTrackerView *)ours_ModelCurrentTracker;
        ours_BlendModelPose(ours_ModelCurrentData, tracker->anim20,
                            tracker->anim20, tracker->frame2c,
                            tracker->frame3c, tracker->blend40,
                            parent,
                            *(DMatrix **)((uint8 *)ours_ModelCurrentData + 0xc8));

        // 0x28e68..0x28f0b computes the object-position center through the
        // helper-produced matrix with a homogeneous divide; 0x58e00 is 1.0f.
        // MatVMul_H and the sibling-named sphere helper reproduce the measured
        // full homogeneous transform and all six bounding-plane tests.
        {
            DVector *center = &projectedCenter;
            MatVMul_H(center, planeMatrix, (DVector *)((uint8 *)ours_ModelCurrentObject + 0x38));
            if (!r_GetSphereClipMask(center, ours_ModelBoundRadius,
                    (DPlane *)g_ViewParams.m_ClipPlanes, &g_ClipMask))
                continue;
        }

        ours_ModelShadowFinalize_11210();
        {
            if (g_ClipMask != 0)
                ours_ModelShadowGeometry_06d10(((uint32)(__int64)fade) << 24);
            else
                ours_ModelShadowNoClip_08990(((uint32)(__int64)fade) << 24);
        }
    }

    // Restore the five captured states, optional fog default, and original clip
    // mask in native order. Native does not restore ours_ModelFrame here.
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)9, savedState0);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b, savedState1);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x13, savedState2);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x14, savedState3);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x0e, savedState4);
    if (g_CV_FogEnable)
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1c, 1);
    g_ClipMask = savedClipMask;
}

// ---- Existing model backend; body unchanged apart from the shared TU. ----
// BINARY_DECOMPILED, written-unproven proposal for B2.1 d3d.ren RVA 0x29190 (0x9b1 bytes).
// This is the per-model texture/render-state orchestration. Geometry submission stays at the
// separately measured helper RVA 0x05250; this unit deliberately does not absorb its large body.
// Names marked OURS are descriptive labels only. Model-instance +0x128 is the renderer-cache
// SharedTexture pointer; the optional transform-view argument remains opaque/provisional.
#include <stddef.h>
#include "r_slots.h"
#include "matrix_ops.h"
#include "renderer_jupiter/3d_ops.h"
#include "dlink.h"

struct SharedTexture;

#ifndef D3D_SDK242
// Measured B2 RTexture record (0x3c bytes); field labels are OURS. This repeats the existing
// d3d_texture.cpp layout because its tag is translation-unit local there.
struct RTexture
{
    float uScale, vScale;             // +0x00/+0x04
    IDirect3DTexture2 *texture;       // +0x08
    IDirectDrawSurface4 *surface;      // +0x0c
    uint32 memory;                    // +0x10
    WORD frame;                       // +0x14
    void *data;                       // +0x18
    DLink link;                       // +0x1c
    WORD width, height;               // +0x28
    SharedTexture *shared;            // +0x2c
    uint8 fullbrite;                  // +0x30
    uint8 stage;                      // +0x31
    WORD paletted;                    // +0x32
    uint32 flags;                     // +0x34
    RTexture *next;                   // +0x38
};
struct SharedTexture
{
    uint32 unknown00;
    void *engineData;                 // +0x04
    RTexture *renderData;             // +0x08
};
#else
// SDK 24.2a uses a StructBank wrapper and embedded 0x1c texture view, not the B2 chain.
struct RTexture
{
    float uScale, vScale;
    IDirect3DTexture2 *texture;
    IDirectDrawSurface4 *surface;
    uint32 memory;
    WORD frame;
    void *data;
};
struct OursSDKTextureNode
{
    DLink link;
    WORD width, height;
    SharedTexture *shared;
    WORD fullbrite, paletted;
    RTexture texture;
};
struct SharedTexture
{
    uint32 unknown00;
    void *engineData;
    OursSDKTextureNode *renderData;
};
#endif

struct OursModelInstanceCacheView
{
    uint8 unknown00[0x128];
    SharedTexture *textureCache;      // object +0x128; exact semantic role remains provisional
};
typedef char OursAssert_ModelCacheOffset[
    (offsetof(OursModelInstanceCacheView, textureCache) == 0x128) ? 1 : -1];

struct LTObject;
extern LTObject *ours_ModelCurrentObject;                           // B2 +0x10052418; shared with model-core TU
extern uint32 ours_ModelFeatureMode;                             // B2 +0x10052408; measured CoolFog selector
extern int g_CV_EnvMapAll;                          // B2 +0x10052c38; measured CoolFog selector
extern int g_CV_CoolFog;                     // B2 +0x10052bec; measured CoolFog selector
extern uint32 ours_ModelClipScale;                               // B2 +0x1004e0c8; direct bit tests
extern float g_NearZ;                                            // existing renderer global at B2 +0x100525e4
extern uint32 ours_ModelDebugBoxes52b74;                         // B2 +0x10052b74; direct boolean test
extern uint32 ours_ModelStateGate53214;                          // B2 +0x10053214; meaning unresolved
extern uint32 ours_ModelStateGate4e16c;                          // B2 +0x1004e16c; meaning unresolved
extern uint32 ours_ModelStateGate52ba4;                          // B2 +0x10052ba4; meaning unresolved
extern uint32 ours_ModelTextureGate4e0c4;                        // B2 +0x1004e0c4; bit 0 test
extern uint32 ours_ModelTextureGate4e158;                        // B2 +0x1004e158; nonzero test
uint32 ours_ModelSavedState8_536d0;                              // B2 +0x100536d0; backend GetRenderState output
extern int g_NormalTextureStage;                                // existing texture-stage global
extern WORD g_CurFrameCode;
extern DLink g_Textures;
extern RTexture *g_pBoundTextures[2];                           // reuse existing B2 cache
#ifdef D3D_SDK242
extern float g_NormalTextureUScale, g_NormalTextureVScale; // SDK normal stage +0x4c/+0x48
#else
extern float g_TextureUVScale[2][2]; // B2 per-stage UV cache
#endif
extern int g_nTextureChanges;

#ifndef D3D_SDK242
extern RTexture *d3d_LoadTexture(SharedTexture *shared, uint32 stage, uint32 flags);
#else
// Existing texture-unit interface; OURS partial node field view remains unchanged.
struct RTextureNode;
extern RTextureNode *d3d_LoadTexture(SharedTexture *shared);
extern float g_LightmapUVScale[2];
#endif

// B2 call-linked geometry dependency. Native 29190 calls RVA 0x05250 with three stack arguments
// (observed tuples: (hintVALUE,0,value52bec), (0,1,0), or (0,0,value52bec)).
extern void ours_ModelMeshSubmit_05250(uint32 hintValue, uint32 fallbackMode, uint32 unknownArg2);
// BINARY_GUIDED: the genuine caller and shadow pass share this TU so -Qip
// supplies the native register entry; external callers retain the stack stub.
extern void ours_ModelAuxiliary_28444(void *opaqueTransform);
extern void ours_DrawDebugModelBounds_269b0(void);

static RTexture *ours_ModelTextureForStage(SharedTexture *shared, uint32 stage)
{
    RTexture *head;
    RTexture *texture;
#ifndef D3D_SDK242
    if (!shared) return 0;
    head = shared->renderData;
    texture = head;
    while (texture && texture->stage != (uint8)stage)
        texture = texture->next;
    if (!texture)
    {
        texture = d3d_LoadTexture(shared, stage, head != 0);
        if (!texture) return 0;
        if (head)
        {
            texture->next = head->next;
            head->next = texture;
        }
    }
    return texture;
#else
    OursSDKTextureNode *node;
    (void)stage;
    if (!shared) return 0;
    node = shared->renderData;
    if (!node)
    {
        if (!d3d_LoadTexture(shared)) return 0;
        node = shared->renderData;
    }
    return &node->texture;
#endif
}

// Mirrors the measured B2 bind/cache/frame-list sequence. Returns null on load failure; the
// caller selects the measured failure policy because env-map and model-texture paths differ.
static RTexture *ours_BindModelTexture(SharedTexture *shared, uint32 requestedStage,
                                       int clearOnFailure)
{
    RTexture *texture = ours_ModelTextureForStage(shared, requestedStage);
    uint32 stage = requestedStage;
    DLink *link;
    if (!texture)
    {
        if (clearOnFailure && g_pBoundTextures[stage])
        {
            g_pD3DDevice->SetTexture(stage, 0);
            g_pBoundTextures[stage] = 0;
        }
        return 0;
    }
#ifndef D3D_SDK242
    stage = texture->stage;
    link = &texture->link;
#else
    // SDK's renderData node owns the list link; its supported stage is the normal stage.
    link = &((OursSDKTextureNode *)((uint8 *)texture - offsetof(OursSDKTextureNode, texture)))->link;
#endif
    if (g_pBoundTextures[stage] == texture) return texture;
    g_pBoundTextures[stage] = texture;
    if (texture->frame != g_CurFrameCode)
    {
        dl_Remove(link);
        dl_Insert(g_Textures.m_pPrev, link);
        g_pStruct->m_Unknown40[0] += texture->memory;
        texture->frame = g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(stage, texture->texture);
#ifndef D3D_SDK242
    g_TextureUVScale[stage][0] = texture->uScale;
    g_TextureUVScale[stage][1] = texture->vScale;
#else
    if (stage == (uint32)g_NormalTextureStage)
    {
        g_NormalTextureUScale = texture->uScale;
        g_NormalTextureVScale = texture->vScale;
    }
    else
    {
        g_LightmapUVScale[0] = texture->uScale;
        g_LightmapUVScale[1] = texture->vScale;
    }
#endif
    ++g_nTextureChanges;
    return texture;
}

// B2 RVA 0x29b50: returns the raw GetRenderState(0x1b) output, not a boolean.
static uint32 ours_ReadModelState27()
{
    uint32 value;
    g_pD3DDevice->GetRenderState((D3DRENDERSTATETYPE)0x1b, &value);
    return value;
}

// BINARY_DECOMPILED, provisional orchestration. The repeated texture stages and state restores
// are represented as explicit actions; route/global meanings not established by direct access
// stay in raw offset-labeled externs above.
static uint32 ours_ModelPassHint(RTexture *bound, uint32 state27, int *clearStage)
{
    uint32 fullbrite = 0;
    *clearStage = 0;
    if (!ours_ModelStateGate53214 || !ours_ModelStateGate4e16c || !bound || state27)
        return 0;
#ifndef D3D_SDK242
    // Native B2 dereferences pData here after the bound-record check; pData is an invariant.
    fullbrite = *(uint8 *)((uint8 *)bound->data + 0x30);
#else
    // SDK comparator reads the fullbrite word at pData+0x14.
    fullbrite = *(WORD *)((uint8 *)bound->data + 0x14);
#endif
    if (!fullbrite) return 0;
    if (!ours_ModelStateGate52ba4) return 1;
    *clearStage = 1;
    return 0;
}

static void ours_ClearCurrentModelStage(uint32 stage)
{
    if (g_pBoundTextures[stage])
    {
        g_pD3DDevice->SetTexture(stage, 0);
        g_pBoundTextures[stage] = 0;
    }
}

static RTexture *ours_BindEligibleModelTexture(SharedTexture *shared, uint32 stage)
{
    if (shared && (ours_ModelTextureGate4e0c4 & 1) && ours_ModelTextureGate4e158)
        return ours_BindModelTexture(shared, stage, 1);
    ours_ClearCurrentModelStage(stage);
    return 0;
}

// BINARY_DECOMPILED, written-unproven orchestration. Each helper call below maps to a direct
// native call site; flags keep raw global spellings where semantic meaning is unresolved.
void ours_DrawModelMeshes(void *renderParams)
{
    uint32 stage = (uint32)g_NormalTextureStage;
    uint32 savedState27 = 0;
    uint32 drawHint = 0;
    int clearStage = 0;
    SharedTexture *modelTexture = ours_ModelCurrentObject
        ? ((OursModelInstanceCacheView *)ours_ModelCurrentObject)->textureCache : 0;
    SharedTexture *environmentTexture = g_pStruct->m_pEnvMapTexture;
    RTexture *bound;

    // Early env-map route: native condition is context-present && RenderStruct+0xdc != 0.
    if (g_CV_EnvMapAll && environmentTexture)
    {
        ours_BindModelTexture(environmentTexture, stage, 0);
        ours_ModelMeshSubmit_05250(0, 1, 0);                 // native call at 0x29af6
    }
    // Feature route: native condition is the model-feature global at 0x10052408 != 0.
    else if (ours_ModelFeatureMode)
    {
        ours_BindModelTexture(environmentTexture, stage, 0);
        ours_ModelMeshSubmit_05250(0, 1, 0);                 // native call at 0x29615
        g_pD3DDevice->GetRenderState((D3DRENDERSTATETYPE)0x1b, &savedState27);
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b, 1);
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x13, 5);
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x14, 6);
        bound = ours_BindEligibleModelTexture(modelTexture, stage);
        g_pD3DDevice->GetRenderState((D3DRENDERSTATETYPE)8, &ours_ModelSavedState8_536d0);
        if (ours_ModelClipScale & 0x10) g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)8, 2);
        ours_ModelPassHint(bound, ours_ReadModelState27(), &clearStage);
        if (clearStage) ours_ClearCurrentModelStage(stage);
        ours_ModelMeshSubmit_05250(0, 0, g_CV_CoolFog); // native call at 0x2996c
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)8, ours_ModelSavedState8_536d0);
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b, savedState27);
    }
    // Ordinary model route: native condition is feature global == 0 after the early env test.
    else
    {
        bound = ours_BindEligibleModelTexture(modelTexture, stage);
        g_pD3DDevice->GetRenderState((D3DRENDERSTATETYPE)8, &ours_ModelSavedState8_536d0);
        if (ours_ModelClipScale & 0x10) g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)8, 2);
        drawHint = ours_ModelPassHint(bound, ours_ReadModelState27(), &clearStage);
        if (clearStage) ours_ClearCurrentModelStage(stage);
        ours_ModelMeshSubmit_05250(drawHint, 0, g_CV_CoolFog); // native call at 0x2949e; EAX loads [EBP]
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)8, ours_ModelSavedState8_536d0);
    }

    if (ours_ModelClipScale & 2) ours_ModelAuxiliary_28444(renderParams);
    if (ours_ModelDebugBoxes52b74) ours_DrawDebugModelBounds_269b0();
    if (ours_ModelClipScale & 0x40) g_NearZ = 7.0f;
}
