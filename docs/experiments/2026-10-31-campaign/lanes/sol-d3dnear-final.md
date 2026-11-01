# sol-d3dnear follow-up 2

**STATUS: partial. No new strict rows or renderer searches.** Both targets remain UNPROVEN. The bounded families tested here did not close Init or InitFrame; canonical source and accepted state remain untouched.

Earlier particle and Blit/LightAdd winners are published by the coordinator (`9324da36`, `4a17f0ee`). The [follow-up 1 report](followup1/REPORT.md) and [initial report](REPORT-initial.md) remain available. This round's complete evidence, falsifiers and all-image facts are in [followup2/REPORT.md](followup2/REPORT.md).

| Target | D3D retail canonical → research | D3D SDK canonical → research | Soft retail canonical → research | Soft SDK canonical → research |
|---|---|---|---|---|
| d3d_Init | 451 → 448 | 462 → 460 | **500 → 27** | **513 → 30** |
| r_InitFrame | 690 → 690 | **1750 → 1707** | 1045 → 1045 | 1426 → 1421 |

These are full-extent masked diagnostics, not strict claims. Soft Init's old stock baseline was485; the all-four audit adds15 missing native alignment bytes, giving500. The new27-byte point covers the full1472-byte native extent. See [extent-score-corrections.json](followup2/extent-score-corrections.json).

The earlier Init D3D point remains **18 / 18**, with soft109 /602. The new condition-local requested pointer avoids that soft SDK regression but loses D3D's zero-result join and retains the selected-pointer retest. Live copies, scope/const, return guards, result/boolean forms, actual inline helper/API boundaries, structured exits and failure-message forms did not combine the two points. No synthetic true predicate or compiler-version branch was introduced.

InitFrame's exact required retail packet order is now explicit: XY, blue/green Round results, grid, corners, sample vector, inverse vector, Y, red Round result, FP-control word. A corrected parser includes asm operand continuation lines; the prefix-sum model predicts **505 /505 fixed packet offsets in51 retained contexts**. See [packet-prefix-audit.json](followup2/packet-prefix-audit.json). Source forms can reorder packets, but none retained the whole native schedule and footprint. The first substantive retail mismatch remains `+0x334`, sample-vector EBP-0x50 versus baseline EBP-0x5c.

All four native extents are audited in [native-extents.json](followup2/native-extents.json). In particular, soft InitFrame candidates remain80 /32 bytes too long. Shorter-body probes were rescored against complete native extents; no tail/padding/verification normalization was used.

| Ungated research handoff | Search result | `safe` |
|---|---|---|
| [common_init-soft-frontier.cpp](followup2/common_init-soft-frontier.cpp) | None: no strict gain | Not evaluated |
| [common_draw-sdk-frontier.cpp](followup2/common_draw-sdk-frontier.cpp) | None: no strict gain | Not evaluated |

The requested search criterion was a **zero-loss strict gain**; none qualified. These files are not publication winners. Every existing local byte-equal manifest peer remained byte-equal (Init11/11/10/10; Frame11/10/10/10 in D3D retail/SDK, soft retail/SDK order), but full-image bindings, structural/linker/vtable/conflict protections were not searched. No promotion or verify-only gate ran.

[EXPERIMENTS.tsv](followup2/EXPERIMENTS.tsv) contains105 forms /420 target-image observations; [full-extent-rescores.json](followup2/full-extent-rescores.json) adds eight baseline observations. [frontier-facts.json](followup2/frontier-facts.json) records hashes, RVAs/sizes, first differences, local peers and exact handoff file identities. All four images were compiled sequentially with their manifest ICL versions/flags; no VC5 allocation rules were applied. compiler_kb try still reports no native RVA for these decorated targets, so the manifest-driven renderer scratch comparison was used.

Source identities and line endings are preserved. All authored work is under this lane. Useful findings and both returned TU records are listed in [handoff-records.json](followup2/handoff-records.json). No accepted claim changed.
