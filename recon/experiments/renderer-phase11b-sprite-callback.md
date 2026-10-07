# Phase 11b camera-facing sprite callback experiment

Scope: D3D camera-facing callback body only in the complete `drawsprite.cpp` TU. No canonical or manifest changes. The candidate began as a byte-identical copy of current post-increment01 source and preserves the coordinator's current file header.

Candidate: `candidates/phase11b_sprite_callback/drawsprite.cpp`  
SHA-256: `97DCE4EC607704D28F0485AA8EC0D895047E9B2B7C5BECB39856650B396A268C`  
Probe config names the absolute candidate path; compiled objects are under `candidates/phase11b_sprite_callback/objects/`.

## Hypothesis and falsifier

Hypothesis: the B2 D3D `r_DrawSprite` target's `FLAG_SPRITEBIAS` branch adjusts each clipped vertex through the device-times-projection matrix, preserving screen XY from the ordinary projection and using shifted Z/rhw. Static B2 code at `0x32b32` tests flag mask `0x40`; the set branch computes a depth offset and calls `0x2e6d0` once per 0x20-byte TL vertex. AVP2's descendant `src/d3dren/sys/d3d/drawsprite.cpp` describes the same bias and uses `SPRITE_POSITION_ZBIAS = -20` with a near-plane correction. This is source-backed semantic evidence, not proof of exact LT1 behavior.

Falsifier: a different B2 helper interpretation, near-plane rule, or projection result than the AVP2 descendant's original-XY / shifted-Z-rhw sequence. The target's helper body uses statically observed projection constants but is not proven identical to the descendant implementation.

Change: represented the helper as the separate ordinary function `OURS_D3D_BiasProjectSpriteVertex`, called once per clipped vertex. Its projection body reuses the ordinary source operations from the existing STRICT `ProjectVertexWithBias` in `recon/renderer/d3d/d3d_clip.cpp` at B2 `0x50f0` (224 B), with the opaque local `ViewParams` declaration addressed through member offset `+0x15c`. It uses `z += -20` and a near-plane correction from `g_NearZ`. The ordinary path still uses the existing `r_ProjectSpriteVerts` helper.

## Static ABI and extent evidence

B2 D3D `0x2e6d0` is 220 bytes (`x86disc` extent `0x2e6d0..0x2e7ac`); the next function starts at `0x2e7b0`. The helper has no prologue and returns at `0x2e7ab`. At callback callsite `0x32bd0`, a vertex address is written to both first and second stack-argument slots and the depth offset is written to the third slot, establishing the effective ABI `TLVertex *destination, DVector *source, float bias`. The caller passes the same vertex address for destination and source. The callee reads source offsets `+0/+4/+8` and writes destination offsets `+0/+4/+8/+0xc` (x/y/z/rhw).

The callee reads the matrix coefficients statically addressed at `0x100526c0..0x100526f4` plus divisor `0x10058f50`; these fall within the global ViewParams device-times-projection data according to the reconstructed member layout (matrix starts at +0x15c). The candidate gets that matrix through `g_ViewParams` at the same member offset. The existing strict projection helper provides stronger ordinary-source evidence for the arithmetic but does not prove that the sprite helper target has identical bytes or context. Only those static reads and member offsets are asserted; names for binary globals remain inferred.

SDK D3D `r_DrawSprite` at `0x2c598` has no direct call corresponding to `0x2e6d0`: its direct call list contains `0x14330`, `0x20a20`, indirect `ecx`, three calls to `0x36f10`, `0x14200`, the six clipper calls `0x97b0/0x9a80/0x9d50/0xa010/0xa2d0/0xa5a0`, indirect `eax`, and rotatable helper `0x2a9d0`. Therefore the new helper is mapped only to B2 D3D; no SDK counterpart is claimed.

## Probe results

| Image | Baseline strict | Candidate strict | Regressions | Protected | Conflicts | Missing |
|---|---:|---:|---:|---:|---:|---:|
| B2 D3D | 183 / 39,264 B | 183 / 39,264 B | 0 | 0 | 0 | 0 |
| B2 software | 132 / 16,176 B | 132 / 16,176 B | 0 | 0 | 0 | 0 |
| SDK D3D | 158 / 35,760 B | 158 / 35,760 B | 0 | 0 | 0 | 0 |
| SDK software | 114 / 14,000 B | 114 / 14,000 B | 0 | 0 | 0 | 0 |

D3D callback diagnostics remain `UNPROVEN`: B2 target extent 9,378 B, candidate 5,648 B, 5,225 differing bytes at expected RVA `0x307b8`, first difference +0. SDK target extent 5,424 B, candidate 2,272 B, 2,054 differing bytes at expected RVA `0x2c598`, first difference +0. The mapped B2 helper candidate is 240 B versus target 220 B, with 140 differing bytes and first difference +3 at expected RVA `0x2e6d0`. The D3D callback diagnostic has shifted across variants; raw-byte movement is not evidence of correctness.

No promotion attempted: there is no strict gain. No first-difference image artifacts were produced for the strict-zero candidate; function diagnostics are in `report.json`. Software body untouched.

Remaining D3D callback gaps: authentic texture-cache/resource path and texture extents/UV range, fog/specular alpha, special sprite branches, exact clipping order and callback control flow. The broad D3D target size gap remains unresolved. Descendant AVP2/Jupiter code is evidence only; no oracle was executed or modified.
