# Recovery lane hc-r6: manager/update consumers

OURS: analysis, hypotheses, inferred local order and this report. Experimental reconstruction evidence; no promotion or accepted-state publication.

Base/source start: `3518dacd` on `hc-r6` (combined genuine-header state plus canonical `da58e338`). Canonical comparator: the requested read-only `D:/Prog/blood2_recon_wt_comb/candidates/hc-comb/canonical` status snapshot (ledger canonical `f08ac162`). The canonical snapshot predates the merged canonical renderer improvements; those are starting-state facts, not lane gains.

## Result

**Partial recovery: 5 of 11 canonical losses recovered; 6 remain. All 7 listed combined-state gains are retained. 9 strict rows gained against the starting state, with zero starting strict-row, vtable, NOT_LINKED/IGNORED or conflict regressions.**

The retained source is TU-local. Shared headers are restored byte-for-byte. `rec.patch` applies the five source changes; `header.patch` is a **rejected, separate proposal**, described below. Do not apply it unchanged.

## Every image

| Image | canonical rows / RVAs / bytes | starting rows / RVAs / bytes | final rows / RVAs / bytes | strict row gains / losses vs start |
|---|---:|---:|---:|---:|
| Server.dll | 1650 / 1485 / 176554 | 1632 / 1467 / 171735 | 1634 / 1469 / 172633 | +2 / -0 |
| Client.exe | 2239 / 2089 / 333034 | 2215 / 2069 / 317898 | 2222 / 2076 / 323882 | +7 / -0 |
| d3d.ren | 350 / 281 / 169712 | 352 / 282 / 179168 | 352 / 282 / 179168 | +0 / -0 |
| soft.ren | 154 / 148 / 29504 | 154 / 148 / 29504 | 154 / 148 / 29504 | +0 / -0 |
| d3d.ren@sdk24.2a | 247 / 229 / 74192 | 247 / 229 / 74192 | 247 / 229 / 74192 | +0 / -0 |
| soft.ren@sdk24.2a | 139 / 135 / 25952 | 139 / 135 / 25952 | 139 / 135 / 25952 | +0 / -0 |
| softsnd.dll | 182 / 176 / 21254 | 182 / 176 / 21254 | 182 / 176 / 21254 | +0 / -0 |
| ima.dll | 90 / 80 / 6895 | 90 / 80 / 6895 | 90 / 80 / 6895 | +0 / -0 |

Generated Intel initializer/destructor spellings are compared only through the existing uniquely declared manifest regex identity in `ledgercheck`; no byte, relocation, address, extent or binding check changes. Raw hdrimpact retains generated-name churn. The other six final image details equal the starting details under that existing normalization.

## Owned TU totals

| Image / object | canonical strict rows | start | final |
|---|---:|---:|---:|
| Client.exe / C_Util.obj | 33 | 33 | 34 |
| Client.exe / ServerMgr.obj | 63 | 65 | 67 |
| Client.exe / game_serialize.obj | 12 | 12 | 12 |
| Client.exe / s_client.obj | 38 | 35 | 38 |
| Client.exe / shellnet.obj | 43 | 42 | 43 |
| Server.dll / ServerMgr.obj | 85 | 84 | 85 |
| Server.dll / game_serialize.obj | 16 | 15 | 16 |
| Server.dll / s_client.obj | 57 | 57 | 57 |

## Every listed gain/loss row

Each row remains protected independently, including duplicate COMDAT copies whose RVA is strict elsewhere. Extents below are emitted object extents.

| Image / object / symbol | canonical RVA | canonical status / extent | start status / extent | start first difference / bytes | final status / extent | final first difference / bytes |
|---|---:|---|---|---|---|---|
| Client.exe / C_Util.obj / `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | EXACT_MATCH / 192 | MISSING / absent | absent | MISSING / absent | absent |
| Client.exe / C_Util.obj / `?WriteType@CPacket@@QAEXE@Z` | 0x1820 | MISSING / absent | EXACT_MATCH / 336 | None / 0 | EXACT_MATCH / 336 | none / 0 |
| Client.exe / ServerMgr.obj / `?Insert@?$CMoArray@PAVCBaseDriver@@VDefaultCache@@@@QAEHKABQAVCBaseDriver@@@Z` | 0x21280 | MISSING / absent | EXACT_MATCH / 208 | None / 0 | EXACT_MATCH / 208 | none / 0 |
| Client.exe / ServerMgr.obj / `?PreUpdateObjects@CServerMgr@@QAEXXZ` | 0x55e40 | EXACT_MATCH / 560 | UNPROVEN / 560 | 0xf6 / 12 | EXACT_MATCH / 560 | none / 0 |
| Client.exe / ServerMgr.obj / `?TransferNetDriver@CServerMgr@@QAEHPAVCBaseDriver@@@Z` | 0x55ba0 | UNPROVEN / 560 | EXACT_MATCH / 336 | None / 0 | EXACT_MATCH / 336 | none / 0 |
| Client.exe / ServerMgr.obj / `?sm_SetPortalFlags@@YAKPAVCServerMgr@@PADK@Z` | 0x582a0 | UNPROVEN / 608 | EXACT_MATCH / 432 | None / 0 | EXACT_MATCH / 432 | none / 0 |
| Client.exe / s_client.obj / `?Insert@?$CMoArray@EVDefaultCache@@@@QAEHKABE@Z` | 0x102c0 | EXACT_MATCH / 192 | UNPROVEN / 192 | 0x40 / 3 | UNPROVEN / 192 | 0x40 / 3 |
| Client.exe / s_client.obj / `?NumBytesToWrite@CPacket@@QAEHXZ` | 0x46210 | EXACT_MATCH / 32 | UNPROVEN / 32 | 0x2 / 22 | UNPROVEN / 32 | 0x2 / 22 |
| Client.exe / s_client.obj / `?WriteEndUpdateInfo@@YAXPAVCServerMgr@@PAUClient_t@@PAVCPacket@@@Z` | 0x47d60 | EXACT_MATCH / 512 | UNPROVEN / 512 | 0x124 / 3 | UNPROVEN / 512 | 0x124 / 3 |
| Client.exe / s_client.obj / `?WriteObjectRemoves@@YAXPAUUpdateInfo@@PAUSentList_t@@@Z` | 0x48160 | UNPROVEN / 816 | EXACT_MATCH / 672 | None / 0 | EXACT_MATCH / 672 | none / 0 |
| Client.exe / s_client.obj / `?WriteType@CPacket@@QAEXE@Z` | 0x1820 | EXACT_MATCH / 336 | UNPROVEN / 336 | 0x69 / 1 | UNPROVEN / 336 | 0x69 / 1 |
| Client.exe / s_client.obj / `?sm_ProcessNagledPackets@@YAXPAVCServerMgr@@PAUUpdateInfo@@PAUClient_t@@@Z` | 0x47f60 | EXACT_MATCH / 512 | UNPROVEN / 512 | 0x3c / 9 | UNPROVEN / 512 | 0xf9 / 3 |
| Client.exe / s_client.obj / `?sm_SendCompressionTables@@YAXPAVCServerMgr@@PAUClient_t@@@Z` | 0x46800 | UNPROVEN / 1376 | EXACT_MATCH / 720 | None / 0 | EXACT_MATCH / 720 | none / 0 |
| Client.exe / s_client.obj / `?sm_TellClientAboutFogLights@@YAXPAVCServerMgr@@PAUClient_t@@@Z` | 0x45bd0 | UNPROVEN / 816 | EXACT_MATCH / 544 | None / 0 | EXACT_MATCH / 544 | none / 0 |
| Client.exe / s_client.obj / `?sm_UpdateClientInWorld@@YAXPAVCServerMgr@@PAUClient_t@@@Z` | 0x48400 | EXACT_MATCH / 1840 | UNPROVEN / 1840 | 0x4da / 9 | EXACT_MATCH / 1840 | none / 0 |
| Client.exe / shellnet.obj / `?OnUpdatePacket@@YAKPAVCClientShell@@PAVCPacket@@@Z` | 0x59620 | EXACT_MATCH / 1056 | UNPROVEN / 1056 | 0x5a / 8 | EXACT_MATCH / 1056 | none / 0 |
| Server.dll / ServerMgr.obj / `?PreUpdateObjects@CServerMgr@@QAEXXZ` | 0x26845 | EXACT_MATCH / 511 | UNPROVEN / 511 | 0xf7 / 4 | EXACT_MATCH / 511 | none / 0 |
| Server.dll / game_serialize.obj / `?sm_RestoreNextObject@@YAKPAVCServerMgr@@PAVDStream@@PAVDObject@@K@Z` | 0xdedc | EXACT_MATCH / 387 | UNPROVEN / 387 | 0x117 / 3 | EXACT_MATCH / 387 | none / 0 |

## Additional strict gains

| Image / object / symbol | start status / extent / first difference / bytes | final status / extent / RVA |
|---|---|---|
| Client.exe / C_Util.obj / `?SendUpdateUnGuaranteed@CClientMgr@@QAEXPAVCNetMgr@@PAVCBaseConn@@PAHH@Z` | UNPROVEN / 608 / 0x2 / 533 | EXACT_MATCH / 544 / 0x1600 |
| Client.exe / ServerMgr.obj / `?WriteType@CPacket@@QAEXG@Z` | UNPROVEN / 336 / 0x69 / 3 | EXACT_MATCH / 336 / 0x235e0 |
| Client.exe / s_client.obj / `?WriteUnguaranteedInfo@@YAXPAUUpdateInfo@@PAVDObject@@PAUObjInfo@@@Z` | UNPROVEN / 592 / 0x167 / 3 | EXACT_MATCH / 592 / 0x47b10 |
| Client.exe / s_client.obj / `?sm_TellClientToPreloadStuff@@YAKPAVCServerMgr@@PAUClient_t@@@Z` | UNPROVEN / 1056 / 0x287 / 6 | EXACT_MATCH / 1056 / 0x45df0 |

## Other non-strict changes in the owned TUs

These are diagnostic changes, not accepted gains. Missing anchors remain unanchored.

| Image / object / symbol | before status / extent / first difference / bytes | final status / extent / first difference / bytes |
|---|---|---|
| Client.exe / s_client.obj / `?sm_FlushUpdate@@YAHPAUUpdateInfo@@PAVCPacket@@EH@Z` | UNPROVEN / 592 / 0x168 / 4 | UNPROVEN / 592 / 0x10 / 472 |

`sm_FlushUpdate` worsens from 4 to 472 differing masked bytes, first 0x10, while retaining its 592-byte padded extent. Instruction diagnostics show 213 vs native 214 instructions, two fewer unpadded code bytes, the same call multiset, and no changed branch conditions, non-stack displacements, loads or stack-reference count. The changed stack slot/code length creates a byte-alignment cascade; this remains UNPROVEN and is not an accepted improvement. The rejected complete CSoundData proposal makes it strict but loses protected peers.

## Retained genuine changes and proof

* `s_client.cpp`: restore the direct `s_Object.h` include present in AVP2 s_client ancestry (also Jupiter). It recovers `sm_UpdateClientInWorld` and gains `sm_TellClientToPreloadStuff` plus `WriteUnguaranteedInfo`. The recovered reload case is strict in the full image; no LR permutation, diagnostic filler or injected code is retained.
* `ServerMgr.cpp`: restore the direct ancestor-supported interfaces `s_Object.h`, `objectmgr.h`, `stringmgr.h`, `moveobject.h`, and Jupiter's `<time.h>` include. AVP2 directly includes the object/object-manager/string-manager interfaces; Jupiter directly includes the object/movement interfaces and time header. Exact LT1 include placement remains a hypothesis. This coherent dependency set recovers `PreUpdateObjects` in both images and gains the Client word `WriteType` copy.
* `shellnet.cpp`: restore its direct `impl_common.h` dependency (AVP2 include list), recovering `OnUpdatePacket`. Removing redundant declarations as an additional cleanup lost `OnPacketGroupPacket`; that cleanup is rejected.
* `game_serialize.cpp`: place `className` before `pPacket`. The medium-confidence debug sibling places its class-name array above its packet storage; this is an explicitly uncertain LT1 declaration-order inference, not original source. The predicted +1 packet-local FE shift restores all three remaining native bytes of `sm_RestoreNextObject`; both image peers retain their strict rows.
* `C_Util.cpp`: recover the Mac-named `IsConnectionFucked(CBaseConn*)` inline helper from its Mac body and Client.exe 0x1735..0x1777. Native dword boolean stores require `BOOL` rather than byte `DBOOL`; the native clamp branches select the released `DCLAMP` macro. The command loop writes the direct byte value before storing the local command byte, as the AVP2 ancestor and native stores show. Per-use sound packet field expressions remove the prematurely cached reference. `SendUpdateUnGuaranteed` becomes EXACT_MATCH at 0x1600, 544 bytes including native alignment.

An earlier ServerMgr `impl_common.h` experiment also matched, but a final provenance audit did not support that direct include in the checked ancestors or its use in this TU. It was rejected and replaced by the dependency set above. Earlier snapshots `01-recovery`, `02-sounddata-header`, `03-sounddata-complete`, and `final` retain this rejected experiment for audit only; **the deliverable is `05-final`, and the reproducible header review is `06-header-review`**. All names and statement inferences retain their provenance comments; no shipping code or objects enter source builds.

## Remaining exact relations

`F(id) = (id XOR (id >> 16)) & 0xffff`. Preserve the displayed high bits. The native inequalities are inherited from the ledger's causal single/joint discriminators; the current IDs are freshly traced from `r6-sclient` (the retained s_client source). Event numbers are capture-local. `current-constraint-recipes.json` stores the full recipes. Source changes must still satisfy both-image peer conjunctions.

| Object / row | current native residue | unresolved native requirement |
|---|---|---|
| C_Util / byte `CMoArray::Insert` | absent, canonical 192 bytes at 0x102c0 | Recover genuine emission of this COMDAT while keeping byte WriteType and the newly strict caller. Direct WriteType rollback emitted Insert but lost WriteType (ledger control). Correcting the actual caller to native does not emit Insert. No ID predictor applies to an absent body. |
| s_client / `CMoArray<DBYTE>::Insert` | 3 bytes, first 0x40, 192 bytes | events 13848 + 13864: `0x10000 | F(36860 FE anonymous) < 0x10000 | (0x122 XOR F(36856 FE this))` and `0x10000 | F(36854 FE index) < 0x10000 | (0x122 XOR F(36856 FE this))`. |
| s_client / `NumBytesToWrite` | 22 bytes, first 0x2, 32 bytes | event 1951: `0x1010000 | (0x42 XOR F(33297 FE this)) > 0x1010000 | (0x4c XOR F(33297 FE this))`. Packet-before-manager dependency order restored this Client body but regressed the Server copy; rejected. |
| s_client / `WriteEndUpdateInfo` | 3 bytes, first 0x124, 512 bytes | events 7705 + 7721: `0x10000 | (0x122 XOR F(38603 BE anonymous)) < 0x10000 | F(38667 BE anonymous)` and `0x10000 | (0x122 XOR F(38603 BE anonymous)) < 0x10000 | F(38575 BE anonymous)`. |
| s_client / byte `WriteType` | 1 byte, first 0x69, 336 bytes | event 12464: `0x10000 | F(39389 BE anonymous) < 0x10000 | F(39378 BE tPtr)`. No uniform FE/BE/both shift in 0..512 satisfies it. The shared CSoundData proposal repairs the relative-clone history but is not safe globally. |
| s_client / `sm_ProcessNagledPackets` | 3 bytes, first 0xf9, 512 bytes (was 9 at 0x3c) | The packet-load-order part is repaired. Remaining events 8403 + 8419 require `0x10000 | F(38864 BE anonymous) < 0x10000 | (0x122 XOR F(38794 BE anonymous))` and `0x10000 | F(38763 BE anonymous) < 0x10000 | (0x122 XOR F(38794 BE anonymous))`. |

## Tested families and falsifiers

| Family | Prediction / falsifier | Result |
|---|---|---|
| Genuine direct dependencies | Restore native relations; reject compile errors, unsupported include provenance or any protected peer regression. | The retained dependency sets above win. The unsupported ServerMgr common include is rejected despite matching. Additional direct stream/console includes are already transitively present and add no recovery. Early packet include forms fail compilation or regress Server NumBytesToWrite. |
| Serialization local order | Array-before-packet moves the packet FE local by +1; any residual or peer loss rejects. | Native three-byte residue removed, both peers preserved. Debug mapping is medium confidence; exact local order remains inferred. |
| Native C_Util types / statements | Dword booleans, clamp expression, helper and direct command write should reproduce the native 544-byte caller; peer loss rejects. | Full strict caller recovered. Insert remains absent, so caller repair alone falsifies emission recovery. |
| Mac C_Util sound accessors | Class accessors should be used and preserve helper emission. | Initial cached/per-site tests were confounded by a backup header and selected the global getter; not valid class-accessor evidence. Corrected tests force this->GetSoundMgr, restore native caller shape, still emit no Insert. Their headers are not retained. |
| Array allocator inline markers | Renderer revision provides genuine inline markers; predict a useful backend/emission change. | Private shadow control leaves owned strict sets and residuals unchanged; no header change retained. |
| Debug pointer-local order / typed literals | Meaningful local order or explicit byte/word casts might change the remaining lowering while preserving peers. | Tested with/without the direct object include; no additional strict recovery. Not retained. |
| CSoundData APIs | Mac proves GetFile/GetFlags/SetFlags/GetDuration/GetWaveInfo; Jupiter gives out-of-class GetFile/GetDuration placement. Native clone ordering should improve, but any protected loss refuses retention. | Two full all-eight proposals measured; both regress starting strict rows. Details below. |

## Shared header proposals (rejected for retention)

Proposal 02 adds `CSoundData::GetFlags/GetFile` in the existing SoundTrack draft plus their s_client call sites. It gains the byte WriteType copy, sm_FlushUpdate, Client NetMgr ReallySendPacket and Server OnSoundUpdatePacket. It loses starting Server `de_objects::obj_FindMinimumNode` (97 bytes) and Client `MoveObject::ChangeObjectDimensions` (768 bytes), and loses some 01-recovery gains. Evidence: `02-sounddata-header/{impact-start,impact-01-recovery,protection-start}.json`.

Proposal 06 (a fresh all-eight remeasurement of the 03 header on the retained genuine ServerMgr include set) completes the evidenced CSoundData APIs and follows Jupiter's out-of-class inline GetFile/GetDuration placement. It also recovers s_client Insert and byte WriteType, Client CLMessageHelper::WriteObject, Client tcpdriver udp_BuildSockaddrFromString and Server si_AnyPointsOnFrontside. It loses starting Server S_Net::FillPacketFromInfo (1139 -> 1141 bytes) and serverde_impl::si_GetAttachedModelNodeTransform (645 bytes), plus the new 01-recovery WriteUnguaranteedInfo gain. `header.patch` reproduces this proposal **after rec.patch**, including dependent s_client accessor call sites. Its header is not present in the retained source. The coordinator can reconcile it with lanes R1/R4/R5; it is not safe to integrate unchanged.

## Gate, evidence and resume

Full source builds use explicit `--root D:/Prog/blood2_recon_wt_r6` for all three suites, serially. No promote.py, verify-only promotion preflight, commit, push, reset, checkout, accepted-state edit or verifier modification was run. The starting drivers initially lacked historical build include copies; `header_chain_comb.materialize` copied and hash-checked those dependencies locally, then the driver suite rebuilt successfully.

One proposal-review renderer build hit the historical Intel compiler's `IL0 ACCESS ERROR` / internal error in unchanged common_draw.cpp. The failed log is retained as `06-header-review-renderer-failed.log`; the complete renderer suite was retried with unchanged source, flags and verifier, and only its successful result is used. No failure was waived.

The final starting-state protection comparator has counts: `{"conflicts": 0, "protected_rows": 0, "strict_failures": 0, "vtables": 0}`. Canonical protection failures remain outside this recovery's closure: `05-final/protection-canonical.json`; this combined source is not canonically promotable. Existing vtable and conflict facts remain protected, and no ambiguity is waived.

Evidence under `candidates/hc-r6/`: full all-eight snapshots `start`, `01-recovery`, `02-sounddata-header`, `03-sounddata-complete`, experimental `final`, selected `05-final`, and `06-header-review`; full suite logs; `probes/*/report.json` and retained objects; Mac call lists and read-only debug/native disassembly; `current-constraint-recipes.json`; `r6-sclient-WriteType-keys.json`; the no-uniform-shift predictor output. Full source snapshots and hashes are retained per build. `build/c2trace/cap/r6-sclient` is the complete retained-source Client capture.

Initial `context.py next` failed on the existing SQLite lock. Assigned exclusive scope and fresh measurements were used; the index was not repaired or bypassed. Resume with the six relations above. Avoid another uniform-count family for byte WriteType; pursue genuine template/inline clone history or a shared-header reconciliation instead.
