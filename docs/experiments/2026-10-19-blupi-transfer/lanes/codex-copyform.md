# codex-copyform lane report

Date: 2026-10-19. All ordinary TU copies and all generated c2trace files are under this lane. The four baseline TU copies hash-match canonical source. No canonical reconstruction files, manifests, state, provenance, assets, or verification rules were changed.

## Results

| Target | Current residue before | Tested after | Strict peers | Result |
|---|---:|---:|---:|---|
| `cis_GetSurfaceMemory` | Client: 4 B, first +0x0a; 60-byte native / 64-byte candidate | No new source candidate; still 4 B | Client object 35 -> 35 | Copy propagation/scheduling is confirmed; no new source-definition barrier is present. |
| `CheckIntersectOnMovement` | Client: 6 B, first +0xbb; candidate extent +7 B. Server: exact | No new source candidate; still 6 B. Server remains exact. | Client object 31 -> 31; Server object 32 -> 32 | The three backedge loads read three distinct saved values; their home weights are 8, 9, and 11. Equal-weight home swapping is falsified. |
| `Rotate_Update` | Client: 37 B, first +0x03; same 88-byte frame / 17 slots | `effects-speed-reversed.cpp`: 37 B, first +0x03 | Client object 9 -> 9 | Reversing the speed product is normalized by VC5 and does not change the residue. No stack-home swap was found. |
| `cm_Init` | Client: 45 B, first +0x96; same 380-byte frame / 68 slots | No new source candidate; still 45 B | Client object 56 -> 56 | Local stack access is unchanged. The mismatch is object-field store/argument scheduling, not local-home packing. |

All four target rows remain non-strict in Client.exe. No function gained or lost strict status in the `--peers` quick checks.

## Hypotheses and evidence

### `cis_GetSurfaceMemory`

- **Hypothesis / prediction:** BLUPI-COPY-01 could explain the native `test edi` before the copy to `esi` if a real source definition intervened between the list-head copy and its consumer. If so, the trace should expose distinct source identities.
- **Outcome / falsifier:** The source has no such intervening definition. c2trace reports one assignment (`lr=198`, preferred `esi`); its color replay has 7 colors, no SIBs, and 0 internal replay mismatches. Assembly is otherwise aligned: native tests `edi` then copies to `esi`; ours copies then tests. The copy-barrier hypothesis is falsified for this source.
- Prior `codex-cis` / `codex-p-regs` notes already falsified guarded `do/while`, direct global guard, condition assignment, separated `while`, head accessor, head local, dual cursor, `IsEmpty`, early return, declaration order, and 0-256 symbol-count scans. Those families were not repeated. No plausible new source definition can be inserted without changing the list walk semantics.

Capture: `work/cap/cf-cis-base`; trace outputs: `cis-assigns.txt`, `cis-colour.txt`; assembly: `cis-context.json`.

### `CheckIntersectOnMovement`

- **Hypothesis / prediction:** The reordered loads might be boundary reloads from a split web or copies, with equal-weight homes chosen by ALLOC-15 history. The trace and frame access table should show the shared split or equal weights.
- **Outcome / falsifier:** At the loop boundary native reloads `[esp+0x1c] -> edx`, `[esp+0x64] -> ecx`, `[esp+0x20] -> edi`; ours reloads the same three separate homes in `edi, edx, ecx` order. The stores to those homes occur separately before the loop. Their access weights are 8, 11, and 9 respectively, so they are distinct live values and not an equal-weight tie. This falsifies the proposed common-copy/equal-weight explanation. The `c2trace colour` replay reports 80 colors, 4 SIBs, and 0 internal mismatches; the native function still differs by 6 bytes. No source carrier was identified that could change these three reloads without revisiting already-falsified statement families.
- Prior `codex-moveobj` notes falsified Boolean-group reordering, splitting the `t1/t2` and loop-flag chains (flag split worsened to 8 B), and the parameter-name family. The task brief records 366 rotor perturbations as negative. They were not repeated.
- `debug_sibling.py` resolves the exact Server function at RVA 0x173b0, which is strict, but reports no mapped Shogo debug body for this function; its output only gives the surrounding candidate range.

Capture: `work/cap/cf-moveobj-base`; trace outputs: `move-assigns.txt`, `move-colour.txt`; frame/assembly: `move-context.json`.

### `Rotate_Update`

- **Hypothesis / prediction:** Equal-weight stack homes may have inherited the first-use history of early-C2 expression interning. The trace/frame table should identify equal-weight homes and a decisive source carrier. The speed-update product was selected as the first local expression carrier to perturb because its native operand load order differs.
- **Outcome / falsifier:** `--frame=all` shows matching reference counts and offsets for the matrix homes; e.g. `esp+0x20`, `+0x24`, `+0x30`, `+0x34`, `+0x40`, and `+0x44` have the same counts and first accesses on both sides. The Mat_SetupRot portion agrees through +0x139. The remaining body differs in operand/field ordering in the inlined MatVMul_3x3 operations. This is not a demonstrated stack-home swap. c2trace reports one assignment, 6 colors, no SIBs, and 0 internal replay mismatches.
- **Tested form:** `effects-speed-reversed.cpp` changes only `frameTime * m_Speed[0]` to `m_Speed[0] * frameTime`. Prediction: the native first-load and later matrix operand order would move toward native if early interning order were decisive. Outcome: identical 37 B residue, so VC5 normalized this commutation. No search was run.
- Prior `codex-residues` records a historical 25 B residue with one assignment and no zero-difference result in two rotor shifts; this lane's current baseline is 37 B. `claude-1012-effects` artifacts already cover direct MatVMul expression expansion, pointer-local, and matrix term-order forms; those families were not repeated. The `claude-1013-eff` insight concerns the shared frame-time operand order, not an accepted Rotate_Update fix.

Capture: `work/cap/cf-effects-base`; trace outputs: `effects-assigns.txt`, `effects-colour.txt`, `effects-colour.json`; assembly: `rotate-context.json`.

### `cm_Init`

- **Hypothesis / prediction:** The 45 B residue might come from `ObjectCreateStruct ocs` stack-home/reference order, with a first divergent local access near `INIT_OBJECTCREATESTRUCT`.
- **Outcome / falsifier:** `--frame=all` shows the actual `esp` local/object-create accesses match. The differences appear in accesses through the `CClientMgr*` held in `ebp`: native stores `m_ObjectMap` before pushing the cleanup argument, while ours schedules the push first; ours also hoists the music-string setup ahead of the shell/module null stores. The existing field-store source order otherwise agrees. This falsifies local stack-home interning as the diagnosis; no justified source-form candidate followed.
- `debug_sibling.py cm_Init` has no Server.dll match.

Assembly/frame: `cm-init-context.json`.

## Search and gate

No candidate produced a `try --peers` gain with zero strict losses. Therefore `search.py` was not run, there is no immutable search receipt or winner TU file, and the promotion gate was not run. Coordinator promotion remains untouched. Strict claims and protected rows are unchanged.

## Resumable handoff

The useful discriminators are recorded above and in the `round-*.json` files. If these targets reopen, new evidence should first identify the source identities behind the three movement reload homes or the exact MatVMul term carrier; repeating the tested loop/rotor or generic term-order families is not supported by this lane.
