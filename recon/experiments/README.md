# Active evidence

Worker results/handoffs are immutable files under `recon/results/`. Queries derive HOT state from
those receipts, compact WARM facts under `recon/knowledge/`, and accepted `recon/state/*.tsv`.
Workers never append shared JSONL or LOG. Candidate text is stored only as small bodies or
hash-checked replacement patches; scratch materializations and compiler output stay in build/.

`consolidation-migration.json` pins every retired journal/receipt to its exact Git archive blob.
Full unique evidence can be read with `git show <revision>:<path>`. LOG and phase docs are frozen
COLD history, referenced progressively. `context.py gc` previews archive-proven collection;
only the coordinator applies it. Uncommitted unique or proof-referenced evidence is retained.

The process experiment and its measured limitations are in
[consolidation report](../../docs/consolidation_report.md); immutable reconstruction hypotheses,
including the unsafe Huffman region control and its resumable handoff, are in `recon/results/`.
