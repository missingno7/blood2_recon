# d3d.ren port notes (Blood II 2.1): index

The specification for GPU-renderer consumers (d_ren). The ABI is in `../renderer_port_abi.md`, with the header
`recon/renderer/include/lt1_port_abi.h`.

**Confidence labels used in every note:**
- **strict** -- from an EXACT_MATCH / FUNCTION_MATCH_STRICT body;
- **near** -- semantics fixed, register-allocation-only difference;
- **native-read** -- read directly from the native instructions; the source is not yet strict;
- **candidate** -- from the candidate source only;
- **guess**.

| note | covers |
|---|---|
| `model.md` | model pose → core → backend → mesh, frame lighting, model hook |
| `sprite.md` | billboard / rotatable sprites, no-Z list |
| `particles.md` | particle queue, driver, batch |
| `worldmodels.md` | world-model queues and transforms, solid and translucent draws, dynamic lights |
| `sky.md` | sky portals, sky camera, sky objects, panning sky (cloud shadows) |
| `polygrid.md` | polygrids (height grids, env pass) |
| `linesystem.md` | line systems |
| `world.md` | world pass, lightmaps (pages, two-pass, one-pass, dynamic), fullbright, translucency order, texture conversion, 2D ordering |
| `soft.md` | soft.ren as an intent oracle (stipple translucency, alpha-mask cut-outs, ramps, queues) |

## Cross-cutting findings where the candidate source was wrong (follow native)
1. **Light colour convention:** every light loop adds `(c − (255 − c)) × falloff`, i.e. (2c − 255).
   - Sources: the strict `d3d_CalcLightAdd`; native at 0x9099, 0x339e8, 0x37969; the dynamic lightmap builder.
   - **Fixed in canonical source (2026-10-08, neutral promotions):** `d3d_world_gouraud.cpp`,
     `d3d_worldmodel_queues.cpp` and `d3d_lightmap_pages.cpp` now use the native form (they used `c × falloff`).
2. **Frame colour scale** at 0x10052a1c is GlobalLightScale / 255, used by particles. **Fixed in canonical
   `common_draw.cpp`** (2026-10-08), which used `(scale × 255) / 255`.
3. **SceneDesc +0x38 / +0x44** (light colour / direction) are never read by d3d.ren. The sprite source's use of
   +0x38 was wrong. Fixed 2026-10-08: native sprite colour is additive, clamp(obj × GlobalLightScale + grid +
   dynamic add); see `sprite.md`.
4. **Particle shadows** (PS flag 2) draw nothing: the batch returns for mode ≠ 1.
5. **Console variable "LightMap"** is 0x1004e188; the source's `g_FogEnableVar` label is a misnomer.
6. **Sky blend reset** is SRCALPHA / ONE, not SRCALPHA / INVSRCALPHA (fixed 2026-10-08; `sky.md`).
7. **Polygrid helpers never write specular** (source comment corrected 2026-10-08; `polygrid.md`).

## Highest-value open question
`world.md` §6.6: with the preferred 1555 normal format, only palette entries 246..255 have texture alpha, and the
stage-0 alpha op is texture × diffuse. A D3D-state trace of a translucent draw in the original is needed before
choosing the port's alpha source. soft.ren's strict `SetAlpha` (opacity = object alpha via stipple; alpha masks are
cut-outs) supports the interim guess there.
