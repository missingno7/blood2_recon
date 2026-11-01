STATUS: partial

Retail debug bounds is closed by a strict-safe renderer search. Both stub-row extent investigations are complete. Auxiliary has an improved research source and a demonstrated TU-context ABI cause, but remains UNPROVEN. No canonical source, manifest, accepted state, oracle, asset, or Git history was changed. No promotion ran.

**Integrator handoff**

- Winner: [d3d_model_debug_bounds.cpp](d3d_model_debug_bounds.cpp), SHA-256 `1319d50ad9b407a0f08f57c5180bfda2f99a3a9e631cca6f528ed1e37e622087`.
- Required identity delta: [manifest-delta.json](manifest-delta.json), SHA-256 `b50893de8eec24361804f78ad5b38a76cb7a34d6ce61eaff9aad5eb60ca8ef49`.
- Search: `recon/results/20261031T234157164333Z-sol-debugbounds-5a3f95f13e71.json`, **safe: true**, `whole-module/regression-checked`.
- Retail `?ours_DrawDebugModelBounds_269b0@@YAXXZ`: **UNPROVEN -> EXACT_MATCH**, RVA **0x269b0**, **6,592 B**. Full-extent masked diagnostic difference **5,787 -> 0**; frame **0x380 -> native 0x388**.
- All five protected retail TU rows are retained. The helper identity correction retains the same native **0x28370 / 208 B**, strict class, and complete code. SDK loses no strict rows.

Run this command, without a verify-only preflight:

```powershell
python scripts/agent/promote.py --suite renderer --tu d3d_model_debug_bounds.cpp candidates/sol-debugbounds/d3d_model_debug_bounds.cpp --manifest-delta candidates/sol-debugbounds/manifest-delta.json
```

The delta corrects an OURS helper identity from the old two-argument `?ours_DrawModelDebugEdge_28370@@YAXABV?$_CVector@M@@0@Z` to the color-bearing `?ours_DrawModelDebugPerimeterEdge@@YAXABV?$_CVector@M@@0K@Z`. Native perimeter call sites set ECX to white; ICL folds the color in its emitted helper copy. This is an identity correction through the supported preservation mechanism, not permission to drop the old strict claim. The two signatures have the same verified native code/RVA/size. The new name and exact source packaging are explicitly OURS. No flags, TU ownership, native anchors, or verification rules change.

[handoff-identity.json](handoff-identity.json) proves the winner regenerates the safe receipt's exact stored source patch `78a417442ed30366e6e0262a0cc5734e2f375c9dfb4e2c3ac8447647ba738ef2`. The three canonical target sources still equal the initial private copies. Bounds retains CRLF throughout.

**Before/after and complete native extents**

These are full audited extents, including native alignment bytes. Diagnostic distances mask object relocation fields and count every missing or excess extent byte. They are not strict proof. Search establishes strict bindings for the bounds winner. [native-extents.json](native-extents.json), [full-facts.json](full-facts.json), and the complete listings under [obj](obj/) retain the measurements.

| Image / target | Current manifest RVA | Native reachable end / aligned extent | Emitted before -> handoff | Full differing bytes before -> handoff | First difference before -> handoff |
|---|---|---|---:|---:|---|
| Retail bounds | 0x269b0 | 0x28370 / 6,592 | 6,224 -> 6,592 | **5,787 -> 0** | +0x5 -> none |
| SDK bounds | 0x24950 | 0x26386 / 6,720 | 2,624 -> 2,624 | 6,099 -> 6,099 | +0x5 -> +0x5 |
| Retail auxiliary | **0x28440** | 0x29187 / **3,408** | 3,456 -> research 3,360 | 2,802 -> research 2,610 | +0 -> +0 |
| SDK auxiliary | **0x26460** | 0x272f3 / **3,744** | 3,808 -> research 3,680 | 3,144 -> research 2,937 | +0 -> +0 |
| Retail sprite | **0x307b0** | 0x32c5a / **9,392** | 9,392 -> unchanged | **876 -> unchanged** | +0x43d |
| SDK sprite | **0x2c590** | 0x2dac8 / **5,440** | 2,816 -> unchanged | 5,121 -> unchanged | +0x8 |

Bounds SDK's stock emitted-range distance is 2,003. Its full audited distance is 6,099 because another 4,096 native bytes are absent. No missing tail or padding was trimmed to improve any score.

The CFG audit follows reachable direct branches, stops at returns, and checks against the next manifest entry. None of these six native walks has an outgoing tail branch. Next entries are retail bounds 0x28370, auxiliary 0x29190, sprite 0x32c60; SDK bounds 0x26390, auxiliary 0x27300, sprite 0x2dad0.

**Stub anchors: no RVA maintenance is needed in this checkout**

| Target | Native stack stub | Register body | True combined aligned extent | Why the census delta is misleading |
|---|---|---|---:|---|
| Retail auxiliary | 0x28440, 4 B: `mov eax,[esp+4]` | 0x28444 | 3,408 | Inventory sees only 4 B: 3,456 - 4 = +3,452. Real emitted-size excess is **48 B**. |
| SDK auxiliary | 0x26460, same 4 B stub | 0x26464 | 3,744 | The full body also belongs to this row. Real size excess is 64 B. |
| Retail sprite | 0x307b0, 8 B: loads EAX and EDX from stack | 0x307b8 | 9,392 | Inventory sees only 8 B: 9,392 - 8 = +9,384. Real size delta is **zero**. |
| SDK sprite | 0x2c590, same 8 B stub | 0x2c598 | 5,440 | Current emitted body is 2,624 B short. |

Each stub falls through into its register body. Both current manifest entries already include the stub, unlike the earlier sky-poly mis-anchor. **There is no `promote.py --rva` correction command to run.** Moving auxiliary to 0x28444 or sprite to 0x307b8 would make the anchors wrong. The native-row names containing 28444 describe the internal entry, not the complete callable extent.

**What closes bounds**

The retail source computes every corner component from the measured object/bounds fields, uses the measured color-bearing perimeter helper, and encloses drawing in a positive bounds guard. Testing a separate bounds pointer and returning early loses the native reload and creates a second epilogue.

The vertical edge retains the real TLVertex pair, transforms, shared six-plane clipper, and primitive submission. It spells the established `lt1_project_vertex.h` projection arithmetic directly through live vertex/view pointers. These pointers preserve the native alias/lowering and x87 schedule. Direct array expressions give a different schedule. This source boundary is OURS; its exact original spelling is unknown. There is no asm, volatile, optimizer directive, declspec, filler, storage enlargement, or binary code transplant.

The visible common projector definition is also required. It emits its ordinary common copy and restores the actual native literal pool sequence at 0x58de0..0x58df4: **1, 0, 1, 1, 0, 1** as floats. Removing that visible definition preserves target code bytes but produces incompatible `.data1` ownership. The common projector copy remains CONTENT_EQUIVALENT_AMBIGUOUS in the successful whole-image result; it is not counted as strict coverage.

Retail TU strict rows are **5 -> 7**: bounds plus a 16-byte TLVertex array-constructor duplicate. Only bounds adds distinct target coverage. SDK TU strict rows remain **1 -> 1**. [sdk-payload-identity.json](sdk-payload-identity.json) independently compares all four emitted SDK function payloads and relocation identities: no missing, added, or changed implementation.

**Search refusal and final gate scope**

The first receipt, `recon/results/20261031T233816545732Z-sol-debugbounds-c7c6b5666ee6.json`, is **safe: false**, `local-TU/accepted-byte-loss`. Although bounds had zero code differences, the uncorrected helper identity disappeared and the projector visibility omission produced `.data1` bijection failures. The gate protected the old helper and the MatVMul/clipper rows. That candidate is rejected. Its immutable source artifact is `92eff7a9e81737a3e08709f2588e1ce2a265f9c7e00effaf0b36f03ed509c115`.

The revised, qualifying search was run once with the corrected identity delta and genuine projector visibility. It has zero whole-image losses, reference failures, structural mismatches, or binding conflicts in both D3D images. A malformed short TU path in the first delta CLI attempt was refused before a build; the delivered delta uses the canonical source path.

| Image | Strict facts / validation |
|---|---|
| d3d.ren | TU 5 -> 7; whole-image gain 2, loss 0; identity correction preserves 0x28370 / 208 B; target 0x269b0 / 6,592 B becomes EXACT_MATCH |
| d3d.ren@sdk24.2a | TU 1 -> 1; whole-image gain 0, loss 0; all four SDK payloads/relocations unchanged |
| soft.ren | No changed bounds consumer; not freshly rebuilt by this selected search |
| soft.ren@sdk24.2a | No changed bounds consumer; not freshly rebuilt |
| Client.exe | No engine source change; not freshly rebuilt |
| Server.dll | No engine source change; not freshly rebuilt |
| softsnd.dll | No driver source change; not freshly rebuilt |
| ima.dll | No driver source change; not freshly rebuilt |

The clean three-round all-eight **promotion gate has not run**; it belongs to the integrator. The safe renderer result is exploratory, not accepted-state publication. [search-expanded.json](search-expanded.json) contains the full receipt facts, including protected rows and whole-module outcomes.

**Bounded bounds experiments**

All retail compiles use manifest ICL 3.0 `-O2 -Qip`; SDK uses ICL 2.4 `-O1 -Qip`. No VC5 allocation/count rule was applied. Private helper, goto, and return spellings are experiments, not recovered original source.

| Family / discriminator | Prediction and falsifier | Observation |
|---|---|---|
| Earlier b5 context: independent corners, color parameter, visible projector | Recover native frame and most body structure; falsified by wrong frame or helper bytes | 6,400 B, frame 0x388, 1,885 diagnostic differences; three manifest peers equal. Two projection calls still remain out of line. |
| Group both projections/submission behind one live helper; plain/else/return forms | Decide the grouped projection before the clipper budget is exhausted; reject wrong expansion or protected helper change | All 6,304 B / 1,897; protected helper differs. Rejected. |
| Explicit label, loop, switch arrangements after grouping evidence | Move both projection decisions ahead of the clip clone; reject unchanged decisions | Goto/else/loop/switch remain 6,400 B / 1,885. Some also change the helper. No winner. |
| Native bounds-field reload | Separate condition read from later bounds assignment; reject if native corner/register schedule is not restored | b5 improves to **427**, all normalized pre-projection instruction differences disappear. |
| Vertical edge with direct array projection expressions | Eliminate missing expansion while retaining native work | Reaches complete 6,592 B but changes x87 scheduling; 1,818 differences. |
| Same live arithmetic through vertex/view pointers | Reproduce inline projector alias/lowering | 6,608 B / 1,497; adding the bounds reload reaches **35**, entirely the extra return epilogue and displacement/padding consequences. |
| Positive guard enclosing the live drawing region | Share the native epilogue; reject any remaining code difference | **6,592 B / 0**. |
| SDK source retention | Preserve every emitted SDK implementation | All four payloads/relocation identities equal baseline; full renderer search has no SDK loss. |
| Projector visibility and supported helper identity correction | Preserve complete code plus strict bindings/parent identity | Initial source-only search refused; revised source + identity delta is **safe: true**, target EXACT_MATCH. |

[trace](trace/) retains actual IPOPT diagnostics. The clip clone reaches the total inline budget before the later projector calls; simple control-flow spelling does not solve that. The first trace-driver probe used an invalid `-Qoption,1` component and failed before compiling; subsequent captures invoke the actual mcpcom command obtained from `icl -#`. Draft condition variants without objects were not tested and are not counted as experiments.

**Auxiliary research: not a promotion winner**

[aux-research.cpp](aux-research.cpp) is an ungated complete TU candidate. [aux-research-with-caller.cpp](aux-research-with-caller.cpp) concatenates that source with the unchanged genuine backend caller solely to test the register-entry hypothesis. **Do not promote the concatenation:** backend ownership is still canonical elsewhere, and no merge delta or whole-image protection check was made for this research.

| Context / image | Emitted B | Native B | Full diagnostic difference | First difference | Frame reservation |
|---|---:|---:|---:|---|---|
| Original isolated retail | 3,456 | 3,408 | 2,802 | +0, missing stack stub | 0x364 vs native 0x23c |
| Research isolated retail | 3,360 | 3,408 | **2,610** | +0, missing stack stub | 0x244 vs 0x23c |
| Research + genuine caller, retail | 3,376 | 3,408 | **2,542** | +0xa, frame immediate | 0x244 vs 0x23c |
| Original isolated SDK | 3,808 | 3,744 | 3,144 | +0 | 0x404 vs 0x23c |
| Research isolated SDK | 3,680 | 3,744 | **2,937** | +0 | 0x244 vs 0x23c |
| Research + genuine caller, SDK | 3,680 | 3,744 | **2,936** | +0xa | 0x244 vs 0x23c |

Including the real local caller makes ICL emit the proper public stack stub and register body in both versions. This directly demonstrates that the original isolated TU seam cannot reproduce the entry ABI through an RVA change. Original source context/ownership needs recovery before attempting strict closure; no calling-convention directive or fake caller was introduced.

Research follows measured behavior: float opacity arithmetic/cap before double fade storage, fresh object-position reads after the opaque probe, stage-zero texture unbinding followed by a fresh cache-stage read, explicit fixed state calls, signed LOD comparison, tracker reload after the matrix/build helpers, and separate alpha conversions in the two geometry branches. Named plane/vector/center/matrix locals replace the oversized opaque scratch allocation. Existing DPlane/DVector types are used; array capacities of eight are **inferred**, from adjacent native bases 0x20..0xa0 and 0xa0..0x100, not proven original declarations. These are live record/vector arrays, not padding, and no strict credit is taken for their frame shape.

The native fixed-packet order is records, points, center, saved states, parent, view-plane, plane matrix. The intermediate `aux-v7-graph` lowered graph instead places points at 0x20, states at 0x80, view-plane at 0x94, records at 0xd4, center at 0x154, plane matrix at 0x160, parent at 0x1a0. The observed lowest operation IDs are respectively 1, 7, 104, 391, 484, 497, 506. The final sampling helper still puts points first, with records at 0x94 rather than native 0x20. Reordering declarations is not a solution. Caller context repairs the entry, not these packet/scheduling residues. Native early clamp/cap joins also remain different.

| Auxiliary family | Prediction/falsifier | Retail isolated or explicitly marked caller-context result |
|---|---|---|
| Float fade source | Native dword constants and cap before qword storage; reject persistent qword arithmetic constants | 3,440 B / 2,790; later native rounding/join still differs |
| Fresh position reads | Remove pre-probe cached position packet | 3,360 / 2,752 |
| Zero texture stage / cache reload | Match observed COM argument and global lifetime | 3,456 / 2,801 |
| Explicit fixed state calls | Match ten native setup calls and five restores, no tables | 3,808 / 3,162; raw distance worsens because the rest of the structure is still wrong |
| Combined semantic forms, still opaque scratch | Recover observed behavior | 3,696 / 2,982 |
| Typed live packets | Remove oversized scratch and recover matrix expression structure | 3,312 / 2,652; frame 0x254 |
| Real caller context | Restore stack stub and register input without invented ABI mechanism | 3,328 / 2,668, first +0xa; stub hypothesis confirmed |
| Signed counters / duplicated alpha / native float threshold | Match loop/alpha lowering | Caller context 3,408 / 2,704; exact size alone proves nothing |
| Genuine DPlane/DVector arrays | Recover original data type/constructor boundary | Same result: packet-order hypothesis not solved |
| Typed member access and late accepted-count initialization | Recover candidate/compacted flow | Caller context 3,392 / 2,661 |
| Live record-base alias | Retain native record-base home | Caller context 3,392 / 2,697; does not repair packet order |
| Tracker reload and signed early count gate | Match opaque-call lifetimes | Caller context 3,360 / 2,697 |
| Explicit record/point cursor walk | Match final loop's 16/12/12-byte advances | Caller context 3,360 / 2,638 |
| Bounded sampling helper | Give records/points native first references; falsified if packet order remains wrong | Caller context 3,376 / 2,542; improves schedule but fails packet-order closure |

The auxiliary source has no qualifying strict gain, so **no renderer search was run for it**. It remains UNPROVEN in both images; SDK research is not claimed strict-safe. Re-entry should recover the actual model-unit seam and sample/array/helper declarations, or obtain a new operation-ID discriminator. Do not repeat declaration-order/alias permutations without that evidence. The main useful increment is the measured ABI/context cause plus the behavior and frame corrections, not an acceptance claim.

**Sprite diagnosis**

Source was not changed. [sprite-residue-classification.json](sprite-residue-classification.json) accounts for 543 of the 876 retail differing bytes as corresponding EBP displacement fields in otherwise identical instructions. The other 333 bytes occupy **+0xf28..+0x10d9**, including a real transform/x87 scheduling difference. At +0xf28 native begins `fld qword ptr [ebp-0xc8]`; ours begins `fld dword ptr [ebp-0x784]`. Thus the residue is not solely a frame-home permutation. The first raw mismatch remains the color-byte home at +0x43d, native EBP-0x391 versus ours EBP-0x521. Both reserve frame 0x920 and emit the complete native extent.

ICL-LOC-04/05 already pin related sprite packet evidence and prior negative knowledge; this lane did not repeat those source sweeps. The correct next work is a source/inline-boundary discriminator for the packet order plus the transform block, not another anchor move or a stub-sized comparison. SDK remains a substantial body reconstruction: frame 0x17c versus native 0x318 and 2,624 missing extent bytes.

The machine-readable returned handoffs are in [return-bounds.json](return-bounds.json), [return-aux.json](return-aux.json), and [return-sprite.json](return-sprite.json). Recorded receipt paths are listed in [handoff-records.json](handoff-records.json).
