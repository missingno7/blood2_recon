STATUS: partial — precise compiler discriminator; no new candidate

Returned handoff receipt: `recon/results/20261101T065356884338Z-sol-aux-a786d148c4d7.json`.

The reviewed maintenance source is now canonical and remains the best checkpoint: SHA-256 `766d7b23688c21c91f99409fc97fd7851e6b9fe70bd8de0d87f9fe0d8e8841a4`. This continuation found **no qualifying gain**. Retail remains **829 differing bytes over 2,496 B** (emitted 2,480 B, missing 16 B included); SDK remains **990 over 2,096 B** (emitted 2,096 B). The root candidate was not changed. [identity.json](followup4/identity.json), [baseline.json](followup4/baseline.json).

The blocking discriminator is **phase-2 PRE_Eliminate's partial redundancy elimination of the texture-list head load**, demonstrated immediately before and after the actual pass in the installed, unmodified ICL 3.0 compiler. Removing the checkpoint's extra initial bind-cursor copy exposes a reusable original-head value; PRE preserves it across the stage loop instead of issuing the native miss-path reload. This changes saved-register roles, spills and later offsets. It is not a declaration-count, fixed-slot or literal-pool problem. No repeated loop/name/type-count sweep follows this falsification.

Publication and verification

No renderer search or promotion was run in this continuation: no variant has a zero-loss strict gain or a large safe distance cut. The one earlier maintenance search is `recon/results/20261101T061100530380Z-sol-aux-62740e1cb70d.json`, **safe: true**; it is historical evidence, not a fresh search for these failed forms. Canonical currently equals that maintenance candidate. No new promotion is warranted. The exact maintenance command supplied to the coordinator was:

```powershell
python scripts/agent/promote.py --suite renderer --tu d3d_model_backend.cpp candidates/sol-aux/d3d_model_backend.cpp --allow-neutral
```

This worker did not run that command or a verify-only publication gate. There is no new gate result/refusal to report. No manifest, locator, ABI, canonical source, accepted row or oracle was edited. The experimental DMatrix formal used its real decorated diagnostic name only in its private object; it is not proposed as a public rename. The previous complete-body report is preserved in [REPORT-followup3.md](REPORT-followup3.md).

Every candidate and the baseline were compiled with the pinned per-image manifest options `-nologo -Qvc5 -O2 -Qip /MT` in the gate's canonical scratch layout. All **three current retail strict TU rows** and **two SDK strict TU rows** retain identical complete COMDAT code, masks, relocation targets and addends in all eleven cases. The SDK shadow's non-strict distance also stays 1,688 B. [probe-checks.json](followup4/probe-checks.json). Printed diagnostics and GDB-traced objects were independently checked against ordinary compilation; instrumentation changes no emitted function or pool payload.

| Image / protected row | Native RVA | Extent | Before / after |
|---|---:|---:|---|
| Retail dl_Insert | 0x8f00 | 32 B | EXACT_MATCH / identical |
| Retail r_DrawModelShadows | 0x28440 | 3,408 B | EXACT_MATCH / identical |
| Retail ReadModelState27 | 0x29b50 | 48 B | EXACT_MATCH / identical |
| SDK dl_Insert | 0xb730 | 32 B | EXACT_MATCH / identical |
| SDK ReadModelState27 | 0x27b30 | 48 B | EXACT_MATCH / identical |

Residue classification

- **Lookup value lifetime / register allocation, dominant.** Native retail loads head at +0xa3, searches using EAX and merges the return in ECX, copies ECX to ESI at +0xe0, tests ECX and reloads shared->renderData on miss. Checkpoint instead initializes ESI at +0xac and later tests/caches ESI. Its same extra initialization occurs in the other three inline copies. Early environment texture register mismatch begins at +0x1a (native EBX, ours EBP). The final inline copy has EBX/EBP interchanged. Small instruction and alignment differences shift later bytes, so 829 is not a count of independent missing statements. SDK's first mismatch is +0x2f, with embedded node/texture-pointer roles and head reuse accounting for most structural differences; native reloads the node into EBX and constructs its embedded packet in EDX.
- **ICL-LOC-04 fixed packets: already accounted for.** Address-taken fullbrite output and saved alpha state remain at native retail +0x10 / +0x0c; final frame is 0x1c, SDK 0x18. The reference-cursor probe creates an additional address-taken packet and is rejected. The canonical-shared-binder probe's extra +0x14 saved head is a spill caused by the newly live value, not a misplaced source aggregate. Operation recycling is traced, not manipulated.
- **ICL-ORD-03 CSE emission: not the remaining source-order fix.** Both CSE emissions preserve the checkpoint's source initialization; the nullable compound form still has its separate miss-path load after CSE #2. The divergence is introduced by a subsequent PRE pass. The genuine UV snapshot retains the native ready-load/store order; moving that boundary alone emits identical code. [ir-classification.json](followup4/ir-classification.json), [trace/](followup4/trace/).
- **ICL-CTX-04 pool: excluded.** The full sequence of .data1 payloads is identical for every source case in each image, including the unused 7.0 entry. There is no new literal value, packet-order change or protected binding change. The typed matrix formal and removing explicit inline are also code-inert.
- **Missing statements: no missing draw/state pass found.** All native call categories remain represented: four r_DrawTheModelTris, two alpha-state reads, one shadows, one bounds, three direct GetRenderState, eight SetRenderState, ten SetTexture, plus eight retail/four SDK LoadTexture calls. Native/candidate instruction counts remain 648/646 retail and 542/540 SDK including alignment. These are structural observations, not strict proof. The independent unresolved tail is native `xor edx; test flags,2; setne dl; test edx` versus the folded bit branch. The uint8 probe restores materialization but adds non-native `movzx`, worsening SDK. Earlier int/!!/ternary fold; bool/DBOOL adds extension. No artificial getter was introduced merely to stop optimization.

Exact pass evidence

[pre-pass-evidence.json](followup4/pre-pass-evidence.json) contains the four target graphs (pre-phase2, immediately before PRE, immediately after PRE, pre-phase3) and object identity checks. Compiler registration tables identify PRE_Eliminate at **0x593cc0** (descriptor **0x787024**) and the registered no-argument DG_Dump_Graph printer at **0x52ebf0**. GDB breakpoints invoke that printer at pass entry/return; no compiler or oracle bytes are patched. The campaign `trace2.py`, `emit.py`, `opids.py` and `evsum.py` are private copies under followup4/iclids, with path adapters and target-only hook enabling. Target routine ordinal 5 is independently checked from the graph entry label.

For the compound nullable form:

| Point | Operation | Block | Meaning |
|---|---|---:|---|
| Before PRE | 792 LD | 2 | Initial guard read of shared->renderData |
| Before PRE | 798 LD | 3 | Search argument read |
| Before PRE | 894 LD, 895 IF_EQT | 21 | Genuine miss-path reload followed by its test |
| After PRE | 151 ASSIGN | 3 | Preserve original head as new merged t14 |
| After PRE | 895 IF_EQT | 21 | Test merged t14; no load in this block |
| After PRE | 894 LD | **46, new edge block** | Reload only on the no-head edge, preds 2, succs 21 |

Thus the miss load is **partially moved/reused**, not simply deleted everywhere. PCG's first translation dump already reuses the head through the loop. The CSE trace shows 894/895 emitted together before this transformation; PRE alone demonstrably separates their blocks. In the checkpoint, op798 is already an ASSIGN of the initialized bind cursor before PRE and remains an ASSIGN afterwards; the miss load stays in block22, but the extra cursor copy remains. Native needs the separate return temporary without that early initialization **and** the reload on miss. Both halves are not yet reproduced together.

`P2OPT_preopt=0` was an isolated diagnostic ablation, not a candidate flag; emitted bytes and graphs were invariant. Its name therefore does not establish that it disables this PRE_Eliminate pass. `P2OPT_pre_debug=1` printed no useful trace. The direct pass-boundary graph observation above supplies the decisive evidence. [pre-ablation.json](followup4/pre-ablation.json), [pre-debug-identity.json](followup4/pre-debug-identity.json), [p3-trace-identity.json](followup4/p3-trace-identity.json).

Tested families, predictions and falsifiers

All values below are complete native-extent differing bytes (retail / SDK); [rounds.tsv](followup4/rounds.tsv) retains exact source hashes, extents and first differences. Each source case has its adjacent hypothesis JSON.

| Family | Prediction / falsifier | Result |
|---|---|---|
| Compound nullable lookup | Remove initialized-cursor PHI and recover native reload; falsified if old head remains live | 1,776 / 990; PRE exposes the discriminator above |
| Member-search spelling | Implicit-this traversal may yield native merged return; falsified by identical artifact | 1,776 / 990; same target code as compound, no original member evidence |
| Ordinary auto-inline | -Qip might preserve a distinct return boundary without explicit inline; falsified by byte identity | 829 / 990; identical |
| Promoted stage argument | Normal promoted scalar might alter compare DAG; falsified if extension folded identically | 829 / 990; identical |
| Canonical shared bind/current boundary | Existing native-guided binder structure may recover return/live ranges; falsified by head retention/spill | 1,778 / 1,328; adds live-head spill |
| Consuming reference cursor | Traversal might kill old head; falsified by fixed-home packet or loss | 1,985 / 1,328; address-taken packet, rejected |
| Direct local cursor traversal | Consume real cursor without reference packet; falsified by non-native lookup/liveness | 1,796 / 990; rejected, no loop permutations follow |
| uint8 shadow result | Materialize native boolean; falsified by extra extension or SDK loss | 813 / 1,006; non-native movzx, rejected |
| Make-current split alone | Native helper boundary may change bind result lifetime; falsified by identical code | 829 / 990; identical |
| Genuine DMatrix formal | Sibling type may change alias treatment; falsified by identical body | 829 / 990; identical; no ABI delta |

Sibling statement order and next discriminator

Rechecked [Mac r_DoModelDrawing](followup3/mac-r_DoModelDrawing__FP7DMatrix.txt) at 0x14ce24 and [Linux r_DoModelDrawing](followup3/linux-r_DoModelDrawing__FP7DMatrix.txt) at 0x1e168. Both confirm the existing order: environment-all draw; otherwise optional environment draw and blended normal draw with state restoration; otherwise normal draw using the setup output; finally shadow hook bit, box convar, really-close near-plane restoration. Mac tests the shadow bit at 0x14cf88..0x14cf94 and Linux at 0x1e2f2..0x1e2fc. Neither exposes the Windows D3D stage-chain implementation or forces the ICL materialized boolean. There is no new genuine missing statement to insert from those bodies.

The canonical world/panning-sky binders supply stronger D3D structural evidence than inventing another accessor: `r_FindStageTexture`, `r_BindCachedTexture`, `r_SetCurrentTexture`, and SDK embedded-node accesses. The native make-current primitive is documented at retail 0x8f60. [shared-evidence.json](followup4/shared-evidence.json) records source hashes and the binary-guided provenance. Transferring the whole boundary was measured and regresses; these are reconstructed canonical sources, not recovered original LT1 headers.

Re-entry needs an original LT1 D3D stage-list accessor/binder declaration or independent native call-site evidence of a real memory-affecting boundary that prevents this particular PRE reuse. Do not add a fake call, volatile, type view, dummy use, declaration padding or tuning flag to force the reload. An independent source-level discriminator for materializing the shadow predicate remains secondary. No helper movement/name/locator change is proposed; the prior [manifest-review.json](followup3/manifest-review.json) remains applicable.
