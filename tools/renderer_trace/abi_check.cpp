// Layout checks on the declarations compiled by the renderer and engine.
#include "render_layout.h"
#include "r_model.h"
#include "r_shared_texture.h"
#include "r_world_model.h"
#include "world_bsp_lt1.h"

static_assert(sizeof(void *) == 4, "trace.ren uses the x86 renderer ABI");
static_assert(sizeof(RMode) == 0x1a4 && offsetof(RMode, m_InternalName) == 0xc9, "released RMode");
static_assert(offsetof(RMode, m_RenderDLL) == 1 && offsetof(RMode, m_Description) == 0x12d);
static_assert(sizeof(RenderStructInit_t) == 0x1a8 && offsetof(RenderStructInit_t, m_hWnd) == 0x1a4);
static_assert(sizeof(RenderStruct) == 0x110 && offsetof(RenderStruct, Init) == 0x50);
static_assert(offsetof(RenderStruct, m_UnknownD8) == 0xd8 && offsetof(RenderStruct, m_GlobalPans) == 0xe0);
static_assert(offsetof(RenderStruct, m_PaletteList) == 0x10c);
static_assert(sizeof(BlitRequest) == 0x14 && sizeof(PanningSkyInfo) == 0x14);
static_assert(sizeof(SceneDesc_t) == 0xf0 && offsetof(SceneDesc_t, m_hRenderContext) == 0x34);
static_assert(offsetof(SceneDesc_t, m_SkyDef) == 0x70 && offsetof(SceneDesc_t, m_pObjectList) == 0xe0);
static_assert(sizeof(SharedTexture) == 0x24 && offsetof(SharedTexture, m_pRenderData) == 0x08);
static_assert(offsetof(SharedTexture, m_pQueues) == 0x18);
static_assert(sizeof(ModelNode) == 0x38 && offsetof(ModelNode, m_Flags) == 0x2e);
static_assert(sizeof(ModelAnim) == 0x74 && offsetof(ModelAnim, m_RootNode) == 0x40);
static_assert(offsetof(ModelInstance_t, m_AnimTracker) == 0x12c);
static_assert(offsetof(WorldModelInstance_t, m_Transform) == 0x12c);
static_assert(sizeof(Leaf_t) == 0x30 && offsetof(Leaf_t, m_LeafLinks) == 0x14);
static_assert(sizeof(FastNode_t) == 0x18 && offsetof(FastNode_t, m_Objects) == 0);
static_assert(sizeof(WorldBsp_t) == 0x168 && offsetof(WorldBsp_t, m_FastNodes) == 0x18);
