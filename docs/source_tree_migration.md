# Source tree migration (2026-12-21)

The reconstructed source moved from directories named after the reconstruction campaigns
(`recon/engine/units/<seed>`, `recon/engine/DE`, `recon/libs`, `recon/ltguimgr`, ...) into one tree
by subsystem under `src/`. This page explains how to follow an old path and what was guaranteed.
The layout itself is described in [`architecture.md`](architecture.md).

## Finding an old path

[`recon/path_migrations.tsv`](../recon/path_migrations.tsv) maps every old path to its new one. The tools use the
same table (`suites.migrated_path`), so an old path still works in `context.py`, in a patch submitted
to `promote.py`, in pinned results and in correction records. Frozen lane reports, receipts,
results and the `LOG.md` files keep the paths they were written with; living documents use the new ones.
`git log --follow` works too, because nearly all files moved without a change.

| Old | New |
|---|---|
| `recon/libs/appheaders` | `src/engine/public` (released LithTech interface headers) |
| `recon/engine/units/*`, `recon/engine/DE/*`, `recon/engine/include/*` | `src/engine/<subsystem>` |
| `recon/libs/packet`, `ratetracker`, `lt1quat`, `dhashtable` | the engine subsystem that owns them |
| `recon/libs/misc`, `recon/libs/stdlith` | `src/libraries/stdlith` |
| `recon/libs/rezmgr`, `barelist`, `recon/ltguimgr` | `src/libraries/<name>` |
| `recon/renderer/{common,include,d3d,soft}` | `src/renderer/{common,d3d,software}` |
| `recon/drivers/*` | `src/drivers/{audio,music}/*` |
| `recon/<suite>/manifest*.json` | `recon/manifests/<suite>.json` |
| `recon/<suite>/corrections` | `recon/corrections/<suite>` |

Original directory names that carry evidence (`DE/MiniServ`, `DE/NewNet`, `DE/Shared`, ...) survive in this table
and in `recon/provenance.json`.

## What changed in the files

Only include directives that contained an old directory. The receipt
`recon/results/tree-migration-*.json` lists every changed line. A directive became a bare header name;
where a bare name would have found a different header (`Dynarray.h` exists in several genuine variants) it
is written relative to `src/`. No name, declaration, flag, unit boundary, line ending or
encoding changed in the move.

## What was checked

- The include trace of every unit, from the original compilers' preprocessors, lists the same headers in the same order.
- VC5 objects are identical, except for some whose symbol table is ordered differently with the same code, data and
  relocations. Intel objects are not reproducible even from unchanged source; they were compared function by function.
- Every verifier row of all eight images has the same status, address and size before and after.
- `scripts/baseline.py compare` against `recon/baselines/2026-12-21-before-consolidation.json.gz` finds nothing lost. That
  baseline stays the reference for later cleanup steps.

The one-time tool is in the history of this commit (`scripts/agent/migrate_tree.py`); it was removed afterwards.
