# Blupi VC5 knowledge transfer into Blood II (2026-10-19)

Coordinator report. Reference: `D:\Prog\blupi_recon` branch `claude/final-blockers` at `7a500f2` (read-only; includes
its own `docs/BLOOD2_TRANSFER.md`). Work done by Codex lanes codex-alloc (Sol, 2 rounds), codex-booltemps,
codex-copyform and codex-incsplit (Luna); their reports are archived in `lanes/` here (working files stay in ignored `candidates/<lane>/`). Return to Blupi:
`BLUPI_HANDOFF.md` in this directory.

## 1. Classification of Blupi findings against Blood II's knowledge

| Class | Blupi rules | Blood II rule |
|---|---|---|
| Already understood (imported earlier, unchanged) | REG-01..05, 07..10; ALLOC-01..05, 07..09; CTX-01..06; SRC-02..04; LOC-01; SEM-02; NEG-02; CTL-02 | VC5-RA-01..07/09..12, CTL-08..10, LOC-07/08, CTX-09..11, EXP-05/11, SEM-02, NEG-04 |
| Strengthened or corrected by Blood II measurements | REG-06 (rotor), REG-08 (preference), REG-09/ALLOC-05 (pooled zero), ALLOC-10..12 (descriptor reuse, density sort, increment refs) | VC5-RA-01 (**now /O2 only: rotor off at /O1**), RA-03, RA-09, EXP-09 (HYPOTHESIS -> INDICATED), RA-11 |
| New transferable mechanism, validated in Blood II | ALLOC-17 + ALLOC-14 (per-block crowding cost), REG-11 (boolean routes), ALLOC-16 (tie vs quantity), ALLOC-15 (interning -> fragment order) | new VC5-RA-15 (PROVEN: strict gain), RA-16 (MICRO: census), DIA-02 (MICRO: P1), RA-14 (MICRO: P4) |
| Potentially useful, unverified in Blood II | COPY-01, C2-01; ALLOC-06 (definition cloning), ALLOC-13 (call-pressure singleton cuts); SCHED-01 (P5 scheduler) | new VC5-EXP-12 (HYPOTHESIS); ALLOC-06/13 and SCHED-01 not imported (no Blood II symptom to test; SCHED-01 already noted as not established for CShell flags in RA-07) |
| Negative evidence, transferable | NEG-04 (dead stores, loop wrappers, layout, flags inert for costs) | new VC5-NEG-05 (INDICATED) |
| Blupi-specific | LAY-*, SEM-01, BENCH-01, SETDECOR-ARGS-01, OBS-01, FLG-01, SRC-01, NEG-01/03, TYPE-01, SCHED-02/NEG-01, DATA-01, LNK-01..08 | not imported (LNK-* are LINK 5.10 facts: possibly useful for Blood II links later; VC5-LNK-01 covers the one Blood II needed) |

Rules were added only with Blood II measurements deciding the tier; the Blupi evidence stays referenced, not copied.
Lint, KB tests and `docs/vc5_compiler_reference.md` regenerated.

## 2. Tools (canonical, `scripts/c2trace/`)

`alloc_common.py`, `costs.py` (new per-block crowding reader, checks every range sum against the pass result and every
operand benefit), `tiesweep.py`, `freelist.py`, `booltemps.py`, `test_alloc.py`; `c2dbg.run(deadline=)` bounds a
replay. README fixed (it had been committed with a study lane's `candidates/codex-x87/` paths). Integrity, as
reported by the lanes: round 1 audit 48/48 unperturbed replays reproduce the captured COFF except its timestamp; round 2
88 cost traces with 13,446 range and 10,719 operand checks, zero disagreements; booltemps 37/37 identical replays.

## 3. Positive controls (BLOOD2_TRANSFER.md section 5)

P1 `HNode::Load` pass; P2 `CDPlayDriver2::Term` pooled zero sum = traced priority in Client /O2 (+12) and Server /O1
(+20); P3 26/26 boolean registers, 6/6 canaries; P4 `CSoundStream::Init` forced drop flips emitted reload order as
predicted. Rotor flag: Client /O2 1, Server /O1 0 (89/89 temps at eax). CShell not tested.

## 4. Blood II functions tested (before -> after, Client /O2 unless noted)

| Function | Mechanism tested | Result |
|---|---|---|
| `pal2_ArePalettesEqual` | ALLOC-17 block membership | **13 -> 0, promoted** (`recon/results/20261019T182424173421Z-worker-62f960fb2f64.json`; Client strict +1, no losses, three clean all-eight builds) |
| `CSoundInstance::StartRendering` | ALLOC-17 quantity, recost timing | 44 unchanged; 17 genuine forms (all 32 strict peers kept); diagnostic priority shows the early roles need one range -2 or zero -8; separate late island +0x1d3 |
| `CSoundMgr::Update`, `obj_AddPolyGridToLeaves`, `cis_GetBorderSize` | ALLOC-16 | not queue cases (SIB key order, x87 order, conversion lowering); unchanged 4 / 49 / 26 |
| `cis_GetSurfaceMemory` | COPY-01 | falsified (no intervening definition); 4 unchanged |
| `CheckIntersectOnMovement` | ALLOC-15 | falsified (home weights 8/9/11); split-counter form 6 -> 52 |
| `Rotate_Update` | ALLOC-15 / RA-11 | no home swap; commuted product normalised; 37 unchanged |
| `cm_Init` | RA-11 | field-store/argument scheduling, not local homes; 45 unchanged |
| `ReadMessageFL`, `cis_RestoreSurface`, `cis_OpaqueDraw`, a Server /O1 row | ALLOC-17 increment placement | all worse when the native schedule keeps the folded form (bounds RA-15) |

Gate: one promotion, accepted; no refusals; no strict losses anywhere.

## 5. Remaining discriminators

- StartRendering: an authenticated source form lowering the AIL_lock-related range by 2 without moving the branch
  stores; the +0x1d3 load/conversion island needs its own evidence.
- Server /O1: the rotor is off, so every earlier Server `shift` probe was uninformative; re-read Server register
  residues as preference/first-free + colouring.
- ChangePhase-type questions in Blood II: screen if/else-vs-`?:` result locals with `costs.py` (code-neutral quantity
  lever, RA-15) before spelling sweeps.
