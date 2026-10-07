# Region-lead-3 receipt and coordinator handoff

UTC 2026-10-07T21:56:01+00:00 to 2026-10-07T23:22:03.089504+00:00; 86.03 minutes. Production gains passed the unchanged three-clean-all-eight promotion gates. No commits.

| Image | Strict functions before -> after | Strict emitted COFF bytes before -> after |
|---|---:|---:|
| Server.dll | 1421 -> 1426 | 154286 -> 154574 |
| Client.exe | 1759 -> 1799 | 254474 -> 257850 |
| d3d.ren | 185 -> 185 | 39360 -> 39360 |
| soft.ren | 132 -> 132 | 16176 -> 16176 |
| d3d.ren@sdk24.2a | 159 -> 159 | 35776 -> 35776 |
| soft.ren@sdk24.2a | 114 -> 114 | 14000 -> 14000 |
| softsnd.dll | 182 -> 182 | 21462 -> 21462 |
| ima.dll | 90 -> 90 | 7055 -> 7055 |

Image regression check: 0 lost strict rows. Every passed gate also protected negative facts, vtables, relocation/linker checks, conflicts and reproducibility.

Native new-source coverage (strict verification-row sizes above are a different measure):

| Unit | Image | Previously unwritten native bytes | Strict native bytes | Written unproven native bytes |
|---|---|---:|---:|---:|
| DTX | Client.exe | 1303 | 146 | 1157 |
| SoundInstance | Client.exe | 7275 | 1314 | 5961 |
| SoundBuffer | Client.exe | 3691 | 553 | 3138 |
| MemoryWatch | Client.exe | 425 | 425 | 0 |
| Prediction | Client.exe | 1693 | 43 | 1650 |
| AnimationTracker | Client.exe | 1062 | 249 | 813 |
| AnimationTracker | Server.dll | 876 | 217 | 659 |
| ModelCommands | Client.exe | 692 | 419 | 273 |
| ModelCommands | Server.dll | 517 | 71 | 446 |

Only located native functions count. The SoundInstance strict 20-byte bank initializer counts; 40 bytes of unlocated/ambiguous generated shims are excluded. Private unsafe candidates add no accepted source bytes.

28 immutable region-search receipts plus one baseline InputsChanged abort/retry; 7 passed gates and one preliminary SoundInstance syntax refusal. Agent bounded static audits/fragments and exploratory local canonical compiles are additional work, not promotion proof. Full search families, falsifiers, first differences, per-image native mappings, first successful compile counts, winner hashes, and gate references are in [receipt.json](receipt.json).

Changed ordinary source:

- recon/engine/DE/Shared/dtxmgr.cpp
- recon/engine/units/engine_avp2/SoundInstance.cpp
- recon/engine/units/engine_avp2/SoundBuffer.cpp
- recon/engine/units/engine_avp2/memorywatch.cpp
- recon/engine/units/engine_avp2/predict.cpp
- recon/engine/DE/Shared/animtracker.cpp
- recon/engine/DE/Shared/model_construct.cpp

Also changed integrator registration/provenance, gate-generated state rows, immutable result/patch/fact artifacts and this new experiment directory. Renderer worktree, shared headers, tooling, assets and history were untouched.

Unpublished, resumable closures: ClientDE surface8996B (+10localstrict but CreateColor loses12 bytes atoffset3) and TCP6952BClient/5269BServer (19/22 firstpass localgains but protectedsockaddrhelperlosesbothimages). Their handoff receipts and immutable whole-TU patches retain full source. No gate was invoked for either unsafe candidate. Surface families tested: sequential RGB, native ordinary definition order, signed accumulator, static linkage and released macro; none preserved the parent. TCP whole-unit firstpass plus one evidenced source-order trial failed parent protection. No arbitrary padding or syntax tricks tried.

Published codegen residues: DTX Alloc/Create; sound stream/load/spatial position and callbacks; base/streaming wave-load/parser routines; prediction movement/rotation/update. The complete native algorithms remain ordinary canonical source; first differences and heuristic residual grouping are recorded, without strict claims. New tracker/model residues are likewise in receipt.json.

Ownership corrections: six MoveObject gaps already have complete canonical bodies; five Server strict. Input region has an existing72KBunit. de_objects complete private transform candidate was already blocked by protected math binding. These received no new-source credit or residue matching effort.

Next fresh large region: [model loader handoff](model-load-handoff.md) describes the 8154B connected unresolved v6 closure, native sections, ancestry limits, exact helper sizes and required unified Model/geometry/node/keyframe views. Its two command dependencies were recovered in this run; use current canonical source when re-entering.

Coordinator: review/promote no further unsafe candidates, verify receipts and commit if satisfactory. Continue source completeness from fresh supported gaps; resolve original global/COMDAT/literal ownership before revisiting Surface/TCP. Keep parent ledger/oracles unchanged.

Two renderer anonymous emitted labels changed spelling between clean compiles. Each retains the same object, native RVA, size, EXACT_MATCH raw equality and all verified relocation bindings; these are emission-label changes, not native strict losses. The before/after rows and bindings are recorded under images.emitted_label_changes. No renderer source was changed.

First successful region compiles, located native strict functions and bytes:

| Unit | Image | Functions | Native bytes |
|---|---|---:|---:|
| DTX | Client.exe | 1 | 146 |
| SoundInstance | Client.exe | 18 | 1314 |
| SoundBuffer | Client.exe | 11 | 553 |
| MemoryWatch | Client.exe | 3 | 425 |
| Prediction | Client.exe | 1 | 43 |
| AnimationTracker | Client.exe | 4 | 249 |
| AnimationTracker | Server.dll | 4 | 217 |
| ModelCommands | Client.exe | 2 | 419 |
| ModelCommands | Server.dll | 1 | 71 |

Final verification: the current accepted strict ledger agrees with all eight emitted status images, with zero failures. 8 gates passed (24 clean all-eight builds); 28 region-search receipts, candidate outcomes {'local_build_error': 6, 'successful_candidate_compile': 22}, plus one InputsChanged baseline abort. Final wall time 86.09 minutes.

Tracker interface maintenance: REFUSED before gate: protected Server generated initializer raw-byte losses; all four canonical callers unchanged. Gate reference: Not invoked. This aligns four ignored return declarations with the native byte boolean; it receives no new-source coverage credit.

Maintenance files:



Model source line endings: LF restored through a neutral all-eight gate, preserving the original bodies. Final winner candidates/region-lead-3/model-command-lf.cpp; gate D:\Prog\blood2_recon\recon\results\20261007T232106932813Z-worker-86af5d8782b7.json. This additional gate contributes zero strict/source coverage gain.
