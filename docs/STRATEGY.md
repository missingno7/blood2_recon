# Matching strategy (living record)

Coordinator-owned; updated when a discovery changes priorities, not after every promotion. Strict state is only
`recon/state/*.tsv` (`python scripts/agent/context.py status --apply` -> docs/STRICT_STATUS.md); this file records
why work is ordered as it is. Evidence lives in `docs/experiments/` and the knowledge base (`recon/knowledge/`).

## Frontier (2026-10-31 night)

- Strict: Client.exe 2,267 / 355,642 B, Server.dll 1,661 / 188,599 B, d3d.ren 360 / 210,016 B, d3d.ren@sdk24.2a
  253 (start of the 2026-10-31 campaign: Client 2,244 / 344,986 B, Server 1,651, d3d.ren 352 / 194,784 B, SDK 247);
  campaign report: docs/experiments/2026-10-31-campaign/REPORT.md.
- Strict share of first-party code bytes (lane sonnet-missing): Client ~76 %, Server ~93 %, d3d.ren ~68 %, softsnd
  100 %, ima ~92 %. Code with no source row at all is negligible (758 B of static-init stubs); the work is the
  non-strict rows plus the incomplete d3d.ren model block (24 KB of native code beyond its written rows).
- `python -B scripts/agent/census.py` (~15 s, no build) classifies every non-strict row, its residual family and
  whether the same symbol is strict in the other engine image.

## Shared causes found (2026-10-31) and how to use them

| Cause | Evidence | Lever |
|---|---|---|
| Files rebuilt in address order: VC5 emits a static helper after its first user, so address order shows only extern definition order (VC5-CTX-13) | micro; clientde_impl_sys +10 rows with 57 unchanged bodies; 8 TUs fail the emission screen | restore ancestor definition order and storage classes; screen with docs/experiments/2026-10-31-campaign/tools/emit.py |
| TU-owned genuine includes: a TU that uses StdLith types saw the umbrella; engine-wide via bdefs.h is false (Client -83 / Server -54) | sol-cis follow-ups | add the includes the TU's code needs, measured on every consumer |
| Source-shape key-class locks (shared address temporary, operand class) that the equal-cost screen cannot see | LMessage readers; PopSmallest, FitIntoPushawayPlanes reclassified | `c2trace.py sweep` before calling a row "closed for context" (VC5-DIA-03) |
| /O2 exposes exit spelling and per-image context that Server /O1 hides; 52 Client rows strict in Server.dll | lanes opus-o2ctx, opus-cliplan | VC5-CTL-03 (exit tails), VC5-CTX-08 (per-image context) |
| Native out-of-line copies of inline functions (WriteType<float> 0x491d0, pose QuatToMatrix/MatMul) | packet, d3d lanes | inline definitions in the owning unit, not separate units |

## Blocked, with re-entry conditions

- Packet writers (s_client): one CMoArray<BYTE>::Insert SIB byte blocks +6 rows / 4,960 B; needs a non-uniform
  back-end id profile (different inline topology on the update path). Model: candidates/opus-packet tools/walkmodel.py.
- impl_common / MoveObject / de_objects / geomroutines A1 rows: feasible Client-only insertion plans exist
  (lanes/opus-cliplan.txt) but no genuine Client-only content was found in ancestry; next: TU-owned includes and
  ancestor order (rows above) before more positional search.
- ima.dll 3 rows: count context closed (K=0..200 everywhere); c2 allocation state; needs c2trace for the drivers suite.
- d3d.ren pose: the published quat/MatMul split is not the native shape (inline definitions + out-of-line copies
  are); revert with the MatMul identity rename once the gate supports reviewed renames (lane opus-unitgate).

## Tooling added (2026-10-31)

census residual families; c2trace `sweep`; reviewed manifest deltas (TU split/merge/flags) in search/promote;
region patches may edit a dormant header they make reachable; promote refuses plain keys for decorated targets;
with_rvas keeps one manifest key; drivers try/scan include dirs; sqlite catalog waits for writers.

## Failed or exhausted (do not repeat without new evidence)

- One uniform declaration count for the cis colour rows; dsys ClientGlob block Client-only (+5/-4); StdLith through
  bdefs.h for all TUs; exit-spelling sweep for ClipPolyIntoBox; MoveState constructor for RotateWorldModel; alternate
  c2 builds (VC5-FLG-07); Terra on open-ended investigations (returns after minutes).

## Workstreams (next)

1. Apply the clientde_impl_sys recipe (ancestor order + storage classes + TU-owned includes) to the other
   context-limited TUs, starting with those that fail the emission screen (model_construct, lasm, DPlayDriver2,
   render, cmoveabstract) and the A1 TUs.
2. Source-shape closures from sweeps (PopSmallest, FitIntoPushawayPlanes; sweep the remaining rows).
3. d3d.ren model block on the manifest-delta gate (pose revert + MatMul rename, unit A, clipper instances).
4. Sound headers (streaming-buffer rows, CSoundMgr::Update), retail d3d.ren near-size rows.
5. Integration hygiene: engine/renderer NOT_LINKED declarations; try/scan real-path fidelity (lane sonnet-tryfix).
