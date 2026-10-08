# Port note: soft.ren as an intent oracle (deliverable 6, minimal)

soft.ren is Blood II's software renderer. It shares `common/` with d3d.ren. For a GPU port it matters only where it
shows **what the engine intends** in cases where d3d.ren's hardware path is ambiguous. Its unwritten bodies stay
deferred (brief), so this note records only facts from strict code and labelled candidates.

**Confidence labels:**
- **strict** -- from an EXACT_MATCH / FUNCTION_MATCH_STRICT body;
- **native-read** -- read directly from the native instructions; the source is not yet strict;
- **candidate** -- from the candidate source only;
- **guess**.

## Translucency (strict `CPolyRasterize::SetAlpha`, soft.ren 0xa290)
- Opacity is a **screen-door stipple** chosen by object alpha only:
  - pattern = `m_pStippleMap[alpha × 100 / 256]`;
  - stippled iff alpha < 255.
  - The patterns run from 3% to 93% (strict `CSWStipple` constructor, 0x26850).
- **Texture alpha does not scale opacity.** This is the evidence behind the interim guess in `world.md` §6.6.

## Alpha masks (candidate soft `d3d_BindTexture` 0x24fd0)
- 4-bit masks become an **alpha test**: a texel below the cut-off is written as palette index 0 (transparent in the
  span drawers).
- The cut-off is TextureData +0x1e when bit 7 is set (low 7 bits), else 8.
- The per-texture average alpha (TextureData +0x1f overrides it) is kept at SoftTexture +0x44. **Guess:** it is used
  for whole-poly opacity of masked textures.
- Mask nibble order matches d3d.ren: low nibble = even texel.

## Lighting ramps (candidate `r_CalcRamps` 0x25900)
- Each palette becomes 32 brightness ramps in the screen's 555 or 565 format.
- With BrightRamps, every ramp is full colour. Note that native uses the **blue** byte for green in that branch: a
  native bug.
- Otherwise there is a per-colour boost `f = max(1, (765 − (r + g + b)) × SoftBrightScale / 765)`, and the ramps run
  linearly from f × colour (ramp 31) down to 0.
- No palette range is treated as fullbright here (candidate). Software fullbright handling is not reconstructed.

## Queues (strict `soft_objectqueues.cpp`, `drawobjects.cpp`)
- **Draw order** (strict `d3d_FlushObjectQueues`, soft branch): "solid" sprites, models (one list, no alpha
  split), solid polygrids, "translucent" sprites, particles, translucent polygrids.
  - **Guess:** "solid" sprites = the chroma-key list.
- **Sprites** are split by FLAG_SPRITECHROMAKEY (1<<4; documented in the released `basetypes_de.h:296` as "Disabled..
  doesn't do anything anymore"), **not** by FLAG_SPRITE_NOZ.
  - d3d.ren splits by NOZ (1<<7). Port d3d.ren's rule.
- **World models** are queued as bare DLinks from their own bank. There is no translucency split in the queue.

## Use for d_ren
- Treat soft.ren as a tie-breaker for intent: object alpha = opacity, and alpha masks = cut-outs.
- It is not a behaviour reference for the hardware path: no lightmap multiply, and fog/fullbright differ.
