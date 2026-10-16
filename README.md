# Blood II: The Chosen — build reconstruction

Matching reconstruction of the Blood II (Monolith, 1998–99) build from surviving original material:
retail binaries, official patches, the official Blood II source release, tools, and the Nightmare
Levels addon, as the verified basis for a native SDL3 port ([`docs/GOALS.md`](docs/GOALS.md)). Status and findings: [`docs/STATUS.md`](docs/STATUS.md); toolchain evidence:
[`docs/toolchain.md`](docs/toolchain.md); evidence provenance: [`docs/provenance.md`](docs/provenance.md);
external material: [`docs/external_material_survey.md`](docs/external_material_survey.md).

## What is in this private repository

- **Private working repository:** normal reconstructed source, including source-derived headers and
  seeded ancestry with a pinned provenance index. Retail game data, disc images, toolchains and
  auto-generated build output remain external. Oracle material is expected under
  `assets/` (see `docs/provenance.md` for the expected layout and hashes); toolchains under `C:\tools`
  (`docs/toolchain.md`).
- **Included:** ordinary reconstructed source, its provenance index, accepted per-image state and immutable experiment
  history; scripts, curated classification (`analysis/components.json`), the external-material
  record (`analysis/external_material.json`), documentation, and reconstruction changes as
  evidence-annotated patches against the released source (`recon/patches/<series>/`).

## Regenerating the generated artifacts

```
python scripts/inventory.py      # oracle/manifests/*, analysis/pe_metadata.json, oracle/extracted/*
python scripts/components.py     # docs/component_inventory.md
python scripts/measure.py        # build all source-available targets -> analysis/match_status.json
python scripts/debt.py           # analysis/reconstruction_debt.json, docs/reconstruction_debt.md
python scripts/engine_inventory.py  # analysis/engine_functions.json, docs/engine_function_inventory.md (no-source modules)
python scripts/build_engine.py     # compile recon/engine TUs, strict-verify -> analysis/engine_recon_status.json
python scripts/errnames.py         # RETURN_ERROR original names -> analysis/engine_errnames.json
python scripts/atlas.py            # analysis/atlas.json, docs/atlas.md (reconstruction atlas)
python scripts/seedsweep.py --seed avp2 --module Client.exe --module Server.dll
python scripts/leverage.py --top 40 # analysis/leverage.json, docs/leverage.md
python scripts/build_drivers.py     # compile and strictly verify sound/music drivers
python scripts/build_renderer.py    # compile and strictly verify renderer TUs
python scripts/deltaclass.py pe:assets/b2.1/Server.dll:0x13ab pe:assets/b2.1/Client.exe:0x14d0
python scripts/deltacalib.py [--min-size N] [--exclude-ifdef] # raw and filtered cross-module calibration
python scripts/ledgercheck.py --baseline build/refactor_baseline # per-function migration check
python scripts/provenance.py diff recon/engine/DE/win/bindmgr.cpp # current vs pinned base
```

`analysis/atlas_corrections.json` is reviewed evidence and is committed; the atlas JSON and Markdown
are regenerated from it along with the inventory, strict status and sibling evidence. The
`deltaclass.py` example compares strict `bm_BindModule` copies without changing strict status.
`deltacalib.py` prints a fresh same-source positive / nearest-size negative calibration. Seed sweeps
need their source snapshot, historical toolchain and SDK includes under the paths described
in the script headers; `--recompile` rebuilds cached seed objects.

Dreamcast evidence regeneration (retail disc image stays under ignored `assets/`):

```
python scripts/gdrom.py extract "<cue>" build/candidates/kiss_dc/fs
python scripts/shsyms.py
python scripts/kiss_dc.py [--report] # analysis/kiss_dc_evidence.json
```

Compiler knowledge: `docs/compiler_knowledge.md` (rules in `recon/knowledge/compiler/`, retrieval via
`python scripts/agent/context.py hints FUNC`); portable VC5 reference: `docs/vc5_compiler_reference.md`.

`python scripts/iclidioms.py FILE [FILE...]` counts Intel compiler code-generation idioms in PE images
or COFF objects. Engine function work uses `scripts/agent/` in scratch copies:

```
python scripts/agent/context.py --tu NAME
python scripts/agent/context.py FUNC --more --diff --seed
python scripts/agent/search.py FUNC candidates/me/a.cpp candidates/me/b.cpp
python scripts/agent/promote.py --tu NAME candidates/me/a.cpp
python scripts/agent/promote.py --recover
python scripts/agent/test_agent_tools.py [--fast]
```

Generated scratch output stays under ignored `build/`; transient `analysis/` reports are listed
explicitly in `.gitignore`. Checked-in evidence inputs, including seed-pass JSON and
`analysis/atlas_corrections.json`, remain tracked. `candidates/` and legacy `experiments/` remain scratch-only; useful experiment records are tracked
under `recon/results/`; compact facts replace retired histories under `recon/knowledge/`.

`scripts/mktree.py make --series b2_21` materialises pristine source + patches into `build/src/b2_21`;
`scripts/build.py` builds one project/configuration with a chosen historical toolchain.

`recon/libs/barelist/BareList.cpp` replaces the released BareList archive in normal
CShell/Object measurement builds. It is compiled with VC5 SP3; the authentic archive stays
a read-only comparison oracle. This closes source for five library methods without adding
engine/renderer/driver ledger claims.

## Reconstruction workflow

Read [AGENTS.md](AGENTS.md) and [docs/WORKFLOW.md](docs/WORKFLOW.md). All three historical suites build
directly from ordinary source; full builds regenerate accepted per-image state. Engine, four
renderer images (including SDK oracles), and both drivers share the same scratch/search/promotion gate.
Promotion protects all eight images and proves a clean rebuild before journaled source/state publication.
The coordinator reviews and commits. Public copy-range export and its audit are optional tooling.

The engine/renderer/driver suites compile and verify object files. Linking complete runtime
executables/DLLs, recovering first-party resources and validating gameplay are separate closure
steps; an all-eight promotion alone does not establish a runnable game.

```powershell
python scripts/agent/context.py FUNC --suite engine --body --diff --history
python scripts/agent/search.py FUNC candidates/me/file.cpp --suite engine
python scripts/agent/promote.py FUNC candidates/me/file.cpp --suite engine
python scripts/agent/promote.py --recover
python scripts/agent/test_agent_tools.py
```

The suite registry can locate ignored oracle images in the main checkout when using a Git worktree;
set BLOOD2_ORACLE_ROOT explicitly when needed. Historical include order and compiler flags are evidence,
not formatting preferences. See WORKFLOW.md for source candidates, private headers, neutral maintenance,
rollback, the ledger, and provenance diff/export.
