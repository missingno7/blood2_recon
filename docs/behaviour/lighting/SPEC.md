# Blood II 2.1 renderer lighting and fog

A red light can **remove green and blue**. On a wall the renderer edits 16-bit texels, on a Gouraud face it edits vertex bytes, and on an actor it adds one signed RGB vector before building a 16-entry palette. Preserving these three separate operations is the highest-value change for OpenBlood2.

[Ranked comparisons](#openblood2-divergences) · [Test cases](#small-parity-tests) · [Machine-readable comparison](divergences.tsv)

## Evidence and scope

The 41 rules below use retail `EXACT_MATCH` entries from `recon/state/d3d.ren.tsv` and `recon/state/Client.exe.tsv`. Each citation is the TSV translation unit, function and hexadecimal RVA. Renderer paths denote d3d.ren and engine paths denote Client.exe. Inline code is credited to its linked caller or out-of-line copy. Names such as `ours_*` and interpretations of fields are reconstruction labels. No rule requires a non-strict body. Exactness covers the CPU code and submitted state. It cannot establish a particular GPU’s fog depth, dithering, filtering precision or display response. This is a static comparison, with no build, gameplay run or screenshot measurement.

The SDK 24.2a cross-check uses `recon/state/d3d.ren@sdk24.2a.tsv`. Its exact copies of `common/3d_ops.cpp::d3d_CalcLightAdd` (0x14200) and `ours_SampleModelFogAlpha` (0x14330), `d3d/d3d_model_core.cpp::w_GetLightVal` (0xfe40) and `ours_SetupModelFrameState` (0x108f0) corroborate the object calculations. `d3d/d3d_dynamic_lightmap.cpp::r_InitSaturateTable` (0x30c00) and `d3d/d3d_lightmap_pages.cpp::d3d_AssignWorldPolyLightmap` (0x312d0) corroborate the ramp and static mapping. Use retail W8 for the dynamic builder. SDK `d3d/d3d_init.cpp::d3d_InitDevice` (0x1bcd0) skips retail one-pass validation, so the retail branch governs W4.

Scope starts at scene inputs. See [lifecycle](../lifecycle/SPEC.md), [movement](../movement/SPEC.md), [server and network](../servernet/SPEC.md) and [semantic audit](../semantic/AUDIT.md) for upstream work. In particular Client.exe `w_TransformWorldModel` 0x1c100 is **non-strict**. If using its output upstream, native transformed point Y groups (Z+Y)+X, Z groups (X+Y)+Z and the final plane dot groups (X+Z)+Y. Those boundary errors are separate from W13’s renderer calculation. The client node helper at 0x28a40 is also outside M6’s renderer pose path.

## Reading the rules

- A frame here means one successful renderer scene setup, including separate camera renders. Distances and radii use world units unless stated. RGB operations are per channel. C denotes a light byte in dynamic equations, S the global RGB multiplier, D the object light addition, A the model base and H the directional range. P1 defines rounding.
- Parenthesized control values are registration defaults from `recon/renderer/d3d/d3d_renderer_tables.cpp` lines 189–282. Existing config wins. In particular OpenBlood2’s `src/engine/world_view.h` attributes Saturate=1 to shipped configuration. Retail registers 0 when absent. Both modes are specified here. LightSaturate, Saturate, ColorScale, global light scale and Gamma operate at different stages.
- At load, read W1 and build M1 and F3. At context creation apply W2. Each scene refreshes the W8 curve before P1, snapshots P2, then registers W11 lights and builds W13 links. Draw world passes, then S3 objects, then S5. Release links after drawing. W6–W9 describe alternative lighting paths. M4–M7 describe successive model operations.

## Precision and brightness

### P1 · Read rendering controls and round consistently

At renderer init preserve existing console variables and create missing ones from the linked table. Read at init and on r_InitFrame. The latter clears x87 precision bits with `control & 0xfcff` for single-precision arithmetic, preserving rounding control. Integer-linked settings and RoundFloatToInt use x87 FISTP (nearest, ties to even under the usual rounding mode). Float links keep fractions. Explicit casts marked trunc in this specification truncate toward zero. Byte and WORD conversions retain low bits unless a clamp is stated. Sub-byte changes can affect colour bands and switch thresholds.

`recon/renderer/common/common_init.cpp::d3d_Init (0x16010)` · `recon/renderer/common/common_stuff.cpp::d3d_CreateConsoleVariables (0x16500)` · `recon/renderer/common/common_stuff.cpp::d3d_ReadConsoleVariables (0x16590)` · `recon/renderer/common/common_draw.cpp::r_InitFrame (0x135c0)` · `recon/renderer/d3d/d3d_extra_consolevars.cpp::d3d_ReadExtraConsoleVariables (0x1bcf0)`

### P2 · Apply global scale at the native stage

Set or offset global RGB, clamping each component to [0,1] at each API call. Snapshot S in cm_Render. Each scene make packed opaque diffuse `round(S*255)` for lightmap draws and also S/255 for particles. Rebuild all three 256-entry Gouraud maps only if any channel differs by >0.001 from the last built scale (initially 5,5,5). Start unsigned val at zero, step `trunc(S*65536)`, store byte(val>>16) then add step per index. Grid, object, flash and fog each use their own paths. Small scale changes may update packed lightmaps while leaving vertex colours unchanged.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetGlobalLightScale (0x93a0)` · `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_OffsetGlobalLightScale (0x94c0)` · `recon/engine/units/managers/ClientMgr.cpp::cm_Render (0xfb40)` · `recon/renderer/common/common_draw.cpp::r_InitFrame (0x135c0)` · `recon/renderer/d3d/d3d_draw.cpp::d3d_RenderScene (0x19970)` · `recon/renderer/d3d/d3d_world_gouraud.cpp::r_DrawTexturedGouraudWorldPoly (0x22ae0)` · `recon/renderer/d3d/d3d_world_lightmap_dualpass.cpp::CopyLightmapVertices (0xc740)`

### P3 · Quantise palette brightness at upload

On first palette conversion cache 256 entries for each normal and alpha 16-bit format. Per channel with b destination bits compute `min(255,WORD(round((C+(1<<(b−1)))*ColorScale)))`, default scale 1. Align the high end of the source byte to the high end of the destination mask and mask, then OR RGB. This adds 16 for 5 bits, 32 for 6 and 8 for 4 before rounding. Even palette black can lift. Normal preference is RGB bit counts 555 with alpha, 565 RGB, 444 with alpha, 833 with alpha. Alpha preference is 444,555,833. The 16-bit matcher checks RGB widths and flags, not requested alpha width. A cached palette is reused. BrightRamps (0) and SoftBrightScale (1.5) have table entries but no demonstrated brightness multiplier in this D3D path.

`recon/renderer/d3d/d3d_texture.cpp::d3d_GetPaletteData (0x1ff40)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_EnumTextureFormatsCallback (0x1f9d0)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_CalcShift (0x1f8e0)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_GetNormalTextureFormat (0x1fd40)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_GetAlphaTextureFormat (0x1fc20)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_CreateAndLoadTexture (0x20fb0)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_TransferTexture (0x20460)`

### P4 · Decode fullbright and alpha-mask texels

DTX bit 1 (mask 0x02) selects alpha format first. Otherwise 0x01 fullbrite selects normal if the no-fullbrites selector is set or normal has alpha, else alpha format. The texture’s fullbrite marker is from 0x01. At palette creation OR the target alpha mask into indices **246..255**. Client reads the mask payload unchanged. On the indexed-to-16-bit upload path (runtime flags +0x44 &2), convert via the table, then for a DTX alpha mask process width>>1 pairs per row. OR low nibble into bits 12..15 of the first WORD, high nibble into those bits of the second. Advance by width>>1 mask bytes. No final odd pixel write in this loop. This controls bright texel coverage, opacity and tiny mip edges.

`recon/engine/DE/Shared/dtxmgr.cpp::dtx_Create (0x22680)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_CreateAndLoadTexture (0x20fb0)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_GetPaletteData (0x1ff40)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_TransferTexture (0x20460)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_IsTextureFullbrite (0x22400)`

### P5 · Apply device gamma only on change

Query the back buffer for DirectDraw color control at device creation. With a D3D device present, map exactly Gamma=1 to 100 (also the default). On invalid cache or changed remapped float, if control exists, set DDCOLOR_GAMMA to `trunc(clamp(value,40,100))`. Log the low 16 error bits on failure. Cache the remapped pre-clamp value even when unsupported or failed. No software power curve is selected here. The actual display response depends on the driver.

`recon/renderer/d3d/d3d_init.cpp::d3d_InitDevice (0x1d210)` · `recon/renderer/d3d/d3d_extra_consolevars.cpp::d3d_ReadExtraConsoleVariables (0x1bcf0)` · `recon/renderer/common/common_stuff.cpp::d3d_ReadConsoleVariables (0x16590)`

### P6 · Choose lightmap precision and filtering

At init prefer 16-bit RGB 565, then alpha formats with RGB widths 555,444,833 excluding luminance. Direct copy requires masks F800,07E0,001F and no alpha. Otherwise align each source 565 channel’s high end to its destination and mask, with no replicated bits. W8 still uses literal 565 masks on the copied WORD. Stage 0 uses Bilinear (1) for linear versus point min/mag and point mip selection, with MipmapBias (0) sent as float bits. One-pass stage 1 is linear min/mag, point mip. Dither (1) sets device DITHERENABLE when cache invalid or changed. Filtering and final banding vary by device.

`recon/renderer/d3d/d3d_texture.cpp::d3d_GetLightmapTextureFormat (0x1feb0)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_EnumTextureFormatsCallback (0x1f9d0)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_CalcShift (0x1f8e0)` · `recon/renderer/d3d/d3d_lightmap_pages.cpp::d3d_AssignWorldPolyLightmap (0x37050)` · `recon/renderer/d3d/d3d_dynamic_lightmap.cpp::d3d_BuildLightmap (0x361f0)` · `recon/renderer/d3d/d3d_extra_consolevars.cpp::d3d_ReadExtraConsoleVariables (0x1bcf0)` · `recon/renderer/d3d/d3d_init.cpp::d3d_InitDevice (0x1d210)`

### P7 · Handle the master-palette alternative

For an ordinary texture after the alpha, fullbrite and 0x20 normal-only branches, if indexed format and master data exist, identical palette identity selects indexed upload. Otherwise MasterPaletteMode=1 (default 0) allows remapping when both colour arrays exist. For each index minimise squared RGB distance over 256 master entries, strict improvement from 0x50000, first tie wins. An actual DirectDraw palette uses `min(255,WORD(round(C*ColorScale)))` with no bit-depth lift. Different devices can therefore render a darker or reduced palette.

`recon/renderer/d3d/d3d_texture.cpp::d3d_CreateAndLoadTexture (0x20fb0)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_GetPaletteData (0x1ff40)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_TransferTexture (0x20460)`

## World surfaces and dynamic lightmaps

### W1 · Read the authored lightmap origin

At client lightmap load, read the main BSP and original world-model BSPs. Each client block has a leading DWORD, **one float3 per polygon** (including unlit polygons, WorldPoly +0x20), then the lightmap byte count. In polygon order only surfaces with bit 0x80 have byte width, byte height and width×height little-endian WORDs. The BSP records data if either dimension is positive. Take P,Q from the first two surface LM vectors. For every vertex including extras, compute local texel coordinates `t = dot(point − origin, axis) * 0.05 + 0.5` per axis, then `(t + pageOffset) * 0.015625`. This places the first sample at a texel centre and anchors seams to the file.

`recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorldBsp (0x19a20)` · `recon/engine/DE/Common/World/de_mainworld.cpp::w_ReadLightmapData (0x1be20)` · `recon/engine/DE/Common/World/de_mainworld.cpp::w_ReadClientData (0x1be90)` · `recon/renderer/d3d/d3d_lightmap_pages.cpp::d3d_AssignWorldPolyLightmap (0x37050)`

### W2 · Place and recover static pages

On context creation with lightmapping available, reset processed tags. With leaf lists, walk blocks from each main leaf and assign through the leaf callback, otherwise scan all main polygons. Then scan each original world-model BSP. Process bit 0x80 once per polygon. A null source clears that shared surface bit and sets 0x1000. Scan newest page first, skip if **used texels < requested area**, then first free y,x in steps of 4 fitting a 64×64 page. Occupancy bit index is `(y>>2)*64+(x>>2)` for each covered texel, used count increments per texel. Allocate at (0,0) on a new page if needed. No replicated border. Release occupancy after paging. Creation or lock failure returns failure to the caller. The leaf callback just returns early, direct loops free pages and fail, disabling lightmapping for the context setup. Placement and fallback affect filtering at seams and whether detail survives.

`recon/renderer/d3d/d3d_init.cpp::d3d_CreateContext (0x1d1a0)` · `recon/renderer/d3d/d3d_lightmap_pages.cpp::d3d_PageInLightmaps (0x36c30)` · `recon/renderer/d3d/d3d_lightmap_pages.cpp::d3d_AssignLeafLightmaps (0x36be0)` · `recon/renderer/d3d/d3d_lightmap_pages.cpp::d3d_AssignWorldPolyLightmap (0x37050)` · `recon/renderer/d3d/d3d_lightmap_pages.cpp::d3d_CreateLightmapPage (0x36a60)` · `recon/renderer/d3d/d3d_lightmap_pages.cpp::d3d_FreeLightmapPages (0x37670)`

### W3 · Decode the stored lightmap

For a present RGB565 source on a matching device, copy pitched rows of width WORDs directly from source+2. Bits 15..11 are red, 10..5 green, 4..0 blue. Equality here covers the stored code values and channel order only. It preserves baked colour independently of dynamic lighting.

`recon/engine/DE/Common/World/de_mainworld.cpp::w_ReadClientData (0x1be90)` · `recon/renderer/d3d/d3d_lightmap_pages.cpp::d3d_AssignWorldPolyLightmap (0x37050)`

### W4 · Choose surface and device paths

At device init require ZERO source and SRCCOLOR destination blend support plus an available lightmap format. Both stages start at 0. Force1Pass (0) requires successful two-stage validation and more than one simultaneous texture, else use dual pass. Special-card checks can disable lightmapping and shadows for Permedia2, or set the no-fullbrites selector and disable shadows for PowerVR. For the ordinary queued world, skip invisible 0x04, use flat without a texture, otherwise prefer 0x80 lightmap, then 0x8000 panning, else Gouraud. ShowFillInfo precedes DrawFlat, otherwise LightMap off (default on), no capability or no BSP data routes both special paths to Gouraud. Backside mode also redirects both, absent cloud redirects panning. Solid world models compose their transform into the view and run normal world passes with front plane distance >0.0001. The translucent tree uses lit Gouraud vertices. Drain panning, lightmaps, Gouraud, flat in order. This changes brightness on doors and fallback geometry.

`recon/renderer/d3d/d3d_init.cpp::d3d_InitDevice (0x1d210)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_InitTextures (0x225c0)` · `recon/renderer/d3d/d3d_draw.cpp::r_SetPolyFunctions (0x19110)` · `recon/renderer/d3d/d3d_draw.cpp::r_StartDrawWorld (0x196e0)` · `recon/renderer/d3d/d3d_draw.cpp::r_EndDrawWorld (0x19760)` · `recon/renderer/common/world_visibility.cpp::r_VLTagPolies (0x40340)` · `recon/renderer/d3d/d3d_worldmodel_queues.cpp::d3d_DrawSolidWorldModels (0x35110)` · `recon/renderer/d3d/d3d_worldmodel_queues.cpp::ours_DrawTranslucentWorldModelTree (0x337a0)` · `recon/renderer/d3d/d3d_init.cpp::d3d_CheckSpecialCards (0x1cd60)`

### W11 · Register lights once per rendered scene

Reset the object light count and lit-poly head each scene. Type 4 reaches the light handler through visibility dispatch (renderer table at 0x4e9a0). With world bounds, leaf-list data and DrawAll off, use block visibility. Otherwise use the BSP prepass. Ordinary collection requires visible bit 1, a different object frame code, a handler, type other than 7 and bit 0x1000 clear. Visible, untagged attachments follow their parent. Tag code is the low WORD of frame ticks. Explicit object-list draws dispatch non-null valid entries directly. DynamicLight (1) off or light flag 0x80 rejects the entire light. Otherwise append the first 40 without 0x20 in encounter order to the model/sprite list **before** testing BSP overlap. Later lights and 0x20 still affect world polygons. Clear recorded polygon links after object draws and screen add. Light selection can change with visibility or traversal order.

`recon/renderer/common/common_draw.cpp::r_InitFrame (0x135c0)` · `recon/renderer/d3d/d3d_draw.cpp::d3d_RenderScene (0x19970)` · `recon/renderer/common/world_visibility.cpp::r_TagVisibleLeaves (0x40720)` · `recon/renderer/common/world_visibility.cpp::r_VLTagPolies (0x40340)` · `recon/renderer/common/world_visibility.cpp::r_CollectLeafObjects (0x3f3f0)` · `recon/renderer/common/world_visibility.cpp::r_DrawBspPrepass (0x3f820)` · `recon/renderer/common/world_visibility.cpp::r_ProcessObjectAttachments (0x3f370)` · `recon/renderer/d3d/d3d_world_light_add.cpp::ours_AddDynamicLightToWorldBsp (0x241d0)` · `recon/renderer/common/common_draw.cpp::r_InitLitPolyList (0x135b0)` · `recon/renderer/common/common_draw.cpp::r_ClearLitPolyList (0x134c0)`

### W14 · Respect light exclusion flags

For the ordinary light handler, 0x80 excludes both targets, 0x20 only the object list. This classification alone determines whether a world-only light may reach a model. W11 and W13 cover the remaining conditions.

`recon/renderer/d3d/d3d_world_light_add.cpp::ours_AddDynamicLightToWorldBsp (0x241d0)`

### W13 · Link world polygons in reverse order

For each accepted W11 light walk the current world draw root, skipping terminal flags &3. Compute `q=((nx*x+ny*y)+nz*z)−planeDist`. Below −r visit only side 0, above r only side 1. Otherwise test this polygon and traverse 0 then 1 (1000-entry pending stack). Form vertex bounds from ±100000 sentinels. Reject any axis gap >r or flag 0x40 with q<0.01. No ray occlusion or nearest-light sort. On first link try to prepend a cleanup record, then independently allocate and prepend a light link. Successful links therefore run newest first. Edge grazing can link a light that hits no texel. This walk does not perform a separate transformed BSP search per moving prop.

`recon/renderer/d3d/d3d_world_light_add.cpp::ours_AddDynamicLightToWorldBsp (0x241d0)` · `recon/renderer/common/common_draw.cpp::r_ClearLitPolyList (0x134c0)`

### W6 · Gate dynamic uploads and fall back

At texture init request video pools of 125, 72, 24 and a system texture each for square sides 4, 8, 16 respectively. On drawing a linked polygon with a cached page take the first side covering both dimensions. No fit or empty pool fails. Copy the static rectangle to system (0,0), lock and build in place with byte pitch. Only a hit triggers loading the pool head, flushing if reused this frame, then rotating successful loads to the tail and binding reciprocal side as UV scale. Use `t/side` from W1. If clipping moved the vertices, rebuild from originals and reclip, otherwise replace UVs. On failure or no hit bind the cached static page, queue flat if that fails. The next draw starts from baked data, so a moving light leaves no trail. A 17×1 map keeps its static lighting.

`recon/renderer/d3d/d3d_texture.cpp::d3d_InitLightmapPages (0x21410)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_BindLightmap (0x220d0)` · `recon/renderer/d3d/d3d_world_lightmap_dualpass.cpp::r_DrawLMDualPass (0xcb80)` · `recon/renderer/d3d/d3d_worldpoly_singlepass.cpp::r_ReallyDrawSinglePassLMPoly (0x37b60)` · `recon/renderer/d3d/d3d_world_lightmap_dualpass.cpp::SetDynamicLightmapUVs (0xca40)` · `recon/renderer/d3d/d3d_world_lightmap_dualpass.cpp::SetVertexBufferLightmapUVs (0xcae0)` · `recon/renderer/d3d/d3d_world_lightmap_dualpass.cpp::BuildDynamicLightmapVertices (0xc780)` · `recon/renderer/d3d/d3d_worldpoly_singlepass.cpp::d3d_UpdateWorldLightmapUVs (0x37830)` · `recon/renderer/d3d/d3d_bsp_segment_query.cpp::r_BindCachedLightmap (0xc6c0)`

### W7 · Walk texels and handle hard lights

For each polygon link in list order set `f=1/sqrt(dot(axis,axis))`, step vector `axis*(f*20*f)` separately for U,V. Let `p=origin−lightPosition`. For each step h sample squared lengths at p, p+h, (p+h)+h. First increment is s1−s0, second is (s2−s1)−(s1−s0). Start at s0, add V increments per row and U increments per column, increasing each increment by its second difference after use. Reset the initial U increment every row, with no cross term. Only `d² < radius²` hits. FastLight (0) or bit 0x10 overwrites hits with RGB565 high bits of the light, no falloff. Copy misses. Each next link reads the previous output. Return true for any hit even if colour is unchanged. With no links copy width×height×2 contiguous bytes and return false. Hard discs and overlap order are visible.

`recon/renderer/d3d/d3d_dynamic_lightmap.cpp::d3d_BuildLightmap (0x361f0)`

### W8 · Accumulate signed, quantised world light

Before r_InitFrame refreshes cvars, on first render or changed LightSaturate (1), build 64 integers `T[i]=trunc(min(1,LightSaturate*(i*(1/63)))*65536)`. No lower clamp. A cvar changed only by the ensuing read affects the next rebuild. For each soft W7 hit use `i=trunc((1−d²*(1/r²))*63)`. For byte C add the signed high DWORD of `T[i] * ((2*C−255)*65536)` to each channel unpacked as `(R5<<3,G6<<2,B5<<3)`. This floors negative products. Lookup at **255+sum** in a WORD bank containing 256 zeros, 0..255, then 256 copies of 255. In range this is `clamp(sum−1,0,255)`. Repack by discarding 3,2,3 low bits **after each light**. This can darken channels even in the outer zero-weight bin. Preserve signed arithmetic and ordering. The code assumes valid indices.

`recon/renderer/d3d/d3d_draw.cpp::d3d_RenderScene (0x19970)` · `recon/renderer/d3d/d3d_dynamic_lightmap.cpp::r_InitSaturateTable (0x369d0)` · `recon/renderer/d3d/d3d_dynamic_lightmap.cpp::d3d_InitLightmapStuff (0x36970)` · `recon/renderer/d3d/d3d_dynamic_lightmap.cpp::d3d_BuildLightmap (0x361f0)` · `recon/renderer/common/common_draw.cpp::r_InitFrame (0x135c0)`

### W9 · Light the original Gouraud vertices

Per Gouraud draw seed the vertex RGB through the frame byte maps (P2), alpha 255 on the ordinary world path. Before projection and clipping, for each link skip absolute plane distance ≥r. Iterate the polygon’s own vertex count, ignoring the helper count argument. At d²<r² add `trunc((1−sqrt(d²)*(1/r))*(2*C−255))` and clamp each channel to 0..255 after each link. No 0.7 or hard replacement here. Panning and translucent world geometry use this family too. A small light inside a large triangle can miss every vertex.

`recon/renderer/d3d/d3d_world_gouraud.cpp::r_DrawTexturedGouraudWorldPoly (0x22ae0)` · `recon/renderer/d3d/d3d_clippoly.cpp::d3d_ApplyGouraudPolyLights (0x9000)` · `recon/renderer/d3d/d3d_worldpoly_singlepass.cpp::d3d_ApplyWorldPolyLights (0x378d0)` · `recon/renderer/d3d/d3d_worldmodel_queues.cpp::ours_DrawTranslucentWorldModelTree (0x337a0)` · `recon/renderer/d3d/d3d_worldpoly_singlepass.cpp::r_DrawSinglePassPanningPoly (0x3c3f0)`

### W10 · Pan a cloud texture across lit surfaces

For 0x8000 surfaces with a cloud texture, per draw use `(worldX+offsetX)*(stageUScale/scaleX)` and corresponding Z/V. Apply frame-scaled vertex light and linked Gouraud additions. Dual pass draws the cloud first then queues the base in the lightmap batches. Single pass defers panning polygons, binds cloud on the lightmap stage and uses these coordinates alongside base UVs. The moving pattern can cross otherwise static terrain.

`recon/renderer/d3d/d3d_draw.cpp::r_SetPolyFunctions (0x19110)` · `recon/renderer/d3d/d3d_panning_sky.cpp::r_DrawPanningSkyPolies (0x9430)` · `recon/renderer/d3d/d3d_panning_sky.cpp::ours_DrawQueuedPanningSkyPoly (0x95a0)` · `recon/renderer/d3d/d3d_world_dispatch.cpp::r_UpdatePanningSkyUV (0xabc0)` · `recon/renderer/d3d/d3d_world_dispatch.cpp::r_DrawSinglePassLMPolies (0x3da30)` · `recon/renderer/d3d/d3d_worldpoly_singlepass.cpp::r_DrawSinglePassPanningPoly (0x3c3f0)` · `recon/renderer/d3d/d3d_worldpoly_singlepass.cpp::d3d_ApplyWorldPolyLights (0x378d0)`

### W5 · Composite lightmaps in the selected order

Dual pass draws the lightmap fan first with packed frame scale, queues its geometry, then draws white-diffuse base texture batches. For ordinary textures the blend factors are ZERO,SRCCOLOR with Saturate=0 or DESTCOLOR,SRCCOLOR with Saturate nonzero. Thus for incoming base B and stored destination D the ideal RGB is `B*D` or `2*B*D` before target clamping. D has already passed through device fog and framebuffer precision. LightmapsOnly drops queued textures. The batch flush restores alpha enable, leaving factor state. Single pass instead modulates stage 0 base by diffuse, then stage 1 lightmap by current, or selects stage 1 alone for LightmapsOnly. No Saturate doubling here. Disable stage 1 and restore stage 0 modulation afterwards. W12 covers fullbrights.

`recon/renderer/d3d/d3d_world_lightmap_dualpass.cpp::r_DrawLMDualPass (0xcb80)` · `recon/renderer/d3d/d3d_world_lightmap_dualpass.cpp::CopyLightmapVertices (0xc740)` · `recon/renderer/d3d/d3d_draw.cpp::r_EndDrawWorld (0x19760)` · `recon/renderer/d3d/d3d_world_cached.cpp::r_DrawLMPolies (0xfb40)` · `recon/renderer/d3d/d3d_world_cached.cpp::r_DrawCachedWorldTextureBatches (0xe2b0)` · `recon/renderer/d3d/d3d_world_cached.cpp::r_DrawCachedWorldTextureBatch (0xe680)` · `recon/renderer/d3d/d3d_world_dispatch.cpp::d3d_SetLightmapStageStates (0x3e0a0)` · `recon/renderer/d3d/d3d_worldpoly_singlepass.cpp::r_ReallyDrawSinglePassLMPoly (0x37b60)` · `recon/renderer/d3d/d3d_world_dispatch.cpp::r_UnsetSinglePassLMStates (0x3e190)`

### W12 · Draw world fullbrights

Fullbrite comes from the bound texture (P4). Dual-pass batches defer these textures, then use SRCALPHA,SRCCOLOR instead of the ordinary W5 factors, i.e. `B*alpha + D*B`. Single pass keeps successful or deferred fullbrite queues and replays base fans with packed scale, alpha blending enabled and stage 1 disabled, then restores the stage and disables blending. In normal Gouraud draws with alpha support, set SRCALPHA,ONE, draw lit, turn enabled fog off, redraw white diffuse with blending, turn blending off and restore fog. No Gouraud replay in backside mode. InvertHack (0) selects MODULATEALPHA_ADDCOLOR around Gouraud and leaves SELECTARG1. These paths make individual texels shine in the dark.

`recon/renderer/d3d/d3d_draw.cpp::r_StartDrawWorld (0x196e0)` · `recon/renderer/d3d/d3d_draw.cpp::r_EndDrawWorld (0x19760)` · `recon/renderer/d3d/d3d_lightadd.cpp::d3d_SetLightAddStates (0x240e0)` · `recon/renderer/d3d/d3d_lightadd.cpp::d3d_UnsetLightAddStates (0x24130)` · `recon/renderer/d3d/d3d_world_gouraud.cpp::r_DrawTexturedGouraudWorldPoly (0x22ae0)` · `recon/renderer/d3d/d3d_world_cached.cpp::r_DrawCachedWorldTextureBatches (0xe2b0)` · `recon/renderer/d3d/d3d_world_dispatch.cpp::r_DrawSinglePassLMPolies (0x3da30)` · `recon/renderer/d3d/d3d_worldpoly_singlepass.cpp::r_DrawFullbriteBasePoly (0x3b0a0)` · `recon/renderer/d3d/d3d_texture.cpp::d3d_IsTextureFullbrite (0x22400)`

## Model and object light

### M1 · Build ambient and static RGB at load

At w_LoadWorld, start ambient at zero. ParseFind AmbientLight with four tokens, atof the three channels, clamp to 0..255 and truncate to bytes. Fill an X-fastest RGB table (four bytes per sample) over main BSP bounds expanded by 300 on each side. Per axis use `start=min−300`, block size LightTableRes (350 world units in recon/engine/DE/Shared/engine_vars.cpp:70), `inv=1/block`, `dim=trunc(((max+300)−start)*inv)+1`, replace zero by one. Process Light, DirLight and ObjectLight in stream order. Default radius and colour zero, LightObjects true. Read typed Pos, LightRadius, LightColor or InnerColor (last matching colour wins), LightObjects. Skip if false. Valid data must supply Pos. **DirLight uses the same radial rule**. No FOV, rotation, BrightScale, OuterColor or ClipLight term. Per axis truncate `((pos±r)−start)*inv`, clamp to 0..dim−1, lower to upper if inverted. Loop x,y,z inclusively. For each `pt=index*block+start` strictly inside r², store `trunc(clamp(old + C*(1−sqrt(d²)/r),0,255))` per channel after each light. This coarse bake smooths illumination across walls and can miss tiny sources altogether.

`recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorld (0x195c0)` · `recon/engine/units/parse_world_info/parse_world_info.cpp::ParseAmbientLight (0x43040)` · `recon/engine/DE/Common/World/de_mainworld.cpp::w_CreateLightTable (0x1b1a0)` · `recon/engine/DE/Common/World/de_mainworld.cpp::w_InitLightTableFromLightObjects (0x1b380)` · `recon/engine/DE/Common/World/de_mainworld.cpp::w_LightLightTable (0x1b780)`

### M2 · Sample static light at the object origin

Each lit model or sprite samples main world +0x2c at object position, independent of vertex, bone and eye. Set `u=(position−start)*inv`. Base indices are trunc(u) clamped to 0..dim−1, fractions are `u−floor(u)` from the unclamped values. Fetch eight neighbouring byte RGB records with strides 1, X, X×Y. Interpolate Y, then X, then Z using `low*(1−f)+high*f` with separate products and sums. Truncate final channels to bytes. No independent +1 neighbour clamp. The margin is important. A missing main world gives models zero grid colour. Movement changes the whole object’s shade continuously except for byte steps.

`recon/renderer/d3d/d3d_model_core.cpp::w_GetLightVal (0xfde0)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_SetupModelFrameState (0x10840)` · `recon/renderer/common/drawsprite.cpp::r_SpriteColor (0x2e4c0)`

### M3 · Accumulate dynamic model and sprite RGB

On each lit object start D at zero. LightModels (1) off returns zero. For W11 entries in forward order, with d² strictly less than r² at the object position, compute `p=(1−float(sqrt(d²))/r)*0.7`. Accumulate `D += (C−(255−C))*p` per channel as float. No per-light clamp, normal, cone, 0x10 hard path or 0x40 facing test. A centred red light contributes (178.5,−178.5,−178.5) before later clamping. The same object shade follows the model through animation.

`recon/renderer/common/3d_ops.cpp::d3d_CalcLightAdd (0x12d40)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_SetupModelFrameState (0x10840)` · `recon/renderer/common/drawsprite.cpp::r_SpriteColor (0x2e4c0)`

### M4 · Compose model base and directional range

ModelAdd and ModelDirAdd commands take RGB numbers via atof and clamp each to 0..250. cm_Render copies them to scene +0x1c and +0x28. For each model retain object alpha. Start A with object RGB, or zero when M8 tint applies, then add ModelAdd. For lit objects set `A=clamp((A+D)*S,0,255)` with D from M3 and global scale S. Invoke the scene hook if present with object, object flags, flags initially 1 and a pointer to A. Use the resulting A without another clamp. Compute `H=min((grid+ModelDirAdd)*S,255−A)` per channel, then apply M7. TextureModels (1), hook flag bit 0 and a bound skin govern skin use. The hook can redirect colour or remove the texture. Clamping before adding directional light matters in bright scenes.

`recon/engine/units/engine_avp2/consolecommands.cpp::con_ModelAdd (0x16e00)` · `recon/engine/units/engine_avp2/consolecommands.cpp::con_ModelDirAdd (0x16f00)` · `recon/engine/units/managers/ClientMgr.cpp::cm_Render (0xfb40)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_DrawModelBody (0x11230)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_SetupModelFrameState (0x10840)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_InvokeModelHook_010630 (0x10630)` · `recon/renderer/d3d/d3d_model_backend.cpp::ours_DrawModelMeshes (0x29190)`

### M5 · Keep the NOLIGHT directional range

On flag 0x200, skip M3, M2, ModelDirAdd and cloud. Use the same initial object-or-zero plus ModelAdd, then `A=clamp(A*S,0,255)`, invoke the hook and set `H=(255−A)*S`. Return to the usual vertex palette. An unlit dark model can still have a normal-dependent highlight. At S=1 and A=0 the middle entry is 127.5 before rounding.

`recon/renderer/d3d/d3d_model_core.cpp::ours_SetupModelFrameState (0x10840)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_InvokeModelHook_010630 (0x10630)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_ModelHookDispatch (0x10e70)`

### M6 · Quantise directional lighting per node and vertex

Each model preframe normalises (0,−2,−1). Negate it, transform by inverse-view 3×3 then each transposed node pose 3×3. Build the object transform and negate its third column. With any low-six clip bit, use the pose blended with view×object, otherwise the pose blended with inverse-view×object. For magnitude <0.0001 or >10000 use (1,0,0), otherwise normalise. Round each component×1024 to integer. Per model fill only 16 entries, starting at A and repeatedly adding H×0.0625 **after** storing rounded RGB bytes and object alpha. For each vertex dot the signed byte normal with its node’s integer direction and select `(dot+0x20000)>>14`. No index clamp or populated entry 16. Zero dot selects 8, the highest usual entry gets 15/16 of H. The retail dispatch has no flag 0x08 flat-light shortcut or independent 2× multiplier. Faces retain stepped lighting even when no nearby sources are selected.

`recon/renderer/d3d/d3d_model_core.cpp::d3d_ModelPreFrame (0x12840)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_DrawModelBody (0x11230)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_ModelHookDispatch (0x10e70)` · `recon/renderer/common/transform.cpp::d3d_SetupTransformation (0xad10)` · `recon/renderer/d3d/d3d_model_pose.cpp::ours_BlendModelPose (0x3e710)`

### M7 · Modulate the model range under clouds

After frame init on a changed cloud texture pointer, discard the old field. For a valid mip 0 use byte `floor((paletteR+G+B)/3)` per index, dimensions and masks size−1. For a lit model after headroom limiting, require CloudMapLight (1), data and world BSP. Query 200 units straight down from object position. Require a hit surface with 0x8000. Truncate `(offsetX+x)/scaleX` and `(offsetZ+z)/scaleZ`, bitwise AND each with its mask. Multiply H only by `clamp((objectY−hitY)*0.0025 + grey/255,0.2,1)`. A shadow fades as the model rises, and missing hits leave it unchanged.

`recon/renderer/d3d/d3d_draw.cpp::d3d_RenderScene (0x19970)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_ModulateModelLightFromCloud_010680 (0x10680)` · `recon/renderer/d3d/d3d_bsp_segment_query.cpp::ours_QueryWorldNode_00c390 (0xc390)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_SetupModelFrameState (0x10840)`

### M8 · Replay opaque model tint

TintModels (1), model flags &4 and object alpha exactly 255 select zero initial RGB in M4. After the ordinary triangle batch, only if no fullbrite decal, right-shift each diffuse channel by the object channel’s bucket. Thresholds ≥253, ≥126, ≥62, ≥30 and lower give shifts 0,1,2,3,7 respectively. Keep alpha. Enable blending, draw the shifted batch again and disable blending. Solid queue factors are SRCALPHA,INVSRCALPHA. The steps produce discrete tint levels and changing alpha to 254 takes the other path.

`recon/renderer/d3d/d3d_model_core.cpp::ours_DrawModelBody (0x11230)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_SetupModelFrameState (0x10840)` · `recon/renderer/d3d/d3d_model_draw.cpp::ours_ColorChannelShift (0x5210)` · `recon/renderer/d3d/d3d_model_draw.cpp::ours_ModelFallback_01000 (0x1000)` · `recon/renderer/d3d/d3d_model_draw.cpp::ours_ModelFallback_026d0 (0x26d0)` · `recon/renderer/d3d/d3d_model_draw.cpp::ours_ModelMeshSubmit_05250 (0x5250)` · `recon/renderer/d3d/d3d_drawqueues.cpp::d3d_DrawSolidModels (0x29c10)`

### M9 · Replay model fullbright masks

During normal mesh binding, require Z-buffer HSR, ModelFullbrite (1), a bound fullbrite texture and alpha blending initially off. ShowFullbriteModels (0) cancels the replay and unbinds the texture if eligible. Otherwise after the first batch set DECAL, enable alpha blending, disable active fog and draw again. Restore MODULATEALPHA, disable blending and restore fog. This takes precedence over M8 and preserves bright markings in mist. The mixed environment path passes decal=false.

`recon/renderer/d3d/d3d_model_backend.cpp::ours_DrawModelMeshes (0x29190)` · `recon/renderer/d3d/d3d_model_backend.cpp::ours_ReadModelState27 (0x29b50)` · `recon/renderer/d3d/d3d_drawqueues.cpp::d3d_DrawSolidModels (0x29c10)` · `recon/renderer/d3d/d3d_model_draw.cpp::ours_ModelMeshSubmit_05250 (0x5250)` · `recon/renderer/d3d/d3d_model_draw.cpp::ours_ModelFallback_01000 (0x1000)` · `recon/renderer/d3d/d3d_model_draw.cpp::ours_ModelFallback_026d0 (0x26d0)`

### M10 · Layer the environment map

Per scene before cvar refresh set offsets `0.5+EnvPanSpeed*(cameraX,cameraZ)` and both scales `(1/254)/EnvScale` (defaults .0005 and 1, no zero guard). Generate UVs when an environment texture exists, EnvMapEnable and either EnvMapAll or model bit 0x20 are set. Both switches default off. Transform signed normals through pose A and use XY×scale plus offset. Mesh submission tests EnvMapAll and texture directly first, drawing only the environment even though generation checks Enable separately. Otherwise feature mode draws environment then skin with SRCALPHA,INVSRCALPHA and restores saved blend enable. Reflections scroll with camera position.

`recon/renderer/d3d/d3d_draw.cpp::d3d_RenderScene (0x19970)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_DrawModelBody (0x11230)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_ModelHookTarget_10de0 (0x10de0)` · `recon/renderer/d3d/d3d_model_backend.cpp::ours_DrawModelMeshes (0x29190)`

### M11 · Project model shadow darkness

After meshes, hook object flag 2 requests shadows. Require device shadows and positive MaxModelShadows (1), at most 3. Preframe directions are normalised (0,−1,−1), (−2,−2,−2), (2,−2,−1). Probe vertically down 3000 from object for each, regardless of direction, reject camera distance >1500 or normal.y ≤0.7. For accepted planes project via `(n·d)I−d*nᵀ`, translation d×planeDist, homogeneous denominator n·d. Add ShadowLodOffset (100) clamped to [0,limitB0]. Draw visible projected geometry with black and alpha `trunc(min(110,(1000−min(distance,1000))*.001*255))`, untextured, fog off, SRCALPHA,INVSRCALPHA, Z writes on. Restore captured states. Opacity is zero from 1000 even within probe range. The depth bias starts at −ShadowZRange (default 17 in magnitude), with step `ShadowZRange/((faceCount*3)>>2)` on emitted faces. Retain the original geometry paths for clipping.

`recon/renderer/d3d/d3d_model_core.cpp::d3d_ModelPreFrame (0x12840)` · `recon/renderer/d3d/d3d_model_backend.cpp::ours_DrawModelMeshes (0x29190)` · `recon/renderer/d3d/d3d_model_backend.cpp::ours_ModelAuxiliary_28444 (0x28440)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_ModelShadowProbe_126d0 (0x126d0)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_ModelShadowBuildPlane_12740 (0x12740)` · `recon/renderer/d3d/d3d_model_pose.cpp::ours_BlendModelPose (0x3e710)` · `recon/renderer/d3d/d3d_bsp_segment_query.cpp::ours_QueryWorldNode_00c390 (0xc390)` · `recon/renderer/d3d/d3d_model_shadow_geometry.cpp::ours_ModelShadowGeometry_06d10 (0x6d10)` · `recon/renderer/d3d/d3d_model_shadow_no_clip.cpp::ours_ModelShadowNoClip_08990 (0x8990)`

## Fog

### F1 · Set and cache linear fog

Initial state is linear mode, disabled. At cvar refresh with a device, force FogEnable off without FOGTABLE capability or for exactly equal near/far. Reversed and negative ranges pass this test. Defaults off, RGB (255,255,255), near 0 and far 2000. Update on invalid cache, changed enable or integer RGB, or absolute endpoint difference >0.001 from cached. Divide RGB by 255, pack D3DRGB, choose NONE for CoolFog else LINEAR, send original float endpoints and enable. Cache check omits CoolFog itself. Derived channel values are `(normalized−0.5)*2*255` and range is far−near. Fog colour is independent of S. Ideal linear visibility is `clamp((far−z)/(far−near),0,1)` with colour mixed toward fog as visibility falls. Device depth interpretation and rounding are driver-dependent. The dual-pass world does not turn fog off between its two draws.

`recon/renderer/d3d/d3d_init.cpp::d3d_SetDefaultRenderStates (0x1c9e0)` · `recon/renderer/common/common_draw.cpp::r_InitFrame (0x135c0)` · `recon/renderer/common/common_stuff.cpp::d3d_ReadConsoleVariables (0x16590)` · `recon/renderer/d3d/d3d_extra_consolevars.cpp::d3d_ReadExtraConsoleVariables (0x1bcf0)` · `recon/renderer/d3d/d3d_world_lightmap_dualpass.cpp::r_DrawLMDualPass (0xcb80)` · `recon/renderer/d3d/d3d_world_cached.cpp::r_DrawCachedWorldTextureBatches (0xe2b0)`

### F2 · Swap the sky range

At sky-object entry disable Z writes and test, install SkyFogNearZ and SkyFogFarZ (0,2000) directly, and disable stage 1. Inherit fog enable and colour. Draw visible sky objects in scene order with translucency switches. On exit disable any remaining blending, restore Z, writes, world fog endpoints and stage 1. This function has no SkyFog boolean or separate near/far validity check. The sky can have different haze at the horizon.

`recon/renderer/d3d/d3d_sky_objects.cpp::ours_DrawSkyObjects (0x1b9c0)` · `recon/renderer/d3d/d3d_drawstate.cpp::d3d_SetTranslucentObjectStates (0x16880)` · `recon/renderer/d3d/d3d_drawstate.cpp::d3d_UnsetTranslucentObjectStates (0x16910)`

### F3 · Compute CoolFog without changing model opacity

At world load initialise the main +8 byte table to 255 over BSP bounds padded ±300, dimensions `trunc(span/400)+1`. CoolFog defaults off. When on, use `(position−min)*.0025`, truncated base coordinates without bounds clamp, original floor fractions, eight bytes, Y then X then Z interpolation and truncated byte result. At frame init set bias `floor((255−sample(camera))/4)`. Model setup stores `max(0,sample(object)−bias)` in scratch alpha. **Retail mesh submission ignores argument three and uses the empty d3d_CopyNoExtra.** There is no demonstrated transfer of that scratch byte to model diffuse opacity or specular. Sprites do copy the unbiased sample into specular alpha, 255 when off. The initialized field gives zero bias and full visibility in exact arithmetic. No changing fog-volume field is assumed.

`recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorld (0x195c0)` · `recon/engine/DE/Common/World/de_mainworld.cpp::w_InitFogTable (0x1b080)` · `recon/renderer/common/common_draw.cpp::r_InitFrame (0x135c0)` · `recon/renderer/common/3d_ops.cpp::ours_SampleModelFogAlpha (0x12e60)` · `recon/renderer/d3d/d3d_model_core.cpp::ours_DrawModelBody (0x11230)` · `recon/renderer/d3d/d3d_model_backend.cpp::ours_DrawModelMeshes (0x29190)` · `recon/renderer/d3d/d3d_model_draw.cpp::ours_ModelMeshSubmit_05250 (0x5250)` · `recon/renderer/d3d/d3d_model_draw.cpp::d3d_CopyNoExtra (0x5200)` · `recon/renderer/common/drawsprite.cpp::r_DrawSprite (0x307b0)` · `recon/renderer/common/drawsprite.cpp::r_DrawRotatableSprite (0x2e7f0)`

### F4 · Keep line systems clear of fog

While drawing line systems, temporarily turn active fog off and back on. Tracers can remain distinct against distant haze. This comparison concerns fog only.

`recon/renderer/d3d/d3d_line_systems.cpp::d3d_DrawLineSystems (0x24830)`

## Sprites, particles and additive passes

### S1 · Shade sprites at their origin

At sprite draw keep object alpha. NOLIGHT uses byte(round(object RGB×S)) without an explicit clamp. Otherwise round `clamp(object RGB*S + grid + D,0,255)` and use the same bytes across the quad. Only the object term receives S. The grid is dereferenced directly on the lit path. A dimmed view can retain illumination on sprites.

`recon/renderer/common/drawsprite.cpp::r_SpriteColor (0x2e4c0)` · `recon/renderer/common/drawsprite.cpp::r_DrawSprite (0x307b0)` · `recon/renderer/common/drawsprite.cpp::r_DrawRotatableSprite (0x2e7f0)` · `recon/renderer/common/3d_ops.cpp::d3d_CalcLightAdd (0x12d40)` · `recon/renderer/d3d/d3d_model_core.cpp::w_GetLightVal (0xfde0)`

### S2 · Grow billboard glow with depth

After sphere visibility (radius max(scaleX,scaleY)×362.038666) choose rotatable or billboard. Billboard rejects view z≤7. Half sizes are bound texture dimensions×object XY scale×respective FOV scale. FLAG_GLOWSPRITE multiplies both by `0.1+1.9*clamp((z−10)*0.0020408162,0,1)` before clipping. Roughly 0.1× through 10 and 2× at 500. Billboard UVs inset two texels per edge. Rotatable sprites lack this growth. Draw regular list before no-Z list, disabling depth for the latter and restoring it. Glow changes projected size without selecting an additive blend.

`recon/renderer/common/drawsprite.cpp::r_DrawSprite (0x307b0)` · `recon/renderer/common/drawsprite.cpp::r_DrawRotatableSprite (0x2e7f0)` · `recon/renderer/d3d/d3d_objectqueues.cpp::d3d_ProcessSprite (0x305b0)` · `recon/renderer/common/drawsprite.cpp::d3d_DrawSprites (0x30630)`

### S3 · Order lit and translucent passes

After ordinary world drawing flush solid models, solid world models and solid polygrids. Enable blending, disable depth writes and select SRCALPHA,INVSRCALPHA. Draw translucent models, particles, translucent polygrids, lines, translucent world models, then sprites. Disable blending and re-enable writes before the camera flash. Type ordering affects overlapping smoke, windows and glowing sprites.

`recon/renderer/d3d/d3d_draw.cpp::d3d_RenderScene (0x19970)` · `recon/renderer/common/drawobjects.cpp::d3d_FlushObjectQueues (0x29d80)` · `recon/renderer/d3d/d3d_drawstate.cpp::d3d_SetTranslucentObjectStates (0x16880)` · `recon/renderer/d3d/d3d_drawstate.cpp::d3d_UnsetTranslucentObjectStates (0x16910)` · `recon/renderer/common/drawsprite.cpp::d3d_DrawSprites (0x30630)`

### S4 · Scale particle colour before packing

Each system draw uses `V=objectByte*(S*(1/255))`. In batches of 128 then remainder, mode 1 accepts centres strictly between near/far and within −z<x,y<z. Pack round(V×particleRGB) by shifts 16,8,0 and OR with system alpha<<24 without a per-channel saturation step. No grid or dynamic term. System flag 2 can query 200 downward and issue mode 2 with zero scales, but the batch only emits mode 1. This path does not draw a second black quad.

`recon/renderer/common/common_draw.cpp::r_InitFrame (0x135c0)` · `recon/renderer/d3d/d3d_particle_driver.cpp::d3d_DrawParticleSystem (0xaef0)` · `recon/renderer/d3d/d3d_particle_driver.cpp::ours_DrawParticleBatch (0xbd00)`

### S5 · Add camera colour across the viewport

SetCameraLightAdd rejects null or non-camera handles and otherwise copies RGB without clamping. After the object flush, before clearing light links, require drawing enabled, LightAddPoly (1) and ONE support for both blend factors. Skip only when all three components are <0.001. Convert each `byte(trunc(add*255))`, unbind texture, disable active fog, Z test and writes. Add two triangles covering the scene rectangle with ONE,ONE. Disable blending, restore configured Z, writes and fog. A value at threshold can draw but truncate to zero. This flash can brighten even black pixels.

`recon/engine/units/clientde_impl/clientde_impl.cpp::ci_SetCameraLightAdd (0xa170)` · `recon/engine/units/managers/ClientMgr.cpp::cm_Render (0xfb40)` · `recon/renderer/d3d/d3d_init.cpp::d3d_InitDevice (0x1d210)` · `recon/renderer/d3d/d3d_draw.cpp::d3d_RenderScene (0x19970)` · `recon/renderer/d3d/d3d_draw.cpp::r_DrawLightAddPoly (0x192b0)`

## OpenBlood2 divergences

**38 differences** across 41 rules, with 24 divergent implementations, 14 missing behaviours and 3 equivalent subrules. The ranking estimates how often a player sees the effect and how much it changes the image. It is not a measured frequency. Equivalent rows are last and apply only to the named operation. Missing means the inspected rendering path has no corresponding operation. Paths are relative to OpenBlood2. The baseline uses the world and sprite shaders. Enhanced variants are called out where relevant.

### High impact

**01 · W8 · Accumulate signed, quantised world light** (divergent)  
`src/engine/shaders/world.frag.hlsl::illumination` · `src/engine/shaders/world.frag.hlsl::effectLight` · `src/engine/shaders/pbr.frag.hlsl::main`

Adds nonnegative normalized RGB with linear distance falloff after filtering, so coloured lights cannot subtract other channels and the pool shape is wrong. Port r_InitSaturateTable, d3d_InitLightmapStuff and d3d_BuildLightmap before texture filtering. Keep the 255 lookup offset.

**02 · M6 · Quantise directional lighting per node and vertex** (divergent)  
`src/app/model_lighting.cpp::ModelLighting::apply` · `src/engine/shaders/skinned.vert.hlsl::main` · `src/engine/shaders/world.frag.hlsl::modelLight` · `src/engine/shaders/pbr.frag.hlsl::originalModelLight`

Without FLAG_MODELGOURAUDSHADE it folds sources into ambient. Otherwise uses up to four world-space Lambert terms, optionally per pixel, and a 2× scale. Port d3d_ModelPreFrame, r_TransformLightDirs inside ours_DrawModelBody, and ours_ModelHookDispatch. Keep signed normal bytes and integer palette selection before interpolation.

**03 · M1 · Build ambient and static RGB at load** (divergent)  
`src/app/model_lighting.cpp::world_info_ambient` · `src/app/model_lighting.cpp::ModelLighting::build` · `src/app/model_lighting.cpp::ModelLighting::sample` · `src/engine/world_lights.cpp::world_static_lights` · `src/engine/world_lights.cpp::static_light_at` · `src/engine/light_grid.cpp::build_light_grid`

Rejects out-of-range ambient, keeps fractions, scales light by BrightScale, applies cones and optional WorldShade occlusion, ranks sources at a centre and retains four plus remainder. The separate light grid bins light lists. Port ParseAmbientLight, w_CreateLightTable, w_InitLightTableFromLightObjects and w_LightLightTable. Build once from the original world bounds and object order.

**04 · W1 · Read the authored lightmap origin** (divergent)  
`src/engine/world.cpp::read_lightmaps` · `src/engine/world_view.cpp::lightmap_origin` · `src/engine/world_view.cpp::WorldMesh::build`

Searches the opaque tail for a size and consistent extents, then fits projected minima to a 20-unit grid with ±20 alternatives and .01 tolerance. Fitted coordinates can shift a whole patch. Port w_ReadClientData and the UV loop in d3d_AssignWorldPolyLightmap. Retain the float3 for dynamic samples too.

**05 · P3 · Quantise palette brightness at upload** (divergent)  
`src/engine/texture.cpp::read_texture` · `src/engine/gpu_registry.cpp::GpuRegistry::sampler`

Expands the palette’s three bytes directly to RGBA8 without the native lift or device format reduction. Port d3d_GetPaletteData with d3d_CalcShift and format selection before filtering. Keep ColorScale separate from Gamma and Saturate.

**06 · W5 · Composite lightmaps in the selected order** (divergent)  
`src/engine/world_renderer.cpp::WorldRenderer::encode` · `src/engine/shaders/world.frag.hlsl::illumination` · `src/engine/shaders/world.frag.hlsl::main` · `src/engine/shaders/pbr.frag.hlsl::main`

Supplies fixed world_saturate_scale=2, sums baked×(1−shadow) and dynamic, upper-clamps to 1, doubles, then applies albedo, scene colour and fog. Matches the ideal ordinary doubled product only in restricted conditions. Implement r_DrawCachedWorldTextureBatches and d3d_SetLightmapStageStates separately. Honour actual config and preserve intermediate precision and fog.

**07 · W6 · Gate dynamic uploads and fall back** (missing)  
`src/engine/world_renderer.cpp::WorldRenderer::encode` · `src/engine/shaders/world.frag.hlsl::illumination`

Samples the immutable atlas and adds fragment light even on oversized maps. Port d3d_BindLightmap with per-draw scratch tiles and the same size, hit and fallback decisions. Preserve clipped UV interpolation.

**08 · M3 · Accumulate dynamic model and sprite RGB** (divergent)  
`src/engine/model_renderer.cpp::ModelRenderer::record` · `src/engine/shaders/world.frag.hlsl::illumination` · `src/engine/shaders/world.frag.hlsl::effectLight` · `src/engine/world_renderer.cpp::WorldRenderer::encode`

Opaque non-close draws can get positive per-fragment FX and a separate radial light. Sprite alpha draws skip this selection. Port d3d_CalcLightAdd once per eligible object from the shared list and remove the duplicate fragment term for these paths.

**09 · W9 · Light the original Gouraud vertices** (divergent)  
`src/engine/world_view.cpp::WorldMesh::build` · `src/engine/world_renderer.cpp::WorldRenderer::encode` · `src/engine/shaders/world.frag.hlsl::illumination`

Interpolates float RGB then adds radial light on opaque fragments. Translucent draws omit that selection. Port r_DrawTexturedGouraudWorldPoly and d3d_ApplyGouraudPolyLights (inline body in recon/renderer/include/d3d_gouraud_lights.h) to a pre-clip vertex step.

**10 · W7 · Walk texels and handle hard lights** (missing)  
`src/engine/shaders/world.frag.hlsl::effectLight` · `src/engine/shaders/world.frag.hlsl::illumination`

Evaluates smooth Euclidean distance at each fragment and has no hard replacement branch. Port d3d_BuildLightmap’s recurrence and ordered overwrite to CPU or a tile kernel. Avoid analytic recomputation at threshold pixels.

**11 · M4 · Compose model base and directional range** (divergent)  
`src/game/client_replication.cpp::capture_client_objects` · `src/app/model_lighting.cpp::ModelLighting::apply` · `src/engine/model_renderer.cpp::ModelRenderer::record`

Copies truncated server variables, uses only ModelAdd in normalized ambient, records ModelDirAdd in stats, and special-cases night goggles as a green untextured override. Port ours_SetupModelFrameState and ours_InvokeModelHook_010630 with both command clamps. Apply hook changes before computing headroom.

**12 · W11 · Register lights once per rendered scene** (divergent)  
`src/game/local_effects.cpp::LocalEffects::publish` · `src/engine/scene_effects.cpp::select_effect_lights` · `src/engine/model_renderer.cpp::ModelRenderer::record`

Ranks valid candidates per draw by peak RGB times linear falloff to bounds, stable for ties, limited by budget and 32 desktop or 12 mobile. Zero brightness is discarded, losing dark lights. Build one frame list in native visibility order, port ours_AddDynamicLightToWorldBsp and keep world links separate.

**13 · W13 · Link world polygons in reverse order** (divergent)  
`src/engine/scene_effects.cpp::select_effect_lights` · `src/engine/shaders/world.frag.hlsl::effectLight`

Tests whole draw bounds and uses a fragment normal dot ≤0 for 0x40. Reuse the native plane, gap, threshold and prepend logic before building tiles or vertex colours. Do not rank the resulting links.

**14 · M5 · Keep the NOLIGHT directional range** (divergent)  
`src/app/model_lighting.cpp::ModelLighting::apply` · `src/engine/model_renderer.cpp::ModelRenderer::record`

Uses clamped record colour as constant ambient and exits, with fragment effects separately controlled by draw style. Port the 0x200 branch in ours_SetupModelFrameState and still run M6. Disable dynamic light for this branch.

**15 · S1 · Shade sprites at their origin** (divergent)  
`src/engine/sprite_view.cpp::SpriteView::add_frame` · `src/engine/world_renderer.cpp::WorldRenderer::encode` · `src/engine/shaders/sprite.frag.hlsl::main`

Uses supplied normalized colour on the corners and scene colour after texture multiplication. Port r_SpriteColor for ordinary and rotatable sprites and avoid scaling grid and dynamic terms twice.

### Medium impact

**16 · F1 · Set and cache linear fog** (divergent)  
`src/game/local_effects.cpp::LocalEffects::publish` · `src/client/effect_scene.cpp::gather_scene_effects` · `src/app/scene_presenter.cpp::ScenePresenter::record_view` · `src/engine/shaders/world.frag.hlsl::fogAmount` · `src/engine/shaders/world.frag.hlsl::fogged`

Truncates endpoints and channels, rejects far≤near, clamps RGB, permits visible volume override and multiplies fog colour by scene scale/fade. Uses projected forward distance per fragment and fogs the combined result. Port d3d_ReadExtraConsoleVariables, preserve incoming float ranges and raw fog RGB, apply at native pass boundaries. Confirm depth convention against the target device.

**17 · W12 · Draw world fullbrights** (missing)  
`src/engine/world_renderer.cpp::WorldRenderer::encode` · `src/engine/shaders/world.frag.hlsl::main` · `src/engine/shaders/pbr.frag.hlsl::main`

Ordinary world output ignores albedo alpha. Enhanced material emission uses luminance thresholds, and whole bright faces can be white. Preserve the DTX mask, port the deferred branches of r_DrawCachedWorldTextureBatches and r_DrawSinglePassLMPolies and the Gouraud replay. Keep post-process bloom optional.

**18 · P4 · Decode fullbright and alpha-mask texels** (divergent)  
`src/engine/texture.cpp::read_texture` · `src/engine/shaders/sprite.frag.hlsl::main`

Uses high nibble first and low second, expands by 17, replaces alpha, or copies palette alpha with no index-246 rule. Port d3d_TransferTexture’s pair order and OR semantics on the corresponding path and retain the fullbrite flag for W12 and M9.

**19 · S3 · Order lit and translucent passes** (divergent)  
`src/app/scene_presenter.cpp::ScenePresenter::record_view` · `src/engine/world_renderer.cpp::WorldPipelines::prepare`

Builds a combined sorted transparent list, draws runs by kind and handles lines separately. Implement the category order in d3d_FlushObjectQueues for compatibility, retaining the already matching ordinary RGB factors.

**20 · W4 · Choose surface and device paths** (divergent)  
`src/engine/world_view.cpp::WorldMesh::build` · `src/engine/world_renderer.cpp::WorldRenderer::encode`

Chooses lightmaps once for eligible material, non-bright, nonempty faces with use_lightmaps, otherwise vertex colour or white. Uses shader variants per pass. Port r_SetPolyFunctions and the surface dispatch from r_VLTagPolies, including solid versus translucent routing.

**21 · M8 · Replay opaque model tint** (missing)  
`src/app/model_lighting.cpp::ModelLighting::apply` · `src/engine/model_renderer.cpp::ModelRenderer::record`

Adds record colour to ambient or uses it directly for unlit objects. Port ours_ColorChannelShift and the post-draw mask branch of FLUSH_MODEL_BATCH including the M4 seed switch.

**22 · M2 · Sample static light at the object origin** (missing)  
`src/app/model_lighting.cpp::ModelLighting::apply` · `src/engine/world_shade.cpp::WorldShade::sample_page` · `src/engine/world_shade.cpp::WorldShade::trace`

Uses instance centre or eye for close models and caches by centre and changed regions. WorldShade page sampling is a 2D triangle lookup. Port w_GetLightVal (retail body in recon/renderer/include/lt1_light_grid_sample.h) on M1 data. Pad or guard invalid neighbours without changing valid samples.

**23 · M9 · Replay model fullbright masks** (missing)  
`src/engine/model_renderer.cpp::ModelRenderer::record` · `src/engine/shaders/pbr.frag.hlsl::main`

Skin rendering has no DTX-gated unfogged DECAL replay. Port r_SetModelTextureInfo inside ours_DrawModelMeshes and the bDecal branch of the mesh flush using P4 alpha.

**24 · P2 · Apply global scale at the native stage** (divergent)  
`src/game/original/InventoryClient.cpp::CBloodClientShell::SceneLightScale` · `src/app/scene_presenter.cpp::ScenePresenter::record_view` · `src/engine/shaders/world.frag.hlsl::main`

Multiplies scene scale by fade and applies the float multiplier at final shading, including to fog uniforms. Port the frame packing and cached byte maps, using M4, S1 and S4 for object paths. A separate presentation fade can remain independent.

**25 · M11 · Project model shadow darkness** (divergent)  
`src/app/scene_presenter.cpp::ScenePresenter::select_shadow_casters` · `src/engine/shaders/world.frag.hlsl::shadowAmount`

Uses a shadow atlas, strongest source or vertical fallback, minimum elevation and filtered receiver darkening before dynamic light. Port ours_ModelAuxiliary_28444 with the vertical probe, plane builder and native geometry routines. Separate shadow blending from world lighting.

**26 · W10 · Pan a cloud texture across lit surfaces** (missing)  
`src/engine/world_view.cpp::WorldMesh::build` · `src/engine/world_renderer.cpp::WorldRenderer::encode`

Supports material UV scrolling but no matched second cloud stage or shared field for models. Port r_UpdatePanningSkyUV, ours_DrawQueuedPanningSkyPoly and r_DrawSinglePassPanningPoly together with M7.

**27 · M7 · Modulate the model range under clouds** (missing)  
`src/app/model_lighting.cpp::ModelLighting::apply` · `src/engine/world_shade.cpp::WorldShade::trace`

No matching panning field or 200-unit test. Port r_UpdateCloudMapIntensity inside d3d_RenderScene and ours_ModulateModelLightFromCloud_010680 using the BSP query and W10 coordinates.

**28 · W2 · Place and recover static pages** (divergent)  
`src/engine/world_view.cpp::WorldMesh::build` · `src/engine/gpu_registry.cpp::GpuRegistry::lightmap_sampler`

Uses 1024² shelf packing with a replicated one-texel rim and fails mesh building on budget exhaustion. Reproduce native rect selection and neighbour sampling in a compatibility atlas. Preserve the two different failure paths.

**29 · F2 · Swap the sky range** (divergent)  
`src/game/local_effects.cpp::LocalEffects::publish` · `src/client/effect_scene.cpp::gather_scene_effects` · `src/engine/world_renderer.cpp::WorldRenderer::encode`

Requires SkyFog, valid world fog and an increasing truncated pair, and skips two-sided sky. Port the range scope of ours_DrawSkyObjects. Keep game-side decisions about which values to supply separate from renderer checks.

### Lower or configuration-dependent impact

**30 · P5 · Apply device gamma only on change** (missing)  
`src/app/scene_presenter.cpp::ScenePresenter::record_view` · `src/engine/shaders/composite.frag.hlsl::main`

Scene fade and optional linear post-processing or tone mapping provide no matching gamma command or device cache. Implement the remap, clamp and change detection in d3d_ReadExtraConsoleVariables. Use a no-op for the unsupported device profile and calibrate any display transform separately.

**31 · S4 · Scale particle colour before packing** (divergent)  
`src/engine/sprite_view.cpp::SpriteView::add_particle_system` · `src/engine/shaders/sprite.frag.hlsl::main`

Uses normalized particle colours on sprite geometry with scene colour later in the fragment calculation. Port the mode 1 packing from ours_DrawParticleBatch at the vertex boundary. Leave mode 2 visually empty.

**32 · S5 · Add camera colour across the viewport** (missing)  
`src/app/scene_presenter.cpp::ScenePresenter::record_view` · `src/engine/shaders/world.frag.hlsl::main`

The inspected scene path has multiplicative scale and fade, no matching per-camera RGB addition. Carry a separate camera vector into the scene and port r_DrawLightAddPoly after all scene objects, limited to the viewport.

**33 · S2 · Grow billboard glow with depth** (missing)  
`src/engine/sprite_view.cpp::SpriteView::add_frame`

Reports glow/bias/no-Z/sky flags unavailable and skips that presentation. Port r_DrawSprite’s billboard scale and d3d_DrawSprites’ list split. Keep ordinary sprite shading and alpha.

**34 · M10 · Layer the environment map** (missing)  
`src/engine/model_renderer.cpp::ModelRenderer::record` · `src/engine/shaders/pbr.frag.hlsl::environmentBrdf`

Enhanced environment response uses a material BRDF. Implement ours_ModelHookTarget_10de0 and the environment branches of ours_DrawModelMeshes for the original animated sheen.

**35 · F3 · Compute CoolFog without changing model opacity** (missing)  
`src/client/effect_scene.cpp::gather_scene_effects` · `src/engine/model_renderer.cpp::ModelRenderer::record` · `src/engine/shaders/sprite.frag.hlsl::fogged`

Uses distance uniforms, no byte field, camera bias or CoolFog selector. Add w_InitFogTable and ours_SampleModelFogAlpha behind CoolFog, reproduce the sprite write and preserve the unused model result. Do not attenuate model opacity.

**36 · P6 · Choose lightmap precision and filtering** (divergent)  
`src/engine/gpu_registry.cpp::GpuRegistry::sampler` · `src/engine/gpu_registry.cpp::GpuRegistry::lightmap_sampler` · `src/engine/shaders/world.frag.hlsl::illumination`

Linear level-zero lightmaps approximate the common sampling mode. Base repeat uses linear mip filtering and 8× anisotropy, with RGBA8 lightmap expansion and no matched format or dither state. Port d3d_GetLightmapTextureFormat, d3d_AssignWorldPolyLightmap conversion and the sampler choices. Treat dither pattern as device-specific.

**37 · P1 · Read rendering controls and round consistently** (divergent)  
`src/game/local_effects.cpp::LocalEffects::publish` · `src/client/effect_scene.cpp::gather_scene_effects` · `src/engine/world_renderer.cpp::WorldRenderer::encode`

Uses explicit truncation for some controls and fixed shader constants for others. Mirror d3d_ReadConsoleVariables and use separate round and truncate helpers. Preserve operation grouping without fused multiply-add when matching boundaries.

**38 · P7 · Handle the master-palette alternative** (missing)  
`src/engine/texture.cpp::read_texture`

Always expands the embedded palette for supported images. Add the master-palette branch of d3d_CreateAndLoadTexture and the direct palette branch of d3d_GetPaletteData only for the corresponding device profile.

### Equivalent subrules

**W3 · Decode the stored lightmap** (equivalent)  
`src/engine/world.cpp::read_lightmaps` · `src/engine/world_view.cpp::WorldMesh::build`

Recombines little-endian bytes and correctly extracts 5/6/5. Keep that decoder. Its expanded RGBA8 copy replicates high bits, so retain the original WORD for the arithmetic in W8.

**W14 · Respect light exclusion flags** (equivalent)  
`src/game/local_effects.cpp::LocalEffects::publish` · `src/engine/scene_effects.cpp::select_effect_lights`

The FX selector rejects 128 globally and 32 on model draws. Keep those two tests when replacing selection. This comparison excludes the separately supplied radial uniform.

**F4 · Keep line systems clear of fog** (equivalent)  
`src/engine/shaders/line.frag.hlsl::main`

Outputs the input line colour without fog in both variants. Retain the bypass.

## Small parity tests

These are derived expectations for isolated inputs. They require no assets. Use nearest-even for the rounding examples, S=1, no hook and ordinary RGB565 unless specified.

| Check | Input | Expected result before display conversion |
|---|---|---|
| W1, W6 | Point equals file origin, page offset (4,8), dynamic side 8 | Cached UV (4.5/64,8.5/64), dynamic UV (0.5/8,0.5/8). Width 17 instead forces cached fallback. |
| W7, W8 | White source 0xffff, soft hit with d²/r²=0.99 | Index 0, contribution 0. Bank lookup gives (247,251,247), packed 0xf7de. At equality the pixel stays 0xffff and that sample reports no hit. |
| W8, W9, M3 | C=(255,0,0), d=0, mid-grey (128,128,128), LightSaturate=1 | Soft tile 0xf800, Gouraud (255,0,0), object D=(178.5,−178.5,−178.5) before the model or sprite clamp. |
| W11, W13 | 41 eligible overlapping lights with hard colours | Object list receives 1..40. Polygon sees 41 down to 1. If all hit, the first registered light wins the last overwrite. |
| M1, M2 | Ambient 10, one channel C=101 exactly on a grid node, radius less than spacing | Centre byte 111, adjacent node 10, halfway 60. Occlusion and cone settings do not alter this table. |
| M4, M6 | Object 20, ModelAdd 10, D=0, grid 200, ModelDirAdd 40, S=0.5 | A=15, H=120. Index 8 gives 75, index 15 gives round(127.5)=128. |
| M8 | Tint eligible, diffuse 200, object channel 29 then 30 | Shifted replay changes from 1 to 25. At object alpha 254 no tint replay. |
| P2, P3 | S=0.5, vertex index 255, black palette entry on 555 with ColorScale=1 | Frame diffuse 128, Gouraud byte 127. Black palette RGB becomes code (2,2,2) before alpha. |
| P4 | Mask byte 0xA3, 4444 format, palette indices below 246 | First texel alpha 3, second 10. |
| F1, F3 | Equal endpoints, then reverse endpoints. Separately inject uniform camera sample 55 and model sample 40 | Equality disables fog, reversal alone does not force it off on fresh enabled input. CoolFog bias 50, scratch alpha 0, diffuse opacity unchanged. |
| S5 | Camera add (0.5,0,0) over black | Red byte 127 across the scene rectangle, independent of fog and global scale. |
