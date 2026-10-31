# sol-d3dnear follow-up 1

Two strict winners are ready for the integrator: **d3d_BlitToScreen3D and r_DrawLightAddPoly are EXACT_MATCH in both D3D images**, adding four rows / 3,664 aligned function bytes. The optional d3d_Init frontier leaves 18 differing bytes in each D3D image. All three renderer searches report `safe: true` and preserve every pre-existing strict row. The Init frontier worsens the non-strict soft SDK Init copy; it adds no strict claim.

The earlier particle winner is already promoted by the coordinator as `9324da36`. This follow-up does not include that change. Earlier nine-row findings remain in [REPORT-initial.md](../REPORT-initial.md). No promotion, publication gate, commit, push or canonical source edit was performed here.

## Per-row results

Distances are masked byte diagnostics over the audited complete native extent; they are not proof. `EXACT_MATCH` below comes from the immutable whole-module renderer search, including binding checks. Sizes include compiler alignment. Retail uses ICL 3.0; SDK uses ICL 2.4 with each TU's existing flags. No VC5 allocator or declaration-count rules were applied.

| Target | Retail RVA / size | Retail before → after | SDK RVA / size | SDK before → after | Returned status |
|---|---|---|---|---|---|
| d3d_BlitToScreen3D | `0x1e990` / 896 | `16 @+0x2db` → **0** | `0x1d4e0` / 880 | `91 @+0x245` → **0** | EXACT_MATCH / EXACT_MATCH |
| r_DrawLightAddPoly | `0x192b0` / 928 | `70 @+0x17d` → **0** | `0x18bb0` / 960 | `831 @+0` → **0** | EXACT_MATCH / EXACT_MATCH |
| d3d_Init | `0x16010` / 1056 | `451 @+0x106` → `18 @+0x1d1` | `0x17560` / 1088 | `462 @+0x115` → `18 @+0x1df` | UNPROVEN / UNPROVEN |

SDK LightAdd's baseline emitted 1,024 bytes; the winner emits the complete native 960-byte extent. Blit and Init retain their baseline emitted sizes. The earlier extent audit remains applicable: retail reachable spans are 890 / 921 / 1052 bytes respectively, SDK 880 / 946 / 1081, with native alignment completing the extents above.

## Strict winners and search receipts

| TU candidate | Immutable result | `safe` | Retail strict facts | SDK strict facts |
|---|---|---|---|---|
| [d3d_optimizedsurface-winner.cpp](d3d_optimizedsurface-winner.cpp) | [20261031T200116727173Z-sol-d3dnear-3439e8b203f8.json](../../../recon/results/20261031T200116727173Z-sol-d3dnear-3439e8b203f8.json) | true | +1 strict, 6 retained; 0 losses / reference failures | +1 strict, 6 retained; 0 losses / reference failures |
| [d3d_draw-winner.cpp](d3d_draw-winner.cpp) | [20261031T195342853148Z-sol-d3dnear-217cbdf8e701.json](../../../recon/results/20261031T195342853148Z-sol-d3dnear-217cbdf8e701.json) | true | +1 strict, 15 retained; 0 losses / reference failures | +1 strict, 11 retained; 0 losses / reference failures |

Both targets were previously UNPROVEN. Blit's eight relocation sites and LightAdd's 28 sites per image passed strict binding verification. No target byte, relocation, data or IAT problem remains in those receipts. The existing structural mismatch in CreateOptimizedTiles remains unchanged in both Blit images; retail r_EndDrawWorld remains structurally mismatched in the LightAdd TU. Their statuses were not weakened. The LightAdd search also preserves the existing retail strict clippers and constructor, the SDK MatVMul row, and both static initializer rows. No sky/clip implementation was edited.

Each winning TU received one successful renderer search for its hypothesis. An earlier LightAdd search of a slightly larger equivalent candidate refused with `Canonical inputs changed during region search` and emitted no result. The refusal was respected. Ablation then removed unnecessary named coordinate locals, and the minimal candidate was searched against the current inputs without pinning or bypassing any protection.

## Blit cause and falsifiers

The winning spelling uses direct `m_Vec.x/y/z` assignments and a unit-local inline UV output operation with real `pVertex`, `u`, and `v` inputs. The helper assigns `tu` then `tv` and introduces no storage or out-of-line call in either target. Its invented name and uncertain original spelling are labelled `OURS`. A matching SetUV-shaped operation also appears in the sibling AVP2 reconstruction's sky unit; this supports the operation's shape, not the original LT1 name or exact source.

The output boundary is decisive. Baseline XYZ `Init` plus direct UV stores leaves the shared z value in EDX and loads the device too late. Direct XYZ plus the inline UV operation reproduces native ECX z reload, EDX device load, all four depth stores, and the SDK vtable schedule. Flattening every field hoists the device too early and adds a spill. Calling these differences specifically an alias-analysis effect is an inference; the measured facts establish a source-interface/lowering dependency, not the compiler's internal algorithm.

Prediction: the split XYZ/UV form must close both complete functions without a peer loss; any byte/binding mismatch falsifies it. Both searched bodies close. Independent reversal of the two helper stores also gives 0 / 0.

| Bounded form | Retail / SDK differing bytes | Interpretation |
|---|---|---|
| Direct XYZ + UV helper, final | **0 / 0** | Winner |
| Restore vector Init, retain UV helper | 16 / 688 | XYZ boundary remains decisive |
| Flatten the UV helper, retain direct XYZ | 314 / 119 | Loses native device/depth scheduling |
| XY helper + direct z/UV | 78 / 23 | Partial shape, rejected |
| XYUV helper + direct z | 0 / 687 | Retail-only closure rejected |
| Split XY and UV helpers | 0 / 687 | Same SDK loss; rejected |

Live receiver aliases, early device/texture snapshots, vector Init parameter/store order, position aliases, white-color/rhw ordering and fixed initialization loops did not produce a joint winner. Re-entry needs a measured change in the XYZ/UV operation boundary, not another independent-store permutation. [trace/winner-trace-summary.json](trace/winner-trace-summary.json) confirms print-only tracing preserves 0 / 0 and that neither target refers to the UV helper. Retail `-mIPOPT_trace=3` records all four sites as manual inline candidates; pre-phase-3 graphs are retained alongside the logs.

## LightAdd cause and falsifiers

The winner retains the existing four-byte BGRA bitfields through an RGBColor-style union and reads their packed word for vertex color copies. It copies that word in descending vertex order, 5 through 0. XY assignments are written per vertex, in the triangle order already consumed by the draw call: left/top, right/top, right/bottom, left/top, right/bottom, left/bottom. Original spelling remains uncertain and is labelled. No type size, array capacity or layout was enlarged.

The packed-word operation fixes the SDK's broad guard/conversion allocation difference. Per-vertex XY then removes the non-native x87/store schedule and keeps all six color stores together before the coordinate conversions in retail. Earlier chain-only experiments could not close this combination. Named float coordinate locals initially gave the same result but were proved unnecessary and removed before the successful search.

Prediction: the packed view, copy direction and per-vertex XY must jointly close both images while all peers remain strict. The final functions have zero differing bytes and pass strict bindings.

| Ablation / form | Retail / SDK differing bytes | Interpretation |
|---|---|---|
| Minimal packed descending colors + forward per-vertex XY | **0 / 0** | Winner |
| Remove named coordinate locals from the first closing form | **0 / 0** | Locals unnecessary; final simplified |
| Remove packed-word read, retaining the union | 62 / 836 | Aggregate copy does not reproduce native color run |
| Revert union and packed copy together | 62 / 836 | Word operation, not unused type spelling, matters |
| Forward packed-color copy order | 22 / 22 | Direction is observable |
| Reverse per-vertex coordinate order | 38 / 541 | Source XY dataflow matters |
| Packed descending copy with original coordinate chains | 404 / 42 | Extra x87 exchange / later drift remains |

All 24 whole XY-chain orders left a retail x87 mismatch; named-chain orders reached 21 / 29 but did not close. Real color aliases, vertex aliases, cached-stage capture sites, packed byte/bitfield type shapes and color-copy helper forms supplied no better result. A stage-cache partial gain was superseded by the strict winner and was not searched. These are not reasons to change declaration counts or use VC5 tie-break rules.

## Init optional frontier and remaining discriminator

[common_init-frontier.cpp](common_init-frontier.cpp) has two actual assignment conditions. `if((pTest = d3d_FindDevice(pName)) != 0)` restores native `mov ebx,0` at retail `+0x19d` followed by the common result test at `+0x1ac`. This alone changes 451 / 462 to 395 / 408. Testing the actual selected pointer in `if(d3d_InitDevice(pTest,pInit) && (pDevice = pTest))` moves the requested success copy before fallback, leaving 18 / 18.

The remaining first instruction differences are retail `+0x1d1` and SDK `+0x1df`: ours branches to failure, assigns `esi=ebx` and retests `ebx`; native branches to success, emits the failure log, then assigns `esi=ebx` in the block immediately before fallback. All other instruction differences are resulting branches, positions and padding. This is not strict proof and no new Init row is claimed.

The frontier's renderer result is [20261031T201240248624Z-sol-d3dnear-64b9895439d9.json](../../../recon/results/20261031T201240248624Z-sol-d3dnear-64b9895439d9.json), `safe: true`. Every consumer remains non-strict for Init:

| Consumer | Init differing bytes before → after | Candidate extent | First difference after | Existing strict rows retained |
|---|---|---|---|---|
| d3d.ren | 451 → 18 | 1056 | `+0x1d1` | 11 |
| d3d.ren SDK | 462 → 18 | 1088 | `+0x1df` | 11 |
| soft.ren | 485 → 109 | 1472 | `+0x1d8` | 10 |
| soft.ren SDK | **513 → 602** | 1520 | `+0x1e3` | 10 |

The soft distances above are the stock search diagnostics, not a new complete-extent audit. The soft SDK regression is non-strict and explicit; do not describe the frontier as a loss-free improvement in all four consumers. All four have zero whole-module strict losses and zero reference failures. Existing soft-gradient binding conflicts are retained in the receipt; no binding rule was changed or conflict repaired.

Meaningful new discriminators and negative results:

- FindDevice list-head pointer/reference inputs, const name, genuine copy-uppercase helper boundaries, and moving its definition after the caller are inert at 395 / 408 once the assignment condition is present. A live name-reference input adds a frame home and worsens the body.
- Live result aliases, real pointer/reference output APIs and selected-device aliases retain memory homes and extra loads/stores. They do not recover the register-only native join.
- With the now-correct return join, failure-first guards yield 429 / 442, inverted Init guard 406 / 419, explicit success labels 395 / 408, and switch/attempt-loop forms do not close. The actual selected-pointer predicate is the useful discriminator; branch permutation alone is exhausted.
- A shared success assignment or goto exit from the fallback changes allocation and loop structure broadly. Structured fallback guards likewise worsen both bodies.
- A non-inline nested requested-operation helper leaves Init too short because the complete helper chain is not expanded. An explicit inline declaration/definition restores that chain, traced as manual inline with no residual helper references, but still leaves 418 / 438 and a larger body. Inline budget alone does not explain the remaining 18-byte frontier.
- A guarded do-loop in FindDevice changes the exhausted path, while ordinary while/goto-test forms are inert. Real Init-result locals, selected-device ternaries and separate selection tests add predicates or retain the wrong block placement.

Next work should obtain a source or IR discriminator for a success assignment that participates in conditional lowering without the surviving null retest. Repeating branch, scope, label, pointer-alias or list-loop permutations has no current justification. Preserve the assignment-in-FindDevice-condition discovery independently of any further success-form experiment. Do not introduce an artificial always-true predicate or weaken verification to close the tail.

## Evidence and workflow

[EXPERIMENTS.tsv](EXPERIMENTS.tsv) indexes 264 retained source forms / 528 target-image observations: 62 Blit, 136 LightAdd and 66 Init forms. Each source script records a hypothesis, prediction and falsifier; `variants/*/result.json` retains complete-extent diagnostics and local peer results. Whole-module search facts supersede exploratory peer checks. [search-facts.json](search-facts.json) expands the immutable receipts; [search-summary.json](search-summary.json) lists every image's strict facts, remaining structural rows and binding conflicts.

All three rows have fresh qualified function `--diff`, tried and TU HOT packets; the three TUs were claimed. Prior lane evidence and the sol-sky loop/result-pointer lesson were consulted. `compiler_kb.py try` now reaches the manifest ICL compilation path, but the tested public/decorated symbol aliases did not resolve to a usable native comparison. The adapted [rc.py](rc.py) therefore supplies the renderer scratch comparison using exact manifest flags, defines, compiler versions and includes. No compiler flag was changed to obtain a winner; graph/inline trace flags are print-only diagnostics and preserve the compared output.

[handoff-validation.json](handoff-validation.json) verifies each candidate byte-for-byte by replaying the exact searched patch onto its still-identical canonical source. It records source, candidate and patch hashes and validates line endings. Both D3D-only winners remain LF; common_init retains CRLF. [baseline-source-identity.json](baseline-source-identity.json) and [final-source-identity.json](final-source-identity.json) agree. No generated code, filler, placement mechanism, fabricated asm, volatile, pragma or declspec was introduced.

Workflow deviation: two short scratch compilation runs overlapped the active Init renderer search, contrary to the lane's sequential scheduling rule. Scheduling was corrected, and subsequent compiles were sequential. The immutable search completed normally; no input/proof check was disabled and no receipt was replaced. This deviation is recorded rather than presented as a compliant run schedule.

All authored files are private to this lane. Standard agent tools generated their ordinary cache/immutable receipts. The integrator can take the two strict winner TUs through the ordinary clean all-eight publication gate. Init is an optional non-strict tradeoff. No verify-only preflight or publication gate was run by this worker. Returned region records are listed in [handoff-records.json](handoff-records.json).
