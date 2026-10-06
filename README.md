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
```

`scripts/mktree.py make --series b2_21` materialises pristine source + patches into `build/src/b2_21`;
`scripts/build.py` builds one project/configuration with a chosen historical toolchain.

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
