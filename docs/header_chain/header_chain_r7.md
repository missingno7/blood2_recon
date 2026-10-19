# hc-r7 small context / retention recovery

OURS: experimental analysis and source-placement interpretations. Starting commit:
`3518dacd96a343d67daf448db9c3296cea7fd1f1`. Work performed only in
`D:/Prog/blood2_recon_wt_r7`; no promotion, accepted-state publication, commit or
shared-header edit. Shipping binaries remain read-only oracles.

**Lane complete:** all three canonical strict rows lost from the assigned objects
are restored. All four combined-state gains are retained. The final lane has
127 strict rows versus 124 at start and 123 in the requested canonical snapshot.
The complete combined tree still has 70 inherited canonical strict-row failures
outside this lane; it is not ready for publication against the full canonical gate.

## Winner and source evidence

* `recon/engine/DE/Shared/dstream.cpp`: replace the unused `server_de.h` context
  stand-in with `<string.h>`. The former include was explicitly labelled a
  reconstruction hypothesis in the source. The AVP2-Reconstructed
  `src/shared/genltstream.cpp` descendant includes the string header and stream
  interface. The LT1 include placement remains uncertain. No method body changes.
* `recon/engine/units/clientde_impl_sys/clientde_impl_sys.cpp`: remove the complete
  accumulated "Prototypes for native-order definitions" block. Retain the two
  buffer-deletion prototypes needed before first use. The other declarations in
  the block duplicate earlier reconstruction fragments or precede definitions
  that already occur before use. No statement, function definition order, type
  layout, call form or shared header changes.
* `Huffman.cpp` and `streamsim.cpp`: source unchanged; retention checked in both
  images. `BOOL bRet` and the recursive success arm in `HNode::Load` remain intact.

Patch: [rec.patch](../candidates/hc-r7/rec.patch), generated with
`git diff 3518dacd`. No `header.patch`: there is no retained shared-header proposal.
Source winners: [DStream](../candidates/hc-r7/dstream-winner.cpp) and
[surface declarations](../candidates/hc-r7/cis-decl-cleanup.cpp).

## Per-row recovery and retention

`E` = EXACT_MATCH, `U` = UNPROVEN. All extents are bytes. The extent column is
canonical / starting / final. Diff columns are starting -> final unmasked byte
counts, followed by the starting first difference. Full image verification,
including target bindings, establishes `E`; the byte distances alone do not.

| image | row | native RVA | canonical -> start -> final | extent C/S/F | differing bytes; first difference |
|---|---|---:|---|---:|---|
| Client.exe | `DStream::ReadString` | 0x21350 | E -> U -> E | 256/256/256 | 1 -> 0; +0xe9 -> none |
| Server.dll | `DStream::ReadString` | 0xa7bc | E -> U -> E | 180/180/180 | 1 -> 0; +0xa8 -> none |
| Client.exe | `cis_BackupSurface` | 0xde60 | E -> U -> E | 192/192/192 | 2 -> 0; +0x23 -> none (second byte +0x2a) |
| Client.exe | `HNode::Load` | 0x274f0 | U -> E -> E | 176/192/192 | 0 -> 0; none |
| Server.dll | `HNode::Load` | 0xe3b5 | U -> E -> E | 133/135/135 | 0 -> 0; none |
| Client.exe | `PopSmallest` | 0x27bf0 | U -> E -> E | 272/272/272 | 0 -> 0; none |
| Server.dll | `PopSmallest` | 0xe7f9 | E -> E -> E | 78/78/78 | 0 -> 0; none |
| Client.exe | `SSMemStream::Write` | 0x64040 | U -> E -> E | 288/288/288 | 0 -> 0; none |
| Server.dll | `SSMemStream::Write` | 0x2950a | E -> E -> E | 53/53/53 | 0 -> 0; none |

The complete [157-row table](../candidates/hc-r7/per-row.tsv) includes exact
decorated symbols, all emitted/anchored lane rows, statuses, RVAs, extents and
starting/final first differences. The [JSON copy](../candidates/hc-r7/per-row.json)
preserves nulls explicitly. Every canonical strict lane row survives at the same
RVA, extent and strict class; every starting strict lane row survives.

| object / image | canonical strict rows / RVAs | starting | final | final gains / losses vs canonical |
|---|---:|---:|---:|---:|
| Huffman / Client | 16/16 | 18/18 | 18/18 | +2/-0 |
| Huffman / Server | 22/22 | 23/23 | 23/23 | +1/-0 |
| clientde_impl_sys / Client | 35/35 | 34/34 | 35/35 | +0/-0 |
| dstream / Client | 2/2 | 1/1 | 2/2 | +0/-0 |
| dstream / Server | 2/2 | 1/1 | 2/2 | +0/-0 |
| streamsim / Client | 21/20 | 22/21 | 22/21 | +1/-0 |
| streamsim / Server | 25/24 | 25/24 | 25/24 | +0/-0 |

## Exact compiler relations

The starting relations are pinned in `docs/header_chain_comb_data.json`.
Fresh complete-TU captures and key replays are under `build/c2trace/cap/r7-*`.
The [compact relation record](../candidates/hc-r7/relations.json) names every
measured event. Captured target code, relocation masks and named relocation
targets exactly equal the final full-build objects. No forced compiler decisions
or count probes were used for the winner.

Let `F(id) = (id XOR (id >> 16)) & 0xffff`. Native order requires `A < B` in each
row below. Event numbers are local to their capture.

| row | deciding recipe | starting IDs -> final IDs | starting keys A/B -> final keys A/B | measured final events |
|---|---|---|---|---|
| ReadString / Client | A=`0x10000 \| F(pStr)`, B=`0x10000 \| (0x135 XOR F(len))` | 31555/31559 -> 30752/30756 (-803) | 0x17b43/0x17a72 -> 0x17820/0x17911 | 45/46/47, 89/90/91 |
| ReadString / Server | same recipe | 31546/31550 -> 30743/30747 (-803) | 0x17b3a/0x17a0b -> 0x17817/0x1792e | 45/46/47, 89/90/91 |
| BackupSurface / Client | A=`0x1010000 \| (0x155 XOR F(pSurface))`, B=`0x1010000 \| (0x151 XOR F(pSurface))` | 33385 -> 33198 (-187) | 0x101833c/0x1018338 -> 0x10180fb/0x10180ff | 7707/7709/7715/7719 |

The surface result also satisfies the ledger's required folded-ID bit `0x4`.
These ID changes are consequences of removing whole unsupported/redundant source
contexts, measured after source selection. They are not declaration-count
targets or selected padding windows. The positive K samples in the old ledger
are bounded diagnostic samples; the actual negative shifts are checked by the
exact recipes and fresh native verification.

## Tested families and falsifiers

Predictions were recorded in [hypotheses.json](../candidates/hc-r7/hypotheses.json).
Object-local checks use the unchanged `engverify` implementation and remain
exploratory until the all-eight build.

| family | prediction and falsifier | observed result / disposition |
|---|---|---|
| DStream lean real dependency | Stream/string include family should restore native SIB order; either remaining ReadString residue or a WriteString strict loss rejects it. | Both ReadString rows gained, both WriteString rows retained; accepted as lane winner after all-eight confirmation. |
| Surface backup-before-restore order | AVP2/Jupiter definition order may restore allocator multiply order; residue or any strict peer loss rejects it. | Same two bytes at +0x23/+0x2a; 34 strict peers retained, no gain. Falsified; not retained or repeated. |
| Surface redundant-prototype removal | Remove the whole duplicated fragment block while keeping required forward declarations; compile failure, remaining allocator residue or strict loss rejects it. | 34 -> 35 strict locally, zero losses; all-eight confirmation passes versus start. Retained. |
| Full LT1 client manager dependency | Existing full manager can replace this TU's opaque view, following ancestor inclusion; compatibility failure or strict loss rejects a usable local candidate. | Initial unresolved include path; corrected relative path reaches the manager but its server-manager closure cannot resolve packet.h under this TU's current include list. Compile-blocked; no match claim, source change or shared-header proposal retained. This does not falsify manager ancestry. |

Trial results and compiler logs are in
[trials](../candidates/hc-r7/trials). The only complete retained source family is
the two TU-local edits above. The larger descendant ReadString statement form was
inspected but not compiled or selected: the lean include change already closes
the unchanged LT1 bodies.

## All-eight builds and protection checks

All commands used an explicit `--root D:/Prog/blood2_recon_wt_r7`, serially, through
[measure.py](../candidates/hc-r7/measure.py). These builds regenerate diagnostic
`analysis/*status.json` only; accepted `recon/state/*.tsv` files remain unchanged.

The first driver attempt failed because library include directories are joined
directly to the worktree root and its ignored evidence directories were absent.
Read-only header copies from the combined worktree populated local
`build/src/b2_21/AppHeaders` and
`build/engine_evidence/os_ltdev/image/appheaders`. The failed attempt is retained
as `candidates/hc-r7/start`; it contributes no all-eight result. The subsequent
baseline and final engine/renderer/driver builds all return zero. Flags,
manifests and verification are unchanged.
The intermediate `recovered` run has the same executable source changes; a final
line-ending audit corrected six newly inserted CRLF comment lines in the
otherwise LF DStream source, then all eight images were rebuilt as `final`.
The surface source retains its original CRLF style; Huffman and streamsim retain
their original LF and CRLF styles respectively.
The complete final all-eight status reproduces `recovered` after the existing
generated-name normalization. The patch passes reverse-apply checking, and its
source identities equal the final build's source-hash snapshot.

| image | canonical rows / RVAs / bytes | starting rows / RVAs / bytes | final rows / RVAs / bytes | final row delta vs start |
|---|---:|---:|---:|---:|
| Server.dll | 1650/1485/176554 | 1632/1467/171735 | 1633/1468/171915 | +1/-0 |
| Client.exe | 2239/2089/333034 | 2215/2069/317898 | 2217/2071/318346 | +2/-0 |
| d3d.ren | 350/281/169712 | 352/282/179168 | 352/282/179168 | +0/-0 |
| soft.ren | 154/148/29504 | 154/148/29504 | 154/148/29504 | +0/-0 |
| d3d.ren@sdk24.2a | 247/229/74192 | 247/229/74192 | 247/229/74192 | +0/-0 |
| soft.ren@sdk24.2a | 139/135/25952 | 139/135/25952 | 139/135/25952 | +0/-0 |
| softsnd.dll | 182/176/21254 | 182/176/21254 | 182/176/21254 | +0/-0 |
| ima.dll | 90/80/6895 | 90/80/6895 | 90/80/6895 | +0/-0 |

Bytes are deduplicated by native RVA within each image; rows remain individually
protected. The requested canonical reference is
`D:/Prog/blood2_recon_wt_comb/candidates/hc-comb/canonical/all-status.json`.
Its renderer counts predate the inherited `da58e338` merge gains; those two d3d
strict rows are already present at lane start and remain protected. The audit
also compares final output with this worktree's current accepted strict state.

Experimental protection check versus start: **PASS**. All 5,011 starting strict
rows retain their strict rank, RVA and extent. All 61 previously fully verified
vtables retain their locations and complete slot facts; ten more become fully
verified (DosFileStream, RezFileStream, DStream, SSFile, SSMemStream in each engine
image). NOT_LINKED / IGNORED facts, object inventories and conflict sets are
protected; no new conflict or failure. All six non-engine images have identical
full status details after only the repository's existing unique generated-symbol
normalization. Raw hdrimpact output retains the generated-name spelling changes.

Experimental check versus requested canonical: **REFUSE whole-tree publication**,
with 70 inherited strict-row failures and five inherited vtable failures outside
this lane. Within the four assigned objects: **zero canonical failures**, four
retained gains. The 70 strict failures also occur against current accepted state.
No failure is waived; promotion was forbidden and was not run. The lane build and
audit are experimental evidence, not a three-round promotion receipt.

Artifacts:

* [baseline builds/statuses](../candidates/hc-r7/baseline)
* [final builds/statuses](../candidates/hc-r7/final)
* [hdrimpact versus start](../candidates/hc-r7/final/vs-start.txt) and
  [versus canonical](../candidates/hc-r7/final/vs-canonical.txt), with adjacent JSONs
* [protection audit](../candidates/hc-r7/audit.json) and
  [audit implementation](../candidates/hc-r7/audit.py)
* Immutable returned-region receipts:
  [DStream](../recon/results/20261018T183650112804Z-hc-r7-af919bacd9ae.json) and
  [clientde_impl_sys](../recon/results/20261018T183650254602Z-hc-r7-c4e58c6d3841.json)
* [delivery hashes and patch checks](../candidates/hc-r7/delivery.json)

## Remaining non-strict observations and TU diagnoses

There are **no remaining lost canonical lane rows**, so no unsatisfied loss
relation remains for this owner. DStream closes completely in both images.
Huffman and streamsim retain all strict rows and their combined-state gains.
The surface TU returns to all 35 canonical strict rows; its older non-strict
bodies are not claimed as recovered.

The prototype cleanup changes six already non-strict surface residuals. Each
retains its starting extent and non-strict status. Distances are guidance only:

| surface function | extent | differing bytes start -> final | first difference start -> final |
|---|---:|---:|---|
| cis_DrawSurfaceSolidColor | 272 | 158 -> 86 | +0x4f -> +0x4f |
| cis_FillRect | 624 | 383 -> 443 | +0x7 -> +0x7 |
| cis_InternalBitmapToSurface | 544 | 117 -> 120 | +0xf6 -> +0xf6 |
| cis_OptimizeSurface | 224 | 95 -> 43 | +0x5b -> +0x6e |
| cis_RestoreSurface | 512 | 112 -> 50 | +0x16d -> +0x16d |
| cis_TransformSurfaceToSurfaceTransparent | 208 | 104 -> 105 | +0x4f -> +0x4f |

These are code-generation side effects of real context removal; improvements
create no strict credit, and worsened non-strict distances are reported. Exact
symbols and the remaining unchanged non-strict first differences are in the
157-row table. Broader surface-body reconstruction needs new body/call-form
evidence and is not necessary to recover this lane's canonical losses.

Header proposals: **none**. The coordinator can reconcile this patch without any
shared-header merge. Integrate the two source edits together with other lanes,
then use the unchanged full canonical protection gate.
