# Cross-project experiments, 2026-10-18

Archived reports of four Codex experiment lanes (candidates/xp-*, gitignored scratch) run to check the
compiler/linker findings transferred from the sibling project blupi_recon (Speedy Blupi 1, same VC5 SP3
c1xx/c2 and LINK 5.10.7303; read-only source: blupi_recon scratch/sol-xfer/blood2-kb.patch). Only the
reports, compact measurements and the lane tools are kept here; large build trees stay in scratch.
The KB rules (recon/knowledge/compiler/vc5.json) and docs/compiler_knowledge.md cite these files.

| Lane | Question | Falsifier result |
|---|---|---|
| xp-link | host CRT vs linker build for import / ICF / Rich order | fired: historical MSVCRT restores oracle import order (VC5-LNK-01) |
| xp-reset | per-function c2 resets vs persistent generated ids | did not fire: resets hold, ids persist, all byte changes key-mapped (VC5-RA-13, RA-08) |
| xp-pch | /YX and RTM-c1xx hybrid as a scalar front-end shift | fired: /YX front-end delta 0, back-end cursor shift; hybrid +316 vs +298 (VC5-CTX-06, FLG-02) |
| xp-model | allocator / scheduler model transfer | did not fire: allocator 13/13; scheduler unreachable under CShell (VC5-RA-07, RA-11) |
