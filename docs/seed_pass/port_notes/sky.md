# Port note: sky, sky objects and panning sky (d3d.ren 2.1)

**Native:**
- sky-portal queue / extents / sky pass: `r_InitSkyClipperPolies` 0x2e450 and `r_TermSkyClipperPolies` 0x2cdd0
  (**strict**), `r_AddSkyPoly` 0x2cd60, extents 0x2ce30, `r_DrawSky` 0x2e280;
- sky-object pass 0x1b9c0 (806 B);
- sky world-model polygon 0x1a448 (5,366 B);
- sky camera position `r_SetupSkyStuff` 0x13240 (**strict**);
- panning sky: queue 0xab60 (**strict**), flush 0x9430 (**strict**), poly 0x95a0, `r_UpdatePanningSkyUV` 0xabc0 (**strict**).
  - The queue inserts at the head (strict), so the flush draws the panning polies in reverse submission order;
    the flush binds the cloud texture with the inline stage bind (find the stage RTexture, load on a miss, make
    current: the strict 0x8f60 core), as the cached world pass does.

**Source:**
- `recon/renderer/d3d/d3d_sky.cpp`, `d3d_sky_objects.cpp`, `d3d_sky_world.cpp`, `d3d_panning_sky.cpp`;
- `recon/renderer/common/common_draw.cpp` (`r_SetupSkyStuff`);
- `common/world_visibility.cpp` (caller).

**Confidence labels:**
- **strict** -- from an EXACT_MATCH / FUNCTION_MATCH_STRICT body;
- **native-read** -- read directly from the native instructions; the source is not yet strict;
- **candidate** -- from the candidate source only;
- **guess**.

## Inputs
- **SceneDesc:**
  - +0x70 SkyDef: ViewMin +0x88, ViewMax +0x94;
  - +0xa0 sky object list (DObject**), +0xa4 count;
  - +0xc0 far Z;
  - +0xd0 camera rotation;
  - draw mode +0x00.
- **WorldBsp:** extents min/max (for the parallax fraction).
- **Surfaces:**
  - flag 0x10 = sky portal (not drawn as geometry);
  - flag 0x8000 = panning-sky (cloud-shadow) layer.
- **RenderStruct +0xe0** GlobalPans[0] = GLOBALPAN_SKYSHADOW: texture, xOffset, zOffset, xScale, zScale.
  - Only index 0 is read by the panning code (candidate).
- **Console variables** (defaults measured from the renderer RConVar table): DrawSky 1, SkyScale 1.0,
  SkyFogNearZ 0, SkyFogFarZ 2000, FogNearZ 0, FogFarZ 2000, ShowSkySplits 0.

## Draw order and depth (answers d_ren's "Sky" question)
1. `d3d_RenderScene` (strict) calls `r_StartDrawWorld` → `r_TagVisibleLeaves` → `r_EndDrawWorld` →
   `d3d_FlushObjectQueues` → light-add poly.
2. **Inside `r_TagVisibleLeaves`** (native-read: the call to `r_DrawSky` 0x2e280 at 0x404ee precedes the
   dispatch calls at 0x4060a..0x40653; source `world_visibility.cpp:218`):
   1. The BSP visibility walk runs first. Every visible poly whose surface has flag 0x10 (and DrawFlat = 0) is put
      on the **sky-portal list** instead of the world list (`r_AddSkyPoly`).
   2. **Then `r_DrawSky()` draws the whole sky immediately.**
   3. **Then** the queued world polies are dispatched. Their queues are flushed in `r_EndDrawWorld`.
   - **So the sky is drawn before any world geometry of the frame, and before all objects.**
3. **Depth (native-read, 0x1b9c0):**
   - The sky pass sets ZWRITEENABLE FALSE and ZENABLE FALSE before drawing.
   - Afterwards it restores ZENABLE = `g_bZBufferEnable` and ZWRITEENABLE TRUE.
   - **The sky neither tests nor writes depth.** The world drawn afterwards covers it wherever world polygons exist.
   - Sky-portal polygons are never drawn, so the sky shows through them.
   - The Z buffer at sky pixels keeps the frame's clear value.
4. **Fog (native-read):**
   - FOGTABLESTART / FOGTABLEEND are set to SkyFogNearZ / SkyFogFarZ for the sky pass, then back to
     FogNearZ / FogFarZ.
   - FOGENABLE itself is not changed (frame setting).
5. **Stage 1 (native-read):** the colour op is saved, set to DISABLE for the sky pass, then restored. The sky never
   uses the lightmap stage.

## Sky camera (how the sky relates to the main view)
- **Position (strict, `r_SetupSkyStuff`):**
  - `SkyViewPos = ViewMin + (ViewMax − ViewMin) ⊙ f`.
  - f = (camera − worldMin) / (worldMax − worldMin) per axis in normal draw mode, else (0.5, 0.5, 0.5).
  - The sky box is a miniature that the sky camera moves through **in proportion to the player's position in the
    level** (parallax).
- **Rotation:** the main camera rotation (SceneDesc +0xd0). **Scale:** SkyScale on all axes (strict `r_DrawSky`,
  `r_InitFrustrum2` scale argument).
- **Window** (threshold 0.9 at 0x2e226 native-read; `r_DrawSky` 0x2e280 **strict** since 2026-10-09):
  - The visible sky-portal polygons are clipped and projected with the main camera.
  - Their screen bounding rectangle is the sky extent. **Nothing is drawn if it is ≤ 0.9 px in either axis**, if
    DrawSky = 0, or if there are no sky objects.
  - The sky frustum uses the same view window as the main camera (the main ViewBox lerped to the extent), with near
    Z 0.01 and far Z from SceneDesc +0xc0. Exact (strict) form, with rect = ViewParams screen rect (+0x1c) and
    COP/WS = main ViewBox COP and WindowSize (ViewParams +0, +0xc):
    - rcpW = 1 / (rect.right − rect.left), rcpH = 1 / (rect.bottom − rect.top) (int differences, then float).
    - x′ = lerp(COPx − WSx, COPx + WSx, (x − rect.left)·rcpW) for x = SkyMinX, SkyMaxX.
    - y′ = −lerp(COPy − WSy, COPy + WSy, (y − rect.top)·rcpH) for y = SkyMinY, SkyMaxY.
      lerp(a, b, t) = a + (b − a)·t; COPy is **not** negated inside the lerp (the earlier candidate negated it).
    - Sky ViewBox: COP = (xMin′ + (xMax′ − xMin′)·0.5, yMin′ + (yMax′ − yMin′)·0.5, 1),
      WindowSize = ((xMax′ − xMin′)·0.5, −(yMax′ − yMin′)·0.5).
    - Then `r_InitFrustrum2(&skyView, &box, minX, minY, maxX, maxY, &ViewParams.SkyViewPos, &SceneDesc.rotation,
      &(SkyScale, SkyScale, SkyScale))` and the sky-object pass 0x1b9c0.
    - SceneDesc is not null-checked: DrawSky, then sky object count > 0, then the extents test.
  - So the sky has **the same FOV and orientation as the main view**, cropped (scissored) to the rectangle around the
    visible sky portals, not to the portal shapes.
  - A GPU port can render the sky with the same projection as the main view, with a scissor at the extent rectangle
    and depth test/write off, before the world.

## Sky objects (native-read 0x1b9c0, types per ABI 4.1)
- The list is drawn **in SceneDesc order** (painter's algorithm, no Z), only objects with FLAG_VISIBLE (bit 0):
  - **OT_SPRITE (3):** translucent object states on (SRCALPHA / INVSRCALPHA, Z write off), then the sprite is drawn
    with the sky ViewParams.
  - **OT_POLYGRID (7):** translucent states iff object alpha ≠ 255, then `r_DrawPolyGrid(…, skyView, forceClip = 1)`.
  - **OT_WORLDMODEL (2):** translucent iff the current BSP's first poly surface has flag 0x8.
    - When it switches back from translucent, SRCBLEND / DESTBLEND are set to **SRCALPHA / ONE** (native-read
      0x1bb57..0x1bb6d), then blending is disabled. The factors stay SRCALPHA / ONE for later code that enables
      blending without setting them. The canonical source said INVSRCALPHA; corrected 2026-10-08.
    - The original BSP is walked **back to front** from the sky camera: at each node, recurse into the far side
      first; draw the node's poly only if the camera is on its front side (n·p − d > 0); skip surface flag 0x4.
  - Models, particle systems, line systems and other types are **ignored** in the sky list.
- **Sky world-model polygon (native-read call 0x1a448, candidate body):**
  - Vertices are transformed **to world by the instance m_Transform first**.
  - Colour = `g_LightScaleMaps[v.BGRA]`, alpha = frame byte (0xff unless a translucent world model set it).
  - Dynamic lights are applied in world space with the (2c − 255) form (see `worldmodels.md`).
  - Then the sky view matrix is applied, the polygon is clipped (near, left, top, right, bottom, far) and projected
    with the sky ViewParams projection.
  - The texture is bound to the normal stage, unless ShowSkySplits is set. On failure it is unbound (untextured).
  - **UVs are multiplied by the fixed B2 stage-0 scale pair** `g_TextureUVScale[0]` (0x10053550 / 0x10053554).
    This is the "fixed B2 UV table": B2 binds per stage and stores the bound texture's 1/width, 1/height there.
  - `DrawPrimitive(TRIANGLEFAN, 0x1c4, …, 0x1c)`.
  - **No lightmaps in the sky.**

## Panning sky / cloud shadows (SURF 0x8000; candidate except where noted)
- A world surface with flag 0x8000 gets the GLOBALPAN_SKYSHADOW texture as a moving layer:
  - u = (x + xOffset) × (uvScale / xScale);
  - v = (z + zOffset) × (uvScale / zScale);
  - x, z = world position. `r_UpdatePanningSkyUV` (strict) computes the scale/offset from the bound texture's UV
    scale and the GlobalPan.
- **Selection (strict `r_SetPolyFunctions`):** panning-sky polies use `r_QueuePanningSkyPoly` (two-pass mode).
  - In one-pass mode (Force1Pass) they use the single-pass queue.
  - Without a cloud texture, with LightMap = 0, or when drawing back sides, they fall back to Gouraud.
- **Two-pass mode (the Blood II default; see `world.md`):**
  1. `r_DrawPanningSkyPolies` (at the start of `r_EndDrawWorld`) binds the cloud texture to the normal stage and
     draws each poly with Gouraud vertex colour (LightScaleMaps of the vertex BGRA + dynamic lights) and the cloud
     UVs, blend off.
  2. It then queues the poly on its base texture's lightmap-pass queue, so the base texture is multiplied over it
     by the world's second pass: fb = cloud × vertexLight × texture.
- **One-pass mode:** the cloud is bound to the lightmap stage (stage 1) and the poly is drawn after the lightmapped
  polies (strict `r_DrawSinglePassLMPolies` 0x3da30 defers them, newest first).
  - The cloud is bound only when the panning-sky info has a cloud texture (a failed bind is ignored). Otherwise
    no texture is bound.
  - `r_UpdatePanningSkyUV` runs after the bind, so its scale comes from whatever texture is bound to stage 1.

## Uncertainties
- Whether the engine sorts the SceneDesc sky list (the renderer does not).
- How SkyScale enters the sky view matrix (scale of the sky box around the sky camera, or of the camera
  translation).
