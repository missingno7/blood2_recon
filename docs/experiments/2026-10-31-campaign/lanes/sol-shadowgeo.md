STATUS: partial

Follow-up 2 closes **12 of the last 14 retail ShadowGeometry bytes**, leaving **2/6160 differing bytes**, still UNPROVEN. The first projector call now matches exactly. The retained complete body, native frame 0xc258 and native packet/spill offsets match. The two-byte candidate's renderer search is **safe: true**, with no whole-module strict losses, binding conflicts, reference failures or protected failures in either affected image. No strict main-function gain is claimed.

The requested 14-byte maintenance fallback was also searched once and is **safe: true**. Recommendation: the two-byte candidate for the retail-first brief; the 14-byte alternative is available if the coordinator prefers its better unproven SDK distance. The SDK strict row survives both. No publication, commit, canonical edit or promotion gate was run by this worker.

## Ready source, receipts and exact commands

Preferred source: [followup2/winner-sharedprecision-d3d_model_shadow_geometry.cpp](followup2/winner-sharedprecision-d3d_model_shadow_geometry.cpp).
SHA-256: `c2d9a163c35d69010850c3f95a5d696f82e2d38193def6f5e928c466a24fd78b`.
Renderer result: `recon/results/20261031T232734774080Z-sol-shadowgeo-47c7128ce084.json`; `safe: true`.

Exact maintenance promotion command, **for the designated integrator to run**:

```powershell
python scripts/agent/promote.py --suite renderer --tu d3d_model_shadow_geometry.cpp candidates/sol-shadowgeo/followup2/winner-sharedprecision-d3d_model_shadow_geometry.cpp --allow-neutral
```

`--allow-neutral` is required because no new strict row is added; it still runs all protection and reproducibility checks. The command was checked against promote.py --help and was not executed.

Requested 14-byte alternative: [followup2/d3d_model_shadow_geometry.cpp](followup2/d3d_model_shadow_geometry.cpp).
SHA-256: `5507feaa1aad2f82bb5ee5b59d2578ba624cb4b7a5725912ebe17525350def20`.
Renderer result: `recon/results/20261031T232323248546Z-sol-shadowgeo-aaf77c44e7b5.json`; `safe: true`.

```powershell
python scripts/agent/promote.py --suite renderer --tu d3d_model_shadow_geometry.cpp candidates/sol-shadowgeo/followup2/d3d_model_shadow_geometry.cpp --allow-neutral
```

Each source candidate was searched exactly once. The 14-byte search implements the coordinator's explicit fallback instruction. The first two-byte mixed-precision search is also retained: `recon/results/20261031T232019639344Z-sol-shadowgeo-38de5c0e60c5.json`, safe true, source [winner-d3d_model_shadow_geometry.cpp](followup2/winner-d3d_model_shadow_geometry.cpp), SHA-256 `50c982d21bbd052fab44df726644850db6aac2881b3277467e66d13814816aec`. Its SDK distance was3842. The final shared-precision candidate is a separate SDK discriminator: identical retail bytes and13fewer SDK differing bytes, with new object regression checks before its one search. No full build was used as a blind local source-search probe.

## Baseline, strict facts and images

Canonical geometry still has SHA-256 `8247aed000429fabed5a94cf577f64db5fb9c4bc7d5165986ba15c488fd6f404`, the e3167a28 source named in the brief. Its row-snapshot-only copy is the 14-byte starting checkpoint; the final two-byte source adds F32 main/helper bias and step types with natural range/int division. [Review diff](followup2/review.diff) is against current canonical. Existing mixed line endings are preserved.

| Image | Full aligned native extent | Canonical -> preferred candidate size | Canonical -> preferred full distance | Initial 14-byte candidate distance | Main status |
|---|---|---|---|---|---|
| d3d.ren | RVA 0x6d10 / 6160 (6159 reachable span) | 6160 -> 6160 | 477 -> **2** | 14 | UNPROVEN throughout |
| d3d.ren@sdk24.2a | RVA 0x8590 / 4640 (4627 reachable span) | 4400 -> 4400 | 3821 -> **3829** | 3812 | UNPROVEN throughout |

The preferred SDK non-strict distance regresses **8 bytes versus canonical**, or 17 versus the 14-byte alternative. Candidate-length SDK probes are 3581 -> 3589; full distance includes the missing 240-byte tail. Its first difference is +0x5, versus canonical +0x1d. The SDK result is explicitly reported as a regressed non-strict row, and is not counted as a gain. The 14-byte alternative improves SDK full distance by nine bytes versus canonical.

Fresh object engverify checks retain all **8 retail / 1 SDK** strict emitted rows for the preferred source. The renderer search feedback retains **4 retail / 1 SDK** prior strict claims, has zero newly strict rows, empty whole_module_losses/binding_conflicts, zero reference/structural failures and empty protected_failures. These proof levels/count sets are reported separately; object-only rows are not added to accepted totals. The preferred main remains UNPROVEN at two bytes. The fallback search likewise has no strict loss.

The other six images—soft.ren, soft.ren@sdk24.2a, Client.exe, Server.dll, softsnd.dll and ima.dll—do not compile this TU and were not freshly built by this worker. The integrator's promotion gate owns clean all-eight acceptance. Dispatch promotion is coordinator work outside this follow-up; no model-core source or other lane was edited. No renderer fallback TU, oracle, header, manifest, provenance ledger, accepted-state row, compiler binary or verifier was modified. No manifest delta is needed: source, flags, object, modules, RVAs, NOT_LINKED/ignore rows and vtables are unchanged.

## Classification: slots, source precision and scheduling

The 14-byte starting frame already had native 0xc258 allocation and fixed packet order. The projected DVector is a 12-byte address-taken packet at automatic+48692, mapping to EBP-0x414. Bias is instead a **register-allocation spill**, RC304 at automatic+49720 / EBP-0x10. It is not an address-taken scalar packet. ICL-LOC-04/05 lowest-surviving-reference ordering applies to the former and does not explain the bias's scalar spill width. Turning bias into a reference/formal packet in the prior round changed the frame and failed.

The first-call block B118 had only **8 ILs**, including an F64-to-F32 FMOV which emits no standalone instruction. GRA added the bias QWORD FLD before that conversion. Its conversion/dependency priority made the scheduler issue bias FLD first, ahead of outgoing stack allocation and the destination load, then source/destination stores in the wrong order. There is no 100-IL scheduling-region boundary or alias barrier at this site. B108 is only 81 pre-schedule ILs; its remaining two bytes are a separate register-result choice.

The old inference "QWORD spill means source double" was false. Read-only inspection of **Intel 3.0 P98309 mcpcom.exe**, SHA-256 `e91f52e238f84185a40384531440e204bd274008be503174045ec813221890c9`, shows:

- FP register-class spills normally allocate eight bytes at compiler VA 0x6e11f0..0x6e1287, independent of a C++ F32/F64 declaration.
- GRA's ordinary FLD reload path at 0x700fc1..0x701012 uses double-width memory. Its dword specialization requires a canonical dword FLD producer; derived arithmetic values do not qualify.
- Therefore an arithmetic result declared float can retain excess precision in a QWORD spill. This is directly corroborated by the candidate's unchanged QWORD loads/stores.

The causal trial used `float bias; double biasStep;` in main and `float bias` in the existing inline projection helper. Changing main alone introduced a separate promoted value/home; changing helper alone retained the old main F64 identity. **Together they remove the one narrowing FMOV**, retaining RC304 and EBP-0x10. The final recommended source uses both float variables; this subsequent step-type choice retains the identical retail output.

Fresh trace `followup2/obj/bias32-trace.d3d.ren.log` proves B118 drops from eight to **seven ILs**. The resulting schedule is native: ADD ESP clock1, pBatch/EAX load2, bias QWORD FLD3, destination store5, source store6, float FSTP7, CALL11. Baseline was bias FLD1, FMOV3, ADD ESP5, pBatch6, source store7, destination store8, FSTP9, CALL13. All twelve setup bytes close with no frame/packet displacement. See [compiler proof and trace report](followup2/call_analysis/REPORT.md).

`biasStep` can be float or double without changing the two-byte retail output. SDK testing distinguishes the emitted source choices: float step reduces its distance by13bytes versus double step. Natural range/int division and an explicit float denominator cast also give identical output in both images; the final source uses the natural expression. This supports the shared-source float choice but does not uniquely prove the original declaration, so the source comment retains uncertainty. A QWORD step spill or unsigned FILD alone cannot prove a source double type.

## Remaining exact two bytes

At function +0x13f6 / RVA 0x8106:

```text
native: fxch st(2); faddp st(1)
ours:   fxch st(1); faddp st(2)
```

The differing operand bytes are +0x13f7 and +0x13f9. The preceding stack is `[reciprocal, dotSum, y3, bias]`; native retains dotSum's register for the addition, ours retains y3's. The shared following FMULP leaves the same product/stack. Prefix, following body, size, alignment and instruction count (1748) otherwise match diagnostically.

The actual backend rule is located at compiler VA 0x721530 / decisive branch 0x721956: with an unassigned FP result and both operands dying, retain the **first canonical operand's register**, unless it is already TOS, in which case retain the second. Candidate canonical operands are early y3 (#19), later dotSum (#40); TOS is reciprocal. Thus y3 deterministically wins. Source FP width is not consulted on that branch. Source commutations and accumulator assignments canonicalize to the same operands. A real change must reverse canonical identity, extend an operand through an actual later use, or provide a genuine preassigned result context. No evidence-backed source form doing that while preserving the full prefix emerged. Dummy uses, artificial joins and arithmetic identities are rejected. [Backend classification](followup2/call_analysis/X87-TIE.md).

Residual: `followup2/obj/bias32-formal32.d3d.ren.diff`. This is a classified, resumable strict blocker; it is not an accepted function match.

## Bounded experiments and falsifiers

All compiles were sequential, at canonical source paths with the manifest's Intel command. No VC5 allocation model was used. The -Qvc5 driver option remains the existing compatibility flag.

| Family | Retail result / falsifier |
|---|---|
| Fresh canonical+row snapshots, full P2/P3 print-only capture | Reproduces 14/6160, native c258 frame |
| Direct projection body in caller, local/shared packet | Inert14; source ownership alone does not change these webs |
| Real pBatch++ three-call cursor walk | 343/6176; extra homes/updates, first-call mismatch persists |
| Named dot accumulator / compound accumulation | Inert14; same canonical FADD |
| Fixed-three triangle loops | 5792/6512 and5835/6528; unrolling/traffic/frame fail |
| Main bias F32 only | 1049/6176; late -0x40 spill home and mixed-loop conversion |
| Step F32 only | 18/6160; swaps update arithmetic operands, call mismatch remains |
| Main bias+step F32, helper F64 | 350/6160; call order fixed, home -0x40 and redundant discard remain |
| Main bias F32 + helper F32 | **2/6160**, native frame/home/call order |
| Main bias+step/helper all F32 | Same2; step type not identified uniquely |
| SDK cross-image step discriminator | F32 step lowers SDK full distance3842 ->3829 while retail stays2; natural float range/int division emits the same bytes as the retained explicit-double denominator form |
| All 24 genuine four-coefficient producer orders (23 new plus retained reverse order) | Minimum2 in retained native load-order context; no zero. Another order gives3 raw masked bytes but wrong coefficient-load binding order, so is not a strict improvement |
| Genuine F64 reciprocal expression | 4; two widened QWORD literal divides contradict native DWORD divides |
| Early double translation / meaningful late FP precision conversions | Inert2; widening does not change backend canonical tie |
| Remove snapshots in new F32-bias context | 465; reintroduces pre-GRA alias barrier |
| POD / float-array projection packet in new context | 6752/6768 emitted and broad frame/body changes; rejected |

The prior 51 experiments remain in [REPORT-followup1.md](REPORT-followup1.md). Their negative families were not blindly repeated: the new F32 source-type/derived-spill fact supplied the discriminating context. Original candidate sources and logs remain in their respective private directories.

## Verification and handoff

The clean preferred file was frozen before its object checks and renderer search; its hash has not changed afterward. [facts.json](followup2/facts.json) retains full native-extent diagnostics, strict sets, expanded renderer feedback and the exact promotion command. Both searches are exploratory/regression-checked receipts; only the designated integrator can run journaled all-eight publication. No verify-only or promote command was run.

The recommended next work is a genuine producer/result-context reconstruction for the two-byte x87 tie, using the pinned backend rule. Further ordinary casts/names/assignments have already been falsified. This worker returns the TU so the maintenance improvement can land now without implying strict closure.

Returned-TU receipt: `recon/results/20261031T232814846383Z-sol-shadowgeo-4ac7206b9b7a.json` (`status: returned`).
