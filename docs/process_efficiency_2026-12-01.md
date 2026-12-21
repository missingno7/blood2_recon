# Process efficiency check (2026-12-01)

Coordinator pass (Claude Opus 5.5, workflow-sanity) on the owner's request: look for wasteful or inefficient
steps in how the work is done, not for costs. Strict gates are unchanged; every change below is an exact or
read-only one. Timings are on this machine (drive D: 98% full; during the pass about ten hercules_recon
integration lanes shared the CPU and disk, so absolute numbers are inflated; comparisons were run back to back).

## 1. Fixed: every agent query walked all of recon/ (exact change)

Each `context.py` query and each `search.py` run calls `index()`, which computes `build_inputs()` ->
`canonical_inputs()`. That function did `sorted(rglob('*'))` over the whole of `recon/` (55,082 files: 51,329
receipt facts in `knowledge/`, 2,500 results, 826 experiments) only to keep 394 files: the source suites
(`engine/`, `renderer/`, `drivers/`, `libs/`), `recon/state/*` and `recon/provenance.json`.

`scripts/agent/agentlib.py` now walks exactly those trees. Measured in one process against the old filter:
identical 394-entry input map (same keys, same hashes); `canonical_inputs()` 4.0 s -> 0.93 s.
`search.py` calls it two to four times per run (baseline, guard, re-check), `promote.py`/`lifecycle.py` twice.

Only difference in behaviour: a stray `provenance.json` placed under `results/`, `experiments/` or `knowledge/`
no longer changes the canonical identity (none exists today; it would have been an accidental input).

## 2. Remaining fixed cost per query (measured, not changed)

`context.py blockers`/`next` take ~10-14 s even when they fail on a name lookup:

| Part | Cost | Why |
|---|---:|---|
| receipt catalog freshness (`receipt_index.scan`) | 2-6 s | one `stat` per catalogued file (53,561); per-stat ~40-80 us on this volume |
| derived cache load (`build/agent/knowledge-index.json`) | 2.3-3.2 s | the cache is **285 MB**; `_regions` alone is 135 MB |
| `installed_inputs()` | 0.5-3 s | SDK headers and CRT libs are re-hashed in every process (the stat memo is in-process only) |

Tried and reverted: parallel `stat` (16 threads) was slower (2.88 s vs 2.04 s serial) - the file-system
filter serializes it.

Proposal (needs a small design change, not applied):
* `_regions` keeps the complete region-search receipts only so `search.py` can reuse an identical region's
  `observations` instead of rebuilding. Store the receipt path plus the fields `region_frontier` and the reuse
  test read; read `observations` from the receipt when a reuse actually happens. Measured: cache 284 -> 168 MB,
  load 3.2 -> 2.1 s per query, and every append no longer rewrites 285 MB.
* Persist the stat-keyed hash memo for installed headers/libs (same witness `image_identity` already uses for
  oracle images) for query paths only; promotion keeps full hashing.

## 3. Process findings

1. **Accepted work left uncommitted for 16+ days.** Promotions from 2026-11-14 (`recon/state/d3d.ren.tsv`,
   `d3d.ren@sdk24.2a.tsv`, four d3d sources, `recon/manifests/renderer.json`, `approved_directives.tsv`) and tool
   fixes from 2026-11-14/16 (`promote.py`, `scratch.py`, `context.py`, `compiler_kb.py`, `vc5phase.py`) are not
   committed; 12,817 untracked receipts/patches/bodies sit beside them. Risk: one bad checkout loses published
   strict rows; every later lane starts from an unrecorded baseline. Fix: the coordinator reviews and commits
   after each promotion batch (AGENTS.md already says so). **Resolved 2026-12-01** with the owner's go-ahead:
   reviewed against the promotion receipts and committed as 06578d974.
2. **Index cache growth is unbounded.** The 285 MB cache is rewritten whenever a new receipt arrives (json dump
   ~1.9 s plus the write). It grows with every region search. Section 2 proposal caps most of it.
3. **Stale worktrees.** Five prunable worktrees (`blood2_recon_wt_chain`, `_chain04`, `_col`, `_comb`, `_merge`;
   directories already gone), three detached Codex worktrees under `~/.codex/worktrees`, and a full repo copy in
   `.claude/worktrees/agent-a8ecc98e295ccca87` (a Claude subagent worktree from before the Codex-only rule). The
   copy makes broad greps from the repo root crawl a second receipt tree. `git worktree prune` is safe for the
   five missing ones; the others need the owner's or their lane's release.
4. **Disk.** D: has 103 GB free of 3.7 TB (98%); `build/` alone is >= 9.2 GB. Per the scratch-cleanup rule,
   clean idle own scratch before the next promotion batch (shared caches stay).
5. **`test_agent_tools.py` takes > 35 min** because it runs real ICL/VC5 compiles. Fine as a gate, wasteful as a
   quick check after a tool edit: split a fast unit tier (mocked builds) from the compile tier. Run on
   2026-12-01: 55 tests, 2,515 s, 1 error - `test_region_local_discriminator_skips_known_strict_loss` read
   `bindmgr.cpp` with `read_text()` (CRLF -> LF), so the Nov 1 line-ending churn guard refused its candidate;
   fixed to read bytes (passes, 9 s). The error predated the walk fix.
6. **`census.py` reports 14/15 validation checks** (one failing) - look at which before the next campaign.
7. **Shared machine.** hercules_recon lanes (about ten integration processes plus an 8-job consistency check) ran
   at the same time as this pass. Whole-image builds and promotions here should not overlap another project's
   compile-heavy batch; check the process list first (gate-process-check rule).

## 4. Not wasteful (checked)

* Promotion runs the three clean all-eight builds once per accepted winner - required, unchanged.
* `context.py status` is 0.3 s (no index); the progressive `--more/--diff/--asm` design is right, the fixed index
  cost underneath it was the waste.
