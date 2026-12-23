# Status of the source cleanup

The cleanup turned the reconstruction workspace into one source tree. This page says what is done, what the original compilers still
prevent, and what can follow. The condition for every step was that no proven function is lost.

Check on 2026-12-21, from a fresh clone: all 13 programs of that day build without any file of the original game. Compared with the record from
before the cleanup (`recon/baselines`), no byte of an original program lost its proof, and 22 more function copies match. Seven duplicate
copies in d3d.ren moved to another file on purpose (`recon/baselines/reviewed_moves.tsv`). Two copies that the linker discards no longer
match ([discarded_copies.tsv](../recon/discarded_copies.tsv)).

## Done

| Area | Result | Details |
|---|---|---|
| Source tree | One tree by subsystem, instead of directories named after reconstruction campaigns | [source_tree_migration.md](source_tree_migration.md) |
| Game source | Ordinary source in `src/game`. The patch series is gone | [game_source.md](game_source.md) |
| Shared headers | One owner per declaration, for most types and functions | [header_consolidation.md](header_consolidation.md) |
| Names and constants | 144 engine names replaced on evidence from related games, 53 constants named | [source notes](../recon/knowledge/source_notes) |
| Comments | History of the reconstruction moved out of the engine source into `recon/knowledge/source_notes` | |
| Manifests | Include paths and flags that every unit of a program shares are written once | `recon/manifests` |
| Unused files | Alternative versions that no program compiles are removed | |
| Portability | Every source file is classified for a 64-bit SDL3 port | [portability.md](portability.md) |
| Terms and origin | Origin of every file recorded, original notices restored | [licensing.md](licensing.md) |

## What the original compilers prevent

- **Some declarations stay local.** Visual C++ 5 chooses registers and instruction order partly by how many names a file declares
  before a function. With 63 declarations, using the shared header alters a proven function. The others that are still local have no
  shared header yet, or need another form there. [header_consolidation.md](header_consolidation.md) has the counts.
- **A few macros still select declarations per file**, for the same reason. [context_switches.tsv](../recon/knowledge/headers/context_switches.tsv)
  lists each one and the functions lost without it.
- **Some include orders and repeated includes look odd.** They are left where a change alters the compiled code.
- **Names marked as ours stay marked** until there is evidence for the original name.

These limits apply to the matching build only. A port with a modern compiler can drop them.

## Open

- Local declarations that repeat a shared header: [local_declarations.tsv](../recon/knowledge/headers/local_declarations.tsv) lists each one.
- Names, types and structure that are not yet explained by evidence. This work and its open questions are recorded in
  [CAMPAIGN.md](restoration/CAMPAIGN.md) and [CHECKLIST.md](restoration/CHECKLIST.md).

No first-party function of the engine, renderers and drivers is open since 2026-12-22.
