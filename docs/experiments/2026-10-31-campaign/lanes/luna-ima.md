# luna-ima: c2trace drivers support and remaining IMA rows

Date: 2026-11-01  
Scope: tooling in `scripts/c2trace/`; diagnostics on the VC5 `ima.cpp` TU. No canonical source, manifest, provenance, or accepted state was changed.

## Tooling

Added `--suite engine|drivers` (default `engine`) to `capture`, `assigns`, `shift`, `colour`, `keys`, `predict`, and `sweep`. Module choices now include `softsnd.dll` and `ima.dll`. Captures record their suite, and trace commands reject a capture requested under a different suite. Native RVA and image lookups use the selected suite manifest, and the sweep path configures `agentlib` for that suite.

Canonical driver captures use `vc5phase._cmdline(..., exact=True)`, matching `build_drivers.py` module flags, DirectX environment, canonical include paths, and base-name source argument. Explicit `--src` candidates retain their source path. The engine path still calls the old non-exact `_cmdline` form; a test compares the engine manifest, TU, environment, and compiler command with `vc5phase._tu/_cmdline` and confirms equality.

Updated the c2trace README with suite usage and an IMA example. Added parser and manifest tests for the driver suite and the engine default.

Tests: `python -m unittest discover -s scripts/c2trace -p "test_*.py"` — **22 passed**. Built a private c2stub and captured `ima.cpp` successfully with compiler SHA-256 `e75aecaf...515fae`. The capture flags show `/GX /O2`, the `ima.dll` manifest include paths, and input `ima.cpp`.

## IMA strict facts and byte differences

Accepted state rows before -> after (all accepted rows are `EXACT_MATCH`; no source/state update or full build was made):

| Image | Strict before -> after |
|---|---:|
| Client.exe | 2285 -> 2285 |
| Server.dll | 1678 -> 1678 |
| d3d.ren | 382 -> 382 |
| d3d.ren@sdk24.2a | 260 -> 260 |
| soft.ren | 154 -> 154 |
| soft.ren@sdk24.2a | 139 -> 139 |
| softsnd.dll | 182 -> 182 |
| ima.dll | 90 -> 90 |

The lane baseline identifies three additional `UNPROVEN` code rows in `ima.obj`; those are not present in the accepted-state TSV:

| Function | Extent | Native byte differences |
|---|---:|---|
| `CJukeBox::AddPlayList` | 304 B | 14; first at +0x65 (one island) |
| `ima_GetPlayList` | 128 B | 4; +0x15 and +0x1b |
| `ima_OnSectionEnded` | 144 B | 88 in 12 islands; first at +0x5 (native code extent 141 B) |

The exact-command capture independently reports 14, 4, and 88 differing bytes, with first offsets +0x65, +0x15, and +0x5 respectively. No candidate source change was made, so these remain the before/after residuals.

## Key and allocation diagnostics

`keys` captured every comparison in the selected function. `sweep --only-change` forced all comparisons, then compared each forced object with the captured TU and native function:

| Function | Key comparisons | Equal-cost pairs | Forced builds | Forced objects changing any function | Native closures |
|---|---:|---:|---:|---:|---:|
| AddPlayList | 173 | 2 | 174 | 0 | 0 |
| ima_GetPlayList | 33 | 4 | 33 | 0 | 0 |
| ima_OnSectionEnded | 89 | 9 | 89 | 0 | 0 |

`predict --max-shift 200 --domain both` was run without a target sort direction or native profile and returned `choices: []` for all three. The forced-comparison sweep is the causal result here: no expression-key comparison changed emitted code anywhere in `ima.obj`, including equal-cost comparisons that could depend on symbol IDs. This falsifies the VC5-RA-06 / VC5-DIA-03 key-order family for these residuals; no declaration-cost or header-context source edit follows from these traces.

For `ima_GetPlayList`, `assigns` found two temp assignments; all four +1/+2 rotor perturbations retained the 4-byte difference. `colour` replay had 9 callee-saved picks, no SIB, 16 queue insertions, 33 expression comparisons, and zero model mismatches. The native difference stays 4 B at +0x15.

For `ima_OnSectionEnded`, `assigns` found two temp assignments; all four +1/+2 perturbations failed to close the row, and the second assignment's +1 shift worsened it from 88 to 90 differing bytes. `colour` replay had 4 picks, 2 SIBs, 89 expression comparisons, and zero model mismatches. It still differs by 88 B from +0x5.

The `colour` CLI cannot select `AddPlayList` through `find_index`: c2 reports three entries with the same decorated function name (indices 25–27), and the existing temp-perturb fallback cannot distinguish them. Direct traces at all three indices reproduced the captured object and produced 206 events each, but the event contents differ by index. `keys`, `predict`, and `sweep` work for this function; the CLI color-index ambiguity is recorded as a tooling limitation.

The earlier IMA lane already tested the TU-wide count windows K=0..200 and the source/header forms for the loop entry, member access, `CMoArray` constructor ordering, and optimization flags. Those families were falsified there. The new exhaustive key sweeps add no source form that could realize the remaining bytes. The evidence remains consistent with the prior allocation-state / scheduling hypothesis, but does not establish a source form or a winner.

## Search and promotion

No candidate gained bytes, so the required zero-loss condition for `search.py` was not met. Search result: **not run; none**. Winner: **none**. Promotion gate: **not run**; there is no candidate to submit and this lane did not publish.

If a later candidate wins, the integrator's command is:

```text
python scripts/agent/promote.py --suite drivers --tu ima.cpp WINNER
```

## Workflow blockers

`context.py next`, the HOT `ima.cpp` packet, and `context.py claim --suite drivers --tu ima.cpp` all fail because this worktree lacks the immutable receipt payload `recon/knowledge/receipt-facts/59/59da20b4a4adcbf8a586fcc4125d6ab1c97dea0e0335c1c26d9a3070d2d609f7.json`. No receipt or history was regenerated. The census command also could not run because this worktree lacks `analysis/engine_functions.json`; strict counts above were read from `recon/state/*.tsv` and the three residual descriptions from the lane baseline. No promotion or all-eight gate was attempted.
