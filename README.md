# Blood II: The Chosen — build reconstruction

Matching reconstruction of the Blood II (Monolith, 1998–99) build from surviving original material:
retail binaries, official patches, the official Blood II source release, tools, and the Nightmare
Levels addon, as the verified basis for a native SDL3 port ([`docs/GOALS.md`](docs/GOALS.md)). Status and findings: [`docs/STATUS.md`](docs/STATUS.md); toolchain evidence:
[`docs/toolchain.md`](docs/toolchain.md); evidence provenance: [`docs/provenance.md`](docs/provenance.md);
external material: [`docs/external_material_survey.md`](docs/external_material_survey.md).

## What is (not) in this repository

- **Not included:** retail game data, disc images, the released Blood II source (its EULA forbids
  redistribution), toolchains, and anything auto-generated. Oracle material is expected under
  `assets/` (see `docs/provenance.md` for the expected layout and hashes); toolchains under `C:\tools`
  (`docs/toolchain.md`).
- **Included:** scripts, curated classification (`analysis/components.json`), the external-material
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
python scripts/seedtext_audit.py --edits # audit inserted text in recon/seeded/*/edits.json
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

`python scripts/iclidioms.py FILE [FILE...]` counts Intel compiler code-generation idioms in PE images
or COFF objects. Engine function work uses `scripts/agent/` in scratch copies:

```
python scripts/agent/context.py FUNC --body --diff --seed
python scripts/agent/search.py FUNC candidates/me/a.cpp candidates/me/b.cpp
python scripts/agent/promote.py FUNC candidates/me/a.cpp --verify-only
python scripts/agent/promote.py --recover
python scripts/agent/test_agent_tools.py [--fast]
```

Generated scratch output stays under ignored `build/`; transient `analysis/` reports are listed
explicitly in `.gitignore`. Checked-in evidence inputs, including seed-pass JSON and
`analysis/atlas_corrections.json`, remain tracked. `candidates/` and `experiments/` remain ignored
scratch/history because they may contain seed-derived text.

`scripts/mktree.py make --series b2_21` materialises pristine source + patches into `build/src/b2_21`;
`scripts/build.py` builds one project/configuration with a chosen historical toolchain.

## Licence hygiene and audits

Licence hygiene for seeded units is checked with `python scripts/seedtext_audit.py --edits`. Inserted
text is our own: isolated lines that also occur in a seed tree are acceptable, while a contiguous run
of 10 or more substantive seed-matching lines is flagged. Matches to a unit's own base file are listed
separately as informational missed copy-range opportunities.

## Agent workflow

Parallel function-level work on the engine reconstruction ("many cheap agents, one strict gate";
contract: [`AGENTS.md`](AGENTS.md), design: [`docs/agent_workflow.md`](docs/agent_workflow.md)):

```
python scripts/agent/context.py HNode::Load --body --diff --seed   # function-sized context packet
python scripts/agent/search.py HNode::Load candidates/me/a.cpp candidates/me/b.cpp   # scratch only
python scripts/agent/promote.py HNode::Load candidates/me/a.cpp --verify-only        # strict gate
python scripts/agent/promote.py --recover                            # after an interrupted promotion
python scripts/agent/test_agent_tools.py [--fast]                     # self-test (scratch only)
```

Searches build private scratch copies of the engine tree (both Server.dll and Client.exe, full-module
engverify verification); only `promote.py` publishes, under one lock, with a rollback journal.
`candidates/` and `experiments/` (history) are git-ignored.
