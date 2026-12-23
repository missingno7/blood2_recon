# Documentation

## Current pages

These describe the repository as it is now.

| Page | About |
|---|---|
| [architecture.md](architecture.md) | The programs, how they talk to each other, and where each part of the source is |
| [game_source.md](game_source.md) | The released game code and the corrections that the shipped programs prove |
| [toolchain.md](toolchain.md) | The compilers, SDKs and settings of the original build |
| [provenance.md](provenance.md) | The original files used for comparison, with hashes |
| [licensing.md](licensing.md) | Where each part comes from and under which terms |
| [STATUS.md](STATUS.md), [cleanup_status.md](cleanup_status.md) | What is proven, what is done, what is open |
| [historical_build.md](historical_build.md) | How to build all programs, and how close each file is to the original |
| [whole_image.md](restoration/audits/whole_image.md), [linked_programs.md](restoration/audits/linked_programs.md) | The linked programs compared with the originals, byte by byte |
| [CAMPAIGN.md](restoration/CAMPAIGN.md), [source_inventory.md](restoration/source_inventory.md) | The work on names, types and readability, and the evidence it uses |
| [open_functions.md](../recon/knowledge/compiler/open_functions.md) | Record of the last functions that resisted, and what was tried on each |
| [original_defects.md](../recon/knowledge/original_defects.md) | Faults of the original programs that the matching source keeps |
| [header_consolidation.md](header_consolidation.md), [source_tree_migration.md](source_tree_migration.md) | How the source tree and its headers were put in order |
| [behaviour](behaviour) | Detailed descriptions of how the original game behaves |
| [renderer_closure.md](renderer_closure.md), [renderer_modern_interface.md](renderer_modern_interface.md) | How the Direct3D renderer works, and a proposed interface for a modern one |
| [portability.md](portability.md) | What a 64-bit port has to change |

For work on the matching itself:

| Page | About |
|---|---|
| [GOALS.md](GOALS.md) | Goals and rules |
| [QUICKSTART.md](QUICKSTART.md), [WORKFLOW.md](WORKFLOW.md) | How to try a change and get it accepted |
| [CORRECTIONS.md](CORRECTIONS.md) | How to correct an earlier wrong claim |
| [compiler_knowledge.md](compiler_knowledge.md), [vc5_compiler_reference.md](vc5_compiler_reference.md), [vc5_phase_model.md](vc5_phase_model.md) | How the old compilers choose their code |

## Archive

Everything else is a record of its date. It is kept because it holds evidence and failed attempts that would otherwise be repeated.
Paths in it can be out of date, and many links go to private working files that were never published.

- `experiments`, `header_chain`, `seed_pass`: reports of single rounds of work, most of them written by AI agents
- `external_material_survey.md`, `online_projects_survey.md`, `debug_artifact_search.md`, `source_leads.md`,
  `toolchain_acquisition_log.md`: searches of October 2026 for related sources, debug builds and tools
- `sibling_*.md`, `kiss_dreamcast.md`, `suddenattack_johnson.md`: what related LithTech games show about this one
- `STRATEGY.md`, `*_audit.md`, `*_pass.md`, `consolidation_report.md`, `process_efficiency_2026-12-01.md`,
  `PRIVATE_WORKFLOW_MIGRATION.md`: earlier plans and reviews of the process
- `object_residue.md`, `vc5_codegen_map.md`: earlier notes on code generation, now in `recon/knowledge/compiler`
