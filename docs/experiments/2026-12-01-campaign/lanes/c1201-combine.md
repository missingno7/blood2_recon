# c1201-combine

## Pre-compile hypotheses

| Target | Hypothesis and prediction | Falsifier |
| --- | --- | --- |
| Retained region frontier | Independently useful, nonoverlapping edits can retain their individual local strict gains when combined across every image. | A combination loses a strict peer, fails to compile, or fails to retain its member gains. |
| `collision.obj!FitIntoPushawayPlanes` | Server `stack_slot_differs`: split or reorder existing primitive declarations to change the stack-slot selection near `+0xf4`. Keep the FP expressions and evaluation boundaries in place. | The Server disagreement stays at five bytes or grows, or any strict peer is lost. |
| `SoundMgr.obj!CSoundMgr::Update` | Client `regalloc_only`/`sib_order`: spelling changes to the existing integer locals and loop increments can shift temporary assignment and improve the SIB order at `+0x6bd`, `+0x6c1`, `+0x6da` and `+0x753`. | The four-byte mismatch stays or grows, or any strict peer is lost. |

The canonical diagnostic compiles calibrate the current residues and peer scope. Only existing strict verifier statuses will count as gains.

For `combine`, I selected the two `consolecommands.obj` frontier receipts from 2026-10-11 with
a shared build baseline. Their source-only patches replay exactly against `6538eaa86494`, with
current headers and manifests supplying the build context. Combining disjoint measured edits should
recover both local gains where their dependency closure is compatible. A compile error, lost peer,
or no gain over the best retained input falsifies that prediction in the current context.

The current-source `render.obj` comparison tests the retained `luna-order` variants from
2026-11-01. The same combination prediction applies to their local non-strict improvements. The
local baseline and both variants must be measured again, since the current headers and compiler
context can differ from the receipts.

The first render run exposed an undeclared `r_InitRenderStruct` and duplicate definitions on
isolated move hunks. The refined combination pass uses declaration/use dependencies and balances
split delimiters. It should test more complete source assemblies, with duplicate definitions or
lost strict peers falsifying the proposed dependency closure. Baseline-only stack declarations
and loop-spelling families are already closed for the two form pilots.

## Running the diagnostics

```powershell
python scripts/agent/source_search.py combine render.obj recon/results/20261101T052029718513Z-luna-order-e85e5a31a439.json recon/results/20261101T053033940894Z-luna-order-c6139ff31370.json --max-pairs 8 --compile-budget 55
python scripts/agent/source_search.py forms 'collision.obj!FitIntoPushawayPlanes' --module Server.dll --compile-budget 26
python scripts/agent/source_search.py forms 'SoundMgr.obj!CSoundMgr::Update' --module Client.exe --integer-type DDWORD --compile-budget 15
python -m unittest discover -s scripts/agent -p test_source_search.py
```

`combine` takes full TU files, source-only patches, or retained search receipts. A receipt can select
one member with `#variant` or `#artifact-sha256`. Receipt inputs must agree on the build-baseline
identity, and each patch must identify the exact baseline TU bytes. `--base FILE` allows a verified
historical TU snapshot. That experiment still uses current headers and manifests. Function receipts
require a whole-TU source patch with no locator overrides. Raw source files are diffed against the
chosen TU snapshot.

The batch uses the same canonical-path scratch compilation and object-wide oracle scope as
`compiler_kb try --peers`. It calls the existing TU-filtered scratch builder once per distinct source
across all manifest images, reuses one baseline, and classifies form residues with `compiler_kb`.
Each compile budget includes the baseline and all image calls. The JSON reports half-open baseline
line ranges, overlaps, alternative dependency closures, per-image metrics and a ranked Pareto
frontier. Dependencies are inferred from source, with compile failures retained as evidence.
Each exact source hash is measured once per run and saved in `build/agent/source-forms/`. Fresh runs
have their own scratch path and verification context. Differing source hashes can first be shown to
emit the same output by compiling them.

`forms` limits edits to the located body in the TU. It uses simple, typed scalar rewrites and
small control-flow and wrapper forms. `--line` narrows the source site, `--max-forms` caps the
enumeration, and `--tag` selects an independently identified residue. `--integer-type` requires a
reviewed primitive integer alias. FP rewrites preserve expression grouping and rounding points.

## Pilot totals

| Target | Images | Distinct trial sources including baseline | Compiles | Source hits / object-cache hits | Wall time | Outcome |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| Historical `consolecommands.obj` | Client | 17 | 17 | 0 / 0 | 40.408 s | 7 sources gained a local strict row. 5 single hunks failed compilation. Every compiled variant had a current accepted-peer gap. |
| Current `render.obj` | Client | 35 | 35 | 0 / 0 | 77.006 s | 6 sources reduced residue, including 4 beam assemblies. 28 sources compiled and preserved all 23 strict peers. 7 failed compilation. No new strict row. |
| `FitIntoPushawayPlanes` | Client, Server | 4 | 8 | 0 / 0 | 15.650 s | 3 forms, 0 strict gains and 0 residue improvements. |
| `CSoundMgr::Update` | Client | 9 | 9 | 0 / 0 | 21.748 s | 8 forms, 0 strict gains and 0 residue improvements. |

The four measured pilots used 69 compiler calls. The initial combination pass used 9 calls in
19.267 s for console and 20 calls in 45.831 s for render. The two independent `try --peers`
calibrations used two calls each in 2.400 s and 2.254 s. Total campaign use was 102 compiler calls.
The final form generator reproduced the source hashes of all eleven compiled variants.

### Historical console frontier

The two receipts below were members of the same `knowledge.region_frontier`. Baseline build
identity was `13a9b6b9…`, and the TU SHA-256 was `ec06a51b…`. The unchanged Git blob is at
`6538eaa86494dbdefb7216f2ee10bda77b2072de:recon/engine/units/engine_avp2/consolecommands.cpp`.
The pilot extracted it as binary subprocess stdout to preserve all line endings.
The worktree does not have the generated `analysis/leverage.json` used by `context.py next`.
`context.py best --tu consolecommands.obj` returned an empty current frontier because the TU is
closed. The historical selection used the existing knowledge index and decoded receipts directly.

- `20261011T225109065750Z-fullgame-console-1012-fc6d1c76a3df.json#5b3954a2af6b4b0ae75ba8e39263eb7d1c86d02347438133b8abe2fd114d597e`
- `20261011T224849554119Z-fullgame-console-1012-05405df60088.json#b491c652d537f0742fa5bf575789c4b511ae7a7f417e0803898f34b9d5b78814`

Run `combine consolecommands.obj` with those receipt paths under `recon/results/` and
`--base build/agent/combine-pilot/consolecommands-base.cpp --max-pairs 8 --compile-budget 60`.
Six distinct hunks produced one overlap, five hunks with prerequisites, and eight tested pair
closures. The surviving closures offered no new beam extension from the leading sources.

| Client row | Historical TU baseline | Best retained source `22c9be28bc15` |
| --- | --- | --- |
| Object-local strict | 33 | 35, with zero baseline strict losses |
| `con_MasterPalette` at `0x17980` | `UNPROVEN`, 36 B, first `+0x0` | `EXACT_MATCH`, 0 B, size 48 |
| `con_SoftSky` at `0x179b0` | `UNPROVEN`, 143 B, first `+0x0`, emitted 128 B | `EXACT_MATCH`, 0 B, size 192 |
| `con_RenderCommand` at `0x176a0` | `UNPROVEN`, 25 B, first `+0x0` | `UNPROVEN`, 25 B, first `+0x0`, emitted 32 B |
| Current accepted strict rows missing from local proof | 3 | 1 (`con_RenderCommand`) |

Hunk 0 recovers `con_MasterPalette` by itself. Isolated SoftSky hunks expose the `suffixes` and
`pClientMgr` declaration dependencies. The competing SoftSky spelling reaches zero differing
bytes at the correct size with `CODEGEN_EQUIVALENT`. The verifier still withholds strict proof.
None of the eight new closures surpassed the best retained source. Its current accepted-peer gap
disqualifies the historical source from whole-image search.

### Current render combination

The November 1 receipts share baseline `db6b1f7c…` and replay against the current TU `2beba67a…`.
Both were strict-safe in their stored summaries. The narrower two-receipt frontier retains one
representative because the other has dominated or equal measured objectives. The October console
pair supplies the pilot with two distinct historical frontier members.

Sixteen distinct hunks produced no textual overlap, six hunks with required companions, eight
compatible pair tests, and eight beam tests. A remaining non-textual conflict surfaced as a duplicate
`r_InitRenderStruct` when both move alternatives were applied. Other isolated move hunks failed
on a duplicate `r_ProcessAttachment`, an undeclared `r_InitRenderStruct`, or a split body.

Client strict stayed 23 → 23 in all successful builds. `r_ProcessAttachment` stayed `UNPROVEN`
with first raw difference `+0x16`. Both retained sources and four beam sources had 1139 B in 154
islands with emitted size 2112 B, compared with 1161 B in 123 islands and size 2096 B at baseline.
The inventory extent was 2121 B. The seven-hunk beam assembly `4b0b4b55c8f2` reproduced the
retained response with fewer hunks. The 22-byte improvement came with 31 more mismatch islands.
The baseline and the best retained objective tuple therefore remain on the ranked frontier.

### Current form pilots

| Image and function | Baseline → all forms | First raw difference | Strict object peers |
| --- | --- | --- | --- |
| Client `FitIntoPushawayPlanes` at `0x14500` | `EXACT_MATCH` → `EXACT_MATCH`, 640 → 640 B | none | 28 → 28 |
| Server `FitIntoPushawayPlanes` at `0x3503` | `UNPROVEN` → `UNPROVEN`, 5 differing B in 5 islands, 440 → 440 B | `+0xf6` | 29 → 29 |
| Client `CSoundMgr::Update` | `UNPROVEN` → `UNPROVEN`, 4 differing B in 4 islands, 2144 → 2144 B | `+0x6bf` | 49 → 49 |

The collision declaration tests swapped `minDist` with `dist`, swapped `dist` with `pushDist`,
and split the three declarations. The emitted target, including relocation identities, was
unchanged in both images for every variant. Server's `lea edx` at instruction `+0xf4` still uses
`ebp-0x78` where the oracle uses `ebp-0x74`, followed by the same five-byte x87 stack-address residue.
The scalar declaration family did not move that residue. This test varied body declarations
while the prior lane measured TU include and `PushPlane` declaration placement.

SoundMgr tested one mirrored comparison, five discarded loop increment spellings, and two splits
of existing `DDWORD` declarations. The eight forms emitted the same target as baseline, including
relocation identities. The remaining four SIB bytes are in the instructions at `+0x6bd`, `+0x6c1`,
`+0x6da` and `+0x753`. These changes to scalar spelling did not move the SIB order. The inventory
extent was 2141 B and the emitted extent 2144 B throughout.

### Wall time per measured source

Seconds are in trial order within each stage. Every console, render and SoundMgr source used one
compile. Every collision source used two compiles.

| Run | Baseline | Singles or generated forms | Retained | Pair | Beam |
| --- | ---: | --- | --- | --- | --- |
| Historical console | 2.329 | 1.844, 1.564, 1.900, 1.855, 1.659, 1.700 | 1.977, 1.729 | 1.754, 2.377, 2.623, 2.444, 1.834, 1.939, 1.797, 1.831 | |
| Current render | 2.527 | 2.417, 2.271, 2.039, 1.912, 1.319, 1.284, 1.454, 1.341, 1.820, 2.055, 2.122, 1.949, 1.938, 1.995, 1.639, 1.677 | 2.253, 2.286 | 2.525, 2.305, 2.345, 2.209, 2.050, 2.001, 2.335, 1.985 | 2.006, 1.411, 1.947, 2.174, 2.246, 2.074, 1.908, 2.031 |
| Collision | 3.766 | 3.566, 3.600, 3.702 | | | |
| SoundMgr | 2.651 | 2.404, 2.183, 2.569, 2.424, 2.503, 2.129, 2.080, 1.925 | | | |

Raw JSON for these runs is in `build/agent/combine-pilot/` (`console-final.json`,
`render-final.json`, `collision.json`, `sound.json`). The scratch results are exploratory. Zero
`search.py` runs and zero promotion attempts were needed because no current candidate gained
strict proof with all peers preserved. There is no search winner or receipt to integrate.
