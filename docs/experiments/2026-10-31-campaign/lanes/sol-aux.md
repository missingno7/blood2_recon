STATUS: partial

Retail auxiliary now has a complete native-size body and **1 differing byte out of 3,408**, down from canonical **2,802** and the debug-bounds research candidate **2,610**. SDK auxiliary improves **3,144 -> 1,689** over its complete 3,744-byte native extent. Both targets remain **UNPROVEN**; no strict target gain or accepted-state publication is claimed.

The completed renderer search is **safe: true**, `whole-module/regression-checked`: [20261101T024331931895Z-sol-aux-643bef1ba831.json](../../recon/results/20261101T024331931895Z-sol-aux-643bef1ba831.json). Every parent strict row survives, both images have zero regressions, zero reference failures, zero structural mismatches and no binding conflicts. This is a maintenance handoff. The three-clean-build all-eight promotion gate has **not** run; only the integrator publishes.

**Reviewable winner**

- Merged ordinary TU: [d3d_model_backend.cpp](d3d_model_backend.cpp), SHA-256 `f22dd04bad19a6d9db5b1504ce2fa6ab13bf71922434d3d65f577c46b0678c25`.
- Required TU delta: [manifest-delta.json](manifest-delta.json), SHA-256 `7163fe4243dc564adb19df92c2a68e6c679d19ed79114a8f43ebe51212845c3d`.
- Stored immutable source patch: `c8a8343eb27992f757a026cf6979349aa1c1947f1b1eee0384988b7d3ca3a4a2`; [handoff-identity.json](handoff-identity.json) proves that applying it to the unchanged canonical backend reproduces the exact winner bytes.
- [d3d_model_shadow_caller_28444.cpp](d3d_model_shadow_caller_28444.cpp) is the recovered pass alone for reading. **Do not promote it in isolation**: it lacks the genuine caller context and cannot emit the native entry ABI.
- [search-expanded.json](search-expanded.json), [final-facts.json](final-facts.json), [EXPERIMENTS.tsv](EXPERIMENTS.tsv), native/ours listings under [obj](obj/), and the source-form scripts preserve the measurements and negatives.

The delta moves `ours_ModelAuxiliary_28444` into the existing backend TU and retires the isolated TU/source. Its callable anchors stay **retail 0x28440 / SDK 0x26460**. The internal entries remain 0x28444 / 0x26464. No RVA, toolchain flag, oracle, verifier, external provider, accepted row or protected extent is weakened. The original complete model TU is still unknown; this pair is a measured minimum caller seam, not a claim that the entire original TU has been recovered.

Integrator command, without a verify-only preflight:

```powershell
python scripts/agent/promote.py --suite renderer --tu d3d_model_backend.cpp,d3d_model_shadow_caller_28444.cpp candidates/sol-aux/d3d_model_backend.cpp --manifest-delta candidates/sol-aux/manifest-delta.json --allow-neutral
```

**Full extents and strict facts**

All distances below compare every byte of the audited aligned native extent, including missing/excess bytes. Object relocation fields are masked only for these diagnostics. Search supplies the independent strict-safety check; diagnostic distances never count as proof.

| Image / function | Native anchor / aligned bytes | Emitted before -> winner | Full differing bytes before -> winner | First difference before -> winner | Strict status |
|---|---|---:|---:|---|---|
| Retail auxiliary | 0x28440 / 3,408 | 3,456 -> 3,408 | **2,802 -> 1** | +0 -> **+0x25** | UNPROVEN -> UNPROVEN |
| SDK auxiliary | 0x26460 / 3,744 | 3,808 -> 3,744 | **3,144 -> 1,689** | +0 -> **+0x12** | UNPROVEN -> UNPROVEN |
| Retail backend caller | 0x29190 / 2,496 | 752 -> 752 | 2,303 -> 2,302 | +0 -> +0 | UNPROVEN -> UNPROVEN |
| SDK backend caller | 0x27300 / 2,096 | 784 -> 768 | 1,876 -> 1,876 | +0xa -> +0xa | UNPROVEN -> UNPROVEN |
| Retail ReadModelState27 | 0x29b50 / 48 | 48 -> 48 | 0 -> 0 | none | EXACT_MATCH retained |
| SDK ReadModelState27 | 0x27b30 / 48 | 48 -> 48 | 0 -> 0 | none | EXACT_MATCH retained |

The debug-bounds lane's candidate was freshly reproduced at isolated retail **3,360 / 2,610 differences**, SDK **3,680 / 2,937**. It was used as the starting point. The final isolated pass is not the winner: its absent register-entry context gives retail **3,392 / 2,740** and SDK **3,712 / 2,995**. With the real caller, the final body reaches native size in both images. Both native and final reserve frame **0x23c**. No stub-sized comparison or anchor move was used.

| Image | Accepted parent claims / safety result | Fresh work in this lane |
|---|---|---|
| d3d.ren | 369 retained; no whole-module loss | Local controls plus whole-module renderer search |
| d3d.ren@sdk24.2a | 255 retained; no whole-module loss | Local controls plus whole-module renderer search |
| soft.ren | 154; no source change | Not rebuilt by this selected search |
| soft.ren@sdk24.2a | 139; no source change | Not rebuilt by this selected search |
| Client.exe | 2,267; no source change | Not rebuilt |
| Server.dll | 1,661; no source change | Not rebuilt |
| softsnd.dll | 182; no source change | Not rebuilt |
| ima.dll | 90; no source change | Not rebuilt |

Parent counts identify accepted TSV claims, not new claims. Search reports one retained strict row in the changed object in each image and empty whole-module gain/loss lists. Its feedback calls the moved auxiliary row unchanged because it is still UNPROVEN; the separately audited full-extent distances show its body improvement. Canonical source and manifest hashes still match the search baseline.

**Recovered names and structure**

The sibling name is **`r_DrawModelShadows(DMatrix*)`**, directly present in Shogo glx.ren and Mac traceback symbols. [sibling-evidence.json](sibling-evidence.json) records the addresses and inferred Blood II correspondences. Existing OURS linker identities are deliberately retained, so no provider rename is hidden in this candidate.

- Sampling uses `r_SetupShadowPlane`; plane projection uses `r_SetupShadowMatrix`; pose preparation is followed by the sibling-named `r_GetSphereClipMask(DVector*, float, DPlane*, uint32*)`, `r_SetupShadowVertexLists`, and the solid clipped/unclipped model passes.
- [mac-shadow-full.txt](mac-shadow-full.txt) calls the real sphere helper at 0x14cb28 -> 0x14cc88 and shadow setup at 0x14ca9c -> 0x1670e8. Its matrix calls are the named `MatMul` at 0x17a18 and `MatVMul_H` at 0x1c158. [shogo-shadows.txt](shogo-shadows.txt) retains the Linux pass.
- Mac executes eight vector constructors, a separate center constructor, and eight plane constructors. This confirms the sibling capacities that the prior lane could only infer. Blood II's measured packet spans agree. Local names and the exact original Blood II declarations remain uncertain.
- Retail packets now occupy planes **0x20..0xa0**, points **0xa0..0x100**, center **0x100..0x10c**, five state scalars **0x10c..0x120**, parent **0x120..0x160**, view-plane **0x160..0x1a0**, and plane matrix **0x1a0..0x1e0**. The opaque 0x23c scratch allocation is gone.
- The alpha is a source **float**, even though ICL spills it to a qword across calls. Float cap arithmetic and the later double 254.4 comparison reproduce the native sequence. Using an explicit double changes the cap constants/lowering.
- The canonical `ours_ModelFrame` label denotes the signed LOD quantity corresponding to sibling `g_ModelLodOffset`, not an animation frame. A signed storage view keeps the existing unsigned-long provider's decorated symbol while reproducing signed comparisons; no new global storage is introduced.
- A private OURS matrix helper derived from the released `matrix_ops.h` reproduces the one product's native operand-load order. Its four-term addition tree is preserved. The original helper spelling/boundary is unknown; the shared header is untouched.

**Exact remaining byte**

At **RVA 0x28465 / function +0x25**, native byte is **04**, winner byte is **02**. The instruction at +0x24 is:

```text
native: EB 04    jmp 0x1002846a  ; skip the upper-bound jg
winner: EB 02    jmp 0x10028468  ; visit that jg before the lower-bound test
```

The initial min's constant-three path is threaded past the later upper comparison in native. The candidate visits that comparison and can repeat the assignment of three. This is a real unmasked code difference. Every other retail code/padding byte compares equal over 3,408 bytes. The normalized instruction diff hides local branch-target differences, so its empty output after the matrix correction must never be treated as closure. Full-byte comparison caught and retains this residue.

SDK's first difference is the plane-array base immediate at **+0x12**, native **0x8c**, winner **0x80**. Its frame size and full emitted extent now agree, but packet homes and scheduling still need separate ICL 2.4 recovery. It is not a binding-only residual.

**Tested families and falsifiers**

Compiles were sequential, at canonical scratch paths, with manifest ICL 3.0/2.4 `-O2 -Qip` commands. No VC5 rule, counter proxy, invented asm, volatile, pragma, declspec, filler, dead local, binary patch or code transplant was used. `121` completed diagnostic module observations are enumerated in EXPERIMENTS.tsv; generated-only forms are not counted. These are source-form experiments, not recovered original source text.

| Family / hypothesis | Prediction and falsifier | Measured outcome |
|---|---|---|
| Real caller / TU context | Recover the native stack stub and EAX body; reject invented ABI directives | Genuine backend restores both entries; isolated TU cannot reproduce them. Supported merge is now whole-renderer safe. |
| Five separately address-taken states | Remove the array-base register and recover native scalar call setup; reject shifted peer or wrong packet shape | Independent state scalars reproduce native calls; together with the real sphere helper, frame reaches 0x23c. |
| Three-stage vector macros / C++ operators | Match sampling schedule without extra live objects; reject extra temporaries or changed frame | C++ operator forms enlarge retail to 3,472..3,664 bytes and are rejected. Natural xyz component operations reproduce the native x/z/y schedule. |
| Direct array-member test | Preserve the record-array address independently of the outgoing helper pointer; reject the extra load/register schedule | Direct accepted-record member access restores the native comparison. |
| Sphere helper / float-vs-double distance | Recover the live radius and six-plane return control; reject spills or altered arithmetic | Genuine sibling helper boundary removes the speculative loop spill; signed plane index and reversed comma-increment order recover the native loop. Double distance does not improve it. |
| Float alpha / cap boundaries | Recover dword constants and native qword spill; reject explicit double constants or extra computation | Source float restores the native cap/threshold sequence. Full-expression min recomputes arithmetic; helper/direct/ternary and positive-guard forms do not close the count residue. |
| Signed LOD / comparison polarity | Recover stores in both clamp arms and native load order; reject changed provider mangling | Signed declaration diagnoses the issue but changes the symbol; signed reference/pointer views retain the provider. Explicit greater-than ternary reproduces the native clamp. |
| Matrix inline boundary / operand order | Fix the one swapped product without changing the sum tree; reject a moved upstream schedule | Direct expansion changes four earlier operand fields. A genuine used private helper with the one written product reversed fixes the four target bytes; control helper retains them. |
| Early enable scalar | Separate count-zero and shadow-enable tests with native scheduling; reject merged early epilogue | Named loaded enable scalar restores the native tests and tail epilogue. Retail reaches 5 bytes, then 1 after matrix correction. |
| Count min/clamp return, nested macros, min order, helper/ref, explicit statement and equality forms | Thread constant-three min arm past upper test; falsified by remaining +0x25 difference or upstream drift | Best remains **1 byte**. Standard nested min/max/clamp forms emit 3,424 bytes; ref clamp adds a fixed home. Equality changes add another branch byte. No source winner. |
| Mac constructor order and locals-before-init discriminator | Test the genuine empty-constructor source boundary rather than a declaration-count proxy | Vector/center/plane ordering and moving initialization after real locals remain **1 byte**. Initial-three reversed min worsens to 11. Family closed absent new evidence. |
| Formal DMatrix type / backend source order | Test genuine signature and deferred-function ordering | No final byte gain; established void* provider identity is retained. Backend-first ordinary concatenation is also 1 byte. |

No unsafe or larger source form replaces the safe winner. The one-byte result was not patched or called exact. Further work needs original count/min/clamp source structure or a compiler branch-threading discriminator explaining this precise constant-arm edge; frame/array declaration permutations have no remaining retail justification.

**Tool boundaries and returned state**

One initial search invocation naming only backend was refused before compilation because the delta also retires auxiliary. Claiming both TUs allowed the single completed whole-renderer search. An initial backend call through the auxiliary-only extent harness failed with `StopIteration`; finalcheck.py then measured both actual extents explicitly. Unqualified compiler_kb target queries did not locate the emitted function; the retained rc/probe harness uses exact COFF symbols and the gate's canonical paths. These tool failures are not source-form results.

Only this lane's candidate files were hand-edited. No promotion, verify-only gate, commit, push, canonical-source/state/knowledge edit, asset change or history rewrite was performed. The requested maintenance alternative is ready for integrator review; strict closure remains outstanding at the documented byte.

Returned-region receipt: recon/results/20261101T025224095235Z-sol-aux-38ccbc19092b.json.
