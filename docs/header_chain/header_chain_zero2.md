# hc-zero2: pkg4-relative frontier handoff

**No package qualifies.** Canonical is `f7f9da1540b89d1f7064c7d32362650d775eead4`. All ordinary worktree sources remain byte-for-byte canonical. No commit, push or promotion was run. No `pkgN` directory is presented as a winner.

The requested frontier was replayed in private source roots and remeasured using the unchanged normal engine, renderer and driver builders. Each complete experiment contains its source hashes, archived ordinary objects, build logs, full statuses, completeness check, native distances and canonical comparison. Only EXACT_MATCH and FUNCTION_MATCH_STRICT count. Strict rank/RVA/size/owner, NOT_LINKED/IGNORED status and extents, NOT_LINKED_UNCONFIRMED changes, verified vtables and conflicts were checked separately.

[All-eight measurements](../candidates/hc-zero2/all-eight-measurements.json); [exact lost rows and first differences](../candidates/hc-zero2/loss-diagnoses.json); [every non-strict change](../candidates/hc-zero2/non-strict-differences.json).

| Experiment | Complete eight | C gains/losses | S gains/losses | Strict failures | Protected | Vtables | Conflicts |
|---|---|---:|---:|---:|---:|---:|---:|
| ClientPlatformCommon | True | +0/-1 | +0/-0 | 1 | 0 | 0 | 0 |
| CommonContextCleanup | True | +0/-1 | +0/-2 | 3 | 0 | 0 | 0 |
| CUtilRecoveryOnly | True | +0/-0 | +0/-0 | 0 | 0 | 0 | 0 |
| HuffmanLayer | True | +1/-6 | +0/-0 | 6 | 1 | 0 | 0 |
| MemoryMove | True | +1/-5 | +0/-2 | 7 | 0 | 0 | 0 |
| MessageOrder | True | +0/-1 | +0/-0 | 1 | 0 | 0 | 0 |
| MoveStatePair | True | +0/-0 | +0/-3 | 3 | 2 | 0 | 0 |
| NeutralRecoveryControl | True | +0/-0 | +0/-0 | 0 | 0 | 0 | 0 |
| SoundFileR7 | True | +0/-6 | +0/-0 | 6 | 0 | 1 | 0 |
| U-08-l4d | True | +0/-0 | +0/-3 | 3 | 2 | 0 | 0 |
| U-09-l4e | True | +1/-6 | +0/-0 | 6 | 1 | 0 | 0 |

C/S mean Client.exe/Server.dll. Protected counts are extent/status changes, not merely status losses. The six renderer/driver images have zero gains, losses, protected changes, vtable changes or conflict changes in every complete experiment. All complete experiments have zero conflict and unconfirmed-status changes.

The only frontier gains are Client ReallySendPacket (Huffman exposure) and Client ic_GetPerpendicularVector (historical MemoryMove control). They remain unsafe: Huffman exposure loses six Client rows and changes a protected extent; MemoryMove loses seven engine rows. MemoryMove also uses a historical forwarding header and is independently ineligible under the canonical-path requirement. It was measured only as the requested read-only-origin control.

**Largest passing recovery control:** `NeutralRecoveryControl`, zero gains and zero losses across all eight images. It combines CUtilRecoveryOnly with its unused command array removed, sibling-supported Huffman Save local grouping, Linux PopSmallest order while preserving the existing forward declaration, and the genuine PacketLenRestore::Init/GetData/GetPacketID call recovery. All protected rows, verified vtables and conflicts remain unchanged. Because it has no strict gain, it stays experimental and is not applied to the worktree.

| Image | Strict rows before = after | Strict RVAs before = after | Native strict bytes before = after | Verified / total vtables |
|---|---:|---:|---:|---:|
| Server.dll | 1651 | 1486 | 176689 | 25 / 43 |
| Client.exe | 2241 | 2091 | 333594 | 28 / 55 |
| d3d.ren | 352 | 282 | 179168 | 0 / 0 |
| soft.ren | 154 | 148 | 29504 | 7 / 8 |
| d3d.ren@sdk24.2a | 247 | 229 | 74192 | 0 / 0 |
| soft.ren@sdk24.2a | 139 | 135 | 25952 | 7 / 8 |
| softsnd.dll | 182 | 176 | 21254 | 6 / 8 |
| ima.dll | 90 | 80 | 6895 | 2 / 2 |

The neutral control changes one non-strict row: Client C_Util::SendUpdateUnGuaranteed stays UNPROVEN, emitted size 992 -> 960, first native difference 0x2 -> 0x0. The other six images have identical normalized statuses. The linked non-strict ledger records the complete before/after data; unchanged strict counts are not substituted for that evidence. Ordinary distance harvesting compares the emitted extent; final relation diagnostics explicitly use the native extent, so differing-byte counts can differ when sizes disagree.

**Tested source families.** 45 planned experiments are indexed in [experiment-index.json](../candidates/hc-zero2/experiment-index.json). [tested-families.md](../candidates/hc-zero2/tested-families.md) records every hypothesis, prediction, falsifier, scope and result. They cover movement API ancestry/in-class Setup, complete common API declarations, typed/shared byte writers and their whole-TU call closure, genuine CUtil sound-manager identity, Huffman API visibility/helper order/stream writer/local grouping, unused PackedColor removal, client message accessors, and packet restore/query/identity APIs. Shared repairs were tested in compositions as well as bounded independent controls. Partial screens are clearly marked and never credited as all-eight proof.

Notable falsifiers: exposing Decode to both images loses ten strict rows; the complete genuine Huffman API has nine losses; full movement/Huffman compositions have ten or fourteen losses; shared S_Net byte calls gain two Client rows but lose NumBytesToWrite, the queue builder and its byte writer, with a protected change. Global packet identity API unification has twelve losses. NetMgr-only use of that header gains a byte-writer copy without local losses, but the outside-TU header regressions prohibit retention. Real PacketLenRestore naming and Init/query recovery alone are neutral.

Every partial screen was subsequently reproduced from its hash-pinned ordinary source snapshot: selected status rows must exactly match the original measurement before its objects and first non-strict differences are archived. [partial-reproductions.json](../candidates/hc-zero2/partial-reproductions.json) records those checks. These reproductions remain partial engine checks and do not add all-eight acceptance evidence.

**Exact remaining relations.** [relations.md](../candidates/hc-zero2/relations.md) and [remaining-relations.json](../candidates/hc-zero2/remaining-relations.json) identify every lost row, events, both key expressions, IDs/domains, required comparator direction and all predictor choices. Every unique requested loss has keys, colour and predict diagnostics; HuffmanLayer non-Huffman aliases additionally prove whole-object function-byte equality with U-09-l4e. All 32 distinct captured rows, including the additional NetMgr target, now have diagnostic native-byte equality at the explicit native extent. This does not constitute an accepted match.

The useful shared requirements are:

- The U-08 restore packet access needs b-first for the 0x40/0x4c address pair based on `_pPacket` (FE 35132), while front/back point tests impose different dot-product orders. Moving the genuine Setup body in class recovers both point tests in the pair screen but leaves restore and Client MaybeCollide losses, plus protected extent changes.
- MessageOrder WriteWord and S_Net byte Insert require relative order among inlined array clones (VC5-RA-08). WriteWord current anonymous `_i`/`_tPtr` backend IDs are 32758/32775; shifting both final IDs uniformly cannot reverse that relative order within the sampled range. A genuine earlier inline/bucket history change is needed. Unifying WriteByte and whole-TU typed calls did not supply a safe history.
- The Huffman queue loss can be removed diagnostically by the captured getter relation, but packet accessor/inline budgets also constrain NumBytesToWrite and the byte copies. Neither the unused-color repair nor typed byte closure safely solves the merged context.
- CommonContextCleanup removes synthetic layout-check typedefs on both sides of the quaternion definitions. The measured inverse parameter/FE delta is 21 while the whole-TU/backend delta is 24. Modeling 21/24 restores Server ConvertFromMatrix and Slerp exactly (minimized two/five comparison groups); modeling 24/24 does not. A source repair must respect that boundary. Full real common-interface declarations failed the peer screen.
- Client ReallySendPacket needs a-first for the 0x42/0x4c address keys of `_pPacket` (FE 35235); the canonical non-strict body differs in 244 bytes at size 1152. Coherently forcing that single recipe gives native bytes. Decode adds a genuine five symbols in the observed context and gains this row, but propagates unsafe changes to the shared consumers. The missing Init recovery alone does not deliver the same relation.

**Evidence and uncertainty.** Shogo Mac call lists and PPC bodies support the 16-bit Save stream writer; Decode/GetRoot/IsLeaf; SendToServer SetPacketID/WriteByte; the packet accessors; and PacketLenRestore::Init at 0x45834 (three field copies, return 1). Shogo Linux definition order supports PopSmallest before Begin and constructor/destructor/Init ordering. AVP2/Jupiter support the in-class MoveState Setup and movement interface. Local names, exact LT1 placement and inferred return types remain marked OURS/uncertain in experimental sources. Debug range searches without a mapped sibling (including Save/Pop/math candidates) are not claimed as exact debug-body provenance. Captured evidence is in `candidates/hc-zero2/mac-*.txt`, `debug-*.txt`, and `linux-pop-body.txt`; the supplied prior zero/pk2/Mbest evidence remains read-only.

Diagnostics were refined after two failures: early name-only alignment conflated anonymous clones, and an early last-function hook missed comparisons owned by outer functions. Those artifacts remain in `relations/`, `coherent/` and joint history as invalid instrumentation controls. The final reports use LR-role-aware alignment and CURRENT_FUNCTION-v2 ownership, then explicitly recompare saved forced objects with native sizes. Early EOL-anchor preparation refusals were corrected and retried; they are not source falsifiers. No forced object, filler declaration, count probe, invented guard or relaxed verifier enters an ordinary build.

**Handoff and gate refusal.** There is no winner and no promotion gate run: promotion is coordinator-only and the net-gain requirement is unmet. [no-package.json](../candidates/hc-zero2/no-package.json) states the refusal; [protected-input-audit.json](../candidates/hc-zero2/protected-input-audit.json) pins unchanged ordinary source bytes and tracked inputs. The neutral control has an experimental `tus.txt` for reproduction, not a package manifest. Resume from the exact relations and existing snapshots; do not repeat a failed family without new source evidence.
