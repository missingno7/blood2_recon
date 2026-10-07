# Reconstruction working contract

Read `docs/GOALS.md`, `README.md`, then `docs/WORKFLOW.md`. Shipping binaries are read-only
verification oracles: never execute them, patch them, copy their code into source, or use placement
tricks. Only EXACT_MATCH / FUNCTION_MATCH_STRICT count. Never weaken engverify.py to gain matches.
No invented asm, volatile, pragmas, declspec or dead code to force bytes. Preserve known provenance;
label invented names/comments and uncertainty. The private repository stores ordinary source;
public export auditing is optional and is not a promotion condition.

## Loop

1. `python scripts/leverage.py --top 40`; prefer TU closure. One worker per function.
2. `python scripts/agent/context.py FUNC --suite engine --body --diff --seed --history`.
3. Copy the owning ordinary source file to candidates/<name>/ (or use a private scratch tree).
   Edit there. A single braced body or a hash-checked JSON TU/private-header patch also works.
4. `python scripts/agent/search.py FUNC candidates/<name>/file.cpp --suite engine --meta round.json`.
   Keep predictions, falsifiers and conclusions in tracked recon/experiments/; bulky artifacts stay
   under ignored build/. Report every image the TU is built into; exploratory deltas are not proof.
5. `python scripts/agent/promote.py FUNC candidates/<name>/file.cpp --suite engine --verify-only`,
   then omit --verify-only. Use --allow-neutral for source maintenance without a strict gain.
   The same gate supports renderer (four images) and drivers (two images); promotion builds all
   eight images to protect shared libraries. The coordinator reviews and commits.

## Protected state

Experiments never hand-edit recon/engine, recon/renderer, recon/drivers, recon/libs, manifests,
or recon/strict_ledger.json. Publish through scripts/agent/promote.py only. Gate/build/verification
changes need a reviewed technical reason. Do not edit assets/, another worker's scratch directory,
or constitution rules without an explicit brief. Never delete a journal: after interruption run
`python scripts/agent/promote.py --recover`. Workers do not commit, push, reset, stash or rewrite history.

Report baseline -> candidate per image, verifier status, first difference of non-strict candidates,
hypothesis families and falsified predictions, winner path, gate result/refusal, and TU-context residue
diagnoses. Strict facts, RVAs, sizes, NOT_LINKED/IGNORED, verified vtables and conflict checks stay protected.
