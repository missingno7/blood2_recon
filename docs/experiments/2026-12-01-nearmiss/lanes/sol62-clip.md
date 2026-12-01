# sol62-clip — SDK clipper stack allocation

**Status: done, falsified-mechanism handoff.** The six soft SDK clippers still differ by eight bytes each. The tests identify where the four homes come from and rule out the tested statement order, local staging, and inline-boundary explanations. A source change that produces a strict gain remains open.

## Target and strict facts

d3d_clip.obj is built from recon/renderer/d3d/d3d_clip.cpp. The two SDK 24.2a images use the manifest's Intel C++ **2.4 P98012** toolchain. Retail D3D uses 3.0. Retail soft does not build this TU. In retail D3D the corresponding six DoClip bodies are already EXACT_MATCH under d3d_model_draw.obj. The plain wrappers in this TU are SDK-only.

| Function | Extent | Soft SDK RVA | First differing byte | Soft SDK before → retained | D3D SDK RVA | D3D SDK before → retained |
|---|---:|---:|---:|---|---:|---|
| ClipNear | 720 | 0x63f0 | +0x1b8 | UNPROVEN, 8 → 8 | 0x97b0 | EXACT_MATCH → EXACT_MATCH |
| ClipLeft | 720 | 0x66c0 | +0x1ba | UNPROVEN, 8 → 8 | 0x9a80 | EXACT_MATCH → EXACT_MATCH |
| ClipTop | 704 | 0x6990 | +0x1b4 | UNPROVEN, 8 → 8 | 0x9d50 | EXACT_MATCH → EXACT_MATCH |
| ClipRight | 704 | 0x6c50 | +0x1b4 | UNPROVEN, 8 → 8 | 0xa010 | EXACT_MATCH → EXACT_MATCH |
| ClipBottom | 720 | 0x6f10 | +0x1ba | UNPROVEN, 8 → 8 | 0xa2d0 | EXACT_MATCH → EXACT_MATCH |
| ClipFar | 720 | 0x71e0 | +0x1b8 | UNPROVEN, 8 → 8 | 0xa5a0 | EXACT_MATCH → EXACT_MATCH |

The six extents total 4,288 B. In ClipNear, the first divergent instruction begins at +0x1b6 and its displacement begins at +0x1b8. The four fstp/fld pairs start at +0x1b6, +0x1ef, +0x228, and +0x261. Baseline EBP subtractions are 0x120, 0x118, 0x110, 0x108. The soft SDK oracle uses 0x108, 0x120, 0x118, 0x110. Both reserve 288 B. Channel order is R/G/B/A in both. The integer conversion outputs and all other compared bytes agree.

## Operation evidence

The 2.4 driver ignores the -Qoption,2,... flags. The lane harness captures its command with -# and passes the print options directly to the pinned mcpcom.exe. The SDK pre-phase-3 graph and symbol-table traces are identical across the two renderer defines. For each of the six clippers, the plain driver objects and print-only diagnostic objects have identical function bytes and relocation targets. Even the soft SDK build's six emitted bodies verify EXACT_MATCH against the D3D SDK oracle. Object metadata can differ across these compiles.

| ClipNear color | Input packet | Input store operation ID, pre-2 → pre-3 | Allocated input offset | Baseline EBP subtraction | Soft oracle EBP subtraction | Earliest result operation ID / fixed offset |
|---|---|---|---:|---:|---:|---|
| R | INLINE_2 | 223 → 151 | 0 | 0x120 | 0x108 | 239 / 232 |
| G | INLINE_3 | 239 → 229 | 8 | 0x118 | 0x120 | 255 / 236 |
| B | INLINE_4 | 255 → 245 | 16 | 0x110 | 0x118 | 271 / 240 |
| A | INLINE_5 | 271 → 261 | 24 | 0x108 | 0x110 | 160 / 228 |

The four F32 operands are argument copies for the existing inlined RoundFloatToInt(float). They are unallocated at the pre-phase-2 symbol table, then occupy the 8-aligned prefix at offsets 0, 8, 16, 24 before bInside at 28 in the pre-phase-3 table. Phase 3 already receives these operand offsets on its initial translation. The separate nResult integers show the regular fixed-packet order A/R/G/B by their minimum IDs. This is the inline-argument prefix described by ICL-LOC-05, outside the fixed-automatic walk in ICL-LOC-04. The usual minimum-ID formula cannot by itself predict an input-slot rotation here. The tested forms never reversed the rank of the four surviving input references while retaining native RGBA execution. The precise insertion point inside phase 2 remains open.

The needed map is R/G/B/A execution with argument homes 24/0/8/16. Red must acquire the final home while its arithmetic and byte store still execute first. An unconditional common output cannot satisfy both SDK oracles because their preferred mappings differ at the same four instruction pairs.

## Tests and falsifiers

The probes were confined to ClipNear before any prospective shared change. The late include control covered the six wrappers. A source form qualified for whole-image search only if it gained a strict soft SDK row and lost no strict object peer.

| Form | Predicted discriminator | Observed result |
|---|---|---|
| Split red interpolation into a named float | Separating calculation from conversion might move the red argument reference behind the other three | IDs 150/231/247/263 vs 151/229/245/261. Homes and target bytes identical to baseline, 8 differences. |
| Nested channel helper for R, for G/B/A, or for all | Red-only nesting could cause its rounding argument to be reserved after the direct calls. The other placements control for direction and common nesting. | R-only 187/224/240/256, G/B/A 151/232/243/254, all 187/227/238/249. Each keeps 0/8/16/24 and the baseline 720 B body with 8 differences. |
| Execute G/B/A/R | Putting red last might rotate homes independently of the final execution order | Color homes rotate, and the code now executes G/B/A/R. Soft SDK 20 differences and D3D SDK 12, both starting at +0x1a0. D3D SDK peer check drops from six strict to five. |
| Stage all four float interpolations in RGBA or GBAR order, then round in RGBA order | Initializer order might rotate argument homes while preserving conversion order | Both use argument IDs 202/266/271/276, still at 0/8/16/24. Both retain 720 B with 494 differences, first +0x5. |
| Stage rounded color bytes before writing them | Decoupling conversion and store might leave the native body with a different allocation order | Conversions still follow RGBA order, with input IDs 151/228/243/258. 271 differences, first +0x5. |
| Expand the existing ClipExtra statements directly in ClipNear | Removing the vertex-helper call boundary could give a distinct allocation order | IDs 143/191/208/225, same homes. Body 704 B, 567 differences, first +0x35. |
| Move the SDK clipper include after the projection definition | Genuine TU definition order could affect inlining and packet order | The inlined variable IDs change, but operation IDs and six body comparisons stay at baseline. Strict object peer checks 1 → 1 retail D3D, 6 → 6 D3D SDK, 0 → 0 soft SDK. |
| Diagnostic-only argument allocation enum control | Override the compiler's local parameter-copy allocation category to see whether it is consulted in this compile | Explicit ALLOC_AUTO and ALLOC_ESTATIC give identical graphs and bodies. This flag provided no additional evidence about the allocation pass. |

The most useful next discriminator is independent evidence of a soft SDK source or compiler-context difference that allocates red's argument copy after G/B/A while executing R/G/B/A. Shared interpolation permutations under the same compiler context would have to clear the existing D3D SDK oracle as well. The pinned Johnson sibling source already uses the RGBA statement order.

## Image summary and gate

These are accepted ledger rows and row bytes at investigation time. The after column describes retained source. The scope was object-level diagnosis.

| Image | Accepted rows / bytes | After |
|---|---:|---|
| Client.exe | 2,286 / 358,314 | Outside the TU's scope |
| Server.dll | 1,678 / 189,199 | Outside the TU's scope |
| d3d.ren | 384 / 252,608 | TU retains the 224 B EXACT_MATCH projection at 0x50f0 |
| soft.ren | 154 / 29,680 | Outside the TU's scope |
| d3d.ren@sdk24.2a | 268 / 98,720 | TU retains six EXACT_MATCH clipper rows |
| soft.ren@sdk24.2a | 139 / 26,016 | Six clipper rows remain UNPROVEN |
| softsnd.dll | 182 / 21,462 | Outside the TU's scope |
| ima.dll | 90 / 7,055 | Outside the TU's scope |

The lane produced a diagnostic handoff. Each search candidate needed a strict gain with zero strict peer losses, and no probe met that precondition. Promotion was outside lane scope.

- clipnear-operations.tsv records minimum surviving input operation IDs and offsets per probe.
- soft-early.log, soft-p2.log, soft-p3.log, and d3d-p2.log contain the compiler traces.
- soft-diagnostic-metrics.txt records per-target extent, first byte differences, and verifier outcomes.
- diagnose.py and compare.py reproduce the lane-local traces and comparisons.
