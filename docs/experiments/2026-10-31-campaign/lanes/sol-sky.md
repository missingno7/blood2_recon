# sol-sky handoff — retail sky world polygon

STATUS: done. Retail `?ours_DrawSkyWorldPoly@@YAXPAUWorldPoly@@PAUDMatrix@@@Z`, RVA **0x1a440**, **5,376 B**, improves **UNPROVEN → EXACT_MATCH** in the renderer search. Complete-extent diagnostic differences are **287 → 0**. This is one exploratory strict gain; publication remains with the integrator.

Winner: [d3d_sky_objects.cpp](d3d_sky_objects.cpp), SHA-256 `19d94783c43db2810caf1fcd2fbad7e0e897cc039256aad15214144a11ad780e`.

Search: [20261031T191741343732Z-sol-sky-597bc94c4530.json](../../recon/results/20261031T191741343732Z-sol-sky-597bc94c4530.json), **safe: true**, `whole-module/regression-checked`. Exactly one search was run. [round-1.json](round-1.json) states its hypothesis, prediction and falsifier. [search-expanded.json](search-expanded.json) expands the immutable receipt's referenced facts; [target-search-observation.json](target-search-observation.json) isolates the target outcome.

## Strict facts and scope

| Image | Target before → after | TU strict rows before → after | Whole-image strict gain / loss | Reference failures / binding conflicts |
|---|---|---:|---:|---:|
| Retail d3d.ren | UNPROVEN → **EXACT_MATCH**, 5,376 B | **5 → 6** | **1 / 0** | **0 / 0** |
| SDK d3d.ren | UNPROVEN → UNPROVEN | **0 → 0** | **0 / 0** | **0 / 0** |
| Retail soft.ren | TU is not compiled into this image | N/A | N/A | N/A |
| SDK soft.ren | TU is not compiled into this image | N/A | N/A | N/A |

The five protected retail TU rows remain exact: the TLVertex array constructor (16 B), GetPolyVertices (64 B), dl_Insert (32 B), SetCurrentTexture (160 B), and DrawSkyObjects (816 B). Local object inspection finds identical bytes and relocation names/addends for all five. **Only the retail polygon register body changes among emitted function payloads; every SDK function payload and relocation list is identical to baseline.** See [validation.json](validation.json).

Search reports no protected failures, no new retail structural mismatch, and no whole-image strict loss in either D3D image. Its SDK structural warning is the existing non-strict DrawSkyObjects shape. The six retail Clip* copies remain UNPROVEN without native locators; ApplyGouraudPolyLights and this unit's MatVMul_H copy remain CONTENT_EQUIVALENT_AMBIGUOUS. They are not counted as new proof.

No promotion or verify-only preflight was run. Engine and driver images belong to the integrator's three-clean all-eight publication gate, which is still required. No canonical source, manifest, provenance, accepted state, verifier, oracle or Git history was edited. All authored work is under this lane; the workflow tools wrote their normal immutable receipts/cache products.

## Complete native extents and first differences

[native-extents.json](native-extents.json) uses the inherited read-only CFG extent audit. Retail starts at its **8-byte stack stub 0x1a440**, then register body 0x1a448. Reachable native code ends at 0x1b93e: 5,374 reachable-span bytes plus two alignment bytes, giving the independently checked 5,376-byte comparison. No outgoing tail branch was found. MatVMul_H begins at 0x1b940.

| Body / anchor | Complete diagnostic native extent | Candidate extent | Before → after differing bytes | First difference before → after |
|---|---:|---:|---:|---|
| Retail polygon, stub 0x1a440 | 5,376 | 5,376 | **287 → 0** | **+0x10c → none** |
| Retail objects, 0x1b9c0 | 816 | 816 | 0 → 0 | none |
| SDK polygon, **stub 0x19cf0** | **2,048** | 1,248 | **1,834 → 1,834** | **+0x0d → +0x0d** |
| SDK polygon, existing manifest body anchor 0x19cf8 | 2,040 | 1,248 | 1,827 → 1,827 | +0 → +0 |
| SDK objects, 0x1a4f0 | 752 | 832 | 600 → 600 | +5 → +5 |

SDK reachable code ends at 0x1a4e5. Its manifest still names the register body, so the receipt's 1,035-byte SDK distance is a shorter comparison and is **not** the full native-extent distance. The table includes missing native tail bytes. Both SDK locators are diagnostic here; no locator or manifest was changed.

Full listings, including padding and the stub, are [retail side by side](obj/full-side-by-side.d3d.ren.tsv) and [SDK side by side](obj/full-side-by-side.d3d.ren_sdk24.2a.tsv). Native absolute addresses and relocated object references occupy different address domains in these diagnostic tables. Strict relocation/data/call binding is established by the search, not by display normalization or masked distances.

## What changed and why

The ordinary C++ candidate makes three jointly necessary source-form changes:

1. A sky-unit dispatcher spelling preserves the shared clipper's planes, tests, failure exits and live state, but copies its final vertex pointer and count through live pointer aliases. The aliases cause the late direct local loads to be lowered through existing addresses; the earliest surviving packet references become the initial state operations. This restores the native packet order without adding storage or changing clipping semantics.
2. The transform loop uses `i=count; while(i--)`, replacing `for(i=count; i; --i)`. This restores native `mov edx,[count]; add esp,12; test edx,edx; mov eax,[vertices]` immediately after the lights call. The equivalent `for(i=count; i--; )` independently gives the same complete zero-byte result.
3. Projection uses `n=count; if(n) { do { ... } while(--n); }`. This restores the native ECX count load, EDX loop counter and `je` zero guard, avoiding the old extra two-byte register move and all branch/padding displacement consequences.

`r_ClipSkyPolygon`, its packaging and result-alias names are explicitly **OURS** practical representations. The exact original source spelling and helper name are not recovered. The implementation remains ordinary live C++; there is no invented asm, volatile, directive, declspec, filler, storage enlargement, binary transplant or placement mechanism.

The shared header is unchanged. A global result-alias rewrite loses protected code in other units: the strict out-of-line ClipPolygon copies differ by 340 masked bytes, ReallyDrawFlatPoly by 81, and CalcSkyExtents by 238. That candidate was rejected locally. The returned source confines the measured spelling to the sky unit and preserves both renderer images. No manifest delta is needed: membership, flags, public symbols and anchors stay unchanged.

## ICL operation-ID and inline evidence

Both images use their manifest-selected **-O1 -Qip /MT** configuration: ICL 3.0 for retail, ICL 2.4 for SDK. No VC5 allocation/count rule or flag sweep was applied. The lane harness is adapted from the referenced renderer harness and invokes the pinned manifest toolchain.

Print-only graphs use `-Qoption,2,-mP2OPT_show_graph_pre_phase3=TRUE` and `-mP2OPT_show_routine_symtab_pre_phase3=TRUE`. The final graph compile remains byte-equal. [packet-order.json](packet-order.json) records the surviving minimum operation IDs and offsets; automatic offsets are relative to frame origin EBP−0xb58.

| Packet | Baseline minimum ID / automatic offset / EBP home | Winner minimum ID / automatic offset / EBP home |
|---|---|---|
| pOut | 565 / 0x778 / −0x3e0 | **573 / 0x770 / −0x3e8** |
| pVerts | 559 / 0x770 / −0x3e8 | **575 / 0x774 / −0x3e4** |
| nVerts | 561 / 0x774 / −0x3e4 | **579 / 0x778 / −0x3e0** |

This is ICL-LOC-04/05's operation-ID ordering, not declaration order. The old pVerts559 / nVerts561 references are the final direct output-copy loads, numerically earlier than pOut's initial store. In the winner the aliases leave the initial state operations as the earliest surviving references, ordered pOut, pVerts, nVerts. Frame reservation remains **0xb58**; no array or aggregate size changes.

Baseline and final `-mIPOPT_trace=3/8` captures are in [trace/baseline](trace/baseline) and [trace/winner](trace/winner). The required six clippers and ClipExtra/RoundFloat chains are expanded. MatVMul_H, lights, GetPolyVertices and the TLVertex array constructor remain calls. Adding extern prototypes to force COMDAT copies changes neither the 287-byte residue nor the required expansion decisions. There is no missing required inline expansion or missing clip copy in this retail residue.

The exact baseline **287-byte** residue partitions as follows ([residue-classification.json](residue-classification.json)):

| Cause | Differing bytes | First offset |
|---|---:|---|
| Fixed clip packet displacements | **113** | +0x1c4 |
| Post-light count/pointer/stack-cleanup scheduling | **17** | +0x10c |
| Projection register allocation and its two-byte tail shift | **145** | +0x1435 |
| Earlier clip-failure branch displacement consequences of that shift | **12** | +0x1f7 |
| **Total** | **287** | |

## Tested families and falsifiers

[experiments.json](experiments.json) summarizes 104 completed private variants; their source, objects, instruction diffs and result JSON remain under `variants/`. Failed initial extraction/SDK diagnostic runs were corrected before recording conclusions. These private measurements are exploratory, and no rejected candidate was sent to search.

| Family | Prediction / falsifier | Observation |
|---|---|---|
| Dispatcher initialization/declaration order, output order/comma, nested flags and combined conditions | Move minimum packet IDs into native order; reject unchanged/worse packets or code | Most remain 287; reverse output order gives 264 but the wrong order; count-first initialization 300; combined-success forms 335/704. |
| Extern dispatcher/plane prototypes | Reproduce necessary COMDAT copies and change inline context if missing copies caused the residue | All three remain 287. No missing-copy explanation. |
| Flattening and split plane stage | Recover native initial references while keeping native inlining | Flat forms change budget decisions and refuse ClipNear while inlining GetPolyVertices/MatVMul/constructor; 4,977 differences. Split stage 4,741; split shared wrapper inert 287. |
| Scratch argument, reference outputs, template/static dispatcher | Recover native interface/dataflow | Reference/template forms inert 287; scratch argument 4,979; static dispatcher shortens to 1,776 B and differs 5,083. |
| Result-copy helper, pointer/reference aliases, memcpy | Remove early direct local loads so pOut's initial store ranks first | Live pointer/reference aliases and pointer-input copy helper reach 174 and the native packet order. Direct `*&local` stays 287. memcpy and value/ref-input helper forms change broad lowering. Only aliases are retained. |
| Copy helper return type, argument order, const/index inputs | Preserve corrected packets and fix tail register choice | Inert 174 except reversed stores 178. Not retained. |
| Transform count types, pointer/count initializer order, guards and stage interfaces | Restore count reload before cleanup and cursor reload after test | Conventional forms inert or worse. Array transform, lights wrappers and MatVMul/aggregate forms change inline or x87 lowering; rejected. Direct open/vector-argument helper spelling stays 17 at the final frontier. |
| Projection conditions and latches | Restore ECX/EDX roles and `je`, removing the extra move | Unsigned `n>0` reaches 18 but leaves a wrong `jbe`. Guarded do/while reaches 17 with correct guard/registers. Most nonzero/cast conditions keep the old allocation or change budget decisions. |
| Transform latch after packets/projection are corrected | Close the remaining 17 scheduling bytes without changing frame, body extent or bindings | `while(i--)` and `for(i=count; i--; )` both reach **0**. Increment placement alone stays 17. Winner is the while form. |
| Joint-change ablation | Each retained change must explain a real residue | Correct loops with the canonical dispatcher leave **113**, exclusively the packet rotation. Final live result aliases remove them. Reference aliases independently also reach zero. |
| Global header application | Retain every strict consumer | Falsified by the protected losses above; [header-check/pointer-alias/result.json](header-check/pointer-alias/result.json). One SDK regex initializer is unresolved by the diagnostic harness and is not claimed as a loss; the explicit losses already reject the family. |

Loop families were re-entered after the operation-ID evidence and corrected-packet frontier supplied a new discriminator. No unrelated context-count probe, compiler mutation or artificial declaration was used.

## Integration and remaining diagnoses

The winner was replayed byte-for-byte from the immutable search patch `af65d31afa29528e92e4c2ac3b1dff11cbd6f3d8e1ceb4e13b62ad3ecadb2117`; [handoff-identity.json](handoff-identity.json) pins it and the base identities. It preserves **591 CRLF lines, zero lone LF**. The base TU SHA-256 is `41325588206040d8ca0f1dfdb7f0f6653510ef0e19a0a205215dc174968ff668`.

Integrator action: promote this single TU candidate through the ordinary all-eight gate; do not run verify-only immediately beforehand. No manifest delta accompanies it. Search is strict-safe exploratory proof, not accepted-state publication.

Retail target diagnosis is closed by this search. The unlocated clip copies, ambiguous MatVMul_H/lights copies and the historical unused constant-pool gap remain separate unit evidence debts; they were not promoted or weakened. SDK remains a substantial source-shape reconstruction: its current body is 1,248 B against 2,048 native stub-plus-body bytes, has a frame allocation discrepancy at stub+0x0d, and uses the existing body-only manifest anchor. Recover that source and correct its locator in a separate reviewed change. Retail DrawSkyObjects remains exact; SDK DrawSkyObjects remains the inherited non-strict form.

Claim receipt: `recon/results/20261031T190216960333Z-sol-sky-8e13da9b6ab9.json`. Final machine-readable return is [return.json](return.json), recorded through `context.py record` as [20261031T192209057008Z-sol-sky-0a2b67203a8b.json](../../recon/results/20261031T192209057008Z-sol-sky-0a2b67203a8b.json).
