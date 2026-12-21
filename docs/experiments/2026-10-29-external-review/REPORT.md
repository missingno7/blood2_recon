# External projects review and blocker census (2026-10-29)

Sources: missingno7/hercules_recon (main, 2026-10-27; review in `lanes/codex-herc-review.md`), an external web survey
(byte-tactics/Total Annihilation VC5 SP3, isledecomp reccmp/entropy/ReproBit, CMR2Decomp MSVC6, decomp.me, objdiff,
decomp-permuter, Ghidra delinker), and four Codex lanes on Blood II's own non-strict rows. No strict change.

## Blood II backlog, measured (`python -B scripts/agent/census.py`, 951 non-strict rows, 8 images, 8 s, no build)

| Class | Rows | Note |
|---|---:|---|
| binding only (code equal, one target unproven) | 6 / 1,328 B | three soft.ren `.data1`/`cppeh` ownership conflicts |
| ambiguous duplicate copies | ~115 / ~21 KB | header-emitted COMDAT copies whose owner is already strict (d3d.ren 35 rows / 19 KB = 9 functions already strict); not remaining debt |
| missing locator | 72 | 68 also differ in code; 8 engine rows are 1-byte functions verified EXACT at explicit RVAs (`lanes/codex-engunloc.md`) |
| no native copy | ~240 | inlined / not linked; 13 engine and ~52 renderer rows proposed NOT_LINKED with evidence |
| code differs | 264 + 68 | the real remaining work (Client 129 rows / 102 KB, d3d.ren 31 / 59 KB, d3d.ren@sdk 47 / 76 KB) |

Hercules's 466-functions-in-an-hour came from 1,489 instruction-equal rows blocked on identities. Blood II has almost
none of that class: its remaining debt is code differences. Identity/locator sweeps are worth at most ~3 KB here.

## What transfers (ranked)

1. Blocker census as the planning view (adopted: `scripts/agent/census.py`).
2. Proof-integrity audit (Hercules `evidence_integrity_2026_10_27.md`: 14 accepted rows demoted after identity review;
   clean-checkout / both-EOL pin check) - not done yet for Blood II.
3. Per-attempt compiler telemetry to stop low-yield families (Hercules velocity reports).
4. Leaf census of relocation-free functions (Hercules 69/78 leaves exact), only where Blood II still has unwritten leaves.
5. byte-tactics field notes (commutative/SIB order from declaration order; CSE-mergeable duplicate reads swap SIB
   children) as hypotheses against Blood II's c2 tracer; its allocator model is already in vc5.json (via Blupi).
6. CMR2Decomp: MSVC6 orders equal-use stack slots by variable name (Blood II VC5-LOC-05 is the /O1 analogue).

Not adopted: permuters (Hercules 0 strict from its pilot; byte-tactics 3/25; owner decision 2026-10-29: do not use; superseded 2026-12-17/21: the owner asked for the matchkit search of ai_decomp, see tools/mk/mk.py),
entropy/pad builds and ReproBit interventions (synthetic declaration state; diagnostic at most, Blood II's
keywindow/ctxwindows are more precise), placement-based full-image builds (forbidden), decomp.me (no VC5 / ICC 3.0).

## Pending coordinator integration (reviewed manifest edits, then a full build)

- 8 Server locators (1-byte folded functions at 0x25cdb, BaseInit 0x1a356, model_construct `_$E2/_$E3`,
  intersect_line `_$E2`) and 13 engine NOT_LINKED entries: `lanes/codex-engunloc.md`.
- ~52 renderer NOT_LINKED helper-split entries: `lanes/codex-renunloc.md`.
- d3d.ren `MatVMul_H` owner (proxy vs d3d_sky_objects.obj): needs link-order evidence (`lanes/codex-d3dcea.md`).
