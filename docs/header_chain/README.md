# Header-chain recovery: lane reports (archive)

Experimental lanes reconstructing the genuine bdefs.h -> dsys/de_memory platform header chain (owner priority
2026-10-18). The lane states live on local experiment branches/worktrees (not pushed); these reports are the tracked
record. Links inside them to `candidates/...` refer to the lane worktree's gitignored scratch. Only what passed the
promotion gate is canonical.

| Report | Lane / branch (commit) | Content |
|---|---|---|
| header_chain.md | header-chain-04 (38d16773) | C04 genuine bdefs -> dsys/de_memory chain; per-image id differentials |
| header_chain_mgr.md | hc-mgr (989fb79e) | manager-header port, checkpoints 00..26a |
| header_chain_col.md | hc-col (7ba1fd4d) | collision TU recoveries |
| header_chain_comb.md | hc-comb (3518dacd) | combined state |
| header_chain_r1..r7.md | hc-r1..r7 | seven TU recovery lanes on the combined state |
| header_chain_merge.md | hc-merge (d8fc989f) | Mbest merge: 39 gains / 41 losses vs canonical; exact losses per TU |
| header_chain_pk2.md | hc-pk2 (on d8fc989f) | packet/message family round 2: +3 recoveries, exact deciding relations |
| header_chain_zero.md | hc-zero (0b16fcff) | zero-loss package search; pkg4 promoted in f7f9da15 (de_memory/dsys layer, ci_FitPolyGrid) |
| header_chain_zero2.md | hc-zero2 (f7f9da15) | near-zero frontier; no gain package; neutral NetMgr/Huffman part promoted in b5fb4c79 |
| header_chain_ra08.md | hc-ra08 (b5fb4c79) | exact inline clone-history model of the CMoArray order relation (KB VC5-RA-08) |
