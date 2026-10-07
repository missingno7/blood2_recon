# Private ordinary-source migration

Migration baseline: HEAD `369fe26`, captured `build/refactor_baseline/{engine,renderer,drivers}.json`.
No commits, history changes, oracle changes, or verifier changes were made by the worker.

## Representation and removals

All 28 seeded units (114 materialized files) became ordinary source/header files, preserving their
recorded materialized bytes. Known original TU paths are retained below the suite tree; uncertain
engine paths remain explicitly under `units/<historical-unit>/`. Shared StdLith, RezMgr/Lith,
Packet, quaternion and utility sources have one copy in `recon/libs`. Released AppHeaders and
Misc headers now live there too; historical engine/renderer/driver builds no longer need `mktree`
for their header inputs. Existing source provenance headers were preserved.

Removed 62 seeded-storage files, `materialize_seeded.py`, promotion's `agent/seeded.py`, and 18
obsolete pass helpers: johnsoncompare/lines/map/names/relevance/strings, all eight seed_mgr helpers,
seed_util_ctxsearch/try/verify, and seed_rezmgr_verify. Their measured results remain in the historical
docs; commands for those passes are explicitly marked historical. `johnsonsweep.py` stays because
`seedsweep.py` imports it. Inventory/build/verify/atlas/leverage/seed sweep, compiler ranking,
binary/sibling evidence tools, original game-source patch tooling and historical regeneration tools
stay; there is no new parallel gate framework. Tracked analysis contains curated evidence inputs,
not generated reconstruction-status snapshots, so none of those nine evidence files was deleted.

The replacement tooling is `suites.py`, `ledgercheck.py`, `provenance.py`, plus the old tested alignment
primitives reduced to optional `export_ranges.py`: a net reduction of 16 Python scripts. The new gate
removes two stages (copy-range re-derivation and publication-time seed audit) and removes source
materialization from every historical build. It still runs three independent clean builds for a
promotion, now across eight images rather than two, so old engine-only promotion timings are not
a comparable performance baseline. Measured clean builds on this host: engine 18.516 s, renderer
14.672 s, drivers 2.500 s (35.688 s total), before full gate testing.

## Strict comparison

`ledgercheck.py --baseline build/refactor_baseline` reports zero per-function differences in verifier
status, RVA and size for all three suites, including non-strict rows: zero new UNPROVEN and no moved
locations. Numbers below are unchanged before -> after.

| Image | Strict functions | Strict bytes |
|---|---:|---:|
| Server.dll | 1,356 | 148,951 |
| Client.exe | 1,628 | 235,178 |
| d3d.ren 2.1 | 172 | 38,112 |
| soft.ren 2.1 | 126 | 15,392 |
| d3d SDK 24.2a | 150 | 34,880 |
| soft SDK 24.2a | 110 | 13,472 |
| softsnd.dll | 182 | 21,462 |
| ima.dll | 90 | 7,055 |

Intel generates hash-bearing destructor names; two identities change with include-path context.
The manifest already declares these by unique regex. The checker/ledger use those declarations for
identity while still requiring the same strict verifier status, RVA and size. engverify's bindings
and all code/relocation checks are unchanged. Unknown or ambiguous generated symbols are not normalized.

## Object-byte differences

258 compiled/library objects were compared to freshly rebuilt pre-migration objects, modulo COFF
timestamps. 171 are byte-identical; 87 differ. Every differing object has equal code/data sections
and symbol-resolved relocations (with only the manifest-declared generated-name aliases identified).
Those section comparisons diagnose differences; they do not count as strict proof.

- Server: `NetMgr.obj`, `serverde_impl.obj` (symbol-table order).
- Client: `de_file.obj`, `Packet.obj`, `serverde_impl.obj` (symbol-table order).
- d3d 2.1: 24 objects; soft 2.1: 23; d3d SDK: 17; soft SDK: 18. Intel records the actual include
  command in `.comment`; moving headers changes that record. Two d3d_particles destructor hashes
  also change. The full per-object list is in `build/private-workflow/object-differences.json` and
  `final-objects.log` (ignored diagnostics kept for the coordinator).
- Drivers: all 18 objects byte-identical modulo timestamps.

Equal-length private roots preserve the known VC5 symbol-order behavior. Two independent clean
builds exposed nondeterministic Intel destructor names and command records truncated inside the root
path (ICL 2.4 common_stuff). The first full gate test correctly refused raw JSON/object reproduction;
the kept probe is `build/private-workflow/repro-{0,1}.json`. The principled gate exception normalizes
only literal scratch-root strings/prefixes in `.comment`, COFF timestamps, and unique manifest-declared
generated names in COFF symbol/string tables and detailed JSON. Code, data, relocations, addresses,
symbol order, table sizes and every other metadata byte remain checked. A deliberate code-byte edit
is tested to refuse. No strict verifier or compiled object is altered by this comparison.

## Provenance, history and remaining scope

One provenance index retains pinned seed repository/commit/path/hash and extra bases for every
seed-derived file; references identify proving TUs/images without duplicating counts. Diff checks
the pinned base and shows current changes. Existing own-source ancestry remains explicitly mixed or
binary-guided with its original evidence header; uncertainty is retained. Export prepares optional
copy ranges and audits exported inserted/ordinary text; it is not an independently verified public
distribution. The full export check passed: 182 inserted entries, maximum seed run 8, zero runs >=10,
zero malformed entries, and zero flagged ordinary exported files.

The strict ledger is compact committed state. Generated detailed files still feed atlas/leverage.
Useful new experiments are tracked per suite/function with candidate text and reasoning. Fifteen
existing LOG/phase residue sections are referenced; five cheap input/frustum/specular/transform/
callback hypotheses were summarized from ignored final reports. Bulky artifacts remain ignored.

The same gate selects engine, renderer or driver functions and protects all eight images on
promotion, including shared-library effects. Ordinary TU files, bodies and private-header patches
are supported; cross-TU/shared-header changes and new TU/compiler flags still need integrator review.
The registry locates main-checkout oracles for asset-free private trees/worktrees. No source portability
work was attempted. Three Dynarray revisions remain necessary: released, patched game and renderer
inline-helper revisions have different code; identical supporting headers share `misc/common`.

Coordinator: review the source layout, ledger, ordinary-source gate and documented metadata exceptions,
then commit the migration. Reconstruction residue statuses are unchanged; use the retained LOG and
tracked hypotheses before another source/TU-context experiment.

## Final validation

Full agent self-test: 14 tests, 13 passed; one historical pending-RVA case skipped because its expected
RVA is already promoted. The renderer, SoftSnd and IMA ordinary-source dry runs each traversed fresh
baseline, all-eight-image candidate/no-regression checks, independent clean reproduction and publication
planning without publishing. The Intel code-byte corruption check refused as intended. Locks, stale
hash/private-header rules, rollback, concurrent-edit preservation and recovery passed.

A final CLI probe deliberately left Client detail partial while rebuilding only Server. It exposed
an initial ledger comparison against unbuilt images; this was fixed by limiting build-time checks and
updates to images actually rebuilt (promotion still checks all eight). The probe then passed and
preserved Client ledger rows. Both documented driver `--module` builds passed. Subsequent clean
engine/renderer/driver runs passed (16.532 / 13.968 / 2.453 s, 32.953 s total), followed by zero baseline
per-function differences, the same 87 metadata-only object differences, and a final fast self-test
(10 passed; four clean-build cases intentionally skipped in fast mode). Logs and checked return codes
are kept in `build/private-workflow/final-results.json` and its adjacent logs. The full self-test log
is `selftest-full.log`; optional export audit is `export-check.log`.

Files changed: all three suite build scripts and four manifests; existing agent tools and self-test;
new suite registry, ledger checker, provenance diff/export and export-range helper; ordinary migrated
sources/shared headers, provenance index, strict ledger and three compact history files; AGENTS,
WORKFLOW, README, the constitution's private-storage clause, historical pass notices, ignore/attribute
rules and this report. Removed files are inventoried above. engverify.py and build.py remain unchanged.

## Complete differing-object inventory

- **Server.dll**: NetMgr.obj, serverde_impl.obj.

- **Client.exe**: de_file.obj, Packet.obj, serverde_impl.obj.

- **d3d.ren**: 3d_ops.obj, appheaders_inl_o1.obj, common_draw.obj, common_init.obj, common_stuff.obj, counter.obj, d3d_clip.obj, d3d_clippoly.obj, d3d_draw.obj, d3d_drawqueues.obj, d3d_drawstate.obj, d3d_init.obj, d3d_lightadd.obj, d3d_objectqueues.obj, d3d_optimizedsurface.obj, d3d_particles.obj, d3d_surface.obj, d3d_texture.obj, drawmodel.obj, drawobjects.obj, drawsprite.obj, project_screen.obj, transform.obj, world_visibility.obj.

- **soft.ren**: 3d_ops.obj, common_draw.obj, common_init.obj, common_stuff.obj, counter.obj, d3d_surface.obj, drawmodel.obj, drawobjects.obj, drawsprite.obj, project_screen.obj, setupmodel.obj, soft_device.obj, soft_draw.obj, soft_objectqueues.obj, soft_polyraster.obj, soft_scanline.obj, soft_sky.obj, soft_stipple.obj, soft_stubs.obj, soft_texture.obj, transform_q.obj, transform_s.obj, world_visibility.obj.

- **d3d.ren@sdk24.2a**: 3d_ops.obj, appheaders_inl_o1.obj, common_draw.obj, common_init.obj, counter.obj, d3d_clip.obj, d3d_draw.obj, d3d_drawqueues.obj, d3d_drawstate.obj, d3d_init.obj, d3d_objectqueues.obj, d3d_optimizedsurface.obj, d3d_particles.obj, d3d_surface.obj, drawobjects.obj, project_screen.obj, transform.obj.

- **soft.ren@sdk24.2a**: 3d_ops.obj, common_draw.obj, common_init.obj, counter.obj, d3d_surface.obj, drawobjects.obj, project_screen.obj, soft_draw.obj, soft_objectqueues.obj, soft_polyraster.obj, soft_scanline.obj, soft_sky.obj, soft_stipple.obj, soft_stubs.obj, soft_texture.obj, transform_q.obj, transform_s.obj, world_visibility.obj.
