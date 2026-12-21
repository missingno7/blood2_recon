# Matching lane quickstart

Use this as the short operating guide; the linked workflow sections carry the full policy and edge cases. Keep all candidate files and lane scratch under your assigned `candidates/<lane>/` directory.

## Rules that protect the match

- Only `EXACT_MATCH` and `FUNCTION_MATCH_STRICT` count. Strict verification remains unchanged; do not mask, relax, or relabel a failure. Never patch or transplant binary code or use placement tricks. Shipping binaries are immutable read-only oracles. Sibling implementations are hypotheses to compare against Blood II evidence.
- Workers write only their own lane directory. Do not edit canonical `src/`, manifests in `recon/manifests/`, provenance, accepted state or shared logs; do not publish, commit, push, reset, stash or rewrite history. Do not edit assets, other lane scratch, or project rules. Send the handoff to the integrator.
- Every consequential source choice needs an independent witness that does not depend on the score it changes: corresponding source, debug/Mac/Linux sibling body, ancestry, or native effect. A compiler-state-only counter/budget/allocation/placement effect is diagnostic, not source justification.
- Mark inferred names, comments, layouts and uncertainty with `OURS` / `ours`; mark sibling-derived ideas as hypotheses. Do not write invented certainty.

## Lane loop

1. Choose the largest coherent region whose compile/oracle feedback stays interpretable with `python scripts/agent/context.py next`. Read its hot packet: `python scripts/agent/context.py --tu NAME`; progressively request `python scripts/agent/context.py --tu NAME --more`, `--diff`, `--asm`, `--seed`, or `--callers`. Claim/resume ownership with `python scripts/agent/context.py claim --tu NAME --meta candidates/LANE/claim.json` and `python scripts/agent/context.py resume --tu NAME`. These command forms and flags are in `context.py --help`.
2. Copy the ordinary source into your lane with `Copy-Item src/PATH/NAME.cpp candidates/LANE/NAME.cpp`, then record a hypothesis, prediction, and falsifier in your round metadata. Run a whole-TU candidate with `python scripts/agent/search.py --tu NAME CAND --meta candidates/LANE/round.json --lane-dir candidates/LANE`; a patch candidate with `python scripts/agent/search.py --patch --tu NAME PATCH.json --meta candidates/LANE/round.json --lane-dir candidates/LANE`. Add `--manifest-delta D.json` only for a reviewed TU-structure delta. `search.py --help` lists these options. For a bounded function experiment, use `python scripts/agent/search.py FUNC CAND --meta candidates/LANE/round.json --lane-dir candidates/LANE`.
3. A patch is JSON of the form `{"tu":"optional TU key","edits":[{"file":"repo/relative/path.cpp","base_sha256":"<current file SHA-256>","old":"exact old text","new":"replacement text"}]}`. Hashes and old text must match. Preserve original line endings byte-for-byte; the gate rejects changed terminators on unchanged lines. New/changed lines may use the file’s dominant ending. Create one from a source copy with `python scripts/agent/mkpatch.py candidates/LANE/PATCH.json --file src/PATH/NAME.cpp=candidates/LANE/NAME.cpp`; `mkpatch.py --help` lists options.
4. Review the immutable receipt in the lane and `recon/results/`; keep useful discriminators/falsifiers. Return the winning candidate, receipt path, and ungated work. For a compact insight use `python scripts/agent/context.py record --meta candidates/LANE/insight.json`; a final return uses `python scripts/agent/context.py record --meta candidates/LANE/return.json` with `kind: handoff`, `scope`, `source_identity`, and `handoff.status: returned`.

## Independent witnesses and quick probes

- Shogo’s Jan 1999 `-Od` debug `Server.dll` is at `build/engine_evidence/shogo22beta/server.dll`. `python scripts/debug_sibling.py FUNC` prints a mapped debug body; `python scripts/debug_sibling.py --range FUNC` lists functions between mapped neighbors (address, size, calls, x87); `python scripts/debug_sibling.py --raw DEBUG_ADDR` reads an address. This is server-side diagnostic evidence; compare against Blood II, which remains the authority.
- VC5 call evidence: `python scripts/vc5phase.py maccalls NAME` lists Shogo Mac calls. `vc5phase.py --help` lists diagnostic subcommands. `python scripts/compiler_kb.py try FUNC --body candidates/LANE/body.cpp` is a fast compiler hypothesis check; optional `--frame` compares stack-slot accesses. Its result is diagnostic, never proof.
- Fast scored tries: `python tools/mk/mk.py list | asm NAME | try NAME FILE... | solve NAME BODY --seconds 60` (engine, VC5). A second per try: score (0 = exact), differing regions, accepted neighbours, the other image. `solve` is a mechanical search; what it solves, it solves within a minute. Screen first: `python scripts/vc5phase.py scan IMAGE UNIT --at top --range 0:95`. Strict at some K means the body is right and the context is wrong; never strict means the body (or an inline helper) is wrong, and then a blind restart from the native code beats polishing. Diagnostic only; `search.py` and the gate decide.
- AVP2 source seed: `assets/external/gh_avp2_recon/src/`. Other ancestry to inspect includes Jupiter at `assets/external/gh_jupiter/` (and `assets/external/jupiter_jsj2008/`), Katana at `assets/external/gh_katana_lithtech/`, Shogo trees under `assets/external/` (including `shogo_mac/` and `shogo_linux_ia/`). AVP2 is a Talon-generation source witness. Use ancestry as a lead, record provenance, and test the claim against Blood II. No AVP2/Talon/Jupiter/Katana code becomes proof merely by resemblance.

## Gate, evidence register, and publication

The syntax gate checks whole before/after source diffs, scope, and recognized assembly, `volatile`, attributes, pragmas and packing/optimization constructs; any introduction/replacement/move or new image/config use needs a matching reviewed record in `recon/syntax_evidence.json` with a bound source range, independent witness, negative control, reviewer and hash-pinned receipt. Ask the integrator to review evidence/register changes. Search is exploratory. The integrator decides promote/reject/correct, fixes demonstrated interpretation errors with `python scripts/agent/promote.py --correction CORRECTION.json`, and alone runs `python scripts/agent/promote.py --tu NAME WINNER` (or its documented `--patch` / `--manifest-delta` form): promotion performs three clean, fresh all-eight builds, reproduces accepted proof, protects peers and publishes through the journal; the coordinator reviews and commits afterward. Workers do not promote, run verify-only immediately before promotion, or alter verification. Never delete a journal; alert the integrator, who can recover with `python scripts/agent/promote.py --recover`.

## Final handoff

Work in bounded increments and leave a resumable handoff. Report lane/TU and scope; hypothesis, prediction, falsifier and tested families; winner path and receipt; strict before/after facts for every affected image; first non-strict differences and TU diagnoses; ungated useful work; and whether the gate gained, regressed, refused, or was not run. Distinguish exploratory results from accepted proof. Do not claim strict progress from compiler similarity or sibling behavior.

## Where to look by symptom

- Choosing a region, hot context, ownership: [Start and choose scope](WORKFLOW.md#start-and-choose-scope).
- Candidate syntax, receipts, falsifiers, lane output: [Iterate and compare](WORKFLOW.md#iterate-and-compare).
- Gate, syntax evidence register, promotion protections: [Integrate and verify](WORKFLOW.md#integrate-and-verify).
- Cold vs hot evidence and collection: [HOT, WARM, COLD and collection](WORKFLOW.md#hot-warm-cold-and-collection).





