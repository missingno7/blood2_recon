# Reconstruction working contract

Read `docs/GOALS.md`, `README.md`, then `docs/WORKFLOW.md`. Shipping binaries are read-only
oracles: never patch, transplant code, or use placement tricks. Running the unmodified original game in
an isolated test environment (compatibility wrapper allowed, e.g. dgVoodoo2) for behavioural comparison
and trace collection is permitted; its code never enters reconstructed builds and never replaces or weakens
strict matching (docs/seed_pass/renderer.md, addendum). Only EXACT_MATCH and
FUNCTION_MATCH_STRICT count. Never weaken verification. No invented asm, volatile, pragmas,
declspec or dead code. Preserve provenance; label invented names/comments and uncertainty.

1. Get a coherent task: `python scripts/agent/context.py next`. Choose the largest region whose
   compile/oracle feedback remains interpretable. One lead owns a TU/cluster; sub-agents use
   private scratch for bounded questions inside that source context. No fixed size or hierarchy.
2. Get HOT context: `python scripts/agent/context.py --tu NAME` (or `--cluster ID` / FUNC).
   Claim and resume with `context.py claim|resume --tu NAME`. Request `--more`, `--diff`,
   `--asm`, `--seed`, `--callers` progressively. LOG and phase docs are frozen COLD history;
   follow relevant pinned references only. Function mode is for last-mile discriminators.
3. Copy ordinary sources into your private `candidates/<lane>/` or scratch tree. Iterate with
   `search.py --tu NAME CANDIDATE --meta round.json`, or FUNC for a bounded experiment.
   State a hypothesis, prediction and falsifier. A falsified family needs new evidence/discriminator.
4. Search emits an immutable result/handoff under `recon/results/`; never append shared logs,
   edit status counters, or merge accepted-state rows. Record useful insight with
   `context.py record --meta insight.json`. Exploratory gains are never accepted proof.
5. Return the result and winner to the integrator. `promote.py --tu NAME WINNER` (or FUNC /
   `--cluster ID --patch`) alone runs the three clean all-eight builds and journaled publication.
   Do not run verify-only immediately before promotion. Use --allow-neutral for maintenance.

Workers never hand-edit canonical recon source, manifests, provenance, or `recon/state/*.tsv`.
Full builds / the promotion gate alone regenerate accepted rows without weakening parent claims.
Only the designated integrator publishes; the coordinator reviews and commits. Never commit,
push, reset, stash or rewrite history. Never delete a journal: use `promote.py --recover`.
Do not touch assets, other workers' scratch, or constitution rules without an explicit brief.
Coordinator-only `context.py gc --apply` deletes only archive-proven disposable artifacts.

Models (recon/routing.json): three tiers, each with a Codex worker (`cx`, codex-workers skill) and a
native Claude agent as peers: mechanical = gpt-6-luna xhigh / Haiku 5.5 (default); medium =
Sonnet 5.5 (lead) / gpt-6.1-terra high (cheaper, well-scoped tasks); hard shared blockers = Opus 5.5
(lead, critical path) / gpt-6.1-sol high (slower; parallel hard questions), which hand
repetitive application back down. Split independent tasks between peers, never the same question
twice. Fable and Astra are not used (cost). The main Claude session coordinates, briefs, reviews against
the oracle, integrates and publishes. Workers write only private scratch or their own worktree
(-C). The oracle reviews results; never ask a stronger model to re-review an exact match.

Time-box execution around 100 minutes with verified increments and a resumable region handoff;
runtime cutoffs do not cap semantic scope. Report every image, before/after strict facts, first
non-strict differences, tested families/falsifiers, winner, gate result/refusal and TU diagnoses.
RVAs/sizes, NOT_LINKED/IGNORED, verified vtables, relocation/linker checks and conflicts stay protected.
