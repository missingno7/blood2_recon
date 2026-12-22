# Port note: world pass, lightmaps, world material, fullbright, translucency order, textures, 2D (d3d.ren 2.1)

Covers deliverable 5 and answers d_ren's questions on **texture conversion**, **world stage blend**, the
**lightmap combine** and **2D ordering**.

**Units:**
- `d3d_draw.cpp`: `d3d_RenderScene`, `r_SetPolyFunctions`, `r_StartDrawWorld` (**strict**); `r_EndDrawWorld`;
- `d3d_world_dispatch.cpp`: `d3d_SetLightmapStageStates`, `r_UnsetSinglePassLMStates`, `r_DrawSinglePassLMPolies`
  (0x3da30) (**strict**);
- `d3d_world_lightmap_dualpass.cpp` (0xcb80);
- `d3d_world_cached.cpp` (0xe2b0 / 0xe680, the second pass);
- `d3d_world_gouraud.cpp`: `r_QueueGouraudPoly`, `r_DrawGouraudPolies` (**strict**), body 0x22ae0, light helper
  0x9000;
- `d3d_lightadd.cpp`: `d3d_SetLightAddStates`, `d3d_UnsetLightAddStates` (**strict**);
- `d3d_lightmap_pages.cpp` (page-in, 64×64 pages);
- `d3d_dynamic_lightmap.cpp`: `d3d_InitLightmapStuff`, `r_InitSaturateTable` (**strict**), `d3d_BuildLightmap`
  0x361f0;
- `d3d_world_material.cpp` (0x3b0a0 / 0x3c3f0, one-pass material);
- `d3d_texture.cpp`: `d3d_CreateTextureSurface`, `d3d_CreateAndLoadTexture`, `d3d_BindLightmap`,
  `d3d_EnumTextureFormatsCallback`, the format getters, `d3d_GetPaletteData` 0x1ff40 (SDK 0x1eb00) (**strict**);
  `d3d_TransferTexture` is strict in SDK 24.2a (0x1efd0); the B2 copy 0x20460 still differs in the
  palette-remap inner loop (`docs/seed_pass/renderer_phase4.md:78`);
- `d3d_init.cpp`: `d3d_InitDevice`, `d3d_SetDefaultRenderStates` (**strict**);
- `d3d_surface.cpp`: `d3d_BlitToScreen`, `d3d_ReallyBlitToScreen` (**strict**);
- `d3d_optimizedsurface.cpp`: Start/EndOptimized2D (**strict**).

**Confidence labels:**
- **strict** -- from an EXACT_MATCH / FUNCTION_MATCH_STRICT body;
- **near** -- semantics fixed, register-allocation-only difference;
- **native-read** -- read directly from the native instructions; the source is not yet strict;
- **candidate** -- from the candidate source only;
- **guess**.

---

## 1. Device defaults (strict, `d3d_SetDefaultRenderStates`)
- **Pipeline:** CULLMODE NONE (all culling is software); ZFUNC LESSEQUAL; ZENABLE = Z-buffer present;
  ZWRITE TRUE; Gouraud shading; perspective correction on.
- **Texturing:** dither on; ADDRESS WRAP; COLORKEYENABLE FALSE; SPECULARENABLE FALSE.
- **Fog:** FOGTABLEMODE LINEAR, FOGENABLE FALSE.
- **Mip bias:** MIPMAPLODBIAS = g_CV_MipmapBias.
- **Stage 0:** MODULATE / MODULATE (TEXTURE, DIFFUSE) via `d3d_SetTextureStates2D` when UseDX6Commands (default
  1); otherwise TEXTUREMAPBLEND MODULATEALPHA.
- **Per-frame console state (strict `r_ReadExtraConsoleVariables` 0x1bcf0 B2 / 0x1a7e0 SDK 24.2a, since 2026-10-09):**
  - Each block runs only when its inputs changed since the last applied call (cached; first call always).
  - FOGCOLOR = D3DRGB(FogR/255, FogG/255, FogB/255) (default 255, 255, 255); FOGTABLESTART/END = FogNearZ /
    FogFarZ (0 / 2000), passed as float bits;
    FOGENABLE = FogEnable (default 0).
  - **Fog is forced off** if the device lacks the fog-table raster cap, or if near == far. The fog block reruns
    when FogEnable/R/G/B change or near/far move by more than 0.001.
  - It also stores (c/255 − 0.5)·2·255 per channel and far − near at 0x52bb0; nothing else in d3d.ren references
    those addresses (a port can drop them).
  - CoolFog switches FOGTABLEMODE to NONE (the renderer computes fog itself; see `model.md`).
  - Filters: Bilinear (default 1) → stage-0 MIN then MAG LINEAR, else POINT; MIPFILTER POINT.
  - MIPMAPLODBIAS = g_CV_MipmapBias (raw float bits), when it changes.
  - Dither from the Dither console variable.
- **Gamma (strict, same function):** a raw Gamma of 1.0 is rewritten to 100. Gamma (default 100) is clamped to
  40..100, truncated to an integer and goes to `IDirectDrawColorControl::SetColorControls` (DDCOLOR_GAMMA)
  on the primary surface. This is a hardware ramp: **no gamma is applied to texture data.**

## 2. Frame order (strict `d3d_RenderScene`, plus the called units)
1. Rebuild `g_LightScaleMaps` when GlobalLightScale changes by more than 0.001 per channel:
   map[c][i] = (i × scale_c) in 16.16 fixed point.
2. `r_InitFrame`, then FILLMODE from Wireframe. Then `d3d_SetD3DTransformStates` (identity world, view and
   projection: all vertices are pre-transformed TL vertices).
3. **World** (`r_StartDrawWorld(NORMAL)` → `r_TagVisibleLeaves` → `r_EndDrawWorld(NORMAL)`):
   - visibility walk → **sky** (see `sky.md`) → per-poly dispatch;
   - then the flushes in this order:
     1. panning-sky polies;
     2. lightmap queues (two-pass: the texture pass over the already drawn lightmap pass);
     3. Gouraud polies (with their fullbright pass);
     4. flat polies.
4. **Objects:** `d3d_FlushObjectQueues` (ABI §5): solid models, solid world models, solid polygrids,
   [translucent states] translucent models, particles, translucent polygrids, line systems, translucent world
   models, sprites [unset translucent states].
5. **Light-add poly** (candidate, `d3d_draw.cpp:580`):
   - drawn if LightAddPoly != 0, the device supports ONE/ONE, and the SceneDesc +0x5c GlobalLightAdd has any channel
     ≥ 0.001;
   - a full-viewport untextured quad with colour = add × 255;
   - Z test and write off, fog off, **SRCBLEND ONE / DESTBLEND ONE** (additive screen flash), last in the frame.

## 3. Per-poly dispatch (strict `r_SetPolyFunctions`; dispatch native-read 0x405f2..0x40653)
- **Main world.** For each visible poly not diverted to the sky (surface flag 0x10):
  - skip if flag 0x4 (invisible);
  - texture == 0 → **flat**;
  - flag 0x80 → **lightmap** function;
  - flag 0x8000 → **panning-sky** function;
  - else → **Gouraud**.
  - **The main world never tests the translucency flag 0x8: main-world polies are always opaque.** Translucent
    brushes exist only as world models (`worldmodels.md`).
- **Function table:**

  | case | lightmap | panning sky | Gouraud | flat |
  |---|---|---|---|---|
  | default (two-pass) | `r_DrawLMDualPass` 0xcb80 | `r_QueuePanningSkyPoly` | `r_QueueGouraudPoly` | `r_QueueFlatPoly` |
  | Force1Pass and valid | `r_QueueLMSinglePass` | `r_QueueLMSinglePass` | same | same |
  | LightMap = 0, or no lightmapping caps, or the world has no lightmap data | Gouraud | Gouraud | | |
  | back-side mode | Gouraud | Gouraud | | |
  | no cloud texture | | Gouraud | | |
  | ShowFillInfo / DrawFlat | all four → fill-info / flat | | | |

  - The console variable gating lightmaps is **"LightMap"** (0x1004e188, default 1). The source names it
    `g_CV_LightMap`, which is a mislabel (RConVar entry at 0x1004e8b4).
- **Two-pass is the Blood II default (strict `d3d_InitDevice`):**
  - `g_bOnePassLightmapping = Force1Pass` (default 0).
  - Even with Force1Pass, it falls back to two-pass unless ValidateDevice succeeds and the device has ≥ 2
    simultaneous textures.
  - Lightmapping needs SRCBLEND ZERO and DESTBLEND SRCCOLOR caps.
  - PowerVR disables fullbrights and shadows; Permedia2 disables lightmapping.

## 4. World stage blend and lightmap combine (answers d_ren's "World stage blend" question)
### 4.1 Two-pass (default)
- **Pass A, the lightmap, drawn immediately per poly** (native-read 0xcb80):
  - lightmap page bound on stage 0;
  - vertex diffuse = `g_GlobalLightScaleColor` (= GlobalLightScale × 255, rounded; alpha 0xff; native-read
    `r_InitFrame` 0x13bf9..);
  - UV = lightmap UV;
  - blend off, Z write on;
  - stage 0 MODULATE → **fb = LM × GlobalLightScale.**
  - The vertices are also kept (TL cache) for pass B.
- **Pass B, the texture, per texture batch** (**strict** 0xe2b0, states read from the instructions):
  - saves ALPHABLENDENABLE and sets it TRUE;
  - **SRCBLEND = ZERO** (or **DESTCOLOR** when the console variable "Saturate" (0x10052c6c, default 0) is
    set); **DESTBLEND = SRCCOLOR**;
  - vertex diffuse forced to 0xffffffff;
  - UV = base UV × the bound texture's 1/width, 1/height;
  - same positions and depth (LESSEQUAL passes).
  - **fb = LM × scale × T**, or with Saturate, **fb = 2 × LM × scale × T** (src·dest + dest·src).
  - **Fullbright textures** (native-read 0xe480..0xe4a6: bound RTexture +0x18 → +0x30 fullbright byte, set from
    DTX_FULLBRITE) are deferred to the end of pass B and drawn
    with **SRCBLEND = SRCALPHA**, DESTBLEND SRCCOLOR: **fb = T·T.a + LM·scale·T**.
    - For fullbright palette entries (T.a = 1, see §6) the pixel gets the full texture colour plus the lit colour.
      Elsewhere it gets the normal LM × T.
  - LightmapsOnly = 1: pass B is skipped (the lightmap is shown alone).
  - ALPHABLENDENABLE is restored afterwards.
- **Fog in two-pass:** neither pass changes FOGENABLE. With FogEnable both passes are fogged: the lightmap pass
  fades toward the fog colour, then is multiplied by the fogged texture.
  - **Guess:** native fog on lightmapped surfaces is therefore stronger and darker than single fog. Verify with a
    trace before matching.

### 4.2 One-pass (Force1Pass)
- **strict `d3d_SetLightmapStageStates`:**
  - stage 0 COLOROP MODULATE (TEXTURE, DIFFUSE);
  - stage 1 COLOROP MODULATE (TEXTURE = lightmap, CURRENT), or **SELECTARG1** when LightmapsOnly;
  - stage 1 filters LINEAR, MIP POINT (`d3d_InitDevice`).
  - `r_UnsetSinglePassLMStates` sets stage 1 DISABLE and stage 0 MODULATE.
- **Result:** fb = T × diffuse × LM, with diffuse = GlobalLightScale × 255 (+ dynamic lights; native-read helper
  0x378d0).
- **Queue walk (strict `r_DrawSinglePassLMPolies` 0x3da30), per texture queue of the lightmap queue:**
  - A poly whose surface has flag 0x8000 (panning sky) is copied onto the panning list. The copy is silently
    dropped when the object queue bank is exhausted. Every other poly is drawn at once.
  - Texture not fullbright: each queue node is freed after its poly.
  - Fullbright texture (`d3d_IsTextureFullbrite` at the normal stage): the whole poly list, panning polies included,
    is kept for the fullbright pass if a poly was deferred or a draw returned non-zero; otherwise it is freed.
  - Both deferred lists are pushed at the head, so they run in reverse queue order.
  - Then come the panning polies (`sky.md`), then the fullbright pass; finally the lightmap queue is emptied.
- **Fullbright pass (strict, same function):** polies with fullbright textures are drawn again with
  ALPHABLENDENABLE TRUE and stage 1 disabled.
  - Each texture is bound to the normal stage (loaded on a miss). A failed bind is ignored: the polies are drawn
    with whatever texture is bound.
  - Stage 1 COLOROP is saved first and restored afterwards; ALPHABLENDENABLE is set back to FALSE.
  - The blend factors are **not set**. They are whatever was last set:
    - SRCALPHA / ONE if this frame's sky pass switched from a translucent sky object to an opaque sky world model
      (`sky.md`);
    - SRCALPHA / INVSRCALPHA from the sky pass's translucent states, or from the previous frame's object
      states.
  - This is frame-dependent native behaviour (one-pass mode only).
  - **Guess:** fb = lerp(fb, T × diffuse, T.a).

### 4.3 Gouraud (non-lightmapped) surfaces (strict queue/flush, candidate body 0x22ae0)
- Vertex colour = `g_LightScaleMaps[c][SPolyVertex.BGRA]` (pre-lit vertex colour × GlobalLightScale), alpha = frame
  byte (0xff in the main world).
- Plus dynamic lights in the (2c − 255) form (`worldmodels.md`).
- Stage 0 MODULATE, blend off → **fb = T × vertexColour.**
- **Fullbright:** `d3d_SetLightAddStates(NORMAL)` (strict) sets **SRCBLEND SRCALPHA, DESTBLEND ONE** before the
  flush. For a fullbright texture (when `g_bGouraudFullbrites`: alpha-blend caps and not back-side mode), each poly
  is drawn a second time:
  - with white diffuse, ALPHABLENDENABLE TRUE and fog off;
  - **fb += T.rgb × T.a** (additive fullbright).
- InvertHack: stage 0 COLOROP MODULATEALPHA_ADDCOLOR during the flush (strict `d3d_SetLightAddStates`).

### 4.4 Flat (untextured) polies (strict flush, candidate body)
- Drawn with the texture disabled. The diffuse DWORD is **the WorldPoly's Surface pointer value** (or the poly
  pointer with ShowSplits).
- That is effectively a debug colour. They occur only for surfaces without a texture or after a bind failure.
  **Port suggestion:** pick a fixed colour and record the deviation.

## 5. Lightmaps
### 5.1 Static lightmap data and pages (candidate page allocator; UV constants native-read: 0.05 / 0.5 / 1/64 at 0x374c2..)
- **Source:** WorldPoly +0x34: byte w, byte h, then w×h RGB565 texels (ABI 2.6). Only polies whose surface has flag
  0x80. A missing source clears 0x80 and sets 0x1000.
- **Page-in (`d3d_PageInLightmaps` 0x36c30, at context creation):**
  - each poly's block goes into a **64×64** page (occupancy in 4×4 cells, first fit, new page when full);
  - the main world is paged in visibility order, then every world model's original BSP;
  - the texels are converted from RGB565 to the lightmap format (565 preferred: then a direct copy).
- **UV:** `lmu = (dot(p − origin, Uvec) × 0.05 + 0.5 + x0) / 64`, likewise v with Vvec and y0, where:
  - origin = WorldPoly +0x20; Uvec/Vvec = Surface +0x24 / +0x30;
  - x0, y0 = block position in the page;
  - 0.05 = one texel per 20 world units, assuming the stored vectors are unit length;
  - +0.5 = texel centre.
  - So texel (i, j) is the light at origin + 20·(i·Û + j·V̂).
- **Filtering:** the lightmap stage uses LINEAR min/mag (one-pass). In two-pass the lightmap is on stage 0, which
  uses the Bilinear setting.

### 5.2 Dynamic lightmaps (strict tables and bind; `d3d_BuildLightmap` 0x361f0 native-read for the items below)
- A lightmapped poly with dynamic-light links (+0x18) is rebuilt every frame by `d3d_BindLightmap` (strict):
  1. Blit its static block to a system page of the smallest size 4/8/16 that fits.
  2. Lock it and run `d3d_BuildLightmap`.
  3. Load it into the least-recently-used video page of that size: 125 / 72 / 24 pages.
  4. Bind it to the lightmap stage with UV scale 1/4, 1/8 or 1/16.
  - If no page fits (> 16 texels) or the upload fails, the cached (static) page is used. Failing that, the poly is
    drawn flat.
- **Per texel, per light:**
  - d² = |texelPos − L|², with texel spacing 20 world units along the normalised U/V axes, texel (0, 0) at the
    lightmap origin;
  - axes: Surface U/V normalised then × 20.0 (0x3623b..0x36246);
  - if d² < r²: k = trunc((1 − d²/r²) × 63) (0x36653..0x3667b), and intensity I = min(1, LightSaturate × k/63) (strict
    `r_InitSaturateTable`, LightSaturate default 1);
  - per channel: `texel8 += I × (2c − 255)` (the colour term is built as (c << 16) − ((255 << 16) − (c << 16)) at
    0x36372..0x363ba; the product keeps the high 32 bits of a 16.16 × 16.16 multiply), clamped 0..255 (strict clamp table `d3d_InitLightmapStuff`);
    texel8 is the 565 channel expanded by a shift (no bit replication).
  - **The falloff is quadratic in distance** (1 − d²/r²), unlike the vertex lights (1 − d/r).
  - **FastLight** (or light flag 0x10): every texel in range is **replaced** by the light colour.
  - Lights accumulate into the page.
- **Dynamic-page UV:** `(dot(p − origin, Uvec) × 0.05 + 0.5) × pageUVScale` (**strict**: `d3d_BuildWorldLightmapVertex`
  0x37760 and `d3d_UpdateWorldLightmapUVs` 0x37830; pageUVScale = the stage-1 scale `g_TextureUVScale[1]`).
  - The single-pass body binds the dynamic page first and falls back to the cached page. When it just built a
    dynamic page for a clipped polygon, it rebuilds the vertices from the source points with the new lightmap UVs
    and clips again; an unclipped polygon only gets its lightmap UVs rewritten. With the cached page the stored
    UVs are used as they are.
  - Clipped lightmapped vertices interpolate texture and lightmap UVs linearly and the four colour bytes with
    truncation (strict in the SDK clippers 0x31a40..0x32ac0; B2 expands the same code inline).

## 6. Texture conversion (answers d_ren's "Texture conversion" question)
### 6.1 Format choice per texture (strict `d3d_CreateAndLoadTexture` and the getters)
- Formats are the first enumerated 16-bit device formats matching, in order:
  - **alpha:** 4444, 1555, 8332;
  - **normal:** **1555** (with alpha), 565, 4444, 8332. With `g_bNoFullbrites` (PowerVR): x555, then a luminance
    format;
  - **lightmap:** 565, 1555, 4444, 8332;
  - **interface:** 1555, 4444, 8332.
- **Choice per texture:**
  - DTX_ALPHAMASKS (flag 2) → alpha format;
  - DTX_FULLBRITE (1) → normal if it has alpha bits (or NoFullbrites), else alpha;
  - DTX_32BITSYSCOPY (0x20) → normal;
  - otherwise normal, or the 8-bit palettised format when the texture uses the master palette (or
    MasterPaletteMode = 1 remaps the palette to the master palette by nearest RGB).

### 6.2 Palette → 16-bit (strict `d3d_GetPaletteData` 0x1ff40, SDK 0x1eb00)
- One table per palette for each of the alpha and normal formats:
  - `c' = min(255, round((c + 2^(bits−1)) × ColorScale))`, then shifted into the channel. ColorScale defaults to
    1.0.
  - bits = the channel's bit count (strict `d3d_EnumTextureFormatsCallback`), so **+16 for 5-bit and +32 for
    6-bit channels**.
  - This bias exceeds half an LSB (4 / 2): native textures are slightly lifted. For example black → (16, 32, 16)
    before truncation, which is 565 (2, 8, 2).
  - A faithful port applies it; a "clean" port uses c directly. Record the choice.
- **Palette entries 246..255 get the format's alpha mask ORed in** (native 0x201c6..0x201fd: `[format+0x28]` =
  dwRGBAlphaBitMask, words 246..255), in **both** tables, for **every** palette.
  - All other entries have alpha 0 in an alpha-capable format.
  - **These ten entries are the fullbright colours.** Texture alpha = 1 marks fullbright texels.
- The tables are built once per DEPalette (cached through Get/SetPaletteUnknown).
  - The palette list count is incremented on creation but `d3d_FreePaletteData` unlinks without decrementing it.
- Only the master palette (`d3d_SetMasterPalette`, strict) also gets a DirectDraw palette
  (DDPCAPS_8BIT | DDPCAPS_ALLOW256), which 8-bit palettised texture surfaces use:
  - entries are `min(255, round(c × ColorScale))`, **without** the rounding bias of the 16-bit tables;
  - peFlags = 0.

### 6.3 Pixel conversion (`d3d_TransferTexture`: strict in SDK 24.2a 0x1efd0; B2 0x20460 differs only in the
palette-remap inner loop: instruction choice, store order, alignment padding; the hand-written loops are at B2
0x2076c / 0x207d6)
- 8-bit index → table WORD, row by row.
- **Alpha masks (DTX_ALPHAMASKS):** 4 bits per texel, 2 texels per byte, row = w/2 bytes. **The low nibble is the
  even (left) texel and the high nibble the odd one.** Each is ORed into bits 12..15 of the 16-bit texel (the 4444
  alpha position), on top of the table alpha.
- **Native quirk:** in the 1-texel loop (mip widths that are not a multiple of 4), `loopnz` follows `shl ebx, 1`.
  So **a palette-index-0 texel ends that row early**; the rest of the row stays unwritten and later rows shift.
  The 4-texel loop is unaffected. Do not reproduce this.
- Smaller-than-surface mips are tiled (only relevant for SQUAREONLY devices).
- Per upload: a level-4 debug message with the surface size and one count in `g_UploadCounts[w][h]` (by size
  index); the Lock-to-Unlock time of each mip level is added to `g_SysToVidTicks`.
- 8-bit palettised surfaces copy the indices row by row, remapped through `g_PaletteRemap` when the texture
  palette is remapped to the master palette.

### 6.4 Mips and upload timing (strict)
- **First mip** = clamp(MipmapOffset + GroupOffset[min(group, 9)], 0..3, ≤ nMips − 1).
- **Count** = TextureData +0x1d (0 → 4), clamped to what is available, at most 4.
- One managed surface (DDSCAPS2_TEXTUREMANAGE) with that mip chain.
- **UV scale** = 1 / mip0 width and 1 / mip0 height, i.e. the base level even when a smaller first mip is uploaded
  (SQUAREONLY: 1/max).
- **Upload is lazy:** on the first bind of a SharedTexture to a stage (`d3d_BindWorldTexture` / model bind).
  - B2 keeps one RTexture per (SharedTexture, stage) in a chain at RTexture +0x38. The second one is RT_NOTOWNED.
  - Bind order (`d3d_BindWorldTexture` 0xae40, **strict**; the world queue passes inline the same steps):
    find the chain entry whose stage byte (+0x31) equals the stage. If found and it is already
    `g_pBoundTextures[stage]`, return 1 with no other effect. If not found: an empty chain loads with flags 0 and
    becomes the head; otherwise it loads with flags 1 and the new entry is linked directly after the head.
    A failed load returns 0 and leaves the stage binding unchanged.
  - Make current (`r_SetCurrentTexture` 0x8f60, **strict**): `g_pBoundTextures[stage]` = entry; on the first use
    in a frame (frame code +0x14 differs) move it to the tail of the texture LRU list, add its byte size
    (+0x10) to the frame texture-memory counter and stamp the frame code; then SetTexture(stage), copy its
    1/width, 1/height into `g_TextureUVScale[stage]` and count one texture change.
  - The engine's BindTexture callback preloads; UnbindTexture frees.
  - Surface loss calls `d3d_FreeAllTextures` (`d3d_RenderScene`), and textures re-upload on next use.
- **"Fixed B2 UV tables":** the bound texture's 1/width, 1/height are stored per stage in `g_TextureUVScale[stage]`
  (0x10053550). Several B2 paths read stage 0's pair regardless of stage: sky world polies, polygrids, translucent
  world models, particles.

### 6.5 Colour key / alpha test
- 3D never uses a colour key: COLORKEYENABLE FALSE (strict), and no ALPHATESTENABLE write exists in d3d.ren.
- Transparency comes only from texture alpha (fullbright entries, alpha masks) × diffuse alpha, with blending.
- The 2D blit path uses DirectDraw source colour keys (§8).

### 6.6 Open question (needs a trace): normal textures and translucency
- With the preferred **1555** normal format, every normal texture has alpha 0 except fullbright entries.
- The only stage-0 ALPHAOP ever set is MODULATE (TEXTURE × DIFFUSE) (scan of every SetTextureStageState call site;
  `particles.md`). The model unit uses legacy TEXTUREMAPBLEND MODULATEALPHA.
- Taken literally, blended objects with ordinary textures (translucent models, polygrids, world models, particles)
  would vanish except for fullbright texels. That contradicts how the game is known to look.
- **Do not port either reading blindly.** Capture the stage/texture state of a translucent draw in the original under
  dgVoodoo2 (texture format and ALPHAOP actually in effect), e.g. a water polygrid.
- **soft.ren cross-check (the same engine's intent):**
  - **strict** `CPolyRasterize::SetAlpha` (soft.ren 0xa290): translucency is a screen-door stipple chosen by
    **object alpha only** (`m_pStippleMap[alpha × 100 / 256]`, stippled iff alpha < 255).
  - **candidate** soft `d3d_BindTexture`: alpha masks are an **alpha test**. Texels whose 4-bit alpha is below the
    cutoff become palette index 0 (transparent). The cutoff is TextureData +0x1e (bit 7 = present, low 7 bits =
    value), default 8.
    - TextureData +0x1f (AlphaAverage) overrides the per-texture average alpha.
    - d3d.ren reads neither field.
  - Fullbright index ranges are not special-cased in soft.ren's palette ramps (candidate `r_CalcRamps`).
  - So the engine's intended model is: **opacity = object alpha; texture alpha = cut-out mask only.** That supports
    the interim guess below. It does not prove what d3d.ren does on hardware.
- **Interim guess for d_ren:** use alpha = diffuse alpha for non-alpha-mask textures, and the texture alpha only for
  DTX_ALPHAMASKS textures and the fullbright passes.

## 7. Translucency ordering (summary)
- **Sky:** first, no Z (`sky.md`).
- **World:** opaque only. The second (texture) pass and the fullbright passes blend onto the same pixels at equal
  depth.
- **Objects:** groups in ABI §5. Translucent groups 4–9 always in the fixed type order:
  models → particles → polygrids → line systems → world models → sprites (no-Z sprites last).
  - SRCALPHA / INVSRCALPHA, Z test on, Z write off.
  - **No depth sorting** within or across groups. Within a group, reverse of the engine's order.
- **Light-add flash:** last, additive, no Z.
- **2D:** see §8.

## 8. 2D ordering (answers d_ren's "2D ordering" question)
- **Non-optimised surfaces (strict `d3d_ReallyBlitToScreen`):** if called while in 3D (between `Start3D` =
  BeginScene and `End3D` = EndScene):
  1. `EndScene`;
  2. DirectDraw `Blt` to the back buffer (`DDBLT_KEYSRC` with the request's transparent colour when
     BLIT_TRANSPARENT);
  3. `BeginScene`.
  - The blit lands **on top of everything submitted before it** and under everything drawn after it in the same
    frame. It **does not touch the Z buffer**: later 3D geometry depth-tests against the old Z, so it can draw over
    the blit.
  - **Confirmed: this EndScene/Blt/BeginScene bracket is the only ordering rule** for that path.
- **Optimised surfaces** (console variable OptimizeSurfaces, default 0 per the table comment, so off unless the game
  sets it):
  - When the surface has tiles, and the engine is in optimised-2D mode inside 3D, `d3d_BlitToScreen` draws it as
    textured 128×128-tile quads **inside the scene** (`d3d_BlitToScreen3D`).
  - Strict `d3d_StartOptimized2D`: Z test and write off, point filtering (if bilinear was on), the 2D stage states,
    ALPHABLENDENABLE TRUE.
  - Strict `d3d_EndOptimized2D`: restores Z on, linear filtering, blend off.
  - **`d3d_RenderScene` refuses to run while in optimised 2D** (strict).
  - Draw order is submission order.
- **Other:** `d3d_Clear` (strict) clears the given rect.
  - The screen flash (light-add poly) is part of `RenderScene`, not 2D.
  - `d3d_SwapBuffers` (strict) blits or flips to the primary, with optional screen scaling.

## Uncertainties
- §6.6 (translucent alpha source): the most important one; trace it.
- Fog in two-pass lightmapping (§4.1).
- One-pass fullbright blend factors are inherited (§4.2).
- The lightmap U/V vectors are assumed unit length (×0.05 = 1/20); confirm on real data.
