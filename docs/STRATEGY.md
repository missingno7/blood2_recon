# Matching strategy (living record)

Coordinator-owned; updated when a discovery changes priorities, not after every promotion. Strict state is only
`recon/state/*.tsv` (`python scripts/agent/context.py status --apply` -> docs/STRICT_STATUS.md); this file records
why work is ordered as it is. Evidence lives in `docs/experiments/` and the knowledge base (`recon/knowledge/`).

## Frontier (2026-10-31)

- Strict share of first-party code bytes (lane sonnet-missing, engine_functions.json extents vs rows): Client.exe
  75.7 %, Server.dll 92.7 %, d3d.ren 68.1 %, softsnd.dll 100 %, ima.dll 91.9 %.
- Code with no source row at all is negligible: 758 B in 22 static-init stubs / inline copies
  (docs/experiments/2026-10-31-campaign/lanes/sonnet-missing.json). The remaining work is non-strict rows, plus the
  incomplete d3d.ren model block (10 written-unproven rows, 24 KB of native code beyond their extents).
- `python -B scripts/agent/census.py` (~15 s, no build) classifies all non-strict rows and their residual families.

## Blocker families (largest first)

| Family | Size | Evidence | Lever |
|---|---|---|---|
| Client /O2 residue on bodies strict in Server.dll | 52 rows / 46.7 KB | census `other_image_strict`; lane opus-o2ctx | per-image original context (VC5-CTX-08); exit spelling at /O2 (VC5-CTL-03); /O2 inline structure |
| d3d.ren model block (incomplete source) | 10 rows, 24 KB missing | gaps.json group B1 | complete the bodies; -Qip inline/unit shape (ICL rules) |
| Front-end key order from TU context | e.g. clientde_impl_sys 10 rows | lane sol-cis: regional +1739/+3728 diagnostic closes all ten | genuine bdefs -> StdLith closure (+5/-1 so far); TU boundary vs mid-file include open |
| Packet writers (s_client / S_Net / C_Util) | ~12 rows / 17 KB | native keeps a second out-of-line CPacket::WriteType copy (0x491d0) | inline decision / CPacket interface form |
| LMessage FL readers, sound subsystem | 7 + 9 rows | equal-cost screen: readers closed for context | source form; Miles/CPacket API forms |

## Established insights (2026-10-31)

- 11 of 13 shared engine TUs preprocess to identical Client/Server text today, yet rows are strict at disjoint
  count windows per image: the original builds had per-image declaration context. No shared edit can fix both;
  only genuine image-specific content can (VC5-CTX-08).
- /O1 merges exits, /O2 duplicates epilogue + destructor tails per `return`; guard spelling is invisible to the
  Server copy (VC5-CTL-03 micro).
- In Client-only residues of Server-strict bodies, stack-slot differences follow id-dependent register ties: count
  probe first, do not edit local declarations (VC5-RA-11 not_when).

## Failed or exhausted (do not repeat without new evidence)

- One uniform declaration count for all ten cis color rows (empty intersection over K = 0..65535).
- dsys ClientGlob block added Client-only after bdefs.h as the per-image content (+5/-4).
- Genuine StdLith closure alone for clientde_impl_sys (loses cis_CreateColor).
- Alternate c2 builds (VC5-FLG-07); RTM c1xx only as an id oracle, never as a build choice.
- Terra lanes on open-ended investigations return after minutes with triage only (Hercules and here); use Terra
  for well-scoped checks.

## Workstreams (next)

1. Genuine per-image context for the 52 Server-strict Client rows: RotateWorldModel (+15..17 FE ids, Shogo debug
   body content), the A1 rows' Client windows intersected with docs/header_chain/.
2. clientde_impl_sys: TU boundary vs mid-file include (sol-cis follow-up).
3. d3d.ren model block and retail code-differs units (ICL).
4. Packet writer inline decision; sound subsystem; LMessage readers.
5. Integration hygiene: 13 engine and ~52 renderer NOT_LINKED declarations (lanes codex-engunloc / codex-renunloc)
   wait for a manifest-maintenance promotion path.
