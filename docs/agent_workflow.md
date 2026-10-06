# Agent workflow: many cheap agents, one strict gate

Ported 2026-10-06 from the Icy Tower 1.5.1 matching reconstruction (`icytower_rerecon/tools`:
context, search, promote, transaction, scratch, verify, metrics) to the Blood II engine reconstruction.
Working contract for agents: [`../AGENTS.md`](../AGENTS.md). Tools: `scripts/agent/`.

## What was ported

| icytower | Blood II (`scripts/agent/`) | kept property |
|---|---|---|
| `context.py` | `context.py` | function-sized packet; large evidence only on request (`--asm --seed --diff --callers --history --body --other-module`) |
| `scratch.py` (materialized TU in a temp dir) | `scratch.py` (`tree()`, `build()`) | candidates never touch canonical files; whole-TU context (headers included) |
| `search.py` + `metrics.py` | `search.py` | content-addressed per-function history with round metadata (family/prediction/falsifier), Pareto summary, stagnation signal as guidance (no quota), per-function lock, refusal when canonical inputs change mid-search |
| `promote.py` + `verify.py` + `storage.py` | `promote.py` | global promotion lock, fresh baseline, candidate build, no strict peer may regress, reproducible from clean builds, full build closure, re-check of inputs before publishing |
| `transaction.py` | `transaction.py` | durable rollback journal, multi-file atomic publication, `--recover` that refuses to touch a live promotion or a concurrent edit, fail-closed readers |
| `common.py` | `agentlib.py` | atomic writes, create-exclusive lock files, identities |
| `test.py`, `audit.py` | `test_agent_tools.py`, `seeded.audit*` | isolated transaction/lock tests; footprint/hygiene checks |

Canonical state is never hand-edited: `recon/engine`, `recon/seeded`, the manifest and the generated
status file change only through `promote.py`, which does not commit.

## How a scratch build works

A scratch root (`build/agent/tmp/s-XXXXXXXX`, deleted afterwards) gets a copy of `recon/engine`
(sources + manifest), every seeded unit the manifest uses materialized from `recon/seeded` into
`build/seeded/<unit>` (hash-checked, same algorithm as `materialize_seeded.py`; the repository's
`build/seeded` is never read, since another agent's `--keep-seeded` work may live there), and copies of
the external include directories (AppHeaders, shipping Misc). The scratch manifest names the oracle
images by absolute path.

The build is the unmodified `scripts/build_engine.py`, run in a worker process with
`build_engine.ROOT` pointed at the scratch root and `--keep-seeded`, so flags, defines, seeded
includes, library funclets, `ignore` copies, NOT_LINKED declarations, vtable checks and the
full-module bijection of `engverify.verify` are exactly the canonical ones (including the new
`ignore=` handling). Its `subprocess` is replaced by a guard that lets only `cl.exe` run (a scratch
build can never invoke `materialize_seeded.py`, which writes the repository's `build/seeded`) and that
serves a content-keyed object cache: key = normalized command line, compiled file, toolchain identity
and a digest of every non-TU file of the tree (headers; TU sources that something `#include`s count
too). A body candidate therefore recompiles only the owning TU (once per module) and reuses every
other object; a header edit recompiles everything. Promotion builds never use the cache.
`--pin-rev REV` builds with `build_engine.py`/`engverify.py` as committed at REV (the self-test uses
HEAD) instead of the working tree.

Timings (2026-10-06, 92 TU compiles): cold full build + verification of both modules 11 s; warm
(all cached) 1.6 s; a search variant ~5 s; a promotion ~40 s (three clean full builds) plus ~30 s
when source text changes (one seedtext_audit run over the before/after stored forms).

**Path-length finding.** Two clean builds from roots of different path length gave different objects
for `Packet.obj` and `serverde_impl.obj`: identical code, but different symbol-table order (the
relocation symbol indices of vtable `.rdata` sections). This is the include-probe effect recorded in
`recon/engine/LOG.md` (VC5 allocates on failed include probes). Equal-length roots reproduce
byte-identically, so every scratch root has the same path length. Verification is unaffected
(engverify binds relocations by symbol name, not index); objects built in scratch can still differ
from `build/engine` objects in symbol order only.

## What differs from icytower, and why

- **Two oracles per TU.** 44 of 48 engine TUs are compiled into Server.dll (/O1) and Client.exe (/O2,
  DE_CLIENT_COMPILE). Search reports both; promotion requires a strict gain in at least one module and
  no weakening of the target or any peer in either.
- **Full-module verification.** engverify's relocation proofs are module-wide (a symbol must bind to
  one address and an address to one symbol across *all* verified objects). A one-TU verification would
  be more optimistic, so every scratch build verifies the whole module (cheap thanks to the cache).
- **Statuses.** icytower has FUNCTION_MATCH/DIFFER; here the protected facts are EXACT_MATCH (must stay
  EXACT), FUNCTION_MATCH_STRICT (must stay strict), NOT_LINKED and IGNORED (must not change), fully
  verified vtables (must stay verified) and the binding-conflict set (may not grow). CODEGEN_EQUIVALENT /
  CONTENT_EQUIVALENT_AMBIGUOUS / UNPROVEN weakenings of non-target functions are reported, not refused.
- **No recovery.json.** The canonical status is the generated, git-ignored
  `analysis/engine_recon_status.json`, which `build_engine.py --tu` leaves partial. The fresh scratch
  baseline is the authority; the status file is cross-checked only for modules it covers completely
  (a strict claim the fresh baseline cannot reproduce makes promotion refuse). Promotion publishes the
  fresh full-build status in the same journaled transaction.
- **Seeded storage.** Most TUs are seeded units. A candidate edit to a seeded file is re-derived into
  copy-range `edits.json` ops with `materialize_seeded.copy_ops/apply_ops` (only the changed files'
  ops; others stay byte-identical; seed.json/edits.json keep their exact JSON formatting), the scratch
  tree is re-materialized from that stored form (matched lines take the base's whitespace), and the
  stored form -- not the raw candidate -- is what is built, verified, rebuilt for reproducibility and
  published. `seedtext_audit.py` runs on the stored forms before and after: a stored file may not gain
  verbatim seed lines once it has 10 or more, or reaches the audit's 25 % threshold.
- **C++ bodies.** Spans are found by undecorating the symbol (dbghelp) and matching the qualified name,
  parameter count, `const`/`throw()` and constructor initializer lists, in the TU text or its private
  headers. Overloads with the same arity, macro-generated functions and class-inline members that the
  finder cannot isolate need a JSON TU patch instead.
- **Private-header rule.** A patch may edit the TU text and headers that no other TU includes (include
  closure computed over the scratch tree). Shared headers change other TUs' context; that is a
  cross-TU change needing review, as in icytower.
- **Manifest RVAs.** `--rva MODULE=0xRVA` adds an expected RVA to the scratch manifest (search) and
  publishes it (promote). Example found while testing: Client.exe `SMoveAbstract::IsServer` is
  CONTENT_EQUIVALENT_AMBIGUOUS (8 identical bodies) while the verified SMoveAbstract vtable slot 9
  names 0x6bdc0; the canonical body with `--rva Client.exe=0x6bdc0` passes the full gate
  (`--verify-only`), making it EXACT_MATCH. Not published (the engine tree has another owner).
- **History is git-ignored** (`experiments/`, also `candidates/`): the repository is public and
  candidate bodies are often seed-derived. icytower tracks its history; here it is local.
- **Concurrency with a human-style integrator.** Another agent may edit the canonical tree directly.
  Every reader snapshots the canonical inputs (engine sources, manifest, the seeded units the manifest
  uses, external include dirs, oracle images, proof scripts) and refuses or retries when they change.

## Known limitations

- `deltaclass` classes are exploratory (an EXACT function shows NEAR_CODEGEN_ONLY when an import call
  operand is unresolved in the object); only engverify statuses decide.
- Differing-byte counts include uncovered trailing original bytes, so they can exceed engverify's
  "N of M unmasked bytes differ" by a few.
- Call graph: direct `call`/`jmp rel32` inside inventory extents only; indirect calls (vtables,
  function pointers) are not assigned.
- Seed objects for `--seed` are located by best effort under `build/seedsweep/*/obj`; missing seed
  builds just omit the diff.
- New files in a seeded unit, new TUs and flag changes are not promotable by these tools (use
  `materialize_seeded.py --create/--recreate` and a reviewed manifest change).
- Promotion requires the canonical baseline to build without errors; while an integrator's tree is
  broken, promotions refuse.

## Extension plan: renderers and drivers

**Renderers** (`scripts/build_renderer.py`, `recon/renderer/manifest.json`; d3d.ren / soft.ren,
Intel C/C++ 3.0 P98309 pinned, 2.4 P98012 as the earlier candidate). The same split applies:
`scratch.tree()` generalizes by parameterizing the copied trees (`recon/renderer` + its seeded units
renderer_jupiter / renderer_surface / renderer_avp2) and the worker's target module (`build_renderer`
instead of `build_engine`), provided build_renderer exposes the same ROOT/subprocess seams (or the
`--root` option proposed for build_engine). Differences to handle: (1) a dual oracle of a different
kind -- the two renderers share source but not always flags, and the ICL 3.0 vs 2.4 question is a
toolchain hypothesis, so search should report per (image, compiler) pair while promotion is judged
against the pinned compiler only; (2) ICL's stack-address idiom (`mov r,N; add r,esp`) and
interprocedural `-Qip` mean TU context reaches further than in VC5 -- the object cache key must
include every TU of an `-Qip` compilation unit; (3) the renderer verifier's status file
(`analysis/renderer_recon_status.json`) replaces the engine one in the journal's publishable set.

**Drivers** (`scripts/build_drivers.py`, `recon/drivers/manifest*.json`; sound/music drivers,
ima.dll). Small, mostly single-TU modules: the engine flow fits directly once build_drivers is driven
through a scratch root; the protected set becomes `analysis/drivers_recon_status.json`. The
multi-manifest layout (one manifest per driver) maps to one "module" per manifest.

In all cases the invariants stay: scratch-only experiments, whole-unit context, fresh strict
acceptance with no strict regression, reproducible clean builds, seed-text hygiene, one journaled
publication.
