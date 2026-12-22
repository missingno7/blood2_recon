# Reconstruction working contract

Workers read `docs/QUICKSTART.md` and open `docs/WORKFLOW.md` sections only as linked; the coordinator
and integrator read `docs/GOALS.md`, `README.md`, then `docs/WORKFLOW.md`. Shipping binaries are read-only
oracles: never patch, transplant code, or use placement tricks. Running the unmodified original game in
an isolated test environment (compatibility wrapper allowed, e.g. dgVoodoo2) for behavioural comparison
and trace collection is permitted; its code never enters reconstructed builds and never replaces or weakens
strict matching (docs/seed_pass/renderer.md, addendum). Only EXACT_MATCH and
FUNCTION_MATCH_STRICT count. Never weaken verification. Original binaries are the only immutable
evidence. Manifests, locators, extents, identities, classifications, verifier code and accepted claims
are interpretations: correct a demonstrated error with `promote.py --correction` (docs/CORRECTIONS.md),
never preserve it. Every consequential source choice needs a witness independent of the score it
changes (corresponding source, debug/Mac/Linux bodies, ancestry or native effect). A construct whose
only justification is its effect on compiler state (counter, budget, allocation, placement) stays
diagnostic. Authentic asm, volatile, pragma, declspec and pack are allowed with a recorded witness
(docs/WORKFLOW.md evidence register). Preserve provenance; label invented names/comments and uncertainty.

1. Get a coherent task: `python scripts/agent/context.py next`. Choose the largest region whose
   compile/oracle feedback remains interpretable. One lead owns a TU/cluster; sub-agents use
   private scratch for bounded questions inside that source context. No fixed size or hierarchy.
2. Get HOT context: `python scripts/agent/context.py --tu NAME` (or `--cluster ID` / FUNC).
   Claim and resume with `context.py claim|resume --tu NAME`. Request `--more`, `--diff`,
   `--asm`, `--seed`, `--callers` progressively. LOG and phase docs are frozen COLD history;
   follow relevant pinned references only. Function mode is for last-mile discriminators.
3. Copy ordinary sources from `src/` into your private `candidates/<lane>/` or scratch tree. Iterate with
   `search.py --tu NAME CANDIDATE --meta round.json`, or FUNC for a bounded experiment.
   State a hypothesis, prediction and falsifier. A falsified family needs new evidence/discriminator.
4. Search emits an immutable result/handoff under `recon/results/`; never append shared logs,
   edit status counters, or merge accepted-state rows. Record useful insight with
   `context.py record --meta insight.json`. Exploratory gains are never accepted proof.
5. Return the result and winner to the integrator. `promote.py --tu NAME WINNER` (or FUNC /
   `--cluster ID --patch`) alone runs the three clean all-eight builds and journaled publication.
   Do not run verify-only immediately before promotion. Use --allow-neutral for maintenance.

Workers never hand-edit canonical source in `src/`, manifests in `recon/manifests/`, provenance, or `recon/state/*.tsv`.
Full builds / the promotion gate alone regenerate accepted rows without weakening parent claims.
Only the designated integrator publishes; the coordinator reviews and commits. The integrator
decides promote, reject and correct under these rules; the owner decides policy, scope, disclosure
and spending. Never commit,
push, reset, stash or rewrite history. Never delete a journal: use `promote.py --recover`.
Do not touch assets, other workers' scratch, or constitution rules without an explicit brief.
Coordinator-only `context.py gc --apply` deletes only archive-proven disposable artifacts.

Models (recon/routing.json v11): Codex workers (`cx`, codex-workers skill; owner 2026-12-21):
gpt-6-luna high (xhigh/max when needed, never lower) does mechanical work; gpt-6.2-sol medium
(low..high by difficulty) leads medium work; gpt-6.2-sol high (xhigh for long mechanism work, max
exceptionally) takes hard and structural work and hands repetitive application back to Luna;
gpt-6.3-astra high takes the hardest work (parked families, shared context blockers). gpt-6.1-sol is
the fallback at the same levels as 6.2. Claude Sonnet 5.6 subagents may take regions of the source
restoration campaign (owner 2026-12-22); no other Claude subagents, no Terra; Fable is not used (cost). Split independent tasks between workers, never the same
question twice. The main Claude session coordinates, briefs, reviews against the oracle, integrates
and publishes. Workers write only private scratch or their own worktree
(-C). The oracle reviews results; never ask a stronger model to re-review an exact match.

Time-box execution around 100 minutes with verified increments and a resumable region handoff;
runtime cutoffs do not cap semantic scope. Report every image, before/after strict facts, first
non-strict differences, tested families/falsifiers, winner, gate result/refusal and TU diagnoses.
RVAs/sizes, NOT_LINKED/IGNORED, verified vtables, relocation/linker checks and conflicts stay protected.
