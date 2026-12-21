# Header consolidation

Before this work most reconstructed units declared what they needed themselves: 73 engine and 59 renderer record types were
defined in more than one file. The rule now is **one owner per declaration, included by plain file name**.

## What changed (2026-12-21)

| Suite | Commit | Units | Declaration sites of the affected names |
|---|---|---:|---:|
| Renderer | `86c1cdc29` | 61 | 1,037 to 438 |
| Engine | `2c3d9d12e` | 66 | 590 to 367 |
| Renderer, second round | see `git log` | 8 | 146 of 202 local declarations gone |
| Engine, second round | `9e5e909d3` | 49 | `g_EmptyString` only. Every other family that was tried changed the code or did not compile |

Sites are lexical counts by the two workers, including version branches; `console.cpp` was left out of the engine change
afterwards, so its few sites are still local. No accepted strict row, vtable, conflict or absence fact changed in any of the
eight images.

Some macros give one unit other declarations than another. They are scaffolding from the reconstruction, and few can go: each
removal changes how many names a unit has declared, which changes the compiled code. The renderer and engine rounds removed four of them,
the round of `1ef5e2cfc` one more and several uses. [context_switches.tsv](../recon/knowledge/headers/context_switches.tsv)
lists the rest with what each selects and the strict rows lost without it.

- [owners.tsv](../recon/knowledge/headers/owners.tsv): each consolidated name and its owner header.
- [local_declarations.tsv](../recon/knowledge/headers/local_declarations.tsv): each declaration that is still local, and why.

## Why some declarations stay local

| `why_local` | Engine | Renderer | Meaning |
|---|---:|---:|---|
| changes code | 763 | 31 | Trying the shared declaration changed accepted functions. The first lost rows are listed. |
| refused by source check | 0 | 20 | The unit holds asm or pragma code, and the source gate could not show that new includes leave it alone. |
| other record layout, or a different declaration | 3 | 5 | The owner's record lacks a member this unit uses. |
| declared once | 6 | 0 | Only one unit declares it, so there is nothing to share. |
| not tested | 956 | 0 | Found by the survey; nobody has tried it yet. |

"Changes code" is the result of trying one declaration, or a few, at a time. It does not prove that the original had a local copy. In
`clientde_impl_sys.cpp` every single step lost accepted functions, but replacing all its copies together lost none and gave a new
exact match.

These are rows of the survey, not types: one type tried in ten units gives ten rows. "Not tested" is open work, not a proven limit.
The "refused" group predates [the measured check](WORKFLOW.md) (`scripts/agent/expansion.py`) and can be tried again.

Visual C++ 5 makes this hard: its register and scheduling choices depend on how many names a unit has declared before a function.
`FileRef_t`, `Node_t` and the client manager are the main cases. `clientmgr_lt1.h` exists twice for that reason (client and demo).

## Rules for new declarations

1. Put the declaration in the header of the unit that defines the thing. Look in `owners.tsv` first.
2. Include by plain file name (`#include "file_ref.h"`), not by a relative path. The compiler treats each spelling of a path as
   another file: with relative paths `Pan_Update` stopped matching although the preprocessed text was identical. Add the
   directory to the unit's include path with the `set_include_dirs` manifest delta if it is missing.
3. Do not add a macro that selects declarations per unit.
4. If a shared declaration costs a strict row, keep the local one and add a row to `local_declarations.tsv`.

`scripts/test_header_tables.py` checks that the tables still describe the source.
