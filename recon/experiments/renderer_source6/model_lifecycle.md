ď»ż# Model module lifecycle audit and private source proposal

## Scope

This note covers the current private proposal `d3d_model_module_lifecycle.cpp` and the B2.1 native lifecycle cluster. It does not change canonical source, atlas, manifests, provenance, or accepted state.

## Measured native bodies

| Function | B2.1 RVA | Native mapped extent | B2.0 identity | Direct calls |
|---|---:|---:|---|---|
| `r_SetupWarbleTable` | `0x12a60` | `[0x12a60,0x12b01)`, 161 bytes | Same algorithm/body as B2.0; not byte-hash asserted here | `0x41300` |
| `d3d_ModelTerm` | `0x12b10` | `[0x12b10,0x12be6)`, 214 bytes | Byte-identical per source5 native comparison | `0x8e90`, `0x164a0` |
| `d3d_ModelInit` | `0x12c10` | `[0x12c10,0x12d32)`, 290 bytes | Byte-identical per source5 native comparison | `0x41300` |
| `ours_ReleaseModelModuleInterface` | `0x8e90` | `[0x8e90,0x8ebb)`, 43 bytes | Strict candidate match reported by source5 receipt | indirect COM vtable slot `+8` |

The source5 lifecycle receipt reports the release helper newly strict in both B2.1 and SDK 24.2a. The larger callbacks remain non-strict: Setup differs in 128/140 unmasked bytes (B2.1), Term 166/172, Init 189/192. SDK residuals were Setup 149/156, Term 165/172, Init 190/192. These are whole-body codegen gaps, not near-strict wins.

The SDK24.2a linked counterparts in the current provenance notes are Setup `0x13f20` (163 bytes), Term `0x13fd0` (214 bytes), and Init `0x140d0` (292 bytes). The native helper `0x8e90` corresponds to SDK `0xade0`. Addresses are evidence links only; no source-origin identity is claimed.

## Corrections represented in the private proposal

* Setup and Init each contain the table-building loops. Init does **not** call Setup or a shared builder. Both loops call `0x41300` and write the two tables at `0x5242c` and `0x524ac`.
* The table generation reads the float scale at `0x52c50`, clamps from its raw DWORD bits, builds 32 sine values with double intermediates, then computes adjacent differences. The byte-level comparison is `scaleBits > 0x80000000` to zero negative nonzero encodings, followed by signed `scaleBits > 0x3f800000` to clamp values above one. Negative zero survives.
* Init first clears the normal-vector trio at `0x52378..0x52380`, duplicates table generation, clears the model allocation pointers/capacities, ties the solid list `0x523f0`, zeroes warble phase/scale, then ties translucent list `0x523e4`.
* Term's first cleanup is a real pointer loop over three pointer slots at `0x52378`, `0x5237c`, and `0x52380`, conditionally calling `0x164a0` and clearing each non-null slot. The previous candidate's local `void **scratch[3]` was not native, and indexing from the address of an independent global was rejected. The current private three-TU proposal defines one standard `void *ours_ModelNormalScratch[3]` provider in `d3d_model_core.cpp`; lifecycle and callback copies declare that same array. All former `ours_ModelNormalVectors`, `ours_ModelVectorScratchB`, and `ours_ModelVectorScratchC` references now use indices 0, 1, and 2. Core buffer allocation iterates over the real array slots, preserving the existing allocation order and early-failure behavior.
* Remaining Term order: free/clear index buffer `0x5239c`, visibility buffer `0x523a4`, 94B buffer `0x52374`, 94A buffer `0x52394`, pose A `0x52384`; clear capacity `0x5234c`; free/clear pose C `0x52388`, pose B `0x52344`; call release helper `0x8e90`.
* `0x8e90` calls the interface object's vtable entry at `+8`, clears pointer storage `0x522d4`, and clears state word `0x522d0`. The COM-like contract is measured; the original producer identity and semantic name of those two globals remain unresolved and are still OURS names.

`0x41300` is the call-linked shared sine entry used by both Setup and Init. This is not a runtime callback/function-pointer seam. `0x164a0` is the shared free helper used by Term. The `r_SetupWarbleTable` call in `d3d_draw.cpp` occurs from the frame setup when the warble scale changes; Setup then updates table contents. Init independently regenerates the same tables during module initialization. The cleanup path is separate from table generation and ends at `0x8e90`.

## Inventory reconciliation

The generated atlas in `analysis/atlas.json` is behind current canonical source: it still marks lifecycle bodies `0x12a60`, `0x12b10`, `0x12c10`, callback bodies `0x10de0`, `0x10e7c`, and `0x12e60` as unresolved despite current reconstructed TUs. Do not use those stale status labels as current coverage. The source5 receipts are current evidence for current candidate convergence.

Current near-rank data does not show a promising complete model TU: lifecycle Setup/Term/Init have diffs 128/166/189; model callbacks `0x10de0`, `0x10e7c`, `0x3f200`, and `0x12e60` have diffs 116/1227/380/599. The Release helper at `0x8e90` is the one strict lifecycle item. The remaining shared closure issue is ownership of `0x522d4` / `0x522d0`, plus ordinary-source code generation for the repeated warble loops and cleanup loops. The small unmapped entries remain independently classified; they are not padding by size alone.

## Validation

This is an evidence-backed private source proposal only. The three complete TU copies are `d3d_model_core.cpp`, `d3d_model_callbacks.cpp`, and `d3d_model_module_lifecycle.cpp` in this directory. No builds, searches, gates, source promotions, canonical edits, or status edits were run as part of this follow-up.

Publication update: the root corrected private int32 to the existing Windows long type and published the complete3TU region through gate033344685414Z. SDKTerm165->42,+193; B2Term166->129,+10; protected helpers retained. Raw-bit clamp/table math is now in both Setup and Init; this intentionally expands the earlier synthetic helper.
