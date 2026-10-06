Working contract for agents (Codex/GPT, Claude subagents) on the Blood II: The Chosen 2.1 matching
reconstruction. Read README.md and docs/GOALS.md first; docs/agent_workflow.md explains the tools.

Many cheap agents, one strict gate: any number of agents may experiment on individual engine
functions in parallel, in private scratch copies; canonical source changes only through
`scripts/agent/promote.py`, one promotion at a time.

## Rules
- The Blood II 2.1 binaries (assets/b2.1) are the authority and are verifier-only: never executed,
  never copied into source, no binary patches, no raw-code fallbacks, no placement tricks.
- Never edit canonical `recon/engine/`, `recon/seeded/`, `recon/engine/manifest.json` or
  `analysis/engine_recon_status.json` to experiment. Scratch search materializes a private copy of the
  whole tree (TU context matters to VC5: the whole TU and its headers are compiled, never a fragment).
- No invented `__asm`, `volatile`, `#pragma`, `__declspec` or dead code merely to force bytes. Bodies
  may not contain preprocessor lines; patches may not introduce those tokens.
- Seed text (Jupiter, AVP2-Reconstructed, NOLF, Shogo, ...) is never stored verbatim: seeded TUs are
  stored as copy-range `edits.json`; promote.py re-derives them and runs scripts/seedtext_audit.py.
  Candidate files and experiment history are git-ignored (`candidates/`, `experiments/`) because they
  may hold seed-derived text; never commit them, never paste seed source into docs or commit messages.
- Strict stays strict (docs/GOALS.md section 6): only EXACT_MATCH / FUNCTION_MATCH_STRICT from
  scripts/engverify.py count. deltaclass classes, masked equality, "differing bytes 0 in one module"
  are guidance, never a status. Do not weaken engverify/build_engine; gate changes need review.
- Every reconstructed file keeps its provenance header (RECONSTRUCTED SOURCE -- NOT original Monolith
  source; original file; seed and its licence status; names' evidence; how verified). Names/comments
  we invent are labelled as ours (e.g. `// OURS:`); uncertainty is stated, not hidden.
- A function compiled into both Server.dll (/O1) and Client.exe (/O2, DE_CLIENT_COMPILE) is judged in
  both: a candidate may not weaken either module; report both.
- Never hand-edit canonical state to "fix" a refusal. If a promotion is interrupted, run
  `python scripts/agent/promote.py --recover`; never delete build/agent/promotion.json by hand.

## What agents must not touch
`scripts/build_engine.py`, `scripts/engverify.py`, `scripts/materialize_seeded.py`,
`scripts/seedtext_audit.py`, `scripts/agent/*` (the gate), `recon/**` and `analysis/*.json` (except
through promote.py), `assets/**`, `build/seeded/**` (another agent's work-in-progress may live there),
`docs/GOALS.md`. Work only in `candidates/<your-name>/` and in your scratch output.

## Normal loop
1. Pick work: `python scripts/leverage.py --top 40` (docs/leverage.md) ranks clusters by route
   (SEED_NEAR > SEED_NEAR_UNCONFIRMED > SEED_RELATED > BINARY_GUIDED > NAMED); residue lists are the
   non-strict rows of a context packet's TU (`tu_counts`) and recon/engine/LOG.md. Prefer finishing a
   TU over isolated functions (TU context is shared). Coordinate: one agent per function at a time
   (search holds a per-function lock; a held lock means someone else is on it).
2. `python scripts/agent/context.py FUNC [--module Client.exe] --body --diff --seed --callers --history`
   FUNC: decorated symbol, `obj!symbol`, `Module:0xRVA` or a unique name (e.g. `CPacket::Init`).
   The packet gives the fresh strict status per module (scratch build of the canonical tree), the first
   difference, the owning TU and its flags, atlas/Shogo names, the leverage route, the best seed
   function per seed sweep (`--seed`: deltaclass diff against it) and earlier experiments.
3. Write candidates in `candidates/<you>/`: a file with ONE braced body (`{ ... }`, no signature), or a
   compact JSON TU patch for structural hypotheses (declaration order, includes, statics, a private
   header):
   `{"tu": "managers:S_Net.cpp", "edits": [{"file": "build/seeded/managers/S_Net.cpp",
     "base_sha256": "<context --body file_sha256 / private_files>", "old": "...", "new": "..."}]}`
   Only the TU text and headers included by no other TU may be edited.
   Start from the canonical body (`context.py --body`) and change only what the hypothesis needs: in
   seeded files every reformatted line turns a copy range into our own text (licence hygiene and
   provenance get worse for no codegen gain). If the canonical body is already right and only the
   location is unproven (CONTENT_EQUIVALENT_AMBIGUOUS), promote the canonical body text with `--rva`.
4. `python scripts/agent/search.py FUNC candidates/<you>/a.cpp candidates/<you>/b.cpp --meta round.json`
   (`--patch` for JSON patches; `--rva Client.exe=0x...` to try an expected RVA). One call = one
   reasoning round with as many variants as useful; `--meta` records round/parent/family/description/
   prediction/falsifier, `--insight "..."` records new knowledge when outputs repeat. Read per module:
   status, differing bytes, first difference, islands, deltaclass class, peer gains/losses; the round
   summary lists Pareto variants and a stagnation count. There is no compile quota; about ten stagnant
   rounds suggest a new hypothesis family or meta-analysis, not a stop.
5. Report the winner (or promote it if you are the designated integrator):
   `python scripts/agent/promote.py FUNC candidates/<you>/win.cpp [--patch] [--rva M=0x..] --verify-only`
   then without `--verify-only`. promote.py refuses unless the target becomes strict in a module where
   it was not, nothing strict regresses in either module, the build reproduces from the stored form,
   and the seed-text audit passes. It publishes source/edits.json, the manifest (only with `--rva`)
   and the status file atomically. It does not commit; commits are the coordinator's.

## Reporting
Report per function: FUNC, TU, per module baseline -> candidate status, differing bytes / first
difference of the best non-strict variant, the hypothesis families tried (rounds, falsified
predictions), the winner path and the `promote.py --verify-only` result (or its refusal reason
verbatim). Say explicitly when a residue looks like TU context (operand order / registers / scheduling
that no body change reaches) rather than source. Never claim a match the verifier did not report.
