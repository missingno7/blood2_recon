STATUS: partial

Two strict-safe source candidates are ready under `winners/`. None of the three requested main routines becomes strict. ShadowGeometry now contains the complete retail clipping/projection/batching walk and emits the native aligned extent. NoClip remains at its starting residue. No canonical source, manifest, accepted state, asset, or Git history was changed by this lane; no promotion was run.

**Recommended files and checks**

| TU | Candidate | Renderer receipt | Result |
|---|---|---|---|
| d3d_model_core.cpp | [winners/d3d_model_core.cpp](winners/d3d_model_core.cpp) | `recon/results/20261031T214631747661Z-sol-shadowgeo-66998f4d6663.json` | `safe: true`; 13 retail and 7 SDK strict rows retained; zero whole-module losses/reference failures |
| d3d_model_shadow_geometry.cpp | [winners/d3d_model_shadow_geometry.cpp](winners/d3d_model_shadow_geometry.cpp) | `recon/results/20261031T221820488012Z-sol-shadowgeo-8f659f4934a3.json` | `safe: true`; zero whole-module losses/reference failures/binding conflicts |
| d3d_model_shadow_no_clip.cpp | No improved winner; retain canonical | Local negative experiments and rejected merge receipt below | Existing 3 retail / 1 SDK strict helper rows remain protected |

Core SHA-256: `3d1496edea892d397b977137b8360449ad5c1f4ca3aedeb25a7de86b38a600db`.
Geometry SHA-256: `8247aed000429fabed5a94cf577f64db5fb9c4bc7d5165986ba15c488fd6f404`.
The core winner is byte-identical to the round-1 candidate despite its delivery filename. Canonical line endings are retained: LF for core; existing mixed endings on unchanged geometry lines and CRLF on reconstructed lines.

The two candidates were searched separately against canonical sources. Their combined publication still requires the integrator's normal clean all-eight gate. The core change is strict-neutral. The final geometry search reports four newly strict retail rows and one SDK row, all duplicate helper/constructor implementations already represented elsewhere; this is not new distinct target coverage. The main target rows stay `UNPROVEN`. Its reported missing `ours_SubmitShadowBatch` row was an unproven invented helper replaced by the native inline flush statements.

**Before/after native facts**

The following distances include missing native tails using independently audited reachable CFG extents, aligned to the next 16-byte boundary. They remain masked diagnostic distances, never strict proof. See [full-extents.json](full-extents.json), [audit_extents.py](audit_extents.py), and [final-facts.json](final-facts.json).

| Image / target | Native RVA / aligned bytes | Emitted bytes before → final | Differing bytes before → final | First final raw difference |
|---|---|---|---|---|
| Retail Dispatch | `0x10e70` / 928 | 960 → 928 | **796 → 67** | `+0x16c` |
| Retail Geometry | `0x6d10` / 6,160 | 2,016 → 6,160 | **5,984 → 477** | `+0x1359` |
| Retail NoClip | `0x8990` / 1,280 | 1,280 → unchanged | **887 → unchanged** | `+0x5` |
| SDK Dispatch | `0x10d60` / 1,264 | 1,056 → 992 | **1,168 → 1,134** | `+0x0` |
| SDK Geometry | `0x8590` / 4,640 | 1,920 → 4,400 | **4,400 → 3,821** | `+0x1d` |
| SDK NoClip | No independent anchor recovered | unchanged | No strict/distance claim | — |

Native reachable ends are retail `0x1120f`, `0x851f`, `0x8e8f`; SDK `0x11246`, `0x97a3`. No unfollowed native CFG tails were found in these audits.

The stock search comparator lacks SDK inventory extents. It reports Dispatch 960 → 862 and Geometry 1,680 → 3,581 over their emitted ranges, classifying SDK Geometry as regressed while the completed body covers substantially more native code. The full-extent numbers above expose this difference rather than hiding it. SDK Geometry remains non-strict.

**What changed and what remains**

Dispatch follows Shogo Mac SW-Renderer `r_SetupVertexLists` at `0x8124`, checked against retail: transform before normal-light reads; three float colour/delta components; byte-wise RGBA writes into the native-sized palette; pointer walks; cached tail-map bound; grouped integer indices before pointer scaling; UV inputs read before either output store; two separate reverse output cursors; remap entries reloaded after callbacks. Retail frame is native `0x100`. The already promoted ModelHookTarget source was retained exactly; its accepted retail `0x10de0` / 144-byte row stays strict. Canonical core base is `56fd4e80d967d2a182860d356de1b53bb4e78eb6de37344306552a2677810ae9`.

Remaining Dispatch residue is 47 normalized instruction-diff lines: native register begin-call versus our memory call; matrix-address destination register; reverse-loop setup order. SDK still uses a different functor-object callback interface and is not source/strict-closed by the retail function-pointer reconstruction.

Geometry uses the shared, established `d3d_clipper.h` bodies. HOT led to `candidates/claude-1017/msg/g1_S0_F012.cpp`, which supplied a previously measured full-body starting context. The winner restores reversed triangle-pointer storage, signed visibility, native classifier/plane order, clipping into the existing arena, in-place running double bias, one real projected-vector packet, Z-before-X/Y output stores, a cached clipped-polygon end, complete record fan copies, and native cursor-based flushing. Three named DVector winding temporaries reproduce the native `-0x448/-0x43c/-0x430` packets and the clipPlanes/near/left array order; the frame is native `0xc258`.

Geometry's remaining retail diff is 47 normalized instruction-diff lines, chiefly mixed-path X/Y x87 scheduling, then resulting alignment/direct-path scheduling. Raw first difference is the branch displacement at `+0x1359`; the first different operation sequence is near `+0x13aa`, where native loads row-1 coefficients while row-0 work is still live. A 100-IL scheduling-region explanation is a hypothesis, not proven here. Do not substitute declaration-count/filler probes. SDK-only inline helper visibility is explicitly labelled OURS temporary packaging at the current TU seam; it preserves the exact retail region output while exposing the missing SDK expansion.

NoClip's 1,280-byte body is already present. Native frame is `0xbbdc`, ours `0xbbe4`; entry register selection creates the extra spill, with further spill/flush differences. Its strict siblings remain retail projection `0x8520` / 240, classifier `0x8610` / 896, release `0x8e90` / 48; SDK release `0xade0` / 48.

**Tested families, predictions and falsifiers**

Each source family was checked in canonical-path scratch with manifest-selected ICL 3.0/2.4, not VC5. The initial `compiler_kb.py try` calls selected `cl.exe` and failed target/anchor resolution; their results were discarded. [rc.py](rc.py) uses the actual renderer compiler/environment and ordinary scratch sources. Local object checks are weaker than the full renderer search; the rejected merger demonstrates why.

| Family / files | Prediction and falsifier | Observation |
|---|---|---|
| Core native palette/pointer flow, `core-v1..v3` | Native float/frame forms should replace double spills; falsified by unchanged double homes, worse distance or strict loss | Frame `0xe0 → 0x100`; 796 → 709 → 683; separate first/current cursor later mattered |
| Core palette counter/linkage/scope/typedef forms, `core-v4..v15` | Alter native loop/input homes; falsified by identical output | Many inert at 683/710; helper ordering reached 680; unsigned ascending loop 611 before later corrections |
| Core normal-record/UV/grouped indices/bound/dual cursors, `core-v16..v19` | Match transform/light order and native pointer arithmetic | 401 → 259; countdown with distinct first/current cursors reached 67, native extent/frame |
| Core remaining spelling/type/call/arithmetic forms, `core-v20..v31` | Close the register-call/address/setup residue; falsified by identical or worse output | Typed callbacks, indexed matrices, assignment order, dereference/cast/wrapper calls, operand swaps mostly inert at 67; source assignment before begin worsened to 492 |
| Geometry visible clippers and in-place projection, `geo-v1..v16` | Recover missing expansion and native bias behavior | 2,016 → roughly 6 KiB; corrected alias-safe copies and reversed pointer array; intermediate 5,798 / 5,433 distances; incomplete/wrong scratch representations not retained |
| HOT full-body control flow, `geo-v17..v31` | Native switch/visibility/flush flow should retain complete clipping while reducing structural mismatches | 1,926 → 1,670 → 1,249; frame became exact. Template packaging, named classifier and pointer views were inert; reversed source case order worsened to 5,495 |
| Cached polygon end / Z-first / named vectors, `geo-v32..v37` | Match native loop/store dependencies and packet ranks | 1,237 / 1,185 / 1,183; direct Z and three named vectors reached **477**, exact aligned extent and packet layout |
| Last projection forms, `geo-v38..v41` | Match row-X/Y schedule without changing semantics or packet frame | Extra scalar/vector input caches worsened to 525; plain position pointer was inert at 477; MatVMul_H substitution worsened to 1,066 / 6,192 bytes |
| NoClip flush/linkage/base-pointer forms, `snc-v1..v5` | Remove entry spill; falsified by identical output or helper loss | All remain 887; no new winner |
| NoClip calls to genuine float inline projector, `snc-v6` | Native inline-helper context should remove spill while preserving helper copy | 904 and missing strict projector in the isolated TU: rejected locally |
| Shared shadow unit, `merged-v1..v3`, round 4 | Preserve code and bijective literals while exposing SDK helper expansions | Local raw equality and later standalone strict checks were insufficient; full search rejected seven protected retail rows. No publication |
| SDK visibility, round 5 | Expose SDK bodies while retail objects remain equal | Safe; retail effective output equals round 3; SDK 4,336-byte body. Superseded by final round 6 |

**Rejected shared-unit package — do not promote**

`shadow-unit.patch.json`, `manifest_delta_shadow.json`, and `winner-shadow-unit.cpp` are rejected scratch artifacts, not recommended winners. Receipt: `recon/results/20261031T220120674379Z-sol-shadowgeo-d5364cffa89f.json`, **safe: false**. New `.data1` binding conflicts in `d3d_clip.obj` and `d3d_model_shadow_no_clip.obj` would downgrade these existing exact rows:

`ClipLeft 0x4350/704`, `ClipTop 0x4610/688`, `ClipRight 0x48c0/688`, `ClipBottom 0x4b70/704`, `ProjectVertexWithBias 0x50f0/224`, shadow projector `0x8520/240`, shadow classifier `0x8610/896`.

The unused invented Wide helper caused an additional local literal-pool prefix problem; removing it repaired local checks but did not solve whole-image pool bindings. No ignores, parent-claim weakening, fallback-unit edits or literal placement tricks were used. The recommended winners require **no manifest delta** and leave the current source owners intact.

**Every image / gate scope**

| Image | Final evidence |
|---|---|
| d3d.ren | Both recommended renderer searches safe; core 13 parent rows retained; all whole-module protected rows retained, including the 3 no-clip helper rows |
| d3d.ren@sdk24.2a | Both recommended searches safe; core 7 parent rows retained; no strict losses, including no-clip release |
| soft.ren | No consumer TU changed; not freshly rebuilt by these selected searches |
| soft.ren@sdk24.2a | No consumer TU changed; not freshly rebuilt by these selected searches |
| Client.exe | Engine unchanged; not freshly built |
| Server.dll | Engine unchanged; not freshly built |
| softsnd.dll | Driver unchanged; not freshly built |
| ima.dll | Driver unchanged; not freshly built |

Final full renderer gate: round 6 `safe: true`, zero reference failures, zero structural mismatches, zero binding conflicts, zero protected losses. All-eight promotion gate: **not run**, reserved for the integrator by `candidates/CODEX_COMMON.md`. No linked-game or runtime behavior claim is made.

Intermediate safe geometry receipts: round 2 `20261031T214813560537Z-sol-shadowgeo-b478886de895.json`; round 3 `20261031T215117644322Z-sol-shadowgeo-ba96ac41bead.json` reused identical region output after preserving line endings; round 5 `20261031T220459883076Z-sol-shadowgeo-b31e9110eda1.json`. Round 6 supersedes them. Useful local details are in `final-facts.json`, `full-extents.json`, `*-strict.json`, `obj/*.diff`, and the numbered variant scripts.

Resume with the two recommended TUs, not the rejected merger. New evidence is needed for Dispatch's last register/address choices, Geometry's X/Y schedule, and NoClip's entry liveness/spill. Canonical source identities at handoff: core `56fd4e80…`, geometry `30b3ea0a…`, no-clip `d7ac7064…`; exact hashes are in the returned handoff metadata.

Returned immutable handoffs: core `recon/results/20261031T222210441773Z-sol-shadowgeo-21cffed91fee.json`; geometry `recon/results/20261031T222213779963Z-sol-shadowgeo-5ab45666c5e9.json`; no-clip `recon/results/20261031T222216476361Z-sol-shadowgeo-e45c0886d3f4.json`.
