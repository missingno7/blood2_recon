# Port note: world models (d3d.ren 2.1)

**Native:**
- queue test `d3d_ProcessWorldModel` 0x32c90 and `d3d_WorldModelPreFrame` 0x32c60 (**strict**);
- solid draw `d3d_DrawSolidWorldModels` 0x35110;
- translucent list driver 0x32d40 and translucent tree walk 0x337a0 (~6.5 KB, clipping inlined);
- shared per-poly light helper 0x9000 (world Gouraud path).

**Source:**
- `recon/renderer/d3d/d3d_objectqueues.cpp` (strict part);
- `d3d_solid_worldmodels.cpp`, `d3d_worldmodel_queues.cpp` (written-unproven candidates).

Every draw-path claim below was checked against the native instructions (addresses cited). Layouts:
`docs/seed_pass/renderer_port_abi.md` 2.3--2.6 and 4.4.

**Confidence labels:**
- **strict** -- from an EXACT_MATCH / FUNCTION_MATCH_STRICT body;
- **native-read** -- read directly from the native instructions; the source is not yet strict;
- **candidate** -- from the candidate source only;
- **guess**.

## Inputs
- **WorldModelInstance:**
  - +0x128 WorldData* (+0x00 current WorldBsp, +0x04 m_pOriginalBsp);
  - +0x12c m_Transform (local → world);
  - +0x16c m_BackTransform (world → local);
  - object alpha +0x33.
- **The engine owns the matrices.** `obj_SetupWorldModelTransform` (strict in both engine images) builds them.
- **Geometry:** the root node of `m_pOriginalBsp` (WorldBsp +0x44).
  - Nodes (0x34): +0x00 flags (bits 0..1 set = sentinel/leaf), +0x04 WorldPoly*, +0x08 plane*,
    +0x2c / +0x30 children.
  - Polies: surface +0x10, light links +0x18, vertex count +0x40, extra (T-junction) vertex count +0x42, SPolyVertex
    array +0x44.
  - SPolyVertex (0x18): position*, u, v, lightmap u, v, BGRA colour.
- **Scene:**
  - the view matrices (ViewParams +0x11c m_mView, +0x15c DeviceTimesProjection, +0x1dc FullTransform, +0x3b4
    camera pos);
  - `g_LightScaleMaps` (strict: `d3d_RenderScene` builds a 256-entry table per channel, map[i] = (i × scale)
    in 16.16 fixed point);
  - console variable `FixTJunc` (0x10052c58), which selects the extra vertex stream.

## Queueing (strict, `d3d_ProcessWorldModel`)
- Skip the model if its **current** WorldBsp has 0 polies.
- **Translucent** iff surface flag bit 3 (0x8) of `polies[0]->surface` of the current BSP is set. Otherwise
  **solid**.
  - **Object alpha is not consulted.** A world model with alpha < 255 and an opaque first surface is drawn solid
    (opaque).
- There is no renderer-side frustum or visibility test. The engine decides which world models are in the object
  list.
- Draw order:
  - group 2 (solid world models, right after solid models);
  - group 8 (translucent world models, after line systems and before sprites);
  - within a group, reverse of the engine's order (see ABI §5).

## Transform (native-read; answers d_ren's "World models" question)
For each world model:
1. **Save** the camera's m_mView and m_FullTransform.
2. **Set** `m_mView' = m_mView × m_Transform` (0x352ed..: element [r][c] = Σk view[r][k] · T[k][c], reading
   T at +0x12c/+0x13c/+0x14c/+0x15c for column 0). Then `m_FullTransform' = DeviceTimesProjection × m_mView'`.
3. **Draw** `m_pOriginalBsp` geometry in model-local space through these matrices, so the vertex positions
   are never rewritten.
4. **Restore** both matrices.
- Matrix convention: row-major DMatrix with column vectors (p' = M·p), translation in m[i][3]. In a GPU port, the
  model matrix is m_Transform, used as-is (transpose for a row-vector API).
- **Solid models only:** the camera position is taken into model space with `m_BackTransform × ViewPos` (0x35bee..)
  and used for back-face culling.

## Solid world models (native-read, 0x35110)
- `r_StartDrawWorld(0)` (strict) selects the poly functions and the lightmap stage states, exactly as for the main
  world in normal mode. `r_EndDrawWorld(0)` flushes the queues after each model.
  - **So solid world models are lightmapped like the world.** Their lightmaps belong to the original BSP's polies.
- **Walk:** an explicit stack (1000 entries) over the original BSP:
  - visit the node's poly;
  - push child 0 if it is not a sentinel;
  - continue with child 1.
  - **This order is fixed**, independent of the camera side: it relies on the Z buffer.
- **Per poly:**
  - Back-face cull: draw only if `n · camLocal − d > 0.0001` (constant 0x10059034).
  - Surface flag 0x4 (invisible) → skip.
  - Then dispatch:
    - no texture (+0x48 == 0) → flat;
    - flag 0x80 → the lightmap function;
    - flag 0x8000 → the panning-sky (cloud-shadow) function;
    - otherwise → Gouraud.
  - The function choice per mode is in `r_SetPolyFunctions` (strict, `d3d_draw.cpp:521`). It is covered in
    `world.md` §3.
- Render state: as for the world's solid pass, before `d3d_SetTranslucentObjectStates` (blend off, Z write on).

## Translucent world models (native-read, 0x32d40 / 0x337a0)
- **Per model:** set the frame byte 0x10052a14 = object alpha (+0x33), then the same view / full-transform
  substitution as above (**no** back-transformed camera).
- **Walk:** the same fixed stack order. Per poly, skip only if there is no poly or the surface flag 0x4 is set.
  - **No back-face cull** (no plane test in 0x337a0), so both sides of every polygon are drawn.
  - **No lightmaps:** the 0x80 / 0x8000 flags are not tested. Every textured poly takes one Gouraud-style pass.
- **Vertex colour:**
  - `r = LightScaleMap.r[v.R]`, `g = LightScaleMap.g[v.G]`, `b = LightScaleMap.b[v.B]`: the pre-lit BGRA
    vertex colour (SPolyVertex +0x14) scaled by GlobalLightScale;
  - `a = object alpha`;
  - then dynamic lights are added (below).
- **Vertices:** the base stream (count +0x40, array +0x44) when FixTJunc = 0. Otherwise the extra stream
  (count +0x42, array after the base vertices).
  - The light loop always iterates the base count (+0x40), even when the extra stream is used (native 0x33a41).
- **Clip/project:**
  - transform with the substituted matrices;
  - clip in camera space against near, left, top, right, bottom, far (only the planes in the clip mask; the mask is
    always 0x3f here);
  - project;
  - multiply UVs by the bound texture's u/v scale;
  - `DrawPrimitive(TRIANGLEFAN = 6, 0x1c4, …, 0x1c = DONOTCLIP|DONOTLIGHT|DONOTUPDATEEXTENTS)` (0x3508a..0x350af).
- **Texture:**
  - no texture → `d3d_DisableTexture` and draw untextured;
  - bind failure → draw the poly flat (`r_ReallyDrawFlatPoly`, call 0x34fea).
- **Render state (strict for blend/Z):** under `d3d_SetTranslucentObjectStates` (SRCALPHA / INVSRCALPHA,
  Z write off, Z test on). The stage ops are inherited (guess: texture × diffuse).

## Dynamic lights (native-read; also applies to Gouraud world polies via helper 0x9000)
- **Per light link of the poly (+0x18):**
  - plane test: skip if |n · L − d| ≥ radius;
  - then, per vertex with |v − L|² < r², add `(c − (255 − c)) × (1 − |v − L| / r)` per channel. The value is
    truncated (FISTP with round-to-zero) and clamped to 0..255.
- **The (2c − 255) form is the LT1 light-colour convention:**
  - the strict `d3d_CalcLightAdd` (3d_ops.cpp:55) uses the same `c - (255 - c)` with an extra 0.7 for objects;
  - native: fsubr 255 / fsubp at 0x339e8 (translucent world models), 0x9099 (world Gouraud) and 0x37969 (the
    dynamic-lightmap unit).
  - So a light colour of 128 adds almost nothing, and colours below 128 **darken**.
  - The candidate sources (`d3d_worldmodel_queues.cpp` `r_ApplyWorldModelLights`,
    `d3d_world_gouraud.cpp` `d3d_ApplyGouraudPolyLights`, `d3d_lightmap_pages.cpp` `d3d_ApplyWorldPolyLights`)
    formerly added `c × falloff`. They were corrected to the native form on 2026-10-08 (neutral promotions, no
    strict change). The bodies are still not strict.
- **Space quirk (native-read):** the vertex positions are the model-local positions of the original BSP (copied
  before the transform), while the light position is the light object's world position (+0x38, 0x33954..).
  - So on a world model that has moved from its original placement, lights are evaluated at the wrong place.
  - A faithful port reproduces this; a "fixed" port would transform L by m_BackTransform. Record which one d_ren
    chooses.
  - For solid world models, the same applies to the world poly functions (the queue functions receive local
    vertices). See `world.md` §4.3.

## Uncertainties
- The stage colour/alpha ops in the translucent group are inherited, not set: confirm with a D3D trace.
- Fog on translucent world models: d3d.ren uses **table (pixel) fog** (FOGTABLEMODE LINEAR, strict
  defaults; `world.md` §1). So the per-vertex specular-alpha fog term does not matter unless CoolFog switches
  table fog off (then `model.md`'s CoolFog path applies to models only).
- The current BSP (WorldData +0x00) is used only for the translucency test. Whether it can differ from the original
  BSP in Blood II: guess, they are the same data.
