# Renderer reconstruction, phase 11: TU closure

Dedicated renderer worktree, base f35b006; BLOOD2_ORACLE_ROOT points to the
read-only main checkout. Shipping binaries are static verification oracles only.
Canonical ordinary C++ and all existing compiler/verifier/ledger rules retained.
No commit or history changes. Only parent integrates; workers use private copies.

## Baseline and acceptance policy

| Image | Baseline strict records / bytes |
|---|---:|
| B2 D3D | 177 / 38,704 |
| B2 software | 130 / 15,888 |
| SDK D3D | 155 / 35,408 |
| SDK software | 112 / 13,712 |

`build/renderer_phase11/baseline.log`, `baseline_status.json`, `baseline_ledger.json`
freeze the full four-image baseline. Existing strict locations, sizes/statuses,
NOT_LINKED/IGNORED facts, bindings and vtables protect every integration.
Incomplete ownership is explicitly distinguished from implemented bodies and
remaining binary differences. A complete best-effort ordinary body does not
become a strict claim merely because it compiles or resembles a descendant.

## Selected contexts

Ownership audit selects drawsprite, drawmodel and common_draw. The large LM
function at0x37b60 is excluded: phase10 appended it to d3d_draw.cpp for a private
test, but that does not establish its original TU ownership. Fresh extents and
function-level inventory are recorded separately with evidence/uncertainty.

## Corrected common_draw layout

The rejected phase10 basis/transpose candidate accidentally retained the
0x24-byte unknown region at +0x390 and then added three basis vectors. That
shifted position/sky-position fields and enlarged global ViewParams. Phase11
replaces that region with the three observed vectors, preserving +0x3b4 and
+0x3c0. The initial scaffold adds the released basis/transpose operations,
normalized far projection and fourteen-argument convenience wrapper. All four
images compile with zero strict losses, conflicts or missing rows. It is still
a scaffold until the frame body and full inventory are assembled. The old
failed gate remains a failed experiment, not evidence against correct offsets.
