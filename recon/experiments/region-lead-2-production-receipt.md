region-lead-2 production receipt ? 2026-10-07

Published ordinary source in five units: input.cpp, motion.cpp (new), de_memory.cpp, tcpdriver.cpp, and the source-safe de_objects.cpp checkpoint (new). Main remains uncommitted. No tooling, verifier, shared ABI header, asset, renderer worktree, or history changes. Shipping images were only statically read.

All eight strict-ledger images, functions / ledger bytes (ledger sizes include compiler padding and already-written helper copies):

| Image | Before | After | Gain |
|---|---:|---:|---:|
| Client.exe | 1726 / 249562 | 1759 / 254474 | +33 / +4912 |
| Server.dll | 1410 / 153618 | 1421 / 154286 | +11 / +668 |
| d3d.ren | 183 / 39264 | 183 / 39264 | +0 / +0 |
| d3d.ren@sdk24.2a | 158 / 35760 | 158 / 35760 | +0 / +0 |
| soft.ren | 132 / 16176 | 132 / 16176 | +0 / +0 |
| soft.ren@sdk24.2a | 114 / 14000 | 114 / 14000 | +0 / +0 |
| ima.dll | 90 / 7055 | 90 / 7055 | +0 / +0 |
| softsnd.dll | 182 / 21462 | 182 / 21462 | +0 / +0 |

Five passed promotion gates each ran three clean all-eight builds: input `20261007T204828338222Z-worker-da7b9a685f5d`, neutral motion `20261007T210118659336Z-worker-4c2ab090fa1a`, memory `20261007T211137895151Z-worker-150ba73d56d7`, TCP `20261007T212220500987Z-worker-da1167327517`, world checkpoint `20261007T214005534098Z-worker-69b9f4c4db7e` (all under recon/results/, .json). The surface gate refused before publication after two clean all-eight builds. Full world source was rejected by exploratory whole-module parent-protection feedback; a full-world promotion was not attempted. Total gate attempts 6, passed 5, refused 1; total clean all-eight gate builds 17.

Regression check: every baseline accepted row remains exactly present with identical object/symbol/RVA/size/status/TU. Missing 0; changed 0. Gate protections retained all original NOT_LINKED/IGNORED facts, vtables, relocation bijections, linker checks, SDK dual oracles and strict parents. No pending journal.

Previously unwritten native source coverage, excluding already-written header-helper copies and old ActionDef bodies:

| Source unit | Client total / strict / written-unproven bytes | Server total / strict / written-unproven bytes |
|---|---:|---:|
| input.cpp | 9638 / 3844 / 5794 | 0 / 0 / 0 |
| motion.cpp | 2921 / 0 / 2921 | 1847 / 0 / 1847 |
| de_memory.cpp getters | 12 / 12 / 0 | 0 / 0 / 0 |
| tcpdriver.cpp socket cluster | 688 / 526 / 162 | 609 / 476 / 133 |
| de_objects.cpp checkpoint | 997 / 269 / 728 | 832 / 192 / 640 |
| Published total | **14256 / 4651 / 9605** | **3288 / 668 / 2620** |

The conservative new-body measurement also excludes the58B released CVector Cross header body newly associated with the Server motion TU (linked TU coverage1905B; newly-written CalcMotion1847B). It is not a new ordinary function body.

The world written-unproven total includes the real recovered recursive leaf body (Client399 / Server344), compiled and compared in the complete private searches, but not emitted in the checkpoint because its AddPolyGrid caller remains private. Do not claim it strict, linked, or NOT_LINKED in the checkpoint. Server initializer wrapper extents18B each are represented as separate5B jump/13B initializer entries; coverage counts the original extent once. Earlier commentary overestimated each whole leaf cluster by100B; corrected original native totals are Client1664 / Server1114.

Additional complete ordinary-source candidates remain private: surface37 functions9052 Client native bytes (exploratory780 strict candidate /8272 unproven; published0) and the world AddPolyGrid667 + transform1206 =1873 Client bytes, Server282+424=706 bytes. Total private unpublished Client10925B / Server706B. Thus compiled/recovered Client source including blocked private bodies covers25181B; only14256B is published. The private model-command candidate is uncompiled and excluded from all coverage/gain totals.

First successful region compiles (exploratory results, not accepted proof):

| Region | First successful compile | Parent protection |
|---|---|---|
| Input full region | Client13 new strict,18 retained | 0 losses |
| Surface full region | Client8 new strict,15 retained | 2 strict losses; private |
| Motion full unit | Native0 strict; duplicate header copies3 Client/1 Server | 3 protected peer losses in first family; later safe neutral checkpoint |
| Memory getters | Client2 new strict,11 retained; Server7 retained | 0 losses |
| TCP socket cluster | 3 new strict each image;13 Client/15 Server retained | 0 losses |
| Leaf preliminary unit | 4 strict each image (includes old helper copies) | Server quaternion literal-owner loss |
| Full LT1 de_objects | 7 strict each image (includes old helper copies) | Same quaternion parent loss; private |
| World safe checkpoint | Client7 / Server8 new strict | 0 losses; gate passed |

Compile cycles: 23 root region searches (16 compiled,7 compile failures), one worker TCP region search, and10 worker local color trials =34 exploratory trials. One cached HOT receive-helper diff diagnostic was separate from candidate trials. Failures were actual compiler/include/dependency errors, reported in immutable receipts. Runtime start about20:11 UTC; final receipt creation 21:41:48 UTC (about90 minutes; under~100-minute box).

Residuals and tested families are recorded per function, with first differences, in the handoffs below. Main diagnoses: input event/rate/track control flow and whole-TU declaration context; motion CalcMotion inlining/source-form and Server Cross x87 order; TCP receive internal duplication (2 unmasked bytes each, first Client45 / Server48); world linking/float order and protected void AddNode return contract. These complete bodies count as written-unproven, not strict.

Closed failures: expanded surface TU schedules CreateColor g,r,b instead of baseline r,g,b (80B,12 unmasked bytes,first3). Signed/unsigned locals, OR permutations, shift/recurrence and seed conditional packing did not preserve it; no repeat without original declaration/include evidence. World MatVMul_InPlace_H has byte-equal code but a new TU-local1.0 constant binding atServer42334 conflicts with the already-strict geomroutines quaternion helper. Combining the best-supported LT1 original ownership did not resolve it. No ignore was added to conceal that helper conflict; the two affected bodies remain private. Fresh generic ctor/bank copies alone were ignored because their original strict keepers remain protected.

Original LT1 de_objects.cpp ownership is a working hypothesis: contiguous Shogo family, existing protected header marker attribution and low-confidence Dreamcast __FILE__ evidence lean toward one TU. No surviving original PDB/line record proves it. The later AVP2 de_nodes/de_objects split is not an LT1 boundary and was not used as a placement trick.

Files changed: recon/engine/units/input_win/input.cpp; recon/engine/units/engine_avp2/motion.cpp (new); recon/engine/units/engine_avp2/de_memory.cpp; recon/engine/DE/NewNet/tcpdriver.cpp; recon/engine/units/engine_avp2/de_objects.cpp (new); recon/engine/manifest.json; recon/provenance.json; gate-generated Client.exe.tsv and Server.dll.tsv; immutable experiment patches/results/facts plus this receipt and per-unit handoffs. Shared headers and all verification scripts unchanged.

Resumable handoffs: [input](region-lead-2-input-handoff.json), [motion](region-lead-2-motion-handoff.json), [memory](region-lead-2-memory-handoff.json), [TCP](region-lead-2-tcp-handoff.json), [world](region-lead-2-world-handoff.json), [surface](region-lead-2-surface-handoff.json). Each names the winner, source hash, search/gate receipts, native extents, falsifiers and residue groups. The world full source is immutable at patches/177df41c78433410e8b1fd349e394513e7c9c23f3b9575ab778b6d34ff7d5574.json; the surface full source at patches/7da181db4c6ca2d47fa603fa69ebcd260d4d5a9a9b82fe05119362fd6df73a47.json.

Next: coordinator reviews/commits the five verified increments. Resolve original math literal/COMDAT keeper ownership before rebasing the two missing world bodies into the current TU; merge only their RVA maps, preserving current sentinel mappings and flags. Surface needs new original declaration/include evidence. Other source-absent TCP lifecycle/connection code requires TCPConn/protocol layout recovery. Preserve the uncompiled model-command candidate for a later whole-model context pass. S_Net and already-written MoveObject residues were not worked.
