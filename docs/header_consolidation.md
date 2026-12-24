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
| no eligible defining header | 188 | 167 | The file that defines the thing has no header that this unit could include. |
| different declaration | 99 | 43 | The header declares it in another way, for example with another record type. |
| no shared owner | 101 | 35 | Nobody defines it in our source, or several files do. |
| changes code | 38 | 2 | Using the header's declaration changed an accepted function. The first lost rows are listed. |
| does not compile | 31 | 12 | The header's version needs types that this unit lacks. |
| owner is outside include paths | 11 | 25 | The unit does not look for headers in that directory. |
| file-specific preprocessor switch | 10 | 4 | The declaration belongs to a macro that the file sets for itself. |
| incompatible with selected set | 1 | 1 | Neutral alone, but not together with the others that were taken. |

The drivers have four such places: three with a different declaration, one that changes code. Measured on 2026-12-24 with `python tools/restore/localdecl.py try all`, one declaration at a time and then all neutral ones together.
The rows are places, not types: one type in ten units gives ten rows. "Changes code" does not prove that the original had a local copy. Two more could go but stay: a prototype in `soft_model.cpp`
whose only header is about particles, and one in `console.cpp` that stands before a Windows header (the source gate does not let that context change).
In `clientde_impl_sys.cpp` every single step once lost accepted functions, but replacing all its copies together lost none and gave a
new exact match.

Packet identifiers, change flags and file transfer codes stand in `packet.h`. Jupiter has them in `PacketDefs.h` and `ftbase.h`, but a
further include file changes the numbers that the compiler gives to declarations, and seven units lost functions that way. Four constants
that are used inside functions with an `ASSERT` stay in their files (`CF_NEWOBJECT`, `CF_SENTINFO`, `IFLAG_INACTIVE_MASK` and
`PUTTINGINTOWORLD_PRELOADED`, the last with its group), and so does the macro `MSGINFO`: the source gate does not let a header take over a
name there.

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
