# c1201-frame: VC5 frame and .bss diagnostics

Status: diagnostics complete; general final-listing frame prediction is **not established**.
No reconstructed source, manifest, knowledge file or accepted-state row was edited. Nothing was committed.
New implementation: `scripts/vc5frame.py`; asset-independent tests: `scripts/test_vc5frame.py`.
All diagnostic names and analysis comments are OURS. External Mafia/reccmp material supplied ideas only;
no external implementation was incorporated. VC5 density-sort behavior below was independently checked
against the installed compiler's disassembly and newly compiled probes.

## Measured rules

| ID | Statement | Evidence / controls | Holdouts | Conclusion |
|---|---|---|---|---|
| FRAME-01 | Count emitted memory operands by symbolic occupant; a read-modify-write contributes 2, LEA 1. Preserve aliases, inline-numbered locals, `$T`, `tv` and numeric-prefix homes. | All collected `/FAs` listings; synthetic parser tests; register-pressure programs. | Native operand mapping on ten census rows reproduces every census unmasked-byte distance and first byte difference. | Implemented diagnostic inventory. Pointer-indirect references and pre-tail-merge copies remain unknown. |
| FRAME-02 | For ordinary scalar homes: descending reference weight; equal-weight processing by earliest last reference; overlay only noninterfering lifetimes. | Small pressure controls: `/O2` 28/28 and `/O1` 36/36 pairs. | Real game holdouts below fail some predictions. | Supported only for the measured compact scalar programs. Not a general rule for game functions. |
| FRAME-03 | Above 128 packed ordinary bytes, VC5 runs an **unstable** density partition sort: integer `1000*weight/size`, strictly greater partition, lower inclusive midpoint pivot, no secondary comparator key. | Read-only c2 `0x459eb7..0x459fce`; 128/132-byte boundary controls in both modes; 40-value controls. | Reverse-use 40-value holdouts, both modes: every scalar offset and pair correct. | Supported for the pinned VC5 SP3 compiler and complete scalar probe inputs. Do not substitute stable sorting. |
| FRAME-04 | Total frame size cannot substitute for packed ordinary-home bytes. Nor can final listing references always substitute for allocator-time references. | `w_LoadWorldBsp`: total-frame-density proxy repairs Client's small scored subset, but worsens Server's subset. | `JoinSession`, `w_InitLightTableFromLightObjects` remain imperfect. | Generalization rejected. No automatic hidden-reference inflation or fit to observed slot offsets. |
| FRAME-05 | A stack displacement symptom does not identify a moved local home. Check all references to the named occupant and corresponding non-stack operands. | Ten census rows below. | Four exact-tag rows include vector-component ordering and constructor scheduling. | None of these ten is established as a uniform home-permutation residue. |
| BSS-01 | Uninitialized plain/file-static identifiers use ascending bucket `(h^(h>>16))&1023`, with uint32 `h=4*h+(h>>4)+byte` for each ASCII byte. | Completely bound `de_file`, `de_memory`, both images: 54/54 pairs. | `dhashtable` both images, `interface_helpers` and `render` Client: 24/24 pairs. | Supported. Declaration order alone gives 28/54 control pairs and 17/24 holdout pairs. |
| BSS-02 | Within a bucket, reverse **first declaration** order; an earlier extern matters. Explicit zero definitions follow hashed definitions, in definition order. | Eight fresh `/O2`/`/O1` order/extern/zero-tail probes, all predictions correct. | `Packet` and `stringmgr` both images: complete layout/order preserved, 12/12 pairs. `de_memory` puts explicit-zero `g_MemRefCount` last. | Supported for tested identifiers, externs and zero definitions. Namespace/class/local-static hash-key spellings and general alignment are not claimed. |

Pinned c2 SHA-256: `e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae`.
See `c2-density-disassembly.json`, `input-pins.json`, and each listing/probe directory's plan and compile log.
Existing VC5-RA-11/14 and VC5-LOC-03/07 supplied relevant prior hypotheses, not acceptance proof.

## Frame model accuracy

The model never uses observed relative offsets to choose the order or sharing of homes. It uses their
signs to distinguish locals from parameters, and compares predictions to offsets afterward. It builds
CFG liveness from emitted instructions. Address-taken/indexed aggregates, mixed widths, parameter reuse,
and unknown raw stack operands are explicitly excluded. Unknown indirect jumps cause refusal. EH
funclets in `text$x` are retained separately rather than appended to the parent's instruction stream.
`frame_bytes` means explicit SUB/CHKSTK reservation; push-created homes are also visible in the equates.

`last-reference` includes the measured VC5 density sort when its **predicted eligible scalar bytes** exceed
128. `history` replays stable weight overtakes on the observed reference stream; it cannot recover earlier
C2 ordering. `frame-density` is an explicitly exploratory alternative using **total frame bytes** as its
cutoff. Scores below compare equal-width eligible occupant pairs, including predicted/observed sharing.
They are not percentages of complete frame correctness. `0 scored` is not a successful prediction.

Every game control/holdout below freshly verifies `EXACT_MATCH` in the listing build. Source identities,
RVA/size and model results are in `frame-control-summary.json`; complete inventories/exclusions and
shared-block candidates are in `listings/<image>/<TU>/frames.json`.

| Role / function | Image | RVA / code bytes | Explicit frame bytes | last-reference (= history), correct/pairs | total-frame-density proxy |
|---|---|---|---:|---:|---:|
| control: w_LoadWorldBsp | Client | 0x19a20 / 4400 | 5840 | 11/21 | 21/21 |
| control: w_LoadWorldBsp | Server | 0x5f3c / 3538 | 5836 | 26/66 | 25/66 |
| control: sm_CreateNextObject | Client | 0x26510 / 2128 | 1396 | 0 scored | 0 scored |
| control: sm_CreateNextObject | Server | 0xd89b / 1601 | 1400 | 3/3 | 3/3 |
| holdout 1: JoinSession(sockaddr_in*) | Client | 0x664d0 / 1856 | 224 | 5/6 | 6/6 |
| holdout 1: JoinSession(sockaddr_in*) | Server | 0x2af15 / 1405 | 220 | 4/6 | 4/6 |
| holdout 2: w_InitLightTableFromLightObjects | Client | 0x1b380 / 1024 | 428 | 1/3 | 2/3 |
| holdout 2: w_InitLightTableFromLightObjects | Server | 0x73b1 / 654 | 424 | 5/6 | 5/6 |
| initially planned extra holdout: model_InternalLoad | Client / Server | 0x361e0 / 1360; 0x13906 / 1112 | 616 / 604 | 0 scored / 0 scored | 0 scored / 0 scored |

Controls: 40/90 pairs for last-reference/history, 49/90 for the proxy. The two **independent real holdout
functions** give 15/21 and 17/21 pairs respectively across the images. No complete game-frame prediction
is claimed. This fails the hypothesis of a general final-listing-only predictor.

Useful local explanation: Client `w_LoadWorldBsp` overlays `_pPortal$`, `_pEffectData$`, `_totalVerts$`,
`_iCurLeafPoly$`, `_j$` at canonical -5836. Their counts are 2,2,3,4,3 (sum 14); `_k$` at -5828 has
11. A creator-only ranking puts that shared group too late; post-reuse density puts it before `_k$`.
This explains the improved Client subset without establishing the ordinary-byte cutoff or the rest
of its frame. Server additionally reuses parameter homes, mixed-width homes and unlabelled compiler
homes; final reference history does not reconstruct the allocator's earlier identities/packing.

Fresh pressure programs are compiler probes only and never source candidates. Small controls and
boundary probes were registered before compilation. Reverse-use cases were registered as holdouts.

| Mode / program | Ordinary frame | Stable-density approximation, pairs | VC5 sort, pairs | Exact predicted scalar offsets |
|---|---:|---:|---:|---:|
| /O2, 12 values | 32 | 28/28 | 28/28 | 8/8 |
| /O2, 36 values | 128 | 496/496 | 496/496 | 32/32 |
| /O2, 37 values | 132 | 357/528 | 528/528 | 33/33 |
| /O2, 40 values | 144 | 410/630 | 630/630 | 36/36 |
| /O2, 40 reverse-use holdout | 140 | 392/595 | 595/595 | 35/35 |
| /O1, 12 values | 36 | 36/36 | 36/36 | 9/9 |
| /O1, 35 values | 128 | 496/496 | 496/496 | 32/32 |
| /O1, 36 values | 132 | 357/528 | 528/528 | 33/33 |
| /O1, 40 values | 148 | 445/666 | 666/666 | 37/37 |
| /O1, 40 reverse-use holdout | 144 | 410/630 | 630/630 | 36/36 |

Total: 4633/4633 pairs and 291/291 absolute offsets for these **complete compact scalar programs**.
Stable-density numbers were recomputed offline on the same emitted listings; no extra compiler runs.
Evidence: `micros/frame-summary.json`, `micros/stable-vs-vc5-sort.json`, individual `frame.json` files.
No fitted reference bonuses, dummy declarations or source-name searches were used.

A subsequently registered unequal-weight extension keeps every fourth value live for an extra opaque
consume call. The frozen model also predicts `/O2` 630/630 pairs and 36/36 offsets, and `/O1` 666/666
pairs and 37/37 offsets; emitted weights include both 2 and 3. Thus scalar probe totals are 5929/5929
pairs and 364/364 offsets in twelve programs. `micros/weighted-summary.json` and its saved plans retain
the extension's prediction/falsifier. This does not repair the failures on the real game controls.

## Census rows: named explanations

Input: `D:/Prog/blood2_recon/build/census/census.json`, snapshot last written 2026-12-01 17:03:58 local.
The selected ten rows include all engine/driver rows tagged **only** `stack_slot_differs`, plus engine
nearby rows with equal size/instruction count. The other tagged rows have additional size/structural
residues and are not represented as slot-only. ICL renderer rows are outside this VC5 model.
`census-selected.json` retains the full selected input records and oracle/object hashes.

All ten freshly reproduced distances and first differing unmasked byte offsets equal that census.
Native-to-ours names require equal instruction address, size and mnemonic; partial mappings are labelled
coordinate correspondence only. No variable identity is inferred across unmatched instructions.

| Image / row | Before -> after unmasked differing bytes; first byte | Explanation / source lever |
|---|---|---|
| Server FitIntoPushawayPlanes (0x3503, 440 B) | 5 -> 5; +0xf6 | `_pts$` is one array at -124 with 26 references. Only 1 of its 26 direct accesses changes: LEA of the loop cursor is `pts+4` in ours, `pts+8` native. Matching cursor-relative loads compensate (-4/+4 versus -8/-4). The dot-product terms, including non-stack plane components, change order; the array's other accesses retain their homes. Changing declaration order/counts cannot explain this. The genuine lever is earlier expression/header context selecting the dot-product operand keys (existing VC5-X87-01/CTX evidence), not relocating `pts`. |
| Server CalcMotion (0x15373, 1847 B) | 84 -> 84; +0x3a0 | `_slopeVel$` at -48 has 16 refs; `$T35018` at -84 has 4 (3 reads, 1 address). At source lines 119-120, the y/z components of `slopeVel.Dot(v)` exchange order on **both** vectors; earlier accesses to the same homes remain fixed. Other arithmetic islands also reorder. This is a term-order/temporary-lowering residue, not a 16-versus-4 weight sorting error. Genuine operator/statement or TU-key context would change that traversal; no evidenced local-home edit was found. |
| Client Rotate_Update (0x22dc0, 560 B) | 37 -> 37; +0x3 | `_mat$` stays at -64: 27 refs (18 reads, 9 writes). Only 12 read operands exchange adjacent components; the 9 stores retain the matrix layout. Corresponding `pData->m_Q` component operands exchange too, in inlined `MatVMul_3x3` at lines 142-143. Entry time/normal loads also reorder. Source lever: the inline matrix/vector expression context; moving or renaming `mat` would not produce these compensated products. |
| Server ic_GetFileList (0x108d9, 312 B) | 4 -> 4; +0x8a | `findInfo` stays -272 (10 refs: R2/W1/A7), `fullName` stays -528 (A5). The only changed accesses are the two LEAs feeding independent `strlen` calls for `allocSize`; every other use retains its address. Thus **call evaluation order**, not buffer slot exchange. Reversing the source length terms is a genuine bounded candidate, but was inert in both images; details below. Do not tune reference counts to move either buffer. |
| Server IntersectLine (0x1134d, 577 B) | 39 -> 39; +0xa1 | `point1` (-24) and `point2` (-12) each have 16 refs. Three-component dot products at lines 126-127 use reordered components and paired plane-normal components; their initialization/copy addresses stay fixed. Equal aggregate counts do not imply exchanged homes. Source lever: genuine dot-product expansion/earlier key context, not scalar local declaration permutation. The 12800-byte state array is independently outside the scalar model. |
| Client ic_EncodeCompressRotation (0x2a8c0, 848 B) | 19 -> 19; +0xaf | Inlined `_zs$33808` has 4 refs (R3/W1), `_yz$33816` 2 (R1/W1); both overlay canonical +8 with other dead-parameter/inline values. Two paired accesses use a native spill at ESP+0x10 where ours uses ESP+0x68; other `zs` accesses stay fixed. A uniform home move is falsified. Earlier commutative x87 sorting changes residence/spill reuse. Existing read-only key-screen evidence in docs/vc5_codegen_map.md isolates a closing key reversal; restoring genuine earlier context is the lever. An invented extra use to inflate `yz` is not justified. |
| Server OnClientUpdatePacket (0x1ea01, 309 B) | 88 -> 88; +0xaa | Canonical +12 overlays `_pPacket$` (R3), `_nChanged$` (5 refs), and numeric compiler-home accesses (3 refs); +16 overlays `_pClient$` and `_fRate$`. Native keeps the changed-command loop counter in EBX and reloads the packet for calls; ours keeps the packet in EBX and spills the counter into its dead parameter home. This is allocator/lifetime selection, not two spilled locals sorted wrongly. Actual packet-call/inlining and counter live-range structure can change it; counting visible stack references alone cannot prescribe a safe source edit. First divergence already changes ECX versus EBX, before the slot symptom. |
| Client cm_Init (0xf300, 800 B) | 45 -> 45; +0x96 | `_ocs$` at -368 has 7 refs (W5/A2); inlined `_vGravity$37851` at -380 has W3/A1. No paired direct frame access changes address. First island schedules a member zero-store versus argument pushes; canonical ocs/gravity bases persist. Genuine member/constructor statement order is the relevant lever; increasing ocs/gravity counts or relocating them is not. |
| Client si_TiltToPlane (0x54080, 448 B) | 118 -> 118; +0x2 | Native reserves 24 bytes, ours 36. Uniform -12 shifts of the incoming `hObj`/`pNormal` addresses follow the changed frame size, not moved parameters. `_right$` has 15 refs, `_forward$` 2, `___temp_normalizer_____$37511` 3; additional raw negative homes -36/-32/-28 have 4/3/2 refs. The macro cross/normalization/magnitude chain retains extra spills and reuses positive parameter homes. Recovering the actual intermediate live ranges/operator boundaries could eliminate the extra 12 bytes; the listing does **not** establish which source rewrite does so. This row is explicitly frame/temporary debt, not a solved SLOT-SWAP. |
| ima.dll CJukeBox::AddPlayList (0x1af0, 304 B) | 14 -> 14; +0x65 | `_this$` (-16) has 2 refs, EH record (-12) 3, compiler cleanup `$T33269` (+8) 1 in the main body plus 1 in the separate unwind funclet. No paired frame operand changes displacement. Native pushes the constructor zero argument before stores that ours emits first, inside the inlined construction path; code then reconverges. Source lever is the actual CPlayList/CMoArray initialization/store order. EH home relocation or AddPlayList-local count tuning is unsupported. /GX is respected and funclets are not mistaken for main-body instructions. |

Each row has complete instruction differences, named access events and confidence/coverage fields under
`rows/`. A differing **operand** has not been silently renamed to a different variable. Recommendations
above are diagnostic source properties, not untested matching claims.

## .bss controls and verification

`bss_controls.py` uses explicit, source-reviewed identifier/initialization/declaration maps. It obtains
native addresses from fresh `engverify.verify` bindings and requires **every** .bss symbol in the TU to
bind with the same `native_RVA - object_offset` delta. This proves relative layout for these controls;
a collection of individually strict functions alone was not used as that premise.

| TU | Images | Symbols per image | Hash-rule pairs per image | Declaration-order pairs per image | Full layout bound |
|---|---|---:|---:|---:|---|
| de_memory (control) | Client, Server | 7 | 21/21 | 11/21 | yes |
| de_file (control) | Client, Server | 4 | 6/6 | 3/6 | yes |
| dhashtable (holdout) | Client, Server | 3 | 3/3 | 1/3 | yes |
| interface_helpers (holdout) | Client | 6 | 15/15 | 12/15 | yes |
| render (holdout) | Client | 3 | 3/3 | 3/3 | yes; this TU alone is nondiscriminating |
| Packet (zero tail) | Client, Server | 3 | 3/3 | 3/3 | yes; micro probes discriminate zero-tail rule |
| stringmgr (zero tail) | Client, Server | 3 | 3/3 | 3/3 | yes; micro probes discriminate zero-tail rule |

Aggregate: 49 symbol observations, 90/90 predicted pairs, 57/90 by declaration order. Repeated images
are explicitly shown and are not claimed as twelve independent source TUs. Evidence: `bss/summary.json`,
per-TU `.json` reports, `.declarations.json` maps and fresh verification outputs.

Discriminating collision probes use actual identifiers `g_EndSphere` and `g_pRequest`, both bucket 578.
Swapping definitions reverses their order; an earlier extern changes which first declaration wins.
All four cases in each optimization mode also put `zero_a=0`, `zero_b=0` after hashed symbols, in that
definition order. See `micros/bss-summary.json` and the eight saved sources/objects/listings/plans.

`collision.cpp` additionally gives 20/20 positions in the compiler object's hash order (one bucket tie),
but its shipping .bss is **not** one constant translation of the reconstructed object layout. In particular
the native request/info pointers lie after the hashed region. It is not a full-layout positive control;
explicit-zero/source-definition-order differences are a possible future discriminator, not a source claim.
Similarly, the explicit-zero globals of `engine_vars` must not be fitted as uninitialized hash entries.

## Candidate, negatives, gate

Hypothesis F02 and prediction/falsifier were written to `round-filelist.json` before compiling. Candidate
`impl_common.cpp` reverses only the two independent strlen length terms, preserving all other bytes and
line endings. `compiler_kb.py try ic_GetFileList --src ... --peers --frame all` checked **both images**:

| Image | Target before -> after | Strict object peers before -> after | Gained / lost |
|---|---:|---:|---:|
| Server.dll | 4 -> 4 differing bytes | 72 -> 72 | 0 / 0 |
| Client.exe | 0 -> 0 differing bytes | 52 -> 52 | 0 / 0 |

Result: falsified/inert. This agrees with the prior expression-order family's negative evidence, now
measured in the current canonical TU. Do not retry without a new discriminator. The candidate is retained
as a **negative experiment**, not a winner. `filelist-reversed-try.json`, `round-filelist-result.json`.

Search runs: **0 / 3**. Winner: **none**. Search/promotion gate: **not run; no gain qualifies**.
No forced compiler decision, transformed object, original code transplant or placement trick was used.
The only compiler disassembly read was diagnostic evidence about the unmodified installed toolchain.

About 62 compiler invocations: 37 listing builds, 20 micro builds, 1 Fit baseline try and 4 peer/candidate
builds for the dual-image FileList try. Compiler calls were serial. No full image builds were needed.

| Image | Accepted ledger entries before -> after | Work in this lane |
|---|---:|---|
| Client.exe | 2286 -> 2286 | local canonical listings/strict controls; candidate neutral |
| Server.dll | 1678 -> 1678 | local canonical listings/strict controls; candidate neutral |
| ima.dll | 90 -> 90 | canonical /GX listing and residual diagnosis |
| softsnd.dll | 182 -> 182 | not compiled; accepted ledger untouched |
| d3d.ren | 384 -> 384 | not compiled; ICL outside scope |
| soft.ren | 154 -> 154 | not compiled; ICL outside scope |
| d3d.ren@sdk24.2a | 268 -> 268 | not compiled; ICL outside scope |
| soft.ren@sdk24.2a | 139 -> 139 | not compiled; ICL outside scope |

These are unchanged ledger facts, **not an all-eight gate result**. RVAs, sizes, protected statuses,
vtables, bindings and conflicts were not published or weakened. No source gain is claimed.

## Reproduce / handoff

```powershell
python -m unittest discover -s scripts -p test_vc5frame.py -v
python scripts/vc5frame.py listing candidates/c1201-frame/listings/Server.dll/collision/collision.asm FitIntoPushawayPlanes --json candidates/c1201-frame/fit-frame.json
python scripts/vc5frame.py bss candidates/c1201-frame/listings/Client.exe/de_memory/de_memory.obj --declarations candidates/c1201-frame/bss/Client.exe-de_memory.declarations.json
python candidates/c1201-frame/diagnose.py
python candidates/c1201-frame/bss_controls.py
python candidates/c1201-frame/audit.py
```

Tests: 14 passed. They cover aliases/equate scope, zero-reference occupants, local/inline/$T/tv/raw names,
RW/x87/LEA semantics, FPO adjustment grouping, EBP-as-general-register exclusion, CFG loops/indirect-jump
refusal, lifetime sharing/interference, EH funclet separation, unstable density ties, synthetic COFF .bss
and common separation, native named operand mapping and mismatched-listing refusal. Synthetic PE mappings
are closed before return; test temporary files are confined to this worktree's build directory.
The artifact audit also passed: ten reproduced census rows, twelve fully bound .bss image/TUs,
90 .bss pairs, twelve scalar programs with 5929 pairs/364 offsets, eight .bss probes, and all eight
accepted ledgers byte-identical to HEAD (`audit.json`, `accepted-state-check.json`). It is not a gate.

`collect.py` regenerates canonical listing builds serially if their listing does not exist; its per-TU
verification is diagnostic, not state publication. `micros.py` preserves/reuses its existing objects
for offline reanalysis. The coordinator can review/merge only the new script/tests and selected findings;
the ignored candidate tree holds the larger measured artifacts. No external code is required by the tool.

Next discriminator for full frame prediction: capture allocator-time home nodes, their exact reference
stream, fixed homes and interference before tail merging (relevant pinned VC5 routines: weight insertion
0x4367f0, packing 0x43f93b/0x440cbd), then compare that with final-listing lower bounds on the failing
Server control. This is required before generalizing the fitted compact-scalar rule to game frames.
No further declaration, rename, scope or reference-inflation sweep is justified by this report.

Environment note: `context.py next` could not rank this new worktree because ignored `analysis/leverage.json`
is absent. The explicit lane brief determined scope; direct HOT TU queries and a FileList claim succeeded.
