# Ownership follow-up for the private data closure

Scope: read-only ownership matching of the 14 neutral link names in `renderer_data_closure.cpp`. Revised source is `renderer_data_closure_owner2.cpp`; the already-reviewed proposal and canonical sources were not edited. No build or gate ran.

## Replacements supported by exact identities

| CVar | B2 / SDK target RVA | Existing canonical name and type | Native identity evidence | Proposal binding |
|---|---:|---|---|---|
| `LightModels` (B2 row 79 / SDK row 78) | `0x4e168` / `0x44168` | `g_CV_DynamicLight`, `int`, declared in `recon/renderer/common/3d_ops.cpp` | `d3d_CalcLightAdd` reads image VA `0x1004e168` at B2 instruction `0x12d55` in body `0x12d40`; SDK body `0x14200` reads `0x10044168` at `0x14215`. CVar rows point to those same addresses. Both data words initialize to 1. | Defines `g_CV_DynamicLight = 1` as the missing storage provider; `LightModels` links to it. This is distinct from CVar `DynamicLight` at B2 `0x4e164` / SDK `0x44164`, which remains `g_CV_DynamicLightWorld`. |
| `ModelFullbrite` (B2 row 80 / SDK row 79) | `0x4e16c` / `0x4416c` | `ours_ModelStateGate4e16c`, `uint32`, declared at `recon/renderer/d3d/d3d_model_backend.cpp:84` | `d3d_model_backend` body B2 `0x29190` reads image VA `0x1004e16c` at `0x2940e` and `0x298e3`; SDK body `0x27300` reads `0x1004416c` at `0x27515` and `0x2792e`. CVar rows point to those addresses; initial word is 1 in both. | Defines the existing symbol with value 1 and links via the measured 32-bit pointer view. |
| `LodOffset` (B2 row 85 / SDK row 84) | `0x52b7c` / `0x48b6c` | `ours_ModelBaseFrame`, `uint32`, declared at `recon/renderer/d3d/d3d_model_core.cpp:180` with B2 RVA comment | B2 model body `0x11230` reads image VA `0x10052b7c` at `0x113d7`; SDK body `0x11250` reads `0x10048b6c` at `0x113f9`. CVar rows point to those addresses; initial word is zero in both. | Defines the existing symbol with value zero and links via the measured 32-bit pointer view. The canonical symbol is `ours_ModelBaseFrame` (not `ours_ModelFrameBase`). |

## Remaining 11 neutral storage targets

Exact-RVA source scans across `recon/**/*.cpp` and `recon/**/*.h` found no other declarations or address comments for: `SoftBrightScale` (`0x52c90` / `0x48c80`), `Texture4444` (`0x52ba8` / `0x48b98`), `ModelDist1..3` (`0x4e134/0x4e138/0x4e13c` / `0x44134/0x44138/0x4413c`), `BrightRamps` (`0x52c44` / `0x48c34`), `MipmapDist` (`0x4e118` / `0x44118`), `ClearScreen` (`0x4e14c` / `0x4414c`), `Force2Pass` (`0x52bdc` / `0x48bcc`), `BumpMap` (`0x52b98` / `0x48b88`), and `ShadowLight` (`0x52b88` / `0x48b78`). A static whole-function memory-operand scan also found no direct code references to these targets in either D3D image. This does not prove the variables are unused; they remain neutral source labels until stronger ownership evidence appears. Their observed initial words and `.data` sections remain recorded in `console_variables.tsv`.

Table verification remains the earlier result: B2 95/95 and SDK 94/94 rows match on names, pointer field/type and target RVA, default bits, and initial handle. This follow-up changes only proposed storage ownership for three rows; it earns no strict-byte credit by itself.
