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
extern uint32 ours_ModelFeatureMode;                             // B2 +0x10052408; model-core TU spelling
extern uint32 ours_ModelContextPresent;                          // B2 +0x10052c38; model-core TU spelling
extern uint32 ours_ModelAlphaOrLightmapMode;                     // B2 +0x10052bec; model-core TU spelling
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
extern OursSDKTextureNode *d3d_LoadTexture(SharedTexture *shared);
extern float g_LightmapUVScale[2];
#endif

// B2 call-linked geometry dependency. Native 29190 calls RVA 0x05250 with three stack arguments
// (observed tuples: (hintVALUE,0,value52bec), (0,1,0), or (0,0,value52bec)).
extern void ours_ModelMeshSubmit_05250(uint32 hintValue, uint32 fallbackMode, uint32 unknownArg2);
// Optional B2 helper calls, retained as ordinary-source seams. The source-level calling details
// for RVA 0x28444 are not yet resolved (native caller preloads its matrix pointer into EAX).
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
    if (!node) node = d3d_LoadTexture(shared);
    return node ? &node->texture : 0;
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
    uint32 value = 0;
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
    if (ours_ModelContextPresent && environmentTexture)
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
        ours_ModelMeshSubmit_05250(0, 0, ours_ModelAlphaOrLightmapMode); // native call at 0x2996c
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
        ours_ModelMeshSubmit_05250(drawHint, 0, ours_ModelAlphaOrLightmapMode); // native call at 0x2949e; EAX loads [EBP]
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)8, ours_ModelSavedState8_536d0);
    }

    if (ours_ModelClipScale & 2) ours_ModelAuxiliary_28444(renderParams);
    if (ours_ModelDebugBoxes52b74) ours_DrawDebugModelBounds_269b0();
    if (ours_ModelClipScale & 0x40) g_NearZ = 7.0f;
}
