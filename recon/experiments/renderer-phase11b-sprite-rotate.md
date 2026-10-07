# Phase 11b rotatable sprite probe (private)

Oracle/tool environment: `BLOOD2_ORACLE_ROOT=D:\Prog\blood2_recon`, `PYTHONHASHSEED=0`. Oracles were read statically and by the unchanged whole-module verifier; neither image was executed or modified. Candidate work stayed under `candidates/phase11b_sprite_rotate/` and ignored `build/renderer_phase11b/`.

The current canonical control was SHA-256 `61eb60321aa056f58b5b83e14be16a138bf538f4f121285cf7462a7884fcd603` (46,352 B), matching canonical source at the time of the control. The all-four probe preserved strict counts with zero regressions, conflicts, missing entries, or protected failures: B2 D3D 183, B2 software 132, SDK D3D 158, SDK software 114.

## Candidate: HPOLY layout/lookup correction

Private source: `drawsprite.cpp`, SHA-256 `9ff1f291718d17e19a5005c14301656f2fc5337c85ef93965b450f77a68ab4f7` (48,116 B). The overlays and labels remain OURS. Static B2 D3D flow at the target supports: `g_pMainWorld` null check; HPOLY high word `0xffff` selects `MainWorld+4`; otherwise the index is bounded by `MainWorld+0xa4` and the model-data array is at `+0xa0`; world data contains its BSP pointer at `+0`; the common `WorldBsp` has node count at `+0x14` and node array at `+0x10`; each canonical `Node` is `0x34` bytes and stores its poly pointer at `+4`. The poly surface is at `+0x10`, vertex count at `+0x40`, vertices at `+0x44` with `0x18` stride. `de_world_lt1.h` independently defines these exact `WorldBsp_t` and `Node_t` offsets. The prior candidate used the wrong BSP/list offsets, direct poly-pointer array, `m_pOriginalBsp`, and extra null guards. The target load at absolute `0x10052a60` is the canonical `g_pMainWorld` slot: target `r_InitFrame` at manifest RVA `0x135c0` writes/reloads it, while common_draw.cpp assigns `g_pMainWorld` there. `g_FrameRenderContext` is separately pinned at RVA `0x52a6c`. Software layout is separately retained under `RENDERER_SOFT`; canonical world/scene/object tags remain in place.

All-four probe versus accepted baseline: B2 D3D 183/183, B2 software 132/132, SDK D3D 158/158, SDK software 114/114; zero strict losses/conflicts/missing/protected failures. Target function remains UNPROVEN:

| Image | Candidate COFF size / target extent | Unmasked differences | First difference |
|---|---:|---:|---:|
| B2 D3D | 5,248 / 7,565 B | 4,936 / 5,076 | +0 |
| SDK D3D | 3,056 / 6,535 B | 2,804 / 2,940 | +0 |

The prior same-source control was 5,248 B / 4,936 of 5,076 at +0 in B2 and 3,072 B / 2,830 of 2,956 at +0 in SDK. The layout correction leaves B2 unchanged and reduces SDK's differing-byte count by 26; this is source-layout evidence, not strict credit.

## Falsified organization hypotheses

1. Expanding all of `r_ClipSprite` into `r_DrawRotatableSprite` increased B2 to 6,736 B and 6,312/6,536 differences at +0; SDK was 3,072 B and 2,801/2,956 at +0. The all-four gate refused it because B2 `d3d_TransformSpriteVerts` lost EXACT_MATCH and SDK `TLVertex::ClipExtra` disappeared. Frozen rejected source is ignored `build/renderer_phase11b/drawsprite_expand_clip_rejected.cpp`, SHA-256 `7b72b6494b44f53090712fd9d12586d2a72a2c35dadaac2351ad694cd51e5c8b`.
2. Expanding the current `r_SpriteColor` body into the rotatable routine added the direct `w_GetLightVal` and `d3d_CalcLightAdd` calls. Target D3D SDK has repeated floor calls in its light-table path; this is consistent with richer inline light handling, but the trial worsened raw deltas (B2 5,712 B / 5,338 of 5,500; SDK 3,776 B / 3,436 of 3,616; both +0) and lost B2 `d3d_TransformSpriteVerts` EXACT_MATCH. Do not describe this as a match.

## Current conclusion and residue

The best private source-faithful candidate is the HPOLY layout/lookup correction above. The whole-TU preservation probe is clean, but the single-function strict gate remains refused because no EXACT_MATCH / FUNCTION_MATCH_STRICT gain exists. The main residue is structural: target has the HPOLY selection and clipping loop directly in the 7,565/6,535-byte function; candidate emits a call to `r_ClipSprite`. Removing several unsupported guards alone does not naturally inline that body. SDK keeps the six plane helpers as calls; B2 expands its plane passes. No source changes are ready to promote.



