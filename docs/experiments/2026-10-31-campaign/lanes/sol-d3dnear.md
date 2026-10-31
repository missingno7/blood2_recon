STATUS: partial — one function closed in both D3D images; two strictly safe exploratory frontiers; eight requested functions remain non-strict.

Lane `sol-d3dnear`, 2026-10-31. Read GOALS, README, WORKFLOW, CODEX_COMMON, the ICL rules and compiler knowledge documentation. All authored files are under this lane. Historical compilers and unmodified shipping images were used through the renderer suite. No canonical source, manifest, provenance, state, verification rule, oracle, asset or Git history was edited. No promotion was run. Compiler-generated build/cache output and immutable search receipts were produced by the existing tools.

**Returned files and strict facts**

| TU file in this lane | Role | Retail d3d.ren | SDK d3d.ren | Search receipt; safe |
|---|---|---|---|---|
| [d3d_particle_driver.cpp](d3d_particle_driver.cpp) | Strict winner | `ours_DrawParticleBatch`, RVA `0xbd00`, 1,664 B: UNPROVEN → EXACT_MATCH; TU strict 1 → 2 | RVA `0xd720`, 1,712 B: UNPROVEN → EXACT_MATCH; TU strict 0 → 1 | [round 1](../../recon/results/20261031T164639016598Z-sol-d3dnear-2d4ee9e21513.json); **true** |
| [d3d_lightmap_pages.cpp](d3d_lightmap_pages.cpp) | Optional partial frontier; not strict | PageIn UNPROVEN; 4 strict peers retained | PageIn UNPROVEN; 4 strict peers retained | [round 2](../../recon/results/20261031T170042749526Z-sol-d3dnear-16d2bfecdc24.json); **true** |
| [d3d_model_core.cpp](d3d_model_core.cpp) | Optional partial frontier; not strict | HookDispatch UNPROVEN; 12 strict peers retained | HookDispatch UNPROVEN; 7 strict peers retained | [round 3](../../recon/results/20261031T170244297798Z-sol-d3dnear-e8c6d824f29f.json); **true** |

All three searches were whole-module/regression-checked: zero whole-module strict losses, zero reference failures, no binding conflicts and no protected failures. Round 2 still labels retail PageIn a structural mismatch; `safe` is protection of existing proof, not closure of the candidate. Only the particle row adds proof: **two EXACT_MATCH rows / 3,376 B**, exploratory until publication. The retail particle driver remains EXACT_MATCH; its SDK counterpart remains UNPROVEN.

The three returned files were replayed from their immutable search patches against the still-current canonical source, byte for byte. Hashes, patch identities and preserved LF/CRLF counts are in [handoff-validation.json](handoff-validation.json). Other root-level C++ files are baseline copies, not promotion candidates. The all-eight, three-clean-build promotion gate remains for the designated integrator, as required by CODEX_COMMON; search is not publication.

**Comparison extent correction**

The brief's sizes are emitted candidate extents. Some census deltas compare those padded extents with a native instruction span; two “same size” labels came from truncation or inclusion of the next native function. The old renderer `rc.py` also decoded only `len(candidate)` native bytes, and SDK often lacks an inventory extent. This is especially misleading after shortening a non-strict candidate.

[native_extents.py](native_extents.py) traverses reachable native CFG instructions, following conditional/unconditional branches but not calls, bounded by the next manifest entry. [native-extents.json](native-extents.json) records every native start, reachable end and aligned diagnostic extent. There were no outgoing tail branches for the nine requested rows. Alignment is diagnostic; no accepted boundary or manifest was changed.

| Function | Retail reachable bytes / aligned extent | SDK reachable bytes / aligned extent | Baseline emitted retail / SDK |
|---|---:|---:|---:|
| r_InitFrame | 2106 / 2112 | 2187 / 2192 | 2112 / 2112 |
| d3d_AssignWorldPolyLightmap | 1559 / 1568 | 1663 / 1664 | 1520 / 1568 |
| ours_ModelHookDispatch | 927 / 928 | 1254 / 1264 | 960 / 1056 |
| d3d_Init | 1052 / 1056 | 1081 / 1088 | 1056 / 1088 |
| d3d_PageInLightmaps | 1053 / 1056 | 1098 / 1104 | 1056 / 1088 |
| r_DrawLightAddPoly | 921 / 928 | 946 / 960 | 928 / 1024 |
| d3d_BlitToScreen3D | 890 / 896 | 880 / 880 | 896 / 880 |
| ours_DrawParticleBatch | 1654 / 1664 | 1708 / 1712 | 1664 / 1712 |
| ours_AddDynamicLightToWorldBsp | 1218 / 1232 | 1202 / 1216 | 1248 / 1232 |

Retail HookDispatch ends at `0x1120f`, followed by its wrapper at `0x11210`; reading 960 bytes includes that wrapper. AssignWorldPolyLightmap continues through `0x37666`, beyond the old 1,520-byte comparison. SDK HookDispatch continues through `0x11245`, and SDK Assign through `0x3194e`. These are substantial source differences, not reliable “same-size” last-mile rows.

The lane harness now uses explicit full native extents. Stored objects were rescored without recompiling: [full-extent-rescores.json](full-extent-rescores.json). Search receipts retain the stock tool's distances; those differ where its native extent is absent. Neither diagnostic masks nor complete-extent distances count as strict proof.

**Per-row residue before → returned candidate**

Cells show complete-extent masked differing bytes and first unmasked difference relative to the manifest entry. “Same” means no candidate is returned for that row. Non-strict measurements remain diagnostics.

| Function | Retail before → after | SDK before → after | Remaining cause / disposition |
|---|---|---|---|
| r_InitFrame | `690 @+0x67` → same | `1750 @+0x46` → same | CoolFog packet operation-ID ordering; SDK also differs beyond the former truncated extent. No joint winner. |
| d3d_AssignWorldPolyLightmap | `1394 @+0x11` → same | `1496 @+0x2b` → same | Frame/dataflow/placement-scan structure and early cached format; not a same-size tail. Page frontier leaves this body unchanged. |
| ours_ModelHookDispatch | `796 @+0x11` → `724 @+0x11` | `1168 @+0` → `1133 @+0` | Partial pointer/callback dataflow recovery; retail frame still wrong, SDK needs the specialized callback/functor source shape. |
| d3d_Init | `451 @+0x106` → same | `462 @+0x115` → same | Inlined FindDevice zero-result join and requested-device success-block placement. |
| d3d_PageInLightmaps | `524 @+0x8c` → `522 @+0x11` | `587 @+0x90` → `555 @+0x90` | Direct local stores restore native dead leaf-zero store / SDK loop shape, but state/draw packet homes and store scheduling remain wrong. |
| r_DrawLightAddPoly | `70 @+0x17d` → same | `831 @+0` → same | Retail splits two color stores after coordinates; SDK has different guard-register/frame allocation and scheduling. |
| d3d_BlitToScreen3D | `16 @+0x2db` → same | `91 @+0x245` → same | Shared z reload uses EDX instead of ECX, preventing native device-load scheduling; SDK also changes vtable-load register/order. |
| ours_DrawParticleBatch | `1247 @+0x9f` → **0** | `228 @+0x81` → **0** | Closed by remaining-count loop latch; strict bindings verified by search. |
| ours_AddDynamicLightToWorldBsp | `917 @+5` → same | `850 @+5` → same | Frame, f32 bounds packets, cached vertex-count loop and register/spill structure. No jointly improving candidate. |

First raw differences can be branch displacements caused by later code. For example, the first substantive retail r_InitFrame instruction difference is at `+0x334`: native `fSamplePt.x` is `[ebp-0x50]`, baseline `[ebp-0x5c]`. Native d3d_Init materializes `mov ebx,0` at `+0x19d` and joins the test at `+0x1ac`; our optimized failure path bypasses that materialization. Full native/ours listings and instruction diffs are under `obj/`; `full_*` files use the audited native extents.

**Winner: particle loop**

Change `while (nCount--)` to `for (; nCount; --nCount)`. Native SDK has a `dec edi; jne` latch, whereas the old output materialized/tested the previous count. This was the discriminator, rather than the visually larger retail initialization-scheduling residue. The source change also makes retail finish blue, alpha and width conversion before loading/multiplying the remaining UV/size values. Both entire functions, including padding and strict relocation/data/IAT bindings, become EXACT_MATCH.

Falsifier: any target difference or strict peer/reference loss. None occurred. `while (nCount) { ...; --nCount; }` independently gave the same zero-byte result. `nCount > 0` left one SDK branch opcode and 1,199 retail differences; guarded do/while closed SDK but left 1,198 retail differences; counting upward changed both bodies. These forms are not interchangeable to ICL.

Initialization-only tests were mostly inert. Moving size-scale computation before color reduced the old retail diagnostic distance to 192 but worsened SDK; reversing UV copies, using a vector Init, named screen-width, double cast, and multiplication association/order did not close both images. Earlier lane history had 350 scheduling probes: the loop-latch discriminator explains why continuing initialization permutations was unproductive.

**Optional partial frontiers**

PageIn uses `TagDrawContext draw` with direct `draw.member` stores and `r_RenderWorldBlocks(&draw)`, replacing the pointer alias. This reproduces the native otherwise-dead constructor `m_pStartLeaf=0` store before assigning the leaf and recovers the SDK cached loop-count shape. SDK emitted extent grows 1088 → 1104 B, equal to its complete native extent. Retail scalar state home moves away from native, explaining the earlier first difference despite a two-byte aggregate distance improvement. This is an explicit tradeoff, not a closing claim. Round 2 preserves four strict peers in each image.

HookDispatch reloads model data after the external blend call, uses pointer-terminated source/remap/output walks, writes palette RGB bytes from f32 vector accumulators, calls the transform before reading normal/type data and computing lighting, and uses a 12-byte integer-vector view for the normal table. Native callback ordering and byte-stride addressing support these changes. The now-unused packed palette helper was removed. Original palette capacity **16 is retained**. Round 3 preserves 12 retail and seven SDK strict peers, including the verified matrix helpers, initializer and model callbacks; the other non-strict model rows remain non-strict.

SDK diagnosis: wrapper `0x10d30` constructs three stack addresses and passes them to `0x10d60`. The complete native dispatcher has exactly one direct blend call (`+0x2d` → `0x34d30`), no callback calls and no callback-argument loads; matrix transforms are expanded inline. This is consistent with a stateless-functor/template specialization, unlike retail's runtime begin/transform/vertex function-pointer calls. The specialization inference is not proof of original type names. Continuing generic callback register spellings cannot close that SDK body; recover the SDK callback types/instantiations and their callers first.

A **diagnostic-only** palette-capacity-32 probe explained the 64-byte retail frame gap and aligned the vector/palette homes, but it does not establish the original capacity: another packet could explain that space. It is excluded from the returned candidate. No storage enlargement, filler, invented asm, volatile, pragma, declspec or placement mechanism was introduced into any returned source.

**Falsified or stalled families, with re-entry conditions**

| Row / family | Prediction / falsifier | Observation and next evidence needed |
|---|---|---|
| Init: failure-first branches, result local, break/goto join, global / extern-inline helper | Preserve native zero-result materialization and put success before fallback; reject if layout/RA stays wrong | Global/inline and named result/goto forms inert; other forms worsen RA/layout. No gain in either image. Relevant prior phase-2 forms were already negative. Re-enter with new ancestor/source API evidence, not more branch permutations. |
| PageIn: constructor / aggregate state initialization, constructor field order, delegated Init, pointer declaration/init, source branch order | Move draw before state in packet order and retain native zero leaf store | Constructor/aggregate forms alter unrelated entry code or grow frame; delegated initializer and distinct pointer declarations inert; branch inversion changes CFG. Direct-store tradeoff above is the only joint frontier. Re-enter with a phase-3 graph explaining both packet ranks and initializer stores. |
| Assign: eager cached format, uninitialized find out-parameters, page-pointer return helper | Native format load `+0x41` and absent early output-zero stores should simplify the scan; reject if full extents fail to improve jointly | Early cache reproduces the load timing, but all five bounded forms leave broad scan/coordinate/control differences and no joint distance gain. Need native placement-helper API/loop reconstruction; size similarity was misleading. |
| Hook: vector/byte palette, model reload, pointer walks, callback order, typed normals, count first-definition, palette-capacity diagnostic | Recover native f32 homes and pointer/address/callback order | Useful source frontier above; moving the count definition is inert. Capacity32 changes exactly the expected frame space but remains uncertain and unreturned. SDK source specialization is the main discriminator. |
| LightAddPoly: fixed color loops, chain direction/two triangles/separate stores, cached stage/texture, actual disable-helper call/inline definition | Keep all six native color stores together before top/left conversions, with native SDK guard allocation | No joint winner. Cached stage gives retail 68 vs 70 but SDK worsens; fixed loops and helper calls change more code. Earlier 120 coordinate-store permutations and six group permutations were already negative. No flag/count sweep is justified. |
| Blit: depth chains, constructor-and-copy, Init order, depth local, early device local | Change z reload to ECX and allow device EDX load before four z stores, retaining other instructions | Depth local / device cache before UV stores inert; constructors/chains/earlier device capture or Init reorder introduce broad changes. Native remaining 12/22 instruction-diff lines need a new dataflow or source/helper discriminator. |
| InitFrame: shared sampler return float/int/byte with phase-3 IR diagnostics | Return conversion changes surviving packet operation IDs; compare all packet ranks, not declaration order | Retail 693 vs 690 for all three, no joint gain. In byte helper: samples first reference ID1, xySamples81, ySamples300, fSamplePt421, gridCoords442, vInv473. Offsets: samples4c, xy6c, y7c, fs84, grid90, inv9c. Native order is xy, two caller RoundFloat packets, grid, samples, fs, inv, y. Prior Opus helper/array/operator variants were reviewed; do not repeat declaration permutations. |
| Dynamic light: f32 vector bounds, 1000-slot pending interpretation, cached countdown, delayed cursor initialization, DMIN/DMAX, extents helper boundaries | Native bounds at ESP+fb4/fc0 imply 1000 DWORD slots from +14; predict frame100c and native integer bound stores/count home | Vector+1000 reproduces retail allocation size, but not the body; countdown loses another eight frame bytes; named cursor timing does not restore RA; ternaries/helpers worsen complete extents. No joint winner. The array-count inference is diagnostic, not an accepted source correction. Recover the bounds helper/loop and spill structure together. |

The dynamic-light census “ours-only” chkstk/counter calls are not reliable source-call discriminators: native has chkstk at entry `+9`, counter-construction/start calls at `+0x25/+0x30`, and counter cleanup. Native immediate allocation is `0x100c`, baseline `0x1064`; the first discrepancy is a real frame difference, not missing profiling semantics.

**Evidence, reproducibility and handoff**

`compiler_kb.py try` was attempted as requested. Without the renderer suite it resolves engine only; with `--suite renderer` its command construction takes the VC5 path and fails on canonical ICL common_init. The lane [rc.py](rc.py), copied/adapted from the prior renderer harness, uses the manifest-selected Intel compiler, exact per-TU flags, defines and includes. No VC5 allocator/count rules were applied. The wrapper's original short native decoding was corrected only in the lane. [search-refusals.json](search-refusals.json) records the tool failures and one particle search refused because canonical inputs changed. The unchanged particle candidate was retried once, after independent work, and passed; no protection or pin workaround was used.

Every requested row has context/diff and tried packets. The blit name is ambiguous and was queried as `d3d_optimizedsurface.obj!d3d_BlitToScreen3D`. Plain-name packets omit some legacy decorated-symbol histories; complete TU HOT packets (`*.cpp.hot.json`) expose those older insights. Prior codex-d3d3, opus-d3d round-2/handoff and relevant fullgame context/handoff evidence were consulted. Frozen phase-2 history was followed only from its pinned source comment.

[EXPERIMENTS.tsv](EXPERIMENTS.tsv) contains the 88 distinct source variants / 202 target-image observations, full-extent distances, first differences, hypotheses and local peer losses. [full-extent-rescores.json](full-extent-rescores.json) is the corrected diagnostic matrix; early `variants/*/result.json` and some diffs retain the original short comparison and must not supersede it. [search-facts.json](search-facts.json) preserves expanded immutable receipt observations; [final-source-identity.json](final-source-identity.json) records canonical hashes at return. Soft renderer images were not locally tested for non-winning shared common_init/common_draw probes; no candidate for either shared TU is returned. All returned TUs consume only the two D3D images, both searched.

Integrator action: promote the particle TU through the ordinary all-eight gate. The two other returned TUs are optional exploratory frontiers; they add no strict claims. No verify-only preflight, gate, publication, commit or push was run by this worker. Excluded model/pose, sprite, sky/clip and translucent-world-model source was not edited.

All eight TU handoffs were recorded through `context.py record` with `status: returned`, source identities, search references where applicable and explicit next discriminators. [handoff-records.json](handoff-records.json) lists their immutable receipt paths; `return-*.cpp.json` are the lane-local input records.
