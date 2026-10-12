# LT1 renderer port ABI (Blood II 2.1) -- consolidated reference

> **Superseded in part (2026-10-12).** The renderer closure (`docs/renderer_closure.md`, sections in
> `docs/renderer_closure/`, header `recon/renderer/include/lt1_port_abi.h`) corrects this table: RMode offsets
> (DBOOL = char), SceneDesc +0x18 = Lighting ticks and +0x6c = u16, SharedTexture = exactly 0x24 with +0x00 the
> engine used-tag, sprite clipper 0xffffffff = none, AnimTracker bracket records, model per-face UVs 0x18 per face.
> The full old -> new list is A.9 / B.8 / C "Corrections" / D "Corrections" / E.5. Where they differ, the closure wins.

For renderer ports that run in Blood II (d_ren / `gh_lt1_renderer`, the SDL3 port). Every structure the renderer
DLL reads or writes, with byte offsets. Companion header with compile-time offset checks:
`recon/renderer/include/lt1_port_abi.h`.

Status: compiled 2026-10-08 from the sources named per row. This document adds no new strict claims. Where two
reconstructed views disagree, the conflict and its resolution are stated.

**Confidence labels**
- **STRICT**: the field is accessed by a function that is byte-exact in an oracle (Client.exe, Server.dll, d3d.ren,
  soft.ren). The offset and access width are proven. The name may still be ours.
- **MEASURED**: read or written at this offset by native code. Seen in written-but-unproven reconstructed functions or
  in disassembly, and consistent across sources.
- **RELEASED**: from the released Blood II SDK headers (`assets/blood2src/AppHeaders`). The layout is the shipped
  header's.
- **GUESS**: the semantics are inferred. The offset is not proven.

Names marked (A) are AVP2-Reconstructed, (J) Jupiter, (S) Shogo Linux/Mac symbols; unmarked names are ours.
Sizes are in bytes. All pointers are 32-bit.

---

## 1. DLL interface

### 1.1 Exports and init sequence (STRICT, engine side)
- Exports (undecorated cdecl): `GetSupportedModes`, `FreeModeList`, `RenderDLLSetup`.
- Engine `dsi_GetRenderModes` (Client 0x21b60) and `dsi_GetDLLModes` (0x21bd0) are STRICT. They do
  `_findfirst("*.ren")` and call `GetSupportedModes` then `FreeModeList`, copying each RMode (0x1a4 bytes).
- `r_InitRender` (Client 0x45230, written): `LoadLibrary`, then `RenderDLLSetup(&g_Render)`, then
  `g_Render.Init(&RenderStructInit)`.
- `r_InitRenderStruct` (Client 0x44e50, STRICT) clears `g_Render` before the DLL setup:
  - 0x108 bytes on a full clear, 0xd8 otherwise (so +0xd8.. survives a soft reset);
  - it then installs the 13 engine callbacks.
- The renderer imports nothing from Client.exe; everything goes through RenderStruct.

### 1.2 RMode (RELEASED `basedefs_de.h` RMode_t; 0x1a4)
| off | type | name |
|---|---|---|
| 0x000 | DBOOL | m_bHardware |
| 0x004 | char[200] | m_RenderDLL |
| 0x0cc | char[100] | m_InternalName |
| 0x130 | char[100] | m_Description |
| 0x194 | DDWORD | m_Width |
| 0x198 | DDWORD | m_Height |
| 0x19c | DDWORD | m_BitDepth |
| 0x1a0 | RMode* | m_pNext |

### 1.3 RenderStructInit (STRICT, 0x1a8)
| off | type | name | evidence |
|---|---|---|---|
| 0x000 | RMode | m_Mode | `recon/engine/DE/win/render.cpp:34`, `recon/renderer/include/r_slots.h:17` |
| 0x1a4 | HWND | m_hWnd | same |

### 1.4 RenderStruct (0x110; STRICT layout -- docs/seed_pass/renderer.md A04, `r_InitRenderStruct`)
Sources: `recon/engine/DE/Shared/render_host_lt1.h` (engine) and `recon/renderer/include/r_common.h` (renderer).

**Engine callbacks** (filled by the engine; STRICT via `r_InitRenderStruct`, Client 0x44e50):

| off | renderer name | engine function | notes |
|---|---|---|---|
| 0x00 | GetAttachmentObject(parent, attachment) | r_ProcessAttachment | |
| 0x04 | GetTexture(SharedTexture*, out) | r_GetTexture | Loads the system texture (TextureData) on demand. |
| 0x08 | FreeTexture(SharedTexture*) | r_FreeTexture | |
| 0x0c | DLinkToPalette(DLink*) | r_DLinkToPalette | |
| 0x10 | GetPaletteColours(DEPalette*) | r_GetPaletteColours | Returns `&pal->m_Colors` (+0x18). |
| 0x14 | GetPaletteUnknown(DEPalette*) | r_GetPaletteUnknownFunc | Returns `pal->m_pRenderData` (+0x0c). |
| 0x18 | SetPaletteUnknown(DEPalette*, void*) | r_SetPaletteUnknownFunc | Sets the same field. |
| 0x1c | RunConsoleString(char*) | r_RunConsoleString | |
| 0x20 | CPrint(fmt, ...) | r_ConsolePrint | |
| 0x24 | GetConsoleVar(name) | ci_GetConsoleVar | |
| 0x28 | GetVarValueFloat(hVar) | r_GetParameterValueFloat | |
| 0x2c | GetVarValueString(hVar) | ci_GetVarValueString | |
| 0x30 | "UnknownFunc_5"() | 0x4480 | **An empty function in release** (folded empty body; the name `con_BlastServer` is ours). d3d.ren calls it between every object-queue flush (`recon/renderer/common/drawobjects.cpp:76-94`). A port may call it or not; it does nothing. |

**Data members:**

| off | type | name | conf. | notes |
|---|---|---|---|---|
| 0x34 | uint32 | m_Width | STRICT | Screen width. |
| 0x38 | uint32 | m_Height | STRICT | |
| 0x3c | BOOL | m_bInitted | STRICT | Engine-owned. |
| 0x40 | uint32 | m_SceneTextureMemory | MEASURED | Memory-watch "Textures". |
| 0x44 | uint32 | m_SceneLightmapMemory | MEASURED | Memory-watch "Lightmaps". |
| 0x48 | uint32 | m_TextureMemory | STRICT | The renderer writes it (d3d_texture); the engine reads it (`r_GetRendererTextureMemory`, Client 0x44e40). |
| 0x4c | uint32 | m_MPTextureMemorySaved | MEASURED | The renderer counts 8-bit palettized surfaces here; memory-watch "MP Memory Saved". |

**Renderer slots** (set by `RenderDLLSetup`; identical 34 slots in B1.0..B2.1 and SDK d3d/soft.ren):

| off | slot | off | slot |
|---|---|---|---|
| 0x50 | Init(RenderStructInit*) -> int | 0x94 | RenderCommand(argc, argv) |
| 0x54 | Term() | 0x98 | GetHook(name) -> void* (de_video asks "LPDIRECTDRAW") |
| 0x58 | SetSoftSky(SharedTexture**) | 0x9c | SwapBuffers() |
| 0x5c | BindTexture(SharedTexture*) | 0xa0 | GetInfoFlags() |
| 0x60 | UnbindTexture(SharedTexture*) | 0xa4 | GetBufferFormat() (1 = 5-5-5 else 5-6-5) |
| 0x64 | QueryDeletePalette(DEPalette*) | 0xa8 | CreateSurface(w, h) -> RSurface* |
| 0x68 | SetMasterPalette(SharedTexture*) -> BOOL | 0xac | DeleteSurface |
| 0x6c | CreateContext(RenderContextInit*) | 0xb0 | GetSurfaceInfo(s, &w, &h, &pitch) |
| 0x70 | DeleteContext(RenderContext*) | 0xb4 | LockSurface -> void* |
| 0x74 | Clear(LTRect*, flags) | 0xb8 | UnlockSurface |
| 0x78 | Start3D() | 0xbc | OptimizeSurface(s, transparentColor) |
| 0x7c | End3D() | 0xc0 | UnoptimizeSurface |
| 0x80 | IsIn3D() | 0xc4 | LockScreen(l, t, r, b, &data, &pitch) |
| 0x84 | StartOptimized2D() | 0xc8 | UnlockScreen() |
| 0x88 | EndOptimized2D() | 0xcc | BlitToScreen(BlitRequest*) |
| 0x8c | IsInOptimized2D() | 0xd0 | MakeScreenShot(filename) |
| 0x90 | RenderScene(SceneDesc*) -> int | 0xd4 | ReadConsoleVariables() |

**Engine data after the slots:**

| off | type | name | conf. | notes |
|---|---|---|---|---|
| 0xd8 | uint32 | m_UnknownD8 | MEASURED | Survives the soft reset. |
| 0xdc | SharedTexture* | m_pEnvMapTexture | MEASURED | Console command "EnvMap". |
| 0xe0 | GlobalPanInfo[2] | m_GlobalPans | MEASURED | 0x14 each: texture +0, xOffset +4, zOffset +8, xScale +0xc, zScale +0x10. Index 0 = GLOBALPAN_SKYSHADOW, 1 = GLOBALPAN_FOGLAYER (RELEASED `de_codes.h:37`). |
| 0x108 | HINSTANCE | m_hRenderDLL | STRICT | |
| 0x10c | DEPalMgr_t* | m_PaletteList | STRICT | |

### 1.5 BlitRequest (STRICT, 0x14)
| off | field |
|---|---|
| 0x00 | RSurface* hBuffer |
| 0x04 | uint32 m_BlitOptions (bit 0 = transparent) |
| 0x08 | uint32 m_TransparentColor |
| 0x0c | LTRect* m_pSrcRect |
| 0x10 | LTRect* m_pDestRect |

LTRect = {left, top, right, bottom} ints. RSurface is renderer-private (d3d.ren: 0x88 bytes, `r_common.h:20`).

### 1.6 RenderContextInit / RenderContext (STRICT: `d3d_CreateContext`)
- RenderContextInit is **one pointer**: `{ MainWorld *m_pMainWorld; }` (`recon/renderer/d3d/d3d_init.cpp:22`). This
  resolves d_ren X01.
- RenderContext is renderer-private. The engine keeps the returned pointer in `MainWorld+0xc8` (resolves X02) and
  passes it in `SceneDesc+0x34`.
- d3d.ren's layout is for reference only (0x430 bytes; SDK 24.2a: 0x434):
  - +0x00 LightmapPage* list;
  - +0x04 page count;
  - +0x08 MainWorld*;
  - +0x0c WORD frame code;
  - the rest is the per-context visibility and queue state.

### 1.7 SceneDesc (0xf0; engine `recon/engine/units/managers/ClientMgr.cpp:139`, renderer `d3d_draw.cpp:85`)
| off | type | name | conf. | notes |
|---|---|---|---|---|
| 0x00 | int | m_DrawMode | STRICT | 1 = DRAWMODE_NORMAL (world + visible objects), 2 = DRAWMODE_OBJECTLIST (only m_pObjectList). |
| 0x04 | uint32* | m_pTicks_Render_Objects | MEASURED | Profiling counters, which the renderer may ignore. |
| 0x08..0x18 | uint32*[5] | m_pTicks_Render_Models, Sprites, WorldModels, ParticleSystems, PolyGrids | MEASURED | |
| 0x1c | DVector | m_GlobalModelLightAdd | MEASURED | **Console "ModelAdd"**: added to every model's light. Renderer "field1c". |
| 0x28 | DVector | m_GlobalModelDirAdd | MEASURED | **Console "ModelDirAdd"** (`g_ConsoleModelDirAdd`). Renderer "field28". |
| 0x34 | RenderContext* | m_pRenderContext | STRICT | MainWorld+0xc8. |
| 0x38 | DVector | m_GlobalLightColor (renderer name) | MEASURED | The engine copies CClientMgr+0x26c, which is only ever zeroed (`cm_Init`). **d3d.ren copies it to 0x10052a4c and never reads it** (one reference in the whole image: the store at 0x13b4d). **Unused by d3d.ren.** |
| 0x44 | DVector | m_GlobalLightDir (renderer name) | MEASURED | CClientMgr+0x260; zeroed like +0x38. d3d.ren copies it to 0x10052a40 and never reads it. **Unused by d3d.ren.** |
| 0x50 | DVector | m_GlobalLightScale | MEASURED | ClientDE Get/SetGlobalLightScale, clamped 0..1 per channel. d3d.ren `r_InitFrame` (native-read 0x13b97..0x13bf4) keeps it raw at 0x10052a34, ×1/255 at 0x10052a1c (particles) and ×255 at 0x10052a28; it also builds the strict `g_LightScaleMaps` byte tables (i × scale, 16.16 fixed point) in `d3d_RenderScene`. |
| 0x5c | DVector | m_GlobalLightAdd | MEASURED | The camera's light add (CameraInstance+0x144; screen flashes). |
| 0x68 | float | m_FrameTime | MEASURED | Seconds. |
| 0x6c | WORD | m_FrameCode | MEASURED | Renderer view: uint32 m_FrameTicks; only the low word is engine-set. |
| 0x70 | SkyDef | m_SkyDef | RELEASED | 0x30 bytes: Min +0x70, Max +0x7c, ViewMin +0x88, ViewMax +0x94. |
| 0xa0 | DObject** | m_SkyObjects | MEASURED | |
| 0xa4 | int | m_nSkyObjects | MEASURED | |
| 0xa8 | LTRect | m_Rect | MEASURED | Viewport. |
| 0xb8 | float, float | m_xFov, m_yFov | MEASURED | Radians. |
| 0xc0 | float | m_FarZ | MEASURED | |
| 0xc4 | DVector | m_Pos | MEASURED | Camera position. |
| 0xd0 | DRotation | m_Rotation | MEASURED | Camera quaternion (x, y, z, w). |
| 0xe0 | DObject** | m_pObjectList | MEASURED | DRAWMODE_OBJECTLIST. |
| 0xe4 | int | m_ObjectListSize | MEASURED | |
| 0xe8 | ModelHookFn | m_ModelHookFn | RELEASED type | `void (*)(ModelHookData*, void *user)`. |
| 0xec | void* | m_ModelHookUser | MEASURED | |

ModelHookData (RELEASED `basedefs_de.h:239`):
- +0x00 HLOCALOBJ m_hObject;
- +0x04 m_Flags (MHF_*);
- +0x08 m_ObjectFlags;
- +0x0c DVector* m_LightAdd.

The renderer fills it per model and the client shell may modify flags and light (`d3d_model_frame_lighting.cpp:22`).

---

## 2. World

All world structures: `recon/engine/include/engine_avp2/de_world_lt1.h`. The sizes are STRICT, from the
`w_LoadWorldBsp` allocations and memory sums in Server.dll (`de_mainworld.cpp`, STRICT functions).

### 2.1 MainWorld (0xcc)
| off | type | name | conf. |
|---|---|---|---|
| 0x00 | SurfaceEffectInst* | m_pSurfaceEffects | STRICT |
| 0x04 | WorldBsp* | m_pWorldBsp (the main BSP) | STRICT |
| 0x08 | FogTable (0x24) | m_FogTable | STRICT |
| 0x2c | LightTable (0x48) | m_LightTable (static light grid) | STRICT |
| 0x74 | DVector | m_ExtentsMin (world box - 200) | STRICT |
| 0x80 | DVector | m_ExtentsMax (+200) | STRICT |
| 0x8c | DVector | m_ExtentsDiffInv | STRICT |
| 0xa0 | WorldData** | m_WorldModels | STRICT |
| 0xa4 | uint32 | m_nWorldModels | STRICT |
| 0xa8 | DList | m_WorldModelList | STRICT |
| 0xb8 | char* | m_pInfoString | STRICT |
| 0xc8 | RenderContext* | (engine stores CreateContext's result) | STRICT (X02) |

### 2.2 LightTable (0x48; the light grid)
| off | field |
|---|---|
| 0x00 | DRGBColor* m_pData (b, g, r, pad per sample) |
| 0x04 | m_nData |
| 0x08 | int m_Dims[3] |
| 0x14 | m_DimsMinus1[3] |
| 0x20 | m_XSizeTimesYSize |
| 0x24 | DVector m_BlockSize |
| 0x30 | m_InvBlockSize |
| 0x3c | m_LookupStart |

The sample index is x + y*Dims[0] + z*XSizeTimesYSize (`recon/renderer/include/lt1_light_grid.h`, `common/w_get_light_val.cpp`).

FogTable (0x24): m_pData +0, m_DataSize +4, m_Dims[3] +8, XY +0x14, m_Min +0x18.

### 2.3 WorldBsp (0x168)
| off | type | name | off | type | name |
|---|---|---|---|---|---|
| 0x000 | uint32 | m_MemoryUse | 0x054 | WorldPoint* | m_Points (0x10 each: xyz + w) |
| 0x004 | uint32 | m_ClientDataPos | 0x058 | uint32 | m_nPoints |
| 0x008 | DPlane* | m_Planes | 0x05c | WorldPortal* | m_Portals (0x24 each) |
| 0x00c | uint32 | m_nPlanes | 0x060 | uint32 | m_nPortals |
| 0x010 | Node* | m_Nodes (0x34 each) | 0x064 | char* | m_TextureNameData |
| 0x014 | uint32 | m_nNodes | 0x068 | char** | m_TextureNames |
| 0x018 | FastNode* | m_FastNodes | 0x06c | uint32 | m_nTextures |
| 0x01c | uint32 | m_nFastNodes | 0x070 | char[100] | m_WorldName |
| 0x020 | Surface* | m_Surfaces (0x5c each) | 0x0d8 | HOBJECT[2] | world DObject client/server |
| 0x024 | uint32 | m_nSurfaces | 0x0e0 | DVector | m_MinBox |
| 0x028 | LeafList* | m_LeafLists | 0x0ec | DVector | m_MaxBox |
| 0x02c | uint32 | m_nLeafLists | 0x110 | uint32 | m_WorldInfoFlags |
| 0x030 | Leaf* | m_Leafs (0x30 each) | 0x118 | uint32 | m_bLightmapped |
| 0x034 | uint32 | m_nLeafs | 0x11c | DVector | m_WorldTranslation |
| 0x038 | WorldPoly** | m_LeafPolies | 0x128 | uint8* | m_pLightmapData |
| 0x03c | uint32 | m_nLeafPolies | 0x12c | WORD | m_Index (0xffff = main world) |
| 0x040 | uint32 | m_LeafListDataSize | 0x130 | uint8* | m_PolyData |
| 0x044 | Node* | m_RootNode | 0x134 | uint8* | m_LeafListData |
| 0x048 | FastNode* | m_FastRoot | 0x138 | PBlockTable | (physics only) |
| 0x04c | WorldPoly** | m_Polies | | | |
| 0x050 | uint32 | m_nPolies | | | |

Confidence: all STRICT (loader). The renderer reads +0x10/+0x14, +0x2c..+0x34, +0x44, +0x4c/+0x50 and +0x11c.

### 2.4 Node (0x34) / Leaf (0x30) / LeafList (8)
- **Node:**
  - +0x00 m_Flags (NF_IN 1 / NF_OUT 2 mark the sentinel nodes NODE_IN / NODE_OUT);
  - +0x04 WorldPoly* m_pPoly;
  - +0x08 DPlane* m_pPlane;
  - +0x0c WORD m_PlaneType (0..5 = ±x, ±y, ±z; 6 = any);
  - +0x10 Leaf* m_pLeaf;
  - +0x14 WorldBsp*;
  - +0x18 DVector m_Center;
  - +0x24 float m_Radius;
  - +0x28 FastNode*;
  - +0x2c Node* m_Sides[2] ([0] back/out, [1] front).
  - STRICT (de_objects RecurseAndAdd / FindMinimumNode, now exact in both images).
- **Leaf:**
  - +0x00 m_Center;
  - +0x0c m_Radius;
  - +0x10 LeafList* m_LeafLists;
  - +0x14 DLink m_LeafLinks (objects);
  - +0x20 WorldPoly** m_Polies;
  - +0x24 WORD m_nPolies;
  - +0x2c WORD m_nLeafLists.
  - STRICT.
- **LeafList:** +0 WORD portal ID, +2 WORD list size, +4 uint8* compressed visibility data. MEASURED.
- **DPlane** (RELEASED): DVector m_Normal, float m_Dist (0x10).

### 2.5 Surface (0x5c)
| off | type | name | conf. | notes |
|---|---|---|---|---|
| 0x00 | DVector O, P, Q | texture vectors | STRICT | u = (pt - O)·P, v = (pt - O)·Q (`w_GenerateTextureCoordinates`). |
| 0x24 | DVector[3] | m_LMVecs | MEASURED | Lightmap origin/u-axis/v-axis (`d3d_dynamic_lightmap.cpp:12`: +0x24 U axis, +0x30 V axis). |
| 0x48 | SharedTexture* | m_pTexture | STRICT | |
| 0x4c | DPlane* | m_pPlane | STRICT | |
| 0x50 | uint32 | m_Flags | STRICT | SURF_*. Renderer-visible bits: 0x80 has a lightmap (cleared after paging; 0x1000 marks no data). Sky, portal, invisible and fullbright bits are listed in `docs/seed_pass/renderer.md`. |
| 0x54 | WORD | m_TextureFlags | MEASURED | |
| 0x56 | WORD | m_iTexture | STRICT | |
| 0x58 | WORD | m_iFirstPoly | STRICT | |

### 2.6 WorldPoly (0x44 + vertices) and SPolyVertex (0x18)
| off | type | name | conf. | notes |
|---|---|---|---|---|
| 0x00 | DVector | m_Center | STRICT | |
| 0x0c | float | m_Radius | STRICT | |
| 0x10 | Surface* | m_pSurface | STRICT | |
| 0x18 | LightLink* | m_pDynamicLights | MEASURED | Renderer-owned per-frame chain {next, DynamicLight*}. |
| 0x20 | DVector | m_LMVec / lightmap origin | MEASURED | |
| 0x2c | LightmapPage* | (renderer-owned) | MEASURED | |
| 0x30 | uint8 x4 | LM x, y, w, h in the page | MEASURED | |
| 0x34 | uint8* | m_pLightmap | MEASURED | Source lightmap: **byte width, byte height, then width*height WORD texels in RGB 5-6-5** (`d3d_dynamic_lightmap.cpp:104` decodes 0xf800/0x07e0/0x001f). |
| 0x38 | WORD | m_iNextPoly | STRICT | Next poly with the same surface. |
| 0x3c | uint32 | (renderer: lightmap already paged) | MEASURED | |
| 0x40 | WORD | m_nVertices | STRICT | |
| 0x42 | WORD | m_nExtraVertices | STRICT | Clip scratch room. |
| 0x44 | SPolyVertex[n] | m_Vertices | STRICT | |

SPolyVertex:
- +0x00 DVector* m_pPoint (into WorldBsp m_Points);
- +0x04 float m_U, +0x08 m_V (texels; divide by texture size);
- +0x0c m_LMU, +0x10 m_LMV (renderer-written);
- +0x14 uint8 m_Color[4] in **b, g, r, a** order (vertex light; alpha 0xff).
- STRICT, from the loader plus several renderer views.

Lightmap pages (d3d.ren; candidate): 64x64 pages, 0x2000 bytes each, 4x4-texel occupancy cells; the page is
converted to the device's 16-bit format. Unit: `recon/renderer/d3d/d3d_lightmap_pages.cpp` (written, unproven).

### 2.7 WorldData (0x14) / WorldPortal (0x24) / FastNode (0x18)
- **WorldData:** +0 WorldBsp* m_pWorldBsp (world space, moved), +4 m_pOriginalBsp (untransformed), +8 DLink. STRICT.
- **WorldPortal:** +0 name, +6 WORD flags (PORTAL_OPEN...), +0xc center, +0x18 dims. STRICT.
- **FastNode** (object tree): +0 DLink m_Objects, +0xc Node*, +0x10 FastNode* m_Sides[2]. STRICT.

---

## 3. Textures and palettes

### 3.1 SharedTexture (engine-owned; at least 0x24)
| off | type | name | conf. | notes |
|---|---|---|---|---|
| 0x00 | ? | (unknown) | -- | Engine `render.cpp:89` calls this m_pRenderData, which is **wrong**: see 0x08. |
| 0x04 | TextureData* | m_pEngineData | STRICT | Cleared by `r_UnloadSystemTexture` (STRICT); set by `r_LoadSystemTexture`; `GetTexture` (callback 0x04) loads it. |
| 0x08 | void* | m_pRenderData | STRICT | Native `cm_BindUnboundTextures` (Client 0x2300, STRICT) tests `[tex+8]==0` before calling BindTexture. The renderer stores its texture node here. |
| 0x18 | TextureQ* | (renderer per-frame poly queue) | MEASURED | d3d.ren uses this slot (`d3d_panning_sky.cpp:35`). |
| 0x20 | FileIdentifier* | m_pFile | MEASURED | `r_LoadSystemTexture` (written). |

### 3.2 TextureData (DTX in memory; `recon/renderer/d3d/d3d_texture.cpp:135`)
| off | type | name | conf. |
|---|---|---|---|
| 0x04 | uint32 m_ResType, 0x08 m_Version | DTX header | MEASURED |
| 0x0c | WORD m_BaseWidth, 0x0e m_BaseHeight | | MEASURED |
| 0x10 | WORD m_nMipmaps | | MEASURED |
| 0x14 | uint32 m_DtxFlags | DTX_* (DTX_FULLBRITE, DTX_ALPHA_MASKS ...) | MEASURED |
| 0x18 | uint32 m_UserFlags | | MEASURED |
| 0x1c | uint8 m_TextureGroup | 0..9; selects console "GroupOffsetN" | MEASURED |
| 0x1d | uint8 m_nMipmapsToUse | | MEASURED |
| 0x1e | uint8 m_AlphaCutoff | bit 7 = present, low 7 bits = 4-bit alpha cut-off (soft.ren alpha test; default 8). Not read by d3d.ren. | MEASURED (soft `d3d_BindTexture`) |
| 0x1f | uint8 m_AlphaAverage | non-zero overrides the average mask alpha (clamped 0..15). Not read by d3d.ren. | MEASURED (soft `d3d_BindTexture`) |
| 0x28 | DLink m_Link | the engine system cache (MRU) | STRICT (`r_UnloadSystemTexture`, Client 0x450e0) |
| 0x34 | uint32 m_AllocSize/MemoryUse | | STRICT |
| 0x38 | DEPalette* m_pPalette | | MEASURED |
| 0x40 | SharedTexture* | back pointer | STRICT (`r_UnloadSystemTexture`) |
| 0x44 | uint32 | cache flags (2 = registered) | MEASURED |
| 0x48 | TextureMipData[4] | 0x14 each: width, height, pitch, uint8* data (8-bit indices), uint8* alphaData (4-bit alpha mask, two texels per byte) | MEASURED |

### 3.3 DEPalette (engine; `recon/engine/DE/Shared/palette_lt1.h`)
- +0x00 DLink;
- +0x0c void* m_pRenderData (callbacks 0x14/0x18);
- +0x10 uint32 m_Keys[2];
- +0x18 Colour m_Colors[256], 4 bytes each in **(a/unused, r, g, b)** order.

STRICT (palette callbacks are exact).

---

## 4. Objects

### 4.1 DObject header (0x128; STRICT -- `recon/engine/include/managers/servermgr_lt1.h:272`)
| off | type | name | notes |
|---|---|---|---|
| 0x00 | DLink | m_WTLink | |
| 0x18 | void* | m_pBspLinks | |
| 0x28 | uint32 | m_Flags | FLAG_VISIBLE etc. (RELEASED values) |
| 0x2c | uint32 | m_UserFlags | |
| 0x30 | uint8 r, g, b, a | m_Color | Object colour/alpha; the renderer reads r, g, b at 0x30..0x32 and alpha at 0x33. |
| 0x34 | Attachment* | m_Attachments | |
| 0x38 | DVector | m_Pos | |
| 0x44 | DRotation | m_Rotation | quaternion x, y, z, w |
| 0x54 | DVector | m_Scale | |
| 0x60 | float | m_Radius | |
| 0x68 | WORD | m_ObjectID | |
| 0x6c | WORD | m_WTFrameCode | |
| 0x6e | int8 | m_ObjectType | OT_*: 0 normal, 1 model, 2 worldmodel, 3 sprite, 4 light, 5 camera, 6 particle system, 7 polygrid, 8 line system, 9 container (RELEASED `basetypes_de.h:389`) |
| 0x6f | uint8 | m_BPriority | |
| 0x70 | void* | m_pUserData | |
| 0x11c | WORD | m_ClientFlags | |
| 0x124 | SObjData* | sd (server only) | |

Subclass data starts at +0x128.

### 4.2 ModelInstance (`servermgr_lt1.h:384`, renderer `d3d_model_core.cpp:37`)
| off | type | name | conf. |
|---|---|---|---|
| 0x128 | SharedTexture* | skin texture | MEASURED (`d3d_model_backend.cpp:67`, "textureCache") |
| 0x12c | AnimTracker (0x44) | m_AnimTracker | STRICT |
| 0x17c | uint8* | m_HiddenNodes | STRICT (0xff-terminated node indices) |

AnimTracker (0x44; engine `recon/engine/DE/Shared/animtracker.cpp:35`):
- +0x0c string-key callback;
- +0x10 user;
- +0x14 Model*;
- +0x18 m_CurKey;
- +0x1c WORD m_Flags (AT_PLAYING 1, AT_LOOPING 2, AT_DOCALLBACKS 4);
- +0x1e WORD m_InterpolationMS (0xffff = not interpolating);
- +0x20 ModelAnim* m_pPrevAnim;
- +0x24 AnimKeyFrame* m_pPrevFrame;
- +0x28 m_PrevTime;
- +0x2c m_iPrevFrame;
- +0x30 ModelAnim* m_pCurAnim;
- +0x34 AnimKeyFrame* m_pCurFrame;
- +0x38 m_CurTime (ms);
- +0x3c m_iCurFrame;
- +0x40 float m_Percent (the pose blend t).

Confidence: STRICT, since the engine trk_* functions (trk_ProcessKey etc.) are exact. The renderer reads
+0x14, +0x20, +0x2c, +0x30, +0x3c and +0x40 (`d3d_model_core.cpp:21`).

AnimKeyFrame (0x2c):
- +0x00 m_Time (ms);
- +0x1c char* m_pString;
- +0x20 uint8 m_Type (0 = position key, 1 = callback key);
- +0x24 callback;
- +0x28 user.

### 4.3 Model_t (0xfc; engine loader views `recon/engine/DE/Shared/model_construct.cpp:519`)
| off | field | off | field |
|---|---|---|---|
| 0x0c | char* filename | 0xa4 | WORD* triangles (10-byte faces) |
| 0x10 | geometry memory | 0xa8 | UV/frame data (0x30 per frame) |
| 0x18 | DVector min, 0x24 max, 0x30 radius | 0xb0 | LOD count |
| 0x34 | Nexus (leech list) | 0xb4/0xb8/0xbc | LOD start / increment / max dist |
| 0x48 | root node (0x38) | 0xc0 | mipmap add |
| 0x80 | ModelNode* nodes | 0xc4 | LOD table (WORD per frame) |
| 0x84 | node count | 0xc8 | DMatrix* node matrices |
| 0x88 | flagged nodes | 0xcc | matrix count |
| 0x94 | vertex count | 0xd0 | command string |
| 0x98 | ModelVertex* (0x1c each) | 0xd4 | string list |
| 0x9c | base vertex count | 0xdc..0xf0 | triangle strips (lengths, count, indices, ...) |
| 0xa0 | triangle count | 0xf4 | ModelAnim* (0x74 each), 0xf8 count |

Confidence: MEASURED (written loader, both images). +0xf4/+0xf8 are STRICT (FillPacketFromInfo).

- **ModelVertex (0x1c):**
  - +0x00 float pos[3];
  - +0x0c float u, v;
  - +0x14 int8 normal x, y, z (compressed, /127);
  - +0x17 uint8 node index (selects the node matrix);
  - +0x18/+0x1a WORD remaps (role open).
  - MEASURED (`d3d_model_callbacks.cpp:15`).
- **Face (10 bytes):** WORD vertex[3], 3 unknown bytes, +9 selector byte (visibility table). MEASURED.
- **ModelNode (0x38):**
  - +0x00 name;
  - +0x04/+0x10 two vectors;
  - +0x20 WORD* vertex indices;
  - +0x24 count;
  - +0x2c WORD;
  - +0x2e flags (hidden etc.);
  - +0x30 children (0x38 stride);
  - +0x34 child count.
  - MEASURED.
- **ModelAnim (0x74):**
  - +0x00 name;
  - +0x04 m_AnimLength (ms, STRICT);
  - +0x08 dims;
  - +0x14 flagged nodes;
  - +0x18/+0x24 box;
  - +0x30 radius;
  - +0x34 AnimKeyFrame* keyframes;
  - +0x38 key count;
  - +0x3c node data;
  - +0x40 root AnimNode (0x34).
- **AnimNode (0x34):**
  - +0x00 ModelNode*;
  - +0x04 anim;
  - +0x08 vertex data;
  - +0x10 scale;
  - +0x1c translation;
  - +0x28 frames (NodeKeyFrame 0x1c each: float pos[3], quat[4]);
  - +0x2c parent;
  - +0x30 children (0x34 stride).
  - MEASURED (`d3d_model_pose.cpp:16`).
- **AnimKeyFrame:** see 4.2.

### 4.4 WorldModelInstance (STRICT -- de_world_lt1.h, `d3d_solid_worldmodels.cpp:49`)
- +0x128 WorldData*;
- +0x12c DMatrix m_Transform (**local -> world**);
- +0x16c DMatrix m_BackTransform (world -> local).
- Engine `obj_SetupWorldModelTransform` (STRICT both images, 2026-10-08) builds them as
  `Transform = Forward(origTranslation + (pos - origTranslation)) * Rotation(quat) * Back(-origTranslation)`, where
  origTranslation = WorldData->m_pOriginalBsp->m_WorldTranslation (+0x11c). BackTransform is the inverse.
- The renderer draws WorldData->m_pOriginalBsp geometry through m_Transform.

### 4.5 SpriteInstance (`servermgr_lt1.h:458`, renderer `common/drawsprite.cpp:171`)
- +0x12c sprite animation (0x3c);
- +0x130 current frame `{SharedTexture*}`;
- +0x13c m_ClipperPoly (HPOLY, STRICT; non-zero = clip to that world poly);
- colour, alpha and scale from the DObject header. MEASURED.

### 4.6 ParticleSystem (`recon/engine/include/clientde_impl/de_objects_lt1.h`, `d3d_particle_driver.cpp:21`)
| off | field | conf. |
|---|---|---|
| 0x128 | PSParticle head (0x30): next at +0x140 | MEASURED |
| 0x158 | StructBank* particle bank | MEASURED |
| 0x15c | SharedTexture* texture | MEASURED |
| 0x160 | uint8 software r, g, b | MEASURED |
| 0x17c | DVector system centre (world), 0x188 float radius | MEASURED (`d3d_particles.cpp:30`) |
| 0x19c | particle count, 0x1a0 changed count | MEASURED |
| 0x1a4 / 0x1b0 | min / max pos | MEASURED |
| 0x1bc | gravity, 0x1c0 particle radius, 0x1c4 PS flags | MEASURED |

PSParticle (0x30; RELEASED DEParticle prefix):
- +0x00 velocity;
- +0x0c colour (0..255 floats);
- +0x18 next;
- +0x1c pos (GUESS: system-local; see the particle port note);
- +0x28 lifetime;
- +0x2c prev.

### 4.7 PolyGrid (`de_objects_lt1.h:74`, `d3d_polygrid_queues.cpp:39`)
- +0x128 int8* m_Data (heights);
- +0x12c WORD* indices;
- +0x130 Sprite*;
- +0x134 SpriteTracker (0x14; current frame at +0x13c);
- +0x148 SharedTexture* env map;
- +0x14c/+0x150 x/y pan;
- +0x154/+0x158 x/y texture scale;
- +0x15c tri count;
- +0x160 index count;
- +0x170 m_Width;
- +0x174 m_Height;
- +0x178 colour table (256 entries in the client view; renderer view: 4 floats each).

MEASURED. The leaf link list is at +0x164 (engine de_objects, STRICT).

### 4.8 LineSystem (`d3d_line_systems.cpp:13`)
- Segments start at +0x130: an embedded segment-shaped head, so an empty list has `object+0x170 == object+0x130`.
- First segment pointer at +0x170.
- Segment (0x44): +0x00 start, +0x0c start RGBA floats, +0x1c end, +0x28 end RGBA floats, +0x40 next.
- MEASURED.

### 4.9 DynamicLight (STRICT `servermgr_lt1.h:464`)
- Colour = DObject +0x30..0x32 (r, g, b);
- position = +0x38;
- +0x128 float m_LightRadius.

### 4.10 Camera (`de_objects_lt1.h:14`)
- +0x128 left, +0x12c top, +0x130 right, +0x134 bottom;
- +0x138 xFov, +0x13c yFov;
- +0x140 full screen;
- +0x144 DVector m_LightAdd (becomes SceneDesc+0x5c).

MEASURED. The renderer only sees cameras through SceneDesc.

---

## 5. Object draw order (d3d.ren `d3d_FlushObjectQueues`, STRICT)
After the world:
1. solid models;
2. solid world models;
3. solid polygrids;
4. translucent object states, then translucent models;
5. particle systems;
6. translucent polygrids;
7. line systems;
8. translucent world models;
9. sprites.

Callback +0x30 (empty) runs before each group.

Queueing (STRICT, `recon/renderer/d3d/d3d_objectqueues.cpp`):
- models and polygrids are solid iff object alpha (+0x33) == 255;
- world models are translucent iff the surface flag bit 3 of their first poly is set;
- sprites with FLAG_SPRITE_NOZ (1<<7) go to a separate no-Z list;
- nothing is depth-sorted. Every queue inserts with the released `dl_Insert(head, link)` (after the head), and the
  draw loops walk from `head->m_pNext`, so **within a group objects are drawn in reverse of the order the engine
  passed them** (STRICT: `d3d_ProcessWorldModel`/`ProcessPolyGrid`/`ProcessLineSystem`/`ProcessSprite`, `d3d_DrawParticleSystems`). soft.ren uses: solid sprites, models, solid polygrids, translucent
sprites, particles, translucent polygrids.

## 6. Known conflicts and corrections
- **SharedTexture +0x00/+0x08:** engine `render.cpp` names +0x00 m_pRenderData; native code proves +0x08 (section
  3.1). The engine name is a label only (no strict function reads +0x00).
- **SceneDesc +0x1c/+0x28:** previously unknown in renderer views. They are ModelAdd/ModelDirAdd (engine
  `ClientMgr.cpp:148`).
- **SceneDesc +0x6c:** engine WORD frame code; the renderer view declares uint32.
- **d_ren X01-X03** (resolved earlier): RenderContextInit is one MainWorld*; MainWorld+0xc8 is the RenderContext*;
  UnknownFunc_5 (+0x30) is engine-filled and renderer-called (and empty in release).
